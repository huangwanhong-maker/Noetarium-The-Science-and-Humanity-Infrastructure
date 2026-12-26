#pragma once

#include <phainein/metapopulation_coupling_window.hpp>

namespace economics::metapopulation_innovation_arenas {

struct InnovationArenasReport {
  phainein::metapopulation_coupling_window::MetapopulationAudit arena{};
  bool innovation_arenas_certified = false;
};

inline InnovationArenasReport audit_innovation_arenas(double d_edge = 0.40,
                                                      double extinction_mu = 0.30,
                                                      double niche_heterogeneity = 1.60,
                                                      double k_rxn = 1.20) {
  InnovationArenasReport rep{};
  rep.arena = phainein::metapopulation_coupling_window::audit_metapopulation_window(
      d_edge, extinction_mu, niche_heterogeneity, k_rxn, 0.90, 0.25);
  rep.innovation_arenas_certified =
      (rep.arena.d_min > 0.0 && rep.arena.d_max > rep.arena.d_min &&
       rep.arena.window_width > 0.0 &&
       rep.arena.tau_coop < rep.arena.tau_gel && rep.arena.tau_gel < rep.arena.tau_par);
  return rep;
}

}  // namespace economics::metapopulation_innovation_arenas
