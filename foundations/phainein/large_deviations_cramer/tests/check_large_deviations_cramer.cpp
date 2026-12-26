#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/large_deviations_cramer.hpp>

int main() {
  const auto rep = phainein::large_deviations_cramer::audit_cramer_sanov(0.25, 0.50, 20);
  assert(std::abs(rep.optimal_tilt_theta - std::log(3.0)) < 1e-14);
  assert(std::abs(rep.cramer_rate_I - 0.5 * std::log(4.0 / 3.0)) < 1e-14);
  assert(rep.cramer_sanov_err < 1e-14);
  assert(std::abs(rep.pinsker_lower_bound - 0.125) < 1e-14);
  assert(rep.pinsker_holds);
  assert(rep.chernoff_bound_holds);
  assert(rep.exact_binomial_tail > 0.0 && rep.exact_binomial_tail < rep.chernoff_upper_bound);
  return 0;
}
