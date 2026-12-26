#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/bond_percolation_bethe.hpp>

int main() {
  const auto rep = phainein::bond_percolation_bethe::audit_bethe_percolation(3, 0.75);
  assert(std::abs(rep.critical_p_c - 0.50) < 1e-14);
  assert(std::abs(rep.extinction_u - 1.0 / 3.0) < 1e-14);
  assert(std::abs(rep.giant_component_S - 26.0 / 27.0) < 1e-14);
  assert(rep.subcritical_S == 0.0);
  assert(rep.fixed_point_residual < 1e-14);
  assert(std::abs(rep.molloy_reed_pc - 0.25) < 1e-14);
  assert(rep.supercritical_giant_exists);
  return 0;
}
