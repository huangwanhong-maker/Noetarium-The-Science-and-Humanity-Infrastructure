#pragma once

#include <phainein/blackwell_garbling_order.hpp>

namespace economics::blackwell_information_dominance {

struct InfoDominanceParams {
  double signal_error_p{0.10};
  double disclosure_noise_eps{0.20};
};

struct InfoDominanceReport {
  phainein::blackwell_garbling_order::BlackwellResult bw;
  double decision_value_retained{0.0}; // V(Q) / V(P)
  double info_bits_destroyed{0.0};     // I(P) - I(Q)
  double zonoid_contraction_factor{0.0}; // 1 - 2*eps
  bool blackwell_certified{false};
};

inline InfoDominanceReport analyze_info_dominance(const InfoDominanceParams& p) {
  InfoDominanceReport rep{};
  phainein::blackwell_garbling_order::BlackwellParams bp{};
  bp.base_error_p = p.signal_error_p;
  bp.garbling_eps = p.disclosure_noise_eps;

  rep.bw = phainein::blackwell_garbling_order::analyze_blackwell_order(bp);
  rep.decision_value_retained = rep.bw.bayes_value_Q / rep.bw.bayes_value_P;
  rep.info_bits_destroyed = rep.bw.mi_loss_bits;
  rep.zonoid_contraction_factor = rep.bw.det_zonoid_Q / rep.bw.det_zonoid_P;
  rep.blackwell_certified = rep.bw.certified;
  return rep;
}

} // namespace economics::blackwell_information_dominance
