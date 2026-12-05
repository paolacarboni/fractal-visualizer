/*
 * fractal: disegna una vista dell'insieme di Mandelbrot su file.
 *
 * Esempi:
 *   ./fractal
 *   ./fractal -x -0.743643887 -y 0.131825904 -w 0.00005 -o out/spirale.bmp
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fractal.h"
#include "image.h"
#include "palette.h"

typedef struct {
    fractal_view view;
    int img_w;
    int img_h;
    int palette;
    double density; /* quante volte la tavolozza si ripete ogni 100 iterazioni */
    const char *output;
} options;

static void usage(const char *prog)
{
    printf("Uso: %s [opzioni]\n"
           "  -x RE      parte reale del centro          (default -0.75)\n"
           "  -y IM      parte immaginaria del centro    (default 0)\n"
           "  -w LARGH   larghezza della vista           (default 3.0)\n"
           "  -i N       iterazioni massime              (default: in base allo zoom)\n"
           "  -s WxH     dimensione dell'immagine        (default 240x240, il display del Pico)\n"
           "  -p N       tavolozza:",
           prog);
    for (int i = 0; i < PALETTE_COUNT; i++) {
        printf(" %d=%s", i, palette_name(i));
    }
    printf("\n"
           "  -d DENS    ripetizioni della tavolozza ogni 100 iterazioni (default 3)\n"
           "  -o FILE    file di uscita, .bmp o .ppm     (default out/mandelbrot.bmp)\n");
}

/* Restituisce 0 se le opzioni sono valide, -1 altrimenti. */
static int parse_options(int argc, char **argv, options *opt)
{
    for (int i = 1; i < argc; i++) {
        const char *flag = argv[i];
        if (strcmp(flag, "-h") == 0) {
            return -1;
        }
        if (flag[0] != '-' || flag[1] == '\0' || flag[2] != '\0' || i + 1 >= argc) {
            fprintf(stderr, "Opzione non valida o senza valore: %s\n", flag);
            return -1;
        }
        const char *value = argv[++i];

        switch (flag[1]) {
        case 'x': opt->view.center_re = atof(value); break;
        case 'y': opt->view.center_im = atof(value); break;
        case 'w': opt->view.width = atof(value); break;
        case 'i': opt->view.max_iter = atoi(value); break;
        case 'p': opt->palette = atoi(value); break;
        case 'd': opt->density = atof(value); break;
        case 'o': opt->output = value; break;
        case 's':
            if (sscanf(value, "%dx%d", &opt->img_w, &opt->img_h) != 2) {
                fprintf(stderr, "Dimensione non valida: %s (atteso WxH)\n", value);
                return -1;
            }
            break;
        default:
            fprintf(stderr, "Opzione sconosciuta: %s\n", flag);
            return -1;
        }
    }

    if (opt->view.width <= 0.0 || opt->img_w <= 0 || opt->img_h <= 0 ||
        opt->img_w > 16384 || opt->img_h > 16384) {
        fprintf(stderr, "Larghezza della vista e dimensioni devono essere positive "
                        "(immagine al massimo 16384x16384)\n");
        return -1;
    }
    if (palette_name(opt->palette) == NULL) {
        fprintf(stderr, "Tavolozza inesistente: %d\n", opt->palette);
        return -1;
    }
    if (opt->view.max_iter <= 0) {
        opt->view.max_iter = fractal_auto_iter(opt->view.width);
    }
    return 0;
}

static void render(const options *opt, uint8_t *pixels)
{
    for (int py = 0; py < opt->img_h; py++) {
        for (int px = 0; px < opt->img_w; px++) {
            double c_re, c_im;
            fractal_pixel_to_point(&opt->view, opt->img_w, opt->img_h,
                                   px, py, &c_re, &c_im);

            double n = mandelbrot_smooth(c_re, c_im, opt->view.max_iter);

            rgb color = {0, 0, 0}; /* interno dell'insieme: nero */
            if (n != FRACTAL_INSIDE) {
                color = palette_color(opt->palette, n * opt->density / 100.0);
            }

            uint8_t *p = pixels + ((size_t)py * (size_t)opt->img_w + (size_t)px) * 3;
            p[0] = color.r;
            p[1] = color.g;
            p[2] = color.b;
        }
    }
}

int main(int argc, char **argv)
{
    options opt = {
        .view = {.center_re = -0.75, .center_im = 0.0, .width = 3.0, .max_iter = 0},
        .img_w = 240,
        .img_h = 240,
        .palette = 0,
        .density = 3.0,
        .output = "out/mandelbrot.bmp",
    };

    if (parse_options(argc, argv, &opt) != 0) {
        usage(argv[0]);
        return 1;
    }

    uint8_t *pixels = malloc((size_t)opt.img_w * (size_t)opt.img_h * 3);
    if (pixels == NULL) {
        fprintf(stderr, "Memoria insufficiente\n");
        return 1;
    }

    render(&opt, pixels);
    int result = image_write(opt.output, pixels, opt.img_w, opt.img_h);
    free(pixels);
    if (result != 0) {
        return 1;
    }

    printf("%s: %dx%d, centro (%.12g, %.12g), larghezza %.6g, %d iterazioni, tavolozza %s\n",
           opt.output, opt.img_w, opt.img_h, opt.view.center_re, opt.view.center_im,
           opt.view.width, opt.view.max_iter, palette_name(opt.palette));
    return 0;
}
