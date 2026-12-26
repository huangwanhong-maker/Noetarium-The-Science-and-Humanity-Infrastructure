#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace klimax {

struct SwiftHohenbergParams {
    double control_r = 0.36;
    double preferred_k0 = 1.5;
    double probe_k = 1.6;
};

struct SwiftHohenbergResult {
    double control_r = 0.0;
    double preferred_k0 = 1.5;
    double probe_k = 1.6;
    double sigma_peak = 0.0;
    double sigma_probe = 0.0;
    double lambda_star = 0.0;
    double k_neutral_lo = 0.0;
    double k_neutral_hi = 0.0;
    double k_eckhaus_lo = 0.0;
    double k_eckhaus_hi = 0.0;
    double eckhaus_to_neutral_sq_ratio = 0.0;
    double amplitude_peak = 0.0;
    double amplitude_probe = 0.0;
    double free_energy_peak = 0.0;
    bool pattern_active = false;
    bool probe_in_neutral_band = false;
    bool probe_eckhaus_stable = false;
    std::array<double, 9> k_grid{};
    std::array<double, 9> sigma_grid{};
};

[[nodiscard]] inline double swift_hohenberg_dispersion(
    double r, double k0, double k) noexcept {
    const double dk2 = k * k - k0 * k0;
    return r - dk2 * dk2;
}

[[nodiscard]] inline SwiftHohenbergResult evaluate_swift_hohenberg(
    const SwiftHohenbergParams& p) noexcept {
    constexpr double kTwoPi = 6.283185307179586476925286766559;
    const double k0 = std::max(0.1, p.preferred_k0);
    const double k = std::max(0.0, p.probe_k);
    const double r = p.control_r;

    SwiftHohenbergResult out{};
    out.control_r = r;
    out.preferred_k0 = k0;
    out.probe_k = k;
    out.sigma_peak = r;
    out.sigma_probe = swift_hohenberg_dispersion(r, k0, k);
    out.lambda_star = kTwoPi / k0;
    out.pattern_active = (r > 0.0);

    if (r > 0.0) {
        const double sr = std::sqrt(r);
        const double sre = std::sqrt(r / 3.0);
        const double k02 = k0 * k0;
        out.k_neutral_lo = std::sqrt(std::max(0.0, k02 - sr));
        out.k_neutral_hi = std::sqrt(k02 + sr);
        out.k_eckhaus_lo = std::sqrt(std::max(0.0, k02 - sre));
        out.k_eckhaus_hi = std::sqrt(k02 + sre);
        out.eckhaus_to_neutral_sq_ratio = sre / sr;  // exact 1/sqrt(3)
        out.amplitude_peak = std::sqrt((4.0 / 3.0) * r);
        out.amplitude_probe =
            out.sigma_probe > 0.0 ? std::sqrt((4.0 / 3.0) * out.sigma_probe) : 0.0;
        out.free_energy_peak = -(r * r) / 6.0;
        const double dk2 = k * k - k02;
        out.probe_in_neutral_band = (dk2 * dk2 < r);
        out.probe_eckhaus_stable = (3.0 * dk2 * dk2 < r);
    } else {
        out.k_neutral_lo = k0;
        out.k_neutral_hi = k0;
        out.k_eckhaus_lo = k0;
        out.k_eckhaus_hi = k0;
        out.eckhaus_to_neutral_sq_ratio = 1.0 / std::sqrt(3.0);
        out.amplitude_peak = 0.0;
        out.amplitude_probe = 0.0;
        out.free_energy_peak = 0.0;
        out.probe_in_neutral_band = false;
        out.probe_eckhaus_stable = false;
    }

    const double k_min = 0.25 * k0;
    const double k_max = 1.75 * k0;
    for (std::size_t i = 0; i < 9; ++i) {
        const double frac = static_cast<double>(i) / 8.0;
        const double ki = k_min + frac * (k_max - k_min);
        out.k_grid[i] = ki;
        out.sigma_grid[i] = swift_hohenberg_dispersion(r, k0, ki);
    }
    return out;
}

}  // namespace klimax
