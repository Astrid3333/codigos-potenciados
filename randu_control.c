/* randu_control.c - Salida binaria de RANDU original, empaquetada en 64 bits,
 * como control negativo para PractRand. Debe fallar.
 * Compilar: gcc -std=c11 -O2 randu_control.c -o randu_control
 */
#include <stdio.h>
#include <stdint.h>

int main(void) {
    uint32_t x = 1;
    uint64_t buf[4096];
    for (;;) {
        for (int i = 0; i < 4096; ++i) {
            uint64_t v = 0;
            for (int k = 0; k < 2; ++k) {          /* dos salidas de RANDU por palabra de 64 bits */
                x = (65539u * x) & 0x7FFFFFFFu;
                v = (v << 32) | x;
            }
            buf[i] = v;
        }
        fwrite(buf, sizeof(uint64_t), 4096, stdout);
    }
    return 0;
}
