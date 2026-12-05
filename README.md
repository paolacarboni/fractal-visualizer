# pico_fractals

A fractal explorer written in C for the **Raspberry Pi Pico 2** with the
**Waveshare Pico-LCD-1.3** display. The same computation core also runs in a
desktop simulator.

![Zoom into the seahorse valley, switch to the Julia set, moving c, other families](docs/visualizer.gif)

*Generated with the simulator (`docs/make_animation.py`): every frame is what
the Pico display shows.*

## Features

- Nine fractal families: Mandelbrot, Burning Ship, Tricorn, Multibrot 3 and 4,
  Heart, Buffalo, Inverse, and a user-defined formula.
- Two views per family: the catalog (parameter plane) and the figure
  (dynamical plane) for the `c` under the crosshair.
- Pan, zoom and three colour palettes, with the current `c` overlaid.
- Progressive, interruptible rendering on both cores of the RP2350.
- `float` at shallow zoom, `double` at depth, and perturbation rendering for
  the deep Mandelbrot catalog.
- Desktop simulator with the same 240×240 output and a headless snapshot mode.

## Hardware

| Component | Details |
|---|---|
| Board | Raspberry Pi Pico 2 (RP2350, two Cortex-M33 cores at 150 MHz) |
| Display | Waveshare Pico-LCD-1.3: 240×240, ST7789 over SPI at 40 MHz, joystick and four buttons |

The display plugs directly onto the Pico headers; no wiring is needed.

## Getting started

### Prerequisites

- C11 compiler and SDL2 for the simulator (`brew install sdl2` on macOS).
- For the firmware: [pico-sdk](https://github.com/raspberrypi/pico-sdk)
  (default path `~/pico/pico-sdk`), CMake, `arm-none-eabi-gcc` and `picotool`.
  Paths are set with `PICO_SDK_PATH` and `PICO_TOOLCHAIN_PATH`.
- Python 3 and Pillow, only to regenerate the animation.

### Run the simulator

```sh
make run
```

Headless snapshot of family 0 after pressing A, A, Y:

```sh
./sim --snapshot view.bmp 0 aay
```

In key sequences, `L R U D` are the arrows and lowercase `r` resets the view.

### Build and flash the Pico

```sh
make pico     # builds pico/build/fractal_pico.uf2
make flash    # flashes it and reboots the board
```

The board must be in BOOTSEL mode (plug it in while holding BOOTSEL); if it is
already running this firmware, `picotool -f` reboots it into BOOTSEL.

### Benchmarks

```sh
make bench && ./bench    # desktop: timings and result hashes on fixed views
make pico-bench          # Pico: timings printed over USB serial
```

Results are in `bench-baseline.txt` (desktop) and `bench-pico.txt` (Pico).

### Regenerate the animation

```sh
make sim
python3 docs/make_animation.py
```

## Usage

| Action | Pico 2 | Simulator |
|---|---|---|
| Pan | joystick | arrows |
| Zoom in / out | A / B | A / B |
| Next palette | X | X |
| Catalog ↔ figure | Y | Y |
| Next family | joystick press | F |
| Reset view | A + B | R |
| Quit | — | Esc / Q |

## Background

Given `c ∈ ℂ`, iterate `zₙ₊₁ = zₙ² + c`.

- **Mandelbrot set** `M`: the values of `c` for which the orbit of `z₀ = 0`
  stays bounded.
- **Filled Julia set** `K_c`: for a fixed `c`, the starting points `z₀` whose
  orbit stays bounded.
- If `|zₙ| > 2` the orbit diverges. The program counts the iterations `n`
  before this happens (*escape time*), capped at `max_iter`, which grows with
  zoom (`100 + 50·log₂(zoom)`); `n = max_iter` is drawn black.

## Design

### Catalog and figure

| | **Catalog** | **Figure** |
|---|---|---|
| Pixel | `c` | `z₀` |
| Fixed | `z₀ = 0` | `c` |
| For `z² + c` | `M` | `K_c` |

The value of `c` is shown in the top-left corner: in the catalog it is the
point under the crosshair and follows the view; in the figure it is fixed.
Y switches from the catalog to the figure of the `c` under the crosshair, and
back to the catalog view it came from.

<table>
<tr>
<td><img src="docs/catalog.png" width="300" alt="Catalog"></td>
<td><img src="docs/figure.png" width="300" alt="Figure of the same c"></td>
</tr>
<tr>
<td align="center">Catalog</td>
<td align="center">Figure of the same <code>c</code></td>
</tr>
</table>

### Performance

- **`float` at shallow zoom, `double` at depth.** On the Pico 2 `float` is
  about ten times faster than `double` (320 ms vs 3187 ms, measured). `float`
  is used while the view is wider than `1e-3`, `double` below. The family loops
  are written once in `src/fractal_loops.h` and compiled for both types.
- **Perturbation rendering.** At depth, in the Mandelbrot catalog, only the
  orbit of the view centre is computed in `double`; every other pixel iterates
  its deviation from that orbit in `float`, with rebasing. About four times
  faster than `double` at width `1e-9`.

### Project layout

```
src/          computation core, overlay, desktop simulator and benchmark
pico/         firmware: display driver, progressive dual-core rendering, benchmark
docs/         animation script and README images
reference/    earlier standalone version that renders to BMP/PPM, with tests
```

The core (`src/fractal.c`, `src/fractal_loops.h`, `src/overlay.c`) has no
platform dependencies and is compiled unchanged for both targets.

## Limitations

- Depth is limited by `double` precision: below a view width of about `1e-13`
  adjacent pixels can no longer be told apart.
- Perturbation is implemented only for the Mandelbrot catalog. Julia figures
  and the other families use `double` below `1e-3` and are about ten times
  slower there.
- Colours come from the integer escape count, so colour bands are visible
  (no smooth colouring).
- Pan step (24 pixels) and zoom factor (1.5×) are fixed.
- The non-holomorphic families (Burning Ship, Tricorn, Heart, Buffalo,
  Custom) do not satisfy the Mandelbrot/Julia connectivity properties.
- Simulator timings do not reflect the Pico: the desktop is hundreds of times
  faster.
