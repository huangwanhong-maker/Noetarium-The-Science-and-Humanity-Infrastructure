#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::energy_info_counterflow {

inline constexpr double kLn2 = 0.693147180559945309417;

struct CounterflowConfig {
    double free_energy_inflow = 100.0; // top-down F_in (in units of k_B T)
    double cascade_loss_alpha = 0.22;  // per-scale dissipation ratio alpha in (0, 1)
    std::size_t scales = 6;            // hierarchical scale depth L
    double thermal_kbt = 1.0;          // thermal scale k_B T > 0
    double feedback_bits = 4.0;        // bottom-up structural information I_fb >= 0
    double gate_efficiency = 0.35;     // macroscopic gating efficiency eta_gate in (0, 1]
};

struct CounterflowResult {
    double landauer_cost = 0.0;              // k_B T ln(2) I_fb
    double total_dissipated_energy = 0.0;    // F_in (1 - (1-alpha)^L)
    double residual_micro_energy = 0.0;      // F_in (1-alpha)^L
    double sagawa_ueda_work_bound = 0.0;     // total_dissipated + landauer_cost
    double generalized_entropy_prod = 0.0;   // W_diss / kBT - I_fb ln 2
    double steered_macro_flux = 0.0;         // eta_gate * F_in
    double causal_leverage_lambda = 0.0;     // steered_macro_flux / landauer_cost
    bool second_law_satisfied = true;
    bool counterflow_amplified = false;      // Lambda > 1
    std::vector<double> topdown_energy_cascade;
    std::vector<double> bottomup_leverage_profile;
};

inline CounterflowResult analyze(const CounterflowConfig& cfg) {
    const double fin = std::max(1.0, cfg.free_energy_inflow);
    const double alpha = std::clamp(cfg.cascade_loss_alpha, 0.02, 0.90);
    const std::size_t L = std::clamp<std::size_t>(cfg.scales, 2, 16);
    const double kbt = std::max(0.05, cfg.thermal_kbt);
    const double ibits = std::max(0.05, cfg.feedback_bits);
    const double eta = std::clamp(cfg.gate_efficiency, 0.01, 1.0);

    CounterflowResult out;
    out.landauer_cost = kbt * kLn2 * ibits;
    const double rem_frac = std::pow(1.0 - alpha, static_cast<double>(L));
    out.residual_micro_energy = fin * rem_frac;
    out.total_dissipated_energy = fin * (1.0 - rem_frac);
    out.sagawa_ueda_work_bound = out.total_dissipated_energy + out.landauer_cost;
    out.generalized_entropy_prod = (out.total_dissipated_energy / kbt) - ibits * kLn2;
    out.second_law_satisfied = (out.generalized_entropy_prod >= -1e-12);
    out.steered_macro_flux = eta * fin;
    out.causal_leverage_lambda = out.steered_macro_flux / out.landauer_cost;
    out.counterflow_amplified = (out.causal_leverage_lambda > 1.0);

    out.topdown_energy_cascade.reserve(L + 1);
    out.bottomup_leverage_profile.reserve(L + 1);
    for (std::size_t ell = 0; ell <= L; ++ell) {
        const double f_ell = fin * std::pow(1.0 - alpha, static_cast<double>(ell));
        out.topdown_energy_cascade.push_back(f_ell);
        const double lev_ell = (eta * f_ell) / out.landauer_cost;
        out.bottomup_leverage_profile.push_back(lev_ell);
    }
    return out;
}

} // namespace phainein::energy_info_counterflow
