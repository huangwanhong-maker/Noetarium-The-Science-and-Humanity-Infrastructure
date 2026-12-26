#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "hermeneia/submodular_lovasz_curvature.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace hermeneia::submodular_lovasz_curvature;

  // 1. Weighted 6-site facility-location submodular coverage
  const std::vector<double> w_dem = {2.0, 1.8, 1.5, 2.2, 1.4, 1.6};
  const std::vector<std::vector<double>> aff = {
      {0.95, 0.40, 0.15, 0.55, 0.20, 0.10},
      {0.45, 0.90, 0.35, 0.25, 0.60, 0.15},
      {0.15, 0.40, 0.92, 0.20, 0.30, 0.50},
      {0.60, 0.20, 0.25, 0.96, 0.35, 0.40},
      {0.20, 0.55, 0.30, 0.40, 0.88, 0.45},
      {0.10, 0.20, 0.55, 0.35, 0.40, 0.94},
  };
  const auto fl = make_facility_location_submodular(w_dem, aff);
  const auto rep = audit_submodular_welfare(fl, 3);
  require(rep.is_normalized && rep.is_monotone && rep.is_submodular, "facility loc submodular");
  require(rep.total_curvature_c > 0.2 && rep.total_curvature_c < 0.98, "intermediate curvature");
  require(rep.curvature_sharpened_bound > rep.nemhauser_wolsey_bound, "sharpened bound beats 1-1/e");
  require(rep.beats_curvature_bound, "greedy beats curvature bound");
  require(rep.lovasz_convexity_verified, "lovasz convexity & multilinear envelope verified");
  require(rep.max_lovasz_vertex_err < 1e-14, "exact lovasz vertex identity");
  require(rep.envelope_gap_F_minus_L >= -1e-12, "F(x) >= f_hat(x)");

  // 2. Concave-of-modular: alpha = 1.0 => exact zero curvature c = 0, bound = 1.0!
  const auto mod = make_concave_modular_submodular({1.0, 2.0, 3.0, 4.0}, 1.0);
  const auto rep_mod = audit_submodular_welfare(mod, 2);
  require(std::abs(rep_mod.total_curvature_c) < 1e-14, "modular curvature = 0");
  require(std::abs(rep_mod.curvature_sharpened_bound - 1.0) < 1e-14, "modular bound = 1");
  require(std::abs(rep_mod.greedy_opt_ratio - 1.0) < 1e-14, "modular greedy exact");

  std::cout << "check_submodular_lovasz_curvature passed: c=" << rep.total_curvature_c
            << " bound=" << rep.curvature_sharpened_bound
            << " ratio=" << rep.greedy_opt_ratio
            << " jensen_gap=" << rep.lovasz_jensen_gap << "\n";
  return 0;
}
