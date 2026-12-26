#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::turing_reaction_diffusion {

inline constexpr double kPi = 3.14159265358979323846;

struct TuringConfig {
    double a = 1.0;       // activator self-activation a > 0
    double b = -2.0;      // inhibitor suppresses activator b < 0
    double c = 1.5;       // activator excites inhibitor c > 0
    double d = -2.2;      // inhibitor self-damping d < 0 (a + d < 0)
    double du = 1.0;      // activator diffusivity D_u > 0
    double dv = 12.0;     // inhibitor diffusivity D_v > D_u
};

struct DispersionPoint {
    double k = 0.0;
    double det_jk = 0.0;
    double max_growth_re = 0.0;
};

struct TuringResult {
    double trace_j = 0.0;
    double det_j = 0.0;
    bool homogeneous_stable = false;
    double diffusivity_ratio = 0.0;
    double critical_ratio_dc = 0.0;
    bool turing_unstable = false;
    double critical_k2 = 0.0;
    double critical_k = 0.0;
    double critical_wavelength = 0.0;
    double min_det_jk = 0.0;
    double max_growth_rate = 0.0;
    std::vector<DispersionPoint> dispersion_curve;
};

inline TuringResult analyze(const TuringConfig& cfg) {
    const double a = std::max(0.05, cfg.a);
    const double b = std::min(-0.05, cfg.b);
    const double c = std::max(0.05, cfg.c);
    const double d = std::min(-a - 0.05, cfg.d);
    const double du = std::max(0.05, cfg.du);
    const double dv = std::max(0.05, cfg.dv);

    TuringResult out;
    out.trace_j = a + d;
    out.det_j = a * d - b * c;
    out.homogeneous_stable = (out.trace_j < 0.0) && (out.det_j > 0.0);
    out.diffusivity_ratio = dv / du;

    const double root_det = std::sqrt(std::max(0.0, out.det_j));
    const double root_mbc = std::sqrt(std::max(0.0, -b * c));
    out.critical_ratio_dc = std::pow(root_det + root_mbc, 2.0) / (a * a);

    const double cross = dv * a + du * d;
    out.critical_k2 = std::max(0.0, cross / (2.0 * du * dv));
    out.critical_k = std::sqrt(out.critical_k2);
    out.critical_wavelength = (out.critical_k > 1e-9) ? (2.0 * kPi / out.critical_k) : 0.0;

    auto eval_mode = [&](double k) -> DispersionPoint {
        const double k2 = k * k;
        const double trk = out.trace_j - k2 * (du + dv);
        const double detk = du * dv * k2 * k2 - cross * k2 + out.det_j;
        const double disc = trk * trk - 4.0 * detk;
        const double re = (disc >= 0.0) ? 0.5 * (trk + std::sqrt(disc)) : 0.5 * trk;
        return {k, detk, re};
    };

    out.min_det_jk = du * dv * out.critical_k2 * out.critical_k2 - cross * out.critical_k2 + out.det_j;
    out.turing_unstable = out.homogeneous_stable && (cross > 0.0) && (out.min_det_jk < 0.0);
    out.max_growth_rate = eval_mode(out.critical_k).max_growth_re;

    const double k_max = std::max(2.5, 2.4 * std::max(0.6, out.critical_k));
    const std::size_t M = 33;
    out.dispersion_curve.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double k = k_max * static_cast<double>(i) / static_cast<double>(M - 1);
        out.dispersion_curve.push_back(eval_mode(k));
    }
    return out;
}

} // namespace klimax::turing_reaction_diffusion
