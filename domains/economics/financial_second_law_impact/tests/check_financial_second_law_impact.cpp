#include <cstdlib>
#include <iostream>

#include "economics/financial_second_law_impact.hpp"

int main() {
  const auto rep = economics::financial_second_law_impact::audit_market_execution_thermo(0.60, 4.0, 0.50);
  if (!rep.execution_thermo_certified || rep.twap_savings_pct <= 0.01) {
    std::cerr << "FAIL: financial_second_law_impact\n";
    return 1;
  }
  std::cout << "check_financial_second_law_impact passed.\n";
  return 0;
}
