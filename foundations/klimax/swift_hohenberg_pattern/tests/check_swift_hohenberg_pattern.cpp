#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "klimax/swift_hohenberg_pattern.hpp"

int main() {
    klimax::SwiftHohenbergParams p{};
    p.control_r = 0.36;
    p.preferred_k0 = 1.5;
    p.probe_k = 1.6;

    const auto r = klimax::evaluate_swift_hohenberg(p);
    assert(r.pattern_active);
    assert(std::abs(r.sigma_peak - 0.36) < 1e-12);
    // dk2 = 1.6^2 - 1.5^2 = 2.56 - 2.25 = 0.31 -> sigma_probe = 0.36 - 0.0961 = 0.2639
    assert(std::abs(r.sigma_probe - 0.2639) < 1e-12);
    assert(r.probe_in_neutral_band);
    // 3 * 0.0961 = 0.2883 < 0.36 -> Eckhaus stable
    assert(r.probe_eckhaus_stable);
    // amplitude_peak = sqrt(4/3 * 0.36) = sqrt(0.48)
    assert(std::abs(r.amplitude_peak - std::sqrt(0.48)) < 1e-12);
    // free_energy_peak = -0.36^2 / 6 = -0.0216
    assert(std::abs(r.free_energy_peak + 0.0216) < 1e-12);
    // exact Eckhaus-to-Neutral wavenumber-squared ratio = 1/sqrt(3)
    assert(std::abs(r.eckhaus_to_neutral_sq_ratio - 1.0 / std::sqrt(3.0)) < 1e-12);
    // neutral band contains Eckhaus band strictly
    assert(r.k_neutral_lo < r.k_eckhaus_lo);
    assert(r.k_eckhaus_hi < r.k_neutral_hi);

    // Probe in neutral-unstable but Eckhaus-unstable wing: dk2^2 = 0.20 (between 0.12 and 0.36)
    p.probe_k = std::sqrt(2.25 + std::sqrt(0.20));
    const auto r_wing = klimax::evaluate_swift_hohenberg(p);
    assert(r_wing.probe_in_neutral_band);
    assert(!r_wing.probe_eckhaus_stable);

    // Subcritical r < 0 -> no pattern
    p.control_r = -0.1;
    const auto r_sub = klimax::evaluate_swift_hohenberg(p);
    assert(!r_sub.pattern_active);
    assert(std::abs(r_sub.amplitude_peak) < 1e-12);
    assert(std::abs(r_sub.free_energy_peak) < 1e-12);
    return 0;
}
