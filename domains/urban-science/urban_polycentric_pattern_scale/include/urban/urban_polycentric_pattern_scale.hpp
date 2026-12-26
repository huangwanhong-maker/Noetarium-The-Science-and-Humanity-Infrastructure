#pragma once

#include <algorithm>
#include <array>

#include "klimax/swift_hohenberg_pattern.hpp"

namespace urban {

struct PolycentricPatternInput {
    double agglomeration_drive_r = 0.36;
    double preferred_wavenumber_k0 = 1.5;
    double corridor_length_km = 30.0;
    double probe_wavenumber_k = 1.6;
};

struct PolycentricPatternResult {
    double subcenter_spacing_km = 0.0;
    double predicted_subcenters = 0.0;
    double density_contrast_amplitude = 0.0;
    double probe_growth_rate = 0.0;
    double morphogenetic_energy_drop = 0.0;
    double k_neutral_lo = 0.0;
    double k_neutral_hi = 0.0;
    double k_eckhaus_lo = 0.0;
    double k_eckhaus_hi = 0.0;
    double eckhaus_band_ratio = 0.0;
    bool is_polycentric = false;
    bool probe_in_neutral_band = false;
    bool probe_eckhaus_stable = false;
    std::array<double, 9> k_grid{};
    std::array<double, 9> growth_rate_grid{};
};

[[nodiscard]] inline PolycentricPatternResult evaluate_urban_polycentric_pattern(
    const PolycentricPatternInput& in) noexcept {
    const double length = std::max(1.0, in.corridor_length_km);
    const auto sh = klimax::evaluate_swift_hohenberg(klimax::SwiftHohenbergParams{
        in.agglomeration_drive_r, in.preferred_wavenumber_k0, in.probe_wavenumber_k});

    PolycentricPatternResult out{};
    out.subcenter_spacing_km = sh.lambda_star;
    out.predicted_subcenters = sh.pattern_active ? (length / sh.lambda_star) : 1.0;
    out.density_contrast_amplitude = sh.amplitude_peak;
    out.probe_growth_rate = sh.sigma_probe;
    out.morphogenetic_energy_drop = -sh.free_energy_peak;
    out.k_neutral_lo = sh.k_neutral_lo;
    out.k_neutral_hi = sh.k_neutral_hi;
    out.k_eckhaus_lo = sh.k_eckhaus_lo;
    out.k_eckhaus_hi = sh.k_eckhaus_hi;
    out.eckhaus_band_ratio = sh.eckhaus_to_neutral_sq_ratio;
    out.is_polycentric = sh.pattern_active;
    out.probe_in_neutral_band = sh.probe_in_neutral_band;
    out.probe_eckhaus_stable = sh.probe_eckhaus_stable;
    out.k_grid = sh.k_grid;
    out.growth_rate_grid = sh.sigma_grid;
    return out;
}

}  // namespace urban
