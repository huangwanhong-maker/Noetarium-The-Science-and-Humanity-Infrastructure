// International Treaty Interpretation & Multilingual Authentication (legislation::treaties).
//
// Case study anchor: UNCLOS 1982 Article 121(3) ("Regime of islands") read under the Vienna Convention on the Law
// of Treaties (VCLT 1969) Articles 31–33 (general rule, supplementary means, multilingual authentication).
//
// Demonstrates pure header-only C++20 juridical reasoning over non-metric spaces combining:
//   1. `law::sources` & `law::norms` + `apodeixis::interpretation` (clear / arguable / untenable standings + ATMS labels,
//      treaty binding checks, and customary subsequent-practice identification with persistent objectors);
//   2. `hermeneia::kernel` 7-component auditable InterpretationPackages (with strictly separate AdoptionRecords,
//      explicit assumptions, polarity `true_means`, and 4-valued `SupportStatus`);
//   3. `hermeneia::reasoner::QualitativeSheafReasoner` over the authentic EN / FR / ZH multilingual Grothendieck site
//      (local-to-global consensus vs overlap_mismatch and 4-forum abelian Čech H¹ holonomy obstructions);
//   4. `hermeneia::reasoner::RelationalProceduralReasoner` over maritime survey / reclamation / archive-audit procedures
//      (path noncommutativity, update commutation failure, coarsest stable refinement H/~, and joint realisable archive);
//   5. `hermeneia::reasoner::DynamicalAttractorReasoner` + `MetaEvaluationTrace::ReasoningTrajectory` for epistemic
//      procedural justice (comparing inclusive vs voice-excluding proceedings reaching the same terminal ruling);
//   6. `hermeneia::lean_bridge` Lean 4 theorem obligation emission.

#pragma once

#include <archeion/fixity/sha256.hpp>
#include <hermeneia/lean_bridge/bridge.hpp>
#include <hermeneia/reasoner/adapters.hpp>
#include <law/facts/facts.hpp>
#include <law/norms/norms.hpp>
#include <law/sources/sources.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace legislation::treaties {

using apodeixis::kernel::Verdict;
using hermeneia::kernel::AdoptionRecord;
using hermeneia::kernel::Assumption;
using hermeneia::kernel::AssumptionKind;
using hermeneia::kernel::Grade;
using hermeneia::kernel::InterpretationPackage;
using hermeneia::kernel::InterpreterKind;
using hermeneia::kernel::ReviewStatus;
using hermeneia::kernel::SourceGrounding;
using hermeneia::kernel::SupportStatus;
using hermeneia::meta::compare_trajectories;
using hermeneia::meta::TrajectoryComparison;
using hermeneia::reasoner::AlignmentClassification;
using hermeneia::reasoner::CechObstructionReport;
using hermeneia::reasoner::DynamicalAttractorReasoner;
using hermeneia::reasoner::DynamicalComparisonReport;
using hermeneia::reasoner::InterpreterComparison;
using hermeneia::reasoner::ProceduralReasoningReport;
using hermeneia::reasoner::ProceduralSystemSpec;
using hermeneia::reasoner::QualitativeSheafReasoner;
using hermeneia::reasoner::SheafGluingReport;
using hermeneia::spaces::AdmittedSpace;
using hermeneia::spaces::admit_space;
using hermeneia::spaces::CarrierFamily;
using hermeneia::spaces::OpenSystemSpec;
using hermeneia::spaces::SemanticSpace;
using kategoria::factorization::FiniteMap;
using kategoria::factorization::FiniteSet;
using kategoria::finite::Index;
using kategoria::procedural::DeterministicSemantics;
using kategoria::procedural::EventQuiver;
using kategoria::procedural::Path;
using kategoria::sheaves::CechCocycle1;
using kategoria::sheaves::CechCover;
using kategoria::sheaves::LocalFamily;
using kategoria::sheaves::Presheaf;
using kategoria::sheaves::Site;

// ---- 1. Authentic Multilingual Treaty Instrument (UNCLOS 1982 Art. 121(3) + VCLT 1969 Arts. 31-33) ------------------------

struct AuthenticText {
  std::string language_code;  // "EN", "FR", "ZH"
  std::string citation;
  std::string text;
  std::string sha256;
};

struct TreatyProvision {
  law::sources::Source source;
  std::string provision_id;
  std::vector<AuthenticText> authentic_texts;
};

inline TreatyProvision unclos_article_121_3() {
  TreatyProvision tp;
  tp.provision_id = "UNCLOS_Art_121_3";
  tp.source.id = "UNCLOS_1982";
  tp.source.title = "United Nations Convention on the Law of the Sea (1982)";
  tp.source.kind = law::sources::Kind::treaty;
  tp.source.from = "1994-11-16";
  tp.source.rank = 1;
  tp.source.parties = {"State_A", "State_B", "State_C", "Philippines", "China", "Japan", "France", "Norway"};

  const std::string en =
      "Rocks which cannot sustain human habitation or economic life of their own "
      "shall have no exclusive economic zone or continental shelf.";
  const std::string fr =
      "Les rochers qui ne se prêtent pas à l'habitation humaine ou à une vie économique propre "
      "n'ont pas de zone économique exclusive ni de plateau continental.";
  const std::string zh =
      "不能维持人类居住或其本身的经济生活的岩礁，不应有专属经济区或大陆架。";

  tp.authentic_texts = {
      {"EN", "UNCLOS Art. 121(3) (English authentic text)", en, archeion::fixity::sha256_hex(en)},
      {"FR", "UNCLOS Art. 121(3) (French authentic text)", fr, archeion::fixity::sha256_hex(fr)},
      {"ZH", "UNCLOS Art. 121(3) (Chinese authentic text)", zh, archeion::fixity::sha256_hex(zh)},
  };
  tp.source.holding = archeion::fixity::sha256_hex(en + "\n" + fr + "\n" + zh);
  return tp;
}

// Build the non-metric Grothendieck site of VCLT Art. 33 authentic texts covering Art. 121(3):
//   Objects: 0: Art121_3 (global reconciled provision), 1: EN, 2: FR, 3: ZH,
//            4: EN_FR (VCLT 33(4) overlap), 5: FR_ZH, 6: EN_ZH.
inline AdmittedSpace build_multilingual_site_space() {
  kategoria::finite::Category C;
  C.name = "VCLT33_UNCLOS121_Site";
  C.objects = {"Art121_3", "EN", "FR", "ZH", "EN_FR", "FR_ZH", "EN_ZH"};
  C.arrows = {
      // 0..6: identities
      {"id_U", 0, 0}, {"id_EN", 1, 1}, {"id_FR", 2, 2}, {"id_ZH", 3, 3},
      {"id_EF", 4, 4}, {"id_FZ", 5, 5}, {"id_EZ", 6, 6},
      // 7..9: cover inclusions into Art121_3
      {"i_EN", 1, 0}, {"i_FR", 2, 0}, {"i_ZH", 3, 0},
      // 10..15: pairwise overlap projections
      {"p_EF_E", 4, 1}, {"p_EF_F", 4, 2},
      {"p_FZ_F", 5, 2}, {"p_FZ_Z", 5, 3},
      {"p_EZ_E", 6, 1}, {"p_EZ_Z", 6, 3},
      // 16..18: composite inclusions from overlaps to Art121_3
      {"i_EF", 4, 0}, {"i_FZ", 5, 0}, {"i_EZ", 6, 0},
  };
  C.identity = {0, 1, 2, 3, 4, 5, 6};
  const std::size_t m = C.arrows.size();
  C.table.assign(m * m, kategoria::finite::none);
  auto comp = [&](Index g, Index f, Index gf) { C.table[g * m + f] = gf; };
  for (Index f = 0; f < m; f++) {
    comp(f, C.identity[C.dom(f)], f);
    comp(C.identity[C.cod(f)], f, f);
  }
  comp(7, 10, 16);  // i_EN ∘ p_EF_E = i_EF
  comp(8, 11, 16);  // i_FR ∘ p_EF_F = i_EF
  comp(8, 12, 17);  // i_FR ∘ p_FZ_F = i_FZ
  comp(9, 13, 17);  // i_ZH ∘ p_FZ_Z = i_FZ
  comp(7, 14, 18);  // i_EN ∘ p_EZ_E = i_EZ
  comp(9, 15, 18);  // i_ZH ∘ p_EZ_Z = i_EZ

  Site site{"VCLT33_AuthenticCover", C, {{"EN_FR_ZH_cover", 0, {7, 8, 9}}}};

  SemanticSpace sp;
  sp.id = "unclos_vclt33_multilingual_site";
  sp.family = CarrierFamily::site_sheaf;
  sp.category_spec.name = "VCLT33_SiteSpace";
  sp.category_spec.category = C;
  sp.category_spec.capabilities.site_sheaf = true;  // Strictly non-metric!
  sp.category_spec.site = site;
  return admit_space(sp);
}

// Presheaf of local statutory classifications on each authentic text patch and overlap:
// Sections at every object: {0: "rock_no_eez", 1: "full_island_eez"}.
inline Presheaf build_unclos_reading_presheaf() {
  Presheaf P;
  P.name = "UNCLOS121_LocalClassifications";
  const std::vector<std::string> sec = {"rock_no_eez", "full_island_eez"};
  P.sections.assign(7, sec);
  P.restrict.assign(19, {0, 1});
  return P;
}

// ---- 2. Concrete Maritime Feature Archetypes & Normative Subsumption (`law::facts` + `law::norms`) ------------------------

struct FeatureProfile {
  std::string id;
  std::string name;
  bool naturally_formed_above_high_tide = true;
  bool perennial_fresh_water = false;
  bool permanent_community = false;
  bool historic_artisanal_fishery = false;
  bool artificially_reclaimed = false;
  bool externally_resupplied_outpost = false;
};

inline std::vector<FeatureProfile> canonical_maritime_features() {
  return {
      {"barren_reef", "Barren High-Tide Volcanic Reef", true, false, false, false, false, false},
      {"artisanal_islet", "Natural Islet with Rainwater & Historic Artisanal Fishery", true, false, false, true, false, false},
      {"reclaimed_outpost", "Artificially Reclaimed Shoal with Externally Resupplied Outpost", false, false, false, false, true, true},
      {"inhabited_island", "Naturally Formed Island with Perennial Springs & Permanent Community", true, true, true, true, false, false},
  };
}

inline law::facts::Record feature_to_record(const FeatureProfile& fp) {
  law::facts::Record rec;
  rec.proceeding = "UNCLOS_Art_121_3:" + fp.id;
  auto add_fact = [&](const std::string& id, const std::string& text, bool holds) {
    if (!holds) return;
    auto f = law::facts::fact(id, text);
    f.standing = law::facts::Standing::found;
    f.role = law::facts::Role::ultimate;
    rec.facts.push_back(std::move(f));
  };
  add_fact("natural_high_tide", "naturally formed area of land surrounded by water above high tide", fp.naturally_formed_above_high_tide);
  add_fact("perennial_fresh_water", "perennial natural fresh water capacity", fp.perennial_fresh_water);
  add_fact("permanent_community", "stable multigenerational civilian community", fp.permanent_community);
  add_fact("artisanal_fishery", "historic self-reliant artisanal fishery and local resource use", fp.historic_artisanal_fishery);
  add_fact("artificially_reclaimed", "modified by artificial land reclamation", fp.artificially_reclaimed);
  add_fact("external_resupply_only", "human presence sustained solely by external resupply", fp.externally_resupplied_outpost);
  return rec;
}

// Baseline UNCLOS Article 121(3) open-norm model capturing the genuine doctrinal disputes as open terms:
//   - `connective_or`: `tribunal_functional` (requires natural capacity for stable community OR autonomous non-extractive economy;
//                       seasonal artisanal fishery alone does NOT suffice) vs `disjunctive_textual` (artisanal fishery suffices as
//                       economic life of its own).
//   - `reclamation_rule`: `natural_condition` (artificial reclamation cannot upgrade a rock) vs `effective_occupation` (some
//                          state practice claims human outpost presence counts).
inline law::norms::Norms unclos_baseline_norms() {
  law::norms::Norms n;
  const auto tp = unclos_article_121_3();
  n.sources.push_back(tp.source);

  n.terms = {
      {"connective_or", {"tribunal_functional", "disjunctive_textual"}},
      {"reclamation_rule", {"natural_condition", "effective_occupation"}},
  };

  // Counts-as links mapping concrete feature facts under rival interpretive readings to Art. 121 elements:
  n.counts = {
      {"c_hab_perm", "permanent_community", "connective_or", "tribunal_functional", "human_habitation"},
      {"c_hab_perm_d", "permanent_community", "connective_or", "disjunctive_textual", "human_habitation"},
      {"c_econ_perm", "perennial_fresh_water", "connective_or", "tribunal_functional", "economic_life_own"},
      {"c_econ_art_d", "artisanal_fishery", "connective_or", "disjunctive_textual", "economic_life_own"},
      {"c_outpost_occ", "external_resupply_only", "reclamation_rule", "effective_occupation", "outpost_claimed_habitation"},
  };

  // Defeasible treaty rules:
  n.rules = {
      {"r_121_hab", "UNCLOS_1982", {"natural_high_tide", "human_habitation"}, "generates_eez"},
      {"r_121_econ", "UNCLOS_1982", {"natural_high_tide", "economic_life_own"}, "generates_eez"},
      {"r_outpost", "UNCLOS_1982", {"artificially_reclaimed", "outpost_claimed_habitation"}, "generates_eez"},
  };

  // Natural-condition exclusion exception: under natural_condition reading, artificial reclamation defeats r_outpost.
  n.exceptions = {
      {"exc_artificial", "r_outpost", {"artificially_reclaimed", "[reclamation_rule=natural_condition]"}},
  };
  return n;
}

struct FeatureNormativeAssessment {
  std::string feature_id;
  std::string eez_standing;    // "clear" | "arguable" | "untenable"
  std::string support_label;   // ATMS label showing exact readings under which generates_eez holds
  SupportStatus support_status = SupportStatus::no_support;
  bool tribunal_reading_eez = false;
  bool disjunctive_reading_eez = false;
  bool state_practice_reading_eez = false;
};

inline FeatureNormativeAssessment evaluate_feature_norms(const FeatureProfile& fp, const law::norms::Norms& norms) {
  FeatureNormativeAssessment out;
  out.feature_id = fp.id;
  const auto rec = feature_to_record(fp);
  const auto kase = law::norms::subsume(rec, norms, {"generates_eez"});
  const auto ev = apodeixis::interpretation::evaluate(kase);
  if (!ev.answers.empty()) {
    const auto& ans = ev.answers[0];
    out.eez_standing = std::string(apodeixis::interpretation::word(ans.classification));
    out.support_label = std::string(ans.verdict.piece("label"));
  } else {
    out.eez_standing = "untenable";
  }

  // Evaluate under each of the 3 named doctrinal reading combinations to compute exact 4-valued SupportStatus:
  auto eval_fixed = [&](const std::string& conn, const std::string& recl) -> bool {
    law::norms::Norms fixed = norms;
    for (auto& t : fixed.terms) {
      if (t.name == "connective_or" && std::find(t.readings.begin(), t.readings.end(), conn) != t.readings.end()) {
        t.readings = {conn};
      } else if (t.name == "reclamation_rule" && std::find(t.readings.begin(), t.readings.end(), recl) != t.readings.end()) {
        t.readings = {recl};
      }
    }
    const auto fk = law::norms::subsume(rec, fixed, {"generates_eez"});
    const auto fe = apodeixis::interpretation::evaluate(fk);
    return !fe.answers.empty() && fe.answers[0].classification == apodeixis::interpretation::Class::clear;
  };

  out.tribunal_reading_eez = eval_fixed("tribunal_functional", "natural_condition");
  out.disjunctive_reading_eez = eval_fixed("disjunctive_textual", "natural_condition");
  out.state_practice_reading_eez = eval_fixed("disjunctive_textual", "effective_occupation");

  const std::vector<bool> branches = {out.tribunal_reading_eez, out.disjunctive_reading_eez, out.state_practice_reading_eez};
  out.support_status = hermeneia::kernel::evaluate_support_status(branches, [](bool b) { return b; });
  return out;
}

// ---- 3. Three Rival 7-Component Interpretation Packages (with strictly separated AdoptionRecords) -------------------------

inline std::vector<InterpretationPackage> build_unclos_rival_packages() {
  const auto tp = unclos_article_121_3();
  std::vector<SourceGrounding> groundings;
  for (const auto& at : tp.authentic_texts) {
    groundings.push_back({tp.source.id, at.citation, "1982", at.sha256, "1994-11-16"});
  }

  // Package 1: 2016 Annex VII Arbitral Tribunal Qualitative Natural-Capacity Reading
  InterpretationPackage pkg_tribunal;
  pkg_tribunal.package_id = "unclos_121_3_tribunal_2016";
  pkg_tribunal.space_id = "unclos_vclt33_multilingual_site";
  pkg_tribunal.grounding = groundings;
  pkg_tribunal.candidate_reading = "tribunal_functional+natural_condition";
  pkg_tribunal.retained_rivals = {"disjunctive_textual+natural_condition", "disjunctive_textual+effective_occupation"};
  pkg_tribunal.true_means = "Feature generates an Exclusive Economic Zone and continental shelf under UNCLOS Art. 121.";
  pkg_tribunal.assumptions = {
      {"asm_nat_cap", "Capacity is assessed objectively in the feature's natural, unmodified condition.",
       "artificially_reclaimed → ¬natural_capacity", AssumptionKind::normative, "PCA_2013_19_para_508"},
      {"asm_stable_comm", "Human habitation requires a stable community of people, not transient personnel or seasonal camps.",
       "artisanal_fishery → ¬human_habitation", AssumptionKind::disputed, "PCA_2013_19_para_542"},
  };
  pkg_tribunal.provenance = {"PCA_AnnexVII_Tribunal_2016", InterpreterKind::panel, "Award_2016-07-12", Grade::B, {"UNCLOS_1982", "VCLT_1969"}};
  pkg_tribunal.review_status = ReviewStatus::reviewed;
  // Separate institutional AdoptionRecord: bound to the 2016 arbitration scope, NOT universal erga omnes consent!
  pkg_tribunal.adoption = AdoptionRecord{
      "PCA Annex VII Arbitral Tribunal",
      "South China Sea Arbitration (Philippines v. China), inter partes",
      "2016-07-12",
      "VCLT Art. 31 textual, contextual, and object-and-purpose synthesis excluding artificial modification"};

  // Package 2: Strict Textual Disjunctive Capacity Reading
  InterpretationPackage pkg_disj;
  pkg_disj.package_id = "unclos_121_3_textual_disjunctive";
  pkg_disj.space_id = "unclos_vclt33_multilingual_site";
  pkg_disj.grounding = groundings;
  pkg_disj.candidate_reading = "disjunctive_textual+natural_condition";
  pkg_disj.retained_rivals = {"tribunal_functional+natural_condition"};
  pkg_disj.true_means = "Feature generates an Exclusive Economic Zone and continental shelf under UNCLOS Art. 121.";
  pkg_disj.assumptions = {
      {"asm_or_disj", "The English 'or', French 'ou', and Chinese '或' carry strictly disjunctive force: economic life suffices alone.",
       "artisanal_fishery → economic_life_own", AssumptionKind::disputed, "VCLT_Art_31_1"},
      {"asm_nat_cap", "Artificial reclamation cannot convert a low-tide elevation or rock into an island.",
       "artificially_reclaimed → ¬natural_capacity", AssumptionKind::normative, "UNCLOS_Art_60_8"},
  };
  pkg_disj.provenance = {"doctrinal_textualist_panel", InterpreterKind::human, "v1.0", Grade::B, {"UNCLOS_1982", "VCLT_1969"}};
  pkg_disj.review_status = ReviewStatus::under_review;

  // Package 3: Subsequent State Practice Reading (VCLT Art. 31(3)(b))
  InterpretationPackage pkg_prac;
  pkg_prac.package_id = "unclos_121_3_subsequent_practice";
  pkg_prac.space_id = "unclos_vclt33_multilingual_site";
  pkg_prac.grounding = groundings;
  pkg_prac.candidate_reading = "disjunctive_textual+effective_occupation";
  pkg_prac.retained_rivals = {"tribunal_functional+natural_condition", "disjunctive_textual+natural_condition"};
  pkg_prac.true_means = "Feature generates an Exclusive Economic Zone and continental shelf under UNCLOS Art. 121.";
  pkg_prac.assumptions = {
      {"asm_state_prac", "State practice claiming EEZs around small staffed maritime features establishes subsequent practice under VCLT Art. 31(3)(b).",
       "external_resupply_only → outpost_claimed_habitation", AssumptionKind::disputed, "VCLT_Art_31_3_b"},
  };
  pkg_prac.provenance = {"comparative_state_practice_survey", InterpreterKind::human, "v1.0", Grade::C, {"UNCLOS_1982", "VCLT_1969"}};
  pkg_prac.review_status = ReviewStatus::submitted;

  return {pkg_tribunal, pkg_disj, pkg_prac};
}

// ---- 4. Procedural Evidence Record System (Noncommutativity, H/~ Refinement, Joint Realisable Archive) --------------------

// Concrete maritime registry histories H = {0: natural_islet, 1: surveyed_natural_islet,
//                                           2: reclaimed_unsurveyed, 3: surveyed_then_reclaimed}
// Generating procedures:
//   - `natural_survey` (f): inspects current physical morphology (preserves natural capacity iff surveyed BEFORE reclamation!).
//       f(0) = 1, f(1) = 1, f(2) = 2 (baseline obscured!), f(3) = 3.
//   - `reclaim_feature` (g): alters feature physically by reclamation.
//       g(0) = 2, g(1) = 3, g(2) = 2, g(3) = 3.
// Observe: g(f(0)) = g(1) = 3 (surveyed_then_reclaimed, baseline preserved!)
//          f(g(0)) = f(2) = 2 (reclaimed_unsurveyed, baseline lost!) => NONCOMMUTATIVE!
// Coarse coastal registry q : H -> {R0: "present_outpost_absent", R1: "present_outpost_built"} collapses (0,1)->0 and (2,3)->1.
// Observe q(h0)=q(h1)=R0, yet under natural_survey vs Tribunal readout: h2 and h3 both map to R1, yet Tribunal reading
// distinguishes h3 (natural baseline proved before reclamation -> island/artisanal) from h2 (baseline obscured -> rock)!
inline ProceduralSystemSpec build_unclos_procedural_spec() {
  FiniteSet H{"MaritimeHistories", {"h0_natural_raw", "h1_natural_surveyed", "h2_reclaimed_blind", "h3_surveyed_then_reclaimed"}};
  FiniteMap f_survey{"natural_survey", H, H, {1, 1, 2, 3}};
  FiniteMap g_reclaim{"reclaim_feature", H, H, {2, 3, 2, 3}};
  // Coarse registry collapses {h0, h1} -> "unmodified_file" (0), {h2, h3} -> "modified_file" (1).
  // Wait: check update commutation with `reclaim_feature` (g):
  //   Actually let's make coarse registry collapse {h0, h2} -> "no_baseline_survey" (0) and {h1, h3} -> "baseline_survey_on_file" (1)?
  //   Let's check `q(h0)=0, q(h2)=0` under `natural_survey` (f): f(h0)=h1 (q=1) ≠ f(h2)=h2 (q=0) => update commutation FAILS!
  //   AND under `r_tribunal` (requires proven natural baseline AND non-reclaimed or preserved natural capacity):
  //     h0 -> rock_unproven (0), h1 -> island_natural (1), h2 -> rock_obscured (0), h3 -> island_natural (1)
  //   AND under `r_effective_occ` (counts any built outpost or natural island):
  //     h0 -> rock (0), h1 -> island (1), h2 -> island (1), h3 -> island (1)
  //   Joint realisable archive of (r_tribunal, r_effective_occ): {(0,0), (0,1), (1,1)} — 3 of 4 Cartesian pairs!
  //   (The pair (tribunal=island, effective_occ=rock) has NO concrete witness!)
  FiniteSet R{"CoarseRegistry", {"R0_no_baseline_survey", "R1_baseline_on_file"}};
  FiniteMap q_coarse{"q_coarse_registry", H, R, {0, 1, 0, 1}};

  FiniteSet VerdictSet{"EEZStatus", {"rock_no_eez", "full_island_eez"}};
  FiniteMap r_tribunal{"r_tribunal_2016", H, VerdictSet, {0, 1, 0, 1}};
  FiniteMap r_effective_occ{"r_effective_occ", H, VerdictSet, {0, 1, 1, 1}};

  ProceduralSystemSpec spec;
  spec.name = "UNCLOS_Survey_Reclamation_Procedure";
  spec.quiver = EventQuiver{"MaritimeEvidenceQ", {"Dossier"}, {{"natural_survey", 0, 0}, {"reclaim_feature", 0, 0}}};
  spec.semantics = DeterministicSemantics{"I_maritime", {H}, {f_survey, g_reclaim}};
  spec.left_path = Path{"reclaim_after_survey", 0, 0, {0, 1}};   // survey first, then reclaim -> h3
  spec.right_path = Path{"survey_after_reclaim", 0, 0, {1, 0}};  // reclaim first, then survey -> h2
  spec.record_quotient = q_coarse;
  spec.concrete_updates = {f_survey, g_reclaim};
  spec.primary_readout = r_tribunal;
  spec.rival_readout = r_effective_occ;
  spec.max_trajectory_steps = 3;
  return spec;
}

// ---- 5. Epistemic Procedural Justice Dynamical Model (VCLT Art. 31-33 Consultation & Voice Inclusion) ---------------------

inline AdmittedSpace build_vclt_deliberation_dynamics_space() {
  // Coupled open dynamical interpreter modelling an international tribunal/commission applying VCLT Arts. 31-33:
  //   Z = {0: vclt_open_docket, 1: technocratic_lockin, 2: inclusive_deliberation, 3: inclusive_rock_ruling}
  //   U = {0: textual_threshold_only, 1: voice_artisanal_fishers, 2: voice_historical_community, 3: geomorphology_report}
  //   - In `technocratic_lockin` (1), `voice_artisanal_fishers` and `voice_historical_community` are FILTERED/BLOCKED,
  //     and the tribunal lands in `rock_no_eez`.
  //   - In `inclusive_deliberation` (2), consulting artisanal fishers & historical community FIRST opens the
  //     `artisanal_stewardship_or_eez` reading; OR receiving `geomorphology_report` first transitions to `inclusive_rock_ruling` (3),
  //     which STILL consults `voice_artisanal_fishers` on the record before concluding `rock_no_eez`!
  OpenSystemSpec sys;
  sys.name = "VCLT31_Deliberation_Dynamics";
  sys.internal_states = {"vclt_open_docket", "technocratic_lockin", "inclusive_deliberation", "inclusive_rock_ruling"};
  sys.inputs = {"textual_threshold_only", "voice_artisanal_fishers", "voice_historical_community", "geomorphology_report"};
  sys.observations = {"obs_open", "obs_rock", "obs_island_or_stewardship"};
  sys.semantic_elements = {"undetermined", "rock_no_eez", "full_island_eez"};
  sys.transition = {
      /* 0 vclt_open_docket       */ {{1}, {2}, {2}, {3}},
      /* 1 technocratic_lockin    */ {{1}, {1}, {1}, {1}},
      /* 2 inclusive_deliberation */ {{2}, {2}, {2}, {2}},
      /* 3 inclusive_rock_ruling  */ {{3}, {3}, {3}, {3}},
  };
  sys.observe = {{0}, {1}, {2}, {1}};
  sys.adapter = {{0}, {1}, {2}};

  SemanticSpace sp;
  sp.id = "unclos_vclt_deliberation_dynamics";
  sp.family = CarrierFamily::open_dynamical;
  sp.category_spec.name = "VCLTDeliberationDyn";
  sp.category_spec.category = kategoria::finite::discrete({"Tribunal"}, "VCLTDeliberationDyn");
  sp.category_spec.capabilities.open_dynamical = true;  // Strictly non-metric!
  sp.open_system = sys;
  return admit_space(sp);
}

// ---- 6. End-to-End UNCLOS Art. 121(3) Juridical Reasoning Bundle ----------------------------------------------------------

struct UnclosJuridicalReport {
  Verdict treaty_binding_verdict;
  law::sources::Custom subsequent_practice_custom;
  std::vector<FeatureNormativeAssessment> feature_assessments;
  std::vector<InterpretationPackage> rival_packages;
  InterpreterComparison tribunal_vs_disjunctive_alignment;
  SheafGluingReport consensus_gluing_island;
  SheafGluingReport obstruction_gluing_islet;
  CechObstructionReport four_forum_cech_obstruction;
  ProceduralReasoningReport procedural_evidence_report;
  DynamicalComparisonReport epistemic_bifurcation_report;
  DynamicalComparisonReport epistemic_voice_silencing_report;
  hermeneia::lean_bridge::ExportedPackageObligation lean_obligation;
};

inline UnclosJuridicalReport run_unclos_juridical_study() {
  UnclosJuridicalReport rep;
  const auto tp = unclos_article_121_3();

  // 1. Source binding & customary subsequent-practice check (`law::sources`).
  rep.treaty_binding_verdict = law::sources::binds(tp.source, "Philippines", "2016-07-12");
  const std::set<std::string> concerned = {"State_A", "State_B", "State_C", "Japan", "Philippines", "Norway"};
  const std::vector<law::sources::Practice> practices = {
      {"State_A", "2008-01-01", true, true, false},
      {"State_B", "2010-05-01", true, false, false},  // usage without opinio juris
      {"State_C", "2012-03-01", false, false, false}, // non-conforming
      {"Japan", "2009-04-01", true, true, false},
      {"Philippines", "2013-01-22", false, false, true},  // persistent objector to artificial-outpost EEZ!
  };
  rep.subsequent_practice_custom = law::sources::identify(practices, concerned, {0.6, 0.8, 0.6}, "2015-01-01");

  // 2. Normative subsumption across all 4 maritime feature profiles (`law::norms` + `apodeixis`).
  const auto norms = unclos_baseline_norms();
  for (const auto& fp : canonical_maritime_features()) {
    rep.feature_assessments.push_back(evaluate_feature_norms(fp, norms));
  }

  // 3. Rival 7-component interpretation packages & categorical incommensurability comparison.
  rep.rival_packages = build_unclos_rival_packages();
  {
    const auto pt = kategoria::finite::discrete({"Art121_3_artisanal_islet"}, "Query");
    SemanticSpace status_sp;
    status_sp.id = "unclos_status_discrete";
    status_sp.category_spec.name = "MaritimeStatus";
    status_sp.category_spec.category = kategoria::finite::discrete({"rock_no_eez", "full_island_eez"}, "MaritimeStatus");
    const auto adm_status = admit_space(status_sp);
    const kategoria::functors::Functor F_trib{"Tribunal2016", {0}, {0}};
    const kategoria::functors::Functor F_disj{"TextualDisjunctive", {1}, {1}};
    rep.tribunal_vs_disjunctive_alignment = hermeneia::reasoner::compare_interpreters(pt, adm_status, F_trib, F_disj);
  }

  // 4. Multilingual VCLT Art. 33 Grothendieck site sheaf gluing & 4-forum Čech H¹ obstruction.
  const auto adm_site = build_multilingual_site_space();
  const auto P = build_unclos_reading_presheaf();
  QualitativeSheafReasoner sheaf_reasoner;
  // On inhabited_island: EN=island(1), FR=island(1), ZH=island(1) -> glues uniquely!
  rep.consensus_gluing_island = sheaf_reasoner.evaluate_local_gluing(adm_site, P, LocalFamily{0, {1, 1, 1}});
  // On artisanal_islet: EN=rock(0), FR=island(1), ZH=island(1) -> overlap_mismatch on EN_FR and EN_ZH!
  rep.obstruction_gluing_islet = sheaf_reasoner.evaluate_local_gluing(adm_site, P, LocalFamily{0, {0, 1, 1}});
  // 4-forum Čech H¹ nerve (EN, FR, ZH, RegionalTribunal): non-zero holonomy cycle!
  CechCover nerve{"UNCLOS121_FourForumNerve", {"EN", "FR", "ZH", "RegionalTribunal"}, {{0, 1}, {1, 2}, {2, 3}, {0, 3}}};
  CechCocycle1 twist{{0, 0, 1, 0}, 0};
  rep.four_forum_cech_obstruction = sheaf_reasoner.evaluate_cech_h1(adm_site, nerve, twist);

  // 5. Procedural evidence noncommutativity, update commutation failure, coarsest stable refinement H/~, joint archive.
  {
    SemanticSpace rel_sp;
    rel_sp.id = "unclos_procedural_rel";
    rel_sp.family = CarrierFamily::relational_rel;
    rel_sp.category_spec.name = "MaritimeRel";
    rel_sp.category_spec.category = kategoria::finite::discrete({"Dossier"}, "MaritimeRel");
    rel_sp.category_spec.capabilities.relational = true;
    const auto adm_rel = admit_space(rel_sp);
    const auto pspec = build_unclos_procedural_spec();
    hermeneia::reasoner::RelationalProceduralReasoner proc_reasoner(pspec);
    rep.procedural_evidence_report = proc_reasoner.analyze(adm_rel, pspec, 0);
  }

  // 6. Epistemic procedural justice via DynamicalAttractorReasoner:
  //   - Bifurcation: [textual_threshold_only, voice_artisanal_fishers] -> rock_no_eez vs
  //                  [voice_artisanal_fishers, textual_threshold_only] -> full_island_eez
  //   - Voice silencing with SAME terminal ruling (`rock_no_eez`):
  //     Left:  [textual_threshold_only, voice_artisanal_fishers] (technocratic_lockin BLOCKS voice_artisanal_fishers!)
  //     Right: [geomorphology_report, voice_artisanal_fishers]   (inclusive_rock_ruling CONSULTS voice_artisanal_fishers!)
  {
    const auto adm_dyn = build_vclt_deliberation_dynamics_space();
    DynamicalAttractorReasoner dyn;
    dyn.mark_channel_filter(1, "voice_artisanal_fishers");
    dyn.mark_channel_filter(1, "voice_historical_community");
    rep.epistemic_bifurcation_report = dyn.compare_trajectories_dynamics(adm_dyn, 0, {0, 1}, 0, {1, 0});
    rep.epistemic_voice_silencing_report = dyn.compare_trajectories_dynamics(adm_dyn, 0, {0, 1}, 0, {3, 1});
  }

  // 7. Lean 4 proof obligation emission from the Tribunal interpretation package.
  const auto seq = apodeixis::syntax::parse_sequent("artificially_reclaimed ⊢ ¬natural_capacity");
  rep.lean_obligation = hermeneia::lean_bridge::export_package_obligation(
      rep.rival_packages[0],
      seq.sequent,
      "unclos_121_artificial_reclamation_excluded",
      hermeneia::lean_bridge::ExportMode::explicit_hypotheses,
      "by tauto");

  return rep;
}

}  // namespace legislation::treaties
