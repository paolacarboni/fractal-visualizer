CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDLIBS  = -lm

CORE    = src/fractal.c src/palette.c
HEADERS = src/fractal.h src/palette.h src/image.h

.PHONY: all test demo clean

all: fractal

fractal: src/main.c src/image.c $(CORE) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ src/main.c src/image.c $(CORE) $(LDLIBS)

test_fractal: tests/test_fractal.c $(CORE) $(HEADERS)
	$(CC) $(CFLAGS) -Isrc -o $@ tests/test_fractal.c $(CORE) $(LDLIBS)

test: test_fractal
	./test_fractal

# Tre viste di esempio, a zoom crescente.
demo: fractal
	./fractal -s 720x720 -o out/01-intero.bmp
	./fractal -s 720x720 -x -0.7453 -y 0.1127 -w 0.0065 -p 1 -o out/02-valle-cavallucci.bmp
	./fractal -s 720x720 -x -0.743643887 -y 0.131825904 -w 0.00005 -p 2 -o out/03-spirale.bmp

clean:
	rm -f fractal test_fractal out/*.bmp out/*.ppm
