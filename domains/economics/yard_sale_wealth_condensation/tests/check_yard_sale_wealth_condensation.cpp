#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/yard_sale_wealth_condensation.hpp>

int main() {
  const auto rep = economics::yard_sale_wealth_condensation::audit_yard_sale_condensation(0.50, 0.50, 0.25);
  assert(rep.wealth_condensation_certified);
  assert(rep.condensation.condensation_prevented);
  return 0;
}
