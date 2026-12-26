#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <ploke/zigzag_persistence_modules.hpp>

int main() {
  const auto r = ploke::zigzag_persistence_modules::audit_zigzag_persistence(1);
  assert(r.zigzag_certified);
  assert(r.h1_bar_count == 3);
  assert(r.total_h1_length == 4);
  assert(r.max_h1_bar_length == 2);
  assert(r.betti_barcode_err == 0 && r.euler_poincare_err == 0);
  assert(r.beta1[0] == 0 && r.beta1[1] == 1 && r.beta1[2] == 0 && r.beta1[3] == 2 && r.beta1[4] == 1);

  const auto r0 = ploke::zigzag_persistence_modules::audit_zigzag_persistence(0);
  assert(r0.zigzag_certified && r0.h1_bar_count == 2 && r0.total_h1_length == 2);
  return 0;
}
