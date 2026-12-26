#pragma once

#include <klimax/boltzmann_kinetic_h_theorem.hpp>

namespace economics::kinetic_wealth_boltzmann_h {

struct WealthKineticParams {
  double wealth_polarization{0.6};
  double trade_horizon_T{6.0};
};

struct WealthKineticReport {
  klimax::boltzmann_kinetic_h_theorem::BoltzmannHResult boltzmann;
  double entropy_production_gain{0.0}; // H_init - H_final >= 0 (entropy S = -H increases!)
  double remaining_gibbs_kl{0.0};      // D_KL(f_final || f_gibbs)
  double gibbs_temperature_inv{0.0};   // beta = -ln(r) = ln(2)
  bool kinetic_wealth_certified{false};
};

inline WealthKineticReport analyze_kinetic_wealth(const WealthKineticParams& p) {
  WealthKineticReport rep{};
  klimax::boltzmann_kinetic_h_theorem::BoltzmannHParams bp{};
  bp.polarization_p = p.wealth_polarization;
  bp.horizon_T = p.trade_horizon_T;

  rep.boltzmann = klimax::boltzmann_kinetic_h_theorem::analyze_boltzmann_h(bp);
  rep.entropy_production_gain = rep.boltzmann.H_init - rep.boltzmann.H_final;
  rep.remaining_gibbs_kl = rep.boltzmann.kl_final;
  rep.gibbs_temperature_inv = -std::log(rep.boltzmann.gibbs_ratio_r);
  rep.kinetic_wealth_certified = rep.boltzmann.certified;
  return rep;
}

} // namespace economics::kinetic_wealth_boltzmann_h
