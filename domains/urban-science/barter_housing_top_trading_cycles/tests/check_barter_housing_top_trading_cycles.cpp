#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/barter_housing_top_trading_cycles.hpp>

int main() {
  const auto r = urban::barter_housing_top_trading_cycles::audit_barter_housing_ttc(0);
  assert(r.housing_ttc_certified && r.ttc.total_core_allocations == 1);
  return 0;
}
