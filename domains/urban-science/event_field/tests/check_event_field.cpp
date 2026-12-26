#include <calx/verification/check.hpp>
#include <urban/event_field/urban_event_field.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace urban::event_field;
  calx::verification::Suite s;

  // 1. Coupled Scalar-Gauge Urban Field Governance + Section 3.6 Anti-Manipulation Firewall.
  phainein::ir::ManifestComplex dist;
  dist.name = "civic_plaza_governance";
  for (int i = 0; i < 3; ++i) {
    phainein::ir::Occasion o;
    o.id = "N" + std::to_string(i);
    o.time = static_cast<double>(i);
    dist.add_occasion(std::move(o));
  }
  auto add_e = [&](const std::string& id, std::size_t u, std::size_t v, double ph) {
    phainein::ir::WorldlineEdge e;
    e.id = id;
    e.tail = u;
    e.head = v;
    e.weight = 1.0;
    e.transport_phase = ph;
    dist.add_edge(std::move(e));
  };
  add_e("s01", 0, 1, 0.25);
  add_e("s12", 1, 2, 0.35);
  add_e("s20", 2, 0, 0.40);
  phainein::ir::RelationalFace blk;
  blk.id = "plaza";
  blk.base = 0;
  blk.boundary = {{0, +1}, {1, +1}, {2, +1}};
  blk.coupling_weight = 1.0;
  dist.attach_face(std::move(blk));

  phainein::field::FieldState st;
  st.phi = {{1.0, 0.0}, {0.7, 0.7}, {0.0, 1.0}};
  st.theta = {0.25, 0.35, 0.40};
  phainein::field::UrbanFieldParams fp;
  fp.field_dim = 2;

  const std::vector<phainein::field::ValueAttractorSpec> attractors = {
      {"heritage", "Heritage Commons", 0.55, 0.8, {1.0, 0.0}},
      {"nightlife", "Evening Civic Economy", 0.45, 0.7, {0.0, 1.0}},
  };
  const std::vector<phainein::field::PolicyOptionProfile> options = {
      {"bridging_plaza", "Shared Civic Plaza", {0.8, 0.8},
       {phainein::ir::Standing::Clear, phainein::ir::Standing::Arguable}, 0.9, false},
      {"manipulative_rebrand", "Value-Shift Rebrand", {0.9, 0.9},
       {phainein::ir::Standing::Clear, phainein::ir::Standing::Clear}, 0.9, true},
  };
  const auto gov = evaluate_urban_field_governance(dist, st, fp, attractors, options);
  s.check("urban_gov_gauge_invariance", gov.gauge_invariance_error, 1e-11);
  s.require("urban_gov_refuses_value_manipulation", gov.refused_manipulations == 1);
  s.require("urban_gov_admits_bridging_option", gov.pareto_undominated_count == 1);

  // 2. Cyclic Floquet Urban Monodromy: non-commuting morning/evening generators yield Magnus curvature!
  const ploke::sheaf_gauge::DenseMat Q_morning = {{-0.6, 0.6}, {0.1, -0.1}};
  const ploke::sheaf_gauge::DenseMat Q_evening = {{-0.1, 0.1}, {0.7, -0.7}};
  const auto flq = audit_cyclic_urban_dynamics({Q_morning, Q_evening}, {1.0, 1.0});
  s.require("floquet_magnus_curvature_nonzero", flq.magnus_order_curvature > 0.02);
  s.require("floquet_diurnal_chirality_nonzero", flq.cycle_chirality_asymmetry > 0.05);

  // 3. Multicultural street braid mixing: pseudo-Anosov {+1, -2} strictly outperforms trivial {+1, +1}!
  const std::vector<double> segregated = {1.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0};
  const auto mix_pa = audit_multicultural_braid_mixing({1, -2}, segregated, 0.12, 6);
  const auto mix_triv = audit_multicultural_braid_mixing({1, 1}, segregated, 0.12, 6);
  s.require("pseudo_anosov_chaotic_mixing", mix_pa.pseudo_anosov_chaotic_mixing);
  s.require("trivial_braid_not_chaotic", !mix_triv.pseudo_anosov_chaotic_mixing);
  s.require("pseudo_anosov_higher_mixing_efficiency",
            mix_pa.physical_mixing_efficiency > mix_triv.physical_mixing_efficiency + 0.05);

  return s.done();
}
