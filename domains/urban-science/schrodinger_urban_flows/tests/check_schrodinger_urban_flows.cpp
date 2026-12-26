#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "urban/schrodinger_urban_flows/schrodinger_urban_flows.hpp"

int main() {
  using namespace urban::schrodinger_urban_flows;

  const auto rep = analyze_schrodinger_urban_flows(0.40, 0.65, 1.60, 0.70);
  assert(rep.urban_bridge.converged);
  assert(rep.urban_bridge.row_marginal_err < 1e-11);
  assert(rep.urban_bridge.col_marginal_err < 1e-11);
  assert(rep.urban_bridge.max_interp_mass_err < 1e-11);
  assert(rep.urban_bridge.kl_gain > 0.0);
  assert(rep.urban_bridge.natural_evolution_kl < 1e-12);

  assert(rep.arterial_skin.similarity_err < 1e-13);
  assert(rep.arterial_skin.obc_eigen_err < 1e-12);
  assert(rep.arterial_skin.skin_localized);
  assert(rep.arterial_skin.winding_number == -1);
  assert(rep.arterial_skin.boundary_piling_fraction > 0.90);

  std::cout << "check_schrodinger_urban_flows passed all assertions.\n";
  return 0;
}
