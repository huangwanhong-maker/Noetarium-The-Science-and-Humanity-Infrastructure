// Checks of legislation::drafting: legislative and treaty protocol drafting impact analysis comparing three concrete
// UNCLOS Article 121(3) protocols (P1 Disjunctive Clarity, P2 Natural-Capacity Codification, P3 Joint Stewardship Zone)
// across normative shifts, disturbed packages, legacy registry sufficiency, multilingual gluing, stakeholder voice
// trajectories, and policy::change causal chains.

#include <legislation/drafting/drafting.hpp>

#include <calx/verification/check.hpp>

using namespace legislation::drafting;

int main() {
  calx::verification::Suite s;

  const auto p1 = analyze_amendment_impact(protocol_p1_disjunctive_clarity());
  const auto p2 = analyze_amendment_impact(protocol_p2_natural_capacity_codification());
  const auto p3 = analyze_amendment_impact(protocol_p3_joint_stewardship_zone());

  auto find_shift = [](const AmendmentImpactReport& r, const std::string& fid) -> const StandingShift& {
    for (const auto& sh : r.standing_shifts)
      if (sh.feature_id == fid) return sh;
    return r.standing_shifts[0];
  };

  // ---- 1. Protocol P1: Disjunctive Artisanal Clarity + Natural-Condition Bar ---------------------------------------------
  s.require("P1 resolves all baseline arguable features (2 -> 0): artisanal_islet clear, reclaimed_outpost untenable",
            p1.arguable_before == 2 && p1.arguable_after == 0 &&
            find_shift(p1, "artisanal_islet").eez_after == "clear" &&
            find_shift(p1, "reclaimed_outpost").eez_after == "untenable");
  s.require("P1 resolves EN/FR/ZH multilingual gluing obstruction on artisanal_islet",
            p1.multilingual_gluing_before.verdict.fails() && p1.multilingual_gluing_after.verdict.holds());
  s.require("P1 explicitly flags disturbed Tribunal 2016 and subsequent-practice packages",
            p1.disturbed_packages.size() == 2);
  s.require("P1 catches legacy maritime registry insufficiency (q_coarse collapses h0 and h2) and computes 3-class H/~ upgrade",
            p1.legacy_registry_sufficiency.verdict.fails() &&
            p1.post_amendment_refinement.verdict.holds() &&
            p1.post_amendment_refinement.quotient_set.size() == 3 &&
            p1.summary_verdict.undecided());
  s.require("P1 satisfies policy::change causal chain at moderate grade with zero necessary gaps",
            p1.policy_assessment.verdict.holds() && p1.policy_assessment.necessary_gaps.empty());

  // ---- 2. Protocol P2: Codification of 2016 Tribunal Natural-Capacity Standard -------------------------------------------
  s.require("P2 moves both artisanal_islet and reclaimed_outpost from arguable to untenable",
            p2.arguable_after == 0 &&
            find_shift(p2, "artisanal_islet").eez_after == "untenable" &&
            find_shift(p2, "reclaimed_outpost").eez_after == "untenable" &&
            find_shift(p2, "inhabited_island").eez_after == "clear");
  s.require("P2 legacy registry remains sufficient (factors through q_coarse), and multilingual gluing holds",
            p2.legacy_registry_sufficiency.verdict.holds() && p2.multilingual_gluing_after.verdict.holds());
  s.require("P2 leaves policy::change appraisal undecided due to necessary evidence gap on excluded community compliance",
            p2.policy_assessment.verdict.undecided() && p2.policy_assessment.necessary_gaps.size() == 1 &&
            p2.summary_verdict.fails());
  s.require("P2 preserves voice exclusion of artisanal fishers and historical community in ReasoningTrajectory",
            p2.proposed_voice_trace.trajectory.blocked_sources().count("voice:artisanal_fishers") == 1 &&
            p2.proposed_voice_trace.trajectory.blocked_sources().count("voice:local_historical_community") == 1);

  // ---- 3. Protocol P3: Joint Maritime Stewardship Zone with Mandatory Community Consultation -----------------------------
  s.require("P3 eliminates EEZ ambiguity while granting clear joint_stewardship_zone status to artisanal_islet",
            p3.arguable_after == 0 &&
            find_shift(p3, "artisanal_islet").eez_after == "untenable" &&
            find_shift(p3, "artisanal_islet").secondary_after == "clear" &&
            find_shift(p3, "reclaimed_outpost").secondary_after == "untenable");
  s.require("P3 expands consulted stakeholder voices relative to baseline status quo (unblocking both community voices)",
            p3.proposed_voice_trace.trajectory.blocked_sources().empty() &&
            p3.epistemic_voice_diff.consulted_only_in_right.size() == 2 &&
            p3.epistemic_voice_diff.blocked_only_in_left.size() == 2);
  s.require("P3 satisfies multilingual gluing AND policy::change causal chain at high/moderate grade with zero gaps",
            p3.multilingual_gluing_after.verdict.holds() &&
            p3.policy_assessment.verdict.holds() &&
            p3.policy_assessment.necessary_gaps.empty());
  s.require("all three protocols carry distinct 64-hex archeion SHA-256 digests",
            p1.proposal_digest_sha256.size() == 64 &&
            p1.proposal_digest_sha256 != p2.proposal_digest_sha256 &&
            p2.proposal_digest_sha256 != p3.proposal_digest_sha256);

  return s.done();
}
