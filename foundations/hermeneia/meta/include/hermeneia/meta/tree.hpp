// Contextual Syntax-Tree Semantic Meta-Framework (hermeneia::meta).
//
// Realises formal-language-style compositional semantics over ANY admitted semantic space category (non-metric or metric):
//   - Multi-branching typed syntax trees (`SyntaxNode`)
//   - Inherited context (`NodeContext`) flowing top-down via `ContextPropagator` (also supporting left-to-right sibling
//     context updates for noncommutative procedural merges!)
//   - Synthesised semantic values (`SemanticValue`) flowing bottom-up via pluggable `MergeOperator`s (deterministic algebra,
//     relational Rel, order/Heyting lattice, sheaf gluing, apodeixis deduction, or pure external/LLM proposal oracles
//     strictly graded C)
//   - Merge-triggered check hooks (`MergeCheckHook`) firing at every subtree merge to inspect `(node, ctx, children, merged)`
//     and decide typed actions (`accept`, `annotate_report`, `request_revision`, `request_external_proposal`,
//     `escalate_to_lean`, `halt_obstruction`) and emit structured reports & bidirectional feedback.
//
// Corresponds directly to the machine-checked theorems in `formal/lean/Noetarium/Semantics/MetaTree.lean`:
//   - `evalTree_natural` (context homomorphism naturality)
//   - `evalTreeWithChecks_fst_eq_evalTree` (check hooks never corrupt pure semantics)
//   - `sound_hook_implies_trace_clean` (inductive merge soundness)
//   - `failure_localizes_to_event` (exact node-level obstruction localisation).

#pragma once

#include <hermeneia/kernel/package.hpp>
#include <hermeneia/spaces/space.hpp>

#include <archeion/fixity/sha256.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hermeneia::meta {

using kernel::FeedbackItem;
using kernel::FeedbackKind;
using kernel::FeedbackReport;
using kernel::Grade;
using kernel::Status;
using kernel::Verdict;
using spaces::AdmittedSpace;

// ---- 1. Typed Multi-Branching Syntax Tree ---------------------------------------------------------------------------------

struct SyntaxNode {
  std::string id;                // unique node identifier for localisation & reports
  std::string sort;              // syntactic sort (e.g. "clause", "term", "conjunction", "treaty", "step")
  std::string op;                // merge operator name for interior nodes (empty for leaf)
  std::string atom;              // leaf token / identifier / literal
  std::string source_id;         // optional grounding reference into InterpretationPackage
  std::map<std::string, std::string> annotations;
  std::vector<SyntaxNode> children;

  bool is_leaf() const { return children.empty() && op.empty(); }

  static SyntaxNode leaf(std::string id, std::string sort, std::string atom, std::string source_id = {}) {
    return {std::move(id), std::move(sort), "", std::move(atom), std::move(source_id), {}, {}};
  }
  static SyntaxNode interior(std::string id, std::string sort, std::string op, std::vector<SyntaxNode> children, std::string source_id = {}) {
    return {std::move(id), std::move(sort), std::move(op), "", std::move(source_id), {}, std::move(children)};
  }
};

// ---- 2. Inherited Context & Space-Agnostic Synthesised Semantic Value -----------------------------------------------------

struct NodeContext {
  std::string space_id;                           // admitted SemanticSpace identifier
  std::string context_object;                     // object in context category (e.g. "VCLT_31", "Jurisdiction_A")
  std::string active_package_id;                  // active InterpretationPackage id
  std::map<std::string, std::string> attributes;  // inherited contextual bindings (authority, canon, scope, language, ...)
  std::vector<std::string> active_assumptions;    // explicit assumptions in force at this node

  std::string get(const std::string& key, std::string fallback = {}) const {
    auto it = attributes.find(key);
    return it == attributes.end() ? std::move(fallback) : it->second;
  }
  NodeContext with_attr(std::string key, std::string val) const {
    NodeContext next = *this;
    next.attributes[std::move(key)] = std::move(val);
    return next;
  }
};

struct SemanticValue {
  std::string space_id;
  std::string label;                              // canonical human-readable semantic label
  std::vector<std::string> elements;              // supports multi-valued / relational (Rel) & set semantics
  std::map<std::string, std::string> properties;  // order rank, sheaf patch, formula, etc.
  std::optional<std::pair<double, double>> numeric_interval;  // opt-in for metric/Lipschitz spaces ONLY
  Grade grade = Grade::A;                         // external LLM proposals MUST carry Grade::C
  std::string provenance_tag;
  bool ambiguous = false;                         // true when multiple reconstructions remain open
};

// ---- 3. Merge-Triggered Check Events, Actions, and Reports ----------------------------------------------------------------

enum class MergeActionKind {
  accept,
  annotate_report,
  request_revision,
  request_external_proposal,  // e.g. request an LLM or human interpreter on this subtree + context
  escalate_to_lean,           // emit a Lean 4 proof obligation for this merge node
  halt_obstruction,           // refuse silent merge on hard algebraic/gluing/consistency failure
};

inline std::string_view word(MergeActionKind a) {
  switch (a) {
    case MergeActionKind::accept: return "accept";
    case MergeActionKind::annotate_report: return "annotate_report";
    case MergeActionKind::request_revision: return "request_revision";
    case MergeActionKind::request_external_proposal: return "request_external_proposal";
    case MergeActionKind::escalate_to_lean: return "escalate_to_lean";
    case MergeActionKind::halt_obstruction: return "halt_obstruction";
  }
  return "accept";
}

struct CheckEventRecord {
  std::string node_id;
  std::string op;
  std::string check_name;
  Verdict verdict;
  MergeActionKind action = MergeActionKind::accept;
  std::string action_target;  // e.g. model hint for LLM proposal, Lean obligation name, or revision reason
  std::string report;
  std::optional<FeedbackItem> feedback;
};

struct AnnotatedNodeTrace {
  std::string node_id;
  std::string sort;
  std::string op_or_atom;
  NodeContext inherited_context;
  SemanticValue synthesized_value;
  std::vector<CheckEventRecord> events_here;
  std::vector<AnnotatedNodeTrace> children;
};

struct MetaEvaluationTrace {
  Verdict overall_verdict;
  bool halted = false;
  std::string halted_at_node;
  SemanticValue root_value;
  AnnotatedNodeTrace annotated_tree;
  std::vector<CheckEventRecord> all_events;
  FeedbackReport feedback;
  std::string trace_digest_sha256;

  bool is_clean() const {
    for (const auto& e : all_events)
      if (e.verdict.fails()) return false;
    return overall_verdict.holds() && !halted;
  }

  // Obstruction localisation (matching Lean's `failure_localizes_to_event`).
  std::optional<CheckEventRecord> first_failure() const {
    for (const auto& e : all_events)
      if (e.verdict.fails()) return e;
    return std::nullopt;
  }

  std::vector<CheckEventRecord> external_proposal_requests() const {
    std::vector<CheckEventRecord> out;
    for (const auto& e : all_events)
      if (e.action == MergeActionKind::request_external_proposal) out.push_back(e);
    return out;
  }

  std::vector<CheckEventRecord> lean_escalations() const {
    std::vector<CheckEventRecord> out;
    for (const auto& e : all_events)
      if (e.action == MergeActionKind::escalate_to_lean) out.push_back(e);
    return out;
  }

  // ---- 3b. First-Class Reasoning Trajectory (for Epistemic Procedural Justice Analysis) -----------------------------------
  struct TrajectoryStep {
    std::size_t step_index = 0;
    std::string phase;                               // "context_push" | "leaf_consult" | "merge_eval" | "check_event" | "halt"
    std::string node_id;
    std::string sort;
    std::string op_or_atom;
    std::string context_object;
    std::map<std::string, std::string> context_attributes;
    std::vector<std::string> sources_consulted;      // voices / sources actually examined at this step
    std::vector<std::string> sources_blocked;        // voices / channels blocked or excluded at this step
    std::vector<std::string> rivals_retained;        // alternative readings kept open at this step
    std::string value_label;
    Grade grade = Grade::A;
    std::string action;
    std::string detail;
  };

  struct ReasoningTrajectory {
    std::string space_id;
    std::string root_id;
    std::string terminal_value_label;
    std::vector<TrajectoryStep> steps;
    std::string trajectory_digest_sha256;

    std::vector<std::string> consultation_order() const {
      std::vector<std::string> out;
      for (const auto& st : steps) {
        if (st.phase == "leaf_consult") {
          for (const auto& src : st.sources_consulted) out.push_back(src);
        }
      }
      return out;
    }

    std::set<std::string> consulted_sources() const {
      std::set<std::string> out;
      for (const auto& st : steps)
        for (const auto& src : st.sources_consulted) out.insert(src);
      return out;
    }

    std::set<std::string> blocked_sources() const {
      std::set<std::string> out;
      for (const auto& st : steps)
        for (const auto& src : st.sources_blocked) out.insert(src);
      return out;
    }

    std::set<std::string> retained_rivals() const {
      std::set<std::string> out;
      for (const auto& st : steps)
        for (const auto& r : st.rivals_retained) out.insert(r);
      return out;
    }
  };

  ReasoningTrajectory trajectory;
};

struct TrajectoryComparison {
  Verdict verdict;  // holds: identical outcome + trajectory; undecided: SAME outcome, DIFFERENT trajectory; fails: different outcome
  bool same_terminal_value = false;
  bool same_step_sequence = false;
  bool same_consultation_order = false;
  bool same_consulted_sources = false;
  bool same_blocked_sources = false;
  bool same_retained_rivals = false;
  std::optional<std::size_t> first_diverging_step;
  std::vector<std::string> consulted_only_in_left;
  std::vector<std::string> consulted_only_in_right;
  std::vector<std::string> blocked_only_in_left;
  std::vector<std::string> blocked_only_in_right;
};

// Compare two recorded ReasoningTrajectories to detect epistemic procedural divergence even when two
// syntax trees or reasoning procedures produce the exact same terminal semantic value.
inline TrajectoryComparison compare_trajectories(
    const MetaEvaluationTrace::ReasoningTrajectory& left,
    const MetaEvaluationTrace::ReasoningTrajectory& right) {
  TrajectoryComparison out;
  const std::string claim = "reasoning trajectories (" + left.root_id + " vs " + right.root_id + ") are procedurally equivalent";
  out.same_terminal_value = (left.terminal_value_label == right.terminal_value_label);
  out.same_consultation_order = (left.consultation_order() == right.consultation_order());

  const auto lc = left.consulted_sources(), rc = right.consulted_sources();
  const auto lb = left.blocked_sources(), rb = right.blocked_sources();
  const auto lr = left.retained_rivals(), rr = right.retained_rivals();
  out.same_consulted_sources = (lc == rc);
  out.same_blocked_sources = (lb == rb);
  out.same_retained_rivals = (lr == rr);

  for (const auto& x : lc) if (!rc.count(x)) out.consulted_only_in_left.push_back(x);
  for (const auto& x : rc) if (!lc.count(x)) out.consulted_only_in_right.push_back(x);
  for (const auto& x : lb) if (!rb.count(x)) out.blocked_only_in_left.push_back(x);
  for (const auto& x : rb) if (!lb.count(x)) out.blocked_only_in_right.push_back(x);

  auto step_eq = [](const MetaEvaluationTrace::TrajectoryStep& a, const MetaEvaluationTrace::TrajectoryStep& b) {
    return a.phase == b.phase && a.sort == b.sort && a.op_or_atom == b.op_or_atom &&
           a.sources_consulted == b.sources_consulted && a.sources_blocked == b.sources_blocked &&
           a.rivals_retained == b.rivals_retained && a.value_label == b.value_label &&
           a.grade == b.grade && a.action == b.action;
  };
  const std::size_t n = std::min(left.steps.size(), right.steps.size());
  out.same_step_sequence = (left.steps.size() == right.steps.size());
  for (std::size_t i = 0; i < n; i++) {
    if (!step_eq(left.steps[i], right.steps[i])) {
      out.same_step_sequence = false;
      out.first_diverging_step = i;
      break;
    }
  }
  if (!out.same_step_sequence && !out.first_diverging_step.has_value()) {
    out.first_diverging_step = n;
  }

  const std::size_t examined = left.steps.size() + right.steps.size();
  if (!out.same_terminal_value) {
    out.verdict = Verdict::no(claim,
                              "terminal semantic values diverge: " + left.terminal_value_label + " ≠ " + right.terminal_value_label,
                              examined)
                      .with("left_value", left.terminal_value_label)
                      .with("right_value", right.terminal_value_label);
  } else if (!out.same_step_sequence || !out.same_consultation_order || !out.same_consulted_sources || !out.same_blocked_sources) {
    out.verdict = Verdict::unknown(claim,
                                   "same terminal value (" + left.terminal_value_label +
                                       "), yet reasoning trajectories diverge procedurally/epistemically",
                                   examined)
                      .with("terminal_value", left.terminal_value_label)
                      .with("same_consultation_order", out.same_consultation_order ? "yes" : "no")
                      .with("same_consulted_sources", out.same_consulted_sources ? "yes" : "no")
                      .with("same_blocked_sources", out.same_blocked_sources ? "yes" : "no");
    if (out.first_diverging_step.has_value()) {
      out.verdict.with("first_diverging_step", std::to_string(*out.first_diverging_step));
    }
  } else {
    out.verdict = Verdict::yes(claim, "terminal value and full reasoning trajectory match step-for-step", examined)
                      .with("terminal_value", left.terminal_value_label);
  }
  return out;
}

// ---- 4. Pluggable Contextual Algebra & Merge-Triggered Check Hooks --------------------------------------------------------

// Top-down context propagation: receives parent context, current merge node, child index, and already-evaluated left
// sibling semantic values (enabling both parallel and ordered left-to-right noncommutative semantics).
using ContextPropagator = std::function<NodeContext(
    const NodeContext& parent_ctx,
    const SyntaxNode& parent_node,
    std::size_t child_index,
    const std::vector<SemanticValue>& left_siblings)>;

// Leaf evaluator: assigns a SemanticValue to a leaf atom under its inherited context.
using LeafEvaluator = std::function<SemanticValue(const SyntaxNode& leaf, const NodeContext& ctx)>;

// Bottom-up merge operator: combines child semantic values at an interior node under its inherited context.
// May be algebraic, relational, order/Heyting, sheaf gluing, deductive, OR backed by a pure LLM proposal callback!
using MergeOperator = std::function<SemanticValue(
    const SyntaxNode& node,
    const NodeContext& ctx,
    const std::vector<SemanticValue>& child_values)>;

// Merge-triggered check hook: fires at every subtree merge to inspect context, children, and merged value,
// emitting CheckEventRecords that decide actions and populate the report.
using MergeCheckHook = std::function<std::vector<CheckEventRecord>(
    const SyntaxNode& node,
    const NodeContext& ctx,
    const std::vector<SemanticValue>& child_values,
    const SemanticValue& merged_value)>;

// Pure external proposal oracle interface (e.g. an LLM or human interpreter plugged in without side effects in core).
// Automatically enforces Grade::C on every proposed SemanticValue!
using ExternalProposalOracle = std::function<SemanticValue(
    const SyntaxNode& node,
    const NodeContext& ctx,
    const std::vector<SemanticValue>& child_values)>;

inline MergeOperator wrap_external_proposal_oracle(ExternalProposalOracle oracle, std::string oracle_name) {
  return [fn = std::move(oracle), name = std::move(oracle_name)](
             const SyntaxNode& node,
             const NodeContext& ctx,
             const std::vector<SemanticValue>& children) -> SemanticValue {
    SemanticValue v = fn(node, ctx, children);
    // Epistemic invariant: external/LLM proposal is ALWAYS tagged Grade::C!
    v.grade = Grade::C;
    if (v.provenance_tag.empty()) v.provenance_tag = "proposal:" + name;
    return v;
  };
}

// ---- 5. The Space-Agnostic Contextual Syntax-Tree Meta-Evaluator ----------------------------------------------------------

class MetaEvaluator {
 public:
  explicit MetaEvaluator(AdmittedSpace space) : space_(std::move(space)) {}

  void set_context_propagator(ContextPropagator fn) { push_ctx_ = std::move(fn); }
  void set_leaf_evaluator(LeafEvaluator fn) { eval_leaf_ = std::move(fn); }
  void set_default_merge(MergeOperator fn) { default_merge_ = std::move(fn); }
  void register_merge_operator(std::string op_name, MergeOperator fn) { op_merges_[std::move(op_name)] = std::move(fn); }
  void register_check_hook(std::string hook_name, MergeCheckHook fn) { hooks_.push_back({std::move(hook_name), std::move(fn)}); }

  const AdmittedSpace& space() const { return space_; }

  MetaEvaluationTrace evaluate(const SyntaxNode& root, NodeContext root_ctx) const {
    MetaEvaluationTrace trace;
    const std::string claim = "contextual semantic tree evaluation in " + space_.space.id;

    // Invariant 5: refuse to reason unless the semantic space category passed kategoria admission!
    if (!space_.admitted) {
      trace.overall_verdict = Verdict::no(claim, "semantic space " + space_.space.id + " is not categorically admitted: " + space_.admission_verdict.reason);
      trace.halted = true;
      trace.halted_at_node = root.id;
      trace.feedback.add({FeedbackKind::ill_formed_space, root.id, trace.overall_verdict.reason, "", "repair space category axioms before reasoning"});
      return trace;
    }
    if (!eval_leaf_) {
      trace.overall_verdict = Verdict::no(claim, "no LeafEvaluator registered on MetaEvaluator");
      return trace;
    }

    root_ctx.space_id = space_.space.id;
    trace.trajectory.space_id = space_.space.id;
    trace.trajectory.root_id = root.id;
    bool halted = false;
    std::string halted_node;
    trace.annotated_tree = eval_rec(root, root_ctx, trace.all_events, trace.trajectory.steps, trace.feedback, halted, halted_node);
    trace.root_value = trace.annotated_tree.synthesized_value;
    trace.trajectory.terminal_value_label = trace.root_value.label;
    trace.halted = halted;
    trace.halted_at_node = halted_node;

    // Compute overall verdict & seal full trace with archeion SHA-256 digest.
    std::size_t fails = 0, undecided = 0;
    std::string first_fail_reason;
    for (const auto& ev : trace.all_events) {
      if (ev.verdict.fails()) {
        if (fails == 0) first_fail_reason = ev.node_id + " [" + ev.check_name + "]: " + ev.report;
        fails++;
      } else if (ev.verdict.undecided()) {
        undecided++;
      }
    }

    if (halted || fails > 0) {
      trace.overall_verdict = Verdict::no(claim, "obstruction at " + first_fail_reason, trace.all_events.size())
                                  .with("failed_checks", std::to_string(fails));
      if (halted) trace.overall_verdict.with("halted_at", halted_node);
    } else if (undecided > 0) {
      trace.overall_verdict = Verdict::unknown(claim, std::to_string(undecided) + " check event(s) require further resolution or external proposal", trace.all_events.size());
    } else {
      trace.overall_verdict = Verdict::yes(claim, "all " + std::to_string(trace.all_events.size()) + " merge check event(s) clean in " + space_.space.id, trace.all_events.size())
                                  .with("root_value", trace.root_value.label);
    }

    std::ostringstream digest_buf;
    digest_buf << space_.space.id << "|" << root.id << "|" << trace.root_value.label << "|" << word(trace.root_value.grade) << "\n";
    for (const auto& ev : trace.all_events) {
      digest_buf << ev.node_id << "|" << ev.check_name << "|" << apodeixis::kernel::word(ev.verdict.status)
                 << "|" << word(ev.action) << "|" << ev.report << "\n";
    }
    trace.trace_digest_sha256 = archeion::fixity::sha256_hex(digest_buf.str());
    trace.overall_verdict.with("trace_digest", trace.trace_digest_sha256);

    std::ostringstream traj_buf;
    traj_buf << trace.trajectory.space_id << "|" << trace.trajectory.root_id << "|" << trace.trajectory.terminal_value_label << "\n";
    for (const auto& st : trace.trajectory.steps) {
      traj_buf << st.step_index << "|" << st.phase << "|" << st.node_id << "|" << st.op_or_atom << "|" << st.value_label << "|" << word(st.grade) << "|" << st.action << "\n";
    }
    trace.trajectory.trajectory_digest_sha256 = archeion::fixity::sha256_hex(traj_buf.str());
    trace.overall_verdict.with("trajectory_digest", trace.trajectory.trajectory_digest_sha256);
    return trace;
  }

 private:
  struct NamedHook {
    std::string name;
    MergeCheckHook fn;
  };

  AnnotatedNodeTrace eval_rec(
      const SyntaxNode& node,
      const NodeContext& ctx,
      std::vector<CheckEventRecord>& all_events,
      std::vector<MetaEvaluationTrace::TrajectoryStep>& traj_steps,
      FeedbackReport& feedback,
      bool& halted,
      std::string& halted_node) const {
    AnnotatedNodeTrace out;
    out.node_id = node.id;
    out.sort = node.sort;
    out.op_or_atom = node.is_leaf() ? node.atom : node.op;
    out.inherited_context = ctx;

    if (node.is_leaf()) {
      out.synthesized_value = eval_leaf_(node, ctx);
      if (out.synthesized_value.space_id.empty()) out.synthesized_value.space_id = space_.space.id;

      MetaEvaluationTrace::TrajectoryStep step;
      step.step_index = traj_steps.size();
      step.phase = "leaf_consult";
      step.node_id = node.id;
      step.sort = node.sort;
      step.op_or_atom = node.atom;
      step.context_object = ctx.context_object;
      step.context_attributes = ctx.attributes;
      step.value_label = out.synthesized_value.label;
      step.grade = out.synthesized_value.grade;
      const std::string src_label = node.source_id.empty() ? node.atom : node.source_id;
      const bool blocked = (out.synthesized_value.properties.count("blocked") && out.synthesized_value.properties.at("blocked") == "true") ||
                           out.synthesized_value.label == "blocked";
      if (blocked) step.sources_blocked.push_back(src_label);
      else step.sources_consulted.push_back(src_label);
      if (out.synthesized_value.ambiguous) step.rivals_retained = out.synthesized_value.elements;
      traj_steps.push_back(std::move(step));
      return out;
    }

    std::vector<SemanticValue> child_vals;
    child_vals.reserve(node.children.size());
    for (std::size_t i = 0; i < node.children.size(); i++) {
      NodeContext child_ctx = push_ctx_ ? push_ctx_(ctx, node, i, child_vals) : ctx;
      child_ctx.space_id = space_.space.id;

      MetaEvaluationTrace::TrajectoryStep push_step;
      push_step.step_index = traj_steps.size();
      push_step.phase = "context_push";
      push_step.node_id = node.id + "->" + node.children[i].id;
      push_step.sort = node.children[i].sort;
      push_step.op_or_atom = node.op + "[" + std::to_string(i) + "]";
      push_step.context_object = child_ctx.context_object;
      push_step.context_attributes = child_ctx.attributes;
      traj_steps.push_back(std::move(push_step));

      auto child_trace = eval_rec(node.children[i], child_ctx, all_events, traj_steps, feedback, halted, halted_node);
      child_vals.push_back(child_trace.synthesized_value);
      out.children.push_back(std::move(child_trace));
      if (halted) return out;
    }

    // Select operator-specific merge or default merge.
    auto it = op_merges_.find(node.op);
    if (it != op_merges_.end()) {
      out.synthesized_value = it->second(node, ctx, child_vals);
    } else if (default_merge_) {
      out.synthesized_value = default_merge_(node, ctx, child_vals);
    } else {
      out.synthesized_value = {space_.space.id, node.op + "(...)", {}, {}, std::nullopt, Grade::A, "default", false};
    }
    if (out.synthesized_value.space_id.empty()) out.synthesized_value.space_id = space_.space.id;

    {
      MetaEvaluationTrace::TrajectoryStep merge_step;
      merge_step.step_index = traj_steps.size();
      merge_step.phase = "merge_eval";
      merge_step.node_id = node.id;
      merge_step.sort = node.sort;
      merge_step.op_or_atom = node.op;
      merge_step.context_object = ctx.context_object;
      merge_step.context_attributes = ctx.attributes;
      merge_step.value_label = out.synthesized_value.label;
      merge_step.grade = out.synthesized_value.grade;
      if (out.synthesized_value.ambiguous) merge_step.rivals_retained = out.synthesized_value.elements;
      if (!node.source_id.empty()) merge_step.sources_consulted.push_back(node.source_id);
      traj_steps.push_back(std::move(merge_step));
    }

    // Fire all registered merge-triggered check hooks!
    for (const auto& h : hooks_) {
      auto fired = h.fn(node, ctx, child_vals, out.synthesized_value);
      for (auto& ev : fired) {
        if (ev.node_id.empty()) ev.node_id = node.id;
        if (ev.op.empty()) ev.op = node.op;
        if (ev.check_name.empty()) ev.check_name = h.name;
        if (ev.feedback.has_value()) feedback.add(*ev.feedback);

        MetaEvaluationTrace::TrajectoryStep chk_step;
        chk_step.step_index = traj_steps.size();
        chk_step.phase = ev.action == MergeActionKind::halt_obstruction ? "halt" : "check_event";
        chk_step.node_id = ev.node_id;
        chk_step.sort = node.sort;
        chk_step.op_or_atom = ev.check_name;
        chk_step.context_object = ctx.context_object;
        chk_step.value_label = out.synthesized_value.label;
        chk_step.grade = out.synthesized_value.grade;
        chk_step.action = std::string(word(ev.action));
        chk_step.detail = ev.report;
        traj_steps.push_back(std::move(chk_step));

        if (ev.action == MergeActionKind::halt_obstruction) {
          halted = true;
          halted_node = ev.node_id;
        }
        out.events_here.push_back(ev);
        all_events.push_back(std::move(ev));
      }
      if (halted) break;
    }

    return out;
  }

  AdmittedSpace space_;
  ContextPropagator push_ctx_;
  LeafEvaluator eval_leaf_;
  MergeOperator default_merge_;
  std::map<std::string, MergeOperator> op_merges_;
  std::vector<NamedHook> hooks_;
};

// ---- 6. Many-Sorted Static Signature & Anti-Silent-Repair Sort Checker ----------------------------------------------------

struct OpSortRule {
  std::string output_sort;
  std::vector<std::string> input_sorts;
};

struct SortSignature {
  std::map<std::string, std::string> leaf_sorts;  // atom or wildcard "*" -> required sort (empty = allow any declared sort)
  std::map<std::string, OpSortRule> op_rules;
};

inline std::string canonical_raw_tree(const SyntaxNode& n) {
  if (n.is_leaf()) return "leaf(" + n.id + ":" + n.sort + "=" + n.atom + ")";
  std::string s = "node(" + n.id + ":" + n.sort + "/" + n.op + "[";
  for (std::size_t i = 0; i < n.children.size(); i++) {
    if (i) s += ",";
    s += canonical_raw_tree(n.children[i]);
  }
  return s + "])";
}

// Statically check a raw submitted syntax tree against a many-sorted signature without ever silently repairing it!
inline Verdict check_tree_sorts(const SortSignature& sig, const SyntaxNode& root) {
  const std::string claim = "syntax tree " + root.id + " is well-sorted";
  std::size_t examined = 0;
  std::function<std::optional<Verdict>(const SyntaxNode&)> check_rec = [&](const SyntaxNode& n) -> std::optional<Verdict> {
    examined++;
    if (n.is_leaf()) {
      auto it = sig.leaf_sorts.find(n.atom);
      if (it != sig.leaf_sorts.end() && it->second != n.sort) {
        return Verdict::no(claim, "leaf " + n.id + " (" + n.atom + ") has sort " + n.sort + ", expected " + it->second, examined)
            .with("node", n.id);
      }
      return std::nullopt;
    }
    auto it = sig.op_rules.find(n.op);
    if (it == sig.op_rules.end()) {
      return Verdict::no(claim, "undeclared operator " + n.op + " at node " + n.id, examined).with("node", n.id);
    }
    const auto& rule = it->second;
    if (n.sort != rule.output_sort) {
      return Verdict::no(claim, "node " + n.id + " (" + n.op + ") has output sort " + n.sort + ", expected " + rule.output_sort, examined)
          .with("node", n.id);
    }
    if (n.children.size() != rule.input_sorts.size()) {
      return Verdict::no(claim, "node " + n.id + " (" + n.op + ") has arity " + std::to_string(n.children.size()) +
                                    ", expected " + std::to_string(rule.input_sorts.size()),
                         examined)
          .with("node", n.id);
    }
    for (std::size_t i = 0; i < n.children.size(); i++) {
      if (n.children[i].sort != rule.input_sorts[i]) {
        return Verdict::no(claim, "node " + n.id + " child " + std::to_string(i) + " (" + n.children[i].id + ") has sort " +
                                      n.children[i].sort + ", expected " + rule.input_sorts[i],
                           examined)
            .with("node", n.id)
            .with("child", n.children[i].id);
      }
      if (auto err = check_rec(n.children[i]); err.has_value()) return err;
    }
    return std::nullopt;
  };
  if (auto err = check_rec(root); err.has_value()) return *err;
  return Verdict::yes(claim, "all nodes satisfy many-sorted signature (preserved verbatim without repair)", examined)
      .with("raw_digest", archeion::fixity::sha256_hex(canonical_raw_tree(root)));
}

// ---- 7. Typed Occurrence Path, Context Focus, and Contextual Substitution -------------------------------------------------

using OccurrencePath = std::vector<std::size_t>;

// Compute the exact inherited NodeContext reaching the occurrence at `path` (matches `Sorted.focus`).
inline std::optional<NodeContext> focus_context(
    const SyntaxNode& root,
    const OccurrencePath& path,
    const NodeContext& root_ctx,
    const ContextPropagator& push_ctx) {
  const SyntaxNode* cur = &root;
  NodeContext ctx = root_ctx;
  for (std::size_t idx : path) {
    if (idx >= cur->children.size()) return std::nullopt;
    if (push_ctx) ctx = push_ctx(ctx, *cur, idx, {});
    cur = &cur->children[idx];
  }
  return ctx;
}

// Replace the subterm at `path` with `replacement`, leaving all other branches untouched (matches `Sorted.fill`).
inline std::optional<SyntaxNode> substitute_at(
    const SyntaxNode& root,
    const OccurrencePath& path,
    const SyntaxNode& replacement,
    std::size_t depth = 0) {
  if (depth == path.size()) return replacement;
  const std::size_t idx = path[depth];
  if (idx >= root.children.size()) return std::nullopt;
  auto sub = substitute_at(root.children[idx], path, replacement, depth + 1);
  if (!sub.has_value()) return std::nullopt;
  SyntaxNode out = root;
  out.children[idx] = std::move(*sub);
  return out;
}

// ---- 8. Pure Trace-to-Authorized-Action Gate (Scheduling vs Authorized Revision Transition) -------------------------------

enum class ActorRole { reviewer, observer };

enum class GateDisposition { wrong_role, stale_revision, already_permitted, no_queued_request, granted };

inline std::string_view word(GateDisposition d) {
  switch (d) {
    case GateDisposition::wrong_role: return "wrong_role";
    case GateDisposition::stale_revision: return "stale_revision";
    case GateDisposition::already_permitted: return "already_permitted";
    case GateDisposition::no_queued_request: return "no_queued_request";
    case GateDisposition::granted: return "granted";
  }
  return "wrong_role";
}

struct DocketState {
  NodeContext context;
  std::size_t revision = 0;
  bool queued = false;
};

struct ApprovalEvent {
  ActorRole role = ActorRole::observer;
  std::size_t revision = 0;
};

struct GateDecision {
  DocketState docket;
  GateDisposition disposition = GateDisposition::wrong_role;
};

// Idempotent queueing of a review recommendation without mutating context or revision.
inline DocketState schedule_review(const DocketState& d, bool needs_review) {
  if (!needs_review) return d;
  DocketState next = d;
  next.queued = true;
  return next;
}

// Pure authorized context transition gate matching `AuthorizedGate.authorize` in MetaTree.lean:
// enforces reviewer role, exact revision match, not-yet-permitted, and queued request; increments
// revision on grant so immediate replay returns `stale_revision`.
inline GateDecision authorize_transition(
    const DocketState& d,
    const ApprovalEvent& ev,
    const std::function<bool(const NodeContext&)>& is_permitted,
    const std::function<NodeContext(const NodeContext&)>& grant_context) {
  if (ev.role != ActorRole::reviewer) return {d, GateDisposition::wrong_role};
  if (ev.revision != d.revision) return {d, GateDisposition::stale_revision};
  if (is_permitted(d.context)) return {d, GateDisposition::already_permitted};
  if (!d.queued) return {d, GateDisposition::no_queued_request};
  return {DocketState{grant_context(d.context), d.revision + 1, false}, GateDisposition::granted};
}

}  // namespace hermeneia::meta
