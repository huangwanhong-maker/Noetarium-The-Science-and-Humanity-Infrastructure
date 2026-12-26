#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/tropical_bimatrix_nash_equilibria.hpp>

int main() {
  const auto rep = economics::tropical_bimatrix_nash_equilibria::audit_bimatrix_nash(3.0);
  assert(rep.nash_lcp_certified);
  return 0;
}
