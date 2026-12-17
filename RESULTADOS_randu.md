# Resultados: randu64_streams y randu128_plus (experimental)

Estado: **experimental**. No apto para criptografía.

## Qué se probó

1. **Prueba 3D de planos (rejilla 100³, 3·10⁶ triples, 8 semillas)**: celdas vacías y chi² frente a la distribución uniforme.
2. **Barrido de 32 semillas** (`barrido32.cpp`) con control Mersenne Twister (`std::mt19937_64`).
3. **PractRand 0.96** sobre salida binaria (`randu_bin.c`).
4. **Control negativo:** RANDU original con PractRand (`randu_control.c`).

## Resultados

### PractRand

| Generador | Hasta | Avisos |
|---|---|---|
| randu64_streams | 128 GB | 1 aviso aislado a 8 GB (BCFN, p ≈ 5·10⁻⁴), sin avisos de 16 a 128 GB |
| randu128_plus | 128 GB | 2 avisos aislados (BCFN a 512 MB; DC6 a 16–32 GB), desaparecen en tamaños siguientes |
| RANDU original (control) | 256 MB | FAIL con p-valores de hasta 10⁻⁹⁹⁷⁸ |

PractRand detecta RANDU de inmediato, así que la prueba es sensible.

### Prueba 3D de celdas vacías (32 semillas)

| Generador | Media vacías (esperado 49 787) | Desv. entre semillas | z medio del chi² | Desv. del z |
|---|---|---|---|---|
| randu64_streams | 49 799 | 191 | −0.02 | 0.91 |
| randu128_plus | 49 804 | 217 | +0.13 | 0.86 |
| MT19937_64 (control) | 49 790 | 195 | +0.11 | 0.91 |

Cociente de varianzas randu128/MT = 1.24 (no significativo con N = 32).

## Límites

- Las pruebas son estadísticas. Pasarlas no demuestra ausencia de defectos ni seguridad criptográfica.
- Los períodos (2⁶² en 64 bits con semilla impar, 2¹²⁸ en 128 bits) son teóricos (Hull–Dobell), no medidos.
- La inicialización de `randu128_seed` no es la de PCG de referencia. El multiplicador y la salida XSL-RR sí coinciden con PCG-64.
- Con 8 semillas las desviaciones estimadas son poco confiables; las conclusiones se basan en 32.

## Uso sugerido

Simulación científica y benchmarks, generación procedural reproducible, efectos visuales y Monte Carlo no adversarial.
No usar para criptografía, claves, ni juegos de azar o con dinero donde la predictibilidad importe.
