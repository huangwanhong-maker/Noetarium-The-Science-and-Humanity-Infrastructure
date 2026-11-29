// Auditable 7-component InterpretationPackage, provenance grades, explicit assumptions, archeion SHA-256 fixity digests,
// and structured bidirectional counterexample feedback (hermeneia::kernel).

#pragma once

#include <apodeixis/kernel/verdict.hpp>
#include <archeion/fixity/sha256.hpp>
#include <kategoria/kernel/verdict.hpp>

#include <cstddef>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace hermeneia::kernel {

using Verdict = apodeixis::kernel::Verdict;
using Status = apodeixis::kernel::Status;

// Epistemic provenance grade (matching tekmerion and archeion).
//   A: structured authoritative source or machine-checked artefact
//   B: text with verified passage locator
//   C: model or human proposal (never silently promoted to established)
enum class Grade { A, B, C };

inline std::string_view word(Grade g) { return g == Grade::A ? "A" : g == Grade::B ? "B" : "C"; }

enum class AssumptionKind { stipulated, inferred, empirical, normative, disputed };

inline std::string_view word(AssumptionKind k) {
  switch (k) {
    case AssumptionKind::stipulated: return "stipulated";
    case AssumptionKind::inferred: return "inferred";
    case AssumptionKind::empirical: return "empirical";
    case AssumptionKind::normative: return "normative";
    case AssumptionKind::disputed: return "disputed";
  }
  return "stipulated";
}

enum class InterpreterKind { human, formal, statistical, dynamical, neural_llm, panel };

inline std::string_view word(InterpreterKind k) {
  switch (k) {
    case InterpreterKind::human: return "human";
    case InterpreterKind::formal: return "formal";
    case InterpreterKind::statistical: return "statistical";
    case InterpreterKind::dynamical: return "dynamical";
    case InterpreterKind::neural_llm: return "neural_llm";
    case InterpreterKind::panel: return "panel";
  }
  return "formal";
}

// Convert a kategoria::kernel::Verdict into hermeneia/apodeixis Verdict preserving every piece of evidence.
inline Verdict lift_verdict(const kategoria::kernel::Verdict& kv) {
  const Status st = kv.status == kategoria::kernel::Status::holds
                        ? Status::holds
                        : (kv.status == kategoria::kernel::Status::fails ? Status::fails : Status::undecided);
  Verdict out{st, kv.claim, kv.reason, {}, kv.examined};
  for (const auto& e : kv.evidence) out.with(e.role, e.value);
  return out;
}

// 1. Source Grounding
struct SourceGrounding {
  std::string source_id;
  std::string locator;       // e.g. "UNCLOS Art. 121(3), EN" or passage offset
  std::string version;
  std::string digest_sha256; // fixity digest of the underlying holding bytes
  std::string date_iso;
};

// 2. Relational Reconstruction (selected characteristics sufficient for judgment)
struct RelationalCharacteristic {
  std::string name;
  std::string value;
  std::string subject_ref;
  std::string evidence_source_id;
};

// 3. Explicit Assumption
struct Assumption {
  std::string id;
  std::string statement;
  std::string formal_formula;  // optional apodeixis formula string
  AssumptionKind kind = AssumptionKind::stipulated;
  std::string source_id;
};

// 4. Interpreter Provenance
struct Provenance {
  std::string interpreter_id;
  InterpreterKind kind = InterpreterKind::formal;
  std::string model_version;
  Grade grade = Grade::C;  // neural_llm proposals MUST remain grade C
  std::vector<std::string> available_sources;
};

// 5. Verification Obligation attached to the package
struct VerificationObligation {
  std::string id;
  std::string kind;  // "deductive", "factorization", "update_commutation", "sheaf_gluing", "order", "lipschitz", "meta_tree", "lean"
  std::string description;
  std::map<std::string, std::string> parameters;
};

// Complete 7-component Interpretation Package (design record §6.2 / discussion.md §4).
struct InterpretationPackage {
  std::string package_id;
  std::string space_id;  // admitted SemanticSpace identifier
  std::vector<SourceGrounding> grounding;
  std::string candidate_reading;
  std::vector<std::string> retained_rivals;
  std::vector<RelationalCharacteristic> reconstruction;
  std::string formal_case_text;  // optional apodeixis::interpretation written case
  std::vector<Assumption> assumptions;
  std::vector<std::string> unresolved_uncertainties;
  Provenance provenance;
  std::vector<VerificationObligation> obligations;

  // Enforce epistemic safety: an LLM/neural interpreter may never self-certify above Grade C.
  bool epistemic_grade_valid() const {
    return !(provenance.kind == InterpreterKind::neural_llm && provenance.grade != Grade::C);
  }
};

// Canonical deterministic text representation for SHA-256 fixity sealing via archeion.
inline std::string canonical_representation(const InterpretationPackage& p) {
  std::ostringstream ss;
  ss << "pkg:" << p.package_id << "|space:" << p.space_id << "|cand:" << p.candidate_reading << "\n";
  for (const auto& g : p.grounding) {
    ss << "src:" << g.source_id << "|" << g.locator << "|" << g.version << "|" << g.digest_sha256 << "|" << g.date_iso << "\n";
  }
  for (const auto& r : p.retained_rivals) ss << "rival:" << r << "\n";
  for (const auto& c : p.reconstruction) {
    ss << "char:" << c.name << "=" << c.value << "|subj:" << c.subject_ref << "|src:" << c.evidence_source_id << "\n";
  }
  ss << "formal:\n" << p.formal_case_text << "\n";
  for (const auto& a : p.assumptions) {
    ss << "asm:" << a.id << "|" << word(a.kind) << "|" << a.source_id << "|" << a.statement << "|" << a.formal_formula << "\n";
  }
  for (const auto& u : p.unresolved_uncertainties) ss << "unc:" << u << "\n";
  ss << "prov:" << p.provenance.interpreter_id << "|" << word(p.provenance.kind) << "|" << p.provenance.model_version
     << "|" << word(p.provenance.grade) << "\n";
  for (const auto& o : p.obligations) {
    ss << "obl:" << o.id << "|" << o.kind << "|" << o.description;
    for (const auto& [k, v] : o.parameters) ss << "|" << k << "=" << v;
    ss << "\n";
  }
  return ss.str();
}

inline std::string package_digest(const InterpretationPackage& p) {
  return archeion::fixity::sha256_hex(canonical_representation(p));
}

inline Verdict validate_package(const InterpretationPackage& p) {
  const std::string claim = "interpretation package " + (p.package_id.empty() ? "(unnamed)" : p.package_id) + " is well-formed";
  if (p.package_id.empty()) return Verdict::no(claim, "package_id must not be empty");
  if (p.space_id.empty()) return Verdict::no(claim, "space_id must name an admitted semantic space");
  if (p.candidate_reading.empty()) return Verdict::no(claim, "candidate_reading must not be empty");
  if (p.provenance.interpreter_id.empty()) return Verdict::no(claim, "provenance.interpreter_id must not be empty");
  if (!p.epistemic_grade_valid()) {
    return Verdict::no(claim, "neural_llm interpreter proposal must carry grade C, never A or B")
        .with("interpreter", p.provenance.interpreter_id)
        .with("grade", std::string(word(p.provenance.grade)));
  }
  for (const auto& a : p.assumptions) {
    if (a.id.empty() || a.statement.empty()) return Verdict::no(claim, "every explicit assumption needs an id and statement");
  }
  return Verdict::yes(claim, "7-component package validated and sealed", p.grounding.size() + p.assumptions.size() + p.obligations.size())
      .with("digest", package_digest(p));
}

// ---- Bidirectional Counterexample Feedback --------------------------------------------------------------------------------

enum class FeedbackKind {
  omitted_distinction,
  conflicting_assumptions,
  update_commutation_failure,
  spurious_trajectory,
  gluing_obstruction,
  naturality_breakage,
  lipschitz_threshold_breach,
  unverified_axiom,
  external_proposal_requested,
  ill_formed_space,
};

inline std::string_view word(FeedbackKind k) {
  switch (k) {
    case FeedbackKind::omitted_distinction: return "omitted_distinction";
    case FeedbackKind::conflicting_assumptions: return "conflicting_assumptions";
    case FeedbackKind::update_commutation_failure: return "update_commutation_failure";
    case FeedbackKind::spurious_trajectory: return "spurious_trajectory";
    case FeedbackKind::gluing_obstruction: return "gluing_obstruction";
    case FeedbackKind::naturality_breakage: return "naturality_breakage";
    case FeedbackKind::lipschitz_threshold_breach: return "lipschitz_threshold_breach";
    case FeedbackKind::unverified_axiom: return "unverified_axiom";
    case FeedbackKind::external_proposal_requested: return "external_proposal_requested";
    case FeedbackKind::ill_formed_space: return "ill_formed_space";
  }
  return "omitted_distinction";
}

struct FeedbackItem {
  FeedbackKind kind = FeedbackKind::omitted_distinction;
  std::string where;              // node_id, obligation_id, or context name
  std::string summary;            // human-readable explanation of what failed
  std::string counterexample;     // concrete counterexample witness
  std::string suggested_action;   // guidance for interpreter or human deliberation
};

struct FeedbackReport {
  std::vector<FeedbackItem> items;

  bool empty() const { return items.empty(); }
  std::size_t size() const { return items.size(); }
  void add(FeedbackItem item) { items.push_back(std::move(item)); }
  void merge(const FeedbackReport& other) {
    items.insert(items.end(), other.items.begin(), other.items.end());
  }
};

}  // namespace hermeneia::kernel
