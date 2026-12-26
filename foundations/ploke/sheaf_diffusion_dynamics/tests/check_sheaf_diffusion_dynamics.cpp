#include <cmath>
#include <cstdlib>
#include <iostream>

#include "ploke/sheaf_diffusion_dynamics.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace ploke::sheaf_diffusion_dynamics;

  const auto triad = audit_sheaf_oversmoothing_triad(2.0943951023931953, 18.0, 25);
  require(triad.trivial_oversmoothed, "trivial oversmoothed");
  require(triad.diversity_preserved_under_balanced, "balanced O(2) preserves diversity");
  require(triad.frustration_collapses_h0, "frustration collapses H0");
  require(triad.trivial_oversmoothing.dim_h0 == 2, "trivial dim H0 = 2");
  require(triad.balanced_pluralistic.dim_h0 == 2, "balanced dim H0 = 2");
  require(triad.frustrated_stalemate.dim_h0 == 0, "frustrated dim H0 = 0");
  require(triad.frustrated_cycle_formula_err < 1e-12, "exact C3 holonomy gap 2(1-cos(phi/3))");
  require(triad.balanced_pluralistic.final_variance > 0.35, "strictly positive equilibrium diversity");
  require(triad.trivial_oversmoothing.final_variance < 1e-5, "trivial variance vanishes");

  std::cout << "check_sheaf_diffusion_dynamics passed: trivial_var=" << triad.trivial_oversmoothing.final_variance
            << " balanced_var=" << triad.balanced_pluralistic.final_variance
            << " c3_err=" << triad.frustrated_cycle_formula_err << "\n";
  return 0;
}
