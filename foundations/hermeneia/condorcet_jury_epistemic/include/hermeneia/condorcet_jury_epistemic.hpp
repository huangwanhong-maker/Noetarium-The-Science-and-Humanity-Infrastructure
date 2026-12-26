#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::condorcet_jury_epistemic {

struct CondorcetConfig {
    std::size_t half_jury_m = 5;    // odd jury size n = 2*m + 1
    double competence_p = 0.62;     // individual voter accuracy p in (0, 1)
    double common_shock_rho = 0.15; // correlation ceiling rho in [0, 1)
};

struct JurySizePoint {
    std::size_t n_voters = 1;
    double indep_accuracy = 0.0;
    double corr_accuracy = 0.0;
};

struct CondorcetResult {
    std::size_t jury_size_n = 1;
    double indep_majority_accuracy = 0.0;
    double complement_accuracy = 0.0;      // P_n(1 - p) == 1 - P_n(p)
    double next_step_increment = 0.0;      // P_{n+2}(p) - P_n(p)
    double exact_increment_formula = 0.0;  // C(2m+1, m) * p^(m+1) * (1-p)^(m+1) * (2p - 1)
    double correlated_accuracy = 0.0;      // rho * p + (1 - rho) * P_n(p)
    double correlation_ceiling = 0.0;      // 1 - rho * (1 - p) for p > 0.5
    bool wisdom_of_crowds_active = false;
    std::vector<JurySizePoint> jury_curve;
};

inline double majority_prob(std::size_t m, double p) noexcept {
    const std::size_t n = 2 * m + 1;
    const double q = 1.0 - p;
    double sum = 0.0;
    for (std::size_t k = m + 1; k <= n; ++k) {
        const double log_c = std::lgamma(static_cast<double>(n + 1)) -
                             std::lgamma(static_cast<double>(k + 1)) -
                             std::lgamma(static_cast<double>(n - k + 1));
        const double term = std::exp(log_c + static_cast<double>(k) * std::log(p) +
                                     static_cast<double>(n - k) * std::log(q));
        sum += term;
    }
    return std::clamp(sum, 0.0, 1.0);
}

inline CondorcetResult analyze(const CondorcetConfig& cfg) {
    const std::size_t m = std::clamp<std::size_t>(cfg.half_jury_m, 1, 25);
    const double p = std::clamp(cfg.competence_p, 0.05, 0.95);
    const double rho = std::clamp(cfg.common_shock_rho, 0.0, 0.95);

    CondorcetResult out;
    out.jury_size_n = 2 * m + 1;
    out.indep_majority_accuracy = majority_prob(m, p);
    out.complement_accuracy = majority_prob(m, 1.0 - p);
    const double p_next = majority_prob(m + 1, p);
    out.next_step_increment = p_next - out.indep_majority_accuracy;

    const double log_cm = std::lgamma(static_cast<double>(2 * m + 2)) -
                          std::lgamma(static_cast<double>(m + 1)) -
                          std::lgamma(static_cast<double>(m + 2));
    out.exact_increment_formula = std::exp(log_cm + static_cast<double>(m + 1) * std::log(p * (1.0 - p))) * (2.0 * p - 1.0);
    out.correlated_accuracy = rho * p + (1.0 - rho) * out.indep_majority_accuracy;
    out.correlation_ceiling = (p >= 0.5) ? (1.0 - rho * (1.0 - p)) : (rho * p);
    out.wisdom_of_crowds_active = (p > 0.5);

    const std::size_t M_end = std::max<std::size_t>(m + 6, 15);
    out.jury_curve.reserve(M_end + 1);
    for (std::size_t j = 0; j <= M_end; ++j) {
        const double pj = majority_prob(j, p);
        out.jury_curve.push_back({2 * j + 1, pj, rho * p + (1.0 - rho) * pj});
    }
    return out;
}

} // namespace hermeneia::condorcet_jury_epistemic
