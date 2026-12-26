#include <cstdlib>
#include <iostream>

#include "economics/matching_lattice_markets.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = economics::matching_lattice_markets::audit_matching_clearinghouse();
  require(rep.matching_market_certified, "matching market certified");
  std::cout << "check_matching_lattice_markets passed.\n";
  return 0;
}

