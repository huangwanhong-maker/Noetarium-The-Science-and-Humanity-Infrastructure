#pragma once

#include <hermeneia/clarke_groves_public_goods.hpp>

namespace urban::pivotal_public_park_mechanism {

struct PublicParkParams {
  double park_cost_C{100.0};
  double district0_val{45.0};
  double district1_val{30.0};
  double district2_val{20.0};
  double district3_val{15.0};
};

struct PublicParkReport {
  hermeneia::clarke_groves_public_goods::ClarkeGrovesResult clarke;
  double social_surplus{0.0};
  double clarke_tax_burn{0.0};
  bool park_mechanism_certified{false};
};

inline PublicParkReport analyze_public_park(const PublicParkParams& p) noexcept {
  PublicParkReport rep{};
  hermeneia::clarke_groves_public_goods::ClarkeGrovesParams cp{};
  cp.project_cost_C = p.park_cost_C;
  cp.val_v0 = p.district0_val;
  cp.val_v1 = p.district1_val;
  cp.val_v2 = p.district2_val;
  cp.val_v3 = p.district3_val;

  rep.clarke = hermeneia::clarke_groves_public_goods::analyze_clarke_groves(cp);
  rep.social_surplus = rep.clarke.project_built ? rep.clarke.total_net_surplus : 0.0;
  rep.clarke_tax_burn = rep.clarke.total_pivot_revenue;
  rep.park_mechanism_certified = rep.clarke.certified;
  return rep;
}

}  // namespace urban::pivotal_public_park_mechanism
