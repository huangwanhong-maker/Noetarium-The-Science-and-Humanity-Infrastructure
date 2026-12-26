#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "urban/pivotal_public_park_mechanism.hpp"

int main() {
  urban::pivotal_public_park_mechanism::PublicParkParams p{};
  const auto rep = urban::pivotal_public_park_mechanism::analyze_public_park(p);
  assert(rep.park_mechanism_certified);
  assert(std::abs(rep.social_surplus - 10.0) < 1e-12);
  assert(std::abs(rep.clarke_tax_burn - 10.0) < 1e-12);
  assert(rep.clarke.dsic_verified);
  return 0;
}
