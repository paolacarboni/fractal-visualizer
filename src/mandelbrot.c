/* Passo 1: il punto c appartiene all'insieme di Mandelbrot? */
#include <stdio.h>

#include "fractal.h" /* la funzione mandelbrot() ora vive in fractal.c */

int main(void)
{
    int max_iter = 100;

    printf("(0, 0)    -> %d\n", mandelbrot(0.0, 0.0, max_iter));
    printf("(2, 2)    -> %d\n", mandelbrot(2.0, 2.0, max_iter));
    printf("(0.26, 0) -> %d\n", mandelbrot(0.26, 0.0, max_iter));

    return 0;
}
