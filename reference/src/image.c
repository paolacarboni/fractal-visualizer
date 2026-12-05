#include "image.h"

#include <stdio.h>
#include <string.h>

/* Binary PPM: text header followed by RGB bytes. */
static int write_ppm(FILE *f, const uint8_t *pixels, int width, int height)
{
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    size_t count = (size_t)width * (size_t)height * 3;
    return fwrite(pixels, 1, count, f) == count ? 0 : -1;
}

/* Unsigned little-endian integer, as BMP requires. */
static void put_le(uint8_t *dst, uint32_t value, int bytes)
{
    for (int i = 0; i < bytes; i++) {
        dst[i] = (uint8_t)(value >> (8 * i));
    }
}

/*
 * Uncompressed 24-bit BMP: rows bottom to top, channels in B, G, R order,
 * each row padded to a multiple of 4 bytes.
 */
static int write_bmp(FILE *f, const uint8_t *pixels, int width, int height)
{
    int padding = (4 - (width * 3) % 4) % 4;
    uint32_t row_size = (uint32_t)(width * 3 + padding);
    uint32_t data_size = row_size * (uint32_t)height;

    uint8_t header[54] = {0};
    header[0] = 'B';
    header[1] = 'M';
    put_le(header + 2, 54 + data_size, 4); /* file size */
    put_le(header + 10, 54, 4);            /* pixel data offset */
    put_le(header + 14, 40, 4);            /* header size */
    put_le(header + 18, (uint32_t)width, 4);
    put_le(header + 22, (uint32_t)height, 4);
    put_le(header + 26, 1, 2);             /* planes */
    put_le(header + 28, 24, 2);            /* bits per pixel */
    put_le(header + 34, data_size, 4);

    if (fwrite(header, 1, sizeof header, f) != sizeof header) {
        return -1;
    }

    const uint8_t zeros[3] = {0, 0, 0};
    for (int y = height - 1; y >= 0; y--) {
        const uint8_t *row = pixels + (size_t)y * (size_t)width * 3;
        for (int x = 0; x < width; x++) {
            uint8_t bgr[3] = {row[x * 3 + 2], row[x * 3 + 1], row[x * 3]};
            if (fwrite(bgr, 1, 3, f) != 3) {
                return -1;
            }
        }
        if (padding > 0 && fwrite(zeros, 1, (size_t)padding, f) != (size_t)padding) {
            return -1;
        }
    }
    return 0;
}

int image_write(const char *path, const uint8_t *pixels, int width, int height)
{
    const char *ext = strrchr(path, '.');
    int is_ppm = ext != NULL && strcmp(ext, ".ppm") == 0;
    int is_bmp = ext != NULL && strcmp(ext, ".bmp") == 0;
    if (!is_ppm && !is_bmp) {
        fprintf(stderr, "Unsupported extension: use .ppm or .bmp\n");
        return -1;
    }

    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        perror(path);
        return -1;
    }

    int result = is_ppm ? write_ppm(f, pixels, width, height)
                        : write_bmp(f, pixels, width, height);
    if (fclose(f) != 0) {
        result = -1;
    }
    if (result != 0) {
        fprintf(stderr, "Write error on %s\n", path);
    }
    return result;
}
