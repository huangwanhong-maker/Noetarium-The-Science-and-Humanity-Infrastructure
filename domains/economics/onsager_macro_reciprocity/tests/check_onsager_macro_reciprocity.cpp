#include <cstdlib>
#include <iostream>

#include "economics/onsager_macro_reciprocity.hpp"

int main() {
  const auto rep = economics::onsager_macro_reciprocity::audit_macro_onsager_reciprocity(4.0, 3.0, 1.5, 0.8);
  if (!rep.macro_onsager_certified || rep.entropy_reduction_pct <= 0.15) {
    std::cerr << "FAIL: onsager_macro_reciprocity\n";
    return 1;
  }
  std::cout << "check_onsager_macro_reciprocity passed.\n";
  return 0;
}

