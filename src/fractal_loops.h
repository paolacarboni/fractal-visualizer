/*
 * I cicli delle famiglie, scritti una volta sola e compilati due volte.
 *
 * Questo file NON è un header normale: fractal.c lo include due volte,
 * cambiando ogni volta il significato di queste parole:
 *
 *   REAL      il tipo dei numeri: double oppure float
 *   NAME(x)   il nome della funzione: x_d per double, x_f per float
 *   R(x)      una costante numerica nel tipo giusto: R(2.0)
 *   ABS(x)    il valore assoluto nel tipo giusto
 *   MANDELBROT   la funzione da usare per il catalogo del Mandelbrot
 *
 * Così le formule esistono in una sola copia, e da quella copia nascono
 * la versione precisa (double) e quella veloce (float): sul Pico la
 * seconda è dieci volte più rapida, ma ha solo 7 cifre.
 *
 * Attenzione, scrivendo qui dentro: i numeri vanno sempre dentro R(...).
 * Un "2.0" nudo è un double, e basta quello a far fare tutto il conto in
 * double anche nella versione float, annullando il vantaggio.
 *
 * Ogni funzione riceve il valore di partenza di z e la costante c, e così
 * serve per entrambi i modi: nel catalogo z parte da zero e c è il punto
 * dello schermo, nella figura z è il punto dello schermo e c è fissa.
 */

/* z² + c con z di partenza qualsiasi. Con z = punto dello schermo e c
 * fisso disegna le Julia. */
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

/* Burning Ship: prima del quadrato si toglie il segno a z_re e z_im. */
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

/* Tricorn: come Mandelbrot, ma z_im cambia segno a ogni passo (è il
 * "coniugato" di z). Basta un meno davanti al 2. */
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

/* Multibrot 3: z al cubo invece che al quadrato. */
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

/* Multibrot 4: z alla quarta, cioè il quadrato del quadrato. */
static int NAME(multibrot4)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        /* Primo quadrato: (a, b) = z². Secondo quadrato: (a, b)² + c. */
        REAL a = z_re * z_re - z_im * z_im;
        REAL b = R(2.0) * z_re * z_im;
        z_re = a * a - b * b + c_re;
        z_im = R(2.0) * a * b + c_im;
    }
    return max_iter;
}

/* Cuore: come Mandelbrot, ma nel prodotto z_re entra senza segno. */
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

/* Bufalo: si calcola z² e poi si toglie il segno a tutte e due le parti. */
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
 * La formula personalizzata: QUESTA È DA CAMBIARE A PIACERE.
 *
 * Le due righe segnate calcolano il nuovo z. Così com'è disegna il
 * "Celtic": Mandelbrot con il valore assoluto sulla parte reale.
 * Qualche prova da fare, una alla volta:
 *   - togliere ABS()                         -> torna il Mandelbrot
 *   - mettere ABS() anche attorno a z_im     -> forme a scaglie
 *   - cambiare R(2.0) in R(1.5) o R(3.0)     -> l'insieme si deforma
 *   - sottrarre c invece di sommarlo         -> immagine ribaltata
 * Serve sempre una parte che fa crescere z (un quadrato) e una che
 * dipende dal punto (c). Se la figura esce dallo schermo, va ritoccata
 * la vista di partenza nella tabella FAMILIES, in fractal.c.
 *
 * Ricorda: i numeri si scrivono R(2.0), non 2.0, e il valore assoluto
 * è ABS(), non fabs(). Vedi la spiegazione in cima al file.
 */
static int NAME(custom)(REAL z_re, REAL z_im, REAL c_re, REAL c_im, int max_iter)
{
    for (int n = 0; n < max_iter; n++) {
        if (z_re * z_re + z_im * z_im > R(4.0)) {
            return n;
        }
        REAL z_re_new = ABS(z_re * z_re - z_im * z_im) + c_re; /* <-- */
        z_im = R(2.0) * z_re * z_im + c_im;                    /* <-- */
        z_re = z_re_new;
    }
    return max_iter;
}

/*
 * Sceglie la funzione della famiglia e le passa partenza e costante.
 * (p_re, p_im) è il punto dello schermo, (k_re, k_im) la costante della
 * figura; `flip` dice se la famiglia si guarda capovolta.
 */
static int NAME(iterate)(int family, int mode, int flip, REAL p_re, REAL p_im,
                         REAL k_re, REAL k_im, int max_iter)
{
    /* Capovolta: si cambia segno alla parte immaginaria sia del punto
     * sia della costante. */
    if (flip) {
        p_im = -p_im;
        k_im = -k_im;
    }

    /* Da qui: z è il valore di partenza, c la costante. Le due viste
     * sono speculari: in una varia c, nell'altra varia la partenza. */
    REAL z_re, z_im, c_re, c_im;
    if (mode == MODE_CATALOG) {
        z_re = R(0.0); /* zero è la partenza che dà al catalogo il suo significato */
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
        /* Nel catalogo si usa la funzione con le scorciatoie. */
        if (mode == MODE_CATALOG) {
            return MANDELBROT(c_re, c_im, max_iter);
        }
        return NAME(julia)(z_re, z_im, c_re, c_im, max_iter);

    case FAMILY_INVERSE: {
        /* La costante usata è 1/c = (c_re - c_im i) / (c_re² + c_im²). */
        REAL d = c_re * c_re + c_im * c_im;
        if (d == R(0.0)) {
            return 0; /* 1/0: la costante è "all'infinito", tutto scappa */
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
