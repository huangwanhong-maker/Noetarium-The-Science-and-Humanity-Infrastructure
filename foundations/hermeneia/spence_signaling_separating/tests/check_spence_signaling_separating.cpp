#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/spence_signaling_separating.hpp>

int main() {
  using namespace hermeneia::spence_signaling_separating;
  // Default: theta_H=10, theta_L=4, lambda=0.7 > lambda*=0.6
  // e_min=24, e_max=60, width=36, u_H_riley=7.6, w_pool=8.2 > 7.6 (Pareto-dominated!), DWL=1.68
  const auto r = analyze_spence_signaling({});
  assert(r.certified);
  assert(std::abs(r.e_min_riley - 24.0) < 1e-12);
  assert(std::abs(r.e_max_sep - 60.0) < 1e-12);
  assert(std::abs(r.sep_interval_width - 36.0) < 1e-12);
  assert(std::abs(r.u_H_riley - 7.6) < 1e-12);
  assert(std::abs(r.w_pool - 8.2) < 1e-12);
  assert(std::abs(r.pareto_threshold_lam - 0.6) < 1e-12);
  assert(std::abs(r.high_type_pool_gain - 0.6) < 1e-12);
  assert(std::abs(r.signaling_dwl - 1.68) < 1e-12);
  assert(r.pareto_factor_err < 1e-12);
  assert(r.low_ic_binding_err < 1e-12);
  assert(r.pooling_pareto_dominates);
  assert(r.cho_kreps_breaks_pooling);

  // Below threshold lambda=0.4 < 0.6: High type prefers Riley separation over pooling!
  const auto lo = analyze_spence_signaling({10.0, 4.0, 0.4});
  assert(lo.certified);
  assert(!lo.pooling_pareto_dominates);
  assert(lo.high_type_pool_gain < -1.0);
  return 0;
}
