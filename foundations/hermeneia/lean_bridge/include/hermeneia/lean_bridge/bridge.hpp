// Pure Lean 4 bridge for hermeneia (hermeneia::lean_bridge):
//   - Exports InterpretationPackage assumptions, semantic space declarations, and factorization/Lipschitz obligations
//     into Lean 4 source files importing `Noetarium`.
//   - Ingests Lean 4 kernel certificates via `apodeixis::lean::parse_certificate` and converts any compiler error,
//     `sorryAx`, or undeclared custom axiom into structured `hermeneia::kernel::FeedbackItem`s.

#pragma once

#include <apodeixis/lean/certificate.hpp>
#include <apodeixis/lean/export.hpp>
#include <hermeneia/kernel/package.hpp>
#include <hermeneia/reasoner/framework.hpp>
#include <kategoria/lean/export.hpp>

#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace hermeneia::lean_bridge {

using apodeixis::lean::Certificate;
using apodeixis::lean::ExportMode;
using apodeixis::lean::TaggedAssumption;
using kernel::FeedbackItem;
using kernel::FeedbackKind;
using kernel::FeedbackReport;
using kernel::InterpretationPackage;
using kernel::Verdict;
using spaces::AdmittedSpace;

struct ExportedPackageObligation {
  std::string lean_source;
  std::string theorem_name;
  std::set<std::string> declared_axioms;
  std::string package_digest;
};

// Export an InterpretationPackage's explicit assumptions and a propositional/reading sequent goal into a Lean 4
// verification module importing `Noetarium`, ready for execution by `science.lean.check_source`.
inline ExportedPackageObligation export_package_obligation(
    const InterpretationPackage& pkg,
    const apodeixis::syntax::Sequent& goal,
    const std::string& theorem_name = "package_conclusion",
    ExportMode mode = ExportMode::explicit_hypotheses,
    const std::string& proof_script = "by tauto") {
  std::vector<TaggedAssumption> assumptions;
  for (const auto& a : pkg.assumptions) {
    if (a.formal_formula.empty()) continue;
    const auto parsed = apodeixis::syntax::parse_formula(a.formal_formula);
    if (!parsed.ok) continue;
    assumptions.push_back({
        a.id,
        parsed.formula,
        pkg.provenance.interpreter_id,
        a.source_id.empty() ? pkg.package_id : a.source_id,
        std::string(kernel::word(pkg.provenance.grade)),
    });
  }

  apodeixis::lean::ExportOptions opts;
  opts.imports = {"Noetarium", "Mathlib.Tactic.Tauto"};
  opts.namespace_name = "Noetarium.Audit." + apodeixis::lean::sanitize_ident(pkg.package_id);
  opts.theorem_name = theorem_name;
  opts.mode = mode;
  opts.proof_script = proof_script;
  opts.emit_print_axioms = true;

  const auto exp = apodeixis::lean::export_sequent_obligation(goal, assumptions, opts);
  return {exp.source, exp.full_theorem_name, exp.declared_axioms, kernel::package_digest(pkg)};
}

struct AuditedBridgeOutcome {
  Verdict verdict;
  Certificate certificate;
  FeedbackReport feedback;
};

// Ingest raw Lean 4 verification output for an exported package obligation and produce an audited Verdict + FeedbackReport.
inline AuditedBridgeOutcome audit_lean_result(
    const ExportedPackageObligation& exp,
    int exit_code,
    std::string_view stdout_text,
    std::string_view stderr_text = {}) {
  const auto cert = apodeixis::lean::parse_certificate(exit_code, stdout_text, stderr_text, exp.declared_axioms);
  auto verdict = apodeixis::lean::to_verdict(cert, "Lean 4 verification of " + exp.theorem_name);
  verdict.with("package_digest", exp.package_digest);

  FeedbackReport fb;
  if (cert.has_errors()) {
    fb.add({FeedbackKind::conflicting_assumptions, exp.theorem_name, verdict.reason,
            cert.diagnostics.empty() ? "" : cert.diagnostics[0].message,
            "inspect failing proof goal or strengthen explicit interpretive assumptions"});
  }
  if (cert.has_undeclared_axioms()) {
    fb.add({FeedbackKind::unverified_axiom, exp.theorem_name, "proof relied on undeclared custom axiom(s)",
            std::string(verdict.piece("undeclared_axioms")),
            "declare every interpretive assumption explicitly in InterpretationPackage"});
  }
  if (cert.has_sorry()) {
    fb.add({FeedbackKind::unverified_axiom, exp.theorem_name, "proof uses sorryAx and is incomplete",
            std::string(verdict.piece("sorry")),
            "complete proof term before certifying conclusion"});
  }
  return {std::move(verdict), cert, std::move(fb)};
}

}  // namespace hermeneia::lean_bridge
