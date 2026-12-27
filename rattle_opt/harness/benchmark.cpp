#include <algorithm>
#include <chrono>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
#include <tuple>
#include <vector>
#include "core/matrix/fft_kernels.hpp"
#include "ginkgo_rattle.h"

struct Api {
    int64_t (*bit_rev)(int64_t, int64_t);
    void (*fft_d)(void*, const std::complex<double>*, std::complex<double>*, size_t, size_t, size_t, bool, void*);
    void (*fft_f)(void*, const std::complex<float>*, std::complex<float>*, size_t, size_t, size_t, bool, void*);
    void (*fft2_d)(void*, const std::complex<double>*, std::complex<double>*, size_t, size_t, size_t, size_t, bool, void*);
    void (*fft3_d)(void*, const std::complex<double>*, std::complex<double>*, size_t, size_t, size_t, size_t, size_t, bool, void*);
};

static Api load_api(const char* path) {
    void* h = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!h) { fprintf(stderr, "dlopen %s: %s\n", path, dlerror()); std::exit(1); }
    return {
        (decltype(Api::bit_rev))dlsym(h, "wrap_bit_rev"),
        (decltype(Api::fft_d))dlsym(h, "wrap_fft_d"),
        (decltype(Api::fft_f))dlsym(h, "wrap_fft_f"),
        (decltype(Api::fft2_d))dlsym(h, "wrap_fft2_d"),
        (decltype(Api::fft3_d))dlsym(h, "wrap_fft3_d"),
    };
}

using clk = std::chrono::steady_clock;

template <typename F1, typename F2>
void bench_row(const char* label, F1&& f1, F2&& f2, int warmup, int rounds, double scale = 1.0, const char* unit = "ms") {
    for (int i = 0; i < warmup; i++) { f1(); f2(); }
    std::vector<double> t1(rounds), t2(rounds);
    for (int r = 0; r < rounds; r++) {
        if (r & 1) {
            auto a = clk::now(); f2(); auto b = clk::now(); t2[r] = std::chrono::duration<double, std::milli>(b - a).count() * scale;
            auto c = clk::now(); f1(); auto d = clk::now(); t1[r] = std::chrono::duration<double, std::milli>(d - c).count() * scale;
        } else {
            auto a = clk::now(); f1(); auto b = clk::now(); t1[r] = std::chrono::duration<double, std::milli>(b - a).count() * scale;
            auto c = clk::now(); f2(); auto d = clk::now(); t2[r] = std::chrono::duration<double, std::milli>(d - c).count() * scale;
        }
    }
    std::sort(t1.begin(), t1.end());
    std::sort(t2.begin(), t2.end());
    double m1 = t1[rounds / 2], m2 = t2[rounds / 2];
    printf("%-18s %8.3f %s (min %.3f) | %8.3f %s (min %.3f) | %5.2fx (min %5.2fx)\n",
           label, m1, unit, t1[0], m2, unit, t2[0], m1 / m2, t1[0] / t2[0]);
}

int main() {
    auto s = load_api("./libgko_shipped.so");
    auto p = load_api("./libgko_patched.so");
    auto exec = gko::OmpExecutor::create();
    gko::array<char> buf{exec};
    volatile int64_t sink = 0;

    printf("=== Interleaved CPU-0 benchmark (25 rounds, 5 warmup; median and min) ===\n");
    for (int w : {8, 10, 12, 16, 20}) {
        int64_t n = 1LL << w;
        int iters = (w <= 12) ? (1 << (18 - w)) : 1;
        char lbl[32]; snprintf(lbl, sizeof(lbl), "bit_rev 2^%d", w);
        double scale = 1e6 / (double(n) * iters);
        bench_row(lbl,
            [&]() { int64_t a = 0; for (int it = 0; it < iters; it++) for (int64_t k = 0; k < n; k++) a += s.bit_rev(k, n); sink = a; },
            [&]() { int64_t a = 0; for (int it = 0; it < iters; it++) for (int64_t k = 0; k < n; k++) a += p.bit_rev(k, n); sink = a; },
            5, 25, scale, "ns");
    }

    printf("\n=== Rattle FFI bit_rev_perm (base vs opt) ===\n");
    for (uint32_t w : {12u, 16u, 20u}) {
        size_t n = 1ULL << w;
        std::vector<uint64_t> ob(n), oo(n);
        char lbl[32]; snprintf(lbl, sizeof(lbl), "rattle_perm 2^%u", w);
        bench_row(lbl,
            [&]() { ginkgo_rattle_bit_rev_perm_base(ob.data(), n, w); },
            [&]() { ginkgo_rattle_bit_rev_perm_opt(oo.data(), n, w); },
            5, 25);
        if (ob != oo) return 1;
    }

    printf("\n=== Full omp::fft::fft (complex<double>, nrhs=1) ===\n");
    for (int w : {10, 12, 14, 15, 16, 18}) {
        size_t n = 1ULL << w;
        std::vector<std::complex<double>> in(n, {1.0, 0.5}), o1(n), o2(n);
        for (size_t i = 0; i < n; i++) in[i] *= (i*37)%127;
        char lbl[32]; snprintf(lbl, sizeof(lbl), "fft1d_d 2^%d", w);
        bench_row(lbl,
            [&]() { s.fft_d(&exec, in.data(), o1.data(), n, 1, 1, false, &buf); },
            [&]() { p.fft_d(&exec, in.data(), o2.data(), n, 1, 1, false, &buf); },
            5, 25);
        if (o1 != o2) return 1;
    }

    printf("\n=== Full omp::fft::fft (complex<float>, nrhs=1) ===\n");
    for (int w : {10, 12, 14, 16}) {
        size_t n = 1ULL << w;
        std::vector<std::complex<float>> in(n, {1.0f, 0.5f}), o1(n), o2(n);
        for (size_t i = 0; i < n; i++) in[i] *= (i*37)%127;
        char lbl[32]; snprintf(lbl, sizeof(lbl), "fft1d_f 2^%d", w);
        bench_row(lbl,
            [&]() { s.fft_f(&exec, in.data(), o1.data(), n, 1, 1, false, &buf); },
            [&]() { p.fft_f(&exec, in.data(), o2.data(), n, 1, 1, false, &buf); },
            5, 25);
        if (o1 != o2) return 1;
    }

    printf("\n=== Full omp::fft::fft2 (complex<double>, nrhs=1) ===\n");
    for (auto [n1, n2] : std::vector<std::pair<size_t,size_t>>{{64,64}, {128,128}, {256,256}, {512,64}, {512,512}}) {
        size_t n = n1 * n2;
        std::vector<std::complex<double>> in(n, {1.0, 0.5}), o1(n), o2(n);
        for (size_t i = 0; i < n; i++) in[i] *= (i*37)%127;
        char lbl[32]; snprintf(lbl, sizeof(lbl), "fft2d_d %zux%zu", n1, n2);
        bench_row(lbl,
            [&]() { s.fft2_d(&exec, in.data(), o1.data(), n1, n2, 1, 1, false, &buf); },
            [&]() { p.fft2_d(&exec, in.data(), o2.data(), n1, n2, 1, 1, false, &buf); },
            5, 25);
        if (o1 != o2) return 1;
    }

    printf("\n=== Full omp::fft::fft3 (complex<double>, nrhs=1) ===\n");
    for (auto [n1, n2, n3] : std::vector<std::tuple<size_t,size_t,size_t>>{{16,32,64}, {32,32,32}, {64,64,64}}) {
        size_t n = n1 * n2 * n3;
        std::vector<std::complex<double>> in(n, {1.0, 0.5}), o1(n), o2(n);
        for (size_t i = 0; i < n; i++) in[i] *= (i*37)%127;
        char lbl[32]; snprintf(lbl, sizeof(lbl), "fft3d_d %zux%zux%zu", n1, n2, n3);
        bench_row(lbl,
            [&]() { s.fft3_d(&exec, in.data(), o1.data(), n1, n2, n3, 1, 1, false, &buf); },
            [&]() { p.fft3_d(&exec, in.data(), o2.data(), n1, n2, n3, 1, 1, false, &buf); },
            5, 25);
        if (o1 != o2) return 1;
    }
    return 0;
}
