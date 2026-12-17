/* randu_bin.c - Escribe salida binaria cruda (64 bits por valor) para
 * pruebas externas como PractRand (RNG_test) o TestU01.
 *
 * Compilar: gcc -std=c11 -O2 randu_bin.c -o randu_bin
 * Uso:      ./randu_bin 64  [stream_id] [seed] | RNG_test stdin64 -multithreaded
 *           ./randu_bin 128 [stream_id] [seed] | RNG_test stdin64 -multithreaded
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "randu64_streams.h"
#include "randu128_plus.h"

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "uso: %s 64|128 [stream_id] [seed]\n", argv[0]); return 1; }
    int bits = atoi(argv[1]);
    uint64_t stream = argc > 2 ? strtoull(argv[2], NULL, 10) : 0;
    uint64_t seed   = argc > 3 ? strtoull(argv[3], NULL, 10) : 1;
    uint64_t buf[4096];

    if (bits == 64) {
        randu64_stream g; randu64_seed(&g, stream, seed);
        for (;;) {
            for (int i = 0; i < 4096; ++i) buf[i] = randu64_step(&g);
            fwrite(buf, sizeof(uint64_t), 4096, stdout);
        }
    } else if (bits == 128) {
        randu128_stream g; randu128_seed(&g, stream, seed);
        for (;;) {
            for (int i = 0; i < 4096; ++i) buf[i] = randu128_step(&g);
            fwrite(buf, sizeof(uint64_t), 4096, stdout);
        }
    }
    fprintf(stderr, "bits debe ser 64 o 128\n");
    return 1;
}
