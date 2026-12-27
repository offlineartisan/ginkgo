#include <complex>
#include <cstdint>
#include <memory>
#include "core/matrix/fft_kernels.hpp"
namespace gko { namespace kernels { namespace omp { namespace fft {
int64 bit_rev(int64 i, int64 size);
} } } }
extern "C" {
int64_t wrap_bit_rev(int64_t i, int64_t size) { return gko::kernels::omp::fft::bit_rev(i, size); }
void wrap_fft_d(void* exec_p, const std::complex<double>* b, std::complex<double>* x, size_t n, size_t nrhs, size_t stride, bool inv, void* buf_p) {
    auto& exec = *reinterpret_cast<std::shared_ptr<const gko::OmpExecutor>*>(exec_p);
    auto& buf = *reinterpret_cast<gko::array<char>*>(buf_p);
    gko::matrix::view::dense<const std::complex<double>> bv{{n, nrhs}, stride, b};
    gko::matrix::view::dense<std::complex<double>> xv{{n, nrhs}, stride, x};
    gko::kernels::omp::fft::fft<double>(exec, bv, xv, inv, buf);
}
void wrap_fft_f(void* exec_p, const std::complex<float>* b, std::complex<float>* x, size_t n, size_t nrhs, size_t stride, bool inv, void* buf_p) {
    auto& exec = *reinterpret_cast<std::shared_ptr<const gko::OmpExecutor>*>(exec_p);
    auto& buf = *reinterpret_cast<gko::array<char>*>(buf_p);
    gko::matrix::view::dense<const std::complex<float>> bv{{n, nrhs}, stride, b};
    gko::matrix::view::dense<std::complex<float>> xv{{n, nrhs}, stride, x};
    gko::kernels::omp::fft::fft<float>(exec, bv, xv, inv, buf);
}
void wrap_fft2_d(void* exec_p, const std::complex<double>* b, std::complex<double>* x, size_t n1, size_t n2, size_t nrhs, size_t stride, bool inv, void* buf_p) {
    auto& exec = *reinterpret_cast<std::shared_ptr<const gko::OmpExecutor>*>(exec_p);
    auto& buf = *reinterpret_cast<gko::array<char>*>(buf_p);
    size_t n = n1 * n2;
    gko::matrix::view::dense<const std::complex<double>> bv{{n, nrhs}, stride, b};
    gko::matrix::view::dense<std::complex<double>> xv{{n, nrhs}, stride, x};
    gko::kernels::omp::fft::fft2<double>(exec, bv, xv, n1, n2, inv, buf);
}
void wrap_fft3_d(void* exec_p, const std::complex<double>* b, std::complex<double>* x, size_t n1, size_t n2, size_t n3, size_t nrhs, size_t stride, bool inv, void* buf_p) {
    auto& exec = *reinterpret_cast<std::shared_ptr<const gko::OmpExecutor>*>(exec_p);
    auto& buf = *reinterpret_cast<gko::array<char>*>(buf_p);
    size_t n = n1 * n2 * n3;
    gko::matrix::view::dense<const std::complex<double>> bv{{n, nrhs}, stride, b};
    gko::matrix::view::dense<std::complex<double>> xv{{n, nrhs}, stride, x};
    gko::kernels::omp::fft::fft3<double>(exec, bv, xv, n1, n2, n3, inv, buf);
}
}
