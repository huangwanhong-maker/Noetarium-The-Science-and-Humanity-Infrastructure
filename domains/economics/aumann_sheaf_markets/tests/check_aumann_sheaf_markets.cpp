#include <economics/aumann_sheaf_markets/aumann_sheaf_koopman.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace economics::aumann_sheaf_markets;

int main() {
  const auto res = audit_aumann_sheaf_markets(0.20, 0.15, -1.0, 0.85, 0.60);
  assert(res.no_trade_agreement_holds);
  assert(res.common_prior_disagreement < 1e-14);
  assert(std::abs(res.hetero_speculative_gap - 0.30) < 1e-14);
  assert(res.flat_dim_H0 == 1 && res.flat_dim_H1 == 1);
  assert(res.twisted_dim_H0 == 0 && res.twisted_dim_H1 == 0);
  assert(res.euler_poincare_residual == 0);
  assert(std::abs(res.twisted_frustration_energy - 1.0) < 1e-12);
  assert(res.koopman_exact_closure);
  return 0;
}
