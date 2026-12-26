#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/fourier_green_heat_kernel.hpp>
int main() {
    const auto r = klimax::fourier_green_heat_kernel::analyze({1.5, 2.0, 2.0, 100.0});
    assert(std::abs(r.mean_sq_disp_2d - 12.0) < 1e-12);
    assert(std::abs(r.mass_integral_1d - 100.0) < 1e-6);
    return 0;
}
