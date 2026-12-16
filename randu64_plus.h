/* randu64_plus.h - Generador de 64 bits: LCG multiplicativo + finalizador SplitMix64
 *
 * Estado:  s = A * s mod 2^64,  A = 0x5851F42D4C957F2D
 *          A mod 8 = 5  ->  con semilla IMPAR el periodo es 2^62.
 * Salida:  finalizador SplitMix64 (biyeccion) aplicado al estado.
 *
 * Uso:
 *   uint64_t s = seed | 1;          // forzar impar
 *   uint64_t r = randu64_plus(&s);
 *
 * No apto para criptografia. Validar con pruebas estadisticas antes de usar.
 */
#ifndef RANDU64_PLUS_H
#define RANDU64_PLUS_H

#include <stdint.h>

static inline uint64_t randu64_plus(uint64_t *state) {
    *state = 0x5851F42D4C957F2DULL * *state;   /* LCG mod 2^64 */
    uint64_t z = *state;
    z ^= z >> 30; z *= 0xBF58476D1CE4E5B9ULL;   /* SplitMix64 */
    z ^= z >> 27; z *= 0x94D049BB133111EBULL;
    z ^= z >> 31;
    return z;
}

#endif /* RANDU64_PLUS_H */
