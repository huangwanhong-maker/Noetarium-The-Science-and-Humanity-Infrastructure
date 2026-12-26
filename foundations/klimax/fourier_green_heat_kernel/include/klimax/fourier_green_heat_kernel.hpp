#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::fourier_green_heat_kernel {

inline constexpr double kPi = 3.14159265358979323846;

struct HeatGreenConfig {
    double diffusivity_d = 1.5;   // D > 0
    double time_t = 2.0;          // t > 0
    double probe_radius_r = 2.0;  // r >= 0
    double total_heat_q = 100.0;  // Q > 0
};

struct GreenProfilePoint {
    double r = 0.0;
    double temp_1d = 0.0;
    double temp_2d = 0.0;
};

struct HeatGreenResult {
    double peak_temp_1d = 0.0;       // Q / sqrt(4*pi*D*t)
    double peak_temp_2d = 0.0;       // Q / (4*pi*D*t)
    double probe_temp_1d = 0.0;
    double probe_temp_2d = 0.0;
    double mean_sq_disp_1d = 0.0;    // 2 * D * t
    double mean_sq_disp_2d = 0.0;    // 4 * D * t
    double fwhm_radius = 0.0;        // 2 * sqrt(D * t * ln 2)
    double mass_integral_1d = 0.0;   // numerical check == Q
    std::vector<GreenProfilePoint> radial_profile;
};

inline HeatGreenResult analyze(const HeatGreenConfig& cfg) {
    const double D = std::max(0.05, cfg.diffusivity_d);
    const double t = std::max(0.05, cfg.time_t);
    const double r = std::max(0.0, cfg.probe_radius_r);
    const double Q = std::max(1.0, cfg.total_heat_q);

    const double fdt = 4.0 * D * t;
    const double p1 = Q / std::sqrt(kPi * fdt);
    const double p2 = Q / (kPi * fdt);
    const double ex = std::exp(-(r * r) / fdt);

    // Check 1D Gaussian mass conservation over [-8*sqrt(2Dt), +8*sqrt(2Dt)]
    const double sig = std::sqrt(2.0 * D * t);
    const int Nq = 200;
    const double x_hi = 8.0 * sig;
    const double dx = (2.0 * x_hi) / static_cast<double>(Nq);
    double mass = 0.0;
    for (int i = 0; i < Nq; ++i) {
        const double x = -x_hi + (static_cast<double>(i) + 0.5) * dx;
        mass += p1 * std::exp(-(x * x) / fdt) * dx;
    }

    HeatGreenResult out;
    out.peak_temp_1d = p1;
    out.peak_temp_2d = p2;
    out.probe_temp_1d = p1 * ex;
    out.probe_temp_2d = p2 * ex;
    out.mean_sq_disp_1d = 2.0 * D * t;
    out.mean_sq_disp_2d = 4.0 * D * t;
    out.fwhm_radius = 2.0 * std::sqrt(D * t * std::log(2.0));
    out.mass_integral_1d = mass;

    const std::size_t M = 33;
    out.radial_profile.reserve(M);
    const double rmax = 4.0 * sig;
    for (std::size_t i = 0; i < M; ++i) {
        const double ri = rmax * static_cast<double>(i) / static_cast<double>(M - 1);
        const double e = std::exp(-(ri * ri) / fdt);
        out.radial_profile.push_back({ri, p1 * e, p2 * e});
    }
    return out;
}

} // namespace klimax::fourier_green_heat_kernel
