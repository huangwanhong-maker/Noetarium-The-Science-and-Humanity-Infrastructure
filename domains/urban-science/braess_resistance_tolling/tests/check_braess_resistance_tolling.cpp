#include <cstdlib>
#include <iostream>

#include "urban/braess_resistance_tolling.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = urban::braess_resistance_tolling::audit_street_braess_tolling();
  require(rep.street_braess_certified && rep.wardrop_braess.braess_paradox_occurs, "street braess certified");
  std::cout << "check_braess_resistance_tolling passed.\n";
  return 0;
}
