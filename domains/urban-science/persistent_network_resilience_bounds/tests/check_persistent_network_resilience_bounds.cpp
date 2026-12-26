#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/persistent_network_resilience_bounds.hpp>

int main() {
  const auto rep = urban::persistent_network_resilience_bounds::audit_persistent_resilience(0.60);
  assert(rep.resilience_stability_certified);
  assert(rep.stability.tight_bound_attained);
  return 0;
}
