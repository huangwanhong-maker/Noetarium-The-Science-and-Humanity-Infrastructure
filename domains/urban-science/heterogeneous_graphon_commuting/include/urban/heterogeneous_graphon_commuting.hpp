#pragma once

#include <ploke/graphon_mean_field_games.hpp>

namespace urban::heterogeneous_graphon_commuting {

struct GraphonCommutingReport {
  ploke::graphon_mean_field_games::GraphonMfgAudit graphon{};
  bool graphon_commuting_certified = false;
};

inline GraphonCommutingReport audit_graphon_commuting(double w_in = 0.80,
                                                      double w_out = 0.20,
                                                      double coupling_beta = 0.50,
                                                      double h_core = 4.0,
                                                      double h_periph = 2.0) {
  GraphonCommutingReport rep{};
  rep.graphon = ploke::graphon_mean_field_games::audit_graphon_mfg(w_in, w_out, coupling_beta, h_core, h_periph);
  rep.graphon_commuting_certified =
      (rep.graphon.banach_contraction && rep.graphon.fixed_point_residual < 1e-13 &&
       rep.graphon.picard_convergence_err < 1e-12);
  return rep;
}

}  // namespace urban::heterogeneous_graphon_commuting
