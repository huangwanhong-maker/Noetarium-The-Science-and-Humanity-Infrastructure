#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <tuple>
#include <vector>

namespace klimax::gibbs_helmholtz_partition {

struct GibbsConfig {
    std::array<double, 4> utilities{{3.0, 2.2, 1.4, 0.5}};
    double inverse_temp_beta = 1.5; // beta > 0
};

struct GibbsSweepPoint {
    double beta = 0.0;
    double free_energy = 0.0;
    double mean_utility = 0.0;
    double entropy_nats = 0.0;
};

struct GibbsResult {
    double log_partition = 0.0;
    double free_energy = 0.0;        // (1/beta) * ln Z(beta) (consumer surplus!)
    double mean_utility = 0.0;       // E_p[u]
    double entropy_nats = 0.0;       // H(p)
    double var_utility = 0.0;        // Var_p(u) == d^2(ln Z)/dbeta^2
    double legendre_error = 0.0;     // |F - (E[u] + H/beta)| == 0!
    std::array<double, 4> probs{{0.25, 0.25, 0.25, 0.25}};
    std::vector<GibbsSweepPoint> beta_sweep;
};

inline GibbsResult analyze(const GibbsConfig& cfg) {
    const double beta = std::clamp(cfg.inverse_temp_beta, 0.05, 10.0);
    auto eval_b = [&](double b) {
        double umax = cfg.utilities[0];
        for (double u : cfg.utilities) umax = std::max(umax, u);
        double z_shift = 0.0;
        std::array<double, 4> p{};
        for (std::size_t i = 0; i < 4; ++i) {
            p[i] = std::exp(b * (cfg.utilities[i] - umax));
            z_shift += p[i];
        }
        const double lnz = b * umax + std::log(z_shift);
        double eu = 0.0, eu2 = 0.0, h = 0.0;
        for (std::size_t i = 0; i < 4; ++i) {
            p[i] /= z_shift;
            eu += p[i] * cfg.utilities[i];
            eu2 += p[i] * cfg.utilities[i] * cfg.utilities[i];
            if (p[i] > 1e-300) h -= p[i] * std::log(p[i]);
        }
        return std::tuple<double, double, double, double, double, std::array<double, 4>>{
            lnz, lnz / b, eu, h, std::max(0.0, eu2 - eu * eu), p};
    };

    const auto [lnz, fe, eu, h, varu, p] = eval_b(beta);
    GibbsResult out;
    out.log_partition = lnz;
    out.free_energy = fe;
    out.mean_utility = eu;
    out.entropy_nats = h;
    out.var_utility = varu;
    out.legendre_error = std::abs(fe - (eu + h / beta));
    out.probs = p;

    const std::size_t M = 28;
    out.beta_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double b = 0.1 + 5.9 * static_cast<double>(i) / static_cast<double>(M - 1);
        const auto [lz, f, u, ent, vr, pr] = eval_b(b);
        (void)lz; (void)vr; (void)pr;
        out.beta_sweep.push_back({b, f, u, ent});
    }
    return out;
}

} // namespace klimax::gibbs_helmholtz_partition
