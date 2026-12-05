/*
 * Computation core: families, views and colours. Platform independent:
 * the same code runs in the simulator and on the Pico.
 */
#ifndef FRACTAL_H
#define FRACTAL_H

#include <stdint.h>

#define PALETTE_COUNT 3

/* Iterations of z = z² + c from z = 0 until |z| > 2; max_iter if it never escapes. */
int mandelbrot(double c_re, double c_im, int max_iter);

enum {
    FAMILY_MANDELBROT,   /* z² + c */
    FAMILY_BURNING_SHIP, /* |re z| and |im z| before squaring */
    FAMILY_TRICORN,      /* conjugate of z, squared */
    FAMILY_MULTIBROT3,   /* z³ + c */
    FAMILY_MULTIBROT4,   /* z⁴ + c */
    FAMILY_HEART,        /* |re z| in the product */
    FAMILY_BUFFALO,      /* absolute value of both parts of z² */
    FAMILY_INVERSE,      /* z² + 1/c */
    FAMILY_CUSTOM,       /* user-defined, in fractal_loops.h */
    FAMILY_COUNT
};

/*
 * CATALOG: the pixel is c, z starts at 0 (parameter plane).
 * FIGURE:  the pixel is the starting z, c is fixed (dynamical plane).
 */
enum { MODE_CATALOG, MODE_FIGURE };

typedef struct {
    double center_re;
    double center_im;
    double width;     /* view width in the complex plane */
    int palette;
    int family;       /* FAMILY_* */
    int mode;         /* MODE_* */
    double k_re;      /* figure constant */
    double k_im;
    double k_width;   /* view width when k was picked; 0 = default constant */
    int has_saved;    /* catalog view the figure was entered from */
    double saved_re;
    double saved_im;
    double saved_width;
} fractal_view;

/* Starting view of the family; keeps the palette. */
void fractal_view_start(fractal_view *v, int family);

void fractal_view_next_family(fractal_view *v);

/* Catalog -> figure of the c at the centre; figure -> catalog view it came from. */
void fractal_view_toggle_mode(fractal_view *v);

/* Starting view, same family and mode. */
void fractal_view_reset(fractal_view *v);

const char *fractal_family_name(const fractal_view *v);
const char *fractal_mode_name(const fractal_view *v);

/* Call before rendering a view: builds the perturbation reference orbit
 * when needed. */
void fractal_prepare(const fractal_view *v, int max_iter);

/*
 * Iterations for pixel (p_re, p_im) of the view. float above
 * fractal_float_limit; below it, perturbation for the Mandelbrot catalog
 * and double for everything else.
 */
int fractal_iterate(const fractal_view *v, double p_re, double p_im, int max_iter);

/* Width below which double is used (1e30: always double, 0: always float). */
extern double fractal_float_limit;

/* 0 disables perturbation rendering. */
extern int fractal_use_reference;

/* Iteration cap for a view of the given width. */
int fractal_auto_iter(double width);

/* RGB565 colour for n iterations; black when n == max_iter. */
uint16_t fractal_color(int n, int max_iter, int palette);

#endif
