// Checks of hermeneia::meta (Contextual Syntax-Tree Semantic Meta-Framework):
//   1. Non-metric poset semantic space evaluation with top-down context propagation and bottom-up merge;
//   2. Merge-triggered check hooks deciding accept, annotate_report, request_external_proposal (LLM hook), escalate_to_lean,
//      and halt_obstruction with exact node localisation;
//   3. Pure external/LLM proposal oracle wrapper enforcing Grade::C unconditionally;
//   4. Left-to-right ordered context propagation demonstrating noncommutative subtree merges;
//   5. Refusal to evaluate on an unadmitted (ill-formed) semantic space category.

#include <hermeneia/meta/tree.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <string>
#include <vector>

using namespace hermeneia;
using namespace hermeneia::meta;
using namespace hermeneia::spaces;
using kategoria::finite::Index;

namespace {

AdmittedSpace make_nonmetric_order_space() {
  const auto C = kategoria::finite::assemble(
      "NormOrder", {"denied", "open", "permitted"},
      {{"id_d", 0, 0}, {"id_o", 1, 1}, {"id_p", 2, 2}, {"d_to_o", 0, 1}, {"o_to_p", 1, 2}, {"d_to_p", 0, 2}},
      {0, 1, 2},
      [](Index g, Index f) -> Index {
        if (g <= 2) return f;
        if (f <= 2) return g;
        if (g == 4 && f == 3) return 5;
        return kategoria::finite::none;
      });
  SemanticSpace sp;
  sp.id = "nonmetric_norm_order";
  sp.family = CarrierFamily::order_lattice;
  sp.category_spec.name = "NormOrder";
  sp.category_spec.category = C;
  return admit_space(sp);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  const auto space = make_nonmetric_order_space();
  s.require("non-metric 3-level order space admitted cleanly", space.admitted && !space.space.is_metric());

  // ---- 1. Contextual syntax tree evaluation with merge-triggered check hooks, LLM request, and Lean escalation -----------
  {
    MetaEvaluator ev(space);

    // Top-down context propagation: refine child context with branch tag.
    ev.set_context_propagator([](const NodeContext& parent, const SyntaxNode& node, std::size_t idx, const std::vector<SemanticValue>&) {
      return parent.with_attr("branch", node.op + "#" + std::to_string(idx));
    });

    // Leaf evaluator: looks up atom reading under active context canon.
    ev.set_leaf_evaluator([](const SyntaxNode& leaf, const NodeContext& ctx) -> SemanticValue {
      if (leaf.atom == "vague_clause") {
        return {ctx.space_id, "open", {"permitted", "denied"}, {{"rank", "1"}}, std::nullopt, kernel::Grade::B, "text", true};
      }
      if (leaf.atom == "strict_ban") {
        return {ctx.space_id, "denied", {"denied"}, {{"rank", "0"}}, std::nullopt, kernel::Grade::A, "statute", false};
      }
      return {ctx.space_id, "permitted", {"permitted"}, {{"rank", "2"}}, std::nullopt, kernel::Grade::A, "statute", false};
    });

    // Merge operator for `conj`: conservative lattice meet (min rank) in non-metric poset!
    ev.register_merge_operator("conj", [](const SyntaxNode&, const NodeContext& ctx, const std::vector<SemanticValue>& kids) -> SemanticValue {
      int min_rank = 2;
      bool any_ambig = false;
      for (const auto& k : kids) {
        const int r = std::stoi(k.properties.at("rank"));
        min_rank = std::min(min_rank, r);
        any_ambig = any_ambig || k.ambiguous;
      }
      const std::string lbl = min_rank == 0 ? "denied" : (min_rank == 1 ? "open" : "permitted");
      return {ctx.space_id, lbl, {lbl}, {{"rank", std::to_string(min_rank)}}, std::nullopt, kernel::Grade::A, "meet", any_ambig};
    });

    // Merge operator for `reconcile`: plugged with a pure external LLM proposal oracle -> MUST carry Grade::C!
    ev.register_merge_operator("reconcile", wrap_external_proposal_oracle(
        [](const SyntaxNode&, const NodeContext& ctx, const std::vector<SemanticValue>&) -> SemanticValue {
          // Even if the raw oracle tries to claim Grade::A, wrapper enforces Grade::C!
          return {ctx.space_id, "permitted", {"permitted"}, {{"rank", "2"}}, std::nullopt, kernel::Grade::A, "", false};
        },
        "llm_reconciler"));

    // Hook 1: whenever a merge sees ambiguity under strict context, trigger request_external_proposal!
    ev.register_check_hook("ambiguity_guard", [](const SyntaxNode& node, const NodeContext& ctx, const std::vector<SemanticValue>& kids, const SemanticValue& merged) {
      std::vector<CheckEventRecord> out;
      if (merged.ambiguous && ctx.get("mode") == "strict") {
        out.push_back({
            node.id, node.op, "ambiguity_guard",
            Verdict::unknown("unambiguous merge at " + node.id, "open texture remains after merge"),
            MergeActionKind::request_external_proposal, "llm_or_jurist",
            "subtree merge retained unresolved ambiguity; requesting candidate reading",
            FeedbackItem{FeedbackKind::external_proposal_requested, node.id, "open texture at " + node.id, merged.label, "supply explicit reading"},
        });
      } else {
        out.push_back({node.id, node.op, "ambiguity_guard", Verdict::yes("unambiguous merge", "clear"), MergeActionKind::accept, "", "clean", std::nullopt});
      }
      (void)kids;
      return out;
    });

    // Hook 2: whenever an external Grade::C proposal enters a merge, automatically escalate to Lean audit!
    ev.register_check_hook("grade_c_audit", [](const SyntaxNode& node, const NodeContext&, const std::vector<SemanticValue>&, const SemanticValue& merged) {
      std::vector<CheckEventRecord> out;
      if (merged.grade == kernel::Grade::C) {
        out.push_back({
            node.id, node.op, "grade_c_audit",
            Verdict::yes("grade-C proposal logged for formal audit", "escalated to Lean"),
            MergeActionKind::escalate_to_lean, "audit_" + node.id,
            "external proposal graded C and queued for Lean 4 axiom verification",
            std::nullopt,
        });
      }
      return out;
    });

    // Build syntax tree: reconcile(conj(vague_clause, allow_clause), allow_clause).
    const SyntaxNode tree = SyntaxNode::interior(
        "root_rec", "provision", "reconcile",
        {
            SyntaxNode::interior("n_conj", "clause", "conj",
                                 {SyntaxNode::leaf("l1", "atom", "vague_clause"),
                                  SyntaxNode::leaf("l2", "atom", "allow_clause")}),
            SyntaxNode::leaf("l3", "atom", "allow_clause"),
        });

    NodeContext root_ctx;
    root_ctx.context_object = "TreatyCtx";
    root_ctx.attributes["mode"] = "strict";

    const auto trace = ev.evaluate(tree, root_ctx);
    s.require("external LLM merge wrapper enforces Grade::C even when oracle claimed Grade::A",
              trace.root_value.grade == kernel::Grade::C && trace.root_value.provenance_tag == "proposal:llm_reconciler");
    s.require("ambiguity hook fired request_external_proposal at exact merge node n_conj",
              trace.external_proposal_requests().size() == 1 && trace.external_proposal_requests()[0].node_id == "n_conj");
    s.require("grade-C audit hook emitted escalate_to_lean at root_rec",
              trace.lean_escalations().size() == 1 && trace.lean_escalations()[0].node_id == "root_rec");
    s.require("trace sealed with 64-hex archeion SHA-256 digest", trace.trace_digest_sha256.size() == 64);
  }

  // ---- 2. Hard obstruction hook localises failure to exact failing merge node and halts ----------------------------------
  {
    MetaEvaluator ev(space);
    ev.set_leaf_evaluator([](const SyntaxNode& leaf, const NodeContext& ctx) -> SemanticValue {
      return {ctx.space_id, leaf.atom, {leaf.atom}, {}, std::nullopt, kernel::Grade::A, "leaf", false};
    });
    ev.register_merge_operator("glue", [](const SyntaxNode&, const NodeContext& ctx, const std::vector<SemanticValue>& kids) -> SemanticValue {
      return {ctx.space_id, kids[0].label + "+" + kids[1].label, {}, {}, std::nullopt, kernel::Grade::A, "glue", false};
    });
    ev.register_check_hook("conflict_halt", [](const SyntaxNode& node, const NodeContext&, const std::vector<SemanticValue>& kids, const SemanticValue&) {
      std::vector<CheckEventRecord> out;
      if (kids.size() == 2 && kids[0].label != kids[1].label) {
        out.push_back({
            node.id, node.op, "conflict_halt",
            Verdict::no("compatible merge at " + node.id, kids[0].label + " conflicts with " + kids[1].label),
            MergeActionKind::halt_obstruction, "obstruction",
            "local readings disagree on merge",
            FeedbackItem{FeedbackKind::gluing_obstruction, node.id, "conflict at " + node.id, kids[0].label + " != " + kids[1].label, "resolve divergence"},
        });
      }
      return out;
    });

    const SyntaxNode bad_tree = SyntaxNode::interior(
        "top", "doc", "glue",
        {
            SyntaxNode::interior("bad_sub", "clause", "glue",
                                 {SyntaxNode::leaf("a", "term", "rock"), SyntaxNode::leaf("b", "term", "island")}),
            SyntaxNode::leaf("c", "term", "rock"),
        });

    const auto trace = ev.evaluate(bad_tree, NodeContext{});
    const auto fail = trace.first_failure();
    s.require("hard obstruction halts evaluation and localises exact failing node bad_sub",
              !trace.is_clean() && trace.halted && trace.halted_at_node == "bad_sub" &&
              fail.has_value() && fail->node_id == "bad_sub" && !trace.feedback.empty());
  }

  // ---- 3. Unadmitted semantic space refused cleanly by MetaEvaluator -----------------------------------------------------
  {
    SemanticSpace broken;
    broken.id = "broken_space";
    broken.category_spec.category.objects = {"X"};
    broken.category_spec.category.arrows = {{"id", 0, 0}};
    broken.category_spec.category.identity = {0};
    broken.category_spec.category.table = {};
    MetaEvaluator ev(admit_space(broken));
    const auto trace = ev.evaluate(SyntaxNode::leaf("x", "a", "t"), NodeContext{});
    s.require("MetaEvaluator refuses unadmitted space category with ill_formed_space feedback",
              trace.overall_verdict.fails() && trace.feedback.size() == 1 &&
              trace.feedback.items[0].kind == FeedbackKind::ill_formed_space);
  }

  // ---- 4. Many-sorted static sort checker (anti-silent-repair), contextual substitution, and authorized action gate -------
  {
    SortSignature sig;
    sig.leaf_sorts["src_reg"] = "packet";
    sig.leaf_sorts["src_desk"] = "packet";
    sig.op_rules["merge"] = {"packet", {"packet", "packet"}};
    sig.op_rules["contains"] = {"claim", {"packet"}};
    sig.op_rules["conj"] = {"claim", {"claim", "claim"}};

    const SyntaxNode good = SyntaxNode::interior(
        "c1", "claim", "contains",
        {SyntaxNode::interior("m1", "packet", "merge",
                              {SyntaxNode::leaf("r", "packet", "src_reg"), SyntaxNode::leaf("d", "packet", "src_desk")})});
    const SyntaxNode bad = SyntaxNode::interior(
        "bad_conj", "claim", "conj",
        {SyntaxNode::leaf("r", "packet", "src_reg"), SyntaxNode::leaf("d", "packet", "src_desk")});

    s.require("well-sorted packet/claim tree passes static sort checker with verbatim digest",
              check_tree_sorts(sig, good).holds() && check_tree_sorts(sig, good).piece("raw_digest").size() == 64);
    s.require("ill-sorted conj(packet, packet) rejected without silent repair at exact node bad_conj",
              check_tree_sorts(sig, bad).fails() && check_tree_sorts(sig, bad).piece("node") == "bad_conj");

    // Contextual substitution: two subterms agree ONLY in the restricted scope reaching occurrence [0, 1]
    // (where scope="restricted"), yet disagree in scope="open". Replacing at [0, 1] preserves root evaluation!
    MetaEvaluator ev(space);
    ContextPropagator prop = [](const NodeContext& ctx, const SyntaxNode&, std::size_t idx, const std::vector<SemanticValue>&) {
      return idx == 1 ? ctx.with_attr("scope", "restricted") : ctx;
    };
    ev.set_context_propagator(prop);
    ev.set_leaf_evaluator([](const SyntaxNode& leaf, const NodeContext& ctx) -> SemanticValue {
      if (leaf.atom == "t_alt") {
        const std::string v = ctx.get("scope") == "restricted" ? "src_desk" : "different_in_open";
        return {ctx.space_id, v, {v}, {}, std::nullopt, kernel::Grade::A, "leaf", false};
      }
      return {ctx.space_id, leaf.atom, {leaf.atom}, {}, std::nullopt, kernel::Grade::A, "leaf", false};
    });
    ev.register_merge_operator("merge", [](const SyntaxNode&, const NodeContext& ctx, const std::vector<SemanticValue>& kids) -> SemanticValue {
      return {ctx.space_id, kids[0].label + "+" + kids[1].label, {}, {}, std::nullopt, kernel::Grade::A, "merge", false};
    });
    ev.register_merge_operator("contains", [](const SyntaxNode&, const NodeContext& ctx, const std::vector<SemanticValue>& kids) -> SemanticValue {
      return {ctx.space_id, "has(" + kids[0].label + ")", {}, {}, std::nullopt, kernel::Grade::A, "contains", false};
    });

    const NodeContext root_ctx = NodeContext{}.with_attr("scope", "open");
    const auto focused = focus_context(good, {0, 1}, root_ctx, prop);
    const auto replaced = substitute_at(good, {0, 1}, SyntaxNode::leaf("d2", "packet", "t_alt"));
    s.require("focus_context threads inherited scope to occurrence [0,1] and contextual substitution preserves root value",
              focused.has_value() && focused->get("scope") == "restricted" &&
              replaced.has_value() &&
              ev.evaluate(good, root_ctx).root_value.label == ev.evaluate(*replaced, root_ctx).root_value.label);

    // Pure Trace-to-Authorized-Action Gate: idempotent scheduling, role/queue/revision checks, and anti-replay!
    auto is_perm = [](const NodeContext& c) { return c.get("cross_merge") == "yes"; };
    auto grant = [](const NodeContext& c) { return c.with_attr("cross_merge", "yes"); };
    const DocketState init{NodeContext{}.with_attr("cross_merge", "no"), 0, false};
    const DocketState q1 = schedule_review(init, true);
    const DocketState q2 = schedule_review(q1, true);
    s.require("schedule_review is idempotent and leaves context and revision unchanged",
              q1.queued && q2.queued && q1.revision == 0 && q2.revision == 0 && !is_perm(q1.context));
    s.require("observer approval refused with wrong_role; unqueued approval refused with no_queued_request",
              authorize_transition(q1, {ActorRole::observer, 0}, is_perm, grant).disposition == GateDisposition::wrong_role &&
              authorize_transition(init, {ActorRole::reviewer, 0}, is_perm, grant).disposition == GateDisposition::no_queued_request);
    const auto granted = authorize_transition(q1, {ActorRole::reviewer, 0}, is_perm, grant);
    const auto replayed = authorize_transition(granted.docket, {ActorRole::reviewer, 0}, is_perm, grant);
    s.require("authorized reviewer grants transition, increments revision, and immediate replay returns stale_revision",
              granted.disposition == GateDisposition::granted && is_perm(granted.docket.context) &&
              granted.docket.revision == 1 && !granted.docket.queued &&
              replayed.disposition == GateDisposition::stale_revision && replayed.docket.revision == 1);
  }

  // ---- 5. ReasoningTrajectory recording & epistemic procedural justice comparison -----------------------------------------
  {
    // Same commutative semantic structure (admitting testimony from two parties P_resident and P_agency),
    // evaluated under two different syntax trees (order reversed) and one procedure that blocks P_resident!
    MetaEvaluator ev(space);
    ev.set_leaf_evaluator([](const SyntaxNode& leaf, const NodeContext& ctx) -> SemanticValue {
      if (ctx.get("block_" + leaf.atom) == "yes") {
        SemanticValue v{ctx.space_id, "blocked", {}, {{"blocked", "true"}}, std::nullopt, kernel::Grade::B, "leaf", false};
        return v;
      }
      return {ctx.space_id, "admitted", {leaf.atom}, {}, std::nullopt, kernel::Grade::B, "leaf", false};
    });
    ev.register_merge_operator("combine_any", [](const SyntaxNode&, const NodeContext& ctx, const std::vector<SemanticValue>& kids) -> SemanticValue {
      const bool ok = kids[0].label == "admitted" || kids[1].label == "admitted";
      return {ctx.space_id, ok ? "admitted" : "denied", {}, {}, std::nullopt, kernel::Grade::B, "merge", false};
    });

    const SyntaxNode tree_res_first = SyntaxNode::interior(
        "t1", "claim", "combine_any",
        {SyntaxNode::leaf("l1", "evidence", "resident", "voice:resident"),
         SyntaxNode::leaf("l2", "evidence", "agency", "voice:agency")});
    const SyntaxNode tree_ag_first = SyntaxNode::interior(
        "t2", "claim", "combine_any",
        {SyntaxNode::leaf("l2", "evidence", "agency", "voice:agency"),
         SyntaxNode::leaf("l1", "evidence", "resident", "voice:resident")});

    const auto tr1 = ev.evaluate(tree_res_first, NodeContext{});
    const auto tr2 = ev.evaluate(tree_ag_first, NodeContext{});
    const auto tr_blocked = ev.evaluate(tree_res_first, NodeContext{}.with_attr("block_resident", "yes"));

    s.require("reasoning trajectory is recorded with 64-hex SHA-256 digest and exact consultation order",
              tr1.trajectory.trajectory_digest_sha256.size() == 64 &&
              tr1.trajectory.consultation_order() == std::vector<std::string>{"voice:resident", "voice:agency"});

    // Reversed syntax tree yields the EXACT SAME terminal value ("admitted") and same consulted set,
    // yet consultation order diverges — flagged explicitly as undecided (procedural divergence)!
    const auto cmp_order = compare_trajectories(tr1.trajectory, tr2.trajectory);
    s.require("reordered syntax tree yields identical terminal value yet flags procedural consultation-order divergence",
              cmp_order.same_terminal_value && cmp_order.same_consulted_sources &&
              !cmp_order.same_consultation_order && cmp_order.verdict.undecided());

    // Blocking voice:resident STILL yields the exact same terminal value ("admitted" via agency),
    // yet epistemic trajectory comparison catches that voice:resident was excluded/silenced!
    const auto cmp_silenced = compare_trajectories(tr1.trajectory, tr_blocked.trajectory);
    s.require("silenced voice yields same terminal value yet compare_trajectories catches exact excluded source voice:resident",
              cmp_silenced.same_terminal_value && !cmp_silenced.same_consulted_sources &&
              !cmp_silenced.same_blocked_sources && cmp_silenced.verdict.undecided() &&
              cmp_silenced.blocked_only_in_right == std::vector<std::string>{"voice:resident"});
  }

  return s.done();
}
