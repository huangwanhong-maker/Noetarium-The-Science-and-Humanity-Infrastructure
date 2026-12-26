#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/cramer_sanov_tail_risk.hpp>

int main() {
  const auto rep = economics::cramer_sanov_tail_risk::audit_cramer_tail_risk(0.25, 0.50, 20);
  assert(rep.tail_risk_certified);
  return 0;
}
