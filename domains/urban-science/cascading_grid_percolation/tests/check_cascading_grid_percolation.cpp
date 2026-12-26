#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/cascading_grid_percolation.hpp>

int main() {
  const auto rep = urban::cascading_grid_percolation::audit_grid_percolation(3, 0.75);
  assert(rep.grid_percolation_certified);
  assert(rep.percolation.supercritical_giant_exists);
  return 0;
}
