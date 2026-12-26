#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/temporal_vs_cross_sectional_scaling.hpp>

int main() {
  const auto rep = urban::temporal_vs_cross_sectional_scaling::audit_temporal_scaling(0.95, 0.20, 0.25);
  assert(rep.temporal_scaling_certified);
  assert(rep.scaling.spurious_superlinear_paradox);
  return 0;
}
