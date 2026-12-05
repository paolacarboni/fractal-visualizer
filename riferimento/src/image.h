/*
 * Scrittura dell'immagine su file. Serve solo sul PC: sul Pico i pixel
 * andranno al display.
 */
#ifndef IMAGE_H
#define IMAGE_H

#include <stdint.h>

/*
 * Scrive `pixels` (3 byte R, G, B per pixel, righe dall'alto in basso).
 * Il formato dipende dall'estensione: .ppm oppure .bmp.
 * Restituisce 0 se va tutto bene, -1 in caso di errore.
 */
int image_write(const char *path, const uint8_t *pixels, int width, int height);

#endif
