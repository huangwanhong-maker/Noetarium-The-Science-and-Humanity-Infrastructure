// Checks of phainein::compile: compile_evidence_snowflake (NYC inspection vs 311 silent conflict,
// corroborated agreement, and Care-Ethics DeonticFence preservation), compile_foam (exact CW
// isomorphism and Euler characteristic preservation on live syntaxis::foams::Foam),
// compile_perturbation_loop (commuting vs non-commuting operators -> U(1) holonomy),
// translate_epistemic_to_gauge (explicit LossManifest & frustration), and translate_complex_to_chart.

#include <phainein/compile/adapters.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

using namespace phainein::ir;
using namespace phainein::rep;
using namespace phainein::compile;

namespace {

bool contains_substring(const std::vector<std::string>& items, const std::string& needle) {
  for (const auto& s : items) {
    if (s.find(needle) != std::string::npos) return true;
  }
  return false;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. Corroborated NYC-style inspection snowflake with NO conflict/absence -> flat gauge & Clear standing.
  EvidenceEventSpec clean_nyc;
  clean_nyc.event_id = "nyc_bbl_10042_clean";
  clean_nyc.locus = "Manhattan_BBL_10042";
  clean_nyc.time = 2026.0;
  clean_nyc.claim_id = "boiler_hazard_confirmed";
  clean_nyc.sightings.push_back({"HPD_inspection", "HPD_inspector_17", Polarity::Support, EpistemicGrade::A, 0.5, 1.5});
  clean_nyc.sightings.push_back({"DOB_audit", "DOB_auditor_09", Polarity::Support, EpistemicGrade::B, 1.0, 1.2});
  clean_nyc.stabilizations.push_back({"corroboration", "HPD_inspection", "DOB_audit", EpistemicGrade::B, 0.5, true, 1.0});

  const auto clean_out = compile_evidence_snowflake(clean_nyc);
  const auto clean_diag = clean_out.complex.diagnose();
  const auto clean_gauge = GaugeFieldRep(GaugeGroupKind::Z2).evaluate(clean_out.complex);
  const auto clean_epi = EpistemicLatticeRep{}.evaluate(clean_out.complex);

  s.require("corroborated NYC snowflake compiles to valid CW complex with 0 unstabilized couplings",
            clean_diag.valid && clean_diag.coupling_faces == 2 && clean_diag.stabilization_faces == 1 &&
                clean_diag.unstabilized_coupling_faces.empty());
  s.require("corroborated NYC snowflake is gauge-flat (S=0) with Clear standing, clean deontics, and 2 independent origins",
            std::fabs(clean_gauge.wilson_action) < 1e-12 && clean_gauge.frustrated_face_indices.empty() &&
                clean_epi.standing == Standing::Clear && clean_epi.deontic_clean &&
                clean_epi.independent_origin_count == 2 && clean_epi.shared_origin_clusters.empty() &&
                clean_out.boundary.aggregate_standing == Standing::Clear &&
                !clean_out.boundary.has_silent_gap);

  // 2. NYC-style inspection vs 311 silent conflict -> frustrated gauge loop + SilentGap detected!
  EvidenceEventSpec conflict_nyc = clean_nyc;
  conflict_nyc.event_id = "nyc_bbl_10042_silent_311";
  conflict_nyc.absences.push_back({"NYC_311_portal", 1.0, EpistemicGrade::C, 12.0});
  conflict_nyc.stabilizations.push_back({"channel_cross_check", "HPD_inspection", "NYC_311_portal", EpistemicGrade::B, 1.0, true, 1.0});
  conflict_nyc.readings.push_back({"statutory_hazard", "strict_code", Polarity::Support, Standing::Clear, EpistemicGrade::B, DeonticScope::PublicInfrastructure, 1.0});
  conflict_nyc.readings.push_back({"statutory_hazard", "deferred_notice", Polarity::Conflict, Standing::Arguable, EpistemicGrade::C, DeonticScope::PublicInfrastructure, 1.0});

  const auto conf_out = compile_evidence_snowflake(conflict_nyc);
  const auto conf_diag = conf_out.complex.diagnose();
  const auto conf_gauge = GaugeFieldRep(GaugeGroupKind::Z2).evaluate(conf_out.complex);
  const auto conf_epi = EpistemicLatticeRep{}.evaluate(conf_out.complex);

  s.require("NYC inspection vs 311 silent conflict yields valid complex with frustrated Z2 plaquettes and exact gauge invariance",
            conf_diag.valid && !conf_gauge.frustrated_face_indices.empty() &&
                conf_gauge.wilson_action > 0.0 && conf_gauge.gauge_invariance_error < 1e-10);
  s.require("NYC silent-311 conflict surfaces SilentGap, Arguable standing, worst lag=12, and clean deontics",
            conf_out.boundary.has_silent_gap && !conf_epi.silent_gap_faces.empty() &&
                conf_epi.standing == Standing::Arguable && conf_epi.deontic_clean &&
                std::fabs(conf_epi.max_vintage_lag - 12.0) < 1e-12);

  // 3. DeonticFence preservation when an IntimateIdentity reading enters an EvidenceEventSpec.
  EvidenceEventSpec fenced_spec = clean_nyc;
  fenced_spec.event_id = "deontic_fenced_case";
  fenced_spec.readings.push_back({"private_belief", "surveillance_score", Polarity::Support, Standing::Clear, EpistemicGrade::B, DeonticScope::IntimateIdentity, 1.0});

  const auto fenced_out = compile_evidence_snowflake(fenced_spec);
  bool has_deontic_fence = false;
  for (const auto& f : fenced_out.complex.faces) {
    if (f.kind == FaceKind::BoundaryExclusion && f.boundary_subkind == BoundarySubkind::DeonticFence) {
      has_deontic_fence = true;
    }
  }
  const auto fenced_epi = EpistemicLatticeRep{}.evaluate(fenced_out.complex);
  s.require("compile_evidence_snowflake preserves DeonticFence exclusion face and triggers Untenable firewall veto",
            fenced_out.complex.validate() && has_deontic_fence &&
                !fenced_out.boundary.deontic_clean && !fenced_epi.deontic_clean &&
                fenced_epi.standing == Standing::Untenable);

  // 4. compile_foam against a live syntaxis::foams::Foam: exact CW isomorphism & exact chi preservation.
  morphe::topology::Encounters enc;
  enc.participants = 3;  // 0: tenant, 1: landlord, 2: inspector
  enc.present = {
      {0, 1, 2},  // v0: boundary start
      {0, 1},     // v1: lease dispute
      {0, 2},     // v2: inspection visit
      {1, 2},     // v3: citation hearing
      {0, 1, 2},  // v4: boundary end
  };
  enc.pairs = {
      {0, 1, {0, 1, 4}},
      {0, 2, {0, 2, 4}},
      {1, 2, {0, 3, 4}},
  };
  const auto foam = syntaxis::foams::make(
      enc,
      {"start", "dispute", "inspect", "hearing", "end"},
      {0.0, 1.0, 2.0, 3.0, 4.0},
      {1, 0, 0, 0, 1},
      {"tenant", "landlord", "inspector"},
      {"lease", "complaint", "citation"});

  const auto foam_out = compile_foam(foam, "housing_foam");
  const auto foam_ir_cw = foam_out.complex.to_cw();
  const auto foam_ir_diag = foam_out.complex.diagnose();
  const auto foam_betti_orig = morphe::topology::betti(foam.W.cw);
  s.require("compile_foam preserves exact CW cell counts, Euler characteristic chi, and Betti numbers",
            foam_ir_diag.valid &&
                foam_ir_cw.vertices == foam.W.cw.vertices &&
                foam_ir_cw.edges.size() == foam.W.cw.edges.size() &&
                foam_ir_cw.faces.size() == foam.W.cw.faces.size() &&
                foam_ir_diag.euler_chi == foam.W.cw.euler_characteristic() &&
                foam_ir_diag.betti == foam_betti_orig &&
                foam_out.manifest.reversible);

  // Also verify star replay matches IR cell counts!
  const auto foam_stars = syntaxis::foams::stars(foam);
  const auto foam_replay = syntaxis::foams::replay(foam, foam_stars);
  s.require("compile_foam agrees with syntaxis::foams::replay local Euler theorem",
            foam_replay.consistent &&
                static_cast<long long>(foam_replay.euler) == foam_ir_diag.euler_chi &&
                foam_out.boundary.boundary_occasions == std::vector<std::size_t>({0, 4}));

  // 5. compile_perturbation_loop: commuting operators (x_AB == x_BA) => U(1) holonomy trace == +1.0, S == 0!
  const auto comm_out = compile_perturbation_loop(
      {0.0, 0.0},   // x0
      {1.0, 0.0},   // xA = x0 + (1,0)
      {0.0, 2.0},   // xB = x0 + (0,2)
      {1.0, 2.0},   // xAB
      {1.0, 2.0},   // xBA == xAB (commutes!)
      2.0,
      "commuting_probe",
      "shift_x",
      "shift_y");
  const auto comm_u1 = GaugeFieldRep(GaugeGroupKind::U1).evaluate(comm_out.complex);
  s.check("commuting perturbation loop has exact U(1) holonomy trace +1.0",
          comm_u1.faces[0].holonomy_trace - 1.0, 1e-12);
  s.require("commuting perturbation loop has zero Wilson action, unfrustrated face, and chi=1",
            comm_out.complex.validate() && std::fabs(comm_u1.wilson_action) < 1e-12 &&
                comm_u1.frustrated_face_indices.empty() &&
                comm_out.complex.diagnose().euler_chi == 1);

  // 6. compile_perturbation_loop: non-commuting operators (||x_AB - x_BA|| = 1.0, scale = 2.0 => theta = pi/2)
  //    => exact U(1) holonomy trace == cos(pi/2) == 0.0 < 1.0, Wilson action S == 1.0!
  const auto noncomm_out = compile_perturbation_loop(
      {0.0, 0.0},
      {1.0, 0.0},
      {0.0, 1.0},
      {1.0, 1.0},   // xAB
      {2.0, 1.0},   // xBA: commutator gap = 1.0
      2.0,
      "noncommuting_probe",
      "shear_A",
      "rotate_B");
  const auto noncomm_u1 = GaugeFieldRep(GaugeGroupKind::U1).evaluate(noncomm_out.complex);
  s.check("non-commuting perturbation loop has exact U(1) holonomy trace cos(pi/2)=0",
          noncomm_u1.faces[0].holonomy_trace, 1e-12);
  s.check("non-commuting perturbation loop has exact Wilson action 1 - cos(pi/2) = 1.0",
          noncomm_u1.wilson_action - 1.0, 1e-12);
  s.require("non-commuting perturbation loop flags frustration and passes gauge invariance",
            noncomm_u1.frustrated_face_indices == std::vector<std::size_t>({0}) &&
                noncomm_u1.gauge_invariance_error < 1e-10);

  // 7. translate_epistemic_to_gauge: translates epistemic conflict (even without pre-existing edge phase)
  //    into frustrated Z2 gauge plaquettes with grade-scaled couplings and explicit LossManifest!
  ManifestComplex pure_epi;
  pure_epi.name = "pure_epistemic_pair";
  pure_epi.add_occasion({"v0", "v0", "ev", 0.0, "L", true});
  pure_epi.add_occasion({"v1", "v1", "ev", 1.0, "L", false});
  pure_epi.add_occasion({"v2", "v2", "ev", 2.0, "L", true});
  pure_epi.add_occasion({"v3", "v3", "ev", 1.0, "L", false});
  pure_epi.add_edge({"e0", "e0", "c0", "k", 0, 1, "o1", true, 1.0, 0.0});
  pure_epi.add_edge({"e1", "e1", "c0", "k", 1, 2, "o1", false, 1.0, 0.0});
  pure_epi.add_edge({"e2", "e2", "c1", "k", 2, 3, "o2", false, 1.0, 0.0});
  pure_epi.add_edge({"e3", "e3", "c1", "k", 3, 0, "o2", true, 1.0, 0.0});
  pure_epi.add_edge({"e4", "e4", "spine", "k", 0, 2, "", false, 1.0, 0.0});

  RelationalFace sup_face;
  sup_face.id = "sup_A";
  sup_face.kind = FaceKind::Stabilization;
  sup_face.base = 0;
  sup_face.boundary = {{0, 1}, {1, 1}, {4, -1}};
  sup_face.grade = EpistemicGrade::A;
  sup_face.polarity = Polarity::Support;
  sup_face.standing = Standing::Clear;
  sup_face.vintage_lag = 0.2;
  sup_face.coupling_weight = 1.0;
  pure_epi.attach_face(sup_face);

  RelationalFace conf_face;
  conf_face.id = "conf_C";
  conf_face.kind = FaceKind::Coupling;
  conf_face.base = 0;
  conf_face.boundary = {{4, 1}, {2, 1}, {3, 1}};
  conf_face.grade = EpistemicGrade::C;
  conf_face.polarity = Polarity::Conflict;
  conf_face.standing = Standing::Arguable;
  conf_face.vintage_lag = 5.0;
  conf_face.coupling_weight = 1.0;
  pure_epi.attach_face(conf_face);

  const auto trans_z2 = translate_epistemic_to_gauge(pure_epi, GaugeGroupKind::Z2);
  s.require("translate_epistemic_to_gauge leaves Support face flat, frustrates Conflict face, and scales couplings A > C",
            trans_z2.complex.validate() &&
                std::fabs(trans_z2.gauge.faces[0].holonomy_trace - 1.0) < 1e-12 &&
                std::fabs(trans_z2.gauge.faces[1].holonomy_trace - (-1.0)) < 1e-12 &&
                trans_z2.complex.faces[0].coupling_weight > trans_z2.complex.faces[1].coupling_weight &&
                trans_z2.gauge.gauge_invariance_error < 1e-10);
  s.require("translate_epistemic_to_gauge emits explicit irreversible LossManifest naming tau_G, Standing, and Z2 loss",
            !trans_z2.manifest.reversible &&
                contains_substring(trans_z2.manifest.lost, "vintage_lag") &&
                contains_substring(trans_z2.manifest.lost, "Standing") &&
                contains_substring(trans_z2.manifest.lost, "Z2"));

  // 8. translate_complex_to_chart lowers compiled complexes into Euclidean, SimplexILR, and StandingVector charts.
  const auto chart_euclid = translate_complex_to_chart(conf_out.complex, ChartKind::Euclidean);
  const auto chart_ilr = translate_complex_to_chart(conf_out.complex, ChartKind::SimplexILR);
  const auto chart_stand = translate_complex_to_chart(conf_out.complex, ChartKind::StandingVector);
  s.require("translate_complex_to_chart produces aligned multi-chart projections for downstream markers/generativity",
            chart_euclid.times.size() == conf_out.complex.occasions.size() &&
                chart_ilr.coordinates.size() == conf_out.complex.occasions.size() &&
                chart_ilr.coordinates[0].size() == 2 &&
                chart_stand.coordinates.size() == conf_out.complex.occasions.size() &&
                chart_stand.coordinates[0].size() == 4);

  // 9. C3 regression: 3 sightings (A, B, C) sharing v_claim, stabilizing only A-B keeps C unstabilized!
  {
    EvidenceEventSpec three_sight = clean_nyc;
    three_sight.event_id = "nyc_three_sightings_partial_stab";
    three_sight.sightings.push_back({"FDNY_log", "FDNY_unit_3", Polarity::Support, EpistemicGrade::A, 0.2, 1.0});
    const auto out3 = compile_evidence_snowflake(three_sight);
    const auto d3 = out3.complex.diagnose();
    const auto epi3 = EpistemicLatticeRep{}.evaluate(out3.complex);
    s.require("C3: stabilizing A-B leaves third sighting C unstabilized despite shared v_claim hub",
              d3.valid && d3.unstabilized_coupling_faces == std::vector<std::size_t>({2}) &&
                  std::fabs(out3.boundary.stabilized_fraction - (2.0 / 3.0)) < 1e-12 &&
                  epi3.independent_origin_count == 3 && epi3.shared_origin_clusters.empty());
  }

  // 10. C7 regression: DefeatedRival reading (Conflict/Untenable/C and UnconditionalFloor Support/Untenable)
  //     does not pollute corroborated Clear snowflake or trigger false UnconditionalFloor firewall violation!
  {
    EvidenceEventSpec with_rivals = clean_nyc;
    with_rivals.event_id = "nyc_with_defeated_rivals";
    with_rivals.readings.push_back(
        {"cause", "debunked_artifact", Polarity::Conflict, Standing::Untenable, EpistemicGrade::C,
         DeonticScope::PublicInfrastructure, 1.0});
    with_rivals.readings.push_back(
        {"floor_care", "superseded_theory", Polarity::Support, Standing::Untenable, EpistemicGrade::C,
         DeonticScope::UnconditionalFloor, 1.0});
    const auto r_out = compile_evidence_snowflake(with_rivals);
    const auto r_epi = EpistemicLatticeRep{}.evaluate(r_out.complex);
    s.require("C7: DefeatedRival readings preserve Clear standing, Grade B, and clean UnconditionalFloor deontics",
              r_out.complex.validate() && r_out.boundary.deontic_clean &&
                  r_out.boundary.aggregate_standing == Standing::Clear &&
                  r_out.boundary.aggregate_grade == EpistemicGrade::B &&
                  r_epi.deontic_clean && r_epi.standing == Standing::Clear &&
                  r_epi.aggregate_grade == EpistemicGrade::B);
  }

  // 11. M7 regression: translate_epistemic_to_gauge frustrates conflicted face with small pre-existing phase
  //     (0.15, cos > 0) AND avoids even-multiplicity edges in f.boundary!
  {
    ManifestComplex m7;
    m7.name = "m7_small_phase_even_mult";
    m7.add_occasion({"v0", "v0", "ev", 0.0, "L", true});
    m7.add_occasion({"v1", "v1", "ev", 1.0, "L", true});
    // e_loop is traversed twice (+1, +1) -> even multiplicity! e_odd is traversed once (+1) -> odd multiplicity!
    m7.add_edge({"e_loop", "loop", "c0", "k", 0, 0, "o1", false, 1.0, 0.0});
    m7.add_edge({"e_go", "go", "c1", "k", 0, 1, "o1", false, 1.0, 0.15});
    m7.add_edge({"e_back", "back", "c2", "k", 1, 0, "o1", false, 1.0, 0.0});
    RelationalFace conf;
    conf.id = "conf_small_phase";
    conf.kind = FaceKind::Coupling;
    conf.base = 0;
    // Put even-multiplicity e_loop FIRST so naive f.boundary[0] selection would fail to frustrate Z2!
    conf.boundary = {{0, 1}, {0, 1}, {1, 1}, {2, 1}};
    conf.grade = EpistemicGrade::B;
    conf.polarity = Polarity::Conflict;
    conf.standing = Standing::Arguable;
    m7.attach_face(conf);

    const auto tr = translate_epistemic_to_gauge(m7, GaugeGroupKind::Z2);
    s.require("M7: translate_epistemic_to_gauge injects pi on odd-multiplicity edge when cos(wrapped) > 0",
              tr.complex.validate() && std::fabs(tr.gauge.faces[0].holonomy_trace - (-1.0)) < 1e-12 &&
                  tr.gauge.faces[0].frustrated);
  }

  return s.done();
}
