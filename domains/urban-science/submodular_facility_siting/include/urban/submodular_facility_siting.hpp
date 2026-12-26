#pragma once

// urban::submodular_facility_siting — Metropolitan Transit-Hub & Civic Park Siting via
// Submodular Coverage Maximization, Conforti-Cornuejols Curvature Bounds, and Lovasz Duality.
// Pure header-only C++20, zero I/O.

#include "hermeneia/submodular_lovasz_curvature.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace urban::submodular_facility_siting {

struct MetropolitanSitingReport {
  hermeneia::submodular_lovasz_curvature::SubmodularAuditReport facility_audit;
  std::vector<double> alpha_sweep;
  std::vector<double> curvature_sweep;
  std::vector<double> bound_sweep;
  bool siting_certificate_valid = false;
};

[[nodiscard]] inline MetropolitanSitingReport audit_metropolitan_facility_siting(
    std::size_t budget_k = 3,
    double spillover_decay = 0.45) {
  MetropolitanSitingReport rep;
  // 6 metropolitan districts with population weights and cross-district accessibility matrix
  const std::vector<double> pop = {2.0, 1.8, 1.5, 2.2, 1.4, 1.6};
  const double s = std::clamp(spillover_decay, 0.05, 0.95);
  const std::vector<std::vector<double>> aff = {
      {0.96, s, 0.35 * s, 0.60 * s, 0.25 * s, 0.15 * s},
      {s, 0.92, 0.80 * s, 0.30 * s, 0.70 * s, 0.20 * s},
      {0.35 * s, 0.80 * s, 0.94, 0.25 * s, 0.45 * s, 0.75 * s},
      {0.60 * s, 0.30 * s, 0.25 * s, 0.98, 0.55 * s, 0.50 * s},
      {0.25 * s, 0.70 * s, 0.45 * s, 0.55 * s, 0.90, 0.65 * s},
      {0.15 * s, 0.20 * s, 0.75 * s, 0.50 * s, 0.65 * s, 0.95},
  };
  const auto fn = hermeneia::submodular_lovasz_curvature::make_facility_location_submodular(pop, aff);
  rep.facility_audit = hermeneia::submodular_lovasz_curvature::audit_submodular_welfare(fn, budget_k);

  // Curvature sweep across concave-of-modular exponents alpha in [0.25, 1.0]
  const std::vector<double> w_mod = {1.2, 1.5, 1.8, 2.1, 1.4};
  const std::vector<double> alphas = {0.25, 0.40, 0.55, 0.70, 0.85, 1.00};
  for (double al : alphas) {
    const auto cm = hermeneia::submodular_lovasz_curvature::make_concave_modular_submodular(w_mod, al);
    const auto au = hermeneia::submodular_lovasz_curvature::audit_submodular_welfare(cm, 2);
    rep.alpha_sweep.push_back(al);
    rep.curvature_sweep.push_back(au.total_curvature_c);
    rep.bound_sweep.push_back(au.curvature_sharpened_bound);
  }

  rep.siting_certificate_valid = (rep.facility_audit.is_submodular &&
                                  rep.facility_audit.beats_curvature_bound &&
                                  rep.facility_audit.lovasz_convexity_verified);
  return rep;
}

}  // namespace urban::submodular_facility_siting
