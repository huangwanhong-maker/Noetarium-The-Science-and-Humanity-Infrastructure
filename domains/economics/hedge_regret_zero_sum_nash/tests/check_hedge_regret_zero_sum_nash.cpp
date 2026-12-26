#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/hedge_regret_zero_sum_nash.hpp>

int main() {
  using namespace economics::hedge_regret_zero_sum_nash;
  const auto rep = analyze_hedge_nash({});
  assert(rep.hedge_nash_certified);
  assert(std::abs(rep.exact_minimax_value - 0.75) < 1e-12);
  assert(rep.empirical_duality_gap < 0.25);
  assert(rep.nash_distance_l1 < 0.2);
  return 0;
}
