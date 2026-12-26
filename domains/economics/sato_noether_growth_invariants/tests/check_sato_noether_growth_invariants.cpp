#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/sato_noether_growth_invariants.hpp>

int main() {
  const auto r = economics::sato_noether_growth_invariants::audit_sato_noether(0.08, 0.04, 10.0);
  assert(r.sato_noether_certified);
  return 0;
}
