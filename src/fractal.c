#include "fractal.h"

#include <math.h>

#define TWO_PI 6.283185307179586

/* Ogni quante iterazioni la tavolozza ricomincia da capo. */
#define PALETTE_PERIOD 40

/*
 * Le due zone più grandi dell'insieme, la cardioide e il cerchio alla sua
 * sinistra, si riconoscono con una formula. I punti lì dentro non escono
 * mai: senza questo test andrebbero iterati tutti fino a max_iter, che è
 * il caso più lento. Sul Pico fa una grande differenza.
 */
static int in_main_bulbs(double c_re, double c_im)
{
    double im2 = c_im * c_im;

    double x = c_re - 0.25;
    double q = x * x + im2;
    if (q * (q + x) <= 0.25 * im2) {
        return 1; /* cardioide */
    }

    double x1 = c_re + 1.0;
    return x1 * x1 + im2 <= 0.0625; /* cerchio di raggio 1/4 centrato in -1 */
}

int mandelbrot(double c_re, double c_im, int max_iter)
{
    if (in_main_bulbs(c_re, c_im)) {
        return max_iter;
    }

    double z_re = 0.0;
    double z_im = 0.0;

    /* TODO 1: dichiara qui le due variabili della fotografia,
     * saved_re e saved_im, di tipo double, con valore iniziale 0.0. */
    double saved_re = 0.0;
    double saved_im = 0.0;

    int next_photo = 8; 

    for (int n = 0; n < max_iter; n++) {
        /* Se z è uscito dal cerchio di raggio 2 (z_re² + z_im² > 4), il punto è fuori. */
        if (z_re * z_re + z_im * z_im > 4.0) {
            return n;
        }

        /* Nuovo z = z*z + c. z_im usa il vecchio z_re, per questo
         * il nuovo z_re passa da una variabile temporanea. */
        double z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0 * z_re * z_im + c_im;
        z_re = z_re_new;

        /* TODO 2: se il nuovo z è uguale alla fotografia (z_re uguale a
         * saved_re E z_im uguale a saved_im), il punto gira in tondo:
         * restituisci max_iter. */
        if (z_re == saved_re && z_im == saved_im){
            return max_iter;
        }

        /* TODO 3: se n vale next_photo, scatta la fotografia: copia z_re in
         * saved_re e z_im in saved_im. */
        if (n == next_photo) {
            saved_re = z_re;
            saved_im = z_im;
            next_photo *=2;
        }
    }

    return max_iter;
}

/*
 * La gemella di mandelbrot() in float: stesso test rapido dei due bulbi,
 * stesso controllo dei cicli, numeri più leggeri. Sul Pico è dieci volte
 * più veloce, ma ha solo 7 cifre: si usa finché la vista è larga.
 */
static int mandelbrot_f(float c_re, float c_im, int max_iter)
{
    /* Test rapido: cardioide e cerchio di raggio 1/4 centrato in -1. */
    float im2 = c_im * c_im;
    float x = c_re - 0.25f;
    float q = x * x + im2;
    float x1 = c_re + 1.0f;
    if (q * (q + x) <= 0.25f * im2 || x1 * x1 + im2 <= 0.0625f) {
        return max_iter;
    }

    float z_re = 0.0f;
    float z_im = 0.0f;
    float saved_re = 0.0f; /* la fotografia di z, per il controllo dei cicli */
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
            return max_iter; /* z gira in tondo: non uscirà mai */
        }
        if (n == next_photo) {
            saved_re = z_re;
            saved_im = z_im;
            next_photo *= 2;
        }
    }
    return max_iter;
}

/* ------------------------------------------- Mandelbrot in profondità
 *
 * Sotto una certa larghezza della vista i float non bastano più a
 * distinguere un punto dal vicino, e i double sul Pico sono lenti.
 * Il rimedio: a quello zoom tutti i punti dello schermo sono vicinissimi
 * tra loro, e le loro successioni si somigliano. Allora
 *
 *   1. si calcola UNA successione in double, quella del centro della
 *      vista (il "riferimento"), e la si tiene in memoria;
 *   2. per ogni altro punto si calcola solo lo SCOSTAMENTO d da quella.
 *
 * Se Z è la successione di riferimento e z = Z + d quella del punto,
 * sottraendo le due formule z² + c si ottiene la regola dello scostamento:
 *
 *   nuovo d = 2·Z·d + d² + dc      (dc = distanza del punto dal centro)
 *
 * d e dc sono numeri minuscoli, e per i numeri minuscoli il float ha
 * tutte le cifre che servono: si torna alla velocità del float.
 */
#define REF_MAX 4096 /* iterazioni massime del riferimento */

static struct {
    int valid;        /* 1 = il riferimento è pronto per la vista corrente */
    int length;       /* indice dell'ultimo valore memorizzato */
    double c_re;      /* il punto di riferimento: il centro della vista */
    double c_im;
    float re[REF_MAX + 1]; /* la sua successione: Z[0] = 0, Z[1] = c, ... */
    float im[REF_MAX + 1];
} ref;

int fractal_use_reference = 1;

/* Calcola in double la successione del punto (c_re, c_im) e la memorizza.
 * Si ferma al primo valore uscito dal cerchio, che viene tenuto. */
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
 * Il Mandelbrot calcolato per scostamento dal riferimento.
 *
 * C'è un caso delicato: lo scostamento deve restare piccolo rispetto al
 * valore vero z = Z + d. Quando non è più così (z è diventato più piccolo
 * di d, oppure il riferimento è finito) si "riparte": d prende il valore
 * intero di z e si ricomincia a leggere il riferimento dall'inizio. È
 * lecito perché il riferimento parte da Z[0] = 0, quindi all'inizio lo
 * scostamento è proprio z.
 */
static int mandelbrot_from_reference(double c_re, double c_im, int max_iter)
{
    if (in_main_bulbs(c_re, c_im)) {
        return max_iter;
    }

    float dc_re = (float)(c_re - ref.c_re); /* distanza dal riferimento */
    float dc_im = (float)(c_im - ref.c_im);
    float d_re = 0.0f;
    float d_im = 0.0f;
    int m = 0; /* a che punto siamo nella successione di riferimento */

    for (int n = 1; n < max_iter; n++) {
        /* nuovo d = 2·Z·d + d² + dc, con parte reale e immaginaria separate */
        float big_re = ref.re[m];
        float big_im = ref.im[m];
        float d_re_new = 2.0f * (big_re * d_re - big_im * d_im)
                         + d_re * d_re - d_im * d_im + dc_re;
        d_im = 2.0f * (big_re * d_im + big_im * d_re) + 2.0f * d_re * d_im + dc_im;
        d_re = d_re_new;
        m++;

        /* Il valore vero del punto: riferimento più scostamento. */
        float z_re = ref.re[m] + d_re;
        float z_im = ref.im[m] + d_im;
        float z2 = z_re * z_re + z_im * z_im;
        if (z2 > 4.0f) {
            return n;
        }

        /* Lo scostamento non è più piccolo, o il riferimento è finito:
         * si riparte dall'inizio del riferimento. */
        if (z2 < d_re * d_re + d_im * d_im || m == ref.length) {
            d_re = z_re;
            d_im = z_im;
            m = 0;
        }
    }
    return max_iter;
}

/* ------------------------------------------------------------ le famiglie
 *
 * I cicli delle famiglie sono in fractal_loops.h, che viene incluso due
 * volte: la prima produce le funzioni in double (nome_d), la seconda le
 * stesse funzioni in float (nome_f). Le spiegazioni sono in quel file.
 */
/* Prima inclusione: numeri double, precisi. */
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

/* Seconda inclusione: numeri float, veloci. */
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

/*
 * La scheda di ogni famiglia: nome, viste di partenza e da che modo si
 * comincia. Ogni figura sta in un punto diverso del piano e ha una sua
 * grandezza.
 */
static const struct {
    const char *name;
    int flip;          /* 1 = immagine capovolta in verticale, per vederla dritta */
    int start_mode;    /* da quale modo si parte */
    double catalog_re; /* vista di partenza del catalogo: centro... */
    double catalog_im;
    double catalog_width; /* ...e larghezza */
    double figure_width;  /* larghezza di partenza della figura (centro in 0) */
    double k_re;       /* costante della figura, se si parte da lì */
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
        /* Entro nella figura del punto che sto guardando, e mi segno
         * dov'ero per poterci tornare. */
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

/*
 * Sotto questa larghezza della vista i float non bastano più: due pixel
 * vicini avrebbero quasi lo stesso valore e l'immagine si sgranerebbe.
 * A 0.001 la distanza tra due pixel è ancora una trentina di volte la
 * precisione di un float. Dalla vista iniziale sono circa venti zoom.
 */
double fractal_float_limit = 1e-3;

/* Dice se per questa vista conviene calcolare per scostamento. */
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

    /* Il riferimento vale solo per la vista per cui è stato preparato. */
    if (ref.valid && wants_reference(v)
        && ref.c_re == v->center_re && ref.c_im == v->center_im) {
        /* Mandelbrot in profondità: scostamento dal riferimento. */
        return mandelbrot_from_reference(p_re, p_im, max_iter);
    }

    if (v->width > fractal_float_limit) {
        /* Vista larga: conti veloci. */
        return iterate_f(v->family, v->mode, flip, (float)p_re, (float)p_im,
                         (float)v->k_re, (float)v->k_im, max_iter);
    }
    /* Vista stretta: servono tutte le cifre. */
    return iterate_d(v->family, v->mode, flip, p_re, p_im, v->k_re, v->k_im, max_iter);
}

int fractal_auto_iter(double width)
{
    /* La vista iniziale è larga 3: lì lo zoom vale 1. */
    double zoom = 3.0 / width;
    if (zoom < 1.0) {
        zoom = 1.0;
    }
    /* 50 iterazioni in più ogni volta che lo zoom raddoppia. */
    return 100 + (int)(50.0 * log2(zoom));
}

/* Impacchetta tre canali 0..255 nei 16 bit del formato RGB565. */
static uint16_t rgb565(int r, int g, int b)
{
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

/*
 * Un canale della tavolozza: un coseno che oscilla tra 0 e 255.
 * `t` avanza con le iterazioni, `phase` sposta l'onda.
 */
static int wave(double t, double phase)
{
    return (int)(127.5 + 127.5 * cos(TWO_PI * (t + phase)));
}

uint16_t fractal_color(int n, int max_iter, int palette)
{
    /* I punti dentro l'insieme sono neri. */
    if (n >= max_iter) {
        return 0;
    }

    /*
     * Le tre onde (rosso, verde, blu) hanno fasi diverse: per questo,
     * mentre n cresce, il colore cambia invece di restare un grigio.
     * Ogni tavolozza è solo una terna di fasi diversa.
     */
    static const double PHASES[PALETTE_COUNT][3] = {
        {0.50, 0.60, 0.70}, /* oceano */
        {0.80, 0.90, 0.30}, /* fuoco */
        {0.00, 0.33, 0.67}, /* arcobaleno */
    };
    palette = palette % PALETTE_COUNT;

    /*
     * La tavolozza fa un giro completo ogni PALETTE_PERIOD iterazioni,
     * quindi ha solo PALETTE_PERIOD colori diversi. Li calcoliamo una
     * volta sola e li teniamo in una tabella: il coseno è lento, e sul
     * Pico chiamarlo tre volte per ogni pixel costerebbe secondi.
     */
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
