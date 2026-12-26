#pragma once

#include <ploke/tropical_bellman_minplus.hpp>

namespace urban::minplus_transit_network_calculus {

struct MinPlusTransitReport {
  ploke::tropical_bellman_minplus::MinPlusCalculusAudit minplus{};
  bool transit_minplus_certified = false;
};

inline MinPlusTransitReport audit_minplus_transit(double burst_b = 6.0,
                                                  double rate_r = 2.0,
                                                  double rate_R1 = 4.0,
                                                  double lat_T1 = 1.0,
                                                  double rate_R2 = 3.0,
                                                  double lat_T2 = 2.0) {
  MinPlusTransitReport rep{};
  rep.minplus = ploke::tropical_bellman_minplus::audit_minplus_calculus(
      burst_b, rate_r, rate_R1, lat_T1, rate_R2, lat_T2);
  rep.transit_minplus_certified = rep.minplus.minplus_certified;
  return rep;
}

}  // namespace urban::minplus_transit_network_calculus
