# fractal-visualizer

Un esploratore di frattali scritto in C per il **Raspberry Pi Pico 2** con il
display **Waveshare Pico-LCD-1.3** (240×240 pixel, joystick e quattro tasti).
Si zooma nell'insieme di Mandelbrot e in altre otto famiglie di frattali, e da
ogni punto si può "entrare" nella figura che quel punto rappresenta.

Lo stesso codice di calcolo gira anche sul PC, in un simulatore che apre una
finestra grande come il display e usa la tastiera al posto dei tasti.

![Il visualizer in azione: zoom nella valle dei cavallucci marini, passaggio alla figura, c che si sposta, altre famiglie](docs/visualizer.gif)

*L'animazione è stata generata dal simulatore, con `docs/make_animation.py`:
ogni fotogramma è esattamente ciò che mostrerebbe il display del Pico.*

---

## Indice

1. [Riferimenti teorici](#riferimenti-teorici)
2. [Due viste: piano dei parametri e piano dinamico](#due-viste-piano-dei-parametri-e-piano-dinamico)
3. [Le famiglie](#le-famiglie)
4. [Comandi](#comandi)
5. [Ottimizzazioni](#ottimizzazioni)
6. [Struttura del progetto](#struttura-del-progetto)
7. [Compilare e far girare](#compilare-e-far-girare)

---

## Riferimenti teorici

Dato `c ∈ ℂ`, si itera `zₙ₊₁ = zₙ² + c`.

- **Insieme di Mandelbrot** `M`: i `c` per cui l'orbita di `z₀ = 0` resta limitata.
- **Insieme di Julia** `K_c`: fissato `c`, i `z₀` la cui orbita resta limitata.
- Se `|zₙ| > 2` l'orbita diverge. Il programma conta le iterazioni `n` prima
  di questa condizione (*escape time*), con un tetto `max_iter` che cresce con
  lo zoom; `n = max_iter` è disegnato in nero.

![L'insieme di Mandelbrot nella vista iniziale](docs/mandelbrot.png)

---

## Due viste: piano dei parametri e piano dinamico

Ogni famiglia si visualizza in due modi, che nel programma si chiamano
*catalogo* e *figura*.

| | **Catalogo** | **Figura** |
|---|---|---|
| Pixel | `c` | `z₀` |
| Fisso | `z₀ = 0` | `c` |
| Per `z² + c` | piano dei parametri: `M` | piano dinamico: `K_c` |
| `c` in sovrimpressione | quella sotto il mirino, varia con la vista | quella scelta, costante |
| Mirino | sì | no |

### Perché "catalogo"

`c ∈ M` se e solo se `K_c` è connesso: il catalogo è una mappa delle figure.

### La `c` in alto

In alto a sinistra è sempre mostrato il valore di `c`:

```
c -0.74363539
  +0.13181860i
```

- **Catalogo**: la `c` al centro della vista, sotto il mirino; cambia a ogni spostamento.
- **Figura**: la `c` scelta con Y; resta fissa durante spostamenti e zoom.

Le cifre decimali (da 3 a 14) sono quelle necessarie a distinguere due pixel
adiacenti alla larghezza della vista in cui `c` è stata letta.

### Il passaggio: tasto Y

<table>
<tr>
<td><img src="docs/catalogo.png" width="300" alt="Catalogo: la c sotto il mirino"></td>
<td><img src="docs/figura.png" width="300" alt="Figura: la Julia di quella c"></td>
</tr>
<tr>
<td align="center"><b>Catalogo</b>: c varia, il mirino indica<br>c = −0,75 + 0,1259 i</td>
<td align="center"><b>Figura</b>: c fissata a quel valore,<br>ogni pixel è un diverso z di partenza</td>
</tr>
</table>

Y nel catalogo fissa come costante della figura la `c` sotto il mirino e apre
la figura centrata in zero, memorizzando la vista del catalogo. Y nella figura
ripristina quella vista. Implementazione: `fractal_view_toggle_mode()` in
`src/fractal.c`; la vista (`fractal_view`, `src/fractal.h`) contiene sia il
centro dello schermo sia la costante della figura.

Nell'animazione, dopo lo zoom, `c` percorre la circonferenza `|c| = 0,7885` e
per ogni valore è mostrato `K_c`.

---

## Le famiglie

Varianti di `z = f(z) + c`, ognuna con catalogo e figura. Il clic del joystick
passa alla successiva.

| Famiglia | Formula |
|---|---|
| Mandelbrot | `z² + c` |
| Burning Ship | valore assoluto delle due parti di `z`, poi il quadrato |
| Tricorn | `z̄² + c` (coniugato di `z`) |
| Multibrot 3 | `z³ + c` |
| Multibrot 4 | `z⁴ + c` |
| Cuore | valore assoluto solo sulla parte reale, dentro il prodotto |
| Bufalo | valore assoluto sulle due parti di `z²` |
| Inverso | `z² + 1/c` |
| Personalizzata | una formula da scrivere a piacere in `src/fractal_loops.h` (`custom`) |

---

## Comandi

| Azione | Pico 2 | Simulatore |
|---|---|---|
| Spostare la vista | joystick | frecce |
| Zoom avanti / indietro | A / B | A / B |
| Cambiare tavolozza | X | X |
| Catalogo ↔ figura | Y | Y |
| Famiglia successiva | clic del joystick | F |
| Tornare alla vista iniziale | A e B insieme | R |
| Uscire | — | Esc o Q |

---

## Ottimizzazioni

Il Pico 2 (RP2350, due Cortex-M33 a 150 MHz) è centinaia di volte più lento
di un PC. Tempi misurati sulla scheda con `make pico-bench` (`bench-pico.txt`).

| Problema | Soluzione | Effetto |
|---|---|---|
| Un'immagine completa richiede secondi: l'esplorazione non risponde ai tasti | Disegno progressivo a blocchi 8×8, 4×4, 2×2, 1×1; ogni passaggio riusa i punti del precedente e si interrompe alla pressione di un tasto | Prima anteprima quasi immediata; zoom e spostamenti continui tenendo premuto |
| Uno spostamento ricalcolerebbe tutto lo schermo | Spostamento a passi di 24 pixel; l'immagine scorre in memoria e una tabella di tessere 8×8 indica quali zone ricalcolare | Si calcola solo la striscia nuova |
| Un solo core in uso | Il secondo core calcola le file di tessere dispari, il primo quelle pari | Carico ripartito anche con il nero concentrato da un lato |
| Sul Pico il `double` è circa dieci volte più lento del `float` | `float` finché la larghezza della vista è sopra `1e-3`, `double` sotto; i cicli sono scritti una volta (`fractal_loops.h`) e compilati per entrambi i tipi | 320 ms contro 3187 ms (calcolo puro); 252 contro 2363 e 460 contro 3610 ms (esploratore) |
| In profondità il `double` torna necessario | Mandelbrot per perturbazioni: orbita di riferimento del centro in `double`, scostamento dei singoli pixel in `float`, con *rebasing* | A larghezza `1e-9`: 1640 contro 6754 ms e 6229 contro 26122 ms |
| I punti interni arrivano tutti a `max_iter` | Test analitico di cardioide e bulbo principale; rilevamento dei cicli dell'orbita | Punti interni scartati senza iterare fino al tetto |
| Tre coseni per pixel per il colore | Tavolozza precalcolata (40 colori) | Una lettura da tabella per pixel |

Mirino e valore di `c` sono disegnati su una copia del framebuffer, che resta
pulito per lo scorrimento. Display su SPI a 40 MHz in RGB565, lo stesso formato
del framebuffer. Spostare i cicli in RAM è stato provato e non dà vantaggi.

---

## Struttura del progetto

```
src/
  fractal.h, fractal.c   nucleo: famiglie, viste, float/double, perturbazioni, colori
  fractal_loops.h        i cicli delle famiglie, inclusi due volte (double e float)
  overlay.c/.h           mirino e valore di c in sovrimpressione, con un font 5×7 fatto a mano
  sim.c                  simulatore SDL del display (e modalità --snapshot)
  bench.c                banco di prova su PC: tempi e impronta delle immagini
  mandelbrot.c           primo passo: la funzione provata su tre punti
pico/
  main.c                 firmware: tasti, disegno progressivo, due core, scorrimento
  lcd.c/.h               driver del display Waveshare Pico-LCD-1.3 (ST7789 su SPI)
  bench.c                banco di prova sulla scheda, tempi sulla seriale USB
  CMakeLists.txt
docs/
  make_animation.py      genera la GIF e le immagini di questo README dal simulatore
riferimento/             una prima versione completa, come soluzione da confrontare
bench-pico.txt           misure sulla scheda
bench-prima.txt          impronte di riferimento del banco di prova su PC
```

Il nucleo (`src/fractal.c`, `src/fractal_loops.h`, `src/overlay.c`) non
dipende da niente di specifico: lo stesso file si compila per il PC e per il
Pico.

---

## Compilare e far girare

### Sul PC (simulatore)

Serve SDL2 (`brew install sdl2` su macOS).

```sh
make run                                  # compila e apre la finestra
./sim --snapshot vista.bmp 0 aay          # salva un'immagine: famiglia 0, tasti A A Y
make bench && ./bench                     # tempi e impronte su viste fisse
```

Nella modalità `--snapshot` le lettere sono i tasti del simulatore. Le frecce
sono `L R U D` maiuscole, mentre `r` minuscola è il ritorno alla vista iniziale.

### Sul Pico 2

Servono il [pico-sdk](https://github.com/raspberrypi/pico-sdk) (di default in
`~/pico/pico-sdk`), CMake, il compilatore `arm-none-eabi-gcc` e `picotool`.
I percorsi si cambiano con `PICO_SDK_PATH` e `PICO_TOOLCHAIN_PATH`.

```sh
make pico          # compila il firmware (pico/build/fractal_pico.uf2)
make flash         # lo carica sulla scheda e la riavvia
make pico-bench    # carica il banco di prova: i tempi escono sulla seriale USB
```

La scheda va messa in modalità BOOTSEL (collegarla tenendo premuto BOOTSEL).
Se sta già girando questo firmware, `picotool -f` ce la porta da sola.

### Rigenerare l'animazione

```sh
make sim
python3 docs/make_animation.py     # richiede Pillow
```
