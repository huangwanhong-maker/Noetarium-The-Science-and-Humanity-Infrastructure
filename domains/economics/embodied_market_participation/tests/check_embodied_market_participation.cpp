#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/embodied_market_participation.hpp>

int main() {
  const auto rep = economics::embodied_market_participation::audit_embodied_markets(80, 0.08, 0.25);
  assert(rep.embodied_markets_certified);
  assert(rep.participation.frontier_escape_ratio > 3.5);
  return 0;
}
