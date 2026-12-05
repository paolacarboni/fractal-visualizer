/*
 * Esploratore di frattali sul Pico 2 con display Waveshare Pico-LCD-1.3.
 *
 *   joystick           sposta la vista
 *   clic del joystick  famiglia successiva
 *   A / B              zoom avanti / indietro
 *   X                  tavolozza
 *   Y                  catalogo <-> figura
 *   A e B insieme      vista iniziale
 *
 * Disegno progressivo e interrompibile (blocchi 8, 4, 2, 1), su due core.
 */
#include <stdio.h>
#include <string.h>

#include "pico/multicore.h"
#include "pico/stdlib.h"

#include "fractal.h"
#include "lcd.h"
#include "overlay.h"

typedef fractal_view view;

#define FIRST_BLOCK 8

/* Spostamento per scatto: multiplo di FIRST_BLOCK, così i punti già
 * calcolati restano sulla griglia dei passaggi. */
#define PAN_PIXELS 24
_Static_assert(PAN_PIXELS % FIRST_BLOCK == 0, "PAN_PIXELS deve essere multiplo di FIRST_BLOCK");

static uint16_t framebuffer[LCD_W * LCD_H_PIXELS];

/* Framebuffer con la sovrimpressione: quello pulito resta scorrevole. */
static uint16_t screen[LCD_W * LCD_H_PIXELS];

static void show(const fractal_view *v)
{
    memcpy(screen, framebuffer, sizeof screen);
    overlay_draw(screen, LCD_W, LCD_H_PIXELS, v);
    lcd_show(screen);
}

/*
 * Livello di ogni tessera 8x8: lato dei blocchi dell'ultimo passaggio
 * fatto (8, 4, 2, 1), LEVEL_NONE se va ricalcolata. Il passaggio a
 * blocchi b lavora sulle tessere al livello 2*b.
 */
#define CELLS_X (LCD_W / FIRST_BLOCK)
#define CELLS_Y (LCD_H_PIXELS / FIRST_BLOCK)
#define PAN_CELLS (PAN_PIXELS / FIRST_BLOCK)
#define LEVEL_NONE (2 * FIRST_BLOCK)

static uint8_t levels[CELLS_X * CELLS_Y];

static void levels_reset(void)
{
    memset(levels, LEVEL_NONE, sizeof levels);
}

/* Come scroll_framebuffer, in tessere; la striscia scoperta diventa LEVEL_NONE. */
static void scroll_levels(int dx, int dy)
{
    for (int y = 0; y < CELLS_Y; y++) {
        uint8_t *row = levels + y * CELLS_X;

        if (dx > 0) {
            memmove(row + dx, row, CELLS_X - dx);
            memset(row, LEVEL_NONE, dx);
        } else if (dx < 0) {
            memmove(row, row - dx, CELLS_X + dx);
            memset(row + CELLS_X + dx, LEVEL_NONE, -dx);
        }
    }

    if (dy > 0) {
        memmove(levels + dy * CELLS_X, levels, (CELLS_Y - dy) * CELLS_X);
        memset(levels, LEVEL_NONE, dy * CELLS_X);
    } else if (dy < 0) {
        memmove(levels, levels - dy * CELLS_X, (CELLS_Y + dy) * CELLS_X);
        memset(levels + (CELLS_Y + dy) * CELLS_X, LEVEL_NONE, -dy * CELLS_X);
    }
}

static void fill_block(int px, int py, int block, uint16_t color)
{
    for (int y = py; y < py + block; y++) {
        for (int x = px; x < px + block; x++) {
            framebuffer[y * LCD_W + x] = color;
        }
    }
}

/* Sposta l'immagine di dx pixel a destra e dy in basso; la striscia scoperta resta sporca. */
static void scroll_framebuffer(int dx, int dy)
{
    for (int y = 0; y < LCD_H_PIXELS; y++) {
        uint16_t *row = framebuffer + y * LCD_W;

        if (dx > 0) {
            memmove(row + dx, row, (LCD_W - dx) * sizeof(uint16_t));
        } else if (dx < 0) {
            memmove(row, row - dx, (LCD_W + dx) * sizeof(uint16_t));
        }
    }

    if (dy > 0) {
        memmove(framebuffer + dy * LCD_W, framebuffer,
                (LCD_H_PIXELS - dy) * LCD_W * sizeof(uint16_t));
    } else if (dy < 0) {
        memmove(framebuffer, framebuffer - dy * LCD_W,
                (LCD_H_PIXELS + dy) * LCD_W * sizeof(uint16_t));
    }
}

/* Passaggio corrente: scritto dal core 0 prima di avviare il core 1, poi solo letto. */
static struct {
    view v;
    int block;
    int max_iter;
} job;

/* Messa a 1 dal core 0 alla pressione di un tasto; controllata a ogni tessera. */
static volatile int stop_requested;

static void render_cell(int cx, int cy, int block, double step)
{
    int x0 = cx * FIRST_BLOCK;
    int y0 = cy * FIRST_BLOCK;

    for (int py = y0; py < y0 + FIRST_BLOCK; py += block) {
        for (int px = x0; px < x0 + FIRST_BLOCK; px += block) {
            /* già calcolato nel passaggio precedente */
            if (block < FIRST_BLOCK &&
                px % (2 * block) == 0 && py % (2 * block) == 0) {
                continue;
            }

            double c_re = job.v.center_re + (px - LCD_W / 2) * step;
            double c_im = job.v.center_im - (py - LCD_H_PIXELS / 2) * step;

            int n = fractal_iterate(&job.v, c_re, c_im, job.max_iter);
            fill_block(px, py, block, fractal_color(n, job.max_iter, job.v.palette));
        }
    }
}

/* Core 0: file di tessere pari; core 1: dispari. Alternate per bilanciare il carico. */
static void render_rows(int core)
{
    int block = job.block;
    double step = job.v.width / LCD_W;

    for (int cy = core; cy < CELLS_Y; cy += 2) {
        for (int cx = 0; cx < CELLS_X; cx++) {
            /* Il primo passaggio non si interrompe: tenendo premuto la vista avanza. */
            if (core == 0 && block < FIRST_BLOCK && buttons_read() != 0) {
                stop_requested = 1;
            }
            if (stop_requested) {
                return;
            }

            uint8_t *level = &levels[cy * CELLS_X + cx];
            if (*level != 2 * block) {
                continue;
            }

            render_cell(cx, cy, block, step);
            *level = (uint8_t)block;
        }
    }
}

static int any_cell_at(int level)
{
    for (int i = 0; i < CELLS_X * CELLS_Y; i++) {
        if (levels[i] == level) {
            return 1;
        }
    }
    return 0;
}

/* Core 1: attende il via sulla FIFO, calcola le sue file, risponde. */
static void core1_main(void)
{
    while (1) {
        multicore_fifo_pop_blocking();
        render_rows(1);
        multicore_fifo_push_blocking(0);
    }
}

/* Passaggi 8x8, 4x4, 2x2, 1x1. Restituisce 0 se interrotta; si riprende richiamandola. */
static int render(const view *v)
{
    job.v = *v;
    job.max_iter = fractal_auto_iter(v->width);
    fractal_prepare(&job.v, job.max_iter);
    stop_requested = 0;

    for (int block = FIRST_BLOCK; block >= 1; block /= 2) {
        if (!any_cell_at(2 * block)) {
            continue;
        }

        uint32_t start_ms = to_ms_since_boot(get_absolute_time());

        job.block = block;
        multicore_fifo_push_blocking(1);
        render_rows(0);
        multicore_fifo_pop_blocking();

        if (stop_requested) {
            return 0;
        }

        show(v);
        printf("blocchi %dx%d: %lu ms (%d iterazioni, larghezza %g)\n",
               block, block,
               (unsigned long)(to_ms_since_boot(get_absolute_time()) - start_ms),
               job.max_iter, v->width);
    }
    return 1;
}

static void wait_release(uint32_t mask)
{
    while (buttons_read() & mask) {
        sleep_ms(10);
    }
    sleep_ms(20); /* antirimbalzo */
}

static void apply_buttons(uint32_t pressed, view *v)
{
    double pan = v->width * PAN_PIXELS / LCD_W;

    if (pressed & BTN_LEFT) {
        v->center_re -= pan;
        scroll_framebuffer(PAN_PIXELS, 0);
        scroll_levels(PAN_CELLS, 0);
    }
    if (pressed & BTN_RIGHT) {
        v->center_re += pan;
        scroll_framebuffer(-PAN_PIXELS, 0);
        scroll_levels(-PAN_CELLS, 0);
    }
    if (pressed & BTN_UP) {
        v->center_im += pan;
        scroll_framebuffer(0, PAN_PIXELS);
        scroll_levels(0, PAN_CELLS);
    }
    if (pressed & BTN_DOWN) {
        v->center_im -= pan;
        scroll_framebuffer(0, -PAN_PIXELS);
        scroll_levels(0, -PAN_CELLS);
    }
    if (pressed & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN)) {
        show(v);
    }

    uint32_t zoom = pressed & (BTN_A | BTN_B);
    if (zoom == (BTN_A | BTN_B)) {
        fractal_view_reset(v);
        wait_release(BTN_A | BTN_B);
    } else if (zoom == BTN_A) {
        v->width /= 1.5;
    } else if (zoom == BTN_B) {
        v->width *= 1.5;
    }

    /* Una volta per pressione; spostamento e zoom invece si ripetono. */
    if (pressed & BTN_X) {
        v->palette = (v->palette + 1) % PALETTE_COUNT;
        wait_release(BTN_X);
    }
    if (pressed & BTN_Y) {
        fractal_view_toggle_mode(v);
        wait_release(BTN_Y);
    }
    if (pressed & BTN_CLICK) {
        fractal_view_next_family(v);
        wait_release(BTN_CLICK);
    }
    if (pressed & (BTN_Y | BTN_CLICK)) {
        printf("%s (%s), c = (%g, %g)\n", fractal_family_name(v),
               fractal_mode_name(v), v->k_re, v->k_im);
    }

    if (pressed & (BTN_A | BTN_B | BTN_X | BTN_Y | BTN_CLICK)) {
        levels_reset();
    }

    if (v->width > 6.0) {
        v->width = 6.0;
    }
}

int main(void)
{
    stdio_init_all();
    lcd_init();

    /* Tabella dei colori costruita prima di avviare il secondo core. */
    fractal_color(0, 1, 0);

    multicore_launch_core1(core1_main);

    view v = {0};
    fractal_view_start(&v, FAMILY_MANDELBROT);
    levels_reset();
    int dirty = 1;

    while (1) {
        if (dirty) {
            dirty = !render(&v);
        }

        uint32_t pressed = buttons_read();
        if (pressed != 0) {
            apply_buttons(pressed, &v);
            dirty = 1;
        } else {
            sleep_ms(10);
        }
    }
}
