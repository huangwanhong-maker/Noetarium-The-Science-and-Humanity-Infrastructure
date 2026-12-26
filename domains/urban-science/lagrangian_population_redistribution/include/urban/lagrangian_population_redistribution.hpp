#pragma once

#include <ploke/lagrangian_dAlembert_mobility.hpp>

namespace urban::lagrangian_population_redistribution {

struct LagrangianUrbanReport {
  ploke::lagrangian_dAlembert_mobility::LagrangeDAlembertAudit mechanics{};
  bool lagrangian_mobility_certified = false;
};

inline LagrangianUrbanReport audit_lagrangian_redistribution(double mass_m = 1.0,
                                                             double stiffness_k = 4.0,
                                                             double damping_gamma = 4.0,
                                                             double env_temp = 2.0,
                                                             double init_q0 = 3.0) {
  LagrangianUrbanReport rep{};
  rep.mechanics = ploke::lagrangian_dAlembert_mobility::audit_lagrangian_dAlembert(
      mass_m, stiffness_k, damping_gamma, env_temp, init_q0);
  rep.lagrangian_mobility_certified =
      (rep.mechanics.first_law_conservation_err < 1e-10 &&
       rep.mechanics.second_law_monotone &&
       rep.mechanics.asymptotic_entropy_dS > 0.0);
  return rep;
}

}  // namespace urban::lagrangian_population_redistribution
