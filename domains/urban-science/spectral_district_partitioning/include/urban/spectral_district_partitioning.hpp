#pragma once

#include <phainein/fiedler_cheeger_partition.hpp>

namespace urban::spectral_district_partitioning {

struct DistrictCheegerReport {
  phainein::fiedler_cheeger_partition::FiedlerCheegerAudit cheeger{};
  bool district_cheeger_certified = false;
};

inline DistrictCheegerReport audit_district_cheeger(double bridge_weight_w = 1.0) {
  DistrictCheegerReport rep{};
  rep.cheeger = phainein::fiedler_cheeger_partition::audit_fiedler_cheeger(bridge_weight_w);
  rep.district_cheeger_certified = rep.cheeger.cheeger_sandwich_certified;
  return rep;
}

}  // namespace urban::spectral_district_partitioning
