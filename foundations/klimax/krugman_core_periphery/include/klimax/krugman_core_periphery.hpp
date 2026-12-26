#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::krugman_core_periphery {

struct KrugmanCPConfig {
    double elasticity_sigma = 5.0; // sigma > 1
    double mfg_share_mu = 0.40;    // mu in (0, 1)
    double trade_freeness_phi = 0.55; // phi = T^(1 - sigma) in (0, 1)
};

struct TomahawkPoint {
    double phi = 0.0;
    double real_wage_ratio_at_core = 0.0; // omega2/omega1 at lam=1 (<1 => core sustainable)
    double sym_slope_dlogw = 0.0;         // >0 => symmetric dispersion unstable
};

struct KrugmanCPResult {
    bool no_black_hole_holds = true;
    double break_point_phi_b = 0.0;
    double sustain_point_phi_s = 0.0;
    double hysteresis_width = 0.0;
    double real_wage_ratio_at_core = 0.0;
    double sym_stability_slope = 0.0;
    bool core_sustainable = false;
    bool dispersion_stable = false;
    bool in_tomahawk_hysteresis = false;
    double implied_iceberg_tau = 1.0;
    std::vector<TomahawkPoint> tomahawk_sweep;
};

inline double core_omega2_over_omega1(double phi, double sigma, double mu) noexcept {
    const double p = std::clamp(phi, 1e-4, 1.0);
    const double nom = ((sigma + mu) * p * p + (sigma - mu)) / (2.0 * sigma * p);
    return std::pow(p, mu / (sigma - 1.0)) * nom;
}

inline double sym_dlog_omega(double phi, double sigma, double mu) noexcept {
    // Exact derivative d(log(omega1/omega2))/d(lam) at lam = 1/2 from Forslid-Ottaviano (2003):
    const double num = -4.0 * (phi - 1.0) * (
        mu * mu * (phi - 1.0) + 2.0 * mu * sigma * (phi + 1.0) - mu * (phi + 1.0)
        + sigma * sigma * (phi - 1.0) - sigma * (phi - 1.0));
    //Wait: check sign directly via exact polynomial factorization:
    // Numerator factor = (sigma+mu)*(sigma-1+mu)*phi - (sigma-mu)*(sigma-1-mu)
    const double poly = (sigma + mu) * (sigma - 1.0 + mu) * phi - (sigma - mu) * (sigma - 1.0 - mu);
    const double den = (phi + 1.0) * (sigma - 1.0) * ((sigma + mu) * phi + (sigma - mu));
    (void)num;
    return 4.0 * (1.0 - phi) * poly / den;
}

inline KrugmanCPResult analyze(const KrugmanCPConfig& cfg) {
    const double sigma = std::clamp(cfg.elasticity_sigma, 1.8, 12.0);
    const double mu = std::clamp(cfg.mfg_share_mu, 0.05, 0.90);
    const double phi = std::clamp(cfg.trade_freeness_phi, 0.02, 0.98);

    KrugmanCPResult out;
    out.no_black_hole_holds = (mu < (sigma - 1.0));
    out.implied_iceberg_tau = std::pow(phi, -1.0 / (sigma - 1.0));

    if (out.no_black_hole_holds) {
        out.break_point_phi_b = ((sigma - mu) * (sigma - 1.0 - mu)) /
                                ((sigma + mu) * (sigma - 1.0 + mu));
        // Bisect exact sustain point phi_s in (1e-4, phi_b) where core_omega2_over_omega1 == 1
        double lo = 1e-4, hi = std::max(1e-3, out.break_point_phi_b);
        for (int it = 0; it < 60; ++it) {
            const double mid = 0.5 * (lo + hi);
            if (core_omega2_over_omega1(mid, sigma, mu) > 1.0) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        out.sustain_point_phi_s = 0.5 * (lo + hi);
    } else {
        out.break_point_phi_b = 0.0;
        out.sustain_point_phi_s = 0.0;
    }

    out.hysteresis_width = std::max(0.0, out.break_point_phi_b - out.sustain_point_phi_s);
    out.real_wage_ratio_at_core = core_omega2_over_omega1(phi, sigma, mu);
    out.sym_stability_slope = sym_dlog_omega(phi, sigma, mu);
    out.core_sustainable = (out.real_wage_ratio_at_core <= 1.0 + 1e-12);
    out.dispersion_stable = (out.sym_stability_slope <= 0.0);
    out.in_tomahawk_hysteresis = out.core_sustainable && out.dispersion_stable;

    const std::size_t M = 33;
    out.tomahawk_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double ps = 0.05 + 0.90 * static_cast<double>(i) / static_cast<double>(M - 1);
        out.tomahawk_sweep.push_back({ps, core_omega2_over_omega1(ps, sigma, mu), sym_dlog_omega(ps, sigma, mu)});
    }
    return out;
}

} // namespace klimax::krugman_core_periphery
