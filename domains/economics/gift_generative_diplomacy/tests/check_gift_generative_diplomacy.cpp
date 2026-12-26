#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "economics/gift_generative_diplomacy/gift_generative_diplomacy.hpp"

int main() {
  using namespace economics::gift_generative_diplomacy;

  const auto aud = audit_gift_generative_diplomacy(0.30, 6.0, 0.55, 5);
  assert(aud.genuine_gift_certified);
  assert(aud.fading.gift_passes_fading_test);
  assert(aud.fading.trojan_fails_fading_test);
  assert(aud.crowding_out.irreversible_crowding_out);
  assert(aud.crowding_out.scaffolding_restores_gift);
  assert(aud.crowding_out.baseline_reciprocity > 0.68);
  assert(aud.crowding_out.unassisted_post_shock_reciprocity < 0.03);
  assert(aud.crowding_out.scaffolded_restored_reciprocity > 0.68);
  assert(aud.governance_standing.clone_power_invariant_err < 1e-14);
  assert(aud.governance_standing.manipulation_firewall_refused);

  std::cout << "[PASS] check_gift_generative_diplomacy (gift_r=" << aud.fading.gift_final_reciprocity
            << ", unassisted=" << aud.crowding_out.unassisted_post_shock_reciprocity
            << ", restored=" << aud.crowding_out.scaffolded_restored_reciprocity << ")\n";
  return 0;
}
