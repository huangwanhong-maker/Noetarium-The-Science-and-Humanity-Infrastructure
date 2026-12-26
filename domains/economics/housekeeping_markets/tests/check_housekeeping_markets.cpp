#include <economics/housekeeping_markets/payment_thermo_dirac.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace economics::housekeeping_markets;

int main() {
  const auto res = audit_payment_thermo_dirac(3.0, 0.60, 0.50, 2.50);
  assert(res.ness_sigma_excess < 1e-14);
  assert(std::abs(res.ness_sigma_housekeeping - 2.0 * std::log(3.0)) < 1e-13);
  assert(res.pythagorean_residual < 1e-14);
  assert(res.onsager_orthogonality < 1e-14);
  assert(res.transient_sigma_excess > 0.05);
  assert(res.transient_sigma_housekeeping > 1.0);
  assert(res.speed_limit_satisfied);
  assert(res.dirac_sq_residual < 1e-14);
  assert(std::abs(res.dirac_spectral_gap - 1.0) < 1e-13);
  assert(res.interbank_synchronized);
  return 0;
}
