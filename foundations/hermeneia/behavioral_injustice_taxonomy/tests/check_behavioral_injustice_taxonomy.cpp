#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "hermeneia/behavioral_injustice_taxonomy.hpp"

int main() {
  using namespace hermeneia::behavioral_injustice_taxonomy;

  const auto aud = audit_behavioral_injustice_taxonomy(0.80, 0.50, 0.70, 0.50);
  assert(aud.all_taxonomy_theorems_verified);
  assert(aud.count_blindness_verified);
  assert(aud.differing_dq_qd_states == 2);
  assert(aud.terminal_norm_equal_stigma_divergent);
  assert(std::abs(aud.linear_gap_limit - 0.20) < 1e-12);
  assert(aud.endogenous_lockin_trapped);
  assert(aud.escape_t_star_formula == 2);
  assert(aud.escape_first_hit_sim == 2);
  assert(aud.conjunctive_separability_verified);
  assert(aud.scm_interventional_divergence);

  std::cout << "[PASS] check_behavioral_injustice_taxonomy (dq_qd_diff=" << aud.differing_dq_qd_states
            << ", T_star=" << aud.escape_t_star_formula << ", trap_r24=" << aud.trap_r24 << ")\n";
  return 0;
}
