#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/lagrangian_population_redistribution.hpp>

int main() {
  const auto rep = urban::lagrangian_population_redistribution::audit_lagrangian_redistribution(1.0, 4.0, 4.0, 2.0, 3.0);
  assert(rep.lagrangian_mobility_certified);
  assert(rep.mechanics.critically_damped_regime);
  return 0;
}
