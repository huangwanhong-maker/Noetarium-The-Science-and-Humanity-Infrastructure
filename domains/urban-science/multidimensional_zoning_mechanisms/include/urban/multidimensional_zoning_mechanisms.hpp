#pragma once

// urban::multidimensional_zoning_mechanisms — Multidimensional Urban Zoning & Transit-Oriented
// Development Mechanism Design via Rochet Cyclical Monotonicity and Tropical Min-Plus
// Shortest-Path Payment Potentials (arXiv:2505.13687).
// Pure header-only C++20, zero I/O.

#include "hermeneia/rochet_cyclical_monotonicity.hpp"

namespace urban::multidimensional_zoning_mechanisms {

struct UrbanZoningMechanismReport {
  hermeneia::rochet_cyclical_monotonicity::RochetComparisonReport rochet_zoning;
  bool zoning_mechanism_certified = false;
};

[[nodiscard]] inline UrbanZoningMechanismReport audit_urban_zoning_mechanism(
    double twist_alpha = 0.75) {
  UrbanZoningMechanismReport rep;
  rep.rochet_zoning = hermeneia::rochet_cyclical_monotonicity::audit_multidimensional_rochet(twist_alpha);
  rep.zoning_mechanism_certified = rep.rochet_zoning.rochet_theorem_certified;
  return rep;
}

}  // namespace urban::multidimensional_zoning_mechanisms
