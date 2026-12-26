#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/strategyproof_two_facility_siting.hpp>

int main() {
  const auto r = urban::strategyproof_two_facility_siting::audit_two_facility_siting(2.0, 4.0, 10.0);
  assert(r.facility_siting_certified);
  assert(std::abs(r.siting.two_fac_endpoints_ratio - 1.5) < 1e-14);
  return 0;
}
