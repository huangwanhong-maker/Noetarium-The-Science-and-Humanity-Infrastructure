#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "economics/simplicial_systemic_contagion/simplicial_systemic_contagion.hpp"

int main() {
  using namespace economics::simplicial_systemic_contagion;

  const auto rep = analyze_simplicial_systemic_contagion(0.75, 3.50, 1.0);
  assert(rep.crisis.explosive_regime);
  assert(rep.crisis.in_bistable_zone);
  assert(rep.crisis.bistability_width > 0.7);
  assert(rep.crisis.explosive_jump_size > 0.4);
  assert(rep.crisis.forward_final_rho < 1e-3);
  assert(rep.crisis.backward_final_rho > 0.5);
  assert(rep.crisis.ode_fixed_point_err < 1e-12);
  assert(rep.crisis.condorcet_w1 == 1 && rep.crisis.condorcet_double_cover_euler == 2);
  assert(rep.crisis.transitive_w1 == 0);

  assert(std::abs(rep.market_geometry.tree_delta_hyperbolicity) < 1e-13);
  assert(std::abs(rep.market_geometry.ring_delta_hyperbolicity - 1.0) < 1e-13);
  assert(rep.market_geometry.gw_isometry_err < 1e-13);
  assert(std::abs(rep.market_geometry.gw_link_disruption_sq - 0.5) < 1e-12);

  std::cout << "check_simplicial_systemic_contagion passed all assertions.\n";
  return 0;
}
