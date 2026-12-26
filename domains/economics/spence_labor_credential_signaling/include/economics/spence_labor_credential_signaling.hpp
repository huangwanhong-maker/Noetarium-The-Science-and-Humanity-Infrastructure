#pragma once

#include <hermeneia/spence_signaling_separating.hpp>

namespace economics::spence_labor_credential_signaling {

struct CredentialSignalingParams {
  double high_productivity{10.0};
  double low_productivity{4.0};
  double high_worker_share{0.7};
};

struct CredentialSignalingReport {
  hermeneia::spence_signaling_separating::SpenceResult spence;
  double riley_credential_level{0.0};
  double aggregate_deadweight_loss{0.0};
  double first_best_avg_wage{0.0};
  double riley_net_avg_welfare{0.0};
  bool signaling_certified{false};
};

inline CredentialSignalingReport analyze_credential_signaling(const CredentialSignalingParams& p) {
  CredentialSignalingReport rep{};
  hermeneia::spence_signaling_separating::SpenceParams sp{};
  sp.theta_H = p.high_productivity;
  sp.theta_L = p.low_productivity;
  sp.high_share_lam = p.high_worker_share;

  rep.spence = hermeneia::spence_signaling_separating::analyze_spence_signaling(sp);
  rep.riley_credential_level = rep.spence.e_min_riley;
  rep.aggregate_deadweight_loss = rep.spence.signaling_dwl;
  rep.first_best_avg_wage = rep.spence.w_pool;
  rep.riley_net_avg_welfare = rep.spence.w_pool - rep.spence.signaling_dwl;
  rep.signaling_certified = rep.spence.certified;
  return rep;
}

} // namespace economics::spence_labor_credential_signaling
