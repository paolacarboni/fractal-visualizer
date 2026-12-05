/* Driver del display Waveshare Pico-LCD-1.3 (ST7789, 240x240) e dei tasti. */
#ifndef LCD_H
#define LCD_H

#include <stdint.h>

#define LCD_W 240
#define LCD_H_PIXELS 240

#define BTN_UP    (1u << 0)
#define BTN_DOWN  (1u << 1)
#define BTN_LEFT  (1u << 2)
#define BTN_RIGHT (1u << 3)
#define BTN_A     (1u << 4)
#define BTN_B     (1u << 5)
#define BTN_X     (1u << 6)
#define BTN_Y     (1u << 7)
#define BTN_CLICK (1u << 8) /* clic del joystick */

void lcd_init(void);

/* Immagine intera, RGB565, riga per riga dall'alto. */
void lcd_show(const uint16_t *framebuffer);

/* Maschera dei BTN_* premuti. */
uint32_t buttons_read(void);

#endif
