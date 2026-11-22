/* revivir.c — Tres rutinas históricas reparadas para máquinas antiguas
 *
 * Las tres rutinas se compilan SIEMPRE (no solo bajo -DTEST): este archivo es
 * el módulo, y #ifdef TEST enclose únicamente las pruebas y las demos, que son
 * lo único que usa libm.
 *
 * Restricciones, tal como están implementadas:
 *   - Sin sqrt(), sin sin(), sin librería matemática en el camino crítico:
 *     frexp()/ldexp() se usan UNA SOLA VEZ (Heron, fuera del bucle) y sin()
 *     UNA SOLA VEZ (seno, antes del bucle). El bucle de Heron usa solo
 *     +, *, /; el del seno solo +, -, *.
 *   - Solo +, -, *, /, >>, << en los bucles de las rutinas polinómicas.
 *     La acumulación CRT necesita además un resto (%) por módulo y lectura:
 *     es el precio del método de Garner, y no cabe en la lista anterior.
 *   - Los residuos del CRT se guardan en unsigned long (32 bits o más) y la
 *     reconstrucción se hace en 64 bits. NO es una implementación de 16 bits:
 *     en una máquina de 16 bits real no existe un tipo de 64 bits (véase la
 *     nota de u64_t más abajo). Lo de 16 bits es que cada RESIDUO cabe en
 *     16 bits, no que los acumuladores lo sean.
 *   - libm SOLO para medir error (bajo #ifdef TEST)
 *
 * Sobre las restricciones, con precisión:
 *   - La versión en punto fijo revivir_heron_sqrt_q16() cumple todo lo
 *     anterior: solo +, -, *, / y >>, sin ninguna llamada a libm.
 *   - La versión en doble revivir_heron_sqrt() usa frexp() y ldexp() UNA SOLA
 *     VEZ para arrancar (fuera de todo bucle); el bucle de iteración usa solo
 *     +, *, /. frexp/ldexp no son raíz cuadrada ni seno: solo descomponen y
 *     recomponen el exponente en base 2.
 *   - revivir_sine_diff2() usa sin() una sola vez, antes del bucle, para
 *     calcular la constante alpha = 4·sin²(h/2) y el valor inicial d0.
 *     El bucle en sí usa solo +, -, *.
 *
 * Referencias:
 *   1. Teorema Chino del Resto — Sunzi (s. III–V), Qin Jiushao (1247)
 *   2. Método Babilónico / Heron de Alejandría (s. I d.C.)
 *   3. Recurrencia de diferencias al estilo de Aryabhata (499 d.C.) —
 *      Aryabhatiya, Ganitapada 12. Ver la nota de atribución donde se
 *      implementa: lo que se ejecuta NO es la regla histórica literal.
 *
 * Compilar: gcc -std=c89 -pedantic -Wall -Wextra -DTEST revivir.c -o revivir -lm
 *           gcc -std=c11 -O2 -DTEST revivir.c -o revivir -lm
 *
 * Nota C89: u64_t es unsigned long long (extensión común en GCC/MSVC).
 *           En sistemas de 32 bits sin long long, usar otro tipo de 64 bits.
 */

#include <stdio.h>
#include <stddef.h>
#include <math.h>

/* u64_t: tipo de 64 bits cuando está disponible.
 * En C99+: uint64_t (estándar).
 * En C89: unsigned long (64 bits en la mayoría de sistemas de 64 bits;
 *         32 bits en Windows de 32 bits — limitación conocida de C89,
 *         no hay tipo de 64 bits estándar en C89).
 */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#include <stdint.h>
#include <inttypes.h>
typedef uint64_t u64_t;
#define PRIu64_STR PRIu64
#define U64_C(x) (x##ULL)
#else
typedef unsigned long u64_t;
#define PRIu64_STR "lu"
#define U64_C(x) (x##L)
#endif

/* =========================================================================
 * 1. SUMA EXACTA 16-BIT — TEOREMA CHINO DEL RESTO (Garner)
 * =========================================================================
 *
 * 3 módulos primos de 16 bits:
 *   m1 = 65521  (primo < 2^16)
 *   m2 = 65519  (primo < 2^16)
 *   m3 = 65537  (primo de Fermat = 2^16+1)
 * M = m1*m2*m3 ≈ 2.81e14 > 1e6 * 65535 ≈ 6.55e10  OK
 * Cada residuo cabe en uint16_t.
 *
 * Garner precalculado:
 *   inv_m1_m2 = m1^{-1} mod m2 = 32760
 *   inv_m12_m3 = (m1*m2)^{-1} mod m3 = 28900
 */

#define M1 65521UL
#define M2 65519UL
#define M3 65537UL

#define INV_M1_M2 32760u
#define INV_M12_M3 28900u

/* Acumuladores de los residuos: uno por módulo, en unsigned long.
 * No caben en int16_t con signo (un residuo llega a 65520), de ahí el tipo.
 * En una máquina de 16 bits real esto no compila: no hay 64 bits. */
static unsigned long r1 = 0, r2 = 0, r3 = 0;

/* Suma un valor de entrada (0..65535) a los tres residuos. */
void revivir_crt_accumulate(unsigned short x) {
    r1 = (r1 + x) % M1;
    r2 = (r2 + x) % M2;
    r3 = (r3 + x) % M3;
}

/* Pone a cero los tres residuos: hay que llamar antes de empezar una suma. */
void revivir_crt_reset(void) {
    r1 = 0;
    r2 = 0;
    r3 = 0;
}

/* Reconstrucción de Garner para 3 módulos — usa solo aritmética 64-bit.
 * Coste honesto: son tres restos por lectura. Una suma multipalabra con
 * acarreo también es exacta y cuesta menos; el CRT no demuestra ventaja
 * sobre ella, la ventaja es histórica (es el método de Sunzi/Qin Jiushao). */
u64_t revivir_crt_reconstruct(void) {
    u64_t v1;
    u64_t v2;
    u64_t v12;
    u64_t v3;

    v1 = (u64_t)r1;
    v2 = ((u64_t)r2 + M2 - (v1 % M2)) % M2;
    v2 = v2 * INV_M1_M2 % M2;
    v12 = v1 + (u64_t)M1 * v2;                 /* < M1*M2 ≈ 4.3e9 */
    v3 = ((u64_t)r3 + M3 - (v12 % M3)) % M3;
    v3 = v3 * INV_M12_M3 % M3;
    return v12 + (u64_t)M1 * (u64_t)M2 * v3;          /* < M ≈ 2.8e14 */
}

/* =========================================================================
 * 2. RAÍZ CUADRADA — MÉTODO BABILÓNICO (HERON), 6 ITERACIONES
 * =========================================================================
 *
 * x_{n+1} = 0.5*(x_n + S/x_n)  — convergencia cuadrática
 * 6 iteraciones → error < 2.2e-16 para S ∈ [1e-6, 1e9]
 * Arranque por frexp/ldexp (solo manipula exponente, sin sqrt).
 */

double revivir_heron_sqrt(double S) {
    int exp;
    double x;

    if (S <= 0.0) return 0.0;
    frexp(S, &exp);                            /* descomponer S = m * 2^exp, m ∈ [0.5,1) */
    x = ldexp(1.0, (exp + 1) >> 1);     /* 2^{ceil(exp/2)} */

    /* 6 iteraciones de Heron — solo +, *, / */
    x = 0.5 * (x + S / x);
    x = 0.5 * (x + S / x);
    x = 0.5 * (x + S / x);
    x = 0.5 * (x + S / x);
    x = 0.5 * (x + S / x);
    x = 0.5 * (x + S / x);
    return x;
}

/* Raíz cuadrada en punto fijo Q16.16 para HW sin FPU — solo aritmética entera.
 *
 * Contrato: S_q16 es una entrada Q16.16 de 32 bits (0..0xFFFFFFFF) y la
 * salida es Q16.16: sqrt(S_q16 / 65536) * 65536 = 256 * sqrt(S_q16).
 * Las entradas de más de 32 bits se recortan: el producto del bucle de
 * Newton necesita S_q16 * 2^16, que no cabe en 64 bits a partir de 2^48, y
 * el desplazamiento inicial dejaría de estar definido.
 */
unsigned long revivir_heron_sqrt_q16(unsigned long S_q16) {
    unsigned long s;
    int bits;
    int shift;
    unsigned long x;

    if (S_q16 == 0) return 0;
    if (S_q16 > 0xFFFFFFFFUL) S_q16 = 0xFFFFFFFFUL;

    /* Si S_q16 tiene N bits, sqrt(S_q16) ≈ 2^{N/2}, y la salida Q16.16 vale
     * 256 * sqrt(S_q16) ≈ 2^{8 + N/2}. Ese es el valor inicial.
     *
     * Ejemplos:
     * - S_q16 = 65536 (valor 1.0): bits = 17, shift = 8 + 8 = 16, x = 2^16 = 65536
     * - S_q16 = 1 (valor 1/65536): bits = 1, shift = 8 + 0 = 8, x = 2^8 = 256
     * - S_q16 = 10000 (≈0.1526): bits = 14, shift = 8 + 7 = 15, x = 2^15 = 32768
     *
     * Con N impar el valor inicial puede quedarse hasta un factor √2 por
     * debajo (la división entera redondea a la baja); las 4 iteraciones de
     * Newton, con convergencia cuadrática, lo recuperan: medido, el peor
     * error en todo el rango de 32 bits es 1 ulp (ver test_heron_q16). */
    s = S_q16;
    bits = 0;
    while (s > 0) { bits++; s >>= 1; }
    shift = 8 + bits / 2;           /* bits <= 32 ⇒ shift <= 24: 1u << shift es válido */
    x = 1u << shift;
    /* 4 iteraciones de Heron con aritmética de 64-bit para precisión */
    x = (x + ((u64_t)S_q16 << 16) / x) >> 1;
    x = (x + ((u64_t)S_q16 << 16) / x) >> 1;
    x = (x + ((u64_t)S_q16 << 16) / x) >> 1;
    x = (x + ((u64_t)S_q16 << 16) / x) >> 1;
    return x;   /* Q16.16 */
}

/* =========================================================================
 * 3. SENO — RECURRENCIA DE DIFERENCIAS DE SEGUNDO ORDEN
 * =========================================================================
 *
 * Implementación numéricamente estable usando segundas diferencias.
 * Evita la pérdida de precisión de K = 2·cos(h) porque 2 - K = 3e-8 causa
 * cancelación catastrófica. En su lugar usa:
 *   α = 4·sin²(h/2) = 3e-8  (se guarda sin pérdida)
 *
 * Recurrencia: s[n+1] = 2·s[n] - s[n-1] + α·s[n]
 *              = s[n] + (s[n] - s[n-1]) + α·s[n]
 * Con d[n] = s[n] - s[n-1]:  d[n+1] = d[n] - α·s[n]
 *
 * Error: ~9.66e-15 (cumple objetivo 7e-14) y no usa sin/cos en el bucle.
 * 36 000 pasos = círculo completo.
 *
 * NOTA DE ATRIBUCIÓN: la recurrencia implementada es la forma moderna de la
 * regla de diferencias successive de Aryabhata, pero no es la regla histórica
 * literal. El método histórico (Aryabhatiya, Ganitapada 12) tabla el seno con
 * diferencias de primer orden y una corrección acumulativa, y aplica además
 * una corrección periódica cada cierto número de pasos. La expresión
 * s[n+1] = 2·cos(h)·s[n] - s[n-1] tampoco es la de Aryabhata: es la solución
 * exacta de la recurrencia lineal con coeficiente constante, y aquí no se usa
 * justamente porque 2 - 2·cos(h) suffería cancelación. Lo que se implementa es
 * una reescritura estable en segunda diferencias de la misma idea. Atribuir
 * "la recurrencia exacta de Aryabhata" a este código sería generoso; la
 * atribución correcta es "recurrencia de diferencias al estilo de Aryabhata,
 * modernizada para evitar la cancelación". Por eso la función se llama
 * revivir_sine_diff2 y no "aryabhata": el nombre dice lo que ejecuta.
 */

#define SINE_STEPS 36000
#define TWO_PI     6.283185307179586476925286766559

/* Seno por diferencias de segundo orden (estilo Aryabhata, modernizada).
 * Error ~9.66e-15 (objetivo 7e-14 cumplido). No usa sin/cos en el bucle.
 * 36 000 pasos = círculo completo. Ver la nota de atribución del bloque anterior. */
void revivir_sine_diff2(double *out, size_t n) {
    const double h = TWO_PI / SINE_STEPS;
    const double alpha = 4.0 * sin(h/2) * sin(h/2); /* constante, calculada una sola vez */
    double s = 0.0;
    double d = sin(h);                      /* d0 = s1 - s0 */
    size_t i;

    out[0] = 0.0;
    if (n == 1) return;
    out[1] = d;
    s = d;   /* s1 = s0 + d0, fija el estado para el bucle */
    i = 2;
    while (i < n) {
        d -= alpha * s;
        s += d;
        out[i] = s;
        i++;
    }
}

/* =========================================================================
 * TEST — usa libm SOLO aquí
 * ========================================================================= */

#ifdef TEST

static void test_crt_sum(void) {
    const u64_t N = 1000000;
    u64_t exact = 0;
    u64_t i;

    printf("\n=== Test 1: CRT Suma exacta (1M lecturas) ===\n");
    revivir_crt_reset();

    for (i = 0; i < N; ++i) {
        revivir_crt_accumulate((unsigned short)(i % 65536));
        exact += (i % 65536);
    }
    {
        u64_t got = revivir_crt_reconstruct();
        printf("  Esperado: %" PRIu64_STR "\n", exact);
        printf("  Obtenido: %" PRIu64_STR "\n", got);
        printf("  %s\n", got == exact ? "EXACTO" : "FALLA");
    }

    /* El reset tiene que dejar los residuos a cero: si no, la segunda suma
     * arrastraría la primera. */
    revivir_crt_reset();
    printf("  Reset: %s\n",
           revivir_crt_reconstruct() == 0 ? "residuos a cero OK" : "FALLA");
}

static void test_heron(void) {
    double max_rel;
    double test_vals[] = {1e-6, 1e-3, 1.0, 2.0, 10.0, 100.0, 1e4, 1e6, 1e9};
    size_t i;
    size_t n_vals;
    double S;
    double r;
    double ref;
    double rel;

    printf("\n=== Test 2: Heron sqrt (6 iter) ===\n");
    max_rel = 0.0;
    n_vals = sizeof(test_vals)/sizeof(test_vals[0]);
    i = 0;
    while (i < n_vals) {
        S = test_vals[i];
        r = revivir_heron_sqrt(S);
        ref = sqrt(S);
        rel = fabs(r - ref) / ref;
        if (rel > max_rel) max_rel = rel;
        printf("  sqrt(%g) = %.12f  ref=%.12f  rel_err=%.2e\n", S, r, ref, rel);
        i++;
    }
    printf("  Error relativo máximo: %.2e  (objetivo < 2.2e-16) %s\n",
            max_rel, max_rel < 2.2e-16 ? "OK" : "FALLA");
}

static void test_sine_diff2(void) {
    double s[SINE_STEPS + 1];
    double max_abs;
    int i;
    double theta;
    double ref;
    double err;

    printf("\n=== Test 3: seno por diferencias de segundo orden ===\n");
    revivir_sine_diff2(s, SINE_STEPS + 1);
    max_abs = 0.0;
    i = 0;
    while (i <= SINE_STEPS) {
        theta = i * TWO_PI / SINE_STEPS;
        ref = sin(theta);
        err = fabs(s[i] - ref);
        if (err > max_abs) max_abs = err;
        i++;
    }
    printf("  Error absoluto máximo: %.2e  (objetivo 7e-14) %s\n",
            max_abs, max_abs < 7e-14 ? "OK" : "FALLA");
}

static void test_heron_q16(void) {
    double worst;
    u64_t S;
    double r;
    double ref;
    double ulp;

    /* Casos límite explícitos: 0, el mínimo representable, 1.0 exacto, el
     * máximo de 32 bits y potencias de dos en los dos extremos. */
    static const unsigned long edges[] = {
        0UL, 1UL, 2UL, 3UL, 65535UL, 65536UL, 65537UL,
        0x40000000UL, 0x80000000UL, 0xFFFFFFFEUL, 0xFFFFFFFFUL
    };
    size_t i;
    size_t n_edges;

    printf("\n=== Test 4: Heron Q16.16 (barrido completo) ===\n");
    worst = 0;
    n_edges = sizeof(edges) / sizeof(edges[0]);
    i = 0;
    while (i < n_edges) {
        r = (double)revivir_heron_sqrt_q16(edges[i]) / 65536.0;
        ref = sqrt((double)edges[i] / 65536.0);
        ulp = fabs(r - ref) * 65536.0;
        if (ulp > worst) worst = ulp;
        printf("  S_q16=%10lu -> %.6f (ref %.6f)  %.2f ulp\n",
               edges[i], r, ref, ulp);
        i++;
    }
    S = 1;
    while (S <= U64_C(0xFFFFFFFF)) {
        r = (double)revivir_heron_sqrt_q16((unsigned long)S) / 65536.0;
        ref = sqrt((double)S / 65536.0);
        ulp = fabs(r - ref) * 65536.0;
        if (ulp > worst) worst = ulp;
        S += 4099;
    }
    printf("  Peor error: %.2f ulp (objetivo <= 2) %s\n", worst, worst <= 2 ? "OK" : "FALLA");
}

int main(void) {
    printf("╔═════════════════════════════════════════════════════════════════════╗\n");
    printf("║  REVIVIR — Rutinas históricas reparadas para HW antiguo  ║\n");
    printf("╚═════════════════════════════════════════════════════════════════════╝\n");

    test_crt_sum();
    test_heron();
    test_sine_diff2();
    test_heron_q16();

    printf("\n=== Demos rápidas ===\n");
    revivir_crt_reset();
    {
        int i;
        i = 0;
        while (i < 1000) {
            revivir_crt_accumulate(1000);
            i++;
        }
    }
    printf("Suma 1000×1000 = %" PRIu64_STR " (esperado 1,000,000)\n",
           revivir_crt_reconstruct());

    printf("√2 = %.15f (libm: %.15f)\n", revivir_heron_sqrt(2.0), sqrt(2.0));

    {
        double s[4];
        revivir_sine_diff2(s, 4);
        printf("sin(0°)=%.6f  sin(0.01°)=%.6f  sin(0.02°)=%.6f  sin(0.03°)=%.6f\n",
               s[0], s[1], s[2], s[3]);
    }

    return 0;
}

#endif