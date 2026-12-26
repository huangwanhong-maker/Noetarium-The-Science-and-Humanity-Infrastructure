#include <cstdlib>
#include <iostream>

#include "urban/hyperbolic_intercity_hierarchy.hpp"

int main() {
  const auto rep = urban::hyperbolic_intercity_hierarchy::audit_intercity_hyperbolic_system(2.4, 0.35);
  if (!rep.intercity_hyperbolic_certified || rep.distortion_reduction_pct <= 0.20) {
    std::cerr << "FAIL: hyperbolic_intercity_hierarchy\n";
    return 1;
  }
  std::cout << "check_hyperbolic_intercity_hierarchy passed.\n";
  return 0;
}
