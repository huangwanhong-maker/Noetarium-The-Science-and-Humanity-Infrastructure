#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/matrix_multiplicative_weights.hpp>

int main() {
  using namespace phainein::matrix_multiplicative_weights;
  // Default: r=3.0, T=400 -> V* = 3/4 = 0.75, p* = (3/4, 1/4)
  const auto r = analyze_hedge_minimax({});
  assert(r.certified);
  assert(std::abs(r.minimax_value - 0.75) < 1e-12);
  assert(std::abs(r.nash_p0_star - 0.75) < 1e-12);
  assert(r.saddle_err < 1e-12);
  assert(r.regret_bound_holds);
  assert(std::abs(r.gap_regret_slack) < 1e-11);
  assert(r.nash_duality_gap < 0.25);

  // Symmetric Matching Pennies r=1.0 -> V* = 0.5, exact symmetry p0_bar = q0_bar = 0.5!
  const auto sym = analyze_hedge_minimax({1.0, 400});
  assert(sym.certified);
  assert(std::abs(sym.minimax_value - 0.5) < 1e-12);
  assert(sym.nash_duality_gap < 1e-12);
  return 0;
}
