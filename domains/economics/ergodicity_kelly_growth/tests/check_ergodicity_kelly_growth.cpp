#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/ergodicity_kelly_growth.hpp>

int main() {
  const auto rep = economics::ergodicity_kelly_growth::audit_ergodicity_kelly(0.50, 0.40, 0.25);
  assert(rep.ergodicity_kelly_certified);
  assert(rep.ergodicity.non_ergodic_ruin_paradox);
  return 0;
}
