#pragma once

#include <ploke/cluster_algebra_positivity.hpp>

namespace economics::total_positivity_supply_flows {

struct SupplyClusterReport {
  ploke::cluster_algebra_positivity::ClusterPositivityAudit cluster{};
  bool supply_positivity_certified = false;
};

inline SupplyClusterReport audit_supply_cluster(double seed_x1 = 2.0,
                                                double seed_x2 = 3.0,
                                                double lgv_w1 = 2.0,
                                                double lgv_w4 = 3.0) {
  SupplyClusterReport rep{};
  rep.cluster = ploke::cluster_algebra_positivity::audit_cluster_positivity(seed_x1, seed_x2, lgv_w1, lgv_w4);
  rep.supply_positivity_certified =
      (rep.cluster.all_cluster_positive && rep.cluster.totally_positive_lgv &&
       rep.cluster.pentagon_closure_err < 1e-12 && rep.cluster.laurent_x4_identity_err < 1e-13);
  return rep;
}

}  // namespace economics::total_positivity_supply_flows
