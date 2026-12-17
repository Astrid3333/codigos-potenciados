# codigos-potenciados

Códigos históricos corregidos y generadores experimentales.

## Rama randu64-experimental

Generadores de números pseudoaleatorios de 64 y 128 bits, con pruebas. **Experimental; no apto para criptografía.**

| Archivo | Qué es |
|---|---|
| `randu64_plus.h` | Primera versión de 64 bits, sin streams |
| `randu64_test.c` | Prueba 3D de la versión anterior |
| `randu64_streams.h` | LCG de 64 bits con incremento y streams (SplitMix64 de salida) |
| `randu128_plus.h` | LCG de 128 bits con salida XSL-RR |
| `randu_suite.c` | Prueba 3D de planos y correlación entre streams |
| `randu128_advance.c` | Salto directo (skip-ahead), verificado contra recorrido lineal |
| `randu_bin.c` | Salida binaria para PractRand/TestU01 |
| `randu_control.c` | RANDU original, control negativo para PractRand |
| `barrido32.cpp` | Barrido de 32 semillas con control Mersenne Twister |
| `RESULTADOS_randu.md` | Resultados, límites y uso sugerido |

Compilar, por ejemplo: `gcc -std=c11 -O2 randu_suite.c -o randu_suite -lm`
