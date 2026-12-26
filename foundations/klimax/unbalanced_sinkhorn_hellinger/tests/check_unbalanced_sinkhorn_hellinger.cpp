#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/unbalanced_sinkhorn_hellinger.hpp>

int main() {
  const auto rep = klimax::unbalanced_sinkhorn_hellinger::audit_unbalanced_ot(0.25, 1.00, 1.50);
  assert(std::abs(rep.total_mass_a - 4.0) < 1e-14);
  assert(std::abs(rep.total_mass_b - 6.0) < 1e-14);
  assert(rep.transported_mass > 4.0 && rep.transported_mass < 6.0);
  assert(rep.kkt_marginal_residual < 1e-10);
  assert(rep.duality_gap < 1e-9);
  assert(std::abs(rep.exact_diag_plan - std::pow(36.0, 4.0 / 9.0)) < 1e-13);
  assert(rep.tau_sweep.size() == 9);
  return 0;
}
