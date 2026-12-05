/*
 * Cicli delle famiglie. Non è un header normale: fractal.c lo include due
 * volte, una in double e una in float, ridefinendo
 *
 *   REAL        tipo dei numeri
 *   NAME(x)     nome della funzione (x_d, x_f)
 *   R(x)        costante nel tipo giusto: scrivere R(2.0), mai 2.0, che
 *               farebbe il conto in double anche nella versione float
 *   ABS(x)      valore assoluto nel tipo giusto
 *   MANDELBROT  funzione per il catalogo del Mandelbrot
 *
 * Ogni funzione riceve z di partenza e costante c: catalogo e figura
 * cambiano solo quale dei due è il pixel.
 */

/* z² + c con z di partenza qualsiasi: le Julia. */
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

/* Burning Ship: valore assoluto di z_re e z_im prima del quadrato. */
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

/* Tricorn: coniugato di z al quadrato. */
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

/* Multibrot 4: z⁴ + c, come quadrato del quadrato. */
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

/* Cuore: valore assoluto di z_re nel prodotto. */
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

/* Bufalo: valore assoluto delle due parti di z². */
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
 * Formula personalizzata, da modificare. Ora è il "Celtic": valore
 * assoluto sulla parte reale di z². Se la figura esce dallo schermo, va
 * corretta la vista di partenza in FAMILIES (fractal.c).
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
 * Calcola il pixel (p_re, p_im) per la famiglia e il modo indicati.
 * (k_re, k_im) è la costante della figura; flip capovolge l'immagine.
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
