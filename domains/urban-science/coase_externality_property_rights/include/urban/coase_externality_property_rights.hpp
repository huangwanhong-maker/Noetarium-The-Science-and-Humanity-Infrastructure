#pragma once

#include <array>

#include "hermeneia/coase_theorem_bargaining.hpp"

namespace urban {

struct UrbanCoaseInput {
    double benefit_intercept_a = 100.0;
    double benefit_slope_b = 2.0;
    double private_cost_c = 20.0;
    double marginal_damage_d = 30.0;
    double transaction_cost_kappa = 6.0;
};

struct UrbanCoaseResult {
    double q_laissez_faire = 0.0;
    double q_first_best = 0.0;
    double q_pigouvian_tax = 0.0;
    double q_polluter_rights = 0.0;
    double q_victim_rights = 0.0;
    double invariance_wedge = 0.0;
    double pigouvian_tax_rate = 0.0;
    double welfare_first_best = 0.0;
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

[[nodiscard]] inline UrbanCoaseResult evaluate_urban_coase_property_rights(
    const UrbanCoaseInput& in) noexcept {
    const auto r = hermeneia::solve_coase_bargaining(hermeneia::CoaseBargainingParams{
        in.benefit_intercept_a,
        in.benefit_slope_b,
        in.private_cost_c,
        in.marginal_damage_d,
        in.transaction_cost_kappa});

    UrbanCoaseResult out{};
    out.q_laissez_faire = r.q_laissez_faire;
    out.q_first_best = r.q_first_best;
    out.q_pigouvian_tax = r.q_pigouvian_tax;
    out.q_polluter_rights = r.q_polluter_rights;
    out.q_victim_rights = r.q_victim_rights;
    out.invariance_wedge = r.invariance_wedge;
    out.pigouvian_tax_rate = r.optimal_pigouvian_tax;
    out.welfare_first_best = r.welfare_first_best;
    out.welfare_polluter_rights = r.welfare_polluter_rights;
    out.welfare_victim_rights = r.welfare_victim_rights;
    out.dwl_laissez_faire = r.dwl_laissez_faire;
    out.dwl_polluter_rights = r.dwl_polluter_rights;
    out.dwl_victim_rights = r.dwl_victim_rights;
    out.nash_transfer_polluter_rights = r.nash_transfer_polluter_rights;
    out.nash_transfer_victim_rights = r.nash_transfer_victim_rights;
    out.coase_invariance_holds = r.coase_invariance_holds;
    out.kappa_grid = r.kappa_grid;
    out.wedge_grid = r.wedge_grid;
    return out;
}

}  // namespace urban
