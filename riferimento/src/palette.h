/*
 * Tavolozze: trasformano il conteggio continuo in un colore.
 * Anche questa parte è indipendente dal PC.
 */
#ifndef PALETTE_H
#define PALETTE_H

#include <stdint.h>

typedef struct {
    uint8_t r, g, b;
} rgb;

#define PALETTE_COUNT 3

/* Nome della tavolozza `index`, oppure NULL se non esiste. */
const char *palette_name(int index);

/*
 * Colore per il valore `t` nella tavolozza `index`.
 * La tavolozza è ciclica: t e t + 1 danno lo stesso colore.
 */
rgb palette_color(int index, double t);

#endif
