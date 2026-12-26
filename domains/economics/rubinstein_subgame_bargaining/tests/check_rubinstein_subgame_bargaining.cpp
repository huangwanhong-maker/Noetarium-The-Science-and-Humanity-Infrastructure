#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/rubinstein_subgame_bargaining.hpp>

int main() {
  using namespace economics::rubinstein_subgame_bargaining;
  const auto rep = analyze_wage_bargaining({});
  assert(rep.bargaining_certified);
  assert(std::abs(rep.firm_share_frac - 10.0 / 13.0) < 1e-12);
  assert(std::abs(rep.worker_share_frac - 3.0 / 13.0) < 1e-12);
  assert(std::abs(rep.patience_premium_ratio - 10.0 / 3.0) < 1e-12);
  return 0;
}
