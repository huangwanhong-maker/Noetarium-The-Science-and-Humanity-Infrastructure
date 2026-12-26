#pragma once

// urban::active_crowd_fluctuation — Urban Policy-Regime Shock Thermodynamics (Exact
// Jarzynski Equality, Crooks Fluctuation Relation & Path-KL Irreversibility) Coupled with
// Harada-Sasa Active Pedestrian Crowd Dissipation.
// Pure header-only C++20, zero I/O.

#include "klimax/active_matter_fluctuation.hpp"

#include <vector>

namespace urban::active_crowd_fluctuation {

struct UrbanFluctuationReport {
  klimax::active_matter_fluctuation::JarzynskiCrooksReport policy_shock_jarzynski;
  klimax::active_matter_fluctuation::HaradaSasaActiveReport crowd_harada_sasa;
  std::vector<double> tau_sweep;
  std::vector<double> dissipation_sweep;
  bool urban_fluctuation_certified = false;
};

[[nodiscard]] inline UrbanFluctuationReport audit_urban_crowd_fluctuation(
    double shock_beta = 1.20,
    double active_temp_ta = 2.00,
    double persistence_tau = 0.50) {
  UrbanFluctuationReport rep;
  // 3 urban mobility regimes {Transit, Mixed, Car-Dominated} under abrupt congestion pricing shift
  const std::vector<double> e0 = {0.0, 1.2, 2.5};
  const std::vector<double> e1 = {0.8, 0.3, 1.8};
  const std::vector<double> e2 = {2.2, 0.5, 0.1};
  rep.policy_shock_jarzynski = klimax::active_matter_fluctuation::audit_jarzynski_crooks_protocol(
      e0, e1, e2, shock_beta);
  rep.crowd_harada_sasa = klimax::active_matter_fluctuation::audit_harada_sasa_active(
      1.0, 1.0, 1.0, active_temp_ta, persistence_tau);

  const std::vector<double> taus = {0.20, 0.35, 0.50, 0.75, 1.00, 1.50, 2.20, 3.00};
  for (double t : taus) {
    const auto hs = klimax::active_matter_fluctuation::audit_harada_sasa_active(1.0, 1.0, 1.0, active_temp_ta, t);
    rep.tau_sweep.push_back(t);
    rep.dissipation_sweep.push_back(hs.dissipation_exact);
  }

  rep.urban_fluctuation_certified = (rep.policy_shock_jarzynski.theorems_certified &&
                                     rep.crowd_harada_sasa.harada_sasa_verified);
  return rep;
}

}  // namespace urban::active_crowd_fluctuation
