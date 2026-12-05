/*
 * Banco di prova sul Pico: quanto costa una iterazione di Mandelbrot, a
 * seconda di come è scritta. Non usa il display: stampa i tempi sulla
 * seriale USB e ricomincia, così basta aprire la porta per leggerli.
 *
 * Si confrontano, su un solo core e sulle stesse viste:
 *   - double / float    il tipo di numero usato nel ciclo
 *   - flash / RAM       dove sta il codice del ciclo
 *   - mandelbrot()      la funzione vera dell'esploratore, con le sue
 *                       scorciatoie (test dei bulbi, controllo dei cicli)
 */
#include <stdio.h>

#include "pico/stdlib.h"

#include "fractal.h"

#define GRID 120 /* lato della griglia di prova: un quarto del display */

typedef struct {
    const char *name;
    double center_re;
    double center_im;
    double width;
    int max_iter;
} bench_view;

static const bench_view VIEWS[] = {
    {"bulbo in alto (molto nero)", -0.125, 0.745, 0.3,   266},
    {"valle (poco nero)",          -0.745, 0.113, 0.005, 561},
};
#define VIEW_COUNT (sizeof VIEWS / sizeof VIEWS[0])

/* Il ciclo più semplice possibile, in double. */
static int plain_double(double c_re, double c_im, int max_iter)
{
    double z_re = 0.0, z_im = 0.0;
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > 4.0) {
            return n;
        }
        double z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0 * z_re * z_im + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/* Lo stesso, ma tenuto in RAM invece che nella memoria flash. */
static int __not_in_flash_func(plain_double_ram)(double c_re, double c_im, int max_iter)
{
    double z_re = 0.0, z_im = 0.0;
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > 4.0) {
            return n;
        }
        double z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0 * z_re * z_im + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/* Lo stesso ciclo in float. */
static int plain_float(double c_re_d, double c_im_d, int max_iter)
{
    float c_re = (float)c_re_d, c_im = (float)c_im_d;
    float z_re = 0.0f, z_im = 0.0f;
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > 4.0f) {
            return n;
        }
        float z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0f * z_re * z_im + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

static int __not_in_flash_func(plain_float_ram)(double c_re_d, double c_im_d, int max_iter)
{
    float c_re = (float)c_re_d, c_im = (float)c_im_d;
    float z_re = 0.0f, z_im = 0.0f;
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > 4.0f) {
            return n;
        }
        float z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0f * z_re * z_im + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/*
 * L'esploratore vero: fractal_iterate() sul catalogo del Mandelbrot,
 * forzando una volta i conti in float e una volta in double.
 */
static fractal_view explorer_view;

static int explorer_float(double c_re, double c_im, int max_iter)
{
    fractal_float_limit = 0.0; /* sempre float */
    return fractal_iterate(&explorer_view, c_re, c_im, max_iter);
}

static int explorer_double(double c_re, double c_im, int max_iter)
{
    fractal_float_limit = 1e30; /* sempre double */
    return fractal_iterate(&explorer_view, c_re, c_im, max_iter);
}

typedef int (*point_fn)(double, double, int);

static const struct {
    const char *name;
    point_fn fn;
} VARIANTS[] = {
    {"double, flash",      plain_double},
    {"double, RAM",        plain_double_ram},
    {"float, flash",       plain_float},
    {"float, RAM",         plain_float_ram},
    {"mandelbrot() vera",  mandelbrot},
    {"esploratore double", explorer_double},
    {"esploratore float",  explorer_float},
};
#define VARIANT_COUNT (sizeof VARIANTS / sizeof VARIANTS[0])

/*
 * Seconda prova: viste profonde, dove il float da solo non basta.
 * Si confronta il double con il calcolo per scostamento dal riferimento.
 */
static const bench_view DEEP_VIEWS[] = {
    {"spirale, larghezza 1e-9",  0.360240443437614, -0.641313061064803, 1e-9, 1674},
    {"valle, larghezza 1e-9",   -0.743643887037151,  0.131825904205330, 1e-9, 1674},
};
#define DEEP_COUNT (sizeof DEEP_VIEWS / sizeof DEEP_VIEWS[0])

static void measure_deep(void)
{
    for (size_t i = 0; i < DEEP_COUNT; i++) {
        const bench_view *b = &DEEP_VIEWS[i];
        fractal_view v = {0};
        fractal_view_start(&v, FAMILY_MANDELBROT);
        v.center_re = b->center_re;
        v.center_im = b->center_im;
        v.width = b->width;
        double step = v.width / GRID;
        printf("%s, %d iterazioni\n", b->name, b->max_iter);

        for (int use_reference = 0; use_reference <= 1; use_reference++) {
            fractal_float_limit = 1e-3;
            fractal_use_reference = use_reference;
            long long total = 0;
            int inside = 0;

            absolute_time_t start = get_absolute_time();
            fractal_prepare(&v, b->max_iter); /* il riferimento fa parte del costo */
            for (int py = 0; py < GRID; py++) {
                for (int px = 0; px < GRID; px++) {
                    int n = fractal_iterate(&v, v.center_re + (px - GRID / 2) * step,
                                            v.center_im - (py - GRID / 2) * step, b->max_iter);
                    total += n;
                    inside += n == b->max_iter;
                }
            }
            long ms = (long)(absolute_time_diff_us(start, get_absolute_time()) / 1000);

            printf("  %-18s %6ld ms  somma %9lld  dentro %5d\n",
                   use_reference ? "con riferimento" : "double", ms, total, inside);
        }
    }
    fractal_use_reference = 1;
}

int main(void)
{
    stdio_init_all();
    fractal_view_start(&explorer_view, FAMILY_MANDELBROT);

    while (true) {
        printf("\n=== inizio misura (griglia %dx%d, un core) ===\n", GRID, GRID);

        for (size_t i = 0; i < VIEW_COUNT; i++) {
            const bench_view *v = &VIEWS[i];
            double step = v->width / GRID;
            printf("%s, %d iterazioni\n", v->name, v->max_iter);

            for (size_t k = 0; k < VARIANT_COUNT; k++) {
                long long total = 0; /* somma dei risultati: sono le iterazioni fatte */
                int inside = 0;

                absolute_time_t start = get_absolute_time();
                for (int py = 0; py < GRID; py++) {
                    for (int px = 0; px < GRID; px++) {
                        double c_re = v->center_re + (px - GRID / 2) * step;
                        double c_im = v->center_im - (py - GRID / 2) * step;
                        int n = VARIANTS[k].fn(c_re, c_im, v->max_iter);
                        total += n;
                        inside += n == v->max_iter;
                    }
                }
                long ms = (long)(absolute_time_diff_us(start, get_absolute_time()) / 1000);

                printf("  %-18s %6ld ms  somma %9lld  dentro %5d\n",
                       VARIANTS[k].name, ms, total, inside);
            }
        }
        measure_deep();
        printf("=== fine misura ===\n");
        sleep_ms(1500);
    }
}
