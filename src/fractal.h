/*
 * Nucleo di calcolo: famiglie, viste e colori. Non dipende dalla
 * piattaforma: è lo stesso nel simulatore e sul Pico.
 */
#ifndef FRACTAL_H
#define FRACTAL_H

#include <stdint.h>

#define PALETTE_COUNT 3

/* Iterazioni di z = z² + c da z = 0 prima che |z| > 2; max_iter se non esce. */
int mandelbrot(double c_re, double c_im, int max_iter);

enum {
    FAMILY_MANDELBROT,   /* z² + c */
    FAMILY_BURNING_SHIP, /* |re z| e |im z| prima del quadrato */
    FAMILY_TRICORN,      /* coniugato di z al quadrato */
    FAMILY_MULTIBROT3,   /* z³ + c */
    FAMILY_MULTIBROT4,   /* z⁴ + c */
    FAMILY_HEART,        /* |re z| nel prodotto */
    FAMILY_BUFFALO,      /* valore assoluto delle due parti di z² */
    FAMILY_INVERSE,      /* z² + 1/c */
    FAMILY_CUSTOM,       /* da personalizzare, in fractal_loops.h */
    FAMILY_COUNT
};

/*
 * CATALOGO: il pixel è c, z parte da 0 (piano dei parametri).
 * FIGURA:   il pixel è z di partenza, c è fissa (piano dinamico).
 */
enum { MODE_CATALOG, MODE_FIGURE };

typedef struct {
    double center_re;
    double center_im;
    double width;     /* larghezza della vista nel piano */
    int palette;
    int family;       /* FAMILY_* */
    int mode;         /* MODE_* */
    double k_re;      /* costante della figura */
    double k_im;
    double k_width;   /* larghezza della vista quando k è stata scelta; 0 = di partenza */
    int has_saved;    /* vista del catalogo da cui si è entrati nella figura */
    double saved_re;
    double saved_im;
    double saved_width;
} fractal_view;

/* Vista di partenza della famiglia; non cambia la tavolozza. */
void fractal_view_start(fractal_view *v, int family);

void fractal_view_next_family(fractal_view *v);

/* Catalogo -> figura della c al centro; figura -> catalogo di partenza. */
void fractal_view_toggle_mode(fractal_view *v);

/* Vista di partenza, senza cambiare famiglia né modo. */
void fractal_view_reset(fractal_view *v);

const char *fractal_family_name(const fractal_view *v);
const char *fractal_mode_name(const fractal_view *v);

/* Da chiamare prima di calcolare una vista: prepara l'orbita di riferimento
 * del calcolo perturbativo, se serve. */
void fractal_prepare(const fractal_view *v, int max_iter);

/*
 * Iterazioni per il pixel (p_re, p_im) della vista. float sopra
 * fractal_float_limit; sotto, calcolo perturbativo per il catalogo del
 * Mandelbrot e double per il resto.
 */
int fractal_iterate(const fractal_view *v, double p_re, double p_im, int max_iter);

/* Larghezza sotto cui si passa a double (1e30: sempre double, 0: sempre float). */
extern double fractal_float_limit;

/* 0 disattiva il calcolo perturbativo. */
extern int fractal_use_reference;

/* Tetto di iterazioni per una vista larga width. */
int fractal_auto_iter(double width);

/* Colore RGB565 per n iterazioni; nero se n == max_iter. */
uint16_t fractal_color(int n, int max_iter, int palette);

#endif
