/*
 * fractal: renders a view of the Mandelbrot set to a file.
 *
 * Examples:
 *   ./fractal
 *   ./fractal -x -0.743643887 -y 0.131825904 -w 0.00005 -o out/spiral.bmp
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
    double density; /* palette repetitions per 100 iterations */
    const char *output;
} options;

static void usage(const char *prog)
{
    printf("Usage: %s [options]\n"
           "  -x RE      real part of the centre         (default -0.75)\n"
           "  -y IM      imaginary part of the centre    (default 0)\n"
           "  -w WIDTH   view width                      (default 3.0)\n"
           "  -i N       maximum iterations              (default: from zoom)\n"
           "  -s WxH     image size                      (default 240x240, the Pico display)\n"
           "  -p N       palette:",
           prog);
    for (int i = 0; i < PALETTE_COUNT; i++) {
        printf(" %d=%s", i, palette_name(i));
    }
    printf("\n"
           "  -d DENS    palette repetitions per 100 iterations (default 3)\n"
           "  -o FILE    output file, .bmp or .ppm       (default out/mandelbrot.bmp)\n");
}

/* Returns 0 if the options are valid, -1 otherwise. */
static int parse_options(int argc, char **argv, options *opt)
{
    for (int i = 1; i < argc; i++) {
        const char *flag = argv[i];
        if (strcmp(flag, "-h") == 0) {
            return -1;
        }
        if (flag[0] != '-' || flag[1] == '\0' || flag[2] != '\0' || i + 1 >= argc) {
            fprintf(stderr, "Invalid option or missing value: %s\n", flag);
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
                fprintf(stderr, "Invalid size: %s (expected WxH)\n", value);
                return -1;
            }
            break;
        default:
            fprintf(stderr, "Unknown option: %s\n", flag);
            return -1;
        }
    }

    if (opt->view.width <= 0.0 || opt->img_w <= 0 || opt->img_h <= 0 ||
        opt->img_w > 16384 || opt->img_h > 16384) {
        fprintf(stderr, "View width and image size must be positive "
                        "(image at most 16384x16384)\n");
        return -1;
    }
    if (palette_name(opt->palette) == NULL) {
        fprintf(stderr, "No such palette: %d\n", opt->palette);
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

            rgb color = {0, 0, 0}; /* inside the set: black */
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
        fprintf(stderr, "Out of memory\n");
        return 1;
    }

    render(&opt, pixels);
    int result = image_write(opt.output, pixels, opt.img_w, opt.img_h);
    free(pixels);
    if (result != 0) {
        return 1;
    }

    printf("%s: %dx%d, centre (%.12g, %.12g), width %.6g, %d iterations, palette %s\n",
           opt.output, opt.img_w, opt.img_h, opt.view.center_re, opt.view.center_im,
           opt.view.width, opt.view.max_iter, palette_name(opt.palette));
    return 0;
}
