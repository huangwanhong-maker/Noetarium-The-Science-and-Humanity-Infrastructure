#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "urban/generative_wealth_design/generative_wealth_design.hpp"

int main() {
  using namespace urban::generative_wealth_design;

  const auto aud = audit_urban_generative_wealth(0.85, 0.10, 0.50, 0.25);
  assert(aud.urban_design_verified);
  assert(aud.equivalence_capture.equivalence_captured);
  assert(aud.equivalence_capture.sorites_veto_triggered);
  assert(aud.participation_scaffolding.participation_unlocked);
  assert(aud.protected_reserves.land_conserved);
  assert(aud.protected_reserves.exclusion_prevented);
  assert(aud.protected_reserves.unprotected_final_minority_share < 0.03);
  assert(aud.protected_reserves.protected_final_minority_share >= 0.25 - 1e-12);
  assert(aud.cadaster_crt.bijection_exact);

  std::cout << "[PASS] check_generative_wealth_design (unprot="
            << aud.protected_reserves.unprotected_final_minority_share
            << ", prot=" << aud.protected_reserves.protected_final_minority_share
            << ", s_crit=" << aud.participation_scaffolding.exact_s_crit << ")\n";
  return 0;
}
