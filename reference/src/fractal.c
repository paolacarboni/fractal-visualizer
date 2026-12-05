#include "fractal.h"

#include <math.h>

/*
 * Main cardioid and period-2 bulb: points inside are in the set. Testing
 * them in closed form avoids iterating them up to max_iter.
 */
static int in_main_bulbs(double c_re, double c_im)
{
    double im2 = c_im * c_im;

    double x = c_re - 0.25;
    double q = x * x + im2;
    if (q * (q + x) <= 0.25 * im2) {
        return 1; /* cardioid */
    }

    double x1 = c_re + 1.0;
    return x1 * x1 + im2 <= 0.0625; /* period-2 bulb */
}

double mandelbrot_smooth(double c_re, double c_im, int max_iter)
{
    if (in_main_bulbs(c_re, c_im)) {
        return FRACTAL_INSIDE;
    }

    double z_re = 0.0;
    double z_im = 0.0;

    for (int n = 0; n < max_iter; n++) {
        double re2 = z_re * z_re;
        double im2 = z_im * z_im;

        if (re2 + im2 > FRACTAL_BAILOUT2) {
            /*
             * Smooth count: n + 1 - log2(log|z|), with
             * log|z| = 0.5 * log(|z|^2) to avoid the square root.
             */
            double log_z = 0.5 * log(re2 + im2);
            return (double)n + 1.0 - log(log_z) / log(2.0);
        }

        /* (a + ib)^2 = (a^2 - b^2) + i(2ab) */
        z_im = 2.0 * z_re * z_im + c_im;
        z_re = re2 - im2 + c_re;
    }

    return FRACTAL_INSIDE;
}

int fractal_auto_iter(double width)
{
    /* 3.0 is the width of the full view: zoom = 1. */
    double zoom = 3.0 / width;
    if (zoom < 1.0) {
        zoom = 1.0;
    }
    return 100 + (int)(60.0 * log2(zoom));
}

void fractal_pixel_to_point(const fractal_view *view, int img_w, int img_h,
                            int px, int py, double *c_re, double *c_im)
{
    /* Same step on both axes: square pixels. */
    double step = view->width / (double)img_w;

    *c_re = view->center_re + ((double)px - 0.5 * (double)img_w) * step;
    *c_im = view->center_im - ((double)py - 0.5 * (double)img_h) * step;
}
