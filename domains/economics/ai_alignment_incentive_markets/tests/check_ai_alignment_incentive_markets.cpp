#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/ai_alignment_incentive_markets.hpp>

int main() {
  const auto rep = economics::ai_alignment_incentive_markets::audit_alignment_markets(2.0, 3.0, 12.0);
  assert(rep.alignment_market_certified);
  assert(rep.mechanism.max_one_sided_ic_regret < 1e-13);
  return 0;
}
