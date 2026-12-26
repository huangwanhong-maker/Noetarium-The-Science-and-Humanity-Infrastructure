#pragma once

// urban::braess_resistance_tolling — Metropolitan Street-Network Foster Effective
// Resistance & Rayleigh Monotonicity Contrasted Against Selfish Commuter Braess
// Road-Diet Paradox (PoA = 4/3) and Marginal-Cost Pigouvian Congestion Tolling.
// Pure header-only C++20, zero I/O.

#include "ploke/effective_resistance_braess.hpp"

namespace urban::braess_resistance_tolling {

struct StreetBraessReport {
  ploke::effective_resistance_braess::FosterRayleighReport foster_resilience;
  ploke::effective_resistance_braess::BraessPigouReport wardrop_braess;
  bool street_braess_certified = false;
};

[[nodiscard]] inline StreetBraessReport audit_street_braess_tolling(
    double shortcut_conductance = 2.0,
    double shortcut_latency_eps = 0.0) {
  StreetBraessReport rep;
  rep.foster_resilience = ploke::effective_resistance_braess::audit_foster_effective_resistance(
      shortcut_conductance);
  rep.wardrop_braess = ploke::effective_resistance_braess::audit_braess_paradox_pigou(
      shortcut_latency_eps);
  rep.street_braess_certified = (rep.foster_resilience.foster_certified &&
                                 rep.wardrop_braess.pigou_cures_paradox);
  return rep;
}

}  // namespace urban::braess_resistance_tolling
