#include <calx/verification/check.hpp>
#include <economics/power_mediation/mediation_care.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace economics::power_mediation;
  calx::verification::Suite s;

  // 1. Power Partial Order vs cyclic capture + mediation chokepoint.
  const auto poset = audit_power_mediation(4, {{0, 1}, {1, 2}, {1, 3}}, {10.0, 8.0, 2.0, 1.0}, {10.0, 10.0, 10.0, 10.0});
  s.require("dag_is_valid_poset", poset.is_valid_strict_poset);
  s.require("node_1_is_mediation_chokepoint", poset.primary_chokepoint == 1 && poset.mediation_degree[1] == 2);
  s.check("max_exit_asymmetry_0_9", std::fabs(poset.max_leverage_asymmetry - 0.9), 1e-12);

  const auto cyc = audit_power_mediation(3, {{0, 1}, {1, 2}, {2, 0}}, {5.0, 5.0, 5.0}, {10.0, 10.0, 10.0});
  s.require("cycle_violates_partial_order", !cyc.is_valid_strict_poset);

  // 2. Unweighed Care-Labor accounting bias & hidden continuity-floor breach.
  const auto care = audit_care_labor_economy(150.0, 100.0, 50.0, 1.0, 18.0, 25.0);
  s.check("care_omission_inflation_1_5", std::fabs(care.omission_inflation_factor - 1.5), 1e-12);
  s.require("hidden_care_floor_breach_detected", care.hidden_care_floor_breach);

  // 3. Circulatory value preservation vs scalar proxy peripheral collapse.
  const auto al = audit_circulatory_vs_scalar_alignment(10.0, 0.25, 0.12, 2.0, 25);
  s.require("scalar_proxy_collapses_periphery", al.scalar_causes_peripheral_collapse);
  s.require("circulatory_value_preserves_all_nodes", al.circulatory_preserves_all_nodes);

  return s.done();
}
