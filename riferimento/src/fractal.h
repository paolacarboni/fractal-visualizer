/*
 * Nucleo di calcolo dei frattali.
 *
 * Questo file e fractal.c non dipendono dal PC: niente file, niente
 * stampa a video. Sono la parte che verrà portata sul Pico 2.
 */
#ifndef FRACTAL_H
#define FRACTAL_H

/* Valore restituito per i punti che appartengono all'insieme. */
#define FRACTAL_INSIDE (-1.0)

/*
 * Quadrato del raggio di fuga. Per decidere se un punto è fuori basta
 * |z| > 2, ma un raggio più grande rende più liscio il conteggio continuo.
 */
#define FRACTAL_BAILOUT2 64.0

/* La vista: quale rettangolo del piano complesso finisce nell'immagine. */
typedef struct {
    double center_re; /* parte reale del centro */
    double center_im; /* parte immaginaria del centro */
    double width;     /* larghezza della vista nel piano complesso */
    int max_iter;     /* numero massimo di iterazioni */
} fractal_view;

/*
 * Itera z = z*z + c partendo da z = 0.
 * Restituisce FRACTAL_INSIDE se il punto non esce entro max_iter,
 * altrimenti il conteggio continuo (frazionario) delle iterazioni.
 */
double mandelbrot_smooth(double c_re, double c_im, int max_iter);

/*
 * Numero di iterazioni consigliato per una vista larga `width`:
 * cresce con lo zoom, altrimenti i dettagli in profondità si impastano.
 */
int fractal_auto_iter(double width);

/*
 * Converte un pixel nel punto corrispondente del piano complesso.
 * L'asse immaginario cresce verso l'alto, come nei grafici.
 */
void fractal_pixel_to_point(const fractal_view *view, int img_w, int img_h,
                            int px, int py, double *c_re, double *c_im);

#endif
