/*
 * Banco di prova: calcola alcune viste fisse, grandi come il display del
 * Pico, e per ognuna stampa
 *   - il tempo impiegato (il migliore di alcune ripetizioni);
 *   - quanti punti risultano dentro l'insieme;
 *   - un'impronta di tutti i risultati: se cambia anche un solo punto,
 *     cambia l'impronta.
 *
 * Serve a controllare che un'ottimizzazione di mandelbrot() renda il
 * calcolo più veloce senza cambiare l'immagine.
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
    {"vista iniziale",          -0.75,     0.0,      3.0},
    {"bulbo in alto (per. 3)",  -0.125,    0.745,    0.3},
    {"bulbo a sinistra (p. 4)", -1.31,     0.0,      0.15},
    {"mini Mandelbrot",         -1.7549,   0.0,      0.05},
    {"valle dei cavallucci",    -0.745,    0.113,    0.005},
};
#define VIEW_COUNT (sizeof VIEWS / sizeof VIEWS[0])

static double now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

/* Calcola tutta la vista; restituisce l'impronta e conta i punti dentro. */
static uint32_t compute(const view *v, int max_iter, int *inside)
{
    uint32_t hash = 2166136261u; /* FNV-1a */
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

/* Con un numero come argomento (./bench 2000) si forza quel tetto di
 * iterazioni su tutte le viste, per simulare gli zoom profondi. */
int main(int argc, char **argv)
{
    int forced_iter = argc > 1 ? atoi(argv[1]) : 0;

    printf("%-26s %5s %8s %9s  %s\n", "vista", "iter", "dentro", "ms", "impronta");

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
