#include <cmath>
#include <cstdlib>
#include <iostream>

#include "hermeneia/standing_judgment_poset.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace hermeneia::standing_judgment_poset;

  const StandingVector insider{0.90, 0.85, 0.88, 0.82, false};
  const StandingVector outsider{0.25, 0.30, 0.20, 0.35, true};

  require(dominates_4d(insider, outsider), "insider dominates outsider");
  require(!dominates_4d(outsider, insider), "outsider does not dominate insider");
  require(!dominates_4d(insider, insider), "strict irreflexivity");

  const StandingVector v_x{0.90, 0.20, 0.50, 0.50, false};
  const StandingVector v_y{0.20, 0.90, 0.50, 0.50, false};
  require(!dominates_4d(v_x, v_y), "incomparable x y");
  require(!dominates_4d(v_y, v_x), "incomparable y x");

  const auto aud = audit_epistemic_standing(insider, outsider, 3.5, 0.08, 2, 5, 7);
  require(aud.pareto_dominates_4d, "pareto dominates 4d");
  require(aud.binary_quotient_reverses_pareto, "binary quotient reverses");
  require(aud.type3_criticality_asymmetry, "type3 asymmetry");
  require(aud.type4_horizon_truncation, "type4 truncation");
  require(std::abs(aud.true_horizon_value - 3.5) < 1e-12, "true horizon value");
  require(std::abs(aud.truncated_judge_value - (-2.5)) < 1e-12, "truncated value");
  require(aud.clone_power_invariant_err < 1e-14, "clone power err");
  require(aud.manipulation_firewall_refused, "firewall refused");

  const auto aud_full = audit_epistemic_standing(insider, outsider, 1.0, 0.60, 5, 5, 4);
  require(!aud_full.type3_criticality_asymmetry, "full no type3");
  require(!aud_full.type4_horizon_truncation, "full no type4");

  std::cout << "[PASS] check_standing_judgment_poset (true_v=" << aud.true_horizon_value
            << ", trunc_v=" << aud.truncated_judge_value
            << ", clone_err=" << aud.clone_power_invariant_err << ")\n";
  return 0;
}
