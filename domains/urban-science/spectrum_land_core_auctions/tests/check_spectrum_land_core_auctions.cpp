#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/spectrum_land_core_auctions.hpp>

int main() {
  const auto rep = urban::spectrum_land_core_auctions::audit_land_core_auctions(6.0, 10.0);
  assert(rep.land_core_certified);
  assert(!rep.core_auction.vcg_in_core);
  return 0;
}
