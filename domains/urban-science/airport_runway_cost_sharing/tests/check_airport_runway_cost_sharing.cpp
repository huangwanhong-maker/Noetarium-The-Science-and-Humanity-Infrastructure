#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/airport_runway_cost_sharing.hpp>

int main() {
  using namespace urban::airport_runway_cost_sharing;
  const auto rep = analyze_runway_sharing({});
  assert(rep.runway_sharing_certified);
  assert(std::abs(rep.total_runway_budget - 60.0) < 1e-13);
  assert(std::abs(rep.widebody_fair_charge - 37.0) < 1e-13);
  assert(std::abs(rep.commuter_fair_charge - 3.0) < 1e-13);
  return 0;
}
