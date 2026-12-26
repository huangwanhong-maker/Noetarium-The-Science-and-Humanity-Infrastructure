#include <cstdlib>
#include <iostream>

#include "urban/tokyo_hodge_mobility_landscapes.hpp"

int main() {
  const auto rep = urban::tokyo_hodge_mobility_landscapes::audit_tokyo_mobility_landscape(4.0, 1.2, 1.5);
  if (!rep.mobility_landscape_certified) {
    std::cerr << "FAIL: tokyo_hodge_mobility_landscapes\n";
    return 1;
  }
  std::cout << "check_tokyo_hodge_mobility_landscapes passed.\n";
  return 0;
}
