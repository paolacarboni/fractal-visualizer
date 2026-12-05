/*
 * Esploratore di frattali sul Pico 2 con display Waveshare Pico-LCD-1.3.
 *
 *   joystick           sposta la vista
 *   clic del joystick  famiglia successiva (Mandelbrot, Burning Ship, ...)
 *   A                  zoom avanti
 *   B                  zoom indietro
 *   X                  cambia tavolozza
 *   Y                  catalogo <-> figura del punto che si guarda
 *   A e B insieme      torna alla vista iniziale
 *
 * La matematica è la stessa del simulatore: ../src/fractal.c viene
 * compilato così com'è. Qui c'è solo ciò che cambia sul Pico: il Pico è
 * molto più lento del PC, quindi l'immagine si disegna prima a blocchi
 * grossi e poi sempre più fine, e ci si interrompe se arriva un tasto.
 * Il Pico 2 ha due core: si dividono le righe e calcolano insieme.
 */
#include <stdio.h>
#include <string.h>

#include "pico/multicore.h"
#include "pico/stdlib.h"

#include "fractal.h"
#include "lcd.h"
#include "overlay.h"

/* La vista (dove si guarda, quale famiglia, quale tavolozza) è definita
 * nel nucleo, in fractal.h, perché è la stessa nel simulatore. */
typedef fractal_view view;

/* Lato dei blocchi del primo passaggio, quello più grossolano. */
#define FIRST_BLOCK 8

/* Di quanti pixel si sposta la vista a ogni scatto del joystick. Deve
 * essere un multiplo di FIRST_BLOCK: solo così, dopo lo scorrimento, i
 * punti già calcolati cadono ancora sulla griglia dei passaggi. */
#define PAN_PIXELS 24
_Static_assert(PAN_PIXELS % FIRST_BLOCK == 0, "PAN_PIXELS deve essere multiplo di FIRST_BLOCK");

static uint16_t framebuffer[LCD_W * LCD_H_PIXELS];

/* Quello che va davvero al display: il framebuffer con sopra mirino e
 * costante. È una copia, così il disegno calcolato resta pulito e si può
 * ancora far scorrere. */
static uint16_t screen[LCD_W * LCD_H_PIXELS];

static void show(const fractal_view *v)
{
    memcpy(screen, framebuffer, sizeof screen);
    overlay_draw(screen, LCD_W, LCD_H_PIXELS, v);
    lcd_show(screen);
}

/*
 * La tabella dei livelli. Lo schermo è diviso in tessere di 8x8 pixel
 * (30 per lato) e per ognuna ricordiamo quanto è rifinita: il numero è il
 * lato dei blocchi dell'ultimo passaggio fatto su quella tessera.
 *
 *   16 (LEVEL_NONE)  niente di valido: va calcolata da capo
 *    8               un solo colore per tutta la tessera
 *    4, 2            via via più fine
 *    1               finita, ogni pixel è calcolato
 *
 * Un passaggio a blocchi di lato b lavora solo sulle tessere che sono al
 * livello 2*b, cioè quelle a cui manca proprio quel passaggio.
 */
#define CELLS_X (LCD_W / FIRST_BLOCK)
#define CELLS_Y (LCD_H_PIXELS / FIRST_BLOCK)
#define PAN_CELLS (PAN_PIXELS / FIRST_BLOCK)
#define LEVEL_NONE (2 * FIRST_BLOCK)

static uint8_t levels[CELLS_X * CELLS_Y];

/* Segna tutta l'immagine come da ricalcolare (dopo zoom, cambio colori...). */
static void levels_reset(void)
{
    memset(levels, LEVEL_NONE, sizeof levels);
}

/*
 * Sposta la tabella dei livelli insieme all'immagine: dx e dy sono in
 * tessere, con gli stessi versi di scroll_framebuffer.
 *
 * A differenza dell'immagine, qui la striscia rimasta scoperta va segnata
 * come LEVEL_NONE: altrimenti i livelli vecchi direbbero "già finita" e
 * il calcolo la salterebbe.
 */
static void scroll_levels(int dx, int dy)
{
    /* --- orizzontale: una riga di tessere alla volta --- */
    for (int y = 0; y < CELLS_Y; y++) {
        uint8_t *row = levels + y * CELLS_X;   /* prima tessera della riga y */

        if (dx > 0) {
            /* verso destra: restano scoperte le prime dx colonne */
            memmove(row + dx, row, CELLS_X - dx);
            memset(row, LEVEL_NONE, dx);
        } else if (dx < 0) {
            /* verso sinistra: restano scoperte le ultime -dx colonne */
            memmove(row, row - dx, CELLS_X + dx);
            memset(row + CELLS_X + dx, LEVEL_NONE, -dx);
        }
    }

    /* --- verticale: le righe sono in fila in memoria, basta un memmove --- */
    if (dy > 0) {
        /* verso il basso: restano scoperte le prime dy righe */
        memmove(levels + dy * CELLS_X, levels, (CELLS_Y - dy) * CELLS_X);
        memset(levels, LEVEL_NONE, dy * CELLS_X);
    } else if (dy < 0) {
        /* verso l'alto: restano scoperte le ultime -dy righe */
        memmove(levels, levels - dy * CELLS_X, (CELLS_Y + dy) * CELLS_X);
        memset(levels + (CELLS_Y + dy) * CELLS_X, LEVEL_NONE, -dy * CELLS_X);
    }
}

/* Colora un quadrato di lato `block` con l'angolo in alto a sinistra in (px, py). */
static void fill_block(int px, int py, int block, uint16_t color)
{
    for (int y = py; y < py + block; y++) {
        for (int x = px; x < px + block; x++) {
            framebuffer[y * LCD_W + x] = color;
        }
    }
}

/*
 * Sposta l'immagine in memoria di dx pixel verso destra e dy verso il
 * basso (valori negativi: sinistra e alto). I pixel che escono dal bordo
 * si perdono; dal lato opposto resta una striscia con i valori vecchi.
 */
static void scroll_framebuffer(int dx, int dy)
{
    /* --- orizzontale: si lavora una riga alla volta --- */
    for (int y = 0; y < LCD_H_PIXELS; y++) {
        uint16_t *row = framebuffer + y * LCD_W;   /* primo pixel della riga y */

        if (dx > 0) {
            /* verso destra: i pixel 0..(LCD_W-dx-1) vanno in dx..(LCD_W-1) */
            memmove(row + dx, row, (LCD_W - dx) * sizeof(uint16_t));
        } else if (dx < 0) {
            /* verso sinistra: dx è negativo, quindi row - dx è più avanti */
            memmove(row, row - dx, (LCD_W + dx) * sizeof(uint16_t));
        }
    }

    /* --- verticale: le righe sono in fila in memoria, basta un memmove --- */
    if (dy > 0) {
        /* verso il basso: dy righe più avanti, cioè dy * LCD_W pixel */
        memmove(framebuffer + dy * LCD_W, framebuffer,
                (LCD_H_PIXELS - dy) * LCD_W * sizeof(uint16_t));
    } else if (dy < 0) {
        /* verso l'alto: dy è negativo, l'origine è -dy righe più avanti */
        memmove(framebuffer, framebuffer - dy * LCD_W,
                (LCD_H_PIXELS + dy) * LCD_W * sizeof(uint16_t));
    }
}

/*
 * Il lavoro di un passaggio, condiviso tra i due core. Il core 0 lo
 * prepara prima di svegliare il core 1; durante il calcolo nessuno dei
 * due lo modifica, quindi possono leggerlo insieme senza problemi.
 */
static struct {
    view v;
    int block;    /* lato dei blocchi di questo passaggio */
    int max_iter;
} job;

/*
 * Messa a 1 dal core 0 quando arriva un tasto: entrambi i core la
 * controllano a ogni tessera e smettono. `volatile` dice al compilatore
 * che può cambiare in qualsiasi momento per mano dell'altro core.
 */
static volatile int stop_requested;

/* Calcola i punti di una tessera per il passaggio a blocchi di lato `block`. */
static void render_cell(int cx, int cy, int block, double step)
{
    int x0 = cx * FIRST_BLOCK;
    int y0 = cy * FIRST_BLOCK;

    for (int py = y0; py < y0 + FIRST_BLOCK; py += block) {
        for (int px = x0; px < x0 + FIRST_BLOCK; px += block) {
            /* Questo punto è già stato calcolato nel passaggio
             * precedente, quando i blocchi erano grandi il doppio. */
            if (block < FIRST_BLOCK &&
                px % (2 * block) == 0 && py % (2 * block) == 0) {
                continue;
            }

            double c_re = job.v.center_re + (px - LCD_W / 2) * step;
            double c_im = job.v.center_im - (py - LCD_H_PIXELS / 2) * step;

            int n = fractal_iterate(&job.v, c_re, c_im, job.max_iter);
            fill_block(px, py, block, fractal_color(n, job.max_iter, job.v.palette));
        }
    }
}

/*
 * Fa la parte di un core nel passaggio corrente: il core 0 lavora sulle
 * file di tessere di posto pari, il core 1 su quelle dispari. Così ognuno
 * scrive in zone diverse della memoria e non si pestano i piedi; alternare
 * le file, invece di dividere in metà alta e metà bassa, dà ai due più o
 * meno la stessa quantità di lavoro.
 */
static void render_rows(int core)
{
    int block = job.block;
    double step = job.v.width / LCD_W;

    for (int cy = core; cy < CELLS_Y; cy += 2) {
        for (int cx = 0; cx < CELLS_X; cx++) {
            /* Solo il core 0 legge i tasti. Il primo passaggio non si
             * interrompe mai: così tenendo premuto la vista si muove. */
            if (core == 0 && block < FIRST_BLOCK && buttons_read() != 0) {
                stop_requested = 1;
            }
            if (stop_requested) {
                return;
            }

            uint8_t *level = &levels[cy * CELLS_X + cx];
            if (*level != 2 * block) {
                continue; /* a questa tessera non manca questo passaggio */
            }

            render_cell(cx, cy, block, step);
            *level = (uint8_t)block; /* fatto: ora è rifinita fino a qui */
        }
    }
}

/* Dice se almeno una tessera è al livello indicato. */
static int any_cell_at(int level)
{
    for (int i = 0; i < CELLS_X * CELLS_Y; i++) {
        if (levels[i] == level) {
            return 1;
        }
    }
    return 0;
}

/*
 * Il programma del core 1: dorme finché il core 0 non gli manda un
 * messaggio, calcola le sue righe, risponde "finito" e torna a dormire.
 * I messaggi viaggiano sulla FIFO, una piccola coda tra i due core.
 */
static void core1_main(void)
{
    while (1) {
        multicore_fifo_pop_blocking();    /* aspetta il via */
        render_rows(1);
        multicore_fifo_push_blocking(0);  /* avvisa che ha finito */
    }
}

/*
 * Disegna la vista in più passaggi: blocchi 8x8, poi 4x4, 2x2 e infine
 * pixel singoli. Dopo ogni passaggio l'immagine va al display.
 * Ogni passaggio tocca solo le tessere a cui manca: se l'immagine è già
 * quasi tutta pronta (dopo uno spostamento) il lavoro è poco.
 * Dal secondo passaggio in poi si interrompe se c'è un tasto premuto;
 * richiamandola riprende da dove era rimasta.
 * Restituisce 1 se ha finito, 0 se è stata interrotta.
 */
static int render(const view *v)
{
    job.v = *v;
    job.max_iter = fractal_auto_iter(v->width);
    /* Si prepara qui, prima di svegliare il core 1: poi i due core
     * leggono soltanto. */
    fractal_prepare(&job.v, job.max_iter);
    stop_requested = 0;

    for (int block = FIRST_BLOCK; block >= 1; block /= 2) {
        if (!any_cell_at(2 * block)) {
            continue; /* nessuna tessera ha bisogno di questo passaggio */
        }

        uint32_t start_ms = to_ms_since_boot(get_absolute_time());

        job.block = block;
        multicore_fifo_push_blocking(1); /* via al core 1 */
        render_rows(0);                  /* intanto il core 0 fa la sua metà */
        multicore_fifo_pop_blocking();   /* aspetta che anche il core 1 abbia finito */

        if (stop_requested) {
            return 0;
        }

        show(v);
        /* Tempi sulla seriale USB, per capire quanto è veloce il calcolo. */
        printf("blocchi %dx%d: %lu ms (%d iterazioni, larghezza %g)\n",
               block, block,
               (unsigned long)(to_ms_since_boot(get_absolute_time()) - start_ms),
               job.max_iter, v->width);
    }
    return 1;
}

/* Aspetta che i tasti indicati vengano rilasciati. */
static void wait_release(uint32_t mask)
{
    while (buttons_read() & mask) {
        sleep_ms(10);
    }
    sleep_ms(20); /* i contatti rimbalzano per qualche millisecondo */
}

/* Applica i tasti premuti alla vista. */
static void apply_buttons(uint32_t pressed, view *v)
{
    /* Ogni passo sposta di PAN_PIXELS pixel esatti: così l'immagine già
     * disegnata resta valida, basta farla scorrere. */
    double pan = v->width * PAN_PIXELS / LCD_W;

    /* Il contenuto scorre nel verso opposto alla vista: se la vista va a
     * sinistra, la figura scivola a destra. */
    if (pressed & BTN_LEFT) {
        v->center_re -= pan;
        scroll_framebuffer(PAN_PIXELS, 0);
        scroll_levels(PAN_CELLS, 0);
    }
    if (pressed & BTN_RIGHT) {
        v->center_re += pan;
        scroll_framebuffer(-PAN_PIXELS, 0);
        scroll_levels(-PAN_CELLS, 0);
    }
    if (pressed & BTN_UP) {
        v->center_im += pan;
        scroll_framebuffer(0, PAN_PIXELS);
        scroll_levels(0, PAN_CELLS);
    }
    if (pressed & BTN_DOWN) {
        v->center_im -= pan;
        scroll_framebuffer(0, -PAN_PIXELS);
        scroll_levels(0, -PAN_CELLS);
    }
    /* Mostra subito l'immagine spostata, prima che parta il ricalcolo. */
    if (pressed & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN)) {
        show(v);
    }

    /* A e B insieme riportano alla vista iniziale; da soli fanno lo zoom. */
    uint32_t zoom = pressed & (BTN_A | BTN_B);
    if (zoom == (BTN_A | BTN_B)) {
        fractal_view_reset(v);
        wait_release(BTN_A | BTN_B);
    } else if (zoom == BTN_A) {
        v->width /= 1.5;
    } else if (zoom == BTN_B) {
        v->width *= 1.5;
    }

    /* Tavolozza, modo e famiglia scattano una volta per pressione;
     * spostamento e zoom invece si ripetono tenendo premuto. */
    if (pressed & BTN_X) {
        v->palette = (v->palette + 1) % PALETTE_COUNT;
        wait_release(BTN_X);
    }
    if (pressed & BTN_Y) {
        fractal_view_toggle_mode(v);
        wait_release(BTN_Y);
    }
    if (pressed & BTN_CLICK) {
        fractal_view_next_family(v);
        wait_release(BTN_CLICK);
    }
    if (pressed & (BTN_Y | BTN_CLICK)) {
        printf("%s (%s), c = (%g, %g)\n", fractal_family_name(v),
               fractal_mode_name(v), v->k_re, v->k_im);
    }

    /* Tutti questi comandi cambiano ogni pixel: dell'immagine attuale
     * non si salva niente. */
    if (pressed & (BTN_A | BTN_B | BTN_X | BTN_Y | BTN_CLICK)) {
        levels_reset();
    }

    /* Oltre questa larghezza si vedrebbe solo sfondo. */
    if (v->width > 6.0) {
        v->width = 6.0;
    }
}

int main(void)
{
    stdio_init_all(); /* attiva printf sulla seriale USB, senza aspettare che qualcuno ascolti */
    lcd_init();

    /* La tabella dei colori si costruisce alla prima chiamata: la facciamo
     * qui, prima che i core siano due, così non la costruiscono insieme. */
    fractal_color(0, 1, 0);

    /* Da qui il secondo core esegue core1_main. */
    multicore_launch_core1(core1_main);

    view v = {0}; /* tavolozza 0 */
    fractal_view_start(&v, FAMILY_MANDELBROT);
    levels_reset();
    int dirty = 1; /* 1 = c'è ancora qualcosa da disegnare */

    while (1) {
        if (dirty) {
            /* Se il disegno viene interrotto resta da finire. */
            dirty = !render(&v);
        }

        uint32_t pressed = buttons_read();
        if (pressed != 0) {
            apply_buttons(pressed, &v);
            dirty = 1;
        } else {
            sleep_ms(10);
        }
    }
}
