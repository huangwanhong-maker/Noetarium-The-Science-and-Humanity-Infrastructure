#include <cstdlib>
#include <iostream>

#include "economics/martingale_pricing_ftap.hpp"

int main() {
  const auto rep = economics::martingale_pricing_ftap::audit_asset_pricing_ftap(1.05, 1.25, 0.85, 1.00);
  if (!rep.asset_pricing_certified) {
    std::cerr << "FAIL: martingale_pricing_ftap\n";
    return 1;
  }
  std::cout << "check_martingale_pricing_ftap passed.\n";
  return 0;
}

