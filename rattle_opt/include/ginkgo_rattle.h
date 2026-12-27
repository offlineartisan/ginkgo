/* SPDX-License-Identifier: MIT */
#ifndef GINKGO_RATTLE_H
#define GINKGO_RATTLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Proved Regime A bit-reversal of the lowest `w` bits of `x`.
 * Precondition: w <= 62.
 */
uint64_t ginkgo_rattle_bit_rev_div_base(uint64_t x, uint32_t w);
uint64_t ginkgo_rattle_bit_rev_swar_opt(uint64_t x, uint32_t w);

/*
 * Write bit_rev(k, 1 << w) for every k in [0, out_len).
 * Preconditions: out_ptr != NULL, w <= 24, out_len <= (1ULL << w).
 */
void ginkgo_rattle_bit_rev_perm_base(uint64_t *out_ptr, size_t out_len, uint32_t w);
void ginkgo_rattle_bit_rev_perm_opt(uint64_t *out_ptr, size_t out_len, uint32_t w);

#ifdef __cplusplus
}
#endif

#endif /* GINKGO_RATTLE_H */
