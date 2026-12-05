#include "overlay.h"

#include <math.h>
#include <stdio.h>

#define WHITE 0xFFFF
#define BLACK 0x0000

/* Font 5x7: un byte per riga, il bit 4 è la colonna 0. */
#define GLYPH_W 5
#define GLYPH_H 7
#define SCALE   2
#define CHAR_STEP ((GLYPH_W + 1) * SCALE)
#define LINE_STEP ((GLYPH_H + 1) * SCALE)

static const uint8_t DIGITS[10][GLYPH_H] = {
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, /* 0 */
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* 1 */
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, /* 2 */
    {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}, /* 3 */
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, /* 4 */
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}, /* 5 */
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, /* 6 */
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}, /* 7 */
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, /* 8 */
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}, /* 9 */
};
static const uint8_t GLYPH_MINUS[GLYPH_H] = {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
static const uint8_t GLYPH_PLUS[GLYPH_H]  = {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00};
static const uint8_t GLYPH_DOT[GLYPH_H]   = {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C};
static const uint8_t GLYPH_I[GLYPH_H]     = {0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E};
static const uint8_t GLYPH_C[GLYPH_H]     = {0x00, 0x00, 0x0E, 0x10, 0x10, 0x11, 0x0E};

/* NULL per i caratteri non previsti: resta uno spazio. */
static const uint8_t *glyph_for(char ch)
{
    if (ch >= '0' && ch <= '9') {
        return DIGITS[ch - '0'];
    }
    switch (ch) {
    case '-': return GLYPH_MINUS;
    case '+': return GLYPH_PLUS;
    case '.': return GLYPH_DOT;
    case 'i': return GLYPH_I;
    case 'c': return GLYPH_C;
    default:  return NULL;
    }
}

static uint16_t *target;
static int target_w;
static int target_h;

static void put_pixel(int x, int y, uint16_t color)
{
    if (x >= 0 && x < target_w && y >= 0 && y < target_h) {
        target[y * target_w + x] = color;
    }
}

static void fill_rect(int x, int y, int w, int h, uint16_t color)
{
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            put_pixel(x + dx, y + dy, color);
        }
    }
}

/* Testo bianco con bordo nero, leggibile su qualsiasi colore. */
static void draw_text(int x, int y, const char *text)
{
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; text[i] != '\0'; i++) {
            const uint8_t *glyph = glyph_for(text[i]);
            if (glyph == NULL) {
                continue;
            }
            for (int row = 0; row < GLYPH_H; row++) {
                for (int col = 0; col < GLYPH_W; col++) {
                    if (!(glyph[row] & (0x10 >> col))) {
                        continue;
                    }
                    int px = x + i * CHAR_STEP + col * SCALE;
                    int py = y + row * SCALE;
                    if (pass == 0) {
                        fill_rect(px - 1, py - 1, SCALE + 2, SCALE + 2, BLACK);
                    } else {
                        fill_rect(px, py, SCALE, SCALE, WHITE);
                    }
                }
            }
        }
    }
}

/* Mirino: quattro trattini, centro scoperto. */
static void draw_crosshair(int cx, int cy)
{
    const int gap = 3;
    const int length = 6;

    for (int pass = 0; pass < 2; pass++) {
        int grow = pass == 0 ? 1 : 0;
        uint16_t color = pass == 0 ? BLACK : WHITE;

        fill_rect(cx - gap - length - grow, cy - grow, length + 2 * grow, 1 + 2 * grow, color);
        fill_rect(cx + gap + 1 - grow, cy - grow, length + 2 * grow, 1 + 2 * grow, color);
        fill_rect(cx - grow, cy - gap - length - grow, 1 + 2 * grow, length + 2 * grow, color);
        fill_rect(cx - grow, cy + gap + 1 - grow, 1 + 2 * grow, length + 2 * grow, color);
    }
}

/* Decimali necessari a distinguere due pixel adiacenti, tra 3 e 14. */
static int decimals_for(double view_width, int pixels)
{
    if (view_width <= 0.0) {
        return 3;
    }
    int decimals = (int)ceil(-log10(view_width / pixels)) + 1;
    if (decimals < 3) {
        return 3;
    }
    return decimals > 14 ? 14 : decimals;
}

/* Numero complesso su due righe: parte reale, poi parte immaginaria. */
static void draw_complex(int y, char label, double re, double im, int decimals)
{
    char line[32];
    snprintf(line, sizeof line, "%c %+.*f", label, decimals, re);
    draw_text(4, y, line);
    snprintf(line, sizeof line, "  %+.*fi", decimals, im);
    draw_text(4, y + LINE_STEP, line);
}

void overlay_draw(uint16_t *image, int width, int height, const fractal_view *v)
{
    target = image;
    target_w = width;
    target_h = height;

    if (v->mode == MODE_CATALOG) {
        draw_complex(4, 'c', v->center_re, v->center_im,
                     decimals_for(v->width, width));
        draw_crosshair(width / 2, height / 2);
    } else {
        draw_complex(4, 'c', v->k_re, v->k_im, decimals_for(v->k_width, width));
    }
}
