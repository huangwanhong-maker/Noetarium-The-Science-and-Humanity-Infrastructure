#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/jarzynski_crooks_work_bounds.hpp>

int main() {
  using namespace klimax::jarzynski_crooks_work_bounds;
  // Canonical: lam0=1, lam1=4, tau=2, beta=1, dF=3
  // L = 2*(1 - 1/2) = 1; W_opt = 1/2 = 0.5; W_lin = 45/64 = 0.703125; ratio = 45/32; savings = 13/45!
  const auto r = analyze_jarzynski_length({});
  assert(r.certified);
  assert(std::abs(r.thermo_length_L - 1.0) < 1e-12);
  assert(std::abs(r.w_diss_optimal - 0.5) < 1e-12);
  assert(std::abs(r.w_diss_linear - 45.0 / 64.0) < 1e-12);
  assert(std::abs(r.linear_over_opt_ratio - 45.0 / 32.0) < 1e-12);
  assert(std::abs(r.geodesic_savings_frac - 13.0 / 45.0) < 1e-12);
  assert(std::abs(r.work_variance_opt - 1.0) < 1e-12);
  assert(r.jarzynski_lhs_err < 1e-12);
  assert(r.crooks_symmetry_err < 1e-12);
  assert(r.second_law_viol_prob > 0.1 && r.second_law_viol_prob < 0.4);
  return 0;
}
