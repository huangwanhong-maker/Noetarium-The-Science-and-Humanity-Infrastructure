#include <klimax/geometric_excess_housekeeping.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace klimax::geometric_excess_housekeeping;

int main() {
  // 1. Driven 3-state ring at non-equilibrium steady state (p = {1/3, 1/3, 1/3}, k+=3, k-=1):
  //    dp/dt == 0 -> exact Sigma_ex == 0, Sigma_hk == Sigma_tot = 2 * ln(3)!
  const std::vector<std::vector<double>> W_ring = {
      {0.0, 1.0, 3.0},
      {3.0, 0.0, 1.0},
      {1.0, 3.0, 0.0},
  };
  const auto ness = decompose_excess_housekeeping(W_ring, {1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0});
  assert(ness.pythagorean_residual < 1e-14);
  assert(ness.onsager_orthogonality < 1e-14);
  assert(ness.sigma_excess < 1e-14);
  assert(std::abs(ness.sigma_housekeeping - 2.0 * std::log(3.0)) < 1e-13);

  // 2. Transient non-uniform distribution on driven ring -> BOTH Sigma_ex > 0 and Sigma_hk > 0,
  //    exact Pythagorean identity & discrete thermodynamic speed limit hold!
  const auto trans = decompose_excess_housekeeping(W_ring, {0.60, 0.25, 0.15});
  assert(trans.pythagorean_residual < 1e-14);
  assert(trans.onsager_orthogonality < 1e-14);
  assert(trans.sigma_excess > 0.05);
  assert(trans.sigma_housekeeping > 1.0);
  assert(trans.speed_limit_satisfied);
  assert(trans.speed_limit_efficiency > 0.0 && trans.speed_limit_efficiency <= 1.0 + 1e-12);

  // 3. Detailed-balance 3-node tree (0 -- 1 -- 2): zero cycles -> exact Sigma_hk == 0!
  const std::vector<std::vector<double>> W_tree = {
      {0.0, 2.0, 0.0},
      {1.0, 0.0, 1.0},
      {0.0, 2.0, 0.0},
  };
  const auto relax = decompose_excess_housekeeping(W_tree, {0.70, 0.20, 0.10});
  assert(relax.pythagorean_residual < 1e-14);
  assert(relax.sigma_housekeeping < 1e-14);
  assert(relax.sigma_excess > 0.1);
  assert(relax.speed_limit_satisfied);

  return 0;
}
