#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/sparse_urban_sensor_l1_recovery.hpp>

int main() {
  using namespace urban::sparse_urban_sensor_l1_recovery;
  const auto rep = analyze_sensor_recovery({});
  assert(rep.sensor_recovery_certified);
  assert(rep.l1_localization_err < 1e-12);
  assert(std::abs(rep.l2_false_alarm_leakage - 4.0) < 1e-12);
  assert(std::abs(rep.welch_efficiency_gap) < 1e-12);
  return 0;
}
