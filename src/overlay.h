/*
 * Le informazioni disegnate sopra l'immagine: il mirino al centro e il
 * valore della costante. Non dipende né dal PC né dal Pico: scrive in
 * un'immagine RGB565 qualsiasi.
 */
#ifndef OVERLAY_H
#define OVERLAY_H

#include <stdint.h>

#include "fractal.h"

/*
 * Disegna su `image` (larga `width` e alta `height` pixel):
 *   - in alto, la costante c: nel catalogo è il punto al centro, cioè
 *     quella che si sceglierebbe premendo Y; nella figura è quella in uso.
 *     Prima riga la parte reale, seconda la parte immaginaria (con la i);
 *   - nel catalogo, un mirino al centro dello schermo.
 * Va chiamata su una copia dell'immagine, perché ci scrive sopra.
 */
void overlay_draw(uint16_t *image, int width, int height, const fractal_view *v);

#endif
