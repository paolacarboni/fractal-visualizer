#include "fractal.h"

#include <math.h>

#define TWO_PI 6.283185307179586

/* Iterazioni dopo cui la tavolozza ricomincia. */
#define PALETTE_PERIOD 40

/* Punto nella cardioide principale o nel bulbo di periodo 2. */
static int in_main_bulbs(double c_re, double c_im)
{
    double im2 = c_im * c_im;

    double x = c_re - 0.25;
    double q = x * x + im2;
    if (q * (q + x) <= 0.25 * im2) {
        return 1;
    }

    double x1 = c_re + 1.0;
    return x1 * x1 + im2 <= 0.0625;
}

/*
 * Controllo dei cicli: z viene salvato alle iterazioni 8, 16, 32, ...;
 * se torna esattamente uguale al valore salvato, l'orbita è periodica.
 */
int mandelbrot(double c_re, double c_im, int max_iter)
{
    if (in_main_bulbs(c_re, c_im)) {
        return max_iter;
    }

    double z_re = 0.0;
    double z_im = 0.0;
    double saved_re = 0.0;
    double saved_im = 0.0;
    int next_photo = 8;

    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > 4.0) {
            return n;
        }

        double z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0 * z_re * z_im + c_im;
        z_re = z_re_new;

        if (z_re == saved_re && z_im == saved_im) {
            return max_iter;
        }
        if (n == next_photo) {
            saved_re = z_re;
            saved_im = z_im;
            next_photo *= 2;
        }
    }

    return max_iter;
}

/* mandelbrot() in float. */
static int mandelbrot_f(float c_re, float c_im, int max_iter)
{
    float im2 = c_im * c_im;
    float x = c_re - 0.25f;
    float q = x * x + im2;
    float x1 = c_re + 1.0f;
    if (q * (q + x) <= 0.25f * im2 || x1 * x1 + im2 <= 0.0625f) {
        return max_iter;
    }

    float z_re = 0.0f;
    float z_im = 0.0f;
    float saved_re = 0.0f;
    float saved_im = 0.0f;
    int next_photo = 8;

    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > 4.0f) {
            return n;
        }
        float z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0f * z_re * z_im + c_im;
        z_re = z_re_new;

        if (z_re == saved_re && z_im == saved_im) {
            return max_iter;
        }
        if (n == next_photo) {
            saved_re = z_re;
            saved_im = z_im;
            next_photo *= 2;
        }
    }
    return max_iter;
}

/* ------------------------------------------------ calcolo perturbativo
 *
 * L'orbita Z del centro della vista si calcola una volta in double; per
 * ogni pixel si itera in float solo lo scostamento d = z - Z:
 *
 *   d' = 2·Z·d + d² + dc      (dc = pixel - centro)
 */
#define REF_MAX 4096

static struct {
    int valid;
    int length;       /* indice dell'ultimo valore memorizzato */
    double c_re;
    double c_im;
    float re[REF_MAX + 1];
    float im[REF_MAX + 1];
} ref;

int fractal_use_reference = 1;

/* Orbita di riferimento fino al primo valore fuori dal cerchio, incluso. */
static void reference_build(double c_re, double c_im, int max_iter)
{
    double z_re = 0.0;
    double z_im = 0.0;
    int m = 0;

    for (;;) {
        ref.re[m] = (float)z_re;
        ref.im[m] = (float)z_im;
        if (m == max_iter || z_re * z_re + z_im * z_im > 4.0) {
            break;
        }
        double z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0 * z_re * z_im + c_im;
        z_re = z_re_new;
        m++;
    }
    ref.length = m;
    ref.c_re = c_re;
    ref.c_im = c_im;
}

/*
 * Rebasing: quando |z| < |d| o l'orbita di riferimento è finita, d prende
 * il valore di z e si riparte da Z[0] = 0.
 */
static int mandelbrot_from_reference(double c_re, double c_im, int max_iter)
{
    if (in_main_bulbs(c_re, c_im)) {
        return max_iter;
    }

    float dc_re = (float)(c_re - ref.c_re);
    float dc_im = (float)(c_im - ref.c_im);
    float d_re = 0.0f;
    float d_im = 0.0f;
    int m = 0;

    for (int n = 1; n < max_iter; n++) {
        float big_re = ref.re[m];
        float big_im = ref.im[m];
        float d_re_new = 2.0f * (big_re * d_re - big_im * d_im)
                         + d_re * d_re - d_im * d_im + dc_re;
        d_im = 2.0f * (big_re * d_im + big_im * d_re) + 2.0f * d_re * d_im + dc_im;
        d_re = d_re_new;
        m++;

        float z_re = ref.re[m] + d_re;
        float z_im = ref.im[m] + d_im;
        float z2 = z_re * z_re + z_im * z_im;
        if (z2 > 4.0f) {
            return n;
        }

        if (z2 < d_re * d_re + d_im * d_im || m == ref.length) {
            d_re = z_re;
            d_im = z_im;
            m = 0;
        }
    }
    return max_iter;
}

/* ------------------------------------------------------------ famiglie */

#define REAL       double
#define NAME(x)    x##_d
#define R(x)       (x)
#define ABS(x)     fabs(x)
#define MANDELBROT mandelbrot
#include "fractal_loops.h"
#undef REAL
#undef NAME
#undef R
#undef ABS
#undef MANDELBROT

#define REAL       float
#define NAME(x)    x##_f
#define R(x)       ((float)(x))
#define ABS(x)     fabsf(x)
#define MANDELBROT mandelbrot_f
#include "fractal_loops.h"
#undef REAL
#undef NAME
#undef R
#undef ABS
#undef MANDELBROT

static const struct {
    const char *name;
    int flip;             /* 1 = capovolta in verticale */
    int start_mode;
    double catalog_re;    /* vista di partenza del catalogo */
    double catalog_im;
    double catalog_width;
    double figure_width;  /* larghezza di partenza della figura, centrata in 0 */
    double k_re;          /* costante della figura se si parte da lì */
    double k_im;
} FAMILIES[FAMILY_COUNT] = {
    [FAMILY_MANDELBROT]   = {"Mandelbrot",      0, MODE_CATALOG, -0.75, 0.0,  3.0, 3.4, 0.0,  0.0},
    [FAMILY_BURNING_SHIP] = {"Burning Ship",    1, MODE_CATALOG, -0.45, 0.5,  3.6, 3.6, 0.0,  0.0},
    [FAMILY_TRICORN]      = {"Tricorn",         0, MODE_CATALOG, -0.3,  0.0,  4.2, 3.6, 0.0,  0.0},
    [FAMILY_MULTIBROT3]   = {"Multibrot 3",     0, MODE_CATALOG,  0.0,  0.0,  3.0, 3.0, 0.0,  0.0},
    [FAMILY_MULTIBROT4]   = {"Multibrot 4",     0, MODE_CATALOG,  0.0,  0.0,  3.0, 3.0, 0.0,  0.0},
    [FAMILY_HEART]        = {"Cuore",           0, MODE_CATALOG, -0.3,  0.0,  4.0, 3.6, 0.0,  0.0},
    [FAMILY_BUFFALO]      = {"Bufalo",          1, MODE_CATALOG, -0.85, 0.55, 3.2, 3.6, 0.0,  0.0},
    [FAMILY_INVERSE]      = {"Inverso",         0, MODE_CATALOG,  1.4,  0.0,  5.6, 3.4, 0.0,  0.0},
    [FAMILY_CUSTOM]       = {"Personalizzata",  0, MODE_CATALOG, -0.6,  0.0,  3.6, 3.6, 0.0,  0.0},
};

void fractal_view_reset(fractal_view *v)
{
    if (v->mode == MODE_CATALOG) {
        v->center_re = FAMILIES[v->family].catalog_re;
        v->center_im = FAMILIES[v->family].catalog_im;
        v->width = FAMILIES[v->family].catalog_width;
    } else {
        v->center_re = 0.0;
        v->center_im = 0.0;
        v->width = FAMILIES[v->family].figure_width;
    }
}

void fractal_view_start(fractal_view *v, int family)
{
    v->family = family;
    v->mode = FAMILIES[family].start_mode;
    v->k_re = FAMILIES[family].k_re;
    v->k_im = FAMILIES[family].k_im;
    v->k_width = 0.0;
    v->has_saved = 0;
    fractal_view_reset(v);
}

void fractal_view_next_family(fractal_view *v)
{
    fractal_view_start(v, (v->family + 1) % FAMILY_COUNT);
}

void fractal_view_toggle_mode(fractal_view *v)
{
    if (v->mode == MODE_CATALOG) {
        v->saved_re = v->center_re;
        v->saved_im = v->center_im;
        v->saved_width = v->width;
        v->has_saved = 1;

        v->k_re = v->center_re;
        v->k_im = v->center_im;
        v->k_width = v->width;
        v->mode = MODE_FIGURE;
        fractal_view_reset(v);
    } else {
        v->mode = MODE_CATALOG;
        if (v->has_saved) {
            v->center_re = v->saved_re;
            v->center_im = v->saved_im;
            v->width = v->saved_width;
        } else {
            fractal_view_reset(v);
        }
    }
}

const char *fractal_family_name(const fractal_view *v)
{
    return FAMILIES[v->family].name;
}

const char *fractal_mode_name(const fractal_view *v)
{
    return v->mode == MODE_CATALOG ? "catalogo" : "figura";
}

/* A 1e-3 il passo tra due pixel è ancora circa 30 volte la precisione del float. */
double fractal_float_limit = 1e-3;

static int wants_reference(const fractal_view *v)
{
    return fractal_use_reference
           && v->family == FAMILY_MANDELBROT
           && v->mode == MODE_CATALOG
           && v->width <= fractal_float_limit;
}

void fractal_prepare(const fractal_view *v, int max_iter)
{
    ref.valid = 0;
    if (wants_reference(v) && max_iter <= REF_MAX) {
        reference_build(v->center_re, v->center_im, max_iter);
        ref.valid = 1;
    }
}

int fractal_iterate(const fractal_view *v, double p_re, double p_im, int max_iter)
{
    int flip = FAMILIES[v->family].flip;

    if (ref.valid && wants_reference(v)
        && ref.c_re == v->center_re && ref.c_im == v->center_im) {
        return mandelbrot_from_reference(p_re, p_im, max_iter);
    }

    if (v->width > fractal_float_limit) {
        return iterate_f(v->family, v->mode, flip, (float)p_re, (float)p_im,
                         (float)v->k_re, (float)v->k_im, max_iter);
    }
    return iterate_d(v->family, v->mode, flip, p_re, p_im, v->k_re, v->k_im, max_iter);
}

int fractal_auto_iter(double width)
{
    double zoom = 3.0 / width;
    if (zoom < 1.0) {
        zoom = 1.0;
    }
    /* +50 iterazioni a ogni raddoppio dello zoom */
    return 100 + (int)(50.0 * log2(zoom));
}

static uint16_t rgb565(int r, int g, int b)
{
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

/* Canale della tavolozza: coseno tra 0 e 255. */
static int wave(double t, double phase)
{
    return (int)(127.5 + 127.5 * cos(TWO_PI * (t + phase)));
}

uint16_t fractal_color(int n, int max_iter, int palette)
{
    if (n >= max_iter) {
        return 0;
    }

    /* Fasi di rosso, verde e blu per ogni tavolozza. */
    static const double PHASES[PALETTE_COUNT][3] = {
        {0.50, 0.60, 0.70}, /* oceano */
        {0.80, 0.90, 0.30}, /* fuoco */
        {0.00, 0.33, 0.67}, /* arcobaleno */
    };
    palette = palette % PALETTE_COUNT;

    /* I colori sono PALETTE_PERIOD per tavolozza: calcolati una volta. */
    static uint16_t table[PALETTE_COUNT][PALETTE_PERIOD];
    static int table_ready = 0;

    if (!table_ready) {
        for (int p = 0; p < PALETTE_COUNT; p++) {
            for (int i = 0; i < PALETTE_PERIOD; i++) {
                double t = (double)i / PALETTE_PERIOD;
                table[p][i] = rgb565(wave(t, PHASES[p][0]),
                                     wave(t, PHASES[p][1]),
                                     wave(t, PHASES[p][2]));
            }
        }
        table_ready = 1;
    }

    return table[palette][n % PALETTE_PERIOD];
}
