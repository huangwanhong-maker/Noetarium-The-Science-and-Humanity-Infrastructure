#pragma once

#include <klimax/lotka_volterra_hamiltonian.hpp>

namespace economics::goodwin_growth_cycle_invariant {

struct GoodwinCycleParams {
  double profit_growth_alpha{1.0};
  double wage_drag_beta{1.0};
  double wage_decay_gamma{1.0};
  double phillips_slope_delta{1.0};
  double initial_boom_amp{0.4};
};

struct GoodwinCycleReport {
  klimax::lotka_volterra_hamiltonian::LotkaVolterraResult lv;
  double long_run_employment{0.0};
  double long_run_wage_share{0.0};
  double cycle_energy_invariant{0.0};
  bool goodwin_cycle_certified{false};
};

inline GoodwinCycleReport analyze_goodwin_cycle(const GoodwinCycleParams& p) {
  GoodwinCycleReport rep{};
  klimax::lotka_volterra_hamiltonian::LotkaVolterraParams lp{};
  lp.alpha = p.profit_growth_alpha;
  lp.beta = p.wage_drag_beta;
  lp.gamma = p.wage_decay_gamma;
  lp.delta = p.phillips_slope_delta;
  lp.orbit_amp = p.initial_boom_amp;

  rep.lv = klimax::lotka_volterra_hamiltonian::analyze_lotka_volterra(lp);
  rep.long_run_employment = rep.lv.u_star;
  rep.long_run_wage_share = rep.lv.v_star;
  rep.cycle_energy_invariant = rep.lv.H_excess;
  rep.goodwin_cycle_certified = rep.lv.certified;
  return rep;
}

} // namespace economics::goodwin_growth_cycle_invariant
