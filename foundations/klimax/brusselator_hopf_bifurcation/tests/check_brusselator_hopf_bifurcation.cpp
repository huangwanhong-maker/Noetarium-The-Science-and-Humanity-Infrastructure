#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/brusselator_hopf_bifurcation.hpp>

int main() {
  using namespace klimax::brusselator_hopf_bifurcation;
  // Supercritical limit cycle: a=1, b=2.5 > bc=2.0 -> tr=0.5, det=1, sustained cycle!
  const auto lc = analyze_brusselator_hopf({1.0, 2.5});
  assert(lc.certified);
  assert(std::abs(lc.hopf_threshold_bc - 2.0) < 1e-14);
  assert(std::abs(lc.jac_trace - 0.5) < 1e-14);
  assert(std::abs(lc.jac_det - 1.0) < 1e-14);
  assert(lc.in_limit_cycle_regime);
  assert(lc.limit_cycle_amp_x > 1.0);

  // Subcritical damped spiral: a=1, b=1.4 < bc=2.0 -> tr=-0.6, decays cleanly!
  const auto damp = analyze_brusselator_hopf({1.0, 1.4});
  assert(damp.certified);
  assert(!damp.in_limit_cycle_regime);
  assert(damp.limit_cycle_amp_x < 0.02);
  return 0;
}
