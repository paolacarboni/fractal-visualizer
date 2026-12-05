CC     ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra

# Opzioni per compilare e collegare SDL2 (installata con: brew install sdl2).
SDL_CFLAGS := $(shell sdl2-config --cflags)
SDL_LIBS   := $(shell sdl2-config --libs)

.PHONY: all run clean

all: mandelbrot sim

# Passo 1: prova della funzione su tre punti.
mandelbrot: src/mandelbrot.c src/fractal.c src/fractal.h src/fractal_loops.h
	$(CC) $(CFLAGS) -o $@ src/mandelbrot.c src/fractal.c -lm

# Simulatore del display del Pico in una finestra.
sim: src/sim.c src/fractal.c src/fractal.h src/fractal_loops.h src/overlay.c src/overlay.h
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ src/sim.c src/fractal.c src/overlay.c $(SDL_LIBS) -lm

run: sim
	./sim

# Banco di prova: tempi e impronta dei risultati su viste fisse.
bench: src/bench.c src/fractal.c src/fractal.h src/fractal_loops.h
	$(CC) $(CFLAGS) -o $@ src/bench.c src/fractal.c -lm

# --- Firmware per il Pico 2 ---------------------------------------------
# Servono: il pico-sdk (qui sotto il percorso), CMake e il compilatore
# arm-none-eabi-gcc (brew install --cask gcc-arm-embedded).
PICO_SDK_PATH ?= $(HOME)/pico/pico-sdk
# Cartella che contiene bin/arm-none-eabi-gcc.
PICO_TOOLCHAIN_PATH ?= /Applications/ArmGNUToolchain/15.3.rel2/arm-none-eabi
UF2 = pico/build/fractal_pico.uf2

.PHONY: pico flash pico-bench

pico:
	cmake -S pico -B pico/build -DPICO_SDK_PATH=$(PICO_SDK_PATH) \
	      -DPICO_TOOLCHAIN_PATH=$(PICO_TOOLCHAIN_PATH) -DPICO_BOARD=pico2
	cmake --build pico/build --parallel

# Carica il firmware sulla scheda e la riavvia. La scheda deve essere in
# modalità BOOTSEL (collegarla tenendo premuto il tasto BOOTSEL); se sta
# già girando questo firmware, -f la porta in BOOTSEL da sola.
flash: pico
	picotool load -f -x $(UF2)

# Carica sul Pico il banco di prova (pico/bench.c): i tempi escono sulla
# seriale USB. Dopo, `make flash` rimette l'esploratore.
pico-bench: pico
	picotool load -f -x pico/build/fractal_bench.uf2

clean:
	rm -f mandelbrot sim bench
	rm -rf pico/build
