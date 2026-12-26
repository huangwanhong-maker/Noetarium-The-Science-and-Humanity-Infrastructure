#include <cstdlib>
#include <iostream>

#include "urban/multidimensional_zoning_mechanisms.hpp"

int main() {
  const auto rep = urban::multidimensional_zoning_mechanisms::audit_urban_zoning_mechanism(0.75);
  if (!rep.zoning_mechanism_certified) {
    std::cerr << "FAIL: multidimensional_zoning_mechanisms\n";
    return 1;
  }
  std::cout << "check_multidimensional_zoning_mechanisms passed.\n";
  return 0;
}
