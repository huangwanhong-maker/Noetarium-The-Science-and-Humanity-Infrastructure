#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/bilateral_trade_impossibility.hpp>

int main() {
  const auto r = economics::bilateral_trade_impossibility::audit_bilateral_trade(1.0, 0.25);
  assert(r.bilateral_impossibility_certified && r.trade.active_budget_feasible);
  return 0;
}
