#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/fisher_kpp_traveling_wave.hpp>

int main() {
  const auto r = klimax::fisher_kpp_traveling_wave::audit_fisher_kpp(2.0, 2.0);
  assert(r.kpp_front_certified);
  assert(std::abs(r.c_min_speed - 4.0) < 1e-14);
  assert(std::abs(r.critical_decay_lam - 1.0) < 1e-14);
  assert(std::abs(r.az_over_cmin_ratio - (5.0 / (2.0 * std::sqrt(6.0)))) < 1e-14);
  assert(r.max_az_ode_residual < 1e-13);
  assert(r.subcritical_disc < 0.0);
  return 0;
}
