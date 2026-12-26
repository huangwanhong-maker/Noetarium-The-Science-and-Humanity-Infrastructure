#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "ploke/kuramoto_spectral_sync.hpp"

int main() {
  ploke::kuramoto_spectral_sync::KuramotoParams p{};
  p.coupling_K = 3.0;
  p.detuning_omega = 1.0;
  const auto r = ploke::kuramoto_spectral_sync::analyze_kuramoto_sync(p);
  assert(r.certified);
  assert(r.phase_locked);
  assert(std::abs(r.critical_Kc - 2.0) < 1e-12);
  assert(std::abs(r.locked_phase_lag - std::asin(2.0 / 3.0)) < 1e-12);
  const double expected_r = std::sqrt(0.5 * (1.0 + std::sqrt(5.0) / 3.0));
  assert(std::abs(r.order_param_r - expected_r) < 1e-12);
  assert(std::abs(r.stability_eig + std::sqrt(5.0)) < 1e-12);
  assert(r.rk4_lock_err < 1e-5);

  p.coupling_K = 1.5;
  const auto r_sub = ploke::kuramoto_spectral_sync::analyze_kuramoto_sync(p);
  assert(!r_sub.phase_locked);
  assert(std::abs(r_sub.order_param_r) < 1e-12);
  return 0;
}
