#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/discrete_exterior_calculus.hpp>

int main() {
  const auto rep = ploke::discrete_exterior_calculus::audit_discrete_exterior_calculus(2.0, 6.0);
  assert(rep.dec_certified);
  assert(rep.nilpotency_err < 1e-14);
  assert(rep.stokes_theorem_err < 1e-14);
  assert(rep.row_sum_err < 1e-14);
  assert(std::abs(rep.triangle_area - std::sqrt(3.0)) < 1e-14);
  assert(std::abs(rep.dirichlet_heat_energy - 36.0 / std::sqrt(3.0)) < 1e-13);
  return 0;
}
