/* randu128_plus.h - LCG 128 bits con incremento + salida XSL-RR (estilo PCG)
 *
 * Estado:  s = A*s + c mod 2^128. Con c impar y A mod 4 = 1 el periodo es 2^128.
 * Salida:  XSL-RR: x = hi ^ lo; rotacion a la derecha por (s >> 122). 64 bits.
 *
 * Nota: A y el esquema de salida siguen el diseno PCG. Las constantes deben
 * verificarse contra la especificacion oficial de PCG antes de declararlas
 * equivalentes a PCG64.
 */
#ifndef RANDU128_PLUS_H
#define RANDU128_PLUS_H

#include <stdint.h>

typedef unsigned __int128 randu128_u;
typedef struct { randu128_u s; randu128_u c; } randu128_stream;

#define RANDU128_A ((((randu128_u)0x2360ED051FC65DA4ULL) << 64) | (randu128_u)0x4385DF649FCCF645ULL)

static inline uint64_t randu128_rotr(uint64_t x, unsigned r) {
    r &= 63u;
    return r ? (x >> r) | (x << (64u - r)) : x;
}

static inline uint64_t randu128_step(randu128_stream *g) {
    g->s = RANDU128_A * g->s + g->c;
    uint64_t hi = (uint64_t)(g->s >> 64);
    uint64_t lo = (uint64_t)g->s;
    return randu128_rotr(hi ^ lo, (unsigned)(g->s >> 122));
}

static inline void randu128_seed(randu128_stream *g, uint64_t stream_id, uint64_t seed) {
    g->c = (((randu128_u)stream_id) << 1) | 1u;
    g->s = 0;
    randu128_step(g);
    g->s += seed;
    randu128_step(g);
}

#endif /* RANDU128_PLUS_H */
