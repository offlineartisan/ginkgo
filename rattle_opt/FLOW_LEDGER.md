# Flow Ledger: `ginkgo-project/ginkgo`

## Step 1: Repo, Rules, Oracle & Shipped Baseline
- **Upstream HEAD:** `08c7b94` (`develop`)
- **License:** BSD-3-Clause (root `LICENSE` + SPDX headers in `omp/matrix/fft_kernels.cpp`, `reference/matrix/fft_kernels.cpp`). Permissive.
- **AI policy:** None stated in `CONTRIBUTING.md` or `.github/pull_request_template.md`.
- **Contributor rule:** `CONTRIBUTING.md:67-85` asks new contributors to add themselves to `contributors.txt` under the BSD-3-Clause declaration.
- **Shipped baseline disassembly (`omp/matrix/fft_kernels.cpp.o`, GCC 16.2.1 `-O3 -DNDEBUG -fPIC -fopenmp`):**
  `gko::kernels::omp::fft::bit_rev(long, long)` emits `cqto; idiv %rcx` inside the loop over every bit of `size`.
- **Shipped baseline timings (AMD Ryzen 9 7900X3D, `OMP_NUM_THREADS=1 taskset -c 0`, median of 20 rounds after 3 warmup):**
  - `bit_rev` `2^8`: 18.7 ns/call
  - `bit_rev` `2^10`: 23.8 ns/call
  - `bit_rev` `2^12`: 26.4 ns/call
  - `bit_rev` `2^16`: 25.5 ns/call
  - `bit_rev` `2^20`: 47.3 ns/call
  - `fft1d 2^10` (`complex<double>`, `nrhs=1`): 0.0385 ms
  - `fft1d 2^12`: 0.1406 ms
  - `fft1d 2^14`: 0.6375 ms
  - `fft1d 2^15`: 3.3430 ms
  - `fft1d 2^16`: 4.8228 ms
  - `fft1d 2^18`: 19.3333 ms
  - `fft2d 64x64`: 0.1188 ms
  - `fft2d 128x128`: 0.5432 ms
  - `fft2d 256x256`: 2.4203 ms
  - `fft2d 512x64`: 1.1426 ms
  - `fft2d 512x512`: 20.7885 ms
  - `fft3d 16x32x64`: 1.4772 ms
  - `fft3d 32x32x32`: 3.3045 ms
  - `fft3d 64x64x64`: 20.3441 ms

## Step 2: Portable Rattle Proofs (`//base`, `//opt`, `//:libginkgo_rattle.so`)
- Reusing `@rattle_dsp_proofs//dsp_core`: `bitrev`, `bitrev_u32`, `test_bit_bitrev`, `bitrev_involution`, `bitrev_injective`.

The base and optimized crates and dsp_core passed the tests in scripts/check.sh.
No added axioms, unsafe blocks, or duplicate core declarations. The bit-reversal
theorems cover the Rattle source models on x86-64 Linux. The specialized shared
library and C++ changes have no such theorem.

## Step 3: Native validation

Release reference and OpenMP FFT tests passed 78 and 24 cases respectively.
Swapping one mask constant in each backend broke the corresponding native test.
ASan/UBSan checked both index helpers. The FFI harness matched 131071 scalar
cases plus batches through 20 bits and sampled widths through 62. The separate
shift-loop index oracle checked all indices through 24 bits and 4096 per width
after that through 62. OpenMP object text grew from 52466 to 55794 bytes.
The largest GCC stack report in both objects was 864 bytes.

The following measurements supersede the early baseline above. GCC 16.2.1
compiled both kernel objects with -O3 -DNDEBUG -fPIC -fopenmp on x86-64 Linux
(AMD Ryzen 9 7900X3D). The harness linked Ginkgo's executor and loaded the two
objects through separate shared wrappers with -Wl,-Bsymbolic-functions.
OMP_NUM_THREADS=1 taskset -c 0, five warmups and 25 alternating rounds.
Each timed shape had equal outputs on the two arms. Rattle permutation rows
compare only the separate FFI models, not the shipped C++.

~~~
=== Interleaved CPU-0 benchmark (25 rounds, 5 warmup; median and min) ===
bit_rev 2^8          11.675 ns (min 11.597) |    3.172 ns (min 2.268) |  3.68x (min  5.11x)
bit_rev 2^10         14.585 ns (min 14.406) |    3.142 ns (min 2.267) |  4.64x (min  6.35x)
bit_rev 2^12         17.496 ns (min 17.349) |    2.435 ns (min 2.274) |  7.19x (min  7.63x)
bit_rev 2^16         23.324 ns (min 23.134) |    2.838 ns (min 2.261) |  8.22x (min 10.23x)
bit_rev 2^20         29.188 ns (min 28.951) |    2.457 ns (min 2.288) | 11.88x (min 12.65x)

=== Rattle FFI bit_rev_perm (base vs opt) ===
rattle_perm 2^12      0.070 ms (min 0.067) |    0.015 ms (min 0.012) |  4.63x (min  5.34x)
rattle_perm 2^16      1.478 ms (min 1.385) |    0.234 ms (min 0.191) |  6.33x (min  7.24x)
rattle_perm 2^20     26.385 ms (min 25.902) |    2.118 ms (min 1.765) | 12.46x (min 14.67x)

=== Full omp::fft::fft (complex<double>, nrhs=1) ===
fft1d_d 2^10          0.032 ms (min 0.032) |    0.019 ms (min 0.019) |  1.73x (min  1.72x)
fft1d_d 2^12          0.137 ms (min 0.136) |    0.071 ms (min 0.070) |  1.93x (min  1.94x)
fft1d_d 2^14          0.634 ms (min 0.610) |    0.315 ms (min 0.295) |  2.01x (min  2.07x)
fft1d_d 2^15          1.347 ms (min 1.307) |    0.656 ms (min 0.628) |  2.05x (min  2.08x)
fft1d_d 2^16          2.869 ms (min 2.753) |    1.509 ms (min 1.329) |  1.90x (min  2.07x)
fft1d_d 2^18         16.715 ms (min 13.282) |    9.979 ms (min 6.434) |  1.67x (min  2.06x)

=== Full omp::fft::fft (complex<float>, nrhs=1) ===
fft1d_f 2^10          0.029 ms (min 0.029) |    0.016 ms (min 0.016) |  1.86x (min  1.86x)
fft1d_f 2^12          0.129 ms (min 0.122) |    0.078 ms (min 0.057) |  1.64x (min  2.16x)
fft1d_f 2^14          0.568 ms (min 0.547) |    0.249 ms (min 0.239) |  2.28x (min  2.29x)
fft1d_f 2^16          2.574 ms (min 2.484) |    1.391 ms (min 1.051) |  1.85x (min  2.36x)

=== Full omp::fft::fft2 (complex<double>, nrhs=1) ===
fft2d_d 64x64         0.120 ms (min 0.119) |    0.056 ms (min 0.055) |  2.15x (min  2.16x)
fft2d_d 128x128       0.544 ms (min 0.526) |    0.240 ms (min 0.223) |  2.27x (min  2.36x)
fft2d_d 256x256       2.509 ms (min 2.412) |    1.128 ms (min 1.001) |  2.22x (min  2.41x)
fft2d_d 512x64        1.232 ms (min 1.124) |    0.580 ms (min 0.471) |  2.12x (min  2.39x)
fft2d_d 512x512      13.882 ms (min 12.477) |    7.472 ms (min 6.349) |  1.86x (min  1.97x)

=== Full omp::fft::fft3 (complex<double>, nrhs=1) ===
fft3d_d 16x32x64      1.450 ms (min 1.311) |    0.788 ms (min 0.638) |  1.84x (min  2.06x)
fft3d_d 32x32x32      1.423 ms (min 1.236) |    0.755 ms (min 0.607) |  1.88x (min  2.04x)
fft3d_d 64x64x64     14.358 ms (min 13.436) |    8.074 ms (min 6.916) |  1.78x (min  1.94x)
~~~
~~~
=== Interleaved CPU-0 benchmark (25 rounds, 5 warmup; median and min) ===
bit_rev 2^8          11.804 ns (min 11.658) |    2.971 ns (min 2.373) |  3.97x (min  4.91x)
bit_rev 2^10         14.693 ns (min 14.624) |    3.059 ns (min 2.281) |  4.80x (min  6.41x)
bit_rev 2^12         17.672 ns (min 17.467) |    2.331 ns (min 2.262) |  7.58x (min  7.72x)
bit_rev 2^16         23.617 ns (min 23.368) |    2.400 ns (min 2.285) |  9.84x (min 10.23x)
bit_rev 2^20         29.473 ns (min 29.133) |    3.498 ns (min 2.304) |  8.43x (min 12.64x)

=== Rattle FFI bit_rev_perm (base vs opt) ===
rattle_perm 2^12      0.062 ms (min 0.062) |    0.011 ms (min 0.009) |  5.90x (min  6.57x)
rattle_perm 2^16      1.339 ms (min 1.316) |    0.143 ms (min 0.110) |  9.37x (min 11.97x)
rattle_perm 2^20     26.777 ms (min 26.466) |    2.452 ms (min 1.753) | 10.92x (min 15.09x)

=== Full omp::fft::fft (complex<double>, nrhs=1) ===
fft1d_d 2^10          0.047 ms (min 0.042) |    0.033 ms (min 0.029) |  1.43x (min  1.48x)
fft1d_d 2^12          0.190 ms (min 0.180) |    0.123 ms (min 0.115) |  1.55x (min  1.57x)
fft1d_d 2^14          0.848 ms (min 0.627) |    0.556 ms (min 0.488) |  1.53x (min  1.29x)
fft1d_d 2^15          1.462 ms (min 1.306) |    0.922 ms (min 0.628) |  1.59x (min  2.08x)
fft1d_d 2^16          3.578 ms (min 2.758) |    2.006 ms (min 1.318) |  1.78x (min  2.09x)
fft1d_d 2^18         12.782 ms (min 12.254) |    6.459 ms (min 6.020) |  1.98x (min  2.04x)

=== Full omp::fft::fft (complex<float>, nrhs=1) ===
fft1d_f 2^10          0.032 ms (min 0.029) |    0.019 ms (min 0.015) |  1.67x (min  1.89x)
fft1d_f 2^12          0.129 ms (min 0.122) |    0.058 ms (min 0.057) |  2.21x (min  2.15x)
fft1d_f 2^14          0.562 ms (min 0.550) |    0.249 ms (min 0.241) |  2.26x (min  2.28x)
fft1d_f 2^16          3.109 ms (min 2.499) |    1.678 ms (min 1.077) |  1.85x (min  2.32x)

=== Full omp::fft::fft2 (complex<double>, nrhs=1) ===
fft2d_d 64x64         0.116 ms (min 0.116) |    0.052 ms (min 0.052) |  2.24x (min  2.24x)
fft2d_d 128x128       0.531 ms (min 0.520) |    0.218 ms (min 0.215) |  2.44x (min  2.42x)
fft2d_d 256x256       2.752 ms (min 2.387) |    1.318 ms (min 0.957) |  2.09x (min  2.49x)
fft2d_d 512x64        1.136 ms (min 1.118) |    0.480 ms (min 0.445) |  2.37x (min  2.51x)
fft2d_d 512x512      11.516 ms (min 10.759) |    4.763 ms (min 4.237) |  2.42x (min  2.54x)

=== Full omp::fft::fft3 (complex<double>, nrhs=1) ===
fft3d_d 16x32x64      1.176 ms (min 1.134) |    0.481 ms (min 0.454) |  2.44x (min  2.50x)
fft3d_d 32x32x32      1.425 ms (min 1.151) |    0.738 ms (min 0.472) |  1.93x (min  2.44x)
fft3d_d 64x64x64     11.325 ms (min 10.904) |    5.014 ms (min 4.569) |  2.26x (min  2.39x)
~~~
