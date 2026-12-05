/*
 * Family loops. Not a regular header: fractal.c includes it twice, once
 * for double and once for float, redefining
 *
 *   REAL        number type
 *   NAME(x)     function name (x_d, x_f)
 *   R(x)        constant of the right type: write R(2.0), never 2.0, which
 *               would turn the float version back into double arithmetic
 *   ABS(x)      absolute value of the right type
 *   MANDELBROT  function used for the Mandelbrot catalog
 *
 * Every function takes the starting z and the constant c: catalog and
 * figure differ only in which of the two is the pixel.
 */

/* z² + c from any starting z: Julia sets. */
static int NAME(julia)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        REAL z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = R(2.0) * z_re * z_im + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/* Burning Ship: absolute value of z_re and z_im before squaring. */
static int NAME(burning_ship)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        REAL a = ABS(z_re);
        REAL b = ABS(z_im);
        z_re = a * a - b * b + c_re;
        z_im = R(2.0) * a * b + c_im;
    }
    return max_iter;
}

/* Tricorn: conjugate of z, squared. */
static int NAME(tricorn)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        REAL z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = R(-2.0) * z_re * z_im + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/* Multibrot 3: z³ + c. */
static int NAME(multibrot3)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        REAL re2 = z_re * z_re;
        REAL im2 = z_im * z_im;
        if (re2 + im2 > R(4.0)) {
            return n;
        }
        /* (a + bi)³ = a³ - 3ab² + (3a²b - b³)i */
        REAL z_re_new = z_re * (re2 - R(3.0) * im2) + c_re;
        z_im = z_im * (R(3.0) * re2 - im2) + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/* Multibrot 4: z⁴ + c, as the square of the square. */
static int NAME(multibrot4)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        REAL a = z_re * z_re - z_im * z_im;
        REAL b = R(2.0) * z_re * z_im;
        z_re = a * a - b * b + c_re;
        z_im = R(2.0) * a * b + c_im;
    }
    return max_iter;
}

/* Heart: absolute value of z_re in the product. */
static int NAME(heart)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        REAL z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = R(2.0) * ABS(z_re) * z_im + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/* Buffalo: absolute value of both parts of z². */
static int NAME(buffalo)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        REAL z_re_new = ABS(z_re * z_re - z_im * z_im) + c_re;
        z_im = ABS(R(2.0) * z_re * z_im) + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/*
 * Custom formula, meant to be edited. Currently the "Celtic": absolute
 * value of the real part of z². If the shape leaves the screen, adjust
 * its starting view in FAMILIES (fractal.c).
 */
static int NAME(custom)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        REAL z_re_new = ABS(z_re * z_re - z_im * z_im) + c_re;
        z_im = R(2.0) * z_re * z_im + c_im;
        z_re = z_re_new;
    }
    return max_iter;
}

/*
 * Iterations for pixel (p_re, p_im) in the given family and mode.
 * (k_re, k_im) is the figure constant; flip mirrors the image vertically.
 */
static int NAME(iterate)(int family, int mode, int flip, REAL p_re, REAL p_im,
                         REAL k_re, REAL k_im, int max_iter)
{
    if (flip) {
        p_im = -p_im;
        k_im = -k_im;
    }

    REAL z_re, z_im, c_re, c_im;
    if (mode == MODE_CATALOG) {
        z_re = R(0.0);
        z_im = R(0.0);
        c_re = p_re;
        c_im = p_im;
    } else {
        z_re = p_re;
        z_im = p_im;
        c_re = k_re;
        c_im = k_im;
    }

    switch (family) {
    case FAMILY_MANDELBROT:
        if (mode == MODE_CATALOG) {
            return MANDELBROT(c_re, c_im, max_iter);
        }
        return NAME(julia)(z_re, z_im, c_re, c_im, max_iter);

    case FAMILY_INVERSE: {
        /* 1/c = (c_re - c_im i) / (c_re² + c_im²) */
        REAL d = c_re * c_re + c_im * c_im;
        if (d == R(0.0)) {
            return 0;
        }
        if (mode == MODE_CATALOG) {
            return MANDELBROT(c_re / d, -c_im / d, max_iter);
        }
        return NAME(julia)(z_re, z_im, c_re / d, -c_im / d, max_iter);
    }

    case FAMILY_BURNING_SHIP: return NAME(burning_ship)(z_re, z_im, c_re, c_im, max_iter);
    case FAMILY_TRICORN:      return NAME(tricorn)(z_re, z_im, c_re, c_im, max_iter);
    case FAMILY_MULTIBROT3:   return NAME(multibrot3)(z_re, z_im, c_re, c_im, max_iter);
    case FAMILY_MULTIBROT4:   return NAME(multibrot4)(z_re, z_im, c_re, c_im, max_iter);
    case FAMILY_HEART:        return NAME(heart)(z_re, z_im, c_re, c_im, max_iter);
    case FAMILY_BUFFALO:      return NAME(buffalo)(z_re, z_im, c_re, c_im, max_iter);
    default:                  return NAME(custom)(z_re, z_im, c_re, c_im, max_iter);
    }
}
