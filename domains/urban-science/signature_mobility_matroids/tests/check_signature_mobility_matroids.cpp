#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "urban/signature_mobility_matroids/signature_mobility_matroids.hpp"

int main() {
  using namespace urban::signature_mobility_matroids;

  const auto rep = analyze_signature_mobility_matroids(0.80, 2.20, 1.0);
  // Closed elliptical commute loop: zero net displacement, positive Levy area ~ pi * 0.80 ~ 2.51!
  assert(rep.mobility_signature.all_rough_path_laws_exact);
  assert(std::abs(rep.mobility_signature.displacement_x) < 1e-12);
  assert(std::abs(rep.mobility_signature.displacement_y) < 1e-12);
  assert(rep.mobility_signature.levy_loop_area > 2.4 && rep.mobility_signature.levy_loop_area < 2.6);
  assert(rep.mobility_signature.chen_split_err < 1e-12);
  assert(rep.mobility_signature.shuffle_err < 1e-12);
  assert(rep.mobility_signature.reparam_err < 1e-12);

  // Curb-space matroid allocation: Unit-Demand Lorentzian vs. Complementary Bundling failure
  assert(rep.curb_matroid.unit_demand_lorentzian);
  assert(rep.curb_matroid.unit_demand_m_natural);
  assert(rep.curb_matroid.unit_demand_lambda_2 <= 1e-9);
  assert(rep.curb_matroid.unit_demand_greedy_gap < 1e-12);

  assert(!rep.curb_matroid.bundle_comp_lorentzian);
  assert(rep.curb_matroid.bundle_comp_pos_eigs == 2);
  assert(rep.curb_matroid.bundle_comp_lambda_2 > 0.25);
  assert(rep.curb_matroid.bundle_comp_greedy_gap > 1.0);

  std::cout << "check_signature_mobility_matroids passed all assertions.\n";
  return 0;
}
