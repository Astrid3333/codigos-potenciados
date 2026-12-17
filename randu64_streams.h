/* randu64_streams.h - LCG 64 bits con incremento + finalizador SplitMix64
 *
 * Estado:  s = A*s + c mod 2^64,  A = 0x5851F42D4C957F2D,  c impar.
 *          Hull-Dobell: A-1 divisible por 4 (A mod 4 = 1) y c impar
 *          -> periodo COMPLETO 2^64 para cada stream.
 * Streams: cada stream_id da un c distinto -> secuencias distintas.
 * Salida:  finalizador SplitMix64 (biyeccion) sobre el estado.
 *
 * Uso:
 *   randu64_stream g;
 *   randu64_seed(&g, stream_id, seed);
 *   uint64_t r = randu64_step(&g);
 *
 * No apto para criptografia. Validar con pruebas estadisticas antes de usar.
 */
#ifndef RANDU64_STREAMS_H
#define RANDU64_STREAMS_H

#include <stdint.h>

typedef struct { uint64_t s; uint64_t c; } randu64_stream;

static inline uint64_t randu64_step(randu64_stream *g) {
    g->s = 0x5851F42D4C957F2DULL * g->s + g->c;
    uint64_t z = g->s;
    z ^= z >> 30; z *= 0xBF58476D1CE4E5B9ULL;
    z ^= z >> 27; z *= 0x94D049BB133111EBULL;
    z ^= z >> 31;
    return z;
}

static inline void randu64_seed(randu64_stream *g, uint64_t stream_id, uint64_t seed) {
    g->c = (stream_id << 1) | 1ULL;   /* c impar, distinto por stream */
    g->s = 0;
    randu64_step(g);
    g->s += seed;
    randu64_step(g);
}

#endif /* RANDU64_STREAMS_H */
