/*
 * Nucleo di calcolo: la matematica del frattale e i colori.
 *
 * Qui dentro non c'è niente che dipenda dal PC (niente finestre, niente
 * file): è la parte che verrà portata così com'è sul Pico.
 */
#ifndef FRACTAL_H
#define FRACTAL_H

#include <stdint.h>

/* Quante tavolozze di colori sono disponibili. */
#define PALETTE_COUNT 3

/*
 * Ripete z = z*z + c partendo da z = 0.
 * Restituisce quante iterazioni servono perché z esca dal cerchio di
 * raggio 2, oppure max_iter se non esce mai (il punto è dentro).
 */
int mandelbrot(double c_re, double c_im, int max_iter);

/*
 * Le famiglie di frattali. Ogni famiglia è una formula che si ripete,
 * del tipo "nuovo z = qualcosa(z) + costante".
 */
enum {
    FAMILY_MANDELBROT,   /* z² + c */
    FAMILY_BURNING_SHIP, /* valore assoluto di z prima del quadrato */
    FAMILY_TRICORN,      /* z coniugato prima del quadrato */
    FAMILY_MULTIBROT3,   /* z³ + c */
    FAMILY_MULTIBROT4,   /* z⁴ + c */
    FAMILY_HEART,        /* valore assoluto solo su z_re, nel prodotto */
    FAMILY_BUFFALO,      /* valore assoluto sulle due parti di z² */
    FAMILY_INVERSE,      /* z² + 1/c */
    FAMILY_CUSTOM,       /* la formula da personalizzare, in fractal.c */
    FAMILY_COUNT
};

/*
 * Ogni famiglia si può guardare in due modi.
 *
 *   CATALOGO  ogni punto dello schermo è una costante diversa, e z parte
 *             sempre da zero. È la mappa di tutte le figure della
 *             famiglia: il Mandelbrot è il catalogo di z² + c.
 *   FIGURA    la costante è una sola, fissa, e ogni punto dello schermo è
 *             un diverso z di partenza. È una delle figure elencate dal
 *             catalogo: per z² + c sono le Julia.
 */
enum { MODE_CATALOG, MODE_FIGURE };

/*
 * La vista: che cosa si sta guardando e da dove. È la stessa nel
 * simulatore e sul Pico.
 */
typedef struct {
    double center_re; /* centro, parte reale (x) */
    double center_im; /* centro, parte immaginaria (y) */
    double width;     /* larghezza della vista nel piano */
    int palette;
    int family;       /* una delle FAMILY_* */
    int mode;         /* MODE_CATALOG oppure MODE_FIGURE */
    double k_re;      /* la costante della figura */
    double k_im;
    /* Larghezza della vista nel momento in cui k è stata scelta: dice con
     * quante cifre ha senso mostrarla. Zero = valore di partenza. */
    double k_width;
    /* Il punto del catalogo da cui si è entrati nella figura: serve a
     * tornarci, per scegliere un punto vicino. */
    int has_saved;
    double saved_re;
    double saved_im;
    double saved_width;
} fractal_view;

/* Mette la vista sulla famiglia indicata, nel suo modo e punto di partenza.
 * Non tocca la tavolozza. */
void fractal_view_start(fractal_view *v, int family);

/* Passa alla famiglia successiva. */
void fractal_view_next_family(fractal_view *v);

/*
 * Passa da catalogo a figura e viceversa. Entrando nella figura, la sua
 * costante diventa il centro della vista: è la figura "di quel punto".
 * Tornando al catalogo si ritrova il punto da cui si era partiti.
 */
void fractal_view_toggle_mode(fractal_view *v);

/* Riporta la vista al punto di partenza, senza cambiare famiglia né modo. */
void fractal_view_reset(fractal_view *v);

/* Nomi da mostrare: la famiglia ("Burning Ship") e il modo ("catalogo"). */
const char *fractal_family_name(const fractal_view *v);
const char *fractal_mode_name(const fractal_view *v);

/*
 * Da chiamare una volta prima di calcolare i punti di una vista, con il
 * numero di iterazioni che si userà. Prepara ciò che serve a tutti i
 * punti: in profondità, per il Mandelbrot, calcola la successione del
 * punto al centro, a cui gli altri punti si appoggiano.
 */
void fractal_prepare(const fractal_view *v, int max_iter);

/*
 * Come mandelbrot(), ma per la famiglia e il modo della vista.
 * (p_re, p_im) è il punto dello schermo. Sceglie da sola come fare i
 * conti:
 *   - vista larga: in float, molto più veloce sul Pico;
 *   - vista stretta, catalogo del Mandelbrot: in float, calcolando solo
 *     lo scostamento dalla successione preparata da fractal_prepare();
 *   - vista stretta, tutto il resto: in double.
 */
int fractal_iterate(const fractal_view *v, double p_re, double p_im, int max_iter);

/*
 * La larghezza della vista sotto cui si passa da float a double.
 * Si può cambiare per fare esperimenti: con 1e30 si usa sempre double,
 * con 0 sempre float.
 */
extern double fractal_float_limit;

/* 1 = in profondità il Mandelbrot usa lo scostamento dal punto di
 * riferimento; 0 = usa il double, come le altre famiglie. Per esperimenti. */
extern int fractal_use_reference;

/*
 * Numero di iterazioni adatto a una vista larga `width`: più si zooma,
 * più iterazioni servono per distinguere i dettagli.
 */
int fractal_auto_iter(double width);

/*
 * Colore di un punto, dato il risultato di mandelbrot().
 * Il colore è in formato RGB565 (16 bit: 5 di rosso, 6 di verde, 5 di blu),
 * lo stesso del display del Pico.
 */
uint16_t fractal_color(int n, int max_iter, int palette);

#endif
