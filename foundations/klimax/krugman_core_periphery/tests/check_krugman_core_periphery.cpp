#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/krugman_core_periphery.hpp>

int main() {
    using namespace klimax::krugman_core_periphery;
    KrugmanCPConfig cfg{5.0, 0.4, 0.55};
    const auto res = analyze(cfg);
    assert(res.no_black_hole_holds);
    // Exact phi_b = (4.6 * 3.6) / (5.4 * 4.4) = 16.56 / 23.76
    const double expected_b = (4.6 * 3.6) / (5.4 * 4.4);
    assert(std::abs(res.break_point_phi_b - expected_b) < 1e-12);
    assert(res.sustain_point_phi_s < res.break_point_phi_b);
    assert(res.hysteresis_width > 0.0);
    // Verify sustain point equation holds at phi_s
    assert(std::abs(core_omega2_over_omega1(res.sustain_point_phi_s, 5.0, 0.4) - 1.0) < 1e-9);
    // Verify slope vanishes exactly at phi_b
    assert(std::abs(sym_dlog_omega(res.break_point_phi_b, 5.0, 0.4)) < 1e-12);
    return 0;
}
