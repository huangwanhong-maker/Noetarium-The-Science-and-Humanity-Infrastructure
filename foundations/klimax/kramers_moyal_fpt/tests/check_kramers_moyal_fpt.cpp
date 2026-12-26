#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/kramers_moyal_fpt.hpp>

int main() {
  using namespace klimax::kramers_moyal_fpt;
  // Canonical default: a=4, mu=1, sigma=2, s=0.25, L=8
  const auto r = analyze_first_passage({});
  assert(r.certified);
  assert(std::abs(r.peclet_number - 1.0) < 1e-12);
  assert(std::abs(r.mean_tau - 4.0) < 1e-12);
  assert(std::abs(r.var_tau - 16.0) < 1e-12);
  assert(std::abs(r.cv_squared - 1.0) < 1e-12);
  assert(std::abs(r.skewness - 3.0) < 1e-12);
  assert(std::abs(r.mode_tau - 2.0 * (std::sqrt(13.0) - 3.0)) < 1e-12);
  assert(std::abs(r.laplace_transform - std::exp(1.0 - std::sqrt(3.0))) < 1e-12);
  assert(r.backward_ode_err < 1e-12);
  assert(r.splitting_ode_err < 1e-12);
  // Splitting probability at midpoint a=4, L=8, k = 2*1/4 = 0.5: (1 - e^-2)/(1 - e^-4) = 1/(1 + e^-2)
  const double expected_split = 1.0 / (1.0 + std::exp(-2.0));
  assert(std::abs(r.splitting_prob_upper - expected_split) < 1e-12);
  assert(r.integral_mass_err < 1e-4);
  assert(r.integral_mean_err < 1e-3);
  assert(r.t_sweep.size() == 15);

  // Higher Peclet regime: a=6, mu=2, sigma=1 => Pe=12, mean=3, var=6/8=0.75
  const auto hi = analyze_first_passage({6.0, 2.0, 1.0, 0.5, 12.0});
  assert(hi.certified);
  assert(std::abs(hi.peclet_number - 12.0) < 1e-12);
  assert(std::abs(hi.mean_tau - 3.0) < 1e-12);
  assert(std::abs(hi.var_tau - 0.75) < 1e-12);
  assert(hi.mode_tau > r.mode_tau * 0.5);
  return 0;
}
