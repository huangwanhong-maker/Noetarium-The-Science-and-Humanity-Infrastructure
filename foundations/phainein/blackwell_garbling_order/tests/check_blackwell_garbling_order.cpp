#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/blackwell_garbling_order.hpp>

int main() {
  using namespace phainein::blackwell_garbling_order;
  // Default: p=0.10, eps=0.20 => q = 0.10 + 0.20*0.80 = 0.26, det(P)=0.8, det(Q)=0.48, V_loss = 0.16!
  const auto r = analyze_blackwell_order({});
  assert(r.certified);
  assert(std::abs(r.garbled_error_q - 0.26) < 1e-14);
  assert(std::abs(r.det_zonoid_P - 0.80) < 1e-14);
  assert(std::abs(r.det_zonoid_Q - 0.48) < 1e-14);
  assert(std::abs(r.value_loss_garbling - 0.16) < 1e-14);
  assert(r.factorization_err < 1e-14);
  assert(r.mi_bits_P > r.mi_bits_Q);
  assert(r.blackwell_dominates);
  return 0;
}
