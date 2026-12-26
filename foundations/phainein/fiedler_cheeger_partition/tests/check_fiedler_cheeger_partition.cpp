#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/fiedler_cheeger_partition.hpp>

int main() {
  const auto r = phainein::fiedler_cheeger_partition::audit_fiedler_cheeger(1.0);
  assert(r.cheeger_sandwich_certified && r.exact_bisection_recovered);
  assert(std::abs(r.cheeger_h_G - (1.0 / 7.0)) < 1e-14);
  assert(std::abs(r.fiedler_lambda2 - ((11.0 - std::sqrt(73.0)) / 12.0)) < 1e-14);
  assert(r.fiedler_eig_residual < 1e-13);
  assert(r.cheeger_lower < r.cheeger_h_G && r.cheeger_h_G < r.cheeger_upper);
  return 0;
}
