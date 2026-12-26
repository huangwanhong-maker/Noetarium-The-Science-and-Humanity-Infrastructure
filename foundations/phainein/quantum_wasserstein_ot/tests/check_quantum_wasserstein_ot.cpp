#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/quantum_wasserstein_ot.hpp>

int main() {
  const auto r = phainein::quantum_wasserstein_ot::audit_quantum_ot(0.60, 0.80);
  assert(r.fvg_sandwich_certified);
  assert(std::abs(r.trace_distance_T - 0.50) < 1e-14);
  assert(std::abs(r.uhlmann_fidelity_F - 0.74) < 1e-14);
  assert(std::abs(r.commutator_frobenius - (0.48 / std::sqrt(2.0))) < 1e-14);
  assert(r.fvg_lower_bound < r.trace_distance_T && r.trace_distance_T < r.fvg_upper_bound);
  return 0;
}
