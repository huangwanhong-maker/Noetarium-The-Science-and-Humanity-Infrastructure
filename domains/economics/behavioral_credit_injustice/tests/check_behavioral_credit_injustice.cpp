#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>

#include "economics/behavioral_credit_injustice/behavioral_credit_injustice.hpp"

int main() {
  using namespace economics::behavioral_credit_injustice;
  const auto aud = audit_behavioral_credit_injustice(0.80, 0.50, 0.70, 0.50);
  assert(aud.credit_injustice_certified);
  assert(aud.multilateral_clearing.compositional_deadlock_cured);
  assert(aud.taxonomy.escape_t_star_formula == 2);
  std::cout << "[PASS] check_behavioral_credit_injustice (T_star=" << aud.taxonomy.escape_t_star_formula << ")\n";
  return 0;
}
