#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/pulsed_adaptive_infrastructure.hpp>

int main() {
  const auto rep = urban::pulsed_adaptive_infrastructure::audit_pulsed_infrastructure(0.85, 0.30, 12.0);
  assert(rep.relay_infrastructure_certified);
  assert(rep.adaptive_efficiency_index > 0.99);
  assert(rep.relay.bond_corridor_valid);
  return 0;
}
