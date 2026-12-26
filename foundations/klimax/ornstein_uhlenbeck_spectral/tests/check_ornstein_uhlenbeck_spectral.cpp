#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/ornstein_uhlenbeck_spectral.hpp>

int main() {
  using namespace klimax::ornstein_uhlenbeck_spectral;
  // Default: r0=0.03, r_bar=0.06, theta=0.5, sigma=0.04, T=10
  // stat_var = 0.0016 / 1.0 = 0.0016, convexity_adj = 0.0016 / 0.5 = 0.0032, R_inf = 0.0568
  const auto r = analyze_ou_vasicek({});
  assert(r.certified);
  assert(std::abs(r.stationary_var - 0.0016) < 1e-14);
  assert(std::abs(r.convexity_adj - 0.0032) < 1e-14);
  assert(std::abs(r.long_rate_R_inf - 0.0568) < 1e-14);
  assert(std::abs(r.spectral_gap_lam1 - 0.5) < 1e-14);
  assert(std::abs(r.B_T - 2.0 * (1.0 - std::exp(-5.0))) < 1e-13);
  assert(r.riccati_B_ode_err < 1e-13);
  assert(r.riccati_A_ode_err < 1e-13);
  assert(r.spot_yield_Y > r.r0 && r.spot_yield_Y < r.r_bar);
  return 0;
}
