#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/ausubel_clinching_budget_auctions.hpp>

int main() {
  const auto r = economics::ausubel_clinching_budget_auctions::audit_budget_auction(10.0, 4.0, 6.0, 8.0);
  assert(r.budget_auction_certified && std::abs(r.clincher.alloc_x1 - (2.0 / 3.0)) < 1e-14);
  return 0;
}
