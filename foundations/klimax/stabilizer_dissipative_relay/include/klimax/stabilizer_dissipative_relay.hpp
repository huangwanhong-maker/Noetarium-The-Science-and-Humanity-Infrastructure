#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::stabilizer_dissipative_relay {

struct RelayPhaseAudit {
  double gamma_arrest = 0.85;
  double p_resorb = 0.30;
  double bond_energy_kbt = 12.0;

  double idle_power_fraction = 0.0;        // (1 - gamma)^2
  double idle_power_savings = 0.0;         // 1 - (1 - gamma)^2
  double retention_fidelity = 0.0;         // 1 - p
  double recombinative_novelty = 0.0;      // 4 * gamma * p * (1 - p)
  double relay_complexity_gain = 0.0;      // 4 * gamma * p * (1 - p)^2
  double optimal_p_resorb = 1.0 / 3.0;     // argmax_p p*(1-p)^2 = 1/3
  double optimal_complexity_gain = 0.0;    // 4 * gamma * 4/27

  double snowflake_trap_gain = 0.0;        // p = 0 => exact 0
  double tar_dissolution_gain = 0.0;       // p = 1 => exact 0
  bool bond_corridor_valid = false;        // 3 <= E_b <= 30 k_B T
  double boltzmann_log10_tau_ratio = 0.0;  // E_b / ln(10)

  // Three-phase inverse compiler (Active Escape, Remodelable Ratchet, Passive Filter)
  double full_three_phase_capacity = 0.0;
  double ablate_escape_capacity = 0.0;
  double ablate_ratchet_capacity = 0.0;
  double ablate_filter_capacity = 0.0;
  bool two_phase_ablation_impossible = false;

  std::vector<double> p_sweep;
  std::vector<double> gain_sweep;
  std::vector<double> retention_sweep;
};

constexpr double idle_power_ratio(double gamma) noexcept {
  const double d = 1.0 - gamma;
  return d * d;
}

constexpr double relay_gain(double gamma, double p) noexcept {
  const double r = 1.0 - p;
  return 4.0 * gamma * p * r * r;
}

constexpr double three_phase_capacity(bool active_escape, bool kinetic_ratchet, bool spectral_filter,
                                      double base_capacity = 12.0) noexcept {
  return (active_escape && kinetic_ratchet && spectral_filter) ? base_capacity : 0.0;
}

inline RelayPhaseAudit audit_stabilizer_dissipative_relay(double gamma_arrest = 0.85,
                                                          double p_resorb = 0.30,
                                                          double bond_energy_kbt = 12.0) {
  RelayPhaseAudit rep{};
  rep.gamma_arrest = std::clamp(gamma_arrest, 0.05, 0.99);
  rep.p_resorb = std::clamp(p_resorb, 0.0, 1.0);
  rep.bond_energy_kbt = std::clamp(bond_energy_kbt, 0.5, 45.0);

  rep.idle_power_fraction = idle_power_ratio(rep.gamma_arrest);
  rep.idle_power_savings = 1.0 - rep.idle_power_fraction;
  rep.retention_fidelity = 1.0 - rep.p_resorb;
  rep.recombinative_novelty = 4.0 * rep.gamma_arrest * rep.p_resorb * (1.0 - rep.p_resorb);
  rep.relay_complexity_gain = relay_gain(rep.gamma_arrest, rep.p_resorb);
  rep.optimal_p_resorb = 1.0 / 3.0;
  rep.optimal_complexity_gain = relay_gain(rep.gamma_arrest, rep.optimal_p_resorb);

  rep.snowflake_trap_gain = relay_gain(rep.gamma_arrest, 0.0);
  rep.tar_dissolution_gain = relay_gain(rep.gamma_arrest, 1.0);
  rep.bond_corridor_valid = (rep.bond_energy_kbt >= 3.0 && rep.bond_energy_kbt <= 30.0);
  rep.boltzmann_log10_tau_ratio = rep.bond_energy_kbt / std::log(10.0);

  rep.full_three_phase_capacity = three_phase_capacity(true, true, true, 12.0);
  rep.ablate_escape_capacity = three_phase_capacity(false, true, true, 12.0);
  rep.ablate_ratchet_capacity = three_phase_capacity(true, false, true, 12.0);
  rep.ablate_filter_capacity = three_phase_capacity(true, true, false, 12.0);
  rep.two_phase_ablation_impossible =
      (rep.full_three_phase_capacity > 0.0 && rep.ablate_escape_capacity == 0.0 &&
       rep.ablate_ratchet_capacity == 0.0 && rep.ablate_filter_capacity == 0.0);

  for (int i = 0; i <= 10; ++i) {
    const double p = 0.1 * static_cast<double>(i);
    rep.p_sweep.push_back(p);
    rep.gain_sweep.push_back(relay_gain(rep.gamma_arrest, p));
    rep.retention_sweep.push_back(1.0 - p);
  }
  return rep;
}

}  // namespace klimax::stabilizer_dissipative_relay
