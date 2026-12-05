/*
 * Benchmark on fixed 240x240 views: best time over REPEATS runs,
 * percentage of interior points and an FNV-1a hash of the results, to
 * check that an optimisation does not change the image.
 * ./bench N forces N iterations on every view.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "fractal.h"

#define W 240
#define H 240
#define REPEATS 5

typedef struct {
    const char *name;
    double center_re;
    double center_im;
    double width;
} view;

static const view VIEWS[] = {
    {"starting view",           -0.75,     0.0,      3.0},
    {"top bulb (period 3)",     -0.125,    0.745,    0.3},
    {"left bulb (period 4)",    -1.31,     0.0,      0.15},
    {"mini Mandelbrot",         -1.7549,   0.0,      0.05},
    {"seahorse valley",         -0.745,    0.113,    0.005},
};
#define VIEW_COUNT (sizeof VIEWS / sizeof VIEWS[0])

static double now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

static uint32_t compute(const view *v, int max_iter, int *inside)
{
    uint32_t hash = 2166136261u;
    double step = v->width / W;
    *inside = 0;

    for (int py = 0; py < H; py++) {
        for (int px = 0; px < W; px++) {
            double c_re = v->center_re + (px - W / 2) * step;
            double c_im = v->center_im - (py - H / 2) * step;
            int n = mandelbrot(c_re, c_im, max_iter);

            if (n == max_iter) {
                (*inside)++;
            }
            hash = (hash ^ (uint32_t)n) * 16777619u;
        }
    }
    return hash;
}

int main(int argc, char **argv)
{
    int forced_iter = argc > 1 ? atoi(argv[1]) : 0;

    printf("%-26s %5s %8s %9s  %s\n", "view", "iter", "inside", "ms", "hash");

    for (size_t i = 0; i < VIEW_COUNT; i++) {
        const view *v = &VIEWS[i];
        int max_iter = forced_iter > 0 ? forced_iter : fractal_auto_iter(v->width);
        int inside = 0;
        uint32_t hash = 0;
        double best = 0.0;

        for (int r = 0; r < REPEATS; r++) {
            double start = now_ms();
            hash = compute(v, max_iter, &inside);
            double elapsed = now_ms() - start;
            if (r == 0 || elapsed < best) {
                best = elapsed;
            }
        }
        printf("%-26s %5d %7d%% %9.2f  %08x\n", v->name, max_iter,
               inside * 100 / (W * H), best, (unsigned)hash);
    }
    return 0;
}
