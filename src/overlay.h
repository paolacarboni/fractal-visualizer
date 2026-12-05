/* Mirino e valore di c sopra un'immagine RGB565. */
#ifndef OVERLAY_H
#define OVERLAY_H

#include <stdint.h>

#include "fractal.h"

/* Valore di c in alto e, nel catalogo, mirino al centro. Scrive su image. */
void overlay_draw(uint16_t *image, int width, int height, const fractal_view *v);

#endif
