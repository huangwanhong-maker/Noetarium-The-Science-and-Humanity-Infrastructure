#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/cover_universal_rebalancing.hpp>

int main() {
  const auto r = economics::cover_universal_rebalancing::audit_cover_rebalancing(2.0, 0.5, 0.5);
  assert(r.cover_rebalancing_certified && std::abs(r.cover.opt_crp_cycle_wealth - 1.125) < 1e-14);
  return 0;
}
