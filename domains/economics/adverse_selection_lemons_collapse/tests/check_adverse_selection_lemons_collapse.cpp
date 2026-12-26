#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/adverse_selection_lemons_collapse.hpp>

int main() {
  using namespace economics::adverse_selection_lemons_collapse;
  const auto rep = analyze_lemons_collapse({});
  assert(rep.lemons_certified);
  assert(std::abs(rep.market_volume_pct - 50.0) < 1e-12);
  assert(std::abs(rep.welfare_retained_pct - (100.0 / 3.0)) < 1e-11);
  assert(rep.deadweight_loss > 0.15);
  return 0;
}
