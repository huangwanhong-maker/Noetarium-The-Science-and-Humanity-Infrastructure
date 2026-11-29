// Category-parametric Semantic Reasoning Engine, capability-gated ReasonerRegistry, built-in non-metric and opt-in
// metric reasoning adapters, and cross-interpreter naturality / incommensurability comparison (hermeneia::reasoner).
//
// Any reasoning method (deductive, relational/quotient, sheaf coherence, order refinement, metric/Lipschitz, dynamical,
// or external LLM adapter) plugs into ReasonerRegistry by declaring its required Capabilities. Base-category reasoners
// operate on EVERY well-formed semantic space (metric or non-metric); metric-dependent reasoners are refused on non-metric
// spaces cleanly.

#pragma once

#include <apodeixis/interpretation/interpretation.hpp>
#include <hermeneia/kernel/package.hpp>
#include <hermeneia/meta/tree.hpp>
#include <hermeneia/spaces/space.hpp>
#include <kategoria/factorization/factorization.hpp>
#include <kategoria/functors/functor.hpp>
#include <kategoria/sheaves/sheaf.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace hermeneia::reasoner {

using kategoria::finite::Category;
using kategoria::functors::Functor;
using kategoria::spaces::Capabilities;
using kernel::FeedbackItem;
using kernel::FeedbackKind;
using kernel::FeedbackReport;
using kernel::InterpretationPackage;
using kernel::Verdict;
using spaces::AdmittedSpace;

struct ReasoningOutcome {
  std::string adapter_name;
  std::string package_id;
  std::string package_digest;
  std::string space_id;
  Verdict verdict;
  std::map<std::string, std::string> standings;  // query -> "clear" | "arguable" | "untenable" | ...
  FeedbackReport feedback;
};

// Abstract pluggable semantic reasoner interface.
class SemanticReasoner {
 public:
  virtual ~SemanticReasoner() = default;
  virtual std::string name() const = 0;
  virtual Capabilities required_capabilities() const = 0;
  virtual ReasoningOutcome reason(const AdmittedSpace& space, const InterpretationPackage& pkg) const = 0;
};

// Capability-gated registry of heterogeneous semantic reasoning adapters.
class ReasonerRegistry {
 public:
  void register_adapter(std::shared_ptr<const SemanticReasoner> adapter) {
    adapters_[adapter->name()] = std::move(adapter);
  }

  bool has(const std::string& name) const { return adapters_.count(name) > 0; }

  std::vector<std::string> names() const {
    std::vector<std::string> out;
    for (const auto& [k, _] : adapters_) out.push_back(k);
    return out;
  }

  // Run the named adapter after enforcing:
  //   (1) semantic space passed categorical admission in kategoria,
  //   (2) package is well-formed (and LLM grade-C compliant),
  //   (3) space satisfies every capability declared by the adapter (metric-free adapters run on ALL admitted spaces!).
  ReasoningOutcome run(const std::string& adapter_name, const AdmittedSpace& space, const InterpretationPackage& pkg) const {
    ReasoningOutcome out;
    out.adapter_name = adapter_name;
    out.package_id = pkg.package_id;
    out.package_digest = kernel::package_digest(pkg);
    out.space_id = space.space.id;

    auto it = adapters_.find(adapter_name);
    if (it == adapters_.end()) {
      out.verdict = Verdict::no("run reasoner " + adapter_name, "no semantic reasoner registered under name " + adapter_name);
      return out;
    }
    if (!space.admitted) {
      out.verdict = Verdict::no("run reasoner " + adapter_name, "semantic space " + space.space.id + " is not categorically admitted");
      out.feedback.add({FeedbackKind::ill_formed_space, space.space.id, out.verdict.reason, "", "admit a valid space category first"});
      return out;
    }
    if (auto vp = kernel::validate_package(pkg); !vp.holds()) {
      out.verdict = vp;
      return out;
    }
    const auto req = it->second->required_capabilities();
    if (!space.has_capabilities(req)) {
      out.verdict = Verdict::no("run reasoner " + adapter_name + " on " + space.space.id,
                                "semantic space " + space.space.id + " lacks algebraic capabilities required by " + adapter_name);
      out.feedback.add({FeedbackKind::ill_formed_space, space.space.id, out.verdict.reason, "",
                        "use a metric-free reasoner or provide the required algebraic structure"});
      return out;
    }
    return it->second->reason(space, pkg);
  }

 private:
  std::map<std::string, std::shared_ptr<const SemanticReasoner>> adapters_;
};

// ---- Built-in Generic Space-Agnostic Adapters -----------------------------------------------------------------------------

// 1. Deductive Interpretation Adapter (base category only — works on ANY admitted space, metric or non-metric!).
//    Evaluates pkg.formal_case_text via apodeixis::interpretation::evaluate, reporting clear/arguable/untenable standings.
class DeductiveInterpretationAdapter : public SemanticReasoner {
 public:
  std::string name() const override { return "deductive_interpretation"; }
  Capabilities required_capabilities() const override { return Capabilities{}; }  // ZERO metric required!

  ReasoningOutcome reason(const AdmittedSpace& space, const InterpretationPackage& pkg) const override {
    ReasoningOutcome out{name(), pkg.package_id, kernel::package_digest(pkg), space.space.id, {}, {}, {}};
    const std::string claim = "deductive interpretation of " + pkg.package_id + " in " + space.space.id;
    if (pkg.formal_case_text.empty()) {
      out.verdict = Verdict::unknown(claim, "package carries no formal_case_text to evaluate deductively");
      return out;
    }
    const auto parsed = apodeixis::interpretation::read_case(pkg.formal_case_text);
    if (!parsed.ok) {
      std::string err;
      for (const auto& e : parsed.errors) err += (err.empty() ? "" : "; ") + e;
      out.verdict = Verdict::no(claim, "invalid formal_case_text: " + err);
      out.feedback.add({FeedbackKind::conflicting_assumptions, pkg.package_id, err, "", "repair formal_case_text syntax"});
      return out;
    }
    const auto ev = apodeixis::interpretation::evaluate(parsed.value);
    std::size_t clear_count = 0, arguable_count = 0, untenable_count = 0;
    for (const auto& ans : ev.answers) {
      const std::string st(apodeixis::interpretation::word(ans.classification));
      out.standings[ans.query] = st;
      if (ans.classification == apodeixis::interpretation::Class::clear) clear_count++;
      else if (ans.classification == apodeixis::interpretation::Class::arguable) {
        arguable_count++;
        out.feedback.add({FeedbackKind::omitted_distinction, ans.query, "query turns on unresolved open readings",
                          std::string(ans.verdict.piece("label")), "supply interpretive canon ranking or retain rival readings"});
      } else {
        untenable_count++;
      }
    }
    if (arguable_count > 0) {
      out.verdict = Verdict::unknown(claim, std::to_string(clear_count) + " clear, " + std::to_string(arguable_count) +
                                                " arguable, " + std::to_string(untenable_count) + " untenable",
                                     ev.answers.size());
    } else {
      out.verdict = Verdict::yes(claim, std::to_string(clear_count) + " clear, " + std::to_string(untenable_count) + " untenable",
                                 ev.answers.size());
    }
    out.verdict.with("digest", out.package_digest);
    return out;
  }
};

// 2. Opt-in Lipschitz Enclosure Adapter (requires metric_lipschitz capability — refused cleanly on non-metric spaces!).
class LipschitzEnclosureAdapter : public SemanticReasoner {
 public:
  std::string name() const override { return "lipschitz_enclosure"; }
  Capabilities required_capabilities() const override {
    Capabilities c;
    c.metric_lipschitz = true;
    return c;
  }

  ReasoningOutcome reason(const AdmittedSpace& space, const InterpretationPackage& pkg) const override {
    ReasoningOutcome out{name(), pkg.package_id, kernel::package_digest(pkg), space.space.id, {}, {}, {}};
    const std::string claim = "Lipschitz threshold certification for " + pkg.package_id;
    for (const auto& obl : pkg.obligations) {
      if (obl.kind != "lipschitz") continue;
      auto get_d = [&](const std::string& key, double def) {
        auto it = obl.parameters.find(key);
        return it == obl.parameters.end() ? def : std::stod(it->second);
      };
      const double L = get_d("L", 1.0), eps = get_d("eps", 0.0), a = get_d("a", 0.0), b = get_d("b", 0.0), theta = get_d("threshold", 0.0);
      const auto enc = spaces::certify_lipschitz_enclosure(space, L, eps, a, b, theta);
      out.verdict = enc.verdict;
      out.standings[obl.id] = std::string(apodeixis::kernel::word(enc.verdict.status));
      if (!enc.verdict.holds()) {
        out.feedback.add({FeedbackKind::lipschitz_threshold_breach, obl.id, enc.verdict.reason,
                          std::string(enc.verdict.piece("enclosure")), "tighten measurement bound eps or re-check diagnostic"});
      }
      return out;
    }
    out.verdict = Verdict::unknown(claim, "no obligation with kind='lipschitz' found in package");
    return out;
  }
};

// ---- Cross-Interpreter Functorial Comparison & Incommensurability ---------------------------------------------------------

enum class AlignmentClassification {
  mutually_comparable,     // natural transformations exist in both directions F1 ⇒ F2 and F2 ⇒ F1
  directionally_aligned,   // natural transformation exists in exactly one direction
  incommensurable,         // NO natural transformation exists in either direction
  invalid_functor,         // at least one interpreter fails functoriality!
};

inline std::string_view word(AlignmentClassification c) {
  switch (c) {
    case AlignmentClassification::mutually_comparable: return "mutually_comparable";
    case AlignmentClassification::directionally_aligned: return "directionally_aligned";
    case AlignmentClassification::incommensurable: return "incommensurable";
    case AlignmentClassification::invalid_functor: return "invalid_functor";
  }
  return "incommensurable";
}

struct InterpreterComparison {
  Verdict verdict;
  AlignmentClassification classification = AlignmentClassification::incommensurable;
  std::size_t nat_1_to_2 = 0;
  std::size_t nat_2_to_1 = 0;
  FeedbackReport feedback;
};

// Compare two rival interpreters F1, F2 : CtxCat → SemCat inside ANY admitted semantic space category (metric or non-metric!).
// Searches exhaustively for natural transformations F1 ⇒ F2 and F2 ⇒ F1 via kategoria::functors.
inline InterpreterComparison compare_interpreters(
    const Category& ctx_cat,
    const AdmittedSpace& sem_space,
    const Functor& F1,
    const Functor& F2) {
  InterpreterComparison out;
  const std::string claim = "compare rival interpreters " + F1.name + " and " + F2.name + " in " + sem_space.space.id;

  if (!sem_space.admitted) {
    out.classification = AlignmentClassification::invalid_functor;
    out.verdict = Verdict::no(claim, "semantic space is not admitted");
    return out;
  }
  const auto& S = sem_space.space.category_spec.category;
  const auto v1 = kategoria::functors::verify(ctx_cat, S, F1);
  if (!v1.holds()) {
    out.classification = AlignmentClassification::invalid_functor;
    out.verdict = kernel::lift_verdict(v1);
    out.feedback.add({FeedbackKind::naturality_breakage, F1.name, "interpreter fails functoriality: " + v1.reason,
                      std::string(v1.piece("at")), "repair functor preservation of identities/composites"});
    return out;
  }
  const auto v2 = kategoria::functors::verify(ctx_cat, S, F2);
  if (!v2.holds()) {
    out.classification = AlignmentClassification::invalid_functor;
    out.verdict = kernel::lift_verdict(v2);
    out.feedback.add({FeedbackKind::naturality_breakage, F2.name, "interpreter fails functoriality: " + v2.reason,
                      std::string(v2.piece("at")), "repair functor preservation of identities/composites"});
    return out;
  }

  const auto n12 = kategoria::functors::all_transformations(ctx_cat, S, F1, F2);
  const auto n21 = kategoria::functors::all_transformations(ctx_cat, S, F2, F1);
  out.nat_1_to_2 = n12.size();
  out.nat_2_to_1 = n21.size();

  if (out.nat_1_to_2 > 0 && out.nat_2_to_1 > 0) {
    out.classification = AlignmentClassification::mutually_comparable;
    out.verdict = Verdict::yes(claim, "mutually comparable: " + std::to_string(out.nat_1_to_2) + " forward, " +
                                          std::to_string(out.nat_2_to_1) + " backward natural transformation(s)",
                               ctx_cat.size())
                      .with("classification", "mutually_comparable");
  } else if (out.nat_1_to_2 > 0 || out.nat_2_to_1 > 0) {
    out.classification = AlignmentClassification::directionally_aligned;
    const std::string dir = out.nat_1_to_2 > 0 ? (F1.name + " ⇒ " + F2.name) : (F2.name + " ⇒ " + F1.name);
    out.verdict = Verdict::unknown(claim, "directionally aligned only (" + dir + "); no natural transformation in reverse", ctx_cat.size())
                      .with("classification", "directionally_aligned")
                      .with("direction", dir);
    out.feedback.add({FeedbackKind::naturality_breakage, F1.name + " vs " + F2.name,
                      "asymmetric alignment (" + dir + " only)", dir, "surface directional divergence to human deliberation"});
  } else {
    out.classification = AlignmentClassification::incommensurable;
    out.verdict = Verdict::no(claim, "incommensurable: zero natural transformations exist in either direction", ctx_cat.size())
                      .with("classification", "incommensurable");
    out.feedback.add({FeedbackKind::naturality_breakage, F1.name + " vs " + F2.name,
                      "interpreters are categorically incommensurable in " + sem_space.space.id,
                      "0 forward, 0 backward", "preserve both rival readings explicitly; do not collapse"});
  }
  return out;
}

}  // namespace hermeneia::reasoner
