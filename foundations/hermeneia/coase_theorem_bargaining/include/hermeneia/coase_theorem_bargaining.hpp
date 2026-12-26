#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace hermeneia {

struct CoaseBargainingParams {
    double benefit_intercept_a = 100.0;
    double benefit_slope_b = 2.0;
    double private_cost_c = 20.0;
    double marginal_damage_d = 30.0;
    double transaction_cost_kappa = 6.0;
};

struct CoaseBargainingResult {
    double q_laissez_faire = 0.0;
    double q_first_best = 0.0;
    double q_pigouvian_tax = 0.0;
    double q_polluter_rights = 0.0;
    double q_victim_rights = 0.0;
    double invariance_wedge = 0.0;
    double optimal_pigouvian_tax = 0.0;
    double welfare_first_best = 0.0;
    double welfare_laissez_faire = 0.0;
    double welfare_polluter_rights = 0.0;
    double welfare_victim_rights = 0.0;
    double dwl_laissez_faire = 0.0;
    double dwl_polluter_rights = 0.0;
    double dwl_victim_rights = 0.0;
    double nash_transfer_polluter_rights = 0.0;
    double nash_transfer_victim_rights = 0.0;
    bool coase_invariance_holds = false;
    std::array<double, 9> kappa_grid{};
    std::array<double, 9> wedge_grid{};
};

[[nodiscard]] inline double coase_gross_welfare(
    double a, double b, double c, double d, double q) noexcept {
    return (a - c - d) * q - 0.5 * b * q * q;
}

[[nodiscard]] inline CoaseBargainingResult solve_coase_bargaining(
    const CoaseBargainingParams& p) noexcept {
    const double a = p.benefit_intercept_a;
    const double b = std::max(1e-4, p.benefit_slope_b);
    const double c = p.private_cost_c;
    const double d = std::max(0.0, p.marginal_damage_d);
    const double kappa = std::max(0.0, p.transaction_cost_kappa);

    const double q_lf = std::max(0.0, (a - c) / b);
    const double q_star = std::max(0.0, (a - c - d) / b);
    const double q_pigou = q_star;  // exact under Pigouvian tax tau* = d

    // Regime P (polluter rights, threat q_lf): bargain down to q_P <= q_lf with unit friction kappa
    const double q_p = std::clamp((a - c - d + kappa) / b, 0.0, q_lf);
    // Regime V (victim rights, threat 0): bargain up from 0 to q_V >= 0 with unit friction kappa
    const double q_v = std::max(0.0, (a - c - d - kappa) / b);

    const double w_star = coase_gross_welfare(a, b, c, d, q_star);
    const double w_lf = coase_gross_welfare(a, b, c, d, q_lf);
    const double w_p = coase_gross_welfare(a, b, c, d, q_p) - kappa * (q_lf - q_p);
    const double w_v = coase_gross_welfare(a, b, c, d, q_v) - kappa * q_v;

    // 50/50 Nash bargaining transfers (net of transaction costs borne jointly)
    auto pi = [&](double q) noexcept { return (a - c) * q - 0.5 * b * q * q; };
    const double gain_p = std::max(0.0, w_p - w_lf);
    const double loss_prod_p = pi(q_lf) - pi(q_p);
    const double t_p = loss_prod_p + 0.5 * gain_p;  // victim -> polluter

    const double gain_v = std::max(0.0, w_v);
    const double t_v = d * q_v + 0.5 * gain_v;  // polluter -> victim

    CoaseBargainingResult out{};
    out.q_laissez_faire = q_lf;
    out.q_first_best = q_star;
    out.q_pigouvian_tax = q_pigou;
    out.q_polluter_rights = q_p;
    out.q_victim_rights = q_v;
    out.invariance_wedge = q_p - q_v;
    out.optimal_pigouvian_tax = d;
    out.welfare_first_best = w_star;
    out.welfare_laissez_faire = w_lf;
    out.welfare_polluter_rights = w_p;
    out.welfare_victim_rights = w_v;
    out.dwl_laissez_faire = w_star - w_lf;
    out.dwl_polluter_rights = w_star - w_p;
    out.dwl_victim_rights = w_star - w_v;
    out.nash_transfer_polluter_rights = t_p;
    out.nash_transfer_victim_rights = t_v;
    out.coase_invariance_holds = (std::abs(q_p - q_v) <= 1e-12);

    const double k_max = std::max(1.0, d);
    for (std::size_t i = 0; i < 9; ++i) {
        const double ki = k_max * (static_cast<double>(i) / 8.0);
        const double qpi = std::clamp((a - c - d + ki) / b, 0.0, q_lf);
        const double qvi = std::max(0.0, (a - c - d - ki) / b);
        out.kappa_grid[i] = ki;
        out.wedge_grid[i] = qpi - qvi;
    }
    return out;
}

}  // namespace hermeneia
