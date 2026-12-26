#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/total_positivity_supply_flows.hpp>

int main() {
  const auto r = economics::total_positivity_supply_flows::audit_supply_cluster(2.0, 3.0, 2.0, 3.0);
  assert(r.supply_positivity_certified);
  assert(std::abs(r.cluster.cycle_product - 12.0) < 1e-13);
  return 0;
}
