#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::f_divergence_variational_dual {

struct FDivergenceConfig {
    std::array<double, 4> p_raw{{0.45, 0.25, 0.20, 0.10}};
    std::array<double, 4> q_raw{{0.25, 0.25, 0.25, 0.25}};
};

struct FDivergenceSweepPoint {
    double alpha = 0.0; // mixture P_alpha = (1-alpha)*Q + alpha*P
    double tv = 0.0;
    double hellinger_sq = 0.0;
    double kl = 0.0;
    double chi2 = 0.0;
};

struct FDivergenceResult {
    double tv = 0.0;
    double hellinger_sq = 0.0;
    double kl_primal = 0.0;
    double kl_variational_dual = 0.0;
    double chi2_primal = 0.0;
    double chi2_variational_dual = 0.0;
    double pinsker_lower = 0.0;        // 2 * TV^2 <= KL
    double log_chi2_upper = 0.0;       // ln(1 + chi2) >= KL
    double lecam_upper_tv = 0.0;       // sqrt(H^2 * (2 - H^2)) >= TV
    double max_duality_gap = 0.0;
    bool all_inequalities_hold = false;
    std::vector<FDivergenceSweepPoint> mixture_sweep;
};

inline std::array<double, 4> normalize4(const std::array<double, 4>& raw) noexcept {
    std::array<double, 4> out{};
    double s = 0.0;
    for (std::size_t i = 0; i < 4; ++i) {
        out[i] = std::max(1e-6, raw[i]);
        s += out[i];
    }
    for (double& v : out) v /= s;
    return out;
}

inline FDivergenceResult analyze(const FDivergenceConfig& cfg) {
    const auto p = normalize4(cfg.p_raw);
    const auto q = normalize4(cfg.q_raw);

    auto eval_pair = [](const std::array<double, 4>& P, const std::array<double, 4>& Q) {
        double tv = 0.0, h2 = 0.0, kl = 0.0, kl_d = 0.0, chi2 = 0.0, chi2_d = 0.0;
        for (std::size_t i = 0; i < 4; ++i) {
            const double r = P[i] / Q[i];
            tv += 0.5 * std::abs(P[i] - Q[i]);
            const double dh = std::sqrt(P[i]) - std::sqrt(Q[i]);
            h2 += 0.5 * dh * dh;
            kl += P[i] * std::log(r);
            // KL f(t) = t ln t - t + 1, f'(t) = ln t, f*(g) = e^g - 1
            const double g_kl = std::log(r);
            kl_d += P[i] * g_kl - Q[i] * (std::exp(g_kl) - 1.0);
            // Chi2 f(t) = (t - 1)^2, f'(t) = 2(t - 1), f*(g) = g^2/4 + g
            chi2 += Q[i] * (r - 1.0) * (r - 1.0);
            const double g_c2 = 2.0 * (r - 1.0);
            chi2_d += P[i] * g_c2 - Q[i] * (0.25 * g_c2 * g_c2 + g_c2);
        }
        return std::array<double, 6>{{tv, h2, kl, kl_d, chi2, chi2_d}};
    };

    const auto v = eval_pair(p, q);
    FDivergenceResult out;
    out.tv = v[0];
    out.hellinger_sq = v[1];
    out.kl_primal = v[2];
    out.kl_variational_dual = v[3];
    out.chi2_primal = v[4];
    out.chi2_variational_dual = v[5];
    out.pinsker_lower = 2.0 * out.tv * out.tv;
    out.log_chi2_upper = std::log(1.0 + out.chi2_primal);
    out.lecam_upper_tv = std::sqrt(std::max(0.0, out.hellinger_sq * (2.0 - out.hellinger_sq)));
    out.max_duality_gap = std::max(std::abs(out.kl_primal - out.kl_variational_dual),
                                   std::abs(out.chi2_primal - out.chi2_variational_dual));
    out.all_inequalities_hold =
        (out.hellinger_sq <= out.tv + 1e-12) &&
        (out.tv <= out.lecam_upper_tv + 1e-12) &&
        (out.pinsker_lower <= out.kl_primal + 1e-12) &&
        (out.kl_primal <= out.log_chi2_upper + 1e-12) &&
        (out.log_chi2_upper <= out.chi2_primal + 1e-12);

    const std::size_t M = 25;
    out.mixture_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double a = static_cast<double>(i) / static_cast<double>(M - 1);
        std::array<double, 4> pm{};
        for (std::size_t k = 0; k < 4; ++k) pm[k] = (1.0 - a) * q[k] + a * p[k];
        const auto m = eval_pair(pm, q);
        out.mixture_sweep.push_back({a, m[0], m[1], m[2], m[4]});
    }
    return out;
}

} // namespace phainein::f_divergence_variational_dual
