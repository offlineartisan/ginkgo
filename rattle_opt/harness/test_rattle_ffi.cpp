// SPDX-License-Identifier: BSD-3-Clause
// Direct C++ FFI parity test comparing unmodified/backported Ginkgo C++ bit_rev
// against proved Rattle base & opt kernels in libginkgo_rattle.so.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "ginkgo_rattle.h"

namespace gko {
namespace kernels {
namespace omp {
namespace fft {
int64_t bit_rev(int64_t i, int64_t size);
}
}  // namespace omp
}  // namespace kernels
}  // namespace gko

static int64_t ref_bit_rev_div(int64_t i, int64_t size)
{
    int64_t rev = 0;
    for (int64_t fwd = 1, bwd = size / 2; fwd < size; fwd *= 2, bwd /= 2) {
        rev |= ((i / fwd) & 1) * bwd;
    }
    return rev;
}

int main()
{
    int64_t checked = 0;
    // Exhaustive scalar check for all w = 0..16
    for (uint32_t w = 0; w <= 16; w++) {
        int64_t size = int64_t{1} << w;
        for (int64_t k = 0; k < size; k++) {
            uint64_t r_base = ginkgo_rattle_bit_rev_div_base(static_cast<uint64_t>(k), w);
            uint64_t r_opt = ginkgo_rattle_bit_rev_swar_opt(static_cast<uint64_t>(k), w);
            int64_t r_ref = ref_bit_rev_div(k, size);
            int64_t r_cpp = gko::kernels::omp::fft::bit_rev(k, size);
            if (r_base != r_opt || r_opt != static_cast<uint64_t>(r_ref) ||
                r_opt != static_cast<uint64_t>(r_cpp)) {
                fprintf(stderr,
                        "MISMATCH w=%u k=%ld: base=%lu opt=%lu ref=%ld cpp=%ld\n",
                        w, static_cast<long>(k), static_cast<unsigned long>(r_base),
                        static_cast<unsigned long>(r_opt), static_cast<long>(r_ref),
                        static_cast<long>(r_cpp));
                return 1;
            }
            // Involution check
            if (ginkgo_rattle_bit_rev_swar_opt(r_opt, w) != static_cast<uint64_t>(k)) {
                fprintf(stderr, "INVOLUTION FAIL w=%u k=%ld\n", w, static_cast<long>(k));
                return 1;
            }
            checked++;
        }
    }

    // Batch permutation parity for w = 1..20 + large spot-checks up to w = 62
    for (uint32_t w : {1u, 4u, 8u, 12u, 16u, 20u}) {
        size_t n = size_t{1} << w;
        std::vector<uint64_t> out_base(n), out_opt(n);
        ginkgo_rattle_bit_rev_perm_base(out_base.data(), n, w);
        ginkgo_rattle_bit_rev_perm_opt(out_opt.data(), n, w);
        for (size_t k = 0; k < n; k++) {
            int64_t r_cpp = gko::kernels::omp::fft::bit_rev(
                static_cast<int64_t>(k), static_cast<int64_t>(n));
            if (out_base[k] != out_opt[k] || out_opt[k] != static_cast<uint64_t>(r_cpp)) {
                fprintf(stderr, "BATCH MISMATCH w=%u k=%zu\n", w, k);
                return 1;
            }
        }
    }

    // Large width checks up to w = 62 (max power-of-2 signed int64 size)
    for (uint32_t w : {24u, 31u, 32u, 48u, 62u}) {
        int64_t size = int64_t{1} << w;
        uint64_t mask = (w == 64) ? ~uint64_t{0} : ((uint64_t{1} << w) - 1);
        for (uint64_t v : {uint64_t{0}, uint64_t{1}, uint64_t{2}, uint64_t{0x5a5a5a5aULL},
                           uint64_t{0x123456789abcdefULL}, mask, mask - 1, mask / 3}) {
            uint64_t k = v & mask;
            uint64_t r_base = ginkgo_rattle_bit_rev_div_base(k, w);
            uint64_t r_opt = ginkgo_rattle_bit_rev_swar_opt(k, w);
            int64_t r_cpp = gko::kernels::omp::fft::bit_rev(static_cast<int64_t>(k), size);
            if (r_base != r_opt || r_opt != static_cast<uint64_t>(r_cpp)) {
                fprintf(stderr, "LARGE MISMATCH w=%u k=%lu: base=%lu opt=%lu cpp=%ld\n",
                        w, static_cast<unsigned long>(k), static_cast<unsigned long>(r_base),
                        static_cast<unsigned long>(r_opt), static_cast<long>(r_cpp));
                return 1;
            }
        }
    }

    printf("FFI PARITY PASS: %ld exhaustive checks + batch w=1..20 + large w=24..62 (0 diffs)\n",
           static_cast<long>(checked));
    return 0;
}
