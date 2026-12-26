#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "economics/non_hermitian_supply_chains/non_hermitian_supply_chains.hpp"

int main() {
  using namespace economics::non_hermitian_supply_chains;

  const auto rep = analyze_non_hermitian_supply_chains(1.80, 0.60, 0.60, 0.45);
  assert(rep.supply_skin.similarity_hermitian_err < 1e-13);
  assert(rep.supply_skin.obc_eigen_max_res < 1e-12);
  assert(rep.supply_skin.skin_effect_active);
  assert(rep.supply_skin.spectral_winding == -1);
  assert(rep.supply_skin.boundary_skin_weight > 0.95);
  assert(rep.supply_skin.pt_unbroken);
  assert(std::abs(rep.supply_skin.pt_discriminant - 0.64) < 1e-13);

  assert(rep.liquidity_bridge.converged);
  assert(rep.liquidity_bridge.row_marginal_err < 1e-11);
  assert(rep.liquidity_bridge.col_marginal_err < 1e-11);
  assert(rep.liquidity_bridge.max_interp_mass_err < 1e-11);
  assert(rep.liquidity_bridge.kl_optimality_gain > 0.0);

  std::cout << "check_non_hermitian_supply_chains passed all assertions.\n";
  return 0;
}
