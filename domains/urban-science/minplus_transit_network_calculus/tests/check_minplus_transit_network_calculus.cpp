#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/minplus_transit_network_calculus.hpp>

int main() {
  const auto r = urban::minplus_transit_network_calculus::audit_minplus_transit(6.0, 2.0, 4.0, 1.0, 3.0, 2.0);
  assert(r.transit_minplus_certified && std::abs(r.minplus.pboo_delay - 5.0) < 1e-14);
  return 0;
}
