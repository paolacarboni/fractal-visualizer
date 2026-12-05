/*
 * Simulatore su PC del display del Pico (Waveshare Pico-LCD-1.3, 240x240).
 *
 *   frecce   sposta la vista
 *   A / B    zoom avanti / indietro
 *   X        tavolozza
 *   Y        catalogo <-> figura
 *   F        famiglia successiva
 *   R        vista iniziale
 *   Esc / Q  esci
 *
 * ./sim --snapshot file.bmp [famiglia [tasti]] salva la vista in un BMP
 * senza aprire la finestra; tasti è una sequenza come "aay", con L R U D
 * per le frecce.
 */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fractal.h"
#include "overlay.h"

#define LCD_W 240
#define LCD_H 240
#define WINDOW_SCALE 3

typedef fractal_view view;

/* Larghezza della vista iniziale: riferimento per lo zoom nel titolo. */
#define BASE_WIDTH 3.0

static uint16_t framebuffer[LCD_W * LCD_H];

/* Framebuffer con la sovrimpressione. */
static uint16_t screen[LCD_W * LCD_H];

static void compose_screen(const view *v)
{
    memcpy(screen, framebuffer, sizeof screen);
    overlay_draw(screen, LCD_W, LCD_H, v);
}

/* Restituisce il tetto di iterazioni usato. */
static int render(const view *v)
{
    int max_iter = fractal_auto_iter(v->width);
    fractal_prepare(v, max_iter);

    double step = v->width / LCD_W;

    for (int py = 0; py < LCD_H; py++) {
        for (int px = 0; px < LCD_W; px++) {
            double c_re = v->center_re + (px - LCD_W / 2) * step;
            double c_im = v->center_im - (py - LCD_H / 2) * step;

            int n = fractal_iterate(v, c_re, c_im, max_iter);
            framebuffer[py * LCD_W + px] = fractal_color(n, max_iter, v->palette);
        }
    }
    return max_iter;
}

/* Restituisce 1 se la vista è cambiata. */
static int handle_key(SDL_Keycode key, view *v)
{
    double pan = v->width * 0.1;

    switch (key) {
    case SDLK_LEFT:  v->center_re -= pan; return 1;
    case SDLK_RIGHT: v->center_re += pan; return 1;
    case SDLK_UP:    v->center_im += pan; return 1;
    case SDLK_DOWN:  v->center_im -= pan; return 1;
    case SDLK_a:     v->width /= 1.5; return 1;
    case SDLK_b:     v->width *= 1.5; return 1;
    case SDLK_x:     v->palette = (v->palette + 1) % PALETTE_COUNT; return 1;
    case SDLK_y:     fractal_view_toggle_mode(v); return 1;
    case SDLK_f:     fractal_view_next_family(v); return 1;
    case SDLK_r:     fractal_view_reset(v); return 1;
    default:         return 0;
    }
}

static int save_snapshot(const char *path)
{
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(
        screen, LCD_W, LCD_H, 16, LCD_W * 2, SDL_PIXELFORMAT_RGB565);
    if (surface == NULL) {
        fprintf(stderr, "Errore SDL: %s\n", SDL_GetError());
        return 1;
    }
    int result = SDL_SaveBMP(surface, path);
    if (result != 0) {
        fprintf(stderr, "Impossibile scrivere %s: %s\n", path, SDL_GetError());
    }
    SDL_FreeSurface(surface);
    return result != 0;
}

int main(int argc, char **argv)
{
    view v = {0};
    fractal_view_start(&v, FAMILY_MANDELBROT);

    if (argc >= 3 && argc <= 5 && strcmp(argv[1], "--snapshot") == 0) {
        if (argc >= 4) {
            fractal_view_start(&v, atoi(argv[3]) % FAMILY_COUNT);
        }
        for (const char *k = argc == 5 ? argv[4] : ""; *k != '\0'; k++) {
            switch (*k) {
            case 'L': handle_key(SDLK_LEFT, &v); break;
            case 'R': handle_key(SDLK_RIGHT, &v); break;
            case 'U': handle_key(SDLK_UP, &v); break;
            case 'D': handle_key(SDLK_DOWN, &v); break;
            default:  handle_key((SDL_Keycode)*k, &v); break;
            }
        }
        render(&v);
        compose_screen(&v);
        return save_snapshot(argv[2]);
    }
    if (argc != 1) {
        fprintf(stderr, "Uso: %s [--snapshot file.bmp [famiglia [tasti]]]\n", argv[0]);
        return 1;
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "Errore SDL: %s\n", SDL_GetError());
        return 1;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    SDL_Window *window = SDL_CreateWindow(
        "Mandelbrot", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        LCD_W * WINDOW_SCALE, LCD_H * WINDOW_SCALE, 0);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, -1, 0) : NULL;
    SDL_Texture *texture = renderer
        ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565,
                            SDL_TEXTUREACCESS_STREAMING, LCD_W, LCD_H)
        : NULL;
    if (texture == NULL) {
        fprintf(stderr, "Errore SDL: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    int running = 1;
    int dirty = 1;

    while (running) {
        if (dirty) {
            int max_iter = render(&v);
            compose_screen(&v);
            SDL_UpdateTexture(texture, NULL, screen, LCD_W * sizeof(uint16_t));

            char title[160];
            snprintf(title, sizeof title,
                     "%s (%s)  zoom %.3gx  centro (%.10g, %.10g)  %d iterazioni",
                     fractal_family_name(&v), fractal_mode_name(&v),
                     BASE_WIDTH / v.width, v.center_re, v.center_im, max_iter);
            SDL_SetWindowTitle(window, title);
            dirty = 0;
        }

        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, NULL, NULL);
        SDL_RenderPresent(renderer);

        SDL_Event event;
        if (!SDL_WaitEvent(&event)) {
            break;
        }
        if (event.type == SDL_QUIT) {
            running = 0;
        } else if (event.type == SDL_KEYDOWN) {
            SDL_Keycode key = event.key.keysym.sym;
            if (key == SDLK_ESCAPE || key == SDLK_q) {
                running = 0;
            } else {
                dirty = handle_key(key, &v);
            }
        }
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
