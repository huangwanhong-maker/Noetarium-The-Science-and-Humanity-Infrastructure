#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/goodwin_growth_cycle_invariant.hpp>

int main() {
  using namespace economics::goodwin_growth_cycle_invariant;
  const auto rep = analyze_goodwin_cycle({});
  assert(rep.goodwin_cycle_certified);
  assert(std::abs(rep.long_run_employment - 1.0) < 1e-14);
  assert(std::abs(rep.long_run_wage_share - 1.0) < 1e-14);
  assert(rep.cycle_energy_invariant > 0.05);
  return 0;
}
