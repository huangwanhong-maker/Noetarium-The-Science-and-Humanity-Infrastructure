// Checks of hermeneia::kernel: 7-component InterpretationPackage validation, neural LLM grade-C enforcement,
// deterministic SHA-256 fixity sealing via archeion, kategoria Verdict lifting, and FeedbackReport composition.

#include <hermeneia/kernel/package.hpp>

#include <calx/verification/check.hpp>

using namespace hermeneia::kernel;

int main() {
  calx::verification::Suite s;

  InterpretationPackage pkg;
  pkg.package_id = "pkg_01";
  pkg.space_id = "poset_space";
  pkg.grounding.push_back({"src_1", "clause 1(a)", "v1", archeion::fixity::sha256_hex("text"), "2026-11-29"});
  pkg.candidate_reading = "broad";
  pkg.retained_rivals = {"narrow"};
  pkg.reconstruction.push_back({"dependency", "present", "party_A", "src_1"});
  pkg.assumptions.push_back({"a1", "reading broad applies", "[term=broad]", AssumptionKind::stipulated, "src_1"});
  pkg.provenance = {"human_jurist", InterpreterKind::human, "1.0", Grade::B, {"src_1"}};
  pkg.obligations.push_back({"obl_1", "deductive", "check consequence", {}});

  const auto vp = validate_package(pkg);
  s.require("well-formed 7-component package validates with SHA-256 digest",
            vp.holds() && vp.piece("digest").size() == 64);

  const std::string d1 = package_digest(pkg);
  pkg.candidate_reading = "narrow";
  const std::string d2 = package_digest(pkg);
  s.require("altering candidate_reading changes SHA-256 fixity digest", d1 != d2);

  // Epistemic guard: neural_llm claiming Grade A or B MUST be refused.
  InterpretationPackage llm_bad = pkg;
  llm_bad.provenance.kind = InterpreterKind::neural_llm;
  llm_bad.provenance.grade = Grade::A;
  s.require("neural_llm package claiming grade A is refused", validate_package(llm_bad).fails());

  llm_bad.provenance.grade = Grade::C;
  s.require("neural_llm package carrying grade C is admitted", validate_package(llm_bad).holds());

  // Lifting kategoria verdict preserves status and evidence.
  const auto kv = kategoria::kernel::Verdict::no("commutes", "differs at a").with("at", "a");
  const auto lv = lift_verdict(kv);
  s.require("lifted kategoria verdict preserves failure status and evidence", lv.fails() && lv.piece("at") == "a");

  FeedbackReport r1, r2;
  r1.add({FeedbackKind::gluing_obstruction, "U_AB", "mismatch", "broad != narrow", "refine context"});
  r2.add({FeedbackKind::spurious_trajectory, "T_rel", "spurious path", "0 -> 0 -> 1", "retain extra feature"});
  r1.merge(r2);
  s.require("feedback report merges items cleanly", r1.size() == 2 && r1.items[1].kind == FeedbackKind::spurious_trajectory);

  // Adoption record separation & validation.
  InterpretationPackage bad_adopt = pkg;
  bad_adopt.adoption = AdoptionRecord{"", "case_7", "2026-11-29", "missing authority"};
  s.require("adoption record lacking authority is refused", validate_package(bad_adopt).fails());
  bad_adopt.adoption->authority = "Tribunal Panel A";
  s.require("valid adoption record passes and alters package digest",
            validate_package(bad_adopt).holds() && package_digest(bad_adopt) != package_digest(pkg));

  // 4-valued SupportStatus & RelationReport distinguish empty support from supported rule gaps!
  const std::vector<int> empty_sup;
  const std::vector<int> mix_sup = {0, 1};
  s.require("empty support yields noSupport (never vacuous onlyTrue)",
            evaluate_support_status(empty_sup, [](int x) { return x > 0; }) == SupportStatus::no_support);
  s.require("mixed support yields both",
            evaluate_support_status(mix_sup, [](int x) { return x > 0; }) == SupportStatus::both);
  const auto rep_gap = query_relation<int, std::string>(
      {0, 1}, [](int x) -> std::vector<std::string> { return x == 1 ? std::vector<std::string>{"admit"} : std::vector<std::string>{}; });
  const auto rep_empty = query_relation<int, std::string>(
      {}, [](int) -> std::vector<std::string> { return {}; });
  s.require("RelationReport distinguishes supported rule gap from empty support",
            rep_gap.has_support() && rep_gap.has_gaps() && rep_gap.gaps == std::vector<int>{0} &&
            rep_gap.possible == std::vector<std::string>{"admit"} &&
            !rep_empty.has_support() && !rep_empty.has_gaps());

  return s.done();
}
