/* randu128_advance.c - Salto directo (skip-ahead) para randu128_plus.
 * Compilar: gcc -std=c11 -O2 randu128_advance.c -o randu128_advance
 */
#include <stdio.h>
#include <stdint.h>
#include "randu128_plus.h"

/* Avanza el estado 'delta' pasos: s <- A^delta * s + C_delta (composicion afin). */
static void randu128_advance(randu128_stream *g, uint64_t delta) {
    randu128_u cur_mult = RANDU128_A, cur_plus = g->c;
    randu128_u acc_mult = 1, acc_plus = 0;
    while (delta) {
        if (delta & 1) {
            acc_mult = acc_mult * cur_mult;
            acc_plus = acc_plus * cur_mult + cur_plus;
        }
        cur_plus = (cur_mult + 1) * cur_plus;
        cur_mult = cur_mult * cur_mult;
        delta >>= 1;
    }
    g->s = acc_mult * g->s + acc_plus;
}

int main(void) {
    int ok = 1;
    for (uint64_t id = 0; id < 4; ++id) {
        for (uint64_t d = 1; d <= 5000; d += 997) {
            randu128_stream a, b;
            randu128_seed(&a, id, 12345);
            b = a;
            for (uint64_t i = 0; i < d; ++i) randu128_step(&a);
            randu128_advance(&b, d);
            if (a.s != b.s) { ok = 0; printf("FALLA stream %llu paso %llu\n",
                                (unsigned long long)id, (unsigned long long)d); }
        }
    }
    randu128_stream c; randu128_seed(&c, 7, 99);
    randu128_advance(&c, 1000000000000ULL);
    printf("salto a 10^12 pasos: salida = %016llx\n", (unsigned long long)randu128_step(&c));
    printf(ok ? "skip-ahead: OK (coincide con recorrido lineal)\n"
              : "skip-ahead: FALLA\n");
    return ok ? 0 : 1;
}
