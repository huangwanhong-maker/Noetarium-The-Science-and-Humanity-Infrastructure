#pragma once

// urban::hodge_traffic_scattering — Street-Segment Urban Traffic 1-Hodge Scattering
// Separating Commuting Demand (Gradient), Cruising-for-Parking Eddies (Curl), and
// Ring-Road Beltway Circulation (Harmonic) with Exact Parseval Conservation.
// Pure header-only C++20, zero I/O.

#include "phainein/hodge_signal_scattering.hpp"

namespace urban::hodge_traffic_scattering {

struct UrbanTrafficHodgeReport {
  phainein::hodge_signal_scattering::HodgeScatteringReport street_hodge;
  double noise_rejection_ratio = 0.0;  // 1 - filtered_nonharm_attenuation
  bool traffic_hodge_certified = false;
};

[[nodiscard]] inline UrbanTrafficHodgeReport audit_urban_traffic_hodge(
    double commute_grad_w = 1.00,
    double parking_curl_w = 0.80,
    double ring_harm_w = 0.65,
    double filter_time = 1.50) {
  UrbanTrafficHodgeReport rep;
  rep.street_hodge = phainein::hodge_signal_scattering::audit_canonical_hodge_scattering(
      commute_grad_w, parking_curl_w, ring_harm_w, filter_time);
  rep.noise_rejection_ratio = 1.0 - rep.street_hodge.filtered_nonharm_attenuation;
  rep.traffic_hodge_certified = (rep.street_hodge.hodge_certified &&
                                 rep.noise_rejection_ratio > 0.70);
  return rep;
}

}  // namespace urban::hodge_traffic_scattering
