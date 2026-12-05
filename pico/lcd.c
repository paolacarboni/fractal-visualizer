#include "lcd.h"

#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

/*
 * Collegamenti fissati dalla scheda Waveshare (gli stessi di lcd.py).
 * Il display si pilota via SPI: un filo di clock (SCK) e uno di dati (MOSI).
 */
#define PIN_DC   8  /* 0 = sto mandando un comando, 1 = sto mandando dati */
#define PIN_CS   9  /* 0 = il display è selezionato e ascolta */
#define PIN_SCK  10
#define PIN_MOSI 11
#define PIN_RST  12 /* reset del display */
#define PIN_BL   13 /* retroilluminazione */

#define LCD_SPI      spi1
#define LCD_SPI_BAUD (40 * 1000 * 1000) /* 40 MHz */

/* Ogni tasto collega il suo pin a massa: premuto si legge 0. */
static const struct {
    uint pin;
    uint32_t mask;
} BUTTONS[] = {
    {2, BTN_UP},  {18, BTN_DOWN}, {16, BTN_LEFT}, {20, BTN_RIGHT},
    {15, BTN_A},  {17, BTN_B},    {19, BTN_X},    {21, BTN_Y},
    {3, BTN_CLICK},
};
#define BUTTON_COUNT (sizeof BUTTONS / sizeof BUTTONS[0])

/* Manda un comando seguito dai suoi eventuali byte di dati. */
static void lcd_command(uint8_t command, const uint8_t *data, size_t length)
{
    gpio_put(PIN_DC, 0);
    gpio_put(PIN_CS, 0);
    spi_write_blocking(LCD_SPI, &command, 1);
    gpio_put(PIN_CS, 1);

    if (length > 0) {
        gpio_put(PIN_DC, 1);
        gpio_put(PIN_CS, 0);
        spi_write_blocking(LCD_SPI, data, length);
        gpio_put(PIN_CS, 1);
    }
}

/* Scorciatoia: lcd_cmd(0x36, 0x70) manda il comando 0x36 con il dato 0x70. */
#define lcd_cmd(command, ...)                                    \
    do {                                                         \
        const uint8_t data_[] = {__VA_ARGS__};                   \
        lcd_command((command), data_, sizeof data_);             \
    } while (0)

static void output_pin(uint pin, int value)
{
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, value);
}

void lcd_init(void)
{
    /* Solo SCK e MOSI vanno alla SPI: GP12, che la SPI1 userebbe per
     * ricevere, qui è il reset del display. */
    spi_init(LCD_SPI, LCD_SPI_BAUD);
    gpio_set_function(PIN_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);

    output_pin(PIN_CS, 1);
    output_pin(PIN_DC, 1);
    output_pin(PIN_RST, 1);
    output_pin(PIN_BL, 1); /* retroilluminazione accesa */

    for (size_t i = 0; i < BUTTON_COUNT; i++) {
        gpio_init(BUTTONS[i].pin);
        gpio_set_dir(BUTTONS[i].pin, GPIO_IN);
        gpio_pull_up(BUTTONS[i].pin); /* non premuto = 1 */
    }

    /* Reset: un impulso basso, poi il display ha bisogno di 120 ms. */
    sleep_ms(10);
    gpio_put(PIN_RST, 0);
    sleep_ms(10);
    gpio_put(PIN_RST, 1);
    sleep_ms(120);

    /* Sequenza di accensione della demo ufficiale Waveshare. */
    lcd_cmd(0x36, 0x70); /* orientamento dell'immagine */
    lcd_cmd(0x3A, 0x05); /* 16 bit per pixel (RGB565) */
    lcd_cmd(0xB2, 0x0C, 0x0C, 0x00, 0x33, 0x33);
    lcd_cmd(0xB7, 0x35);
    lcd_cmd(0xBB, 0x19);
    lcd_cmd(0xC0, 0x2C);
    lcd_cmd(0xC2, 0x01);
    lcd_cmd(0xC3, 0x12);
    lcd_cmd(0xC4, 0x20);
    lcd_cmd(0xC6, 0x0F);
    lcd_cmd(0xD0, 0xA4, 0xA1);
    lcd_cmd(0xE0, 0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54,
                  0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23);
    lcd_cmd(0xE1, 0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44,
                  0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23);
    lcd_command(0x21, NULL, 0); /* colori invertiti: questo pannello li vuole così */
    lcd_command(0x11, NULL, 0); /* esci dal risparmio energetico */
    sleep_ms(120);
    lcd_command(0x29, NULL, 0); /* accendi l'immagine */
}

void lcd_show(const uint16_t *framebuffer)
{
    /* Zona da riempire: colonne 0..239 e righe 0..239, cioè tutto. */
    lcd_cmd(0x2A, 0, 0, 0, LCD_W - 1);
    lcd_cmd(0x2B, 0, 0, 0, LCD_H_PIXELS - 1);
    lcd_command(0x2C, NULL, 0); /* "seguono i pixel" */

    /*
     * Il display vuole per ogni pixel prima il byte alto e poi quello
     * basso. Passando la SPI a parole di 16 bit ci pensa lei a mandarli
     * in quell'ordine, senza dover scambiare i byte nel framebuffer.
     */
    spi_set_format(LCD_SPI, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_put(PIN_DC, 1);
    gpio_put(PIN_CS, 0);
    spi_write16_blocking(LCD_SPI, framebuffer, LCD_W * LCD_H_PIXELS);
    gpio_put(PIN_CS, 1);
    spi_set_format(LCD_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
}

uint32_t buttons_read(void)
{
    uint32_t pressed = 0;
    for (size_t i = 0; i < BUTTON_COUNT; i++) {
        if (gpio_get(BUTTONS[i].pin) == 0) {
            pressed |= BUTTONS[i].mask;
        }
    }
    return pressed;
}
