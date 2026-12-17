// barrido32.cpp - 32 semillas: randu64_streams, randu128_plus y mt19937_64 (control).
// Compilar: g++ -std=c++14 -O2 barrido32.cpp -o barrido32 -lm
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <random>
#include <vector>
extern "C" {
#include "randu64_streams.h"
#include "randu128_plus.h"
}

static void run(const char *name, uint64_t seed, const std::vector<double> &u, long n, int k) {
    long ncell = (long)k * k * k;
    double expct = (double)n / (double)ncell;
    std::vector<long> cnt(ncell, 0);
    for (long t = 0; t < n; ++t) {
        int i = (int)(u[3*t] * k);   if (i >= k) i = k - 1;
        int j = (int)(u[3*t+1] * k); if (j >= k) j = k - 1;
        int l = (int)(u[3*t+2] * k); if (l >= k) l = k - 1;
        cnt[(long)i*k*k + (long)j*k + l]++;
    }
    long empty = 0; double chi2 = 0;
    for (long c = 0; c < ncell; ++c) {
        if (cnt[c] == 0) empty++;
        double d = cnt[c] - expct; chi2 += d*d/expct;
    }
    double z = (chi2 - (ncell - 1)) / std::sqrt(2.0 * (ncell - 1));
    std::printf("%s %llu %ld %.1f %.4f\n", name, (unsigned long long)seed, empty, chi2, z);
}

int main() {
    const long n = 3000000; const int k = 100;
    std::vector<double> u(3 * n);
    std::printf("gen seed vacias chi2 z\n");
    for (uint64_t seed = 1; seed <= 32; ++seed) {
        randu64_stream g; randu64_seed(&g, 0, seed);
        for (long t = 0; t < 3*n; ++t) u[t] = (double)randu64_step(&g) / 18446744073709551616.0;
        run("randu64", seed, u, n, k);

        randu128_stream h; randu128_seed(&h, 0, seed);
        for (long t = 0; t < 3*n; ++t) u[t] = (double)randu128_step(&h) / 18446744073709551616.0;
        run("randu128", seed, u, n, k);

        std::mt19937_64 m(seed);
        for (long t = 0; t < 3*n; ++t) u[t] = (double)m() / 18446744073709551616.0;
        run("mt19937_64", seed, u, n, k);
    }
    return 0;
}
