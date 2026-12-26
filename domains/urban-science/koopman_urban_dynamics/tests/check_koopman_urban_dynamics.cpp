#include <urban/koopman_urban_dynamics/urban_koopman_quantum.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace urban::koopman_urban_dynamics;

int main() {
  const auto res = audit_urban_koopman_quantum(0.05, 0.35, 0.85, 0.60);
  assert(std::abs(res.metastable_lambda_2 - 0.90) < 1e-14);
  assert(std::abs(res.basin_coherence_rho - 0.95) < 1e-14);
  assert(res.pf_eigen_residual < 1e-14);
  assert(res.koopman_exact);
  assert(res.ctqw_unitarity_err < 1e-13);
  assert(std::abs(res.ctqw_revival_fidelity - 1.0) < 1e-12);
  assert(std::abs(res.ctqw_max_target_prob - 0.25) < 1e-12);
  return 0;
}
