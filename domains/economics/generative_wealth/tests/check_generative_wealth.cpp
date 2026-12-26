#include <calx/verification/check.hpp>
#include <economics/generative_wealth/field_economy.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace economics::generative_wealth;
  calx::verification::Suite s;

  // 1. Coupled Ginzburg-Landau scalar-gauge value field on a 3-region economic triangle.
  phainein::ir::ManifestComplex econ;
  econ.name = "three_region_value_field";
  for (int i = 0; i < 3; ++i) {
    phainein::ir::Occasion o;
    o.id = "R" + std::to_string(i);
    o.time = static_cast<double>(i);
    econ.add_occasion(std::move(o));
  }
  auto add_edge = [&](const std::string& id, std::size_t u, std::size_t v, double ph) {
    phainein::ir::WorldlineEdge e;
    e.id = id;
    e.tail = u;
    e.head = v;
    e.weight = 1.0;
    e.transport_phase = ph;
    econ.add_edge(std::move(e));
  };
  add_edge("e01", 0, 1, 0.3);
  add_edge("e12", 1, 2, 0.5);
  add_edge("e20", 2, 0, 0.4);
  phainein::ir::RelationalFace f0;
  f0.id = "trade_cycle";
  f0.base = 0;
  f0.boundary = {{0, +1}, {1, +1}, {2, +1}};
  f0.coupling_weight = 1.0;
  econ.attach_face(std::move(f0));

  phainein::field::FieldState st;
  st.phi = {{1.0, 0.2}, {0.6, 0.9}, {-0.3, 1.1}};
  st.theta = {0.3, 0.5, 0.4};
  phainein::field::UrbanFieldParams params;
  params.field_dim = 2;
  params.default_r = 1.0;
  params.default_u = 1.0;
  params.beta = 1.2;

  const auto vf = evaluate_value_field_economy(econ, st, params, 60, 0.02);
  s.require("value_field_energy_monotone", vf.energy_monotone_relaxed);
  s.check("value_field_gauge_invariance", vf.gauge_invariance_error, 1e-11);
  s.check("noether_shares_sum_to_1",
          std::fabs(vf.noether_accumulation_share + vf.noether_circulation_share - 1.0), 1e-8);

  // 2. C-O Firewall separates constitutional survival floors from scalar utilitarian maximization.
  const auto co = audit_co_firewall({3.0, 1.5, 1.0}, {20.0, 20.0, 20.0}, 100.0, 10.0);
  s.require("co_firewall_separates", co.firewall_separates_constraint_from_objective);
  s.require("co_zero_floor_violations", co.co_floor_violations == 0);
  s.require("utilitarian_violates_2_floors", co.utilitarian_floor_violations == 2);
  s.check("co_shadow_cost_exact", std::fabs(co.constitutional_shadow_cost - (3.0 * 90.0 - (3.0 * 50.0 + 1.5 * 20.0 + 1.0 * 20.0))), 1e-10);

  // 3. Embedded Verifier Political Economy: captured under fee-share, honest under blind-pool & dual co-audit.
  VerifierPoliticalEconomyParams vp;
  vp.bilateral_fee_share = 0.25;
  vp.client_switching_rent = 100.0;   // temptation = 25
  vp.external_detection_prob = 0.10;
  vp.sanction_penalty = 120.0;        // single expected sanction = 12 < 25 -> captured!
  vp.discrepancy_bounty = 20.0;       // dual expected cost = 0.19*120 + 20 = 42.8 > 25 -> honest!
  const auto ve = audit_embedded_verifier(vp);
  s.require("embedded_verifier_captured", ve.embedded_verifier_captured);
  s.require("blind_pool_honest", ve.blind_pool_honest_dominant);
  s.require("dual_coaudit_honest", ve.dual_coaudit_honest_dominant);

  // 4. Stratified Order-1/2/3 Relational Wealth: defensive collapse vs open triadic creation.
  const auto rw_collapsed = evaluate_stratified_relational_wealth(2.0, 0.3, 0.8, 2.0);
  const auto rw_open = evaluate_stratified_relational_wealth(2.0, 1.8, 0.2, 3.0);
  s.require("rw_defensive_collapse_zero", rw_collapsed.relational_wealth_index == 0.0 &&
                                              rw_collapsed.regime_label == "Order2_Defensive_Collapse");
  s.require("rw_open_positive", rw_open.relational_wealth_index > 0.5 &&
                                    rw_open.regime_label == "Order3_Recouplable_Relational_Wealth");

  return s.done();
}
