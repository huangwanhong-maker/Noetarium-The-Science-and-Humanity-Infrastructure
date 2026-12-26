#pragma once

#include <klimax/fokker_planck_scharfetter.hpp>

namespace economics::fokker_planck_heterogeneous_agents {

struct HactFokkerPlanckReport {
  klimax::fokker_planck_scharfetter::FokkerPlanckSGAudit fp{};
  bool hact_fp_certified = false;
};

inline HactFokkerPlanckReport audit_hact_fokker_planck(double drift_kappa = 2.0,
                                                       double diffusion_D = 0.25,
                                                       double target_wbar = 2.5) {
  HactFokkerPlanckReport rep{};
  rep.fp = klimax::fokker_planck_scharfetter::audit_fokker_planck_sg(drift_kappa, diffusion_D, target_wbar);
  rep.hact_fp_certified =
      (rep.fp.bernoulli_identity_err < 1e-12 && rep.fp.detailed_balance_flux_err < 1e-13 &&
       rep.fp.mass_conservation_err < 1e-13 && rep.fp.sg_positivity_preserved);
  return rep;
}

}  // namespace economics::fokker_planck_heterogeneous_agents
