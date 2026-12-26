#pragma once

#include <klimax/jarzynski_crooks_work_bounds.hpp>

namespace economics::irreversible_transition_cost_bounds {

struct TransitionCostParams {
  double init_tax_stiffness{1.0};
  double target_tax_stiffness{4.0};
  double transition_years_tau{2.0};
  double precision_beta{1.0};
  double equilibrium_shift_dF{3.0};
};

struct TransitionCostReport {
  klimax::jarzynski_crooks_work_bounds::JarzynskiLengthResult jc;
  double optimal_adjustment_cost{0.0};
  double naive_ramp_adjustment_cost{0.0};
  double geodesic_cost_saved{0.0};
  double percent_cost_saved{0.0};
  bool transition_bounds_certified{false};
};

inline TransitionCostReport analyze_transition_bounds(const TransitionCostParams& p) {
  TransitionCostReport rep{};
  klimax::jarzynski_crooks_work_bounds::JarzynskiLengthParams jp{};
  jp.lam0 = p.init_tax_stiffness;
  jp.lam1 = p.target_tax_stiffness;
  jp.duration_tau = p.transition_years_tau;
  jp.inv_temp_beta = p.precision_beta;
  jp.delta_F = p.equilibrium_shift_dF;

  rep.jc = klimax::jarzynski_crooks_work_bounds::analyze_jarzynski_length(jp);
  rep.optimal_adjustment_cost = rep.jc.w_diss_optimal;
  rep.naive_ramp_adjustment_cost = rep.jc.w_diss_linear;
  rep.geodesic_cost_saved = rep.jc.w_diss_linear - rep.jc.w_diss_optimal;
  rep.percent_cost_saved = 100.0 * rep.jc.geodesic_savings_frac;
  rep.transition_bounds_certified = rep.jc.certified;
  return rep;
}

} // namespace economics::irreversible_transition_cost_bounds
