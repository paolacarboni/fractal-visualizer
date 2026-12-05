/* Image file output (desktop only). */
#ifndef IMAGE_H
#define IMAGE_H

#include <stdint.h>

/*
 * Writes `pixels` (R, G, B bytes, rows top to bottom). Format from the
 * extension: .ppm or .bmp. Returns 0 on success, -1 on error.
 */
int image_write(const char *path, const uint8_t *pixels, int width, int height);

#endif
