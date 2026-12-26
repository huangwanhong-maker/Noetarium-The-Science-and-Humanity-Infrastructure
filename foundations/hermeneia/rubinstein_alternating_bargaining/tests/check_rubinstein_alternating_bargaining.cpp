#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/rubinstein_alternating_bargaining.hpp>

int main() {
  using namespace hermeneia::rubinstein_alternating_bargaining;
  // Default: S=10, d1=0.8, d2=0.6 -> 1 - d1*d2 = 0.52
  // spe_x1 = 10 * 0.4 / 0.52 = 100/13, spe_x2 = 10 * 0.12 / 0.52 = 30/13
  const auto r = analyze_rubinstein_bargaining({});
  assert(r.certified);
  assert(std::abs(r.spe_x1 - 100.0 / 13.0) < 1e-12);
  assert(std::abs(r.spe_x2 - 30.0 / 13.0) < 1e-12);
  assert(std::abs(r.odd_y1 - 80.0 / 13.0) < 1e-12);
  assert(std::abs(r.odd_y2 - 50.0 / 13.0) < 1e-12);
  assert(r.efficiency_err < 1e-12);
  assert(r.p1_indiff_err < 1e-12);
  assert(r.p2_indiff_err < 1e-12);
  assert(r.finite_conv_err < 1e-5);

  // Symmetric patience d1=d2=0.8 -> x1 = S/(1+0.8) = 50/9, x2 = 40/9, BRW Nash = 5.0
  const auto sym = analyze_rubinstein_bargaining({10.0, 0.8, 0.8});
  assert(sym.certified);
  assert(std::abs(sym.spe_x1 - 50.0 / 9.0) < 1e-12);
  assert(std::abs(sym.spe_x2 - 40.0 / 9.0) < 1e-12);
  assert(std::abs(sym.brw_nash_x1 - 5.0) < 1e-12);
  return 0;
}
