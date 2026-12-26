#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "klimax/scaffolding_helix.hpp"

int main() {
  using namespace klimax::scaffolding_helix;

  // 1. Multi-stratum equivalence capture threshold & Sorites baseline-anchored veto
  const auto eq = audit_equivalence_capture(0.85, 0.10, 0.50, 8, 0.04);
  assert(std::abs(eq.capture_threshold - 0.80) < 1e-12);
  assert(eq.equivalence_captured);
  assert(eq.sorites_veto_triggered);
  assert(std::abs(eq.cumulative_d_just - 0.32) < 1e-12);

  // Below threshold (p_dom = 0.60 < 0.80) aggregate divergence exceeds epsilon -> NOT captured
  const auto eq_open = audit_equivalence_capture(0.60, 0.10, 0.50, 2, 0.04);
  assert(!eq_open.equivalence_captured);
  assert(!eq_open.sorites_veto_triggered);

  // 2. Hill-2 relational-poverty participation paradox & exact scaffolding threshold
  const auto hill = analyze_hill2_scaffolding(1.0, 0.50, 0.60);
  assert(hill.exact_s_crit > 0.01 && hill.exact_s_crit < 0.05);
  assert(hill.participation_unlocked);
  assert(hill.sub_scaff_final_x < 0.15);
  assert(hill.super_scaff_final_x > 1.40);
  assert(hill.s_sweep.size() == 17 && hill.final_x_sweep.size() == 17);

  // 3. Huang's Operational Fading Test (g -> 0) separating Genuine Gift vs Trojan-Horse
  const auto fade = run_huang_fading_test(0.30, 6.0, 18.0);
  assert(fade.gift_passes_fading_test);
  assert(fade.trojan_fails_fading_test);
  assert(fade.gift_final_reciprocity > 0.65);
  assert(fade.trojan_final_reciprocity < 0.01);
  assert(fade.time_grid.size() > 10);

  std::cout << "[PASS] check_scaffolding_helix (s_crit=" << hill.exact_s_crit
            << ", gift_r=" << fade.gift_final_reciprocity
            << ", trojan_r=" << fade.trojan_final_reciprocity << ")\n";
  return 0;
}
