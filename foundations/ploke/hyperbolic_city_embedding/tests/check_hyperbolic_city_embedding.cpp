#include <cmath>
#include <cstdlib>
#include <iostream>

#include "ploke/hyperbolic_city_embedding.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace ploke::hyperbolic_city_embedding;
  const auto rep = audit_hyperbolic_urban_geometry(2.4, 0.35);
  require(rep.hyperbolic_hierarchy_certified, "hyperbolic hierarchy certified");
  require(rep.polar_vs_poincare_err < 1e-13, "polar vs poincare exact");
  require(rep.mobius_isometry_err < 1e-13, "mobius isometry exact");
  require(rep.gauss_bonnet_area > 0.7, "positive gauss-bonnet defect");
  require(rep.tree_embedding_distortion_h2 < 1.35, "low H2 tree distortion");
  require(rep.tree_embedding_distortion_e2 > 1.70, "high E2 crowding distortion");
  require(rep.distortion_improvement_ratio > 1.30, "H2 strictly beats E2");

  std::cout << "check_hyperbolic_city_embedding passed: dH2=" << rep.tree_embedding_distortion_h2
            << " dE2=" << rep.tree_embedding_distortion_e2
            << " gb_area=" << rep.gauss_bonnet_area << "\n";
  return 0;
}
