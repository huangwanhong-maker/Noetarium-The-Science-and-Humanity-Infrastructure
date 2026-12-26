#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/fenchel_rockafellar_market_clearing.hpp>

int main() {
  const auto rep = economics::fenchel_rockafellar_market_clearing::audit_fenchel_market_clearing(2.0, 4.0, 1.0, 5.0, 1.0);
  assert(rep.market_clearing_certified);
  assert(rep.duality.duality_gap < 1e-13);
  return 0;
}
