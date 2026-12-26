#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::ramsey_cass_koopmans_saddle {

struct RamseyConfig {
    double capital_share_alpha = 0.35; // alpha in (0.1, 0.8)
    double tfp_a = 1.0;                // A > 0
    double depreciation_delta = 0.06;  // delta > 0
    double discount_rho = 0.04;        // rho > 0
    double crra_theta = 2.0;           // theta > 0
};

struct PhasePoint {
    double k = 0.0;
    double c_locus = 0.0;   // k_dot = 0 locus: A*k^alpha - delta*k
    double c_saddle = 0.0;  // linearized stable saddle arm near k*
};

struct RamseyResult {
    double k_star = 0.0;             // Modified Golden Rule capital
    double c_star = 0.0;             // Steady-state consumption
    double y_star = 0.0;             // Steady-state output
    double k_golden_rule = 0.0;      // Golden Rule k_GR > k*
    double c_golden_rule = 0.0;      // Max sustainable consumption c_GR > c*
    double jacobian_trace = 0.0;     // exact rho > 0
    double jacobian_det = 0.0;       // (c*/theta)*f''(k*) < 0
    double lambda_stable = 0.0;      // < 0
    double lambda_unstable = 0.0;    // > 0
    double saddle_slope_dc_dk = 0.0; // exact rho - lambda_stable > 0
    bool dynamic_efficient = false;  // k* < k_GR
    bool saddle_certified = false;   // lam_s < 0 < lam_u
    std::vector<PhasePoint> phase_sweep;
};

inline RamseyResult analyze(const RamseyConfig& cfg) {
    const double alpha = std::clamp(cfg.capital_share_alpha, 0.12, 0.75);
    const double A = std::max(0.2, cfg.tfp_a);
    const double delta = std::clamp(cfg.depreciation_delta, 0.01, 0.25);
    const double rho = std::clamp(cfg.discount_rho, 0.005, 0.25);
    const double theta = std::clamp(cfg.crra_theta, 0.5, 6.0);

    const double k_star = std::pow((alpha * A) / (rho + delta), 1.0 / (1.0 - alpha));
    const double y_star = A * std::pow(k_star, alpha);
    const double c_star = y_star - delta * k_star;

    const double k_gr = std::pow((alpha * A) / delta, 1.0 / (1.0 - alpha));
    const double c_gr = A * std::pow(k_gr, alpha) - delta * k_gr;

    const double fpp = alpha * (alpha - 1.0) * A * std::pow(k_star, alpha - 2.0);
    const double trJ = rho;
    const double detJ = (c_star / theta) * fpp;
    const double disc = std::sqrt(std::max(0.0, trJ * trJ - 4.0 * detJ));
    const double lam_s = 0.5 * (trJ - disc);
    const double lam_u = 0.5 * (trJ + disc);
    // Stable eigenvector of [[rho, -1], [detJ, 0]] satisfies (rho - lam_s)*dk - dc = 0 => dc/dk = rho - lam_s > 0
    const double slope = rho - lam_s;

    RamseyResult out;
    out.k_star = k_star;
    out.c_star = c_star;
    out.y_star = y_star;
    out.k_golden_rule = k_gr;
    out.c_golden_rule = c_gr;
    out.jacobian_trace = trJ;
    out.jacobian_det = detJ;
    out.lambda_stable = lam_s;
    out.lambda_unstable = lam_u;
    out.saddle_slope_dc_dk = slope;
    out.dynamic_efficient = (k_star < k_gr);
    out.saddle_certified = (lam_s < 0.0) && (lam_u > 0.0);

    const double k_max = std::min(1.6 * k_gr, 3.0 * k_star);
    const std::size_t M = 32;
    out.phase_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double k = 0.08 * k_star + (k_max - 0.08 * k_star) * static_cast<double>(i) / static_cast<double>(M - 1);
        const double cloc = std::max(0.0, A * std::pow(k, alpha) - delta * k);
        const double csad = std::max(0.0, c_star + slope * (k - k_star));
        out.phase_sweep.push_back({k, cloc, csad});
    }
    return out;
}

} // namespace klimax::ramsey_cass_koopmans_saddle
