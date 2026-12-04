// International Law Treaty Interpretation & Legislative Drafting API Composition (ADR 0185).
//
// Exposes `domains/legislation` (`legislation::treaties` and `legislation::drafting`) over JSON:
//   unclos_juridical   runs the full UNCLOS Art. 121(3) + VCLT Arts. 31-33 juridical study, returning standings,
//                      rival 7-component packages, multilingual sheaf gluing, 4-forum Čech H¹ obstruction,
//                      survey/reclamation noncommutativity, H/~ coarsest refinement, joint realisable archive,
//                      epistemic procedural justice trajectories, exported Lean 4 obligation, and SVG diagram views
//   drafting_impact    compares UNCLOS drafting protocols P1 (Disjunctive Clarity), P2 (Natural-Capacity Codification),
//                      and P3 (Joint Maritime Stewardship Zone) across normative shifts, disturbed packages, legacy
//                      registry sufficiency, multilingual gluing, stakeholder voice trajectories, and policy::change
//   full_study         returns both `unclos_juridical` and `drafting_impact` in one call
//   scrutiny, scrutiny_example, scrutiny_strategies
//                      a law and its variants read under declared strategies of emergence, measured into declared spaces and
//                      compared as their algebra licenses (`legislation::scrutiny`, ADR 0211; `science/scrutiny.hpp`)

#pragma once

#include "json.hpp"
#include "scrutiny.hpp"
#include "semantics.hpp"

#include <legislation/drafting/drafting.hpp>
#include <legislation/treaties/treaties.hpp>

#include <stdexcept>
#include <string>

namespace science::legislation_api {

using science::Json;
using science::semantics::verdict_json;

inline Json run_unclos_juridical_json() {
  const auto rep = legislation::treaties::run_unclos_juridical_study();

  Json features = Json::array();
  for (const auto& f : rep.feature_assessments) {
    features.push(Json::object({
        {"feature_id", f.feature_id},
        {"eez_standing", f.eez_standing},
        {"support_label", f.support_label},
        {"support_status", std::string(hermeneia::kernel::word(f.support_status))},
        {"tribunal_reading_eez", f.tribunal_reading_eez},
        {"disjunctive_reading_eez", f.disjunctive_reading_eez},
        {"state_practice_reading_eez", f.state_practice_reading_eez},
    }));
  }

  Json packages = Json::array();
  for (const auto& pkg : rep.rival_packages) {
    Json p = Json::object({
        {"package_id", pkg.package_id},
        {"space_id", pkg.space_id},
        {"candidate_reading", pkg.candidate_reading},
        {"grade", std::string(hermeneia::kernel::word(pkg.provenance.grade))},
        {"review_status", std::string(hermeneia::kernel::word(pkg.review_status))},
        {"has_adoption_record", pkg.adoption.has_value()},
        {"digest_sha256", hermeneia::kernel::package_digest(pkg)},
    });
    if (pkg.adoption.has_value()) {
      p.set("adoption_authority", pkg.adoption->authority);
      p.set("adoption_scope", pkg.adoption->scope);
    }
    packages.push(std::move(p));
  }

  // Build ready-to-render visualization/js/categories/proofs.js view specs!
  Json views = Json::object();

  // View 1: 4-Forum Multilingual Čech H¹ Obstruction
  views.set("cech_h1_four_forum", Json::object({
      {"type", "sheaf_gluing"},
      {"title", "UNCLOS Art. 121(3) — Four-Forum Čech H¹ Obstruction"},
      {"status", std::string(apodeixis::kernel::word(rep.four_forum_cech_obstruction.verdict.status))},
      {"obstructionKind", "cech_h1"},
      {"holonomy", static_cast<double>(rep.four_forum_cech_obstruction.cech.holonomy)},
      {"patches", Json::array({
          Json::object({{"name", "EN"}}),
          Json::object({{"name", "FR"}}),
          Json::object({{"name", "ZH"}}),
          Json::object({{"name", "RegionalTribunal"}}),
      })},
      {"overlaps", Json::array({
          Json::object({{"from", 0.0}, {"to", 1.0}, {"label", "c=0"}, {"obstructed", false}}),
          Json::object({{"from", 1.0}, {"to", 2.0}, {"label", "c=0"}, {"obstructed", false}}),
          Json::object({{"from", 2.0}, {"to", 3.0}, {"label", "c=1"}, {"obstructed", true}}),
          Json::object({{"from", 0.0}, {"to", 3.0}, {"label", "c=0"}, {"obstructed", false}}),
      })},
      {"reason", rep.four_forum_cech_obstruction.verdict.reason},
  }));

  // View 2: Procedural Survey vs Artificial Reclamation Noncommutativity
  views.set("procedural_noncommutativity", Json::object({
      {"type", "procedural_paths"},
      {"title", "UNCLOS Evidence Procedure: Survey vs Reclamation"},
      {"status", std::string(kategoria::kernel::word(rep.procedural_evidence_report.path_commutation.verdict.status))},
      {"startState", "Dossier (h0_natural_raw)"},
      {"endState", "Dossier"},
      {"pathA", "reclaim ∘ natural_survey"},
      {"pathB", "natural_survey ∘ reclaim"},
      {"reason", rep.procedural_evidence_report.path_commutation.verdict.reason},
      {"witness", Json::object({
          {"input", "h0_natural_raw"},
          {"outA", "h3_surveyed_then_reclaimed"},
          {"outB", "h2_reclaimed_blind"},
      })},
  }));

  // View 3: Coarse Registry Update-Commutation Obstruction
  views.set("coarse_registry_update_square", Json::object({
      {"type", "update_square"},
      {"title", "Coarse Maritime Registry Update Commutation"},
      {"status", std::string(kategoria::kernel::word(rep.procedural_evidence_report.primary_update_commutation->verdict.status))},
      {"topLeft", "MaritimeHistories (H)"},
      {"topRight", "MaritimeHistories (H)"},
      {"bottomLeft", "CoarseRegistry (R)"},
      {"bottomRight", "CoarseRegistry (R)"},
      {"topArrow", "natural_survey"},
      {"leftArrow", "q_coarse"},
      {"rightArrow", "q_coarse"},
      {"bottomArrow", "T̄ (none!)"},
      {"reason", rep.procedural_evidence_report.primary_update_commutation->verdict.reason},
      {"counterexample", Json::object({
          {"h1", "h0_natural_raw"},
          {"h2", "h2_reclaimed_blind"},
          {"mergedAt", "R0_no_baseline_survey"},
          {"left", "R1_baseline_on_file"},
          {"right", "R0_no_baseline_survey"},
      })},
  }));

  // View 4: Rival Functors (Tribunal 2016 vs Disjunctive Textual)
  views.set("rival_interpreters", Json::object({
      {"type", "rival_functors"},
      {"title", "UNCLOS Art. 121(3): Tribunal 2016 vs Textual Disjunctive"},
      {"status", "fails"},
      {"functorA", "Tribunal 2016"},
      {"functorB", "Textual Disjunctive"},
      {"contexts", Json::array({"barren_reef", "artisanal_islet", "inhabited_island"})},
      {"imagesA", Json::array({"rock_no_eez", "rock_no_eez", "full_island_eez"})},
      {"imagesB", Json::array({"rock_no_eez", "full_island_eez", "full_island_eez"})},
      {"components", Json::array({
          Json::object({{"label", "id_rock"}, {"status", "holds"}}),
          Json::object({{"label", "none (incomm.)"}, {"status", "fails"}}),
          Json::object({{"label", "id_island"}, {"status", "holds"}}),
      })},
      {"breakage", Json::object({
          {"arrow", "artisanal_islet"},
          {"from", 0.0},
          {"to", 1.0},
          {"reason", "rock_no_eez ≠ full_island_eez in discrete maritime status space"},
      })},
      {"reason", rep.tribunal_vs_disjunctive_alignment.verdict.reason},
  }));

  Json blocked_voices = Json::array();
  for (const auto& b : rep.epistemic_voice_silencing_report.trajectory_diff.blocked_only_in_left) blocked_voices.push(b);

  Json lean_decl = Json::array();
  for (const auto& ax : rep.lean_obligation.declared_axioms) lean_decl.push(ax);

  return Json::object({
      {"treaty_binding", verdict_json(rep.treaty_binding_verdict)},
      {"subsequent_practice_custom", Json::object({
          {"verdict", verdict_json(rep.subsequent_practice_custom.verdict)},
          {"persistent_objectors", static_cast<double>(rep.subsequent_practice_custom.objectors.size())},
      })},
      {"features", std::move(features)},
      {"rival_packages", std::move(packages)},
      {"alignment_classification", std::string(hermeneia::reasoner::word(rep.tribunal_vs_disjunctive_alignment.classification))},
      {"gluing_inhabited_island", rep.consensus_gluing_island.gluing.kind},
      {"gluing_artisanal_islet", rep.obstruction_gluing_islet.gluing.kind},
      {"cech_h1_holonomy", static_cast<double>(rep.four_forum_cech_obstruction.cech.holonomy)},
      {"procedural", Json::object({
          {"paths_commute", rep.procedural_evidence_report.path_commutation.verdict.holds()},
          {"update_commutes", rep.procedural_evidence_report.primary_update_commutation->verdict.holds()},
          {"coarsest_stable_classes", static_cast<double>(rep.procedural_evidence_report.coarsest_refinement->quotient_set.size())},
          {"joint_archive_realisable", static_cast<double>(rep.procedural_evidence_report.joint_archive->pairs.size())},
      })},
      {"epistemic_procedural_justice", Json::object({
          {"arrival_order_bifurcated", rep.epistemic_bifurcation_report.bifurcated_semantics},
          {"voice_silencing_same_terminal_ruling", rep.epistemic_voice_silencing_report.trajectory_diff.same_terminal_value},
          {"voice_silencing_verdict", verdict_json(rep.epistemic_voice_silencing_report.verdict)},
          {"silenced_voices", std::move(blocked_voices)},
          {"left_trajectory_digest", rep.epistemic_voice_silencing_report.left_run.trace.trajectory.trajectory_digest_sha256},
          {"right_trajectory_digest", rep.epistemic_voice_silencing_report.right_run.trace.trajectory.trajectory_digest_sha256},
      })},
      {"lean_obligation", Json::object({
          {"theorem_name", rep.lean_obligation.theorem_name},
          {"package_digest", rep.lean_obligation.package_digest},
          {"declared_axioms", std::move(lean_decl)},
          {"lean_source", rep.lean_obligation.lean_source},
      })},
      {"views", std::move(views)},
  });
}

inline Json protocol_impact_json(const legislation::drafting::AmendmentProposal& prop) {
  const auto rep = legislation::drafting::analyze_amendment_impact(prop);

  Json shifts = Json::array();
  for (const auto& sh : rep.standing_shifts) {
    shifts.push(Json::object({
        {"feature_id", sh.feature_id},
        {"eez_before", sh.eez_before},
        {"eez_after", sh.eez_after},
        {"secondary_after", sh.secondary_after},
        {"changed", sh.changed},
    }));
  }
  Json disturbed = Json::array();
  for (const auto& d : rep.disturbed_packages) {
    Json asms = Json::array();
    for (const auto& a : d.disturbed_assumptions) asms.push(a);
    disturbed.push(Json::object({
        {"package_id", d.package_id},
        {"candidate_reading", d.candidate_reading},
        {"disturbed_assumptions", std::move(asms)},
    }));
  }
  Json voices_gained = Json::array();
  for (const auto& v : rep.epistemic_voice_diff.consulted_only_in_right) voices_gained.push(v);
  Json voices_blocked = Json::array();
  for (const auto& v : rep.proposed_voice_trace.trajectory.blocked_sources()) voices_blocked.push(v);

  return Json::object({
      {"proposal_id", rep.proposal_id},
      {"title", prop.title},
      {"digest_sha256", rep.proposal_digest_sha256},
      {"summary_verdict", verdict_json(rep.summary_verdict)},
      {"arguable_before", static_cast<double>(rep.arguable_before)},
      {"arguable_after", static_cast<double>(rep.arguable_after)},
      {"standing_shifts", std::move(shifts)},
      {"disturbed_packages", std::move(disturbed)},
      {"legacy_registry_sufficient", rep.legacy_registry_sufficiency.verdict.holds()},
      {"required_stable_classes", static_cast<double>(rep.post_amendment_refinement.quotient_set.size())},
      {"multilingual_gluing_after", rep.multilingual_gluing_after.gluing.kind},
      {"voices_gained_vs_baseline", std::move(voices_gained)},
      {"voices_blocked_after", std::move(voices_blocked)},
      {"policy_verdict", verdict_json(rep.policy_assessment.verdict)},
      {"policy_necessary_gaps", static_cast<double>(rep.policy_assessment.necessary_gaps.size())},
  });
}

inline Json run_drafting_impact_json() {
  Json protocols = Json::array();
  protocols.push(protocol_impact_json(legislation::drafting::protocol_p1_disjunctive_clarity()));
  protocols.push(protocol_impact_json(legislation::drafting::protocol_p2_natural_capacity_codification()));
  protocols.push(protocol_impact_json(legislation::drafting::protocol_p3_joint_stewardship_zone()));
  return Json::object({{"protocols", std::move(protocols)}});
}

inline Json answer(const Json& req) {
  const std::string op = req["op"].text("");
  if (op == "unclos_juridical") return run_unclos_juridical_json();
  if (op == "drafting_impact") return run_drafting_impact_json();
  if (op.rfind("scrutiny", 0) == 0) return science::scrutiny_api::answer(req);
  if (op == "full_study") {
    return Json::object({
        {"juridical", run_unclos_juridical_json()},
        {"drafting", run_drafting_impact_json()},
    });
  }
  throw std::invalid_argument("science::legislation_api: unknown operation " + op);
}

}  // namespace science::legislation_api
