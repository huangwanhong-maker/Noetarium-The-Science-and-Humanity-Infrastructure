#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/spanning_tree_grid_redundancy.hpp>

int main() {
  using namespace urban::spanning_tree_grid_redundancy;
  const auto rep = analyze_grid_redundancy({});
  assert(rep.grid_redundancy_certified);
  assert(std::abs(rep.weighted_spanning_trees - 16.0) < 1e-12);
  assert(std::abs(rep.redundancy_over_ring - 4.0) < 1e-12);
  assert(std::abs(rep.chord_criticality - 0.5) < 1e-12);
  return 0;
}
