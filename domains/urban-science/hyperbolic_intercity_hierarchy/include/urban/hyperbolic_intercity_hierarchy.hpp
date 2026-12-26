#pragma once

// urban::hyperbolic_intercity_hierarchy — Latent Hyperbolic Geometry of Intercity Mobility
// Systems (arXiv:2604.04459): Exact Poincare-Disk / SU(1,1) Mobius Isometry, Gauss-Bonnet
// Curvature Area, and Low-Distortion Hierarchical Urban Tree Embeddings vs. Euclidean Crowding.
// Pure header-only C++20, zero I/O.

#include "ploke/hyperbolic_city_embedding.hpp"

namespace urban::hyperbolic_intercity_hierarchy {

struct IntercityHyperbolicReport {
  ploke::hyperbolic_city_embedding::HyperbolicGeometryReport geometry;
  double distortion_reduction_pct = 0.0;
  bool intercity_hyperbolic_certified = false;
};

[[nodiscard]] inline IntercityHyperbolicReport audit_intercity_hyperbolic_system(
    double shell_step_r = 2.4,
    double mobius_shift = 0.35) {
  IntercityHyperbolicReport rep;
  rep.geometry = ploke::hyperbolic_city_embedding::audit_hyperbolic_urban_geometry(
      shell_step_r, mobius_shift);
  if (rep.geometry.tree_embedding_distortion_e2 > 1e-12) {
    rep.distortion_reduction_pct =
        (rep.geometry.tree_embedding_distortion_e2 - rep.geometry.tree_embedding_distortion_h2) /
        rep.geometry.tree_embedding_distortion_e2;
  }
  rep.intercity_hyperbolic_certified = rep.geometry.hyperbolic_hierarchy_certified;
  return rep;
}

}  // namespace urban::hyperbolic_intercity_hierarchy
