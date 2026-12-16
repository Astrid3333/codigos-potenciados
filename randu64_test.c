/* randu64_test.c - Prueba de planos 3D (celdas vacias y chi2) para randu64_plus,
 * RANDU original y randu_plus (fmix32) como control.
 *
 * Compilar: gcc -std=c11 -O2 randu64_test.c -o randu64_test -lm
 * Ejecutar: ./randu64_test [n_triples] [k]
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "randu64_plus.h"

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
    printf("%-22s vacias %6ld  chi2 %10.1f  (gl %ld)\n", name, empty, chi2, ncell - 1);
    free(cnt);
}

int main(int argc, char **argv) {
    long n = argc > 1 ? atol(argv[1]) : 100000;
    int k  = argc > 2 ? atoi(argv[2]) : 20;
    long m = 3 * n;
    double *u = malloc(sizeof(double) * m);

    /* randu64_plus */
    uint64_t s = 1;
    for (long t = 0; t < m; ++t) u[t] = (double)randu64_plus(&s) / 18446744073709551616.0;
    printf("n=%ld triples, k=%d (celdas=%d^3, esperado %.2f por celda)\n", n, k, k, (double)n/((double)k*k*k));
    cells(u, n, k, "randu64_plus");

    /* RANDU original (control de fallo) */
    uint32_t x = 1;
    for (long t = 0; t < m; ++t) { x = (65539u * x) & 0x7FFFFFFFu; u[t] = (double)x / 2147483648.0; }
    cells(u, n, k, "RANDU original");

    /* randu_plus (fmix32) para comparar con la version de 32 bits */
    uint32_t y = 1;
    for (long t = 0; t < m; ++t) {
        y = 65539u * y;
        uint32_t z = y;
        z ^= z >> 16; z *= 0x85ebca6bu; z ^= z >> 13; z *= 0xc2b2ae35u; z ^= z >> 16;
        u[t] = (double)z / 4294967296.0;
    }
    cells(u, n, k, "randu_plus (32 bits)");

    free(u);
    return 0;
}
