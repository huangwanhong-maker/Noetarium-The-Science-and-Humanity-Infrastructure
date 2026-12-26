#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/cluster_algebra_positivity.hpp>

int main() {
  const auto r = ploke::cluster_algebra_positivity::audit_cluster_positivity(2.0, 3.0, 2.0, 3.0);
  assert(r.all_cluster_positive && r.totally_positive_lgv);
  assert(r.pentagon_closure_err < 1e-13);
  assert(r.laurent_x4_identity_err < 1e-14);
  assert(std::abs(r.cluster_seq[2] - 2.0) < 1e-14);
  assert(std::abs(r.cluster_seq[3] - 1.0) < 1e-14);
  assert(std::abs(r.cluster_seq[4] - 1.0) < 1e-14);
  assert(std::abs(r.cycle_product - 12.0) < 1e-13);
  assert(std::abs(r.lgv_determinant - 6.0) < 1e-14);
  return 0;
}
