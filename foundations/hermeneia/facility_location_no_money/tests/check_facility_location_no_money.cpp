#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/facility_location_no_money.hpp>

int main() {
  const auto r = hermeneia::facility_location_no_money::audit_facility_location(2.0, 4.0, 10.0);
  assert(r.mechanism_certified);
  assert(std::abs(r.one_fac_opt_cost - 12.0) < 1e-14);
  assert(std::abs(r.one_fac_median_cost - 12.0) < 1e-14);
  assert(r.one_fac_max_manip_gain < 1e-14);
  assert(std::abs(r.two_fac_opt_cost - 4.0) < 1e-14);
  assert(std::abs(r.two_fac_endpoints_cost - 6.0) < 1e-14);
  assert(std::abs(r.two_fac_endpoints_ratio - 1.5) < 1e-14);
  assert(r.two_fac_prop_expected_cost > 4.0 && r.two_fac_prop_ratio < 2.0);
  return 0;
}
