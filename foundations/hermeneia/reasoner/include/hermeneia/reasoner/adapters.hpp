// Concrete Space-Agnostic Semantic Reasoner Adapters (hermeneia::reasoner):
//   1. QualitativeSheafReasoner     (non-metric site_sheaf: FinSet presheaf gluing + exact abelian Čech H¹ obstructions)
//   2. RelationalProceduralReasoner (non-metric relational: procedural path noncommutativity, update commutation vs Rel
//                                    lifting, spurious trajectory detection, coarsest stable refinement, joint archive)
//   3. DynamicalAttractorReasoner   (non-metric open_dynamical: relational reachability over OpenSystemSpec (Δ, Ω, A),
//                                    basin/attractor detection, arrival-order bifurcation, and institutional mediation)
//
// Every adapter:
//   - Requires ZERO metric (`metric_lipschitz = false`), proving rich non-metric semantic reasoning on admitted spaces;
//   - Plugs cleanly into `ReasonerRegistry` via `SemanticReasoner`;
//   - Records SHA-256-sealed `MetaEvaluationTrace::ReasoningTrajectory` objects so epistemic procedural justice
//     (consultation order, blocked voices, retained rivals) is auditable even when terminal rulings match.

#pragma once

#include <hermeneia/reasoner/framework.hpp>
#include <kategoria/procedural/paths.hpp>

#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace hermeneia::reasoner {

using kategoria::factorization::FiniteMap;
using kategoria::factorization::FiniteRelation;
using kategoria::factorization::FiniteSet;
using kategoria::finite::Index;
using kategoria::procedural::CommutationResult;
using kategoria::procedural::DeterministicSemantics;
using kategoria::procedural::EventQuiver;
using kategoria::procedural::Path;
using kategoria::procedural::RelationalSemantics;
using kategoria::sheaves::CechCocycle1;
using kategoria::sheaves::CechCover;
using kategoria::sheaves::CechResult;
using kategoria::sheaves::GluingResult;
using kategoria::sheaves::LocalFamily;
using kategoria::sheaves::Presheaf;
using meta::CheckEventRecord;
using meta::MergeActionKind;
using meta::MetaEvaluationTrace;
using meta::MetaEvaluator;
using meta::NodeContext;
using meta::SemanticValue;
using meta::SyntaxNode;
using meta::TrajectoryComparison;

namespace detail {

inline std::vector<std::string> split_csv(const std::string& raw) {
  std::vector<std::string> out;
  std::stringstream ss(raw);
  std::string item;
  while (std::getline(ss, item, ',')) {
    const auto first = item.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) continue;
    const auto last = item.find_last_not_of(" \t\r\n");
    out.push_back(item.substr(first, last - first + 1));
  }
  return out;
}

inline std::string join_words(const std::vector<std::string>& items, const std::string& sep = ", ") {
  std::string out;
  for (std::size_t i = 0; i < items.size(); i++) {
    if (i) out += sep;
    out += items[i];
  }
  return out;
}

}  // namespace detail

// ============================================================================================================================
// 1. QualitativeSheafReasoner (Non-Metric Grothendieck Site / Presheaf Gluing + Abelian Čech H¹)
// ============================================================================================================================

struct SheafGluingReport {
  Verdict verdict;
  Verdict presheaf_verdict;
  GluingResult gluing;
  MetaEvaluationTrace trace;
  FeedbackReport feedback;
};

struct CechObstructionReport {
  Verdict verdict;
  CechResult cech;
  MetaEvaluationTrace trace;
  FeedbackReport feedback;
};

class QualitativeSheafReasoner : public SemanticReasoner {
 public:
  QualitativeSheafReasoner() = default;

  // Optionally bind a default presheaf/family or Čech cover/cocycle for registry-driven `reason(space, pkg)` dispatch.
  QualitativeSheafReasoner(Presheaf presheaf, LocalFamily family)
      : bound_presheaf_(std::move(presheaf)), bound_family_(std::move(family)) {}

  QualitativeSheafReasoner(CechCover cover, CechCocycle1 cocycle)
      : bound_cover_(std::move(cover)), bound_cocycle_(std::move(cocycle)) {}

  std::string name() const override { return "qualitative_sheaf"; }

  Capabilities required_capabilities() const override {
    Capabilities c;
    c.site_sheaf = true;  // Strictly non-metric: metric_lipschitz remains false!
    return c;
  }

  // Evaluate local-to-global gluing of a specific LocalFamily over the admitted space's Grothendieck site,
  // while recording a contextual syntax-tree MetaEvaluationTrace over the ordered patch consultation.
  SheafGluingReport evaluate_local_gluing(
      const AdmittedSpace& space,
      const Presheaf& P,
      const LocalFamily& fam,
      const std::vector<std::string>& blocked_patches = {},
      const std::vector<std::size_t>& patch_order = {}) const {
    SheafGluingReport rep;
    const std::string claim = "qualitative sheaf gluing in " + space.space.id;
    if (!space.admitted || !space.space.category_spec.site.has_value()) {
      rep.verdict = Verdict::no(claim, "space " + space.space.id + " does not carry an admitted Grothendieck site");
      rep.feedback.add({FeedbackKind::ill_formed_space, space.space.id, rep.verdict.reason, "", "admit a site_sheaf space"});
      return rep;
    }

    const auto& site = *space.space.category_spec.site;
    rep.presheaf_verdict = kernel::lift_verdict(kategoria::sheaves::verify_presheaf(site.category, P));
    if (!rep.presheaf_verdict.holds()) {
      rep.verdict = rep.presheaf_verdict;
      rep.feedback.add({FeedbackKind::gluing_obstruction, P.name, rep.presheaf_verdict.reason, "", "repair presheaf restriction maps"});
      return rep;
    }

    rep.gluing = kategoria::sheaves::check_local_gluing(site, P, fam);
    rep.verdict = kernel::lift_verdict(rep.gluing.verdict);
    if (!rep.verdict.holds()) {
      rep.feedback.add({FeedbackKind::gluing_obstruction,
                        site.covers[fam.cover_index].name.empty() ? "cover" : site.covers[fam.cover_index].name,
                        rep.verdict.reason,
                        std::string(rep.gluing.verdict.piece("overlap")),
                        "retain incompatible local readings or introduce harmonising protocol"});
    }

    // Build ordered contextual syntax tree over the cover's patches so ReasoningTrajectory records
    // patch consultation order, blocked voices/patches, and merge-triggered gluing checks.
    const auto& cov = site.covers[fam.cover_index];
    std::vector<std::size_t> order = patch_order;
    if (order.empty()) {
      for (std::size_t i = 0; i < cov.arrows.size(); i++) order.push_back(i);
    }

    std::set<std::string> blocked_set(blocked_patches.begin(), blocked_patches.end());
    std::vector<SyntaxNode> children;
    for (std::size_t idx : order) {
      if (idx >= cov.arrows.size()) continue;
      const Index patch_obj = site.category.dom(cov.arrows[idx]);
      const std::string patch_name = site.category.objects[patch_obj];
      const std::string sec_label = P.label(patch_obj, fam.values[idx]);
      auto leaf = SyntaxNode::leaf("patch_" + patch_name, "patch", sec_label, "patch:" + patch_name);
      leaf.annotations["patch_name"] = patch_name;
      children.push_back(std::move(leaf));
    }
    const std::string target_name = site.category.objects[cov.target];
    SyntaxNode root = SyntaxNode::interior("glue_" + target_name, "global_reading", "sheaf_glue", std::move(children), "cover:" + cov.name);

    MetaEvaluator ev(space);
    ev.set_leaf_evaluator([&](const SyntaxNode& leaf, const NodeContext&) {
      const std::string pname = leaf.annotations.count("patch_name") ? leaf.annotations.at("patch_name") : leaf.id;
      SemanticValue v;
      v.space_id = space.space.id;
      if (blocked_set.count(pname)) {
        v.label = "blocked";
        v.properties["blocked"] = "true";
        v.properties["suppressed_section"] = leaf.atom;
      } else {
        v.label = leaf.atom;
        v.elements = {leaf.atom};
      }
      v.grade = kernel::Grade::B;
      v.provenance_tag = "sheaf_patch:" + pname;
      return v;
    });
    ev.register_merge_operator("sheaf_glue", [&](const SyntaxNode&, const NodeContext&, const std::vector<SemanticValue>& kids) {
      SemanticValue out;
      out.space_id = space.space.id;
      out.grade = kernel::Grade::A;
      if (rep.gluing.kind == "glued" && !rep.gluing.global_sections.empty()) {
        out.label = P.label(cov.target, rep.gluing.global_sections[0]);
        out.elements = {out.label};
      } else if (rep.gluing.kind == "ambiguous_gluing") {
        out.label = "ambiguous_global";
        out.ambiguous = true;
        for (Index g : rep.gluing.global_sections) out.elements.push_back(P.label(cov.target, g));
      } else {
        out.label = rep.gluing.kind;
        out.ambiguous = true;
        for (const auto& k : kids) {
          if (!k.label.empty() && k.label != "blocked") out.elements.push_back(k.label);
        }
      }
      return out;
    });
    ev.register_check_hook("sheaf_gluing_gate", [&](const SyntaxNode& node, const NodeContext&, const std::vector<SemanticValue>&,
                                                    const SemanticValue&) -> std::vector<CheckEventRecord> {
      CheckEventRecord rec;
      rec.node_id = node.id;
      rec.op = node.op;
      rec.check_name = "sheaf_gluing_gate";
      rec.verdict = rep.verdict;
      rec.report = rep.verdict.reason;
      if (rep.verdict.holds()) {
        rec.action = MergeActionKind::accept;
      } else {
        rec.action = MergeActionKind::halt_obstruction;
        rec.feedback = FeedbackItem{FeedbackKind::gluing_obstruction, node.id, rep.verdict.reason,
                                    std::string(rep.gluing.verdict.piece("overlap")),
                                    "preserve local readings explicitly; do not silently force consensus"};
      }
      return {rec};
    });

    NodeContext root_ctx;
    root_ctx.space_id = space.space.id;
    root_ctx.context_object = target_name;
    root_ctx.attributes["cover"] = cov.name;
    rep.trace = ev.evaluate(root, root_ctx);
    return rep;
  }

  // Evaluate exact abelian Čech H¹ obstruction on a cover nerve and record a ReasoningTrajectory over patch consultation.
  CechObstructionReport evaluate_cech_h1(
      const AdmittedSpace& space,
      const CechCover& cover,
      const CechCocycle1& cocycle,
      const std::vector<std::string>& blocked_patches = {},
      const std::vector<std::size_t>& patch_order = {}) const {
    CechObstructionReport rep;
    const std::string claim = "Čech H¹ gluing analysis in " + space.space.id;
    if (!space.admitted) {
      rep.verdict = Verdict::no(claim, "semantic space " + space.space.id + " is not admitted");
      return rep;
    }

    rep.cech = kategoria::sheaves::check_cech_h1(cover, cocycle);
    rep.verdict = kernel::lift_verdict(rep.cech.verdict);
    if (!rep.verdict.holds()) {
      rep.feedback.add({FeedbackKind::gluing_obstruction,
                        cover.name.empty() ? "cech_cover" : cover.name,
                        rep.verdict.reason,
                        std::string(rep.cech.verdict.piece("cycle")),
                        "resolve non-zero holonomy cycle or codify interpretive hierarchy"});
    }

    std::vector<std::size_t> order = patch_order;
    if (order.empty()) {
      for (std::size_t i = 0; i < cover.patches.size(); i++) order.push_back(i);
    }
    std::set<std::string> blocked_set(blocked_patches.begin(), blocked_patches.end());
    std::vector<SyntaxNode> children;
    for (std::size_t idx : order) {
      if (idx >= cover.patches.size()) continue;
      const std::string& pname = cover.patches[idx];
      auto leaf = SyntaxNode::leaf("patch_" + pname, "patch", pname, "patch:" + pname);
      children.push_back(std::move(leaf));
    }
    SyntaxNode root = SyntaxNode::interior("cech_" + (cover.name.empty() ? "nerve" : cover.name),
                                           "cohomology_class", "cech_h1_merge", std::move(children), "cover:" + cover.name);

    MetaEvaluator ev(space);
    ev.set_leaf_evaluator([&](const SyntaxNode& leaf, const NodeContext&) {
      SemanticValue v;
      v.space_id = space.space.id;
      if (blocked_set.count(leaf.atom)) {
        v.label = "blocked";
        v.properties["blocked"] = "true";
      } else {
        v.label = leaf.atom;
        v.elements = {leaf.atom};
      }
      v.grade = kernel::Grade::B;
      return v;
    });
    ev.register_merge_operator("cech_h1_merge", [&](const SyntaxNode&, const NodeContext&, const std::vector<SemanticValue>&) {
      SemanticValue out;
      out.space_id = space.space.id;
      out.grade = kernel::Grade::A;
      if (rep.cech.is_coboundary) {
        out.label = "H1_trivial";
        out.elements = {"coboundary"};
      } else {
        out.label = "H1_obstruction(hol=" + std::to_string(rep.cech.holonomy) + ")";
        out.ambiguous = true;
        for (Index p : rep.cech.obstruction_cycle) out.elements.push_back(cover.patches[p]);
      }
      return out;
    });
    ev.register_check_hook("cech_h1_gate", [&](const SyntaxNode& node, const NodeContext&, const std::vector<SemanticValue>&,
                                               const SemanticValue&) -> std::vector<CheckEventRecord> {
      CheckEventRecord rec;
      rec.node_id = node.id;
      rec.op = node.op;
      rec.check_name = "cech_h1_gate";
      rec.verdict = rep.verdict;
      rec.report = rep.verdict.reason;
      rec.action = rep.verdict.holds() ? MergeActionKind::accept : MergeActionKind::escalate_to_lean;
      if (!rep.verdict.holds()) {
        rec.action_target = "Noetarium.Category.Sheaf.cech_obstruction";
        rec.feedback = FeedbackItem{FeedbackKind::gluing_obstruction, node.id, rep.verdict.reason,
                                    std::string(rep.cech.verdict.piece("cycle")),
                                    "audit Čech obstruction cycle and preserve local perspectives"};
      }
      return {rec};
    });

    NodeContext root_ctx;
    root_ctx.space_id = space.space.id;
    root_ctx.context_object = cover.name;
    rep.trace = ev.evaluate(root, root_ctx);
    return rep;
  }

  ReasoningOutcome reason(const AdmittedSpace& space, const InterpretationPackage& pkg) const override {
    ReasoningOutcome out{name(), pkg.package_id, kernel::package_digest(pkg), space.space.id, {}, {}, {}};
    if (bound_presheaf_.has_value() && bound_family_.has_value()) {
      const auto rep = evaluate_local_gluing(space, *bound_presheaf_, *bound_family_);
      out.verdict = rep.verdict;
      out.standings["sheaf_gluing"] = rep.gluing.kind;
      out.standings["trajectory_digest"] = rep.trace.trajectory.trajectory_digest_sha256;
      out.feedback = rep.feedback;
      return out;
    }
    if (bound_cover_.has_value() && bound_cocycle_.has_value()) {
      const auto rep = evaluate_cech_h1(space, *bound_cover_, *bound_cocycle_);
      out.verdict = rep.verdict;
      out.standings["cech_h1"] = rep.cech.is_coboundary ? "trivial" : ("obstruction:" + std::to_string(rep.cech.holonomy));
      out.standings["trajectory_digest"] = rep.trace.trajectory.trajectory_digest_sha256;
      out.feedback = rep.feedback;
      return out;
    }
    out.verdict = Verdict::unknown("qualitative sheaf reasoning for " + pkg.package_id,
                                   "no presheaf or Čech cover bound to QualitativeSheafReasoner");
    return out;
  }

 private:
  std::optional<Presheaf> bound_presheaf_;
  std::optional<LocalFamily> bound_family_;
  std::optional<CechCover> bound_cover_;
  std::optional<CechCocycle1> bound_cocycle_;
};

// ============================================================================================================================
// 2. RelationalProceduralReasoner (Non-Metric Rel / Procedural Paths / Refinement / Joint Archive)
// ============================================================================================================================

struct ProceduralSystemSpec {
  std::string name;
  EventQuiver quiver;
  DeterministicSemantics semantics;
  Path left_path;
  Path right_path;
  // Optional quotient/update & rival readout analysis on concrete histories H:
  std::optional<FiniteMap> record_quotient;          // q : H -> R
  std::vector<FiniteMap> concrete_updates;           // generators T_a : H -> H
  std::optional<FiniteMap> primary_readout;          // r_1 : H -> K_1
  std::optional<FiniteMap> rival_readout;            // r_2 : H -> K_2 (for joint realisable archive)
  std::size_t max_trajectory_steps = 3;
};

struct ProceduralReasoningReport {
  Verdict verdict;
  CommutationResult path_commutation;
  std::optional<kategoria::factorization::UpdateResult> primary_update_commutation;
  std::optional<FiniteRelation> minimal_relational_lift;
  std::optional<Verdict> relational_soundness;
  std::optional<kategoria::factorization::TrajectoryResult> trajectory_realizability;
  std::optional<kategoria::factorization::StableRefinementResult> coarsest_refinement;
  std::optional<kategoria::factorization::JointArchiveResult> joint_archive;
  MetaEvaluationTrace left_trace;
  MetaEvaluationTrace right_trace;
  TrajectoryComparison trajectory_diff;
  FeedbackReport feedback;
};

class RelationalProceduralReasoner : public SemanticReasoner {
 public:
  RelationalProceduralReasoner() = default;
  explicit RelationalProceduralReasoner(ProceduralSystemSpec spec) : bound_spec_(std::move(spec)) {}

  std::string name() const override { return "relational_procedural"; }

  Capabilities required_capabilities() const override {
    Capabilities c;
    c.relational = true;  // Strictly non-metric: metric_lipschitz remains false!
    return c;
  }

  ProceduralReasoningReport analyze(const AdmittedSpace& space, const ProceduralSystemSpec& spec, Index trace_initial_state = 0) const {
    ProceduralReasoningReport rep;
    const std::string claim = "relational/procedural analysis of " + (spec.name.empty() ? spec.quiver.name : spec.name) + " in " + space.space.id;
    if (!space.admitted) {
      rep.verdict = Verdict::no(claim, "semantic space " + space.space.id + " is not admitted");
      rep.feedback.add({FeedbackKind::ill_formed_space, space.space.id, rep.verdict.reason, "", "admit a relational space"});
      return rep;
    }

    // 1. Check procedural path commutation I(left_path) = I(right_path).
    rep.path_commutation = kategoria::procedural::check_paths_commute(spec.quiver, spec.semantics, spec.left_path, spec.right_path);
    if (!rep.path_commutation.verdict.holds()) {
      rep.feedback.add({FeedbackKind::update_commutation_failure,
                        spec.left_path.name + " vs " + spec.right_path.name,
                        rep.path_commutation.verdict.reason,
                        std::string(rep.path_commutation.verdict.piece("at")),
                        "procedural order matters: preserve chronological history rather than unordered sets"});
    }

    // 2. Quotient update commutation, minimal Rel lifting, spurious trajectories, and coarsest stable refinement.
    bool update_failure = false;
    bool spurious_found = false;
    if (spec.record_quotient.has_value() && !spec.concrete_updates.empty()) {
      const auto& q = *spec.record_quotient;
      const auto& T0 = spec.concrete_updates[0];
      rep.primary_update_commutation = kategoria::factorization::verify_update_commutation(q, T0, T0.name + "_bar");
      const auto tmin = kategoria::factorization::minimal_relational_update(q, T0, T0.name + "_min");
      rep.minimal_relational_lift = tmin;
      rep.relational_soundness = kernel::lift_verdict(kategoria::factorization::verify_relational_soundness(q, T0, tmin));
      rep.trajectory_realizability = kategoria::factorization::check_trajectory_realizability(q, T0, tmin, spec.max_trajectory_steps);

      if (!rep.primary_update_commutation->verdict.holds()) {
        update_failure = true;
        rep.feedback.add({FeedbackKind::update_commutation_failure,
                          q.name + " ∘ " + T0.name,
                          rep.primary_update_commutation->verdict.reason,
                          std::string(rep.primary_update_commutation->verdict.piece("h1")) + " vs " +
                              std::string(rep.primary_update_commutation->verdict.piece("h2")),
                          "refine record to coarsest stable refinement H/~ or lift to Rel"});
      }
      if (!rep.trajectory_realizability->verdict.holds()) {
        spurious_found = true;
        rep.feedback.add({FeedbackKind::spurious_trajectory,
                          tmin.name,
                          rep.trajectory_realizability->verdict.reason,
                          std::string(rep.trajectory_realizability->verdict.piece("spurious")),
                          "abstract relational trajectory has no concrete history; retain witness refinement"});
      }

      const FiniteMap& ref_readout = spec.primary_readout.has_value() ? *spec.primary_readout : q;
      rep.coarsest_refinement = kategoria::factorization::coarsest_stable_refinement(
          q.domain, spec.concrete_updates, ref_readout, "S_stable");
    }

    // 3. Joint realisable archive of two rival readouts (eliminating spurious cross-combinations).
    if (spec.primary_readout.has_value() && spec.rival_readout.has_value()) {
      rep.joint_archive = kategoria::factorization::build_joint_archive(*spec.primary_readout, *spec.rival_readout, "JointArchive");
    }

    // 4. Record ordered contextual syntax-tree trajectories for both procedural paths and compare them!
    auto build_path_trace = [&](const Path& path, const std::string& root_id) -> MetaEvaluationTrace {
      std::vector<SyntaxNode> step_nodes;
      for (std::size_t i = 0; i < path.events.size(); i++) {
        const Index e = path.events[i];
        const std::string ename = spec.quiver.event_label(e);
        auto leaf = SyntaxNode::leaf(root_id + "_step" + std::to_string(i), "event", ename, "event:" + ename);
        leaf.annotations["event_index"] = std::to_string(e);
        step_nodes.push_back(std::move(leaf));
      }
      SyntaxNode root = SyntaxNode::interior(root_id, "history", "seq_apply", std::move(step_nodes), "path:" + path.name);

      MetaEvaluator ev(space);
      ev.set_context_propagator([&](const NodeContext& parent_ctx, const SyntaxNode&, std::size_t,
                                    const std::vector<SemanticValue>& left_sibs) {
        NodeContext next = parent_ctx;
        if (!left_sibs.empty()) {
          next.attributes["current_state"] = left_sibs.back().label;
          if (left_sibs.back().properties.count("state_idx")) {
            next.attributes["state_idx"] = left_sibs.back().properties.at("state_idx");
          }
        }
        return next;
      });
      ev.set_leaf_evaluator([&](const SyntaxNode& leaf, const NodeContext& ctx) {
        SemanticValue v;
        v.space_id = space.space.id;
        v.grade = kernel::Grade::A;
        const Index cur_state = ctx.attributes.count("state_idx")
                                    ? static_cast<Index>(std::stoul(ctx.attributes.at("state_idx")))
                                    : trace_initial_state;
        const Index ev_idx = static_cast<Index>(std::stoul(leaf.annotations.at("event_index")));
        const auto& tr = spec.semantics.transitions[ev_idx];
        const Index next_state = (cur_state < tr.image.size()) ? tr.image[cur_state] : cur_state;
        v.label = tr.codomain.label(next_state);
        v.elements = {v.label};
        v.properties["state_idx"] = std::to_string(next_state);
        v.properties["applied_event"] = leaf.atom;
        return v;
      });
      ev.register_merge_operator("seq_apply", [&](const SyntaxNode&, const NodeContext& ctx, const std::vector<SemanticValue>& kids) {
        SemanticValue out;
        out.space_id = space.space.id;
        out.grade = kernel::Grade::A;
        if (kids.empty()) {
          out.label = ctx.get("current_state", "init");
        } else {
          out.label = kids.back().label;
          out.elements = {out.label};
        }
        return out;
      });
      ev.register_check_hook("procedural_order_check", [&](const SyntaxNode& node, const NodeContext&,
                                                           const std::vector<SemanticValue>&,
                                                           const SemanticValue& merged) -> std::vector<CheckEventRecord> {
        CheckEventRecord rec;
        rec.node_id = node.id;
        rec.op = node.op;
        rec.check_name = "procedural_order_check";
        if (rep.path_commutation.verdict.holds()) {
          rec.verdict = Verdict::yes("procedural order invariance", "parallel paths commute to " + merged.label, 1);
          rec.action = MergeActionKind::accept;
          rec.report = "paths commute";
        } else {
          rec.verdict = Verdict::unknown("procedural order sensitivity",
                                         "path reaches " + merged.label + ", but alternative order diverges", 1);
          rec.action = MergeActionKind::annotate_report;
          rec.report = "order-sensitive procedural history (" + rep.path_commutation.verdict.reason + ")";
        }
        return {rec};
      });

      NodeContext root_ctx;
      root_ctx.space_id = space.space.id;
      root_ctx.context_object = spec.quiver.state_label(path.src);
      const std::string init_lbl = trace_initial_state < spec.semantics.carriers[path.src].size()
                                       ? spec.semantics.carriers[path.src].label(trace_initial_state)
                                       : ("#" + std::to_string(trace_initial_state));
      root_ctx.attributes["current_state"] = init_lbl;
      root_ctx.attributes["state_idx"] = std::to_string(trace_initial_state);
      return ev.evaluate(root, root_ctx);
    };

    rep.left_trace = build_path_trace(spec.left_path, "path_left");
    rep.right_trace = build_path_trace(spec.right_path, "path_right");
    rep.trajectory_diff = meta::compare_trajectories(rep.left_trace.trajectory, rep.right_trace.trajectory);

    // Aggregate verdict: holds only when paths commute, update commutes (if given), and no spurious trajectories exist.
    const std::size_t examined = rep.path_commutation.verdict.examined +
                                 (rep.primary_update_commutation ? rep.primary_update_commutation->verdict.examined : 0) +
                                 (rep.trajectory_realizability ? rep.trajectory_realizability->verdict.examined : 0);
    if (!rep.path_commutation.verdict.holds() || update_failure || spurious_found) {
      std::vector<std::string> issues;
      if (!rep.path_commutation.verdict.holds()) issues.push_back("noncommutative paths");
      if (update_failure) issues.push_back("update commutation failure (refined via H/~)");
      if (spurious_found) issues.push_back("spurious abstract trajectory");
      rep.verdict = Verdict::no(claim, "relational/procedural obstructions detected: " + detail::join_words(issues), examined)
                        .with("noncommutative", rep.path_commutation.verdict.holds() ? "no" : "yes");
      if (rep.coarsest_refinement.has_value()) {
        rep.verdict.with("refined_classes", std::to_string(rep.coarsest_refinement->quotient_set.size()));
      }
      if (rep.joint_archive.has_value()) {
        rep.verdict.with("joint_realisable", std::to_string(rep.joint_archive->pairs.size()));
      }
    } else {
      rep.verdict = Verdict::yes(claim, "procedural paths commute and all relational/quotient checks hold", examined);
    }
    return rep;
  }

  ReasoningOutcome reason(const AdmittedSpace& space, const InterpretationPackage& pkg) const override {
    ReasoningOutcome out{name(), pkg.package_id, kernel::package_digest(pkg), space.space.id, {}, {}, {}};
    if (!bound_spec_.has_value()) {
      out.verdict = Verdict::unknown("relational/procedural reasoning for " + pkg.package_id,
                                     "no ProceduralSystemSpec bound to RelationalProceduralReasoner");
      return out;
    }
    const auto rep = analyze(space, *bound_spec_);
    out.verdict = rep.verdict;
    out.standings["paths_commute"] = rep.path_commutation.verdict.holds() ? "yes" : "no";
    if (rep.coarsest_refinement.has_value()) {
      out.standings["stable_refinement_classes"] = std::to_string(rep.coarsest_refinement->quotient_set.size());
    }
    if (rep.joint_archive.has_value()) {
      out.standings["joint_archive_pairs"] = std::to_string(rep.joint_archive->pairs.size());
    }
    out.standings["trajectory_status"] = std::string(apodeixis::kernel::word(rep.trajectory_diff.verdict.status));
    out.feedback = rep.feedback;
    return out;
  }

 private:
  std::optional<ProceduralSystemSpec> bound_spec_;
};

// ============================================================================================================================
// 3. DynamicalAttractorReasoner (Non-Metric Open-Dynamical Interpreter (Δ, Ω, A) — Basins & Arrival-Order Bifurcation)
// ============================================================================================================================

struct DynamicalRunResult {
  std::vector<std::set<Index>> state_history;         // reachable Z_t at t = 0..T
  std::vector<std::set<Index>> proposal_history;      // adapted semantic sets A(Ω(Z_t)) ⊆ S at t = 0..T
  std::set<Index> terminal_states;                    // Z_T
  std::set<Index> terminal_proposals;                 // A(Ω(Z_T))
  std::set<Index> fixed_point_attractors;             // z ∈ Z_T with z ∈ Δ(z, u_last) (or absorbing basin states)
  bool converged_singleton = false;                   // |terminal_proposals| == 1
  bool ambiguous_attractor = false;                   // |terminal_proposals| > 1
  MetaEvaluationTrace trace;
};

struct DynamicalComparisonReport {
  Verdict verdict;  // holds: identical terminal semantic basin & clean; fails: bifurcation (distinct semantic basins); undecided: same basin, divergent epistemic trajectory
  DynamicalRunResult left_run;
  DynamicalRunResult right_run;
  bool bifurcated_semantics = false;
  TrajectoryComparison trajectory_diff;
  FeedbackReport feedback;
};

class DynamicalAttractorReasoner : public SemanticReasoner {
 public:
  DynamicalAttractorReasoner() = default;

  // Optionally mark specific internal states as "filtering" (blocking specific voices/inputs once entered).
  void mark_channel_filter(Index state_idx, std::string blocked_voice_label) {
    channel_filters_[state_idx].push_back(std::move(blocked_voice_label));
  }

  std::string name() const override { return "dynamical_attractor"; }

  Capabilities required_capabilities() const override {
    Capabilities c;
    c.open_dynamical = true;  // Strictly non-metric: metric_lipschitz remains false!
    return c;
  }

  // Exact relational reachability simulation over OpenSystemSpec (Δ, Ω, A) with ReasoningTrajectory recording.
  DynamicalRunResult simulate(
      const AdmittedSpace& space,
      Index initial_state,
      const std::vector<Index>& input_sequence,
      const std::string& run_id = "dyn_run") const {
    DynamicalRunResult res;
    if (!space.admitted || !space.space.open_system.has_value()) return res;
    const auto& sys = *space.space.open_system;
    const std::size_t nZ = sys.internal_states.size();
    const std::size_t nU = sys.inputs.size();
    if (initial_state >= nZ) return res;

    auto proposals_of_set = [&](const std::set<Index>& zs) {
      std::set<Index> props;
      for (Index z : zs) {
        for (Index s : sys.proposals_from(z)) props.insert(s);
      }
      return props;
    };

    std::set<Index> cur{initial_state};
    res.state_history.push_back(cur);
    res.proposal_history.push_back(proposals_of_set(cur));

    for (Index u : input_sequence) {
      std::set<Index> next;
      if (u < nU) {
        for (Index z : cur) {
          for (Index zn : sys.transition[z][u]) next.insert(zn);
        }
      }
      cur = std::move(next);
      res.state_history.push_back(cur);
      res.proposal_history.push_back(proposals_of_set(cur));
    }

    res.terminal_states = cur;
    res.terminal_proposals = res.proposal_history.back();
    res.converged_singleton = (res.terminal_proposals.size() == 1);
    res.ambiguous_attractor = (res.terminal_proposals.size() > 1);

    // Detect absorbing/fixed-point states in terminal_states under every input (or under the last input).
    for (Index z : res.terminal_states) {
      bool absorbing_all = true;
      for (Index u = 0; u < nU; u++) {
        const auto& tgts = sys.transition[z][u];
        if (tgts.empty() || std::find(tgts.begin(), tgts.end(), z) == tgts.end()) {
          absorbing_all = false;
          break;
        }
      }
      if (absorbing_all || (!input_sequence.empty() && input_sequence.back() < nU &&
                            std::find(sys.transition[z][input_sequence.back()].begin(),
                                      sys.transition[z][input_sequence.back()].end(), z) !=
                                sys.transition[z][input_sequence.back()].end())) {
        res.fixed_point_attractors.insert(z);
      }
    }

    // Build sequential contextual syntax tree over the input sequence so every evidence/institutional
    // step, channel filtering (blocked voice!), and retained rival semantic reading is logged in ReasoningTrajectory!
    std::vector<SyntaxNode> kids;
    for (std::size_t t = 0; t < input_sequence.size(); t++) {
      const Index u = input_sequence[t];
      const std::string uname = u < nU ? sys.inputs[u] : ("u#" + std::to_string(u));
      auto leaf = SyntaxNode::leaf(run_id + "_t" + std::to_string(t), "input", uname, "input:" + uname);
      leaf.annotations["step"] = std::to_string(t);
      leaf.annotations["input_idx"] = std::to_string(u);
      kids.push_back(std::move(leaf));
    }
    SyntaxNode root = SyntaxNode::interior(run_id, "basin_readout", "dynamical_fold", std::move(kids), "system:" + sys.name);

    MetaEvaluator ev(space);
    ev.set_context_propagator([&](const NodeContext& parent_ctx, const SyntaxNode&, std::size_t child_idx,
                                  const std::vector<SemanticValue>&) {
      NodeContext next = parent_ctx;
      const std::size_t t = std::min(child_idx, res.state_history.size() - 1);
      std::vector<std::string> z_names;
      for (Index z : res.state_history[t]) z_names.push_back(sys.internal_states[z]);
      next.attributes["pre_states"] = detail::join_words(z_names, "|");
      next.attributes["step_t"] = std::to_string(t);
      return next;
    });
    ev.set_leaf_evaluator([&](const SyntaxNode& leaf, const NodeContext&) {
      const std::size_t t = static_cast<std::size_t>(std::stoul(leaf.annotations.at("step")));
      const auto& pre_states = res.state_history[t];
      const auto& post_props = res.proposal_history[t + 1];

      // Check whether any active pre-state filters/blocks this input voice!
      bool blocked_here = false;
      for (Index z : pre_states) {
        auto it = channel_filters_.find(z);
        if (it != channel_filters_.end() &&
            std::find(it->second.begin(), it->second.end(), leaf.atom) != it->second.end()) {
          blocked_here = true;
          break;
        }
      }

      SemanticValue v;
      v.space_id = space.space.id;
      v.grade = kernel::Grade::B;
      if (blocked_here) {
        v.label = "blocked";
        v.properties["blocked"] = "true";
      } else {
        std::vector<std::string> pnames;
        for (Index s : post_props) pnames.push_back(sys.semantic_elements[s]);
        v.elements = pnames;
        v.label = pnames.empty() ? "empty_readout" : detail::join_words(pnames, "|");
        v.ambiguous = (pnames.size() > 1);
      }
      return v;
    });
    ev.register_merge_operator("dynamical_fold", [&](const SyntaxNode&, const NodeContext&, const std::vector<SemanticValue>&) {
      SemanticValue out;
      out.space_id = space.space.id;
      out.grade = kernel::Grade::B;
      std::vector<std::string> pnames;
      for (Index s : res.terminal_proposals) pnames.push_back(sys.semantic_elements[s]);
      out.elements = pnames;
      out.label = pnames.empty() ? "no_proposal" : detail::join_words(pnames, "|");
      out.ambiguous = (pnames.size() > 1);
      return out;
    });
    ev.register_check_hook("attractor_stability_check", [&](const SyntaxNode& node, const NodeContext&,
                                                            const std::vector<SemanticValue>&,
                                                            const SemanticValue& merged) -> std::vector<CheckEventRecord> {
      CheckEventRecord rec;
      rec.node_id = node.id;
      rec.op = node.op;
      rec.check_name = "attractor_stability_check";
      if (res.terminal_proposals.empty()) {
        rec.verdict = Verdict::no("dynamical basin readout", "empty terminal semantic readout (deadlock or unadapted observation)", 1);
        rec.action = MergeActionKind::halt_obstruction;
        rec.report = rec.verdict.reason;
      } else if (res.ambiguous_attractor) {
        rec.verdict = Verdict::unknown("dynamical basin readout",
                                       "multi-valued semantic basin retained (" + merged.label + ")", res.terminal_proposals.size());
        rec.action = MergeActionKind::annotate_report;
        rec.report = "multiple rival semantic elements remain reachable in terminal basin";
      } else {
        rec.verdict = Verdict::yes("dynamical basin readout", "converged to unique semantic element " + merged.label, 1);
        rec.action = MergeActionKind::accept;
        rec.report = "unique terminal attractor readout";
      }
      return {rec};
    });

    NodeContext root_ctx;
    root_ctx.space_id = space.space.id;
    root_ctx.context_object = sys.internal_states[initial_state];
    root_ctx.attributes["system"] = sys.name;
    res.trace = ev.evaluate(root, root_ctx);
    return res;
  }

  // Compare two dynamical trajectories (e.g. same inputs in opposite arrival order or rival institutional priors)
  // to detect semantic bifurcation vs epistemic procedural divergence with identical terminal readout!
  DynamicalComparisonReport compare_trajectories_dynamics(
      const AdmittedSpace& space,
      Index initial_left,
      const std::vector<Index>& inputs_left,
      Index initial_right,
      const std::vector<Index>& inputs_right) const {
    DynamicalComparisonReport rep;
    const std::string claim = "dynamical trajectories in " + space.space.id + " converge to invariant semantic basin";
    if (!space.admitted || !space.space.open_system.has_value()) {
      rep.verdict = Verdict::no(claim, "space " + space.space.id + " does not carry an admitted OpenSystemSpec");
      return rep;
    }

    rep.left_run = simulate(space, initial_left, inputs_left, "dyn_left");
    rep.right_run = simulate(space, initial_right, inputs_right, "dyn_right");
    rep.bifurcated_semantics = (rep.left_run.terminal_proposals != rep.right_run.terminal_proposals);
    rep.trajectory_diff = meta::compare_trajectories(rep.left_run.trace.trajectory, rep.right_run.trace.trajectory);

    const std::size_t examined = rep.left_run.state_history.size() + rep.right_run.state_history.size();
    if (rep.bifurcated_semantics) {
      rep.verdict = Verdict::no(claim,
                                "dynamical bifurcation: trajectories reach distinct semantic basins (" +
                                    rep.left_run.trace.root_value.label + " ≠ " + rep.right_run.trace.root_value.label + ")",
                                examined)
                        .with("left_basin", rep.left_run.trace.root_value.label)
                        .with("right_basin", rep.right_run.trace.root_value.label);
      rep.feedback.add({FeedbackKind::update_commutation_failure,
                        space.space.id,
                        rep.verdict.reason,
                        rep.left_run.trace.root_value.label + " vs " + rep.right_run.trace.root_value.label,
                        "arrival order or institutional prior bifurcates interpretation; preserve both basins"});
    } else if (!rep.trajectory_diff.verdict.holds()) {
      rep.verdict = Verdict::unknown(claim,
                                     "same terminal semantic basin (" + rep.left_run.trace.root_value.label +
                                         "), but epistemic consultation trajectories diverge",
                                     examined)
                        .with("basin", rep.left_run.trace.root_value.label)
                        .with("same_blocked_sources", rep.trajectory_diff.same_blocked_sources ? "yes" : "no");
      rep.feedback.add({FeedbackKind::omitted_distinction,
                        space.space.id,
                        rep.verdict.reason,
                        "blocked_diff=" + std::to_string(rep.trajectory_diff.blocked_only_in_left.size() +
                                                         rep.trajectory_diff.blocked_only_in_right.size()),
                        "audit procedural justice: verify whether voices were silenced en route to the same conclusion"});
    } else {
      rep.verdict = Verdict::yes(claim,
                                 "trajectories converge to identical semantic basin (" + rep.left_run.trace.root_value.label +
                                     ") via identical consultation path",
                                 examined);
    }
    return rep;
  }

  ReasoningOutcome reason(const AdmittedSpace& space, const InterpretationPackage& pkg) const override {
    ReasoningOutcome out{name(), pkg.package_id, kernel::package_digest(pkg), space.space.id, {}, {}, {}};
    const std::string claim = "dynamical attractor reasoning for " + pkg.package_id;
    if (!space.space.open_system.has_value()) {
      out.verdict = Verdict::no(claim, "space has no OpenSystemSpec");
      return out;
    }
    const auto& sys = *space.space.open_system;
    for (const auto& obl : pkg.obligations) {
      if (obl.kind != "dynamical_trajectory") continue;
      Index init_z = 0;
      if (auto it = obl.parameters.find("initial_state"); it != obl.parameters.end()) {
        for (Index z = 0; z < sys.internal_states.size(); z++) {
          if (sys.internal_states[z] == it->second) { init_z = z; break; }
        }
      }
      std::vector<Index> seq;
      if (auto it = obl.parameters.find("inputs"); it != obl.parameters.end()) {
        for (const auto& token : detail::split_csv(it->second)) {
          for (Index u = 0; u < sys.inputs.size(); u++) {
            if (sys.inputs[u] == token) { seq.push_back(u); break; }
          }
        }
      }
      const auto run = simulate(space, init_z, seq, obl.id);
      out.verdict = run.trace.overall_verdict;
      out.standings["terminal_basin"] = run.trace.root_value.label;
      out.standings["attractors"] = std::to_string(run.fixed_point_attractors.size());
      out.standings["trajectory_digest"] = run.trace.trajectory.trajectory_digest_sha256;
      out.feedback = run.trace.feedback;
      return out;
    }
    out.verdict = Verdict::unknown(claim, "no obligation with kind='dynamical_trajectory' found in package");
    return out;
  }

 private:
  std::map<Index, std::vector<std::string>> channel_filters_;
};

}  // namespace hermeneia::reasoner
