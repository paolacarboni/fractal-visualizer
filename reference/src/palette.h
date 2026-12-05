/* Palettes: map the smooth count to a colour. Platform independent. */
#ifndef PALETTE_H
#define PALETTE_H

#include <stdint.h>

typedef struct {
    uint8_t r, g, b;
} rgb;

#define PALETTE_COUNT 3

/* Name of palette `index`, or NULL if it does not exist. */
const char *palette_name(int index);

/* Colour for value t in palette `index`; periodic: t and t + 1 match. */
rgb palette_color(int index, double t);

#endif
