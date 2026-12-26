#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/spectral_transit_sparsification.hpp>

int main() {
  const auto r = urban::spectral_transit_sparsification::audit_transit_sparsifier(0.25);
  assert(r.transit_sparsifier_certified);
  assert(std::abs(r.sparsifier.loewner_epsilon - 0.25) < 1e-14);
  return 0;
}
