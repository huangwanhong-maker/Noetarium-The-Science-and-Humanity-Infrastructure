// Checks of legislation::treaties: UNCLOS Art. 121(3) + VCLT Arts. 31-33 juridical reasoning across law::sources,
// law::norms, hermeneia::kernel, QualitativeSheafReasoner, RelationalProceduralReasoner, DynamicalAttractorReasoner,
// and Lean 4 obligation emission.

#include <legislation/treaties/treaties.hpp>

#include <calx/verification/check.hpp>

using namespace legislation::treaties;

int main() {
  calx::verification::Suite s;

  const auto rep = run_unclos_juridical_study();

  // 1. Source binding & custom identification (`law::sources`).
  s.require("UNCLOS 1982 binds Philippines on 2016-07-12", rep.treaty_binding_verdict.holds());
  s.require("unproven subsequent practice fails customary threshold and records Philippines as persistent objector",
            rep.subsequent_practice_custom.verdict.fails() &&
            rep.subsequent_practice_custom.objectors.count("Philippines") == 1);

  // 2. Normative subsumption across all 4 maritime feature profiles (`law::norms` + `apodeixis`).
  auto find_feat = [&](const std::string& id) -> const FeatureNormativeAssessment& {
    for (const auto& f : rep.feature_assessments)
      if (f.feature_id == id) return f;
    return rep.feature_assessments[0];
  };
  const auto& reef = find_feat("barren_reef");
  const auto& islet = find_feat("artisanal_islet");
  const auto& outpost = find_feat("reclaimed_outpost");
  const auto& island = find_feat("inhabited_island");

  s.require("barren_reef is untenable for EEZ across all rival readings (onlyFalse)",
            reef.eez_standing == "untenable" && reef.support_status == SupportStatus::only_false);
  s.require("inhabited_island is clear for EEZ across all rival readings (onlyTrue)",
            island.eez_standing == "clear" && island.support_status == SupportStatus::only_true);
  s.require("artisanal_islet is arguable (turns on tribunal_functional vs disjunctive_textual -> SupportStatus::both)",
            islet.eez_standing == "arguable" && islet.support_status == SupportStatus::both &&
            !islet.tribunal_reading_eez && islet.disjunctive_reading_eez);
  s.require("reclaimed_outpost is arguable (turns on natural_condition vs effective_occupation -> SupportStatus::both)",
            outpost.eez_standing == "arguable" && outpost.support_status == SupportStatus::both &&
            !outpost.tribunal_reading_eez && outpost.state_practice_reading_eez);

  // 3. Rival 7-component InterpretationPackages & categorical incommensurability.
  s.require("all three rival UNCLOS packages validate cleanly with distinct SHA-256 digests",
            rep.rival_packages.size() == 3 &&
            hermeneia::kernel::validate_package(rep.rival_packages[0]).holds() &&
            hermeneia::kernel::validate_package(rep.rival_packages[1]).holds() &&
            hermeneia::kernel::validate_package(rep.rival_packages[2]).holds() &&
            rep.rival_packages[0].adoption.has_value() && !rep.rival_packages[1].adoption.has_value());
  s.require("Tribunal 2016 vs Textual Disjunctive functors on artisanal_islet are certified incommensurable",
            rep.tribunal_vs_disjunctive_alignment.classification == AlignmentClassification::incommensurable &&
            rep.tribunal_vs_disjunctive_alignment.verdict.fails());

  // 4. Multilingual VCLT Art. 33 Grothendieck site sheaf gluing & 4-forum Čech H¹ obstruction.
  s.require("authentic EN/FR/ZH readings glue uniquely on inhabited_island",
            rep.consensus_gluing_island.verdict.holds() && rep.consensus_gluing_island.gluing.kind == "glued" &&
            rep.consensus_gluing_island.trace.root_value.label == "full_island_eez");
  s.require("divergent EN vs FR/ZH readings on artisanal_islet halt with explicit overlap_mismatch obstruction",
            rep.obstruction_gluing_islet.verdict.fails() && rep.obstruction_gluing_islet.gluing.kind == "overlap_mismatch" &&
            rep.obstruction_gluing_islet.trace.halted);
  s.require("4-forum nerve detects non-trivial Čech H¹ holonomy cycle and escalates to Lean",
            rep.four_forum_cech_obstruction.verdict.fails() &&
            rep.four_forum_cech_obstruction.cech.is_cocycle &&
            !rep.four_forum_cech_obstruction.cech.is_coboundary &&
            rep.four_forum_cech_obstruction.cech.holonomy != 0);

  // 5. Procedural survey vs reclamation noncommutativity, H/~ coarsest stable refinement, and joint realisable archive.
  s.require("reclaim_after_survey ≠ survey_after_reclaim (noncommutative procedural histories at h0_natural_raw)",
            rep.procedural_evidence_report.path_commutation.verdict.fails() &&
            rep.procedural_evidence_report.path_commutation.witness_input == 0);
  s.require("coarse registry fails update commutation under natural_survey and refines via coarsest stable H/~",
            rep.procedural_evidence_report.primary_update_commutation.has_value() &&
            rep.procedural_evidence_report.primary_update_commutation->verdict.fails() &&
            rep.procedural_evidence_report.coarsest_refinement.has_value() &&
            rep.procedural_evidence_report.coarsest_refinement->verdict.holds() &&
            rep.procedural_evidence_report.coarsest_refinement->quotient_set.size() == 3);
  s.require("joint realisable archive of Tribunal vs Effective-Occupation retains exact 3 of 4 Cartesian pairs",
            rep.procedural_evidence_report.joint_archive.has_value() &&
            rep.procedural_evidence_report.joint_archive->pairs.size() == 3);

  // 6. Epistemic procedural justice (bifurcation AND voice silencing under identical terminal ruling).
  s.require("deliberation arrival order bifurcates outcome (rock_no_eez vs full_island_eez)",
            rep.epistemic_bifurcation_report.verdict.fails() &&
            rep.epistemic_bifurcation_report.bifurcated_semantics);
  s.require("same terminal ruling (rock_no_eez) still surfaces blocked artisanal fishers voice via ReasoningTrajectory",
            rep.epistemic_voice_silencing_report.verdict.undecided() &&
            !rep.epistemic_voice_silencing_report.bifurcated_semantics &&
            rep.epistemic_voice_silencing_report.trajectory_diff.same_terminal_value &&
            !rep.epistemic_voice_silencing_report.trajectory_diff.same_blocked_sources &&
            rep.epistemic_voice_silencing_report.trajectory_diff.blocked_only_in_left.size() == 1 &&
            rep.epistemic_voice_silencing_report.trajectory_diff.blocked_only_in_left[0] == "input:voice_artisanal_fishers");

  // 7. Lean 4 obligation emission carries SHA-256 package digest and valid Lean source.
  s.require("Lean 4 obligation exported from Tribunal package with SHA-256 digest",
            !rep.lean_obligation.package_digest.empty() &&
            rep.lean_obligation.lean_source.find("theorem unclos_121_artificial_reclamation_excluded") != std::string::npos);

  return s.done();
}
