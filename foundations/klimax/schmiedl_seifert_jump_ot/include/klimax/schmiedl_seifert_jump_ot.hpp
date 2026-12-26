#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::schmiedl_seifert_jump_ot {

struct JumpOTConfig {
    double stiffness_k = 2.0;      // harmonic trap stiffness k > 0
    double friction_gamma = 1.5;   // friction / inverse mobility gamma > 0
    double target_shift = 3.0;     // final displacement lambda_f
    double duration_tf = 2.0;      // finite horizon t_f > 0
};

struct JumpOTSweepPoint {
    double tau = 0.0;
    double w_opt = 0.0;
    double w_linear = 0.0;
    double w_quench = 0.0;
};

struct JumpOTResult {
    double relaxation_rate = 0.0;   // omega = k / gamma
    double dimensionless_tau = 0.0; // tau = (k / gamma) * t_f
    double endpoint_jump = 0.0;     // Delta_lambda = lambda_f / (tau + 2)
    double w_opt = 0.0;             // k * lambda_f^2 / (tau + 2)
    double w_linear = 0.0;          // (k * lambda_f^2 / tau) * (1 - (1 - exp(-tau)) / tau)
    double w_quench = 0.0;          // 0.5 * k * lambda_f^2
    double w_asymptotic_bb = 0.0;   // gamma * lambda_f^2 / t_f = k * lambda_f^2 / tau
    double savings_vs_linear = 0.0; // (w_linear - w_opt) / w_linear
    std::vector<JumpOTSweepPoint> tau_sweep;
};

inline double linear_ramp_work(double k, double lf, double tau) noexcept {
    if (tau < 1e-6) {
        return 0.5 * k * lf * lf * (1.0 - tau / 3.0);
    }
    return (k * lf * lf / tau) * (1.0 - (1.0 - std::exp(-tau)) / tau);
}

inline JumpOTResult analyze(const JumpOTConfig& cfg) {
    const double k = std::max(0.05, cfg.stiffness_k);
    const double gam = std::max(0.05, cfg.friction_gamma);
    const double lf = cfg.target_shift;
    const double tf = std::max(0.05, cfg.duration_tf);

    const double omega = k / gam;
    const double tau = omega * tf;

    JumpOTResult out;
    out.relaxation_rate = omega;
    out.dimensionless_tau = tau;
    out.endpoint_jump = lf / (tau + 2.0);
    out.w_opt = k * lf * lf / (tau + 2.0);
    out.w_linear = linear_ramp_work(k, lf, tau);
    out.w_quench = 0.5 * k * lf * lf;
    out.w_asymptotic_bb = k * lf * lf / tau;
    out.savings_vs_linear = (out.w_linear > 1e-12) ? ((out.w_linear - out.w_opt) / out.w_linear) : 0.0;

    const std::size_t M = 32;
    out.tau_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double ts = 0.2 + 9.8 * static_cast<double>(i) / static_cast<double>(M - 1);
        out.tau_sweep.push_back({
            ts,
            k * lf * lf / (ts + 2.0),
            linear_ramp_work(k, lf, ts),
            out.w_quench
        });
    }
    return out;
}

} // namespace klimax::schmiedl_seifert_jump_ot
