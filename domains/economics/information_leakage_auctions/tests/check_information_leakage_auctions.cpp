#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/information_leakage_auctions.hpp>

int main() {
  const auto rep = economics::information_leakage_auctions::audit_leakage_auctions(0.60, 0.50);
  assert(rep.leakage_auction_certified);
  assert(rep.leakage.leakage_revenue_loss_fpa > 0.09);
  return 0;
}
