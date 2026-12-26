#include <urban/dirac_urban_sync/dirac_rhythm_mobility.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace urban::dirac_urban_sync;

int main() {
  const auto res = audit_urban_dirac_mobility(0.60, 2.50, 3.50, 0.65);
  assert(res.dirac_sq_residual < 1e-14);
  assert(res.dirac_dispersion_residual < 1e-13);
  assert(std::abs(res.dirac_mass_gap - 1.20) < 1e-13);
  assert(res.dirac_harmonic_modes == 3);  // beta_0(1) + beta_1(2) = 3!
  assert(res.metropolitan_sync_achieved);
  assert(res.final_plaza_order_R > 0.98);
  assert(res.commuter_pythagorean_residual < 1e-14);
  assert(res.commuter_sigma_excess > 0.1);
  assert(res.commuter_sigma_housekeeping > 1.5);
  assert(res.speed_limit_holds);
  return 0;
}
