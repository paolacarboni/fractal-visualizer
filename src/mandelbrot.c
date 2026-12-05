/* Prova di mandelbrot() su tre punti. */
#include <stdio.h>

#include "fractal.h"

int main(void)
{
    int max_iter = 100;

    printf("(0, 0)    -> %d\n", mandelbrot(0.0, 0.0, max_iter));
    printf("(2, 2)    -> %d\n", mandelbrot(2.0, 2.0, max_iter));
    printf("(0.26, 0) -> %d\n", mandelbrot(0.26, 0.0, max_iter));

    return 0;
}
