#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/laguerre_service_catchment.hpp>

int main() {
  using namespace urban::laguerre_service_catchment;
  const auto rep = analyze_service_catchment({});
  assert(rep.catchment_certified);
  assert(std::abs(rep.central_hub_quota - 4.0) < 1e-13);
  assert(std::abs(rep.total_commute_cost - 24.0) < 1e-12);
  assert(std::abs(rep.capacity_rebalance_cost - 8.0) < 1e-12);
  return 0;
}
