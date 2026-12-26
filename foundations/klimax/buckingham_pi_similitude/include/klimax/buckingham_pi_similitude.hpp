#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::buckingham_pi_similitude {

struct SimilitudeConfig {
    double length_scale_ratio = 0.01;  // lambda_L = L_lab / L_field in (1e-4, 1.0]
    double gravity_ratio = 1.0;        // lambda_g = g_lab / g_field (1g wall => 1.0)
    double viscosity_ratio = 1.0;      // lambda_nu = nu_lab / nu_field
    double field_froude = 0.65;        // Fr = U / sqrt(g L)
    double field_reynolds = 1.0e5;     // Re = U L / nu
};

struct SimilitudePoint {
    double lambda_l = 0.0;
    double froude_vel_ratio = 0.0;     // sqrt(lambda_g * lambda_l)
    double reynolds_mismatch = 0.0;    // Re_lab / Re_field = lambda_l^(3/2) * sqrt(lambda_g) / lambda_nu
    double required_centrifuge_g = 0.0; // g_lab/g_field needed for simultaneous Fr & Re match = lambda_l^(-3) * lambda_nu^2
};

struct SimilitudeResult {
    double froude_velocity_scale = 0.0;
    double froude_time_scale = 0.0;
    double lab_reynolds_under_froude = 0.0;
    double reynolds_compression_ratio = 0.0; // Re_lab / Re_field
    double exact_similitude_gravity = 0.0;   // centrifuge g needed for exact (Fr, Re) match
    double exact_similitude_viscosity = 0.0; // fluid viscosity ratio needed at 1g
    double pi_group_count = 2.0;             // Buckingham Pi: k=5 vars - r=3 dims = 2 groups (Fr, Re)
    bool hits_1g_compression_wall = false;
    std::vector<SimilitudePoint> scale_sweep;
};

inline SimilitudeResult analyze(const SimilitudeConfig& cfg) {
    const double lam_l = std::clamp(cfg.length_scale_ratio, 1e-4, 1.0);
    const double lam_g = std::clamp(cfg.gravity_ratio, 0.1, 100.0);
    const double lam_nu = std::clamp(cfg.viscosity_ratio, 0.01, 10.0);
    const double re_f = std::max(10.0, cfg.field_reynolds);

    // Matching Froude Fr = U / sqrt(g*L) forces lambda_U = sqrt(lambda_g * lambda_L), lambda_t = sqrt(lambda_L / lambda_g)
    const double lam_u = std::sqrt(lam_g * lam_l);
    const double lam_t = std::sqrt(lam_l / lam_g);
    const double re_ratio = (lam_u * lam_l) / lam_nu; // = lambda_L^(3/2) * sqrt(lambda_g) / lambda_nu

    SimilitudeResult out;
    out.froude_velocity_scale = lam_u;
    out.froude_time_scale = lam_t;
    out.reynolds_compression_ratio = re_ratio;
    out.lab_reynolds_under_froude = re_f * re_ratio;
    // Exact Fr & Re simultaneously: lambda_g = lambda_nu^2 / lambda_L^3, or at 1g: lambda_nu = lambda_L^(3/2)
    out.exact_similitude_gravity = (lam_nu * lam_nu) / (lam_l * lam_l * lam_l);
    out.exact_similitude_viscosity = std::pow(lam_l, 1.5);
    out.hits_1g_compression_wall = (re_ratio < 0.1);

    const std::size_t M = 25;
    out.scale_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double log_l = -3.0 + 3.0 * static_cast<double>(i) / static_cast<double>(M - 1);
        const double ll = std::pow(10.0, log_l);
        const double lu = std::sqrt(lam_g * ll);
        const double rr = (lu * ll) / lam_nu;
        const double cg = std::min(1e6, (lam_nu * lam_nu) / (ll * ll * ll));
        out.scale_sweep.push_back({ll, lu, rr, cg});
    }
    return out;
}

} // namespace klimax::buckingham_pi_similitude
