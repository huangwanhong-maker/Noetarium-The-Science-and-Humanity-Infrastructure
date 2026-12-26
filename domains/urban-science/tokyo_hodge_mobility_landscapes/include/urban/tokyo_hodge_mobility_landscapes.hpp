#pragma once

// urban::tokyo_hodge_mobility_landscapes — Metropolitan Origin-Destination Hodge
// Potential Landscapes & Pandemic/Telework Structural Regime Shifts (arXiv:2505.20929).
// Pure header-only C++20, zero I/O.

#include "ploke/hodge_potential_mobility.hpp"

namespace urban::tokyo_hodge_mobility_landscapes {

struct MetropolitanHodgeReport {
  ploke::hodge_potential_mobility::UrbanShockHodgeReport mobility_shift;
  bool mobility_landscape_certified = false;
};

[[nodiscard]] inline MetropolitanHodgeReport audit_tokyo_mobility_landscape(
    double cbd_pull_pre = 4.0,
    double cbd_pull_post = 1.2,
    double loop_curl_w = 1.5) {
  MetropolitanHodgeReport rep;
  rep.mobility_shift = ploke::hodge_potential_mobility::audit_metropolitan_hodge_shift(
      cbd_pull_pre, cbd_pull_post, loop_curl_w);
  rep.mobility_landscape_certified = rep.mobility_shift.regime_shift_certified;
  return rep;
}

}  // namespace urban::tokyo_hodge_mobility_landscapes
