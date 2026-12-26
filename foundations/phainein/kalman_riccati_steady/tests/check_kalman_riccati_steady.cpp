#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/kalman_riccati_steady.hpp>

int main() {
  using namespace phainein::kalman_riccati_steady;
  // Random walk exact golden-ratio DARE: a=1, Q=1, R=1 -> P^2 - P - 1 = 0 => P* = (1+sqrt(5))/2 = phi!
  const auto phi_case = analyze_kalman_riccati({1.0, 1.0, 1.0});
  const double phi = 0.5 * (1.0 + std::sqrt(5.0));
  assert(phi_case.certified);
  assert(std::abs(phi_case.prior_var_P - phi) < 1e-12);
  assert(std::abs(phi_case.kalman_gain_K - (phi / (phi + 1.0))) < 1e-12);
  assert(phi_case.dare_residual < 1e-12);

  // Default AR(1) macro filter: a=0.8, Q=1.0, R=2.0
  const auto def = analyze_kalman_riccati({});
  assert(def.certified);
  assert(def.dare_residual < 1e-12);
  assert(def.iter_conv_err < 1e-10);
  assert(def.posterior_var < def.prior_var_P && def.posterior_var < def.obs_noise_R);
  return 0;
}
