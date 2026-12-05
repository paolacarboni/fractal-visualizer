/* Test del nucleo di calcolo: si lanciano con `make test`. */
#include <math.h>
#include <stdio.h>

#include "fractal.h"
#include "palette.h"

static int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            printf("FALLITO %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            failures++;                                                 \
        }                                                               \
    } while (0)

static void test_inside_points(void)
{
    CHECK(mandelbrot_smooth(0.0, 0.0, 200) == FRACTAL_INSIDE);   /* cardioide */
    CHECK(mandelbrot_smooth(-1.0, 0.0, 200) == FRACTAL_INSIDE);  /* bulbo di periodo 2 */
    /* Bulbo di periodo 3: non coperto dal test rapido, deve arrivare a max_iter. */
    CHECK(mandelbrot_smooth(-0.12, 0.75, 500) == FRACTAL_INSIDE);
}

static void test_outside_points(void)
{
    double far = mandelbrot_smooth(2.0, 2.0, 200);
    double near = mandelbrot_smooth(0.26, 0.0, 200); /* appena fuori dalla cuspide */

    CHECK(far != FRACTAL_INSIDE);
    CHECK(near != FRACTAL_INSIDE);
    CHECK(far >= 0.0);
    /* Più un punto è vicino all'insieme, più iterazioni servono per uscire. */
    CHECK(near > far);
}

static void test_smooth_is_continuous(void)
{
    /* Due punti quasi coincidenti devono dare valori quasi uguali:
       con il conteggio intero ci sarebbero salti di 1. */
    double a = mandelbrot_smooth(0.5, 0.5, 200);
    double b = mandelbrot_smooth(0.5 + 1e-9, 0.5, 200);
    CHECK(fabs(a - b) < 1e-6);
}

static void test_auto_iter_grows_with_zoom(void)
{
    CHECK(fractal_auto_iter(3.0) == 100);
    CHECK(fractal_auto_iter(0.003) > fractal_auto_iter(3.0));
    CHECK(fractal_auto_iter(10.0) == 100); /* mai sotto il minimo */
}

static void test_pixel_to_point(void)
{
    fractal_view view = {.center_re = -0.75, .center_im = 0.1, .width = 3.0, .max_iter = 100};
    double re, im;

    /* Il pixel centrale corrisponde al centro della vista. */
    fractal_pixel_to_point(&view, 240, 240, 120, 120, &re, &im);
    CHECK(fabs(re - (-0.75)) < 1e-12);
    CHECK(fabs(im - 0.1) < 1e-12);

    /* Il bordo sinistro è a metà larghezza dal centro; in alto Im è maggiore. */
    fractal_pixel_to_point(&view, 240, 240, 0, 0, &re, &im);
    CHECK(fabs(re - (-2.25)) < 1e-12);
    CHECK(im > 0.1);
}

static void test_palette_is_cyclic(void)
{
    for (int i = 0; i < PALETTE_COUNT; i++) {
        rgb a = palette_color(i, 0.25);
        rgb b = palette_color(i, 2.25);
        CHECK(a.r == b.r && a.g == b.g && a.b == b.b);
        CHECK(palette_name(i) != NULL);
    }
    CHECK(palette_name(PALETTE_COUNT) == NULL);
}

int main(void)
{
    test_inside_points();
    test_outside_points();
    test_smooth_is_continuous();
    test_auto_iter_grows_with_zoom();
    test_pixel_to_point();
    test_palette_is_cyclic();

    if (failures > 0) {
        printf("%d controlli falliti\n", failures);
        return 1;
    }
    printf("Tutti i test passano\n");
    return 0;
}
