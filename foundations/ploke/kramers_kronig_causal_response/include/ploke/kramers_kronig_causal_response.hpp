#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::kramers_kronig_causal_response {

struct CausalResponseConfig {
    double static_chi0 = 2.0;      // chi(0) > 0
    double resonance_w0 = 2.0;     // omega_0 > 0
    double damping_gamma = 0.8;    // gamma > 0
    double probe_omega = 2.0;      // frequency omega >= 0
};

struct SusceptibilityPoint {
    double omega = 0.0;
    double re_chi = 0.0;
    double im_chi = 0.0;
};

struct CausalResponseResult {
    double re_chi = 0.0;
    double im_chi = 0.0;
    double modulus_chi = 0.0;
    double quality_factor_q = 0.0;     // w0 / gamma
    double peak_absorption_at_w0 = 0.0; // chi0 * w0 / gamma
    double kk_zero_freq_identity = 0.0; // exact (2/pi) int_0^inf (Im chi / w) dw == chi0!
    double numerical_kk_error = 0.0;
    bool strictly_dissipative = false;  // Im chi(w) >= 0 for w >= 0
    std::vector<SusceptibilityPoint> freq_sweep;
};

inline CausalResponseResult analyze(const CausalResponseConfig& cfg) {
    const double chi0 = std::max(0.1, cfg.static_chi0);
    const double w0 = std::max(0.2, cfg.resonance_w0);
    const double gam = std::max(0.1, cfg.damping_gamma);
    const double w = std::max(0.0, cfg.probe_omega);
    const double w02 = w0 * w0;

    auto eval_w = [&](double om) {
        const double d_re = w02 - om * om;
        const double d_im = gam * om;
        const double den = d_re * d_re + d_im * d_im;
        const double re = chi0 * w02 * d_re / den;
        const double im = chi0 * w02 * d_im / den;
        return std::pair<double, double>{re, im};
    };

    const auto [re, im] = eval_w(w);
    // Verify Kramers-Kronig sum rule (2/pi) * int_0^inf (Im chi(w) / w) dw = chi0 via exact Gauss/substitution u = atan(w/w0)
    constexpr double kPi = 3.14159265358979323846;
    const int Nq = 400;
    double integral = 0.0;
    const double du = (0.5 * kPi) / static_cast<double>(Nq);
    for (int i = 0; i < Nq; ++i) {
        const double u = (static_cast<double>(i) + 0.5) * du;
        const double om = w0 * std::tan(u);
        const double sec2 = 1.0 / (std::cos(u) * std::cos(u));
        const double d_re = w02 - om * om;
        const double d_im = gam * om;
        const double im_over_w = chi0 * w02 * gam / (d_re * d_re + d_im * d_im);
        integral += im_over_w * w0 * sec2 * du;
    }
    const double kk_est = (2.0 / kPi) * integral;

    CausalResponseResult out;
    out.re_chi = re;
    out.im_chi = im;
    out.modulus_chi = std::hypot(re, im);
    out.quality_factor_q = w0 / gam;
    out.peak_absorption_at_w0 = chi0 * w0 / gam;
    out.kk_zero_freq_identity = kk_est;
    out.numerical_kk_error = std::abs(kk_est - chi0);
    out.strictly_dissipative = (im >= -1e-12);

    const std::size_t M = 33;
    out.freq_sweep.reserve(M);
    const double wmax = 3.0 * w0;
    for (std::size_t i = 0; i < M; ++i) {
        const double om = wmax * static_cast<double>(i) / static_cast<double>(M - 1);
        const auto [r, m] = eval_w(om);
        out.freq_sweep.push_back({om, r, m});
    }
    return out;
}

} // namespace ploke::kramers_kronig_causal_response
