#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/vasicek_yield_curve_spectral.hpp>

int main() {
  using namespace economics::vasicek_yield_curve_spectral;
  const auto rep = analyze_vasicek_curve({});
  assert(rep.vasicek_curve_certified);
  assert(std::abs(rep.convexity_bias_bps - 32.0) < 1e-10);
  assert(rep.term_spread_bps > 100.0);
  assert(rep.bond_duration_B > 1.9);
  return 0;
}
