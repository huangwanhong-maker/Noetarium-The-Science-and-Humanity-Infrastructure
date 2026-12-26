#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "urban/yamabe_accessibility_routing/yamabe_accessibility_routing.hpp"

int main() {
  using namespace urban::yamabe_accessibility_routing;
  const auto aud = audit_yamabe_accessibility_routing(2.5, 3.0, 0.65, 0.25);
  assert(aud.yamabe_routing_certified);
  assert(aud.yamabe_equalization.converged_uniform_curvature);
  assert(aud.yamabe_equalization.final_fiedler_gap > aud.yamabe_equalization.initial_fiedler_gap);
  assert(aud.street_bochner.bochner_vanishing_verified);
  assert(aud.adaptive_routing_dynamics.ogda_last_iterate_converges);
  std::cout << "[PASS] check_yamabe_accessibility_routing (fiedler="
            << aud.yamabe_equalization.initial_fiedler_gap << "->"
            << aud.yamabe_equalization.final_fiedler_gap << ")\n";
  return 0;
}
