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
5. [Come è fatto: zoom fluidi su un microcontrollore](#come-è-fatto-zoom-fluidi-su-un-microcontrollore)
6. [Struttura del progetto](#struttura-del-progetto)
7. [Compilare e far girare](#compilare-e-far-girare)

---

## Riferimenti teorici

Per `c ∈ ℂ` si considera il polinomio quadratico `f_c(z) = z² + c` e
l'orbita del punto critico: `z₀ = 0`, `zₙ₊₁ = zₙ² + c`.

- **Insieme di Mandelbrot**: `M = { c ∈ ℂ : (zₙ) limitata }`. È compatto,
  connesso (Douady–Hubbard, 1982) e contenuto nel disco `|c| ≤ 2`; il suo
  bordo ha dimensione di Hausdorff 2 (Shishikura, 1998).
- **Insieme di Julia riempito** `K_c`: i punti `z₀` la cui orbita sotto
  `f_c` è limitata. L'insieme di Julia è `J_c = ∂K_c`.
- **Dicotomia di Fatou–Julia**: se `c ∈ M`, `J_c` è connesso; se `c ∉ M`,
  `J_c` è un insieme di Cantor (totalmente sconnesso).
- **Criterio di fuga**: per `|c| ≤ 2`, se `|zₙ| > 2` per qualche `n`
  l'orbita diverge.

**Algoritmo.** Il programma usa l'algoritmo *escape time*: per ogni pixel
calcola il primo indice `n` con `|zₙ|² > 4`, troncato a `max_iter`. I pixel con
`n = max_iter` sono attribuiti all'insieme (neri); gli altri sono colorati con
una funzione periodica di `n`. Il tetto cresce con l'ingrandimento:
`max_iter = 100 + 50·log₂(zoom)` (`fractal_auto_iter`).

Le altre famiglie del programma (Burning Ship, Tricorn, …) sostituiscono
`f_c` con varianti non olomorfe. Per queste i due insiemi si costruiscono
allo stesso modo, ma i risultati sopra non valgono in generale.

![L'insieme di Mandelbrot nella vista iniziale](docs/mandelbrot.png)

**Bibliografia**

- G. Julia, «Mémoire sur l'itération des fonctions rationnelles», *J. Math.
  Pures Appl.* 8 (1918).
- P. Fatou, «Sur les équations fonctionnelles», *Bull. Soc. Math. France* 47
  (1919).
- B. B. Mandelbrot, «Fractal aspects of the iteration of z ↦ λz(1−z) for
  complex λ and z», *Ann. N.Y. Acad. Sci.* 357 (1980).
- A. Douady, J. H. Hubbard, «Itération des polynômes quadratiques
  complexes», *C. R. Acad. Sci. Paris* 294 (1982).
- Tan Lei, «Similarity between the Mandelbrot set and Julia sets», *Comm.
  Math. Phys.* 134 (1990).
- M. Shishikura, «The Hausdorff dimension of the boundary of the Mandelbrot
  set and Julia sets», *Ann. of Math.* 147 (1998).
- H.-O. Peitgen, P. H. Richter, *The Beauty of Fractals*, Springer (1986).
- K. I. Martin, «Superfractalthing Maths» (2013): calcolo per perturbazioni.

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

Per la dicotomia di Fatou–Julia, il colore di un pixel `c` del catalogo
determina la topologia della figura corrispondente: nero (`c ∈ M`) indica
`J_c` connesso, colorato (`c ∉ M`) indica un insieme di Cantor. Nei punti di
Misiurewicz, inoltre, `M` vicino a `c` e `J_c` vicino a `c` sono
asintoticamente simili (Tan Lei, 1990). Per questo la figura somiglia alla
zona del catalogo da cui la si è scelta.

### La `c` in alto

In sovrimpressione, in alto a sinistra, il display mostra sempre un numero
complesso su due righe:

```
c -0.74363539
  +0.13181860i
```

- **Nel catalogo** è la `c` del punto sotto il mirino, cioè il centro della
  vista. Cambia a ogni spostamento: è la figura che *otterresti* premendo Y.
- **Nella figura** è la `c` che hai scelto, ed è fissa: puoi spostarti e
  zoomare nella figura, ma `c` non cambia, perché è la stessa per tutti i
  pixel.

Il numero di cifre dopo la virgola dipende dallo zoom: se ne mostrano quante
servono per distinguere un pixel dal vicino (da 3 a 14). Nella figura si
mostrano le cifre che avevi nel catalogo quando hai scelto `c`.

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

1. Nel catalogo ti sposti e zoomi finché il mirino è sul punto che ti
   interessa. Il bordo è la zona più ricca.
2. Premi **Y**. La `c` sotto il mirino diventa la costante della figura e la
   vista si apre sulla figura intera, centrata in zero. Il programma si segna
   il punto del catalogo da cui sei partita.
3. Nella figura ti muovi come prima: adesso stai esplorando la Julia di quella
   `c`.
4. Premi di nuovo **Y** e torni al catalogo esattamente dove eri, pronta a
   scegliere un punto vicino e a confrontare le due figure.

Nell'animazione in alto, dopo lo zoom, `c` percorre la circonferenza
`|c| = 0,7885` e per ogni valore è mostrato `K_c`: connesso per `c ∈ M`,
insieme di Cantor per `c ∉ M`.

In codice: `fractal_view_toggle_mode()` in `src/fractal.c`. La vista
(`fractal_view` in `src/fractal.h`) tiene sia il centro dello schermo sia la
costante `k` della figura. In ogni famiglia il ciclo riceve `z₀` e `c` e li
riempie diversamente secondo il modo:

```c
/* catalogo: z parte da 0, c è il pixel      */
/* figura:   z parte dal pixel, c è fissa    */
```

---

## Le famiglie

Ogni famiglia è una variante di "nuovo z = qualcosa(z) + c", con il suo
catalogo e le sue figure. Si passa da una all'altra con il clic del joystick.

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

## Come è fatto: zoom fluidi su un microcontrollore

Il Pico 2 (RP2350) ha due core Cortex-M33 a 150 MHz. Il Mac su cui gira il
simulatore disegna lo schermo intero in circa 12 ms, il Pico ci mette
centinaia di volte di più. Per rendere l'esplorazione fluida servono parecchi
accorgimenti. Tutti i tempi qui sotto sono **misurati sulla scheda** con il
banco di prova (`make pico-bench`, risultati in `bench-pico.txt`).

### 1. Disegno progressivo, interrompibile

L'immagine si disegna in quattro passaggi: prima a **blocchi 8×8**, poi 4×4,
2×2 e infine pixel per pixel. Dopo ogni passaggio l'immagine va al display.
Il primo passaggio calcola un pixel su 64 e arriva quasi subito, così la
figura appare sgranata ma riconoscibile, e si affina sotto gli occhi.

Ogni passaggio **riusa** i punti di quello prima: dei quattro punti di un
blocco 4×4, uno era già stato calcolato a 8×8. Il lavoro totale quindi non
supera quello di un disegno diretto.

Dal secondo passaggio in poi, se si preme un tasto, il calcolo si
**interrompe** e riparte dalla vista nuova. Tenendo premuto lo zoom, la vista
continua a muoversi senza aspettare che l'immagine sia finita.

### 2. Scorrimento senza ricalcolo

Ogni scatto del joystick sposta la vista di **24 pixel esatti**. La parte
d'immagine che resta sullo schermo è ancora valida: basta farla scorrere in
memoria (`memmove`), e si ricalcola solo la striscia nuova.

Per sapere che cosa ricalcolare, lo schermo è diviso in **tessere 8×8**
(30×30) e una tabella ricorda per ognuna quanto è rifinita (8, 4, 2, 1, o "da
fare"). La tabella scorre insieme all'immagine (`scroll_levels`) e ogni
passaggio lavora solo sulle tessere a cui manca. Lo spostamento è un multiplo
di 8 proprio perché i punti già calcolati devono ricadere sulla griglia dei
passaggi.

### 3. Due core che lavorano insieme

Il core 0 legge i tasti e coordina, il core 1 dorme finché non riceve il via
sulla FIFO tra i core. A ogni passaggio i due core si dividono le file di
tessere, **pari al core 0 e dispari al core 1**. Alternando le file, invece
di dividere lo schermo in metà alta e metà bassa, il lavoro si divide quasi
in parti uguali anche quando il nero (la zona più lenta) sta tutto da un lato.

### 4. `float` finché basta, `double` quando serve

Il Cortex-M33 ha l'unità di calcolo in hardware solo per i `float`. Misurato
sulla scheda, sulla stessa vista:

| | double | float |
|---|---|---|
| Calcolo puro (griglia 120×120) | 3187 ms | **320 ms** |
| Esploratore, vista con molto nero | 2363 ms | **252 ms** |
| Esploratore, vista con poco nero | 3610 ms | **460 ms** |

Un `float` però ha solo 7 cifre. Finché la vista è larga più di `1e-3`, due
pixel vicini sono ancora ben distinti e si usa il `float`. Sotto quella
larghezza si passa al `double` (`fractal_float_limit`).

Per non scrivere ogni formula due volte, i cicli delle famiglie stanno in
`src/fractal_loops.h`, che `fractal.c` **include due volte**: una con
`REAL = double` e una con `REAL = float`. Ogni costante è scritta come
`R(2.0)`, perché un `2.0` nudo è un `double` e basterebbe a riportare tutto
il conto in `double`.

### 5. In profondità: le perturbazioni

Sotto `1e-3` il `double` è dieci volte più lento. Per il catalogo del
Mandelbrot c'è un trucco: a quello zoom tutti i punti dello schermo sono
vicinissimi, e le loro successioni si somigliano. Allora:

1. si calcola in `double` **una sola successione**, quella del centro della
   vista (il *riferimento* `Z`), e la si tiene in memoria;
2. per ogni pixel si calcola in `float` solo lo **scostamento** `d` da quella:

```
nuovo d = 2·Z·d + d² + dc        (dc = distanza del pixel dal centro)
```

`d` e `dc` sono numeri minuscoli, e per quelli il `float` ha tutte le cifre
necessarie. Quando lo scostamento smette di essere piccolo rispetto al valore
vero, si **riparte** dall'inizio del riferimento (*rebasing*). Misurato a
larghezza `1e-9`:

| Vista | double | perturbazioni |
|---|---|---|
| Spirale, 1674 iterazioni | 6754 ms | **1640 ms** |
| Valle, 1674 iterazioni | 26122 ms | **6229 ms** |

Le immagini sono equivalenti a quelle in `double` (confronto su 36 viste).

### 6. Gli altri risparmi

- **Cardioide e bulbo principale.** Le due zone nere più grandi del Mandelbrot
  si riconoscono con una formula chiusa: i loro punti, che sarebbero i più
  lenti perché arrivano tutti fino a `max_iter`, si scartano subito.
- **Controllo dei cicli.** Un punto dentro l'insieme spesso finisce a girare
  su pochi valori. Ogni tanto si "fotografa" `z`, a intervalli che
  raddoppiano (8, 16, 32…). Se `z` torna esattamente uguale alla fotografia,
  il punto non uscirà più e ci si ferma.
- **Tabella dei colori.** La tavolozza è fatta di onde di coseno, ma i colori
  diversi sono solo 40 per tavolozza: si calcolano una volta sola, e per ogni
  pixel resta una lettura da tabella.
- **Sovrimpressione separata.** Mirino e `c` si disegnano su una copia
  dell'immagine: quella calcolata resta pulita e può scorrere senza portarsi
  dietro le scritte.
- **SPI a 40 MHz** verso il display (controller ST7789), in formato RGB565
  a 16 bit, lo stesso del framebuffer: nessuna conversione.

Provato e misurato, ma senza vantaggi: tenere i cicli in RAM invece che in
flash dà gli stessi tempi.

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
