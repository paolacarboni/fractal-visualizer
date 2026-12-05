#include "palette.h"

#include <math.h>
#include <stddef.h>

#define TWO_PI 6.283185307179586

/*
 * Tavolozza a coseni: ogni canale vale
 *     base + amp * cos(2*pi * (freq * t + phase))
 * Cambiando le fasi dei tre canali si ottengono tavolozze molto diverse
 * con quattro numeri per canale e nessuna tabella in memoria.
 */
typedef struct {
    const char *name;
    double base[3];
    double amp[3];
    double freq[3];
    double phase[3];
} cosine_palette;

static const cosine_palette PALETTES[PALETTE_COUNT] = {
    {"oceano",
     {0.5, 0.5, 0.5}, {0.5, 0.5, 0.5}, {1.0, 1.0, 1.0}, {0.50, 0.60, 0.70}},
    {"fuoco",
     {0.5, 0.5, 0.5}, {0.5, 0.5, 0.5}, {1.0, 1.0, 0.5}, {0.80, 0.90, 0.30}},
    {"arcobaleno",
     {0.5, 0.5, 0.5}, {0.5, 0.5, 0.5}, {1.0, 1.0, 1.0}, {0.00, 0.33, 0.67}},
};

const char *palette_name(int index)
{
    if (index < 0 || index >= PALETTE_COUNT) {
        return NULL;
    }
    return PALETTES[index].name;
}

static uint8_t to_byte(double v)
{
    if (v < 0.0) {
        v = 0.0;
    }
    if (v > 1.0) {
        v = 1.0;
    }
    return (uint8_t)(v * 255.0 + 0.5);
}

rgb palette_color(int index, double t)
{
    if (index < 0 || index >= PALETTE_COUNT) {
        index = 0;
    }
    const cosine_palette *p = &PALETTES[index];

    double ch[3];
    for (int i = 0; i < 3; i++) {
        ch[i] = p->base[i] +
                p->amp[i] * cos(TWO_PI * (p->freq[i] * t + p->phase[i]));
    }

    rgb color = {to_byte(ch[0]), to_byte(ch[1]), to_byte(ch[2])};
    return color;
}
