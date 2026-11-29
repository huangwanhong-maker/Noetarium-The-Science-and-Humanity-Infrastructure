// Legislative & Treaty Protocol Drafting Impact Analysis (legislation::drafting).
//
// Bridges `domains/law` (via `legislation::treaties`), `domains/policy` (`policy::change` theories of change),
// `foundations/hermeneia` (disturbed interpretation packages, contextual syntax-tree ReasoningTrajectories), and
// `foundations/kategoria` (legacy record sufficiency, coarsest stable refinement H/~, multilingual sheaf gluing).
//
// Given a baseline treaty regime (UNCLOS Art. 121(3)) and a candidate drafting protocol (`AmendmentProposal`),
// `analyze_amendment_impact(...)` produces an auditable, multi-dimensional `AmendmentImpactReport`:
//   1. Normative standing diffs across all maritime feature profiles (`clear` / `arguable` / `untenable`);
//   2. Disturbed doctrinal `InterpretationPackage`s (exact assumptions invalidated or resolved);
//   3. Legacy maritime registry sufficiency (`verify_sufficiency`) & post-amendment `coarsest_stable_refinement`;
//   4. Multilingual VCLT Art. 33 sheaf gluing impact (`overlap_mismatch` resolved vs persisting);
//   5. Epistemic procedural justice trajectory diff (`compare_trajectories`: voices gained or silenced);
//   6. Evidence-based policy causal-chain appraisal (`policy::change::assess`: strongest path & necessary gaps).

#pragma once

#include <legislation/treaties/treaties.hpp>
#include <policy/change/change.hpp>

#include <archeion/fixity/sha256.hpp>

#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace legislation::drafting {

using apodeixis::kernel::Verdict;
using hermeneia::kernel::InterpretationPackage;
using hermeneia::meta::compare_trajectories;
using hermeneia::meta::MetaEvaluationTrace;
using hermeneia::meta::MetaEvaluator;
using hermeneia::meta::NodeContext;
using hermeneia::meta::SemanticValue;
using hermeneia::meta::SyntaxNode;
using hermeneia::meta::TrajectoryComparison;
using hermeneia::reasoner::QualitativeSheafReasoner;
using hermeneia::reasoner::SheafGluingReport;
using kategoria::factorization::FactorizationResult;
using kategoria::factorization::FiniteMap;
using kategoria::factorization::FiniteSet;
using kategoria::factorization::StableRefinementResult;
using kategoria::finite::Index;
using kategoria::sheaves::LocalFamily;
using legislation::treaties::FeatureNormativeAssessment;
using legislation::treaties::FeatureProfile;

struct ClauseDelta {
  std::string clause_ref;
  std::string operation;  // "replace" | "append_paragraph" | "define_term"
  std::string before_text;
  std::string after_text;
};

struct AmendmentProposal {
  std::string id;
  std::string title;
  std::string summary;
  std::vector<ClauseDelta> deltas;
  law::norms::Norms amended_norms;
  std::string secondary_query;  // optional newly introduced legal status (e.g. "joint_stewardship_zone")
  std::set<std::string> invalidated_assumptions;
  std::vector<Index> artisanal_multilingual_sections;  // {EN, FR, ZH} local reading indices on artisanal_islet
  FiniteMap post_amendment_readout;                    // readout on MaritimeHistories (for legacy registry sufficiency check)
  std::vector<std::string> blocked_stakeholder_voices; // voices excluded under the proposed procedural rule
  policy::change::Theory policy_theory;
  std::string policy_intervention_node;
  std::string policy_outcome_node;
  std::string policy_required_grade = "moderate";
};

struct StandingShift {
  std::string feature_id;
  std::string eez_before;
  std::string eez_after;
  std::string secondary_after;  // empty if proposal introduces no secondary regime
  bool changed = false;
};

struct DisturbedPackage {
  std::string package_id;
  std::string candidate_reading;
  std::vector<std::string> disturbed_assumptions;
};

struct AmendmentImpactReport {
  std::string proposal_id;
  std::string proposal_digest_sha256;
  Verdict summary_verdict;
  std::vector<StandingShift> standing_shifts;
  std::size_t arguable_before = 0;
  std::size_t arguable_after = 0;
  std::vector<DisturbedPackage> disturbed_packages;
  FactorizationResult legacy_registry_sufficiency;
  StableRefinementResult post_amendment_refinement;
  SheafGluingReport multilingual_gluing_before;
  SheafGluingReport multilingual_gluing_after;
  MetaEvaluationTrace baseline_voice_trace;
  MetaEvaluationTrace proposed_voice_trace;
  TrajectoryComparison epistemic_voice_diff;
  policy::change::Assessment policy_assessment;
};

// Build a contextual MetaEvaluator trajectory over stakeholder voices consulted during a maritime status determination.
inline MetaEvaluationTrace evaluate_stakeholder_consultation_trace(
    const hermeneia::spaces::AdmittedSpace& site_space,
    const std::string& procedure_id,
    const std::vector<std::string>& blocked_voices,
    const std::string& terminal_regime_label) {
  const std::vector<std::string> all_voices = {
      "voice:hydrographers",
      "voice:coastal_states",
      "voice:artisanal_fishers",
      "voice:local_historical_community",
  };
  const std::set<std::string> blocked(blocked_voices.begin(), blocked_voices.end());
  std::vector<SyntaxNode> kids;
  for (std::size_t i = 0; i < all_voices.size(); i++) {
    kids.push_back(SyntaxNode::leaf(procedure_id + "_v" + std::to_string(i), "stakeholder_voice", all_voices[i], all_voices[i]));
  }
  SyntaxNode root = SyntaxNode::interior(procedure_id, "deliberation", "consult_voices", std::move(kids), "");

  MetaEvaluator ev(site_space);
  ev.set_leaf_evaluator([&](const SyntaxNode& leaf, const NodeContext&) {
    SemanticValue v;
    v.space_id = site_space.space.id;
    v.grade = hermeneia::kernel::Grade::B;
    if (blocked.count(leaf.atom)) {
      v.label = "blocked";
      v.properties["blocked"] = "true";
    } else {
      v.label = "consulted:" + leaf.atom;
      v.elements = {leaf.atom};
    }
    return v;
  });
  ev.register_merge_operator("consult_voices", [&](const SyntaxNode&, const NodeContext&, const std::vector<SemanticValue>&) {
    SemanticValue out;
    out.space_id = site_space.space.id;
    out.label = terminal_regime_label;
    out.grade = hermeneia::kernel::Grade::A;
    out.elements = {terminal_regime_label};
    return out;
  });
  NodeContext ctx;
  ctx.space_id = site_space.space.id;
  ctx.context_object = procedure_id;
  return ev.evaluate(root, ctx);
}

inline std::string proposal_digest(const AmendmentProposal& prop) {
  std::ostringstream ss;
  ss << "prop:" << prop.id << "|" << prop.title << "|" << prop.secondary_query << "\n";
  for (const auto& d : prop.deltas) {
    ss << "delta:" << d.clause_ref << "|" << d.operation << "|" << d.before_text << "=>" << d.after_text << "\n";
  }
  for (const auto& a : prop.invalidated_assumptions) ss << "inv:" << a << "\n";
  for (const auto& v : prop.blocked_stakeholder_voices) ss << "blk:" << v << "\n";
  return archeion::fixity::sha256_hex(ss.str());
}

// ---- Concrete International Law Drafting Protocols for UNCLOS Article 121(3) ----------------------------------------------

// Protocol P1: Express Disjunctive Sustainable-Economy Clarification + Natural-Condition Bar.
inline AmendmentProposal protocol_p1_disjunctive_clarity() {
  AmendmentProposal p;
  p.id = "UNCLOS_Protocol_P1_DisjunctiveClarity";
  p.title = "Protocol Clarifying Disjunctive Artisanal Economic Life and Natural-Condition Baseline";
  p.summary = "Confirms 'or' is disjunctive (sustainable historic artisanal fishery counts as economic life of its own) "
              "while expressly barring artificial reclamation from generating an EEZ.";
  p.deltas = {
      {"Art. 121(3)(a)", "define_term",
       "human habitation or economic life of their own",
       "human habitation or, disjunctively, a self-reliant historic artisanal or local economic life in natural condition"},
      {"Art. 121(3)(b)", "append_paragraph",
       "",
       "Artificial land reclamation or externally resupplied installations shall not confer island status under paragraph 2."},
  };

  p.amended_norms = treaties::unclos_baseline_norms();
  // Lock both open terms legislatively: disjunctive_textual + natural_condition!
  p.amended_norms.terms = {
      {"connective_or", {"disjunctive_textual"}},
      {"reclamation_rule", {"natural_condition"}},
  };
  p.invalidated_assumptions = {"asm_stable_comm", "asm_state_prac"};
  p.artisanal_multilingual_sections = {1, 1, 1};  // EN, FR, ZH now align cleanly on full_island_eez!

  // Post-amendment readout on MaritimeHistories:
  // Distinguishes {h0_natural_raw (0), h1_natural_surveyed (1), h2_reclaimed_blind (0), h3_surveyed_then_reclaimed (1)} ->
  // Actually suppose P1 requires distinguishing surveyed natural artisanal capacity even prior to reclamation:
  // H = {h0, h1, h2, h3} -> {0: rock_unproven, 1: island_verified, 2: rock_reclaimed_excluded}
  const auto pspec = treaties::build_unclos_procedural_spec();
  const auto& H = pspec.record_quotient->domain;
  FiniteSet Out{"P1_Status", {"rock_no_eez", "full_island_eez", "reclaimed_excluded"}};
  // h0 (natural_raw) -> 0, h1 (natural_surveyed) -> 1, h2 (reclaimed_blind) -> 2, h3 (surveyed_then_reclaimed) -> 1
  // Notice q_coarse collapsed h0 and h2 to R0 ("no_baseline_survey"), so q_coarse FAILS sufficiency under P1!
  p.post_amendment_readout = FiniteMap{"r_P1", H, Out, {0, 1, 2, 1}};
  p.blocked_stakeholder_voices = {};  // All voices consulted!

  p.policy_theory.name = "P1_DisjunctiveClarity_ToC";
  p.policy_theory.levels = {"low", "moderate", "high"};
  p.policy_theory.nodes = {
      {"enact_p1", "intervention", "Enact UNCLOS Protocol P1 clarifying artisanal economic life"},
      {"norm_clarity", "output", "Uniform disjunctive standard across authentic EN/FR/ZH texts"},
      {"dispute_drop", "outcome", "Reduced EEZ boundary litigation over artisanal islets"},
  };
  p.policy_theory.links = {
      {"enact_p1", "norm_clarity", "clear treaty definition eliminates textual divergence", {"ratification_threshold"}, +1, {true, 0.45, 0.30, 0.60, "high"}},
      {"norm_clarity", "dispute_drop", "predictable criteria narrow bilateral maritime disputes", {"tribunal_adherence"}, +1, {true, 0.28, 0.12, 0.44, "moderate"}},
  };
  p.policy_intervention_node = "enact_p1";
  p.policy_outcome_node = "dispute_drop";
  p.policy_required_grade = "moderate";
  return p;
}

// Protocol P2: Codification of 2016 Tribunal Qualitative Natural-Capacity Standard.
inline AmendmentProposal protocol_p2_natural_capacity_codification() {
  AmendmentProposal p;
  p.id = "UNCLOS_Protocol_P2_NaturalCapacity";
  p.title = "Protocol Codifying High-Threshold Natural Capacity and Stable Community Requirement";
  p.summary = "Codifies the 2016 Annex VII Tribunal threshold: requires natural capacity for a stable community "
              "or non-extractive autonomous economy and strictly excludes artificial reclamation.";
  p.deltas = {
      {"Art. 121(3)", "replace",
       "Rocks which cannot sustain human habitation or economic life of their own...",
       "Natural maritime features lacking objective natural capacity for a stable human community shall have no EEZ."},
  };
  p.amended_norms = treaties::unclos_baseline_norms();
  p.amended_norms.terms = {
      {"connective_or", {"tribunal_functional"}},
      {"reclamation_rule", {"natural_condition"}},
  };
  p.invalidated_assumptions = {"asm_or_disj", "asm_state_prac"};
  p.artisanal_multilingual_sections = {0, 0, 0};  // EN, FR, ZH align cleanly on rock_no_eez!

  const auto pspec = treaties::build_unclos_procedural_spec();
  const auto& H = pspec.record_quotient->domain;
  FiniteSet Out{"P2_Status", {"rock_no_eez", "full_island_eez"}};
  // Matches r_tribunal: {0, 1, 0, 1}, which factors through q_coarse_registry!
  p.post_amendment_readout = FiniteMap{"r_P2", H, Out, {0, 1, 0, 1}};
  // Technocratic hydrography-only screening blocks artisanal fishers & local historical community voices:
  p.blocked_stakeholder_voices = {"voice:artisanal_fishers", "voice:local_historical_community"};

  p.policy_theory.name = "P2_NaturalCapacity_ToC";
  p.policy_theory.levels = {"low", "moderate", "high"};
  p.policy_theory.nodes = {
      {"enact_p2", "intervention", "Codify high-threshold natural capacity standard"},
      {"strict_filter", "output", "Strict hydrographic screening excluding marginal features"},
      {"durable_compliance", "outcome", "Durable regional compliance without artisanal conflict"},
  };
  p.policy_theory.links = {
      {"enact_p2", "strict_filter", "hydrographic criteria are objectively verifiable", {"baseline_surveys"}, +1, {true, 0.50, 0.35, 0.65, "high"}},
      // Evidence gap: strict exclusion without participatory remedy lacks evidence of durable local compliance!
      {"strict_filter", "durable_compliance", "excluded coastal communities accept strict reclassification", {"compensation_mechanism"}, +1, {false}},
  };
  p.policy_intervention_node = "enact_p2";
  p.policy_outcome_node = "durable_compliance";
  p.policy_required_grade = "moderate";
  return p;
}

// Protocol P3: Tripartite Regime Adding a Mandatory Participatory Joint Maritime Stewardship Zone.
inline AmendmentProposal protocol_p3_joint_stewardship_zone() {
  AmendmentProposal p;
  p.id = "UNCLOS_Protocol_P3_JointStewardship";
  p.title = "Protocol Establishing Joint Maritime Stewardship Zones with Mandatory Community Consultation";
  p.summary = "Preserves strict EEZ exclusion for rocks and reclaimed outposts while creating a dedicated "
              "Joint Maritime Stewardship Zone for natural artisanal islets with mandatory stakeholder consultation.";
  p.deltas = {
      {"Art. 121(3)", "replace",
       "Rocks which cannot sustain human habitation or economic life of their own...",
       "Features lacking permanent natural habitation generate no unilateral EEZ; artificial reclamation confers no maritime zone."},
      {"Art. 121(4)", "append_paragraph",
       "",
       "Naturally formed features sustaining historic artisanal fisheries establish a Joint Maritime Stewardship Zone "
       "governed with mandatory consultation of artisanal fishers and local historical communities."},
  };
  p.amended_norms = treaties::unclos_baseline_norms();
  p.amended_norms.terms = {
      {"connective_or", {"tribunal_functional"}},
      {"reclamation_rule", {"natural_condition"}},
  };
  p.amended_norms.rules.push_back({"r_121_4_stewardship", "UNCLOS_1982", {"natural_high_tide", "artisanal_fishery"}, "joint_stewardship_zone"});
  p.secondary_query = "joint_stewardship_zone";
  p.invalidated_assumptions = {"asm_or_disj", "asm_state_prac"};
  p.artisanal_multilingual_sections = {0, 0, 0};  // Unilateral EEZ reading aligns on rock_no_eez across EN/FR/ZH!

  const auto pspec = treaties::build_unclos_procedural_spec();
  const auto& H = pspec.record_quotient->domain;
  FiniteSet Out{"P3_Status", {"rock_no_eez", "stewardship_or_island", "reclaimed_excluded"}};
  p.post_amendment_readout = FiniteMap{"r_P3", H, Out, {0, 1, 2, 1}};
  p.blocked_stakeholder_voices = {};  // Mandatory inclusion of ALL four stakeholder voices!

  p.policy_theory.name = "P3_JointStewardship_ToC";
  p.policy_theory.levels = {"low", "moderate", "high"};
  p.policy_theory.nodes = {
      {"enact_p3", "intervention", "Enact Protocol P3 creating Joint Maritime Stewardship Zones"},
      {"inclusive_forum", "output", "Mandatory consultation of artisanal fishers and coastal communities"},
      {"sustainable_peace", "outcome", "Durable conservation and reduced maritime conflict"},
  };
  p.policy_theory.links = {
      {"enact_p3", "inclusive_forum", "treaty mandate institutionalises community voice in review panels", {"commission_charter"}, +1, {true, 0.60, 0.45, 0.75, "high"}},
      {"inclusive_forum", "sustainable_peace", "co-management improves compliance and lowers maritime friction", {"joint_monitoring"}, +1, {true, 0.35, 0.18, 0.52, "high"}},
  };
  p.policy_intervention_node = "enact_p3";
  p.policy_outcome_node = "sustainable_peace";
  p.policy_required_grade = "moderate";
  return p;
}

// ---- Multi-Dimensional Legislative Impact Analyser ------------------------------------------------------------------------

inline AmendmentImpactReport analyze_amendment_impact(const AmendmentProposal& prop) {
  AmendmentImpactReport rep;
  rep.proposal_id = prop.id;
  rep.proposal_digest_sha256 = proposal_digest(prop);

  const auto baseline_norms = treaties::unclos_baseline_norms();
  const auto features = treaties::canonical_maritime_features();

  // 1. Normative standing diffs across all 4 maritime feature profiles.
  for (const auto& fp : features) {
    const auto before = treaties::evaluate_feature_norms(fp, baseline_norms);
    const auto after = treaties::evaluate_feature_norms(fp, prop.amended_norms);
    if (before.eez_standing == "arguable") rep.arguable_before++;
    if (after.eez_standing == "arguable") rep.arguable_after++;

    std::string sec_standing;
    if (!prop.secondary_query.empty()) {
      const auto rec = treaties::feature_to_record(fp);
      const auto sk = law::norms::subsume(rec, prop.amended_norms, {prop.secondary_query});
      const auto se = apodeixis::interpretation::evaluate(sk);
      if (!se.answers.empty()) {
        sec_standing = std::string(apodeixis::interpretation::word(se.answers[0].classification));
      }
    }
    rep.standing_shifts.push_back({
        fp.id,
        before.eez_standing,
        after.eez_standing,
        sec_standing,
        before.eez_standing != after.eez_standing || !sec_standing.empty(),
    });
  }

  // 2. Identify disturbed doctrinal InterpretationPackages (explicit load-bearing assumption audit).
  for (const auto& pkg : treaties::build_unclos_rival_packages()) {
    std::vector<std::string> hit;
    for (const auto& a : pkg.assumptions) {
      if (prop.invalidated_assumptions.count(a.id)) hit.push_back(a.id);
    }
    if (!hit.empty()) {
      rep.disturbed_packages.push_back({pkg.package_id, pkg.candidate_reading, std::move(hit)});
    }
  }

  // 3. Legacy maritime registry sufficiency (`verify_sufficiency`) & coarsest stable refinement (`H/~`).
  const auto pspec = treaties::build_unclos_procedural_spec();
  const auto& q_legacy = *pspec.record_quotient;
  rep.legacy_registry_sufficiency = kategoria::factorization::verify_sufficiency(q_legacy, prop.post_amendment_readout);
  rep.post_amendment_refinement = kategoria::factorization::coarsest_stable_refinement(
      q_legacy.domain, pspec.concrete_updates, prop.post_amendment_readout, "S_" + prop.id);

  // 4. Multilingual VCLT Art. 33 sheaf gluing impact (before vs after on artisanal_islet).
  const auto adm_site = treaties::build_multilingual_site_space();
  const auto P = treaties::build_unclos_reading_presheaf();
  QualitativeSheafReasoner sheaf_reasoner;
  rep.multilingual_gluing_before = sheaf_reasoner.evaluate_local_gluing(adm_site, P, LocalFamily{0, {0, 1, 1}});
  rep.multilingual_gluing_after = sheaf_reasoner.evaluate_local_gluing(adm_site, P, LocalFamily{0, prop.artisanal_multilingual_sections});

  // 5. Epistemic procedural justice trajectory diff: compare baseline technocratic status quo
  //    (blocking artisanal fishers & historical community) against the proposed protocol's consultation rules.
  rep.baseline_voice_trace = evaluate_stakeholder_consultation_trace(
      adm_site, "baseline_status_quo", {"voice:artisanal_fishers", "voice:local_historical_community"}, "contested_status_quo");
  const std::string after_lbl = prop.secondary_query.empty() ? "amended_regime" : prop.secondary_query;
  rep.proposed_voice_trace = evaluate_stakeholder_consultation_trace(
      adm_site, prop.id, prop.blocked_stakeholder_voices, after_lbl);
  rep.epistemic_voice_diff = compare_trajectories(rep.baseline_voice_trace.trajectory, rep.proposed_voice_trace.trajectory);

  // 6. Evidence-based policy Theory-of-Change appraisal (`domains/policy::change`).
  rep.policy_assessment = policy::change::assess(
      prop.policy_theory, prop.policy_intervention_node, prop.policy_outcome_node, prop.policy_required_grade);

  // Aggregate verdict summarising structural, multilingual, and policy readiness:
  const std::string claim = "legislative impact assessment of " + prop.id;
  const bool gluing_clean = rep.multilingual_gluing_after.verdict.holds();
  const bool policy_shown = rep.policy_assessment.verdict.holds();
  const bool legacy_ok = rep.legacy_registry_sufficiency.verdict.holds();
  if (gluing_clean && policy_shown && legacy_ok) {
    rep.summary_verdict = Verdict::yes(claim,
                                       "multilingual gluing clean, legacy registry sufficient, and policy causal chain shown (" +
                                           std::to_string(rep.disturbed_packages.size()) + " doctrinal package(s) disturbed)",
                                       rep.standing_shifts.size())
                              .with("digest", rep.proposal_digest_sha256);
  } else if (gluing_clean && policy_shown && !legacy_ok) {
    rep.summary_verdict = Verdict::unknown(claim,
                                           "multilingual gluing and policy chain hold, but legacy registry lacks sufficiency — "
                                           "requires schema upgrade to " +
                                               std::to_string(rep.post_amendment_refinement.quotient_set.size()) + " stable classes",
                                           rep.standing_shifts.size())
                              .with("digest", rep.proposal_digest_sha256);
  } else {
    rep.summary_verdict = Verdict::no(claim,
                                      "amendment leaves unresolved policy gap or multilingual gluing obstruction (" +
                                          std::to_string(rep.policy_assessment.necessary_gaps.size()) + " necessary policy gap(s))",
                                      rep.standing_shifts.size())
                              .with("digest", rep.proposal_digest_sha256);
  }
  return rep;
}

}  // namespace legislation::drafting
