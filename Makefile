CC     ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra

# SDL2 compile and link flags (install with: brew install sdl2).
SDL_CFLAGS := $(shell sdl2-config --cflags)
SDL_LIBS   := $(shell sdl2-config --libs)

.PHONY: all run clean

all: mandelbrot sim

# mandelbrot() on three test points.
mandelbrot: src/mandelbrot.c src/fractal.c src/fractal.h src/fractal_loops.h
	$(CC) $(CFLAGS) -o $@ src/mandelbrot.c src/fractal.c -lm

# Desktop simulator of the Pico display.
sim: src/sim.c src/fractal.c src/fractal.h src/fractal_loops.h src/overlay.c src/overlay.h
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ src/sim.c src/fractal.c src/overlay.c $(SDL_LIBS) -lm

run: sim
	./sim

# Benchmark: timings and result hashes on fixed views.
bench: src/bench.c src/fractal.c src/fractal.h src/fractal_loops.h
	$(CC) $(CFLAGS) -o $@ src/bench.c src/fractal.c -lm

# --- Pico 2 firmware -----------------------------------------------------
# Requires the pico-sdk (path below), CMake and arm-none-eabi-gcc
# (brew install --cask gcc-arm-embedded).
PICO_SDK_PATH ?= $(HOME)/pico/pico-sdk
# Directory containing bin/arm-none-eabi-gcc.
PICO_TOOLCHAIN_PATH ?= /Applications/ArmGNUToolchain/15.3.rel2/arm-none-eabi
UF2 = pico/build/fractal_pico.uf2

.PHONY: pico flash pico-bench

pico:
	cmake -S pico -B pico/build -DPICO_SDK_PATH=$(PICO_SDK_PATH) \
	      -DPICO_TOOLCHAIN_PATH=$(PICO_TOOLCHAIN_PATH) -DPICO_BOARD=pico2
	cmake --build pico/build --parallel

# Flashes the firmware and reboots the board. The board must be in BOOTSEL
# mode (plug it in while holding BOOTSEL); if it is already running this
# firmware, -f reboots it into BOOTSEL automatically.
flash: pico
	picotool load -f -x $(UF2)

# Flashes the benchmark (pico/bench.c); timings are printed over USB
# serial. Run `make flash` afterwards to restore the explorer.
pico-bench: pico
	picotool load -f -x pico/build/fractal_bench.uf2

clean:
	rm -f mandelbrot sim bench
	rm -rf pico/build
