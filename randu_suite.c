/* randu_suite.c - Prueba de planos 3D y correlacion entre streams.
 * Compilar: gcc -std=c11 -O2 randu_suite.c -o randu_suite -lm
 * Ejecutar: ./randu_suite [n_triples] [k]
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include "randu64_streams.h"
#include "randu128_plus.h"

static void cells(const double *u, long n, int k, const char *name) {
    long ncell = (long)k * k * k;
    double expct = (double)n / (double)ncell;
    long *cnt = calloc(ncell, sizeof(long));
    for (long t = 0; t < n; ++t) {
        int i = (int)(u[3*t]     * k); if (i >= k) i = k - 1;
        int j = (int)(u[3*t + 1] * k); if (j >= k) j = k - 1;
        int l = (int)(u[3*t + 2] * k); if (l >= k) l = k - 1;
        cnt[(long)i*k*k + (long)j*k + l]++;
    }
    long empty = 0; double chi2 = 0.0;
    for (long c = 0; c < ncell; ++c) {
        if (cnt[c] == 0) empty++;
        double d = cnt[c] - expct;
        chi2 += d * d / expct;
    }
    printf("%-24s vacias %6ld  chi2 %10.1f  (gl %ld)\n", name, empty, chi2, ncell - 1);
    free(cnt);
}

static double corr(const double *a, const double *b, long n) {
    double ma = 0, mb = 0, sab = 0, saa = 0, sbb = 0;
    for (long t = 0; t < n; ++t) { ma += a[t]; mb += b[t]; }
    ma /= n; mb /= n;
    for (long t = 0; t < n; ++t) {
        double da = a[t] - ma, db = b[t] - mb;
        sab += da*db; saa += da*da; sbb += db*db;
    }
    return sab / sqrt(saa * sbb);
}

int main(int argc, char **argv) {
    long n = argc > 1 ? atol(argv[1]) : 3000000;
    int k  = argc > 2 ? atoi(argv[2]) : 100;
    long m = 3 * n;
    double *u = malloc(sizeof(double) * m);
    double *s0 = malloc(sizeof(double) * n), *s1 = malloc(sizeof(double) * n);

    randu64_stream g; randu64_seed(&g, 0, 1);
    for (long t = 0; t < m; ++t) u[t] = (double)randu64_step(&g) / 18446744073709551616.0;
    printf("n=%ld triples, k=%d (esperado %.2f por celda)\n", n, k, (double)n/((double)k*k*k));
    cells(u, n, k, "randu64_streams");

    randu128_stream h; randu128_seed(&h, 0, 1);
    for (long t = 0; t < m; ++t) u[t] = (double)randu128_step(&h) / 18446744073709551616.0;
    cells(u, n, k, "randu128_plus");

    uint32_t x = 1;
    for (long t = 0; t < m; ++t) { x = (65539u * x) & 0x7FFFFFFFu; u[t] = (double)x / 2147483648.0; }
    cells(u, n, k, "RANDU original");

    /* Correlacion entre dos streams distintos (debe ser ~0, error ~1/sqrt(n)) */
    randu64_stream g0, g1; randu64_seed(&g0, 0, 1); randu64_seed(&g1, 1, 1);
    for (long t = 0; t < n; ++t) {
        s0[t] = (double)randu64_step(&g0) / 18446744073709551616.0;
        s1[t] = (double)randu64_step(&g1) / 18446744073709551616.0;
    }
    printf("corr streams 64 (0 vs 1): %+.5f   (1/sqrt(n) = %.5f)\n", corr(s0, s1, n), 1.0/sqrt((double)n));

    randu128_stream q0, q1; randu128_seed(&q0, 0, 1); randu128_seed(&q1, 1, 1);
    for (long t = 0; t < n; ++t) {
        s0[t] = (double)randu128_step(&q0) / 18446744073709551616.0;
        s1[t] = (double)randu128_step(&q1) / 18446744073709551616.0;
    }
    printf("corr streams 128 (0 vs 1): %+.5f\n", corr(s0, s1, n));

    free(u); free(s0); free(s1);
    return 0;
}
