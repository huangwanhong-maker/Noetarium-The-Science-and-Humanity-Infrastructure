#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/nagel_schreckenberg_fundamental_diagram.hpp>

int main() {
  using namespace urban::nagel_schreckenberg_fundamental_diagram;
  const auto rep = analyze_traffic_diagram({});
  assert(rep.traffic_ca_certified);
  assert(std::abs(rep.capacity_utilization - 1.0) < 1e-12);
  assert(std::abs(rep.congestion_speed_ratio - 1.0) < 1e-12);
  assert(!rep.is_congested);

  const auto jam = analyze_traffic_diagram({60, 36, 3});
  assert(jam.traffic_ca_certified);
  assert(jam.is_congested);
  assert(jam.capacity_utilization < 0.6);
  return 0;
}
