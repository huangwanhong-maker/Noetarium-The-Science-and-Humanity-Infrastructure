#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/cotranscriptional_dual_field.hpp>

int main() {
  const auto rep = ploke::cotranscriptional_dual_field::audit_cotranscriptional_dual_field(2.0, 4.0, 3.0);
  assert(std::abs(rep.q_low_drive - 137.0 / 225.0) < 1e-13);
  assert(std::abs(rep.q_high_drive - 164.0 / 429.0) < 1e-13);
  assert(rep.delta_q_repress < 0.0);
  assert(rep.delta_q_rescue > 0.0);
  assert(rep.sign_reversal_certified);
  assert(std::abs(rep.plaquette_affinity - 3.0 * std::log(3.0)) < 1e-13);
  assert(std::abs(rep.hodge_grad_energy - 6.0) < 1e-13);
  assert(std::abs(rep.hodge_curl_energy - 12.0) < 1e-13);
  assert(rep.hodge_parseval_err < 1e-13);
  assert(rep.tur_product > 2.0);
  assert(std::abs(rep.braid_commutator_frobenius_sq - 2.0) < 1e-14);
  assert(std::abs(rep.soft_clip_erasure_bits - 1.0) < 1e-14);
  return 0;
}
