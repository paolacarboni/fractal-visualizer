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
2. [Due viste: catalogo e figura](#due-viste-catalogo-e-figura)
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

## Due viste: catalogo e figura

| | **Catalogo** | **Figura** |
|---|---|---|
| Pixel | `c` | `z₀` |
| Fisso | `z₀ = 0` | `c` |
| Per `z² + c` | `M` | `K_c` |

Il valore di `c` è mostrato in alto a sinistra: nel catalogo è quello sotto il
mirino e cambia con la vista; nella figura è fisso. Il tasto Y passa dal
catalogo alla figura della `c` sotto il mirino, e ritorna alla vista del
catalogo di partenza.

<table>
<tr>
<td><img src="docs/catalogo.png" width="300" alt="Catalogo"></td>
<td><img src="docs/figura.png" width="300" alt="Figura della stessa c"></td>
</tr>
<tr>
<td align="center">Catalogo</td>
<td align="center">Figura della stessa <code>c</code></td>
</tr>
</table>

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

- **`float` in superficie, `double` in profondità.** Sul Pico 2 il `float` è
  circa dieci volte più veloce del `double` (320 ms contro 3187 ms, misurato).
  Si usa il `float` finché la larghezza della vista supera `1e-3`, il `double`
  sotto.
- **Calcolo perturbativo.** In profondità, nel catalogo del Mandelbrot, si
  calcola in `double` solo l'orbita del centro della vista; per gli altri pixel
  si calcola in `float` lo scostamento da quell'orbita, con *rebasing*. A
  larghezza `1e-9` è circa quattro volte più veloce del `double`.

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
