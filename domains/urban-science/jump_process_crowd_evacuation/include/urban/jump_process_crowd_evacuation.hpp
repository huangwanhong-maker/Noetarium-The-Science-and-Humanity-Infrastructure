#pragma once

#include <klimax/pdmp_propagation_chaos.hpp>

namespace urban::jump_process_crowd_evacuation {

struct CrowdEvacuationReport {
  klimax::pdmp_propagation_chaos::PdmpChaosAudit pdmp{};
  bool crowd_evacuation_certified = false;
};

inline CrowdEvacuationReport audit_crowd_evacuation(double lambda_in = 3.0,
                                                    double lambda_out = 1.0,
                                                    double p0 = 0.25,
                                                    int population_N = 100) {
  CrowdEvacuationReport rep{};
  rep.pdmp = klimax::pdmp_propagation_chaos::audit_pdmp_chaos(lambda_in, lambda_out, p0, population_N);
  rep.crowd_evacuation_certified =
      (rep.pdmp.log_sobolev_decay_holds && rep.pdmp.chaos_scaling_exact && rep.pdmp.p_star > 0.0);
  return rep;
}

}  // namespace urban::jump_process_crowd_evacuation
