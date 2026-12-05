/* Crosshair and value of c drawn over an RGB565 image. */
#ifndef OVERLAY_H
#define OVERLAY_H

#include <stdint.h>

#include "fractal.h"

/* Value of c at the top and, in the catalog, a crosshair at the centre. Draws into image. */
void overlay_draw(uint16_t *image, int width, int height, const fractal_view *v);

#endif
