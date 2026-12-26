#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "urban/gromov_transit_geometry/gromov_transit_geometry.hpp"

int main() {
  using namespace urban::gromov_transit_geometry;

  const auto rep = analyze_gromov_transit_geometry(0.70, 3.60);
  assert(std::abs(rep.transit_geometry.hub_tree_delta) < 1e-13);
  assert(std::abs(rep.transit_geometry.grid_ring_delta - 1.0) < 1e-13);
  assert(rep.transit_geometry.gw_isometry_err < 1e-13);
  assert(rep.transit_geometry.gw_ring_vs_tree_dist > 0.2);
  assert(rep.transit_geometry.gw_cut_link_dist > 0.5);

  assert(rep.adoption.explosive_tipping);
  assert(rep.adoption.bistability_width > 0.75);
  assert(rep.adoption.jump_adoption_size > 0.45);
  assert(rep.adoption.low_seed_rho < 1e-3);
  assert(rep.adoption.high_seed_rho > 0.5);
  assert(rep.adoption.civic_condorcet_w1 == 1 && rep.adoption.civic_double_cover_chi == 2);

  std::cout << "check_gromov_transit_geometry passed all assertions.\n";
  return 0;
}
