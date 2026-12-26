#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/proximal_distal_segregation_tours.hpp>

int main() {
  const auto rep = urban::proximal_distal_segregation_tours::audit_segregation_tours(1.25, 0.30, 0.30);
  assert(rep.segregation_tours_certified);
  assert(rep.tours.distal_mixing_gain > 0.25);
  return 0;
}
