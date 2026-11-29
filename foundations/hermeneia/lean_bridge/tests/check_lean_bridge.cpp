// Checks of hermeneia::lean_bridge: exporting InterpretationPackage explicit assumptions to Lean 4 (hypothesis and
// tagged-axiom modes) and auditing Lean 4 certificates (clean pass, undeclared axiom rejection, sorryAx feedback).

#include <hermeneia/lean_bridge/bridge.hpp>

#include <calx/verification/check.hpp>

using namespace hermeneia;
using namespace hermeneia::lean_bridge;

int main() {
  calx::verification::Suite s;

  kernel::InterpretationPackage pkg;
  pkg.package_id = "vclt_reading_1";
  pkg.space_id = "nonmetric_poset";
  pkg.candidate_reading = "strict_rock";
  pkg.provenance = {"tribunal_panel", kernel::InterpreterKind::panel, "2016", kernel::Grade::B, {"unclos_121_3"}};
  pkg.assumptions.push_back({"a_hab", "human habitation required", "[hab=strict] → rock", kernel::AssumptionKind::normative, "unclos_121_3"});
  pkg.assumptions.push_back({"a_choice", "strict reading selected", "[hab=strict]", kernel::AssumptionKind::stipulated, "vclt_31"});

  const auto goal = apodeixis::syntax::sequent("⊢ rock");

  // 1. Explicit hypothesis mode exports zero custom axioms.
  const auto exp_hyp = export_package_obligation(pkg, goal, "rock_follows", ExportMode::explicit_hypotheses);
  s.require("hypothesis mode exports Lean file importing Noetarium with zero custom axioms",
            exp_hyp.declared_axioms.empty() &&
            exp_hyp.lean_source.find("import Noetarium") != std::string::npos &&
            exp_hyp.lean_source.find("(h_a_hab :") != std::string::npos);

  // 2. Tagged axiom mode registers explicit axioms and passes audit when only those appear.
  const auto exp_ax = export_package_obligation(pkg, goal, "rock_follows_ax", ExportMode::tagged_axioms);
  s.require("tagged axiom mode registers package assumption axioms",
            exp_ax.declared_axioms.count("Noetarium.Audit.vclt_reading_1.interp_a_hab") == 1 &&
            exp_ax.declared_axioms.count("Noetarium.Audit.vclt_reading_1.interp_a_choice") == 1);

  const auto ok_audit = audit_lean_result(
      exp_ax, 0,
      "'" + exp_ax.theorem_name + "' depends on axioms: [propext, Noetarium.Audit.vclt_reading_1.interp_a_hab, Noetarium.Audit.vclt_reading_1.interp_a_choice]\n");
  s.require("audit passes when Lean depends only on standard + declared package axioms",
            ok_audit.verdict.holds() && ok_audit.feedback.empty() && ok_audit.verdict.piece("package_digest").size() == 64);

  // 3. Undeclared axiom produces fails verdict and unverified_axiom feedback!
  const auto bad_audit = audit_lean_result(
      exp_ax, 0,
      "'" + exp_ax.theorem_name + "' depends on axioms: [propext, Secret.hidden_bias]\n");
  s.require("undeclared axiom rejected with unverified_axiom feedback",
            bad_audit.verdict.fails() && bad_audit.feedback.size() == 1 &&
            bad_audit.feedback.items[0].kind == kernel::FeedbackKind::unverified_axiom);

  // 4. sorryAx produces undecided verdict and feedback!
  const auto sorry_audit = audit_lean_result(
      exp_ax, 0,
      "'" + exp_ax.theorem_name + "' depends on axioms: [sorryAx]\n");
  s.require("sorryAx rejected with undecided verdict and feedback",
            sorry_audit.verdict.undecided() && sorry_audit.feedback.size() == 1);

  return s.done();
}
