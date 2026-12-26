#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/tour_scaling_heaps_zipf.hpp>

int main() {
  const auto rep = ploke::tour_scaling_heaps_zipf::audit_tour_scaling_heaps(1.25, 0.30, 0.30);
  assert(std::abs(rep.heaps_gamma - 0.80) < 1e-14);
  assert(rep.zipf_heaps_product_err < 1e-14);
  assert(rep.sublinear_ratio_n20 > 0.20 && rep.sublinear_ratio_n20 < 0.85);
  // 0.4*0.8 + 0.3*0.5 + 0.3*0.2 = 0.32 + 0.15 + 0.06 = 0.53; gain = 0.80 - 0.53 = 0.27
  assert(std::abs(rep.experienced_segregation - 0.53) < 1e-14);
  assert(std::abs(rep.distal_mixing_gain - 0.27) < 1e-14);
  assert(rep.mixing_identity_err < 1e-14);
  assert(rep.tour_scaling_certified);
  return 0;
}
