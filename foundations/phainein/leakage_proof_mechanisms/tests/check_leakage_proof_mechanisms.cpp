#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/leakage_proof_mechanisms.hpp>

int main() {
  const auto rep = phainein::leakage_proof_mechanisms::audit_leakage_proof_mechanisms(0.60, 0.50);
  assert(std::abs(rep.vickrey_revenue - 1.0 / 3.0) < 1e-14);
  assert(std::abs(rep.fpa_revenue - 1.4 / 6.0) < 1e-14);
  assert(std::abs(rep.myerson_lp_revenue - 5.0 / 12.0) < 1e-14);
  assert(std::abs(rep.leakage_revenue_loss_fpa - 0.10) < 1e-14);
  assert(std::abs(rep.reserve_lift_over_vickrey - 1.0 / 12.0) < 1e-14);
  assert(rep.vickrey_leakage_invariant);
  assert(rep.myerson_dominates_fpa);
  return 0;
}
