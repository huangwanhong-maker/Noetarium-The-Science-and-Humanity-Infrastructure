#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/urban_transit_sis_threshold.hpp>

int main() {
  const auto r = urban::urban_transit_sis_threshold::audit_transit_sis(9, 0.50);
  assert(r.transit_sis_certified && r.sis.hub_fragility_paradox);
  return 0;
}
