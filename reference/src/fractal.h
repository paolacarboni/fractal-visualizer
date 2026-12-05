/*
 * Fractal computation core. Platform independent: no files, no console
 * output, so it can be ported to the Pico 2 unchanged.
 */
#ifndef FRACTAL_H
#define FRACTAL_H

/* Returned for points that belong to the set. */
#define FRACTAL_INSIDE (-1.0)

/*
 * Squared escape radius. |z| > 2 is enough to decide escape; a larger
 * radius makes the smooth iteration count smoother.
 */
#define FRACTAL_BAILOUT2 64.0

/* Region of the complex plane mapped to the image. */
typedef struct {
    double center_re;
    double center_im;
    double width;     /* view width in the complex plane */
    int max_iter;
} fractal_view;

/*
 * Iterates z = z*z + c from z = 0. Returns FRACTAL_INSIDE if the point does
 * not escape within max_iter, otherwise the smooth (fractional) count.
 */
double mandelbrot_smooth(double c_re, double c_im, int max_iter);

/* Iteration cap for a view of the given width; grows with zoom. */
int fractal_auto_iter(double width);

/* Pixel to complex-plane point; the imaginary axis points up. */
void fractal_pixel_to_point(const fractal_view *view, int img_w, int img_h,
                            int px, int py, double *c_re, double *c_im);

#endif
