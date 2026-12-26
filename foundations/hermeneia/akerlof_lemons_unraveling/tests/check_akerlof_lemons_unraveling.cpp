#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/akerlof_lemons_unraveling.hpp>

int main() {
  using namespace hermeneia::akerlof_lemons_unraveling;
  // Default: alpha=1.5, q0=0.2 -> p* = (1.5*0.2)/(2 - 1.5) = 0.6, traded = (0.6-0.2)/0.8 = 0.5!
  // efficiency = (0.36 - 0.04)/(1 - 0.04) = 0.32/0.96 = 1/3!
  const auto r = analyze_lemons_market({});
  assert(r.certified);
  assert(std::abs(r.eq_cutoff_p - 0.6) < 1e-12);
  assert(std::abs(r.traded_fraction - 0.5) < 1e-12);
  assert(std::abs(r.welfare_efficiency - (1.0 / 3.0)) < 1e-12);
  assert(std::abs(r.full_trade_alpha_c - (5.0 / 3.0)) < 1e-12);
  assert(r.fixed_point_err < 1e-12);

  // Classic zero-floor Akerlof collapse (q0=0, alpha=1.8 < 2): 100% unraveling!
  const auto col = analyze_lemons_market({1.8, 0.0});
  assert(col.certified && col.complete_collapse);
  assert(std::abs(col.traded_fraction) < 1e-12);

  // Above full-trade threshold (q0=0, alpha=2.1 > 2): 100% trade!
  const auto full = analyze_lemons_market({2.1, 0.0});
  assert(full.certified && full.full_trade_achieved);
  return 0;
}
