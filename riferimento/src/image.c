#include "image.h"

#include <stdio.h>
#include <string.h>

/* PPM binario: intestazione di testo seguita dai byte RGB. */
static int write_ppm(FILE *f, const uint8_t *pixels, int width, int height)
{
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    size_t count = (size_t)width * (size_t)height * 3;
    return fwrite(pixels, 1, count, f) == count ? 0 : -1;
}

/* Scrive un intero senza segno in little endian, come richiede il BMP. */
static void put_le(uint8_t *dst, uint32_t value, int bytes)
{
    for (int i = 0; i < bytes; i++) {
        dst[i] = (uint8_t)(value >> (8 * i));
    }
}

/*
 * BMP a 24 bit non compresso. Particolarità del formato: le righe vanno
 * dal basso verso l'alto, i canali sono in ordine B, G, R e ogni riga è
 * riempita fino a un multiplo di 4 byte.
 */
static int write_bmp(FILE *f, const uint8_t *pixels, int width, int height)
{
    int padding = (4 - (width * 3) % 4) % 4;
    uint32_t row_size = (uint32_t)(width * 3 + padding);
    uint32_t data_size = row_size * (uint32_t)height;

    uint8_t header[54] = {0};
    header[0] = 'B';
    header[1] = 'M';
    put_le(header + 2, 54 + data_size, 4); /* dimensione del file */
    put_le(header + 10, 54, 4);            /* inizio dei pixel */
    put_le(header + 14, 40, 4);            /* dimensione dell'intestazione */
    put_le(header + 18, (uint32_t)width, 4);
    put_le(header + 22, (uint32_t)height, 4);
    put_le(header + 26, 1, 2);             /* piani */
    put_le(header + 28, 24, 2);            /* bit per pixel */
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
        fprintf(stderr, "Estensione non supportata: usa .ppm o .bmp\n");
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
        fprintf(stderr, "Errore di scrittura su %s\n", path);
    }
    return result;
}
