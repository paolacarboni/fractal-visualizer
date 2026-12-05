/*
 * Driver del display Waveshare Pico-LCD-1.3 (controller ST7789, 240x240)
 * e dei suoi tasti. È la controparte, sul Pico, di quello che nel
 * simulatore fa SDL.
 */
#ifndef LCD_H
#define LCD_H

#include <stdint.h>

#define LCD_W 240
#define LCD_H_PIXELS 240

/* I tasti della scheda, uno per bit: così se ne possono leggere più insieme. */
#define BTN_UP    (1u << 0)
#define BTN_DOWN  (1u << 1)
#define BTN_LEFT  (1u << 2)
#define BTN_RIGHT (1u << 3)
#define BTN_A     (1u << 4)
#define BTN_B     (1u << 5)
#define BTN_X     (1u << 6)
#define BTN_Y     (1u << 7)
#define BTN_CLICK (1u << 8) /* joystick premuto al centro */

/* Accende e configura display e tasti. Va chiamata una volta all'avvio. */
void lcd_init(void);

/*
 * Manda al display un'immagine intera: LCD_W * LCD_H_PIXELS colori RGB565,
 * riga per riga dall'alto.
 */
void lcd_show(const uint16_t *framebuffer);

/* Tasti premuti in questo momento, come somma dei BTN_* qui sopra. */
uint32_t buttons_read(void);

#endif
