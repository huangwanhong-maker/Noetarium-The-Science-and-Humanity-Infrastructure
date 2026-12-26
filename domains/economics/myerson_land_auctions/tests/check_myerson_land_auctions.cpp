#include <cstdlib>
#include <iostream>

#include "economics/myerson_land_auctions.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const auto rep = economics::myerson_land_auctions::audit_municipal_land_auctions();
  require(rep.auction_design_certified, "land auction design certified");
  require(rep.bulow_klemperer.bulow_klemperer_margin > 0.08, "BK beats Myerson");
  require(rep.bimodal_ironing.ironed_is_monotone, "GCM ironing restores monotonicity");
  std::cout << "check_myerson_land_auctions passed.\n";
  return 0;
}

