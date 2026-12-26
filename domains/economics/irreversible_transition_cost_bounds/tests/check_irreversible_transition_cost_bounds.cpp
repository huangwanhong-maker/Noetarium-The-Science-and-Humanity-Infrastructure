#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/irreversible_transition_cost_bounds.hpp>

int main() {
  using namespace economics::irreversible_transition_cost_bounds;
  const auto rep = analyze_transition_bounds({});
  assert(rep.transition_bounds_certified);
  assert(std::abs(rep.optimal_adjustment_cost - 0.5) < 1e-12);
  assert(std::abs(rep.naive_ramp_adjustment_cost - 45.0 / 64.0) < 1e-12);
  assert(std::abs(rep.percent_cost_saved - (1300.0 / 45.0)) < 1e-10);
  return 0;
}
