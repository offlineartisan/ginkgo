# Target Sheet: `ginkgo-project/ginkgo`

## Integration & Policy Rules
- **Repository:** `ginkgo-project/ginkgo`
- **Default / PR base branch:** `develop` (`CONTRIBUTING.md:208-211`)
- **Effective license (repo root & target files):** `BSD-3-Clause` (`LICENSE`, SPDX headers in `omp/matrix/fft_kernels.cpp:3` and `reference/matrix/fft_kernels.cpp:3`). Permissive: `rattle-opt` may be published after sanitization.
- **AI policy:** No AI ban found in `CONTRIBUTING.md`, `.github/pull_request_template.md`, or repo docs (mandatory AI disclosure included per `rattlecage-pr`).
- **Contributor agreement / DCO:** `CONTRIBUTING.md:67-85` requires first-time contributors to add themselves to `contributors.txt` in alphabetical order (`Surname Name <email@domain> Institution(s)`), placing contributions under BSD-3-Clause. No `Signed-off-by` DCO bot configured.
- **Formatter:** `.clang-format` (Google-based), `.pre-commit-config.yaml` (clang-format, gersemi, reuse).
- **CI / checks:** GitHub Actions (reduced set by default on PRs) + typos + formatting + ABI diff (`.github/abidiff.sh`).
- **Open overlapping PRs (scouted):** #2223, #2224, #2239/#2242, #2251, #2253, #2245 — none touch `fft_kernels.cpp`.

## Target & Shipped Impact Map
- **Target files:**
  - `omp/matrix/fft_kernels.cpp:50-67,112-116,178-185,278-288`
  - `reference/matrix/fft_kernels.cpp:50-67,110-113,172-178,267-276`
- **Target symbol:** `gko::kernels::omp::fft::bit_rev(int64, int64)` (ABI preserved) and `gko::kernels::reference::fft::bit_rev(int64, int64)`.
- **Shipped callers:** `core/matrix/fft.cpp:171,281,408` (`Fft::apply_impl`, `Fft2::apply_impl`, `Fft3::apply_impl`) -> `omp/matrix/fft_kernels.cpp:115,183,284-285` and `reference/matrix/fft_kernels.cpp:112,176,272-273`.
- **Execution defect / bottleneck:** Unmodified `bit_rev` executes a signed 64-bit `idiv %rcx` on every bit in a loop (`0..log2(size)`), confirmed via `objdump -d`. In `fft2` and `fft3`, `bit_rev(k1, ssize1)` and `bit_rev(k2, ssize2)` are recomputed inside inner loops. In `bit_rev_swap`, `if (i < rev_i)` is checked inside the `rhs` loop.
- **Optimization plan:**
  1. Replace `bit_rev` loop with branchless 64-bit SWAR bit-reversal (`rev64(static_cast<uint64_t>(i)) >> shift`), guarding `size <= 1` and preserving exact signature/ABI.
  2. Hoist `bit_rev(k1, ssize1)` and `bit_rev(k2, ssize2)` out of the inner loops in `fft2` and `fft3`.
  3. Hoist `if (i < rev_i)` outside the `rhs` loop in `bit_rev_swap`.
  4. Apply matching clean change in `reference/matrix/fft_kernels.cpp`.

## Numerical Contract
- **Regime A (Exact integer):** For all `size = 2^w` (`0 <= w <= 62`) and all `0 <= i < size`, `bit_rev_opt(i, size) == bit_rev_base(i, size) == bitrev(w, i)` (0 difference).
- **Floating-point FFT output:** Butterfly stages are untouched; only the permutation index computation is replaced with an identical permutation, so FFT outputs are unchanged.

## Build & Test Configuration
- **Host:** x86-64 Linux, AMD Ryzen 9 7900X3D, GCC 16.2.1, CMake 4.5.1, Ninja.
- **Build command:** `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DGINKGO_BUILD_REFERENCE=ON -DGINKGO_BUILD_OMP=ON -DGINKGO_BUILD_CUDA=OFF -DGINKGO_BUILD_HIP=OFF -DGINKGO_BUILD_SYCL=OFF -DGINKGO_BUILD_TESTS=ON -DGINKGO_BUILD_EXAMPLES=OFF -DGINKGO_BUILD_BENCHMARKS=OFF`
- **Compiler flags (shipped):** `-O3 -DNDEBUG -fPIC -fopenmp`, C++17 (`cxx_std_17`).
- **Sanitizer / alternate checks:** Standalone ASan+UBSan check on modified `fft_kernels.cpp` + exhaustive `bit_rev` parity over all power-of-two sizes up to `2^24` + full `fft`/`fft2`/`fft3` parity + upstream `test_matrix_fft_kernels_omp` and `reference/test/matrix/fft_kernels`.
- **Stack budget:** Constant O(1) stack frame (no dynamic or large stack arrays).
