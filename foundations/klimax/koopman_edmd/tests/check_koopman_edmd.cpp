#include <klimax/koopman_edmd.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace klimax::koopman_edmd;

int main() {
  const auto kp = audit_koopman_edmd(0.85, 0.60, 25);
  assert(kp.exact_closure_verified);
  assert(kp.matrix_recovery_error < 1e-12);
  assert(kp.multi_step_prediction_err < 1e-12);

  const auto pf = audit_perron_frobenius_basins(0.05, 0.35);
  assert(std::abs(pf.lambda_2_metastable - 0.90) < 1e-14);
  assert(std::abs(pf.basin_coherence_rho - 0.95) < 1e-14);
  assert(pf.power_iter_residual < 1e-14);
  assert(std::abs(pf.implied_timescale_tau - (-1.0 / std::log(0.90))) < 1e-12);
  return 0;
}
