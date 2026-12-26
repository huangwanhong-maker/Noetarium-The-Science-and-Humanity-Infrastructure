#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/spectral_sis_epidemic_control.hpp>

int main() {
  const auto r = ploke::spectral_sis_epidemic_control::audit_spectral_sis(9, 0.50);
  assert(r.sis_threshold_certified && r.hub_fragility_paradox);
  assert(std::abs(r.star_lambda_max - 3.0) < 1e-14);
  assert(std::abs(r.star_threshold_tc - (1.0 / 3.0)) < 1e-14);
  assert(std::abs(r.star_hub_endemic - (5.0 / 11.0)) < 1e-14);
  assert(std::abs(r.star_spoke_endemic - (5.0 / 27.0)) < 1e-14);
  assert(r.ring_endemic == 0.0);
  assert(r.nimfa_fixed_point_err < 1e-14);
  return 0;
}
