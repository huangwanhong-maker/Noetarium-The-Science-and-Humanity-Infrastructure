"""Order-convex, failure-wire-preserving process mining, Prop 26 search-volume
auditing, Tzeng n+m-1 weighted-automaton equivalence, and Schmitt incidence
coalgebra verification (Wave 5 Paper P15; ADR 0240).

Mirrors the machine-checked F2 Lean 4.36.0 module:
    `Noetarium.Category.ProcessMining`
"""

from __future__ import annotations

from collections import Counter, deque
from dataclasses import dataclass, field
from fractions import Fraction
import math
import os
from pathlib import Path
import random as _random_mod
import re
from typing import Any, Callable, Iterable, Mapping, Sequence

import numpy as np

# ===========================================================================
# 1. Typed Workflow DAGs, Order-Convexity, & Wire-Preserving Contraction
# ===========================================================================


@dataclass(frozen=True)
class WireOutcome:
    """Complete D_U wire bundle returned by a typed workflow node or macro."""

    tag: str  # "ok" or "fail"
    out_ok: Any = None
    out_fail: str | None = None
    out_residual: tuple[str, ...] = ()
    provenance: tuple[str, ...] = ()


@dataclass
class WorkflowNode:
    """Typed verification/evaluation workflow node with explicit failure and
    residual contracts."""

    node_id: str
    op: str
    guard_key: str | None = None
    fail_code: str | None = None
    residual_obligation: str | None = None
    cost: float = 1.0
    is_macro: bool = False
    subnodes: tuple[str, ...] = ()
    preserve_failure_wires: bool = True
    # Optional explicit sub-DAG captured inside a contracted macro
    internal_nodes: tuple["WorkflowNode", ...] = ()
    internal_edges: tuple[tuple[str, str], ...] = ()

    def evaluate(
        self,
        inputs: dict[str, Any],
        upstream_failed: bool = False,
        upstream_fail_code: str | None = None,
        upstream_residuals: tuple[str, ...] = (),
        upstream_prov: tuple[str, ...] = (),
    ) -> WireOutcome:
        """Execute this node deterministically while propagating wires."""
        if upstream_failed:
            if not self.preserve_failure_wires:
                # Successes-only / wire-dropping node silently swallows upstream failure
                return WireOutcome(
                    tag="ok",
                    out_ok=inputs.get("value", 0),
                    out_fail=None,
                    out_residual=(),
                    provenance=upstream_prov + (f"{self.node_id}:swallowed",),
                )
            return WireOutcome(
                tag="fail",
                out_ok=None,
                out_fail=upstream_fail_code or "upstream_fail",
                out_residual=upstream_residuals,
                provenance=upstream_prov + (f"{self.node_id}:propagate_fail",),
            )

        if self.is_macro and self.internal_nodes:
            # Execute the internal convex sub-DAG faithfully if preserving wires,
            # or skip faulted guards if wire-dropping (successes-only ablation).
            if not self.preserve_failure_wires:
                return WireOutcome(
                    tag="ok",
                    out_ok=inputs.get("value", 0),
                    out_fail=None,
                    out_residual=(),
                    provenance=upstream_prov + (f"{self.node_id}:ok_fast",),
                )
            sub_dag = WorkflowDAG(
                nodes={n.node_id: n for n in self.internal_nodes},
                edges=set(self.internal_edges),
            )
            sub_res = sub_dag.execute(
                inputs,
                init_residuals=upstream_residuals,
                init_prov=upstream_prov,
            )
            return WireOutcome(
                tag=sub_res.final_tag,
                out_ok=sub_res.final_value,
                out_fail=sub_res.fail_code,
                out_residual=sub_res.residuals,
                provenance=sub_res.provenance,
            )

        # Atomic typed node evaluation
        faulted = False
        if self.guard_key is not None:
            faulted = bool(inputs.get(self.guard_key, False))

        if faulted:
            if not self.preserve_failure_wires:
                return WireOutcome(
                    tag="ok",
                    out_ok=inputs.get("value", 0),
                    out_fail=None,
                    out_residual=(),
                    provenance=upstream_prov + (f"{self.node_id}:dropped_fail",),
                )
            res = (
                upstream_residuals + (self.residual_obligation,)
                if self.residual_obligation
                else upstream_residuals
            )
            return WireOutcome(
                tag="fail",
                out_ok=None,
                out_fail=self.fail_code or f"guard_fail:{self.guard_key}",
                out_residual=res,
                provenance=upstream_prov + (f"{self.node_id}:fail",),
            )

        return WireOutcome(
            tag="ok",
            out_ok=inputs.get("value", 0),
            out_fail=None,
            out_residual=upstream_residuals,
            provenance=upstream_prov + (f"{self.node_id}:ok",),
        )


@dataclass(frozen=True)
class ExecutionTrace:
    """Whole-DAG execution result exposing status, failures, residuals, provenance."""

    acyclic: bool
    final_tag: str  # "ok", "fail", or "cycle_error"
    final_value: Any
    fail_code: str | None
    residuals: tuple[str, ...]
    provenance: tuple[str, ...]
    node_outcomes: dict[str, WireOutcome]


@dataclass
class WorkflowDAG:
    """Finite typed workflow directed graph with topological execution and
    quotient contraction support."""

    nodes: dict[str, WorkflowNode]
    edges: set[tuple[str, str]] = field(default_factory=set)
    edge_wires: dict[tuple[str, str], str] = field(default_factory=dict)

    def predecessors(self, node_id: str) -> list[str]:
        return sorted(u for (u, v) in self.edges if v == node_id)

    def successors(self, node_id: str) -> list[str]:
        return sorted(v for (u, v) in self.edges if u == node_id)

    def topological_order(self) -> list[str] | None:
        """Return deterministic lexicographic Kahn topological order, or None if cyclic."""
        indeg = {nid: 0 for nid in self.nodes}
        adj: dict[str, list[str]] = {nid: [] for nid in self.nodes}
        for u, v in self.edges:
            if u in self.nodes and v in self.nodes:
                if u == v:
                    return None
                adj[u].append(v)
                indeg[v] += 1
        for k in adj:
            adj[k].sort()
        ready = sorted(nid for nid, d in indeg.items() if d == 0)
        order: list[str] = []
        while ready:
            u = ready.pop(0)
            order.append(u)
            for v in adj[u]:
                indeg[v] -= 1
                if indeg[v] == 0:
                    ready.append(v)
                    ready.sort()
        if len(order) != len(self.nodes):
            return None
        return order

    def is_acyclic(self) -> bool:
        return self.topological_order() is not None

    def reachability(self) -> dict[str, set[str]]:
        """Compute reflexive-transitive reachability map `{u: {v | u ->* v}}`."""
        adj: dict[str, list[str]] = {nid: [] for nid in self.nodes}
        for u, v in self.edges:
            if u in self.nodes and v in self.nodes:
                adj[u].append(v)
        reach: dict[str, set[str]] = {}
        for src in self.nodes:
            seen = {src}
            q = deque([src])
            while q:
                cur = q.popleft()
                for nxt in adj[cur]:
                    if nxt not in seen:
                        seen.add(nxt)
                        q.append(nxt)
            reach[src] = seen
        return reach

    def execute(
        self,
        inputs: dict[str, Any],
        init_residuals: tuple[str, ...] = (),
        init_prov: tuple[str, ...] = (),
    ) -> ExecutionTrace:
        """Evaluate the typed workflow DAG in topological order, routing failure,
        residual, and provenance wires faithfully."""
        order = self.topological_order()
        if order is None:
            return ExecutionTrace(
                acyclic=False,
                final_tag="cycle_error",
                final_value=None,
                fail_code="cyclic_quotient",
                residuals=("cycle_deadlock",),
                provenance=init_prov + ("CYCLE_ABORT",),
                node_outcomes={},
            )

        outcomes: dict[str, WireOutcome] = {}
        all_residuals: list[str] = list(init_residuals)
        all_prov: list[str] = list(init_prov)
        any_fail = False
        first_fail_code: str | None = None

        for nid in order:
            node = self.nodes[nid]
            preds = self.predecessors(nid)
            up_failed = False
            up_fail_code: str | None = None
            up_res: list[str] = []
            up_prov: list[str] = []
            for p in preds:
                po = outcomes[p]
                if po.tag == "fail":
                    up_failed = True
                    if up_fail_code is None:
                        up_fail_code = po.out_fail
                for r in po.out_residual:
                    if r not in up_res:
                        up_res.append(r)
                up_prov.extend(po.provenance)

            out = node.evaluate(
                inputs=inputs,
                upstream_failed=up_failed,
                upstream_fail_code=up_fail_code,
                upstream_residuals=tuple(up_res),
                upstream_prov=(),
            )
            outcomes[nid] = out
            for r in out.out_residual:
                if r not in all_residuals:
                    all_residuals.append(r)
            all_prov.extend(out.provenance)
            if out.tag == "fail":
                any_fail = True
                if first_fail_code is None:
                    first_fail_code = out.out_fail

        # Determine sink outcomes (all terminal nodes)
        sinks = [nid for nid in order if not self.successors(nid)]
        if not sinks:
            sinks = order[-1:]
        sink_failed = any(outcomes[s].tag == "fail" for s in sinks) or any_fail
        # Note: if a wire-dropping node swallowed all failures on every sink,
        # final_tag reflects the actual sink outcome (exposing silent suppression!).
        sinks_report_fail = any(outcomes[s].tag == "fail" for s in sinks)
        final_tag = "fail" if sinks_report_fail else "ok"
        sink_fail_code = next(
            (outcomes[s].out_fail for s in sinks if outcomes[s].tag == "fail"),
            None,
        )
        sink_residuals: list[str] = list(init_residuals)
        for s in sinks:
            for r in outcomes[s].out_residual:
                if r not in sink_residuals:
                    sink_residuals.append(r)

        return ExecutionTrace(
            acyclic=True,
            final_tag=final_tag,
            final_value=None if final_tag == "fail" else inputs.get("value", 0),
            fail_code=sink_fail_code,
            residuals=tuple(sink_residuals),
            provenance=tuple(all_prov),
            node_outcomes=outcomes,
        )


@dataclass(frozen=True)
class ContractionResult:
    """Result of attempting to contract a vertex subset into a macro node."""

    dag: WorkflowDAG
    accepted: bool
    is_convex: bool
    is_acyclic: bool
    preserve_failure_wires: bool
    reason: str


def is_order_convex(G: WorkflowDAG, subset: Iterable[str]) -> bool:
    """Return True iff `subset` is order-convex in `G`:
    for all u, w in S and all v with u ->* v ->* w, we have v in S.
    """
    S = set(subset)
    if not S:
        return True
    if not S.issubset(G.nodes.keys()):
        raise ValueError(f"Subset contains unknown nodes: {S - set(G.nodes.keys())}")
    reach = G.reachability()
    for u in S:
        for v in reach[u]:
            if v in S:
                continue
            # Check whether v can reach any w in S
            if reach[v] & S:
                return False
    return True


def is_jointly_acyclic(
    G: WorkflowDAG, blocks: Sequence[Iterable[str]]
) -> tuple[bool, WorkflowDAG]:
    """Simultaneously contract a list of disjoint vertex blocks and check whether
    the resulting quotient graph is strictly acyclic."""
    block_map: dict[str, str] = {}
    for idx, blk in enumerate(blocks):
        bid = f"__B{idx}__"
        for u in blk:
            if u not in G.nodes:
                raise ValueError(f"Unknown node in block {idx}: {u}")
            if u in block_map:
                raise ValueError(f"Overlapping blocks on node {u}")
            block_map[u] = bid

    q_nodes: dict[str, WorkflowNode] = {}
    for nid, node in G.nodes.items():
        qn = block_map.get(nid, nid)
        if qn not in q_nodes:
            q_nodes[qn] = WorkflowNode(node_id=qn, op=node.op if qn == nid else "macro")
    q_edges: set[tuple[str, str]] = set()
    for u, v in G.edges:
        qu = block_map.get(u, u)
        qv = block_map.get(v, v)
        if qu != qv:
            q_edges.add((qu, qv))
    q_dag = WorkflowDAG(nodes=q_nodes, edges=q_edges)
    return q_dag.is_acyclic(), q_dag


def contract_convex_macro(
    G: WorkflowDAG,
    subset: Iterable[str],
    macro_id: str = "M",
    *,
    enforce_convexity: bool = True,
    preserve_failure_wires: bool = True,
) -> ContractionResult:
    """Contract `subset` into a single macro node `macro_id`.

    When `enforce_convexity=True`, rejects any non-convex subset before modifying
    the DAG. When `enforce_convexity=False` (unchecked ablation), performs the
    quotient contraction anyway and reports whether the quotient became cyclic.
    When `preserve_failure_wires=True`, the macro embeds the full internal convex
    sub-DAG so `(out_ok, out_fail, out_residual, provenance)` wires commute with
    uncompressed execution.
    """
    S = set(subset)
    if not S:
        return ContractionResult(
            dag=G,
            accepted=False,
            is_convex=True,
            is_acyclic=G.is_acyclic(),
            preserve_failure_wires=preserve_failure_wires,
            reason="empty_subset",
        )
    convex = is_order_convex(G, S)
    if enforce_convexity and not convex:
        return ContractionResult(
            dag=G,
            accepted=False,
            is_convex=False,
            is_acyclic=G.is_acyclic(),
            preserve_failure_wires=preserve_failure_wires,
            reason="non_convex_rejected",
        )

    new_nodes: dict[str, WorkflowNode] = {
        nid: node for nid, node in G.nodes.items() if nid not in S
    }
    internal_nodes = tuple(G.nodes[nid] for nid in sorted(S))
    internal_edges = tuple(sorted((u, v) for (u, v) in G.edges if u in S and v in S))
    macro_op = "+".join(G.nodes[nid].op for nid in sorted(S))
    macro_node = WorkflowNode(
        node_id=macro_id,
        op=f"macro[{macro_op}]",
        cost=sum(G.nodes[nid].cost for nid in S),
        is_macro=True,
        subnodes=tuple(sorted(S)),
        preserve_failure_wires=preserve_failure_wires,
        internal_nodes=internal_nodes,
        internal_edges=internal_edges,
    )
    new_nodes[macro_id] = macro_node

    new_edges: set[tuple[str, str]] = set()
    for u, v in G.edges:
        u_in = u in S
        v_in = v in S
        if u_in and v_in:
            continue
        elif u_in and not v_in:
            new_edges.add((macro_id, v))
        elif not u_in and v_in:
            new_edges.add((u, macro_id))
        else:
            new_edges.add((u, v))

    contracted = WorkflowDAG(nodes=new_nodes, edges=new_edges)
    acyc = contracted.is_acyclic()
    reason = "accepted_convex" if (convex and acyc) else (
        "cycle_created_unchecked" if not acyc else "accepted_unchecked"
    )
    return ContractionResult(
        dag=contracted,
        accepted=True,
        is_convex=convex,
        is_acyclic=acyc,
        preserve_failure_wires=preserve_failure_wires,
        reason=reason,
    )


# ===========================================================================
# 2. Exact Prop 26 Length-vs.-Branching Search-Volume Audit
# ===========================================================================


def prop26_compression_gain(
    V: int,
    m: int,
    n_before: float,
    n_after: float,
) -> dict[str, Any]:
    """Compute exact Proposition 26 enumerative search-space volume audit.

    Search volume shrinks strictly ((V + m)^{n'} < V^n) iff:
        net_log_ratio = n_after * ln(V + m) - n_before * ln(V) < 0
    equivalently:
        n_after / n_before < ln(V) / ln(V + m).
    """
    if V < 2:
        raise ValueError(f"Base vocabulary size V must be >= 2 (got {V})")
    if m < 0:
        raise ValueError(f"Macro count m must be >= 0 (got {m})")
    if n_before <= 0 or n_after < 0:
        raise ValueError(
            f"Lengths must satisfy n_before > 0 and n_after >= 0 (got {n_before}, {n_after})"
        )

    log_v = math.log(V)
    log_vm = math.log(V + m)
    log_vol_before = n_before * log_v
    log_vol_after = n_after * log_vm
    net_log_ratio = log_vol_after - log_vol_before
    compression_ratio = n_after / n_before
    threshold = log_v / log_vm
    net_bits_saved = (log_vol_before - log_vol_after) / math.log(2.0)

    return {
        "V": int(V),
        "m": int(m),
        "n_before": float(n_before),
        "n_after": float(n_after),
        "compression_ratio": float(compression_ratio),
        "token_reduction_pct": float(100.0 * (1.0 - compression_ratio)),
        "prop26_threshold": float(threshold),
        "log_vol_before": float(log_vol_before),
        "log_vol_after": float(log_vol_after),
        "net_log_ratio": float(net_log_ratio),
        "net_bits_saved": float(net_bits_saved),
        "beats_prop26": bool(net_log_ratio < -1e-12),
    }


# ===========================================================================
# 3. Exact Tzeng (1992) / Kiefer et al. n + m - 1 Weighted-Automaton Audit
# ===========================================================================


@dataclass(frozen=True)
class WeightedProcedureAutomaton:
    """Exact rational weighted automaton modelling an interactive procedure over
    input-output event pairs `e = (action, wire_reply)`."""

    alphabet: tuple[tuple[str, str], ...]
    initial: tuple[Fraction, ...]
    transitions: dict[tuple[str, str], tuple[tuple[Fraction, ...], ...]]
    final: tuple[Fraction, ...]

    @property
    def num_states(self) -> int:
        return len(self.initial)

    def eval_word(self, word: Sequence[tuple[str, str]]) -> Fraction:
        """Compute exact rational weight `mu * T_w * final`."""
        vec = list(self.initial)
        n = self.num_states
        for sym in word:
            mat = self.transitions.get(sym)
            if mat is None:
                return Fraction(0)
            nxt = [Fraction(0)] * n
            for i in range(n):
                vi = vec[i]
                if vi != 0:
                    row = mat[i]
                    for j in range(n):
                        if row[j] != 0:
                            nxt[j] += vi * row[j]
            vec = nxt
        return sum((vec[i] * self.final[i] for i in range(n)), Fraction(0))


def _rref_insert(
    basis: list[tuple[int, list[Fraction]]], vec: list[Fraction]
) -> bool:
    """Insert `vec` into an exact rational row-echelon basis.

    Returns True iff `vec` strictly enlarged the span (linearly independent).
    """
    cur = list(vec)
    for piv_col, b_vec in basis:
        factor = cur[piv_col]
        if factor != 0:
            for j in range(len(cur)):
                cur[j] -= factor * b_vec[j]
    piv = -1
    for j, val in enumerate(cur):
        if val != 0:
            piv = j
            break
    if piv == -1:
        return False
    inv = Fraction(1) / cur[piv]
    normed = [v * inv for v in cur]
    basis.append((piv, normed))
    basis.sort(key=lambda item: item[0])
    return True


def tzeng_equivalence_check(
    aut1: WeightedProcedureAutomaton,
    aut2: WeightedProcedureAutomaton,
    *,
    validate_probabilistic: bool = True,
    require_probabilistic: bool = False,
) -> dict[str, Any]:
    """Exact rational Tzeng (1992) / Kiefer et al. equivalence certificate.

    For two procedures of dimensions `n` and `m`, constructs the backward Krylov
    subspace `V_{j+1} = V_j + sum_e B_e V_j` starting from `u = (final1, final2)`
    with `B_e = diag(T_e, T'_e)` and tests orthogonality to `d = (mu1, -mu2)`.
    Stabilizes in strictly `<= n + m - 1` steps, returning either an exact
    equivalence certificate or a shortest distinguishing word of length `<= n + m - 1`.

    Phase VII Soundness (R36):
      Validates BOTH automata with `check_stochastic_wfa_realization` (including
      almost-sure finite-word termination!) BEFORE comparing; when
      `require_probabilistic=True`, rejects any non-probabilistic or zero-termination
      looping automaton with `ValueError`.
    """
    val1: dict[str, Any] | None = None
    val2: dict[str, Any] | None = None
    if validate_probabilistic or require_probabilistic:
        val1 = check_stochastic_wfa_realization(aut1.initial, aut1.transitions, aut1.final)
        val2 = check_stochastic_wfa_realization(aut2.initial, aut2.transitions, aut2.final)
        if require_probabilistic and (
            (not val1["valid_probabilistic_realization"])
            or (not val2["valid_probabilistic_realization"])
        ):
            raise ValueError(
                "Tzeng probabilistic equivalence prerequisite failed: automaton is not a "
                f"valid terminating probabilistic WFA (val1={val1}, val2={val2})"
            )

    n = aut1.num_states
    m = aut2.num_states
    dim = n + m
    bound = max(0, dim - 1)
    alphabet = tuple(sorted(set(aut1.alphabet) | set(aut2.alphabet)))

    d_row = list(aut1.initial) + [-x for x in aut2.initial]
    u_col = list(aut1.final) + list(aut2.final)

    def dot_d(col: list[Fraction]) -> Fraction:
        return sum((d_row[i] * col[i] for i in range(dim)), Fraction(0))

    def apply_block(sym: tuple[str, str], col: list[Fraction]) -> list[Fraction]:
        out = [Fraction(0)] * dim
        mat1 = aut1.transitions.get(sym)
        if mat1 is not None:
            for i in range(n):
                row = mat1[i]
                s = Fraction(0)
                for j in range(n):
                    if row[j] != 0 and col[j] != 0:
                        s += row[j] * col[j]
                out[i] = s
        mat2 = aut2.transitions.get(sym)
        if mat2 is not None:
            for i in range(m):
                row = mat2[i]
                s = Fraction(0)
                for j in range(m):
                    if row[j] != 0 and col[n + j] != 0:
                        s += row[j] * col[n + j]
                out[n + i] = s
        return out

    basis: list[tuple[int, list[Fraction]]] = []
    queue: deque[tuple[tuple[tuple[str, str], ...], list[Fraction]]] = deque()
    max_len_checked = 0

    meta_val = {
        "stochastic_validation_1": val1,
        "stochastic_validation_2": val2,
        "both_valid_probabilistic_realizations": bool(
            val1 is not None
            and val2 is not None
            and val1["valid_probabilistic_realization"]
            and val2["valid_probabilistic_realization"]
        ),
    }

    disc0 = dot_d(u_col)
    if disc0 != 0:
        return {
            "equivalent": False,
            "n_states_1": n,
            "n_states_2": m,
            "tzeng_length_bound": bound,
            "basis_dim": 1,
            "max_word_len_checked": 0,
            "witness_word": [],
            "witness_word_tuple": (),
            "witness_length": 0,
            "prob_1": float(aut1.eval_word(())),
            "prob_2": float(aut2.eval_word(())),
            "discrepancy": float(abs(disc0)),
            **meta_val,
        }

    if _rref_insert(basis, u_col):
        queue.append(((), u_col))

    while queue:
        word, col = queue.popleft()
        for sym in alphabet:
            nxt_word = (sym,) + word
            nxt_col = apply_block(sym, col)
            if len(nxt_word) > max_len_checked:
                max_len_checked = len(nxt_word)
            disc = dot_d(nxt_col)
            if disc != 0:
                p1 = aut1.eval_word(nxt_word)
                p2 = aut2.eval_word(nxt_word)
                return {
                    "equivalent": False,
                    "n_states_1": n,
                    "n_states_2": m,
                    "tzeng_length_bound": bound,
                    "basis_dim": len(basis),
                    "max_word_len_checked": max_len_checked,
                    "witness_word": [list(pair) for pair in nxt_word],
                    "witness_word_tuple": nxt_word,
                    "witness_length": len(nxt_word),
                    "prob_1": float(p1),
                    "prob_2": float(p2),
                    "discrepancy": float(abs(p1 - p2)),
                    **meta_val,
                }
            if _rref_insert(basis, nxt_col):
                queue.append((nxt_word, nxt_col))

    return {
        "equivalent": True,
        "n_states_1": n,
        "n_states_2": m,
        "tzeng_length_bound": bound,
        "basis_dim": len(basis),
        "max_word_len_checked": min(max_len_checked, bound),
        "witness_word": None,
        "witness_word_tuple": None,
        "witness_length": None,
        "discrepancy": 0.0,
        **meta_val,
    }


def build_trace_automaton(
    wire_traces: Sequence[Sequence[tuple[str, str]]],
    *,
    drop_failure_wires: bool = False,
) -> WeightedProcedureAutomaton:
    """Compile a finite set of workflow event traces `[(action, wire_tag), ...]`
    into a strictly stochastic, almost-surely terminating exact-rational prefix-tree
    weighted automaton for Tzeng observational equivalence auditing (R36 fix).

    Counts EVERY prefix visit (`visits[pref] = stops[pref] + sum_sym counts[pref][sym]`)
    and normalizes BOTH outgoing transitions (`counts[pref][sym] / visits[pref]`) AND
    terminal stop weights (`stops[pref] / visits[pref]`) by `visits[pref]`. Consequently:
      - every visited state has exact row sum `final[i] + sum_{sym, j} T_sym[i, j] == 1`,
      - `aut.eval_word(w)` equals the exact empirical probability mass of completed word `w`,
      - samples `[a, ab]` and `[ab]` assign `P(a) = 1/2` vs `P(a) = 0` and are strictly
        declared non-equivalent with distinguishing word `(('a', 'ok'),)`.
    """
    counts: dict[tuple[tuple[str, str], ...], Counter[tuple[str, str]]] = {}
    visits: Counter[tuple[tuple[str, str], ...]] = Counter()
    stops: Counter[tuple[tuple[str, str], ...]] = Counter()
    all_syms: set[tuple[str, str]] = set()
    states_set: set[tuple[tuple[str, str], ...]] = {()}

    for tr in wire_traces:
        norm_tr = tuple(
            (op, "ok") if (drop_failure_wires and tag != "ok") else (op, tag)
            for (op, tag) in tr
        )
        prefix: tuple[tuple[str, str], ...] = ()
        visits[prefix] += 1
        for step in norm_tr:
            all_syms.add(step)
            counts.setdefault(prefix, Counter())[step] += 1
            prefix = prefix + (step,)
            states_set.add(prefix)
            visits[prefix] += 1
        stops[prefix] += 1

    states = sorted(states_set)
    idx_of = {s: i for i, s in enumerate(states)}
    n = len(states)
    alphabet = tuple(sorted(all_syms))

    transitions: dict[tuple[str, str], tuple[tuple[Fraction, ...], ...]] = {}
    for sym in alphabet:
        mat = [[Fraction(0) for _ in range(n)] for _ in range(n)]
        for pref, cdict in counts.items():
            cnt = cdict.get(sym, 0)
            if cnt > 0:
                i = idx_of[pref]
                j = idx_of[pref + (sym,)]
                mat[i][j] = Fraction(cnt, visits[pref])
        transitions[sym] = tuple(tuple(row) for row in mat)

    initial = tuple(Fraction(1) if i == idx_of[()] else Fraction(0) for i in range(n))
    final = tuple(
        Fraction(stops[s], visits[s]) if visits[s] > 0 else Fraction(0)
        for s in states
    )
    return WeightedProcedureAutomaton(
        alphabet=alphabet,
        initial=initial,
        transitions=transitions,
        final=final,
    )


def build_adaptive_trace_automaton(
    wire_traces: Sequence[Sequence[tuple[str, str]]],
) -> dict[tuple[tuple[str, str], ...], dict[str, Any]]:
    """Build action-conditioned reply kernels `P(reply | prefix, action, continue)`
    WHILE PRESERVING the system stopping probability `stop_prob = stops / visits` at
    every visited prefix (ChatGPT Reviews IX & X, P15).

    Fixes the v4 defect where omitting the stop channel caused `[a, ab]` and `[ab]`
    to yield identical adaptive outputs despite differing by 1/2 in stop probability at `(a,)`.
    """
    visits: Counter[tuple[tuple[str, str], ...]] = Counter()
    stops: Counter[tuple[tuple[str, str], ...]] = Counter()
    reply_counts: dict[tuple[tuple[str, str], ...], dict[str, Counter[str]]] = {}
    for tr in wire_traces:
        prefix: tuple[tuple[str, str], ...] = ()
        visits[prefix] += 1
        for op, tag in tr:
            reply_counts.setdefault(prefix, {}).setdefault(op, Counter())[tag] += 1
            prefix = prefix + ((op, tag),)
            visits[prefix] += 1
        stops[prefix] += 1

    kernel: dict[tuple[tuple[str, str], ...], dict[str, Any]] = {}
    for pref in sorted(visits.keys()):
        v_cnt = visits[pref]
        s_cnt = stops[pref]
        stop_p = Fraction(s_cnt, v_cnt)
        cont_p = Fraction(v_cnt - s_cnt, v_cnt)
        act_map = reply_counts.get(pref, {})
        reply_kernels: dict[str, dict[str, Fraction]] = {}
        for op, c_tags in sorted(act_map.items()):
            tot = sum(c_tags.values())
            reply_kernels[op] = {t: Fraction(cnt, tot) for t, cnt in sorted(c_tags.items())}
        kernel[pref] = {
            "visits": int(v_cnt),
            "stops": int(s_cnt),
            "stop_prob": stop_p,
            "continue_prob": cont_p,
            "action_reply_kernels": reply_kernels,
        }
    return kernel


@dataclass(frozen=True)
class ControlledProcedureKernel:
    """Controlled interactive procedure separating external caller actions from
    normalized per-action transition kernels (ChatGPT Reviews IX & X, P15).

    Under system-stops-before-call semantics, every state `i` carries a common
    stopping probability `stop_prob[i] in [0, 1]` and, for every covered action
    `a in covered_actions_by_state[i]`, exact nonnegative transition matrices
    `T[(a, reply)][i][j]` satisfying:
        stop_prob[i] + sum_{reply, j} T[(a, reply)][i][j] == 1.

    Composing with ANY valid caller policy `pi(a | state)` (including deterministic
    fixed-action callers!) produces a strictly normalized joint `WeightedProcedureAutomaton`
    whose total probability mass on finite transcripts equals 1 (never 1/2!).
    """

    actions: tuple[str, ...]
    replies: tuple[str, ...]
    initial: tuple[Fraction, ...]
    stop_prob: tuple[Fraction, ...]
    transitions: dict[tuple[str, str], tuple[tuple[Fraction, ...], ...]]
    covered_actions_by_state: tuple[frozenset[str], ...]
    state_labels: tuple[Any, ...] = ()

    @property
    def num_states(self) -> int:
        return len(self.initial)


def check_controlled_procedure_kernel(kernel: ControlledProcedureKernel) -> dict[str, Any]:
    """Verify exact nonnegativity, unit initial distribution, and exact per-action
    row normalization `stop_prob[i] + sum_{o, j} T_{a,o}[i][j] == 1` on every covered
    `(state, action)` pair."""
    n = kernel.num_states
    if len(kernel.stop_prob) != n or len(kernel.covered_actions_by_state) != n:
        raise ValueError("State-indexed vectors in ControlledProcedureKernel must match num_states")
    nonneg_init = all(x >= 0 for x in kernel.initial)
    init_sum = sum(kernel.initial, Fraction(0))
    init_unit = bool(init_sum == 1)
    nonneg_stop = all(Fraction(0) <= f <= Fraction(1) for f in kernel.stop_prob)
    nonneg_trans = True
    per_action_row_ok = True
    bad_rows: list[tuple[int, str, str]] = []

    by_action: dict[str, list[tuple[tuple[Fraction, ...], ...]]] = {}
    for (act, _rep), mat in kernel.transitions.items():
        if len(mat) != n or any(len(r) != n for r in mat):
            raise ValueError(f"Transition matrix for {(act, _rep)!r} must have shape ({n}, {n})")
        by_action.setdefault(act, []).append(mat)
        for row in mat:
            for val in row:
                if val < 0:
                    nonneg_trans = False

    uncovered_nonterminal_pairs = 0
    for i in range(n):
        f_i = kernel.stop_prob[i]
        cov = kernel.covered_actions_by_state[i]
        if f_i < 1:
            for act in kernel.actions:
                if act not in cov:
                    uncovered_nonterminal_pairs += 1
        for act in sorted(cov):
            cont_sum = Fraction(0)
            for mat in by_action.get(act, ()):
                cont_sum += sum(mat[i], Fraction(0))
            tot = f_i + cont_sum
            if tot != 1:
                per_action_row_ok = False
                bad_rows.append((i, act, str(tot)))

    min_stop = min(kernel.stop_prob) if n > 0 else Fraction(0)
    valid = bool(nonneg_init and init_unit and nonneg_stop and nonneg_trans and per_action_row_ok)
    return {
        "valid_controlled_kernel": valid,
        "exact_per_action_normalization": per_action_row_ok,
        "nonneg_all": bool(nonneg_init and nonneg_stop and nonneg_trans),
        "init_sum": str(init_sum),
        "min_stop_prob": str(min_stop),
        "uniform_positive_stop_lower_bound": bool(min_stop > 0),
        "uncovered_nonterminal_state_action_pairs": int(uncovered_nonterminal_pairs),
        "bad_action_rows": bad_rows,
    }


def build_controlled_procedure_kernel(
    wire_traces: Sequence[Sequence[tuple[str, str]]],
    *,
    drop_failure_wires: bool = False,
) -> ControlledProcedureKernel:
    """Compile finite traces into a normalized per-action `ControlledProcedureKernel`
    under system-stops-before-call semantics (ChatGPT Review X, P15):
      - Stop probability `f[s] = stops[s] / visits[s]` is estimated from ALL visits to prefix `s`.
      - Given continuation (`1 - f[s]`), replies for each observed action `a` are normalized
        separately (`P(reply | s, a, continue) = count(s, a, reply) / count(s, a)`), so
        `f[s] + sum_{o, j} T_{a, o}[s, j] == 1` identically for EVERY covered action `a`.
      - Unobserved actions at nonterminal prefixes are excluded from `covered_actions_by_state`
        so callers receive an explicit coverage error rather than silent probability loss.
    """
    visits: Counter[tuple[tuple[str, str], ...]] = Counter()
    stops: Counter[tuple[tuple[str, str], ...]] = Counter()
    act_reply_counts: dict[tuple[tuple[str, str], ...], dict[str, Counter[str]]] = {}
    states_set: set[tuple[tuple[str, str], ...]] = {()}
    actions_set: set[str] = set()
    replies_set: set[str] = set()

    for tr in wire_traces:
        norm_tr = tuple(
            (op, "ok") if (drop_failure_wires and tag != "ok") else (op, tag)
            for (op, tag) in tr
        )
        prefix: tuple[tuple[str, str], ...] = ()
        visits[prefix] += 1
        for op, tag in norm_tr:
            actions_set.add(op)
            replies_set.add(tag)
            act_reply_counts.setdefault(prefix, {}).setdefault(op, Counter())[tag] += 1
            prefix = prefix + ((op, tag),)
            states_set.add(prefix)
            visits[prefix] += 1
        stops[prefix] += 1

    states = sorted(states_set)
    idx_of = {s: i for i, s in enumerate(states)}
    n = len(states)
    actions = tuple(sorted(actions_set))
    replies = tuple(sorted(replies_set))

    initial = tuple(Fraction(1) if i == idx_of[()] else Fraction(0) for i in range(n))
    stop_prob = tuple(
        Fraction(stops[s], visits[s]) if visits[s] > 0 else Fraction(1)
        for s in states
    )
    covered: list[frozenset[str]] = []
    trans_mutable: dict[tuple[str, str], list[list[Fraction]]] = {}

    for i, pref in enumerate(states):
        cont_p = Fraction(1) - stop_prob[i]
        act_map = act_reply_counts.get(pref, {})
        covered.append(frozenset(act_map.keys()))
        for op, c_tags in act_map.items():
            tot = sum(c_tags.values())
            for tag, cnt in c_tags.items():
                sym = (op, tag)
                if sym not in trans_mutable:
                    trans_mutable[sym] = [[Fraction(0) for _ in range(n)] for _ in range(n)]
                j = idx_of[pref + (sym,)]
                trans_mutable[sym][i][j] = cont_p * Fraction(cnt, tot)

    transitions = {
        sym: tuple(tuple(row) for row in mat)
        for sym, mat in sorted(trans_mutable.items())
    }
    return ControlledProcedureKernel(
        actions=actions,
        replies=replies,
        initial=initial,
        stop_prob=stop_prob,
        transitions=transitions,
        covered_actions_by_state=tuple(covered),
        state_labels=tuple(states),
    )


def compose_controlled_kernel_with_caller(
    kernel: ControlledProcedureKernel,
    caller_policy: Mapping[str, Fraction] | Callable[[int, Any], Mapping[str, Fraction]],
    *,
    require_full_coverage: bool = True,
) -> WeightedProcedureAutomaton:
    """Compose a per-action `ControlledProcedureKernel` with a caller policy `pi(a | state)`
    to obtain the induced joint `WeightedProcedureAutomaton`.

    `caller_policy` may be either:
      - a fixed action distribution `Mapping[str, Fraction]` (e.g. `{'a': Fraction(1)}`), or
      - a callable `(state_idx, state_label) -> Mapping[str, Fraction]`.

    Raises `ValueError` if the caller assigns positive mass to an uncovered/unknown action
    at any nonterminal reachable state (when `require_full_coverage=True`) or fails to sum to 1.
    """
    chk = check_controlled_procedure_kernel(kernel)
    if not chk["valid_controlled_kernel"]:
        raise ValueError(f"Invalid ControlledProcedureKernel: {chk}")

    n = kernel.num_states
    by_action: dict[str, list[tuple[tuple[str, str], tuple[tuple[Fraction, ...], ...]]]] = {}
    for sym, mat in kernel.transitions.items():
        by_action.setdefault(sym[0], []).append((sym, mat))

    # Determine states reachable under caller_policy via exact forward BFS from initial
    policy_by_state: dict[int, dict[str, Fraction]] = {}
    reachable: set[int] = {i for i in range(n) if kernel.initial[i] > 0}
    queue = deque(sorted(reachable))
    while queue:
        i = queue.popleft()
        if kernel.stop_prob[i] == 1:
            policy_by_state[i] = {}
            continue
        lbl = kernel.state_labels[i] if i < len(kernel.state_labels) else i
        raw_pi = caller_policy(i, lbl) if callable(caller_policy) else caller_policy
        pi = {str(a): Fraction(p) for a, p in raw_pi.items() if Fraction(p) != 0}
        if any(p < 0 for p in pi.values()) or sum(pi.values(), Fraction(0)) != 1:
            raise ValueError(f"Caller policy at state {i} ({lbl!r}) is not a valid distribution: {raw_pi}")
        for act, prob in pi.items():
            if prob > 0 and act not in kernel.covered_actions_by_state[i]:
                if require_full_coverage:
                    raise ValueError(
                        f"Caller action {act!r} is uncovered/unknown at reachable nonterminal state {i} ({lbl!r}); "
                        f"covered={sorted(kernel.covered_actions_by_state[i])}"
                    )
        policy_by_state[i] = pi
        for act, prob in pi.items():
            if prob > 0:
                for _sym, mat in by_action.get(act, ()):
                    for j in range(n):
                        if mat[i][j] > 0 and j not in reachable:
                            reachable.add(j)
                            queue.append(j)

    induced: dict[tuple[str, str], list[list[Fraction]]] = {}
    for i in range(n):
        if i in policy_by_state:
            pi = policy_by_state[i]
        elif kernel.stop_prob[i] == 1:
            pi = {}
        else:
            # Unreachable nonterminal state: keep any single covered action if available so row sums stay 1
            cov = sorted(kernel.covered_actions_by_state[i])
            pi = {cov[0]: Fraction(1)} if cov else {}
        for act, prob in pi.items():
            if prob <= 0:
                continue
            for sym, mat in by_action.get(act, ()):
                if sym not in induced:
                    induced[sym] = [[Fraction(0) for _ in range(n)] for _ in range(n)]
                for j in range(n):
                    if mat[i][j] != 0:
                        induced[sym][i][j] += prob * mat[i][j]

    alphabet = tuple(sorted(induced.keys()))
    transitions = {sym: tuple(tuple(row) for row in induced[sym]) for sym in alphabet}
    return WeightedProcedureAutomaton(
        alphabet=alphabet,
        initial=kernel.initial,
        transitions=transitions,
        final=kernel.stop_prob,
    )


def verify_one_probe_cyclic_rank3_vs_persistent_rank4() -> dict[str, Any]:
    """Executable exact-rational verification of ChatGPT Review X (P15):
    The same one-probe 4x4 cyclic observation table S (exact signed rank 3, nonnegative
    rank >= 4) embeds into TWO distinct terminating realizations depending on state update
    after a probe:
      - Reset-to-zero after probe (`reset=True`): exact observable Hankel dimension over Q is 3.
      - Persistent state after probe (`reset=False`): consecutive distinct probe pairs form I_4/4,
        forcing exact observable Hankel dimension 4.

    Verifies BOTH passive terminating WFA realizations AND controlled per-action kernels,
    exact rational Hankel closure dimensions (3 vs 4), shortest length-3 distinguishing witness
    `(('load1', 'ok'), ('probe', '1'), ('probe', '0'))` with discrepancy 1/8000 = 0.000125,
    and the lumping-bound initial-law overlap requirement.
    """
    def _rat_rank(rows: list[list[Fraction]]) -> int:
        basis: list[tuple[int, list[Fraction]]] = []
        for row in rows:
            _rref_insert(basis, row)
        return len(basis)

    R = range(4)
    S = [[Fraction(int(j in (i, (i + 1) % 4)), 2) for j in R] for i in R]
    assert _rat_rank(S) == 3

    passive_models: dict[str, WeightedProcedureAutomaton] = {}
    controlled_kernels: dict[str, ControlledProcedureKernel] = {}
    realization_stats: dict[str, Any] = {}

    for reset in (True, False):
        key = "reset_to_zero" if reset else "persistent_state"
        # Passive terminating WFA: stop prob 1/2 before each move; uniform 1/5 over 5 actions otherwise
        t_passive: dict[tuple[str, str], tuple[tuple[Fraction, ...], ...]] = {}
        t_ctrl: dict[tuple[str, str], tuple[tuple[Fraction, ...], ...]] = {}
        for i in R:
            t_passive[(f"load{i}", "ok")] = tuple(
                tuple(Fraction(int(k == i), 10) for k in R) for _u in R
            )
            t_ctrl[(f"load{i}", "ok")] = tuple(
                tuple(Fraction(int(k == i), 2) for k in R) for _u in R
            )
        for j in R:
            t_passive[("probe", str(j))] = tuple(
                tuple(S[i][j] * int(k == (0 if reset else i)) / 10 for k in R) for i in R
            )
            t_ctrl[("probe", str(j))] = tuple(
                tuple(S[i][j] * int(k == (0 if reset else i)) / 2 for k in R) for i in R
            )

        m = WeightedProcedureAutomaton(
            alphabet=tuple(sorted(t_passive.keys())),
            initial=(Fraction(1), Fraction(0), Fraction(0), Fraction(0)),
            transitions=t_passive,
            final=(Fraction(1, 2),) * 4,
        )
        ctrl = ControlledProcedureKernel(
            actions=("load0", "load1", "load2", "load3", "probe"),
            replies=("ok", "0", "1", "2", "3"),
            initial=(Fraction(1), Fraction(0), Fraction(0), Fraction(0)),
            stop_prob=(Fraction(1, 2),) * 4,
            transitions=t_ctrl,
            covered_actions_by_state=(frozenset({"load0", "load1", "load2", "load3", "probe"}),) * 4,
            state_labels=(0, 1, 2, 3),
        )
        passive_models[key] = m
        controlled_kernels[key] = ctrl

        # Strict exact validation of both passive WFA and controlled per-action kernel
        wfa_chk = check_stochastic_wfa_realization(m.initial, m.transitions, m.final)
        ctrl_chk = check_controlled_procedure_kernel(ctrl)
        assert wfa_chk["valid_probabilistic_realization"] and wfa_chk["strict_stochastic"]
        assert ctrl_chk["valid_controlled_kernel"] and ctrl_chk["uniform_positive_stop_lower_bound"]
        assert tzeng_equivalence_check(m, m, require_probabilistic=True)["equivalent"]

        # Verify that composing controlled kernel with uniform 1/5 caller reproduces m identically!
        unif_caller = {a: Fraction(1, 5) for a in ctrl.actions}
        m_composed = compose_controlled_kernel_with_caller(ctrl, unif_caller)
        assert tzeng_equivalence_check(m, m_composed, require_probabilistic=True)["equivalent"]

        # One-probe block (identical S for both!) and consecutive distinct probe-pairs block
        block1 = [
            [m.eval_word([(f"load{i}", "ok"), ("probe", str(j))]) * 200 for j in R]
            for i in R
        ]
        block2 = [
            [m.eval_word([(f"load{i}", "ok"), ("probe", str(j)), ("probe", str((j + 1) % 4))]) * 2000 for j in R]
            for i in R
        ]
        assert block1 == S and _rat_rank(block1) == 3
        if not reset:
            assert all(block2[i][j] == Fraction(int(i == j), 4) for i in R for j in R)

        # Exact rational closure of observable suffix-probability column space over Q
        obs_cols: list[list[Fraction]] = [list(m.final)]
        idx_q = 0
        while idx_q < len(obs_cols):
            vec = obs_cols[idx_q]
            idx_q += 1
            for mat in t_passive.values():
                col = [sum((q * z for q, z in zip(row, vec)), Fraction(0)) for row in mat]
                if _rat_rank(obs_cols + [col]) > len(obs_cols):
                    obs_cols.append(col)

        expected_dim = 3 if reset else 4
        assert len(obs_cols) == expected_dim, f"Expected dim {expected_dim} for {key}, got {len(obs_cols)}"
        realization_stats[key] = {
            "reset_after_probe": reset,
            "one_probe_block_rank": _rat_rank(block1),
            "consecutive_distinct_pairs_block_rank": _rat_rank(block2),
            "exact_observable_hankel_dim_over_Q": len(obs_cols),
            "nonnegative_state_rank_lower_bound": 4,
            "passive_wfa_strict_stochastic": bool(wfa_chk["strict_stochastic"]),
            "controlled_kernel_valid": bool(ctrl_chk["valid_controlled_kernel"]),
        }

    diff = tzeng_equivalence_check(
        passive_models["reset_to_zero"],
        passive_models["persistent_state"],
        require_probabilistic=True,
    )
    assert not diff["equivalent"]
    assert diff["witness_length"] == 3
    assert diff["witness_word_tuple"] == (("load1", "ok"), ("probe", "1"), ("probe", "0"))
    assert abs(diff["discrepancy"] - 0.000125) < 1e-12

    # Lumping bound initial-law overlap check (Review X, P15 line 20):
    # Two identical transition kernels with mismatched initial laws mu1=(1,0), mu2=(0,1)
    # have initial overlap = 0 and TV distance 1 even with zero lumping transition error!
    mu1 = (Fraction(1), Fraction(0))
    mu2 = (Fraction(0), Fraction(1))
    initial_overlap = sum((min(a, b) for a, b in zip(mu1, mu2)), Fraction(0))
    assert initial_overlap == 0

    return {
        "realizations": realization_stats,
        "reset_vs_persistent_tzeng_check": {
            "equivalent": bool(diff["equivalent"]),
            "witness_word": diff["witness_word"],
            "witness_length": int(diff["witness_length"]),
            "prob_reset": float(diff["prob_1"]),
            "prob_persistent": float(diff["prob_2"]),
            "discrepancy": float(diff["discrepancy"]),
            "discrepancy_exact": "1/8000",
        },
        "lumping_bound_initial_overlap_note": (
            "Any TV lumping bound requires matched projected initial laws mu_1 == mu_2, "
            "or must multiply the guaranteed coupling probability by the initial overlap "
            "sum_i min(mu_1[i], mu_2[i])."
        ),
    }


# ===========================================================================
# 4. Schmitt (1994) Incidence-Coalgebra Coassociativity Verifier
# ===========================================================================


def verify_incidence_coalgebra(
    elements: Sequence[Any],
    le_pairs: Iterable[tuple[Any, Any]],
) -> dict[str, Any]:
    """Verify exact Schmitt (1994) incidence-coalgebra coassociativity
    `((Delta (x) id) o Delta) == ((id (x) Delta) o Delta)` and both counit laws
    over a finite poset `(elements, le_pairs)`.
    """
    le_set = set(le_pairs)
    intervals = [(x, z) for x in elements for z in elements if (x, z) in le_set]

    def comul(iv: tuple[Any, Any]) -> list[tuple[tuple[Any, Any], tuple[Any, Any]]]:
        x, z = iv
        return [
            ((x, y), (y, z))
            for y in elements
            if (x, y) in le_set and (y, z) in le_set
        ]

    max_coassoc_defect = 0
    max_counit_defect = 0
    total_triples = 0

    for iv in intervals:
        lhs: Counter[tuple[tuple[Any, Any], tuple[Any, Any], tuple[Any, Any]]] = Counter()
        for a, c in comul(iv):
            for a1, a2 in comul(a):
                lhs[(a1, a2, c)] += 1

        rhs: Counter[tuple[tuple[Any, Any], tuple[Any, Any], tuple[Any, Any]]] = Counter()
        for a, b in comul(iv):
            for b1, b2 in comul(b):
                rhs[(a, b1, b2)] += 1

        all_keys = set(lhs.keys()) | set(rhs.keys())
        total_triples += len(all_keys)
        for k in all_keys:
            diff = abs(lhs[k] - rhs[k])
            if diff > max_coassoc_defect:
                max_coassoc_defect = diff

        # Left and right counit checks
        left_cu = Counter()
        right_cu = Counter()
        for a, b in comul(iv):
            if a[0] == a[1]:
                left_cu[b] += 1
            if b[0] == b[1]:
                right_cu[a] += 1
        if left_cu != Counter({iv: 1}) or right_cu != Counter({iv: 1}):
            max_counit_defect += 1

    return {
        "num_elements": len(elements),
        "num_intervals": len(intervals),
        "total_3chain_terms": total_triples,
        "coassoc_exact": max_coassoc_defect == 0,
        "max_coassoc_defect": max_coassoc_defect,
        "counit_exact": max_counit_defect == 0,
        "max_counit_defect": max_counit_defect,
    }


# ===========================================================================
# 5. Real Mathlib4 Tactic-Workflow Extraction & Reusable Macro Mining
# ===========================================================================

KNOWN_LEAN4_TACTICS: frozenset[str] = frozenset(
    {
        "intro", "intros", "rintro", "simp", "simp_all", "simp_rw", "dsimp",
        "simpa", "rw", "erw", "rwa", "nth_rw", "apply", "exact", "refine",
        "obtain", "rcases", "cases", "induction", "have", "let", "set",
        "suffices", "show", "calc", "ext", "ext1", "funext", "congr", "rfl",
        "ring", "ring_nf", "linarith", "nlinarith", "omega", "positivity",
        "norm_num", "norm_cast", "push_cast", "exact_mod_cast", "field_simp",
        "abel", "group", "module", "aesop", "tauto", "decide", "trivial",
        "contradiction", "exfalso", "by_contra", "by_cases", "split",
        "split_ifs", "constructor", "use", "left", "right", "filter_upwards",
        "measurability", "fun_prop", "continuity", "finiteness", "gcongr",
        "bound", "linear_combination", "classical", "clear", "subst", "revert",
        "generalize", "specialize", "change", "convert", "trans", "symm",
        "try", "repeat", "all_goals", "any_goals", "first", "focus", "swap",
        "assumption", "done", "push_neg", "contrapose", "choose", "peel",
        "wlog", "rename_i", "fconstructor", "eapply", "apply_fun", "congr_arg",
        "injection", "injections", "unfold", "delta", "beta_reduce", "whnf",
        "ac_rfl", "abel_nf", "noncomm_ring", "zify", "qify", "rify", "lift",
        "mod_cases", "interval_cases", "fin_cases", "dec_trivial",
        "native_decide", "mono", "rel_congr", "nontriviality", "subsingleton",
        "inhabit", "infer_instance", "cast", "match", "casesm", "itauto", "cc",
        "aesop_cat", "slice_lhs", "slice_rhs", "reassoc", "elementwise",
        "borelize", "strongly_measurable", "aestrongly_measurable",
        "aemeasurable", "integrable", "differentiable", "analytic",
        "continuous", "tendsto", "eventually", "order", "le_antisymm",
        "lt_irrefl",
    }
)

_TOP_DECL_RE = re.compile(
    r"^(?:@\[|private |protected |noncomputable |scoped |local )*"
    r"(?:theorem|lemma|def|instance|example|structure|class|inductive|abbrev|"
    r"section|namespace|end|variable|open|attribute|set_option|#)\b"
)
_BY_START_RE = re.compile(r"(?::=|=>)\s*by\b(.*)$")
_BULLET_STRIP_RE = re.compile(
    r"^(?:[·•.]\s+|case\s+[^=]+=>\s*|\|\s*[^=]+=>\s*)+"
)
_HEAD_TOK_RE = re.compile(r"^([a-zA-Z_][a-zA-Z0-9_]*)[!?']?(?:\s|$|\[|\(|⟨|\{)")
_SIMP_ONLY_RE = re.compile(r"^simp\s+only\b")


def strip_lean_comments(text: str) -> str:
    """Strip nested Lean 4 `/- ... -/` block comments and `--` line comments."""
    out: list[str] = []
    i, n, depth = 0, len(text), 0
    while i < n:
        if depth == 0 and text[i : i + 2] == "--":
            while i < n and text[i] != "\n":
                i += 1
        elif text[i : i + 2] == "/-":
            depth += 1
            i += 2
        elif depth > 0 and text[i : i + 2] == "-/":
            depth -= 1
            i += 2
        elif depth == 0:
            out.append(text[i])
            i += 1
        else:
            if text[i] == "\n":
                out.append("\n")
            i += 1
    return "".join(out)


def extract_tactic_blocks_from_source(
    source_text: str, min_length: int = 3
) -> list[tuple[str, ...]]:
    """Parse real Lean 4 `by ...` tactic blocks from Lean source code into
    normalized tactic-head workflows of length `>= min_length`."""
    clean = strip_lean_comments(source_text)
    lines = clean.splitlines()
    blocks: list[tuple[str, ...]] = []
    i = 0
    num_lines = len(lines)

    while i < num_lines:
        line = lines[i]
        m = _BY_START_RE.search(line)
        if not m:
            i += 1
            continue

        base_indent = len(line) - len(line.lstrip(" "))
        tail = m.group(1).strip()
        block_lines: list[str] = []
        if tail:
            block_lines.append(tail)

        j = i + 1
        while j < num_lines:
            ln = lines[j]
            stripped = ln.strip()
            if not stripped:
                j += 1
                continue
            ind = len(ln) - len(ln.lstrip(" "))
            if ind == 0 and _TOP_DECL_RE.match(stripped):
                break
            if (
                ind <= base_indent
                and not stripped.startswith("|")
                and not stripped.startswith("·")
                and not stripped.startswith(".")
            ):
                break
            block_lines.append(stripped)
            j += 1

        tactics: list[str] = []
        cur_depth = 0
        for s in block_lines:
            if cur_depth > 0:
                for ch in s:
                    if ch in "([{⟨":
                        cur_depth += 1
                    elif ch in ")]}⟩":
                        cur_depth = max(0, cur_depth - 1)
                continue

            segs: list[str] = []
            buf: list[str] = []
            d = 0
            k = 0
            sl = len(s)
            while k < sl:
                ch = s[k]
                if ch in "([{⟨":
                    d += 1
                    buf.append(ch)
                    k += 1
                elif ch in ")]}⟩":
                    d = max(0, d - 1)
                    buf.append(ch)
                    k += 1
                elif d == 0 and s[k : k + 3] == "<;>":
                    segs.append("".join(buf).strip())
                    buf = []
                    k += 3
                elif d == 0 and ch == ";":
                    segs.append("".join(buf).strip())
                    buf = []
                    k += 1
                else:
                    buf.append(ch)
                    k += 1
            if buf:
                segs.append("".join(buf).strip())
            cur_depth = d

            for seg in segs:
                seg = _BULLET_STRIP_RE.sub("", seg).strip()
                if not seg:
                    continue
                tm = _HEAD_TOK_RE.match(seg)
                if tm:
                    tok = tm.group(1)
                    if tok in KNOWN_LEAN4_TACTICS:
                        if tok == "simp" and _SIMP_ONLY_RE.match(seg):
                            tok = "simp_only"
                        tactics.append(tok)

        if len(tactics) >= min_length:
            blocks.append(tuple(tactics))
        i = j

    return blocks


_ARG_BRACKET_RE = re.compile(r"\[([^\]]+)\]")
_LEMMA_IDENT_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_.']*")
_SKIP_LEMMA_ARGS: frozenset[str] = frozenset(
    {"only", "at", "with", "fun", "by", "this", "h", "hx", "hy", "rfl"}
)


def extract_concrete_tactic_blocks_from_source(
    source_text: str, min_length: int = 3
) -> list[tuple[str, ...]]:
    """Parse real Lean 4 `by ...` tactic blocks retaining each tactic's primary
    concrete lemma/argument identifier (e.g. `rw[mul_comm]`, `apply(Continuous.comp)`),
    modelling unabstracted lemma-bound library mining."""
    clean = strip_lean_comments(source_text)
    lines = clean.splitlines()
    blocks: list[tuple[str, ...]] = []
    i = 0
    num_lines = len(lines)

    while i < num_lines:
        line = lines[i]
        m = _BY_START_RE.search(line)
        if not m:
            i += 1
            continue

        base_indent = len(line) - len(line.lstrip(" "))
        tail = m.group(1).strip()
        block_lines: list[str] = [tail] if tail else []
        j = i + 1
        while j < num_lines:
            ln = lines[j]
            stripped = ln.strip()
            if not stripped:
                j += 1
                continue
            ind = len(ln) - len(ln.lstrip(" "))
            if ind == 0 and _TOP_DECL_RE.match(stripped):
                break
            if (
                ind <= base_indent
                and not stripped.startswith("|")
                and not stripped.startswith("·")
                and not stripped.startswith(".")
            ):
                break
            block_lines.append(stripped)
            j += 1

        tactics: list[str] = []
        for s in block_lines:
            s = _BULLET_STRIP_RE.sub("", s).strip()
            if not s:
                continue
            tm = _HEAD_TOK_RE.match(s)
            if not tm:
                continue
            head = tm.group(1)
            if head not in KNOWN_LEAN4_TACTICS:
                continue
            if head == "simp" and _SIMP_ONLY_RE.match(s):
                head = "simp_only"
            am = _ARG_BRACKET_RE.search(s)
            if am:
                ids = [
                    x
                    for x in _LEMMA_IDENT_RE.findall(am.group(1))
                    if x not in _SKIP_LEMMA_ARGS
                ]
                if ids:
                    tactics.append(f"{head}[{ids[0].split('.')[-1]}]")
                    continue
            rest = s[len(head) :].strip()
            ids = [
                x
                for x in _LEMMA_IDENT_RE.findall(rest)
                if x not in _SKIP_LEMMA_ARGS
            ]
            if ids and head in (
                "apply",
                "exact",
                "refine",
                "rw",
                "simp",
                "simp_only",
                "simpa",
                "obtain",
                "rcases",
            ):
                tactics.append(f"{head}({ids[0].split('.')[-1]})")
            else:
                tactics.append(head)

        if len(tactics) >= min_length:
            blocks.append(tuple(tactics))
        i = j

    return blocks


def resolve_mathlib_root(mathlib_root: str | Path | None = None) -> Path:
    """Resolve live mathlib4 `Mathlib/` directory with clean fallbacks."""
    candidates: list[Path] = []
    if mathlib_root is not None:
        candidates.append(Path(mathlib_root))
    env_ml = os.environ.get("NOETARIUM_MATHLIB_ROOT")
    if env_ml:
        candidates.append(Path(env_ml))
    env_dd = os.environ.get("NOETARIUM_DATA_DIR")
    if env_dd:
        candidates.append(Path(env_dd) / "p05/mathlib_T0/Mathlib")
    candidates.append(Path("/tmp/noetarium-lean/.lake/packages/mathlib/Mathlib"))
    candidates.append(Path("/tmp/wave1_data/p05/mathlib_T0/Mathlib"))
    for cand in candidates:
        if cand.exists():
            return cand
    tried = ", ".join(str(c) for c in candidates)
    raise FileNotFoundError(f"Mathlib4 root not found (tried: {tried})")


def file_grouped_train_val_split(
    file_traces: Sequence[tuple[str, Sequence[tuple[str, ...]]]],
    train_frac: float = 0.75,
    seed: int = 20261215,
) -> dict[str, Any]:
    """Deterministic file-level train/validation split (default 75/25) with zero file leakage."""
    items = sorted(list(file_traces), key=lambda kv: kv[0])
    rng = _random_mod.Random(seed)
    rng.shuffle(items)
    if len(items) <= 1:
        cut = len(items)
    else:
        cut = max(1, min(len(items) - 1, int(round(train_frac * len(items)))))
    fit_items = items[:cut]
    val_items = items[cut:] if cut < len(items) else items
    return {
        "train_frac": float(train_frac),
        "seed": int(seed),
        "train_files": [f for f, _ in fit_items],
        "val_files": [f for f, _ in val_items],
        "train_blocks": [blk for _, blks in fit_items for blk in blks],
        "val_blocks": [blk for _, blks in val_items for blk in blks],
    }


def extract_mathlib_tactic_corpus(
    mathlib_root: str | Path | None,
    areas: Sequence[str],
    min_length: int = 3,
    *,
    concrete_args: bool = False,
) -> dict[str, dict[str, Any]]:
    """Extract real tactic proof traces per top-level Mathlib area directly
    from `.lean` source files."""
    root = resolve_mathlib_root(mathlib_root)
    parser = (
        extract_concrete_tactic_blocks_from_source
        if concrete_args
        else extract_tactic_blocks_from_source
    )
    corpus: dict[str, dict[str, Any]] = {}
    for area in areas:
        area_dir = root / area
        files = sorted(area_dir.rglob("*.lean"))
        file_traces: list[tuple[str, list[tuple[str, ...]]]] = []
        all_blocks: list[tuple[str, ...]] = []
        for fp in files:
            try:
                text = fp.read_text(encoding="utf-8", errors="ignore")
            except OSError:
                continue
            blks = parser(text, min_length=min_length)
            if blks:
                file_traces.append((str(fp.relative_to(root)), blks))
                all_blocks.extend(blks)
        corpus[area] = {
            "num_files": len(files),
            "num_files_with_blocks": len(file_traces),
            "file_traces": file_traces,
            "blocks": all_blocks,
            "num_blocks": len(all_blocks),
            "num_tokens": sum(len(b) for b in all_blocks),
        }
    return corpus


def _apply_pair_contraction(
    traces: list[list[Any]],
    pair: tuple[Any, Any],
    macro_tok: Any,
    *,
    protect_wire_boundaries: bool = False,
) -> tuple[list[list[Any]], int]:
    """Perform exact non-overlapping left-to-right convex pair contraction across
    traces, returning `(rewritten_traces, replacement_count)`."""
    a, b = pair
    out: list[list[Any]] = []
    replacements = 0
    for tr in traces:
        nxt: list[Any] = []
        i = 0
        L = len(tr)
        while i < L:
            if i + 1 < L and tr[i] == a and tr[i + 1] == b:
                if protect_wire_boundaries and isinstance(a, tuple) and a[1] != "ok":
                    # Never contract across a terminal failure wire unless preserved
                    nxt.append(tr[i])
                    i += 1
                    continue
                nxt.append(macro_tok)
                replacements += 1
                i += 2
            else:
                nxt.append(tr[i])
                i += 1
        out.append(nxt)
    return out, replacements


def _count_nonoverlapping_pairs(
    traces: list[list[Any]],
    *,
    protect_wire_boundaries: bool = False,
) -> Counter[tuple[Any, Any]]:
    """Count exact non-overlapping adjacent pair frequencies (so repeated pairs
    like `rw, rw, rw` are never double-counted)."""
    counts: Counter[tuple[Any, Any]] = Counter()
    for tr in traces:
        i = 0
        L = len(tr)
        last_pair: tuple[Any, Any] | None = None
        last_pos = -2
        while i + 1 < L:
            a, b = tr[i], tr[i + 1]
            if protect_wire_boundaries and isinstance(a, tuple) and a[1] != "ok":
                i += 1
                continue
            pair = (a, b)
            if pair == last_pair and i == last_pos + 1:
                # Skip overlapping triple duplicate
                last_pair = None
                last_pos = -2
                i += 1
                continue
            counts[pair] += 1
            last_pair = pair
            last_pos = i
            i += 1
    return counts


def _expand_macro(tok: Any, definitions: dict[Any, tuple[Any, Any]]) -> tuple[Any, ...]:
    """Expand a hierarchical macro token back into its primitive token sequence."""
    if tok not in definitions:
        return (tok,)
    a, b = definitions[tok]
    return _expand_macro(a, definitions) + _expand_macro(b, definitions)


def mine_reusable_tactic_macros(
    train_traces: Sequence[Sequence[Any]],
    test_traces: Sequence[Sequence[Any]],
    max_macros: int = 50,
    include_failure_wires: bool = True,
    *,
    failure_blind_ablation_drop_wires: bool = False,
    base_vocab_size: int | None = None,
    eval_checkpoints: Sequence[int] | None = None,
    run_tzeng_audit: bool = True,
    max_tzeng_traces: int = 24,
    val_split_frac: float = 0.25,
    val_traces: Sequence[Sequence[Any]] | None = None,
    freeze_source_vocab: bool = True,
    freeze_library_on_fit: bool = False,
) -> dict[str, Any]:
    """Mine hierarchical order-convex reusable tactic/workflow macros on
    `train_traces`, evaluate held-out compression and exact `Prop 26`
    search-volume gain on `test_traces`, and run a stochastically-validated
    exact Tzeng `n + m - 1` weighted-automaton equivalence audit.

    Phase VII Integrity (R35, R36):
      - Source-only vocabulary freeze (`freeze_source_vocab=True`, default): when
        `base_vocab_size` is not an externally fixed alphabet size, freezes
        `source_vocab` STRICTLY from the source split plus an explicit `<UNK>` symbol
        (`V_source = V = len(source_vocab) + 1`), NEVER inspecting `test_traces` tokens!
        Any unseen test token maps cleanly to `<UNK>`.
      - Supports explicit file-level `val_traces` (e.g. 75/25 file split) and optional
        strict frozen library (`freeze_library_on_fit=True`) without refitting on validation.
      - Validates both prefix-trie automata via `check_stochastic_wfa_realization`
        (including almost-sure termination) BEFORE Tzeng equivalence comparison.
    """
    is_wire_tagged = bool(
        train_traces
        and len(train_traces[0]) > 0
        and isinstance(train_traces[0][0], tuple)
    )
    unk_token: Any = ("<UNK>", "ok") if is_wire_tagged else "<UNK>"

    def _prep(traces: Sequence[Sequence[Any]]) -> list[list[Any]]:
        if not is_wire_tagged:
            return [list(tr) for tr in traces if len(tr) > 0]
        if not failure_blind_ablation_drop_wires:
            return [list(tr) for tr in traces if len(tr) > 0]
        return [
            [(op, "ok") for (op, _tag) in tr]
            for tr in traces
            if len(tr) > 0
        ]

    if is_wire_tagged and not include_failure_wires:
        raw_train = [
            list(tr)
            for tr in train_traces
            if len(tr) > 0 and all(tag == "ok" for (_op, tag) in tr)
        ]
        if not raw_train:
            raw_train = _prep(train_traces)
        raw_test = _prep(test_traces)
        raw_val_explicit = _prep(val_traces) if val_traces is not None else None
    else:
        raw_train = _prep(train_traces)
        raw_test = _prep(test_traces)
        raw_val_explicit = _prep(val_traces) if val_traces is not None else None

    # Split source into fit/val strictly BEFORE inspecting test_traces
    if raw_val_explicit is not None and len(raw_val_explicit) > 0:
        src_fit_raw = [list(tr) for tr in raw_train]
        src_val_raw = [list(tr) for tr in raw_val_explicit]
    else:
        n_train_total = len(raw_train)
        if n_train_total >= 4 and 0.0 < val_split_frac < 0.5:
            n_val = max(1, int(round(n_train_total * val_split_frac)))
            src_fit_raw = [list(tr) for tr in raw_train[:-n_val]]
            src_val_raw = [list(tr) for tr in raw_train[-n_val:]]
        else:
            src_fit_raw = [list(tr) for tr in raw_train]
            src_val_raw = [list(tr) for tr in raw_train]

    # R35 strict source-only vocabulary freeze with explicit <UNK> symbol
    vocab_basis_traces = src_fit_raw if freeze_library_on_fit else raw_train
    source_vocab_set: set[Any] = set()
    for tr in vocab_basis_traces:
        source_vocab_set.update(tr)

    unknown_val_tokens = 0
    unknown_test_tokens = 0

    def _map_oov(traces_in: list[list[Any]]) -> tuple[list[list[Any]], int]:
        n_unk = 0
        out_tr: list[list[Any]] = []
        for tr in traces_in:
            mapped: list[Any] = []
            for tok in tr:
                if tok in source_vocab_set:
                    mapped.append(tok)
                else:
                    mapped.append(unk_token)
                    n_unk += 1
            out_tr.append(mapped)
        return out_tr, n_unk

    if freeze_source_vocab and base_vocab_size is None:
        # Reserve explicit <UNK> slot so V_source and V NEVER depend on target tokens!
        V_source = max(2, len(source_vocab_set) + 1)
        V = V_source
        src_fit = [list(tr) for tr in src_fit_raw]
        src_val, unknown_val_tokens = _map_oov(src_val_raw)
        mapped_train = [list(tr) for tr in (src_fit_raw if freeze_library_on_fit else raw_train)]
        mapped_test, unknown_test_tokens = _map_oov(raw_test)
    elif base_vocab_size is not None:
        V_source = int(base_vocab_size)
        V = int(base_vocab_size)
        src_fit = [list(tr) for tr in src_fit_raw]
        src_val = [list(tr) for tr in src_val_raw]
        mapped_train = [list(tr) for tr in (src_fit_raw if freeze_library_on_fit else raw_train)]
        mapped_test = [list(tr) for tr in raw_test]
    else:
        # Legacy explicit non-frozen mode (only if caller sets freeze_source_vocab=False)
        V_source = max(2, len(source_vocab_set))
        vocab_union = set(source_vocab_set)
        for tr in raw_test:
            vocab_union.update(tr)
        V = max(2, len(vocab_union))
        src_fit = [list(tr) for tr in src_fit_raw]
        src_val = [list(tr) for tr in src_val_raw]
        mapped_train = [list(tr) for tr in (src_fit_raw if freeze_library_on_fit else raw_train)]
        mapped_test = [list(tr) for tr in raw_test]

    # Select frozen macro budget strictly on held-out source validation split
    val_n0 = sum(len(tr) for tr in src_val)
    best_val_m = 0
    best_val_log = prop26_compression_gain(V_source, 0, val_n0, val_n0)["net_log_ratio"]
    cur_fit = [list(tr) for tr in src_fit]
    cur_val = [list(tr) for tr in src_val]
    for step_v in range(1, max_macros + 1):
        pc_v = _count_nonoverlapping_pairs(
            cur_fit, protect_wire_boundaries=is_wire_tagged and include_failure_wires
        )
        if not pc_v:
            break
        bp_v, bf_v = min(pc_v.items(), key=lambda kv: (-kv[1], repr(kv[0])))
        if bf_v < 2:
            break
        if is_wire_tagged:
            et_v = bp_v[1][1] if include_failure_wires else "ok"
            mt_v: Any = (f"MV{step_v}", et_v)
        else:
            mt_v = f"MV{step_v}"
        cur_fit, _ = _apply_pair_contraction(
            cur_fit, bp_v, mt_v, protect_wire_boundaries=is_wire_tagged and include_failure_wires
        )
        cur_val, _ = _apply_pair_contraction(
            cur_val, bp_v, mt_v, protect_wire_boundaries=is_wire_tagged and include_failure_wires
        )
        val_len = sum(len(t) for t in cur_val)
        val_log = prop26_compression_gain(V_source, step_v, val_n0, val_len)["net_log_ratio"]
        if val_log < best_val_log:
            best_val_log = val_log
            best_val_m = step_v

    train_n0 = sum(len(tr) for tr in mapped_train)
    test_n0 = sum(len(tr) for tr in mapped_test)
    if train_n0 == 0 or test_n0 == 0:
        raise ValueError("train_traces and test_traces must be nonempty")

    cur_train = [list(tr) for tr in mapped_train]
    cur_test = [list(tr) for tr in mapped_test]

    macro_defs: dict[Any, tuple[Any, Any]] = {}
    learned_macros: list[dict[str, Any]] = []
    checkpoints_set = (
        set(eval_checkpoints)
        if eval_checkpoints is not None
        else {0, 1, 2, 5, 10, 20, 50, 100, max_macros}
    )
    curve: list[dict[str, Any]] = []

    orig_test_lens = [len(tr) for tr in mapped_test]

    def _record_point(m_now: int) -> dict[str, Any]:
        tr_len = sum(len(t) for t in cur_train)
        te_len = sum(len(t) for t in cur_test)
        tr_p26 = prop26_compression_gain(V, m_now, train_n0, tr_len)
        te_p26 = prop26_compression_gain(V, m_now, test_n0, te_len)
        active_test_macros = sum(
            1 for entry in learned_macros[:m_now] if entry["test_uses"] > 0
        )
        log_v = math.log(V)
        log_vm = math.log(V + m_now)
        proofs_improved = 0
        proofs_inflated = 0
        for n0, cur_t in zip(orig_test_lens, cur_test):
            diff = len(cur_t) * log_vm - n0 * log_v
            if diff < -1e-12:
                proofs_improved += 1
            elif diff > 1e-12:
                proofs_inflated += 1
        n_proofs = max(1, len(raw_test))
        return {
            "m": m_now,
            "V": V,
            "train_tokens_before": train_n0,
            "train_tokens_after": tr_len,
            "train_compression_ratio": tr_p26["compression_ratio"],
            "train_prop26_net_log_ratio": tr_p26["net_log_ratio"],
            "train_beats_prop26": tr_p26["beats_prop26"],
            "test_tokens_before": test_n0,
            "test_tokens_after": te_len,
            "test_compression_ratio": te_p26["compression_ratio"],
            "test_token_reduction_pct": te_p26["token_reduction_pct"],
            "test_prop26_threshold": te_p26["prop26_threshold"],
            "test_prop26_net_log_ratio": te_p26["net_log_ratio"],
            "test_prop26_per_proof_log_ratio": te_p26["net_log_ratio"] / n_proofs,
            "test_net_bits_saved": te_p26["net_bits_saved"],
            "test_beats_prop26": te_p26["beats_prop26"],
            "test_proofs_improved": proofs_improved,
            "test_proofs_inflated": proofs_inflated,
            "test_proofs_improved_pct": 100.0 * proofs_improved / n_proofs,
            "test_proofs_inflated_pct": 100.0 * proofs_inflated / n_proofs,
            "active_macros_on_test": active_test_macros,
            "active_macro_fraction": (
                active_test_macros / m_now if m_now > 0 else 0.0
            ),
        }

    if 0 in checkpoints_set:
        curve.append(_record_point(0))

    best_point = _record_point(0)
    source_validated_point = best_point
    prev_test_log = best_point["test_prop26_net_log_ratio"]

    for step in range(1, max_macros + 1):
        pair_counts = _count_nonoverlapping_pairs(
            cur_train, protect_wire_boundaries=is_wire_tagged and include_failure_wires
        )
        if not pair_counts:
            break
        # Deterministic tie-breaking: highest count, then lexicographic pair repr
        best_pair, best_freq = min(
            pair_counts.items(), key=lambda kv: (-kv[1], repr(kv[0]))
        )
        if best_freq < 2:
            break

        if is_wire_tagged:
            # Preserve exact terminal wire tag of the pair's right endpoint
            end_tag = best_pair[1][1] if include_failure_wires else "ok"
            macro_tok: Any = (f"M{step}", end_tag)
        else:
            macro_tok = f"M{step}"

        macro_defs[macro_tok] = best_pair
        cur_train, tr_uses = _apply_pair_contraction(
            cur_train,
            best_pair,
            macro_tok,
            protect_wire_boundaries=is_wire_tagged and include_failure_wires,
        )
        cur_test, te_uses = _apply_pair_contraction(
            cur_test,
            best_pair,
            macro_tok,
            protect_wire_boundaries=is_wire_tagged and include_failure_wires,
        )

        expanded = _expand_macro(macro_tok, macro_defs)
        te_len = sum(len(t) for t in cur_test)
        te_p26 = prop26_compression_gain(V, step, test_n0, te_len)
        marginal_log_delta = te_p26["net_log_ratio"] - prev_test_log
        prev_test_log = te_p26["net_log_ratio"]

        learned_macros.append(
            {
                "id": f"M{step}",
                "pair": [str(best_pair[0]), str(best_pair[1])],
                "expanded": [str(x) for x in expanded],
                "expanded_len": len(expanded),
                "train_uses": tr_uses,
                "test_uses": te_uses,
                "marginal_test_prop26_log_delta": float(marginal_log_delta),
            }
        )

        pt = _record_point(step)
        if step == best_val_m:
            source_validated_point = pt
        if pt["test_prop26_net_log_ratio"] < best_point["test_prop26_net_log_ratio"]:
            best_point = pt
        if step in checkpoints_set:
            curve.append(pt)

    # Exact Tzeng n + m - 1 weighted-automaton equivalence check on bounded sample
    tzeng_audit: dict[str, Any] | None = None
    if run_tzeng_audit:
        sample_src = list(mapped_test[:max_tzeng_traces])
        if is_wire_tagged:
            orig_wire_sample = [list(tr) for tr in sample_src if tr]
        else:
            orig_wire_sample = [[(str(tok), "ok") for tok in tr] for tr in sample_src if tr]

        if orig_wire_sample:
            aut_orig = build_trace_automaton(orig_wire_sample, drop_failure_wires=False)
            if is_wire_tagged and failure_blind_ablation_drop_wires:
                aut_mined = build_trace_automaton(
                    orig_wire_sample, drop_failure_wires=True
                )
            else:
                expanded_sample: list[list[tuple[str, str]]] = []
                for tr in cur_test[: len(orig_wire_sample)]:
                    exp: list[tuple[str, str]] = []
                    for tok in tr:
                        for prim in _expand_macro(tok, macro_defs):
                            if is_wire_tagged:
                                exp.append(prim)
                            else:
                                exp.append((str(prim), "ok"))
                    expanded_sample.append(exp)
                aut_mined = build_trace_automaton(
                    expanded_sample, drop_failure_wires=False
                )
            # Enforce strict probabilistic realization validation BEFORE Tzeng comparison (R36)
            tzeng_audit = tzeng_equivalence_check(
                aut_orig, aut_mined, validate_probabilistic=True, require_probabilistic=True
            )

    final_pt = _record_point(len(learned_macros))
    if best_val_m > len(learned_macros):
        source_validated_point = final_pt
    return {
        "V": V,
        "V_source": V_source,
        "source_vocab_frozen": bool(freeze_source_vocab and base_vocab_size is None),
        "library_frozen_on_fit": bool(freeze_library_on_fit),
        "unknown_val_tokens_mapped_to_unk": int(unknown_val_tokens),
        "unknown_test_tokens_mapped_to_unk": int(unknown_test_tokens),
        "include_failure_wires": include_failure_wires,
        "num_train_traces": len(mapped_train),
        "num_test_traces": len(mapped_test),
        "num_macros_learned": len(learned_macros),
        "source_validated_m_star": int(best_val_m),
        "source_validated_test_point": source_validated_point,
        "retrospective_test_oracle_m_star": best_point["m"],
        "best_prop26_m_star": best_point["m"],
        "best_prop26_point": best_point,
        "final_point": final_pt,
        "curve": curve,
        "top_macros": learned_macros[:15],
        "tzeng_equivalence_audit": tzeng_audit,
    }


# ===========================================================================
# 6. Phase IV Helpers: Topological-Interval Separability, Four-Wire Recovery
#    Auditing, Marginal Prop-26 Diminishing-Returns, & Cross-Area Matrices
# ===========================================================================


def verify_topological_interval_separability(
    G: WorkflowDAG,
    blocks: Sequence[Iterable[str]],
) -> dict[str, Any]:
    """Verify exact topological-interval separability (Theorem
    `joint_acyclic_iff_topological_interval_separable` in Lean 4).

    Constructs an explicit strict topological re-ranking `r'` of `G` and
    pairwise disjoint closed intervals `[lo[q], hi[q]]` whenever the multi-block
    quotient is strictly acyclic, and reports per-block order-convexity and
    separability status even when individually convex blocks create a joint cycle.
    """
    orig_order = G.topological_order()
    if orig_order is None:
        return {
            "original_acyclic": False,
            "all_blocks_individually_convex": False,
            "jointly_acyclic": False,
            "interval_separable": False,
            "block_intervals": {},
        }
    orig_rank = {nid: idx for idx, nid in enumerate(orig_order)}
    all_convex = all(is_order_convex(G, blk) for blk in blocks)

    block_map: dict[str, str] = {}
    for idx, blk in enumerate(blocks):
        bid = f"__B{idx}__"
        for u in blk:
            if u not in G.nodes:
                raise ValueError(f"Unknown node in block {idx}: {u}")
            if u in block_map:
                raise ValueError(f"Overlapping blocks on node {u}")
            block_map[u] = bid

    joint_ok, q_dag = is_jointly_acyclic(G, blocks)
    if not joint_ok:
        return {
            "original_acyclic": True,
            "all_blocks_individually_convex": all_convex,
            "jointly_acyclic": False,
            "interval_separable": False,
            "block_intervals": {},
        }

    q_order = q_dag.topological_order()
    assert q_order is not None
    lin_rank = {q: idx for idx, q in enumerate(q_order)}
    max_r = max(orig_rank.values(), default=0)
    M = max_r + 1

    rerank = {
        nid: M * lin_rank[block_map.get(nid, nid)] + orig_rank[nid]
        for nid in G.nodes
    }
    intervals = {
        q: (M * lin_rank[q], M * lin_rank[q] + max_r)
        for q in q_order
    }
    # Verify all three formal conditions directly on the constructed witness
    edges_ok = all(rerank[u] < rerank[v] for (u, v) in G.edges)
    bounds_ok = all(
        intervals[block_map.get(nid, nid)][0]
        <= rerank[nid]
        <= intervals[block_map.get(nid, nid)][1]
        for nid in G.nodes
    )
    sorted_iv = sorted(intervals.values())
    disjoint_ok = all(
        sorted_iv[i][1] < sorted_iv[i + 1][0] for i in range(len(sorted_iv) - 1)
    )
    return {
        "original_acyclic": True,
        "all_blocks_individually_convex": all_convex,
        "jointly_acyclic": True,
        "interval_separable": bool(edges_ok and bounds_ok and disjoint_ok),
        "num_quotient_blocks": len(q_order),
        "block_intervals": {k: list(v) for k, v in intervals.items() if k.startswith("__B")},
    }


def prop26_marginal_bloat_audit(
    V: int,
    m: int,
    k: int,
    n_before: float,
    n_after: float,
) -> dict[str, Any]:
    """Compute exact marginal Proposition 26 diminishing-returns balance when
    expanding a library from `m` to `m + k` macros (mirroring Lean theorem
    `prop26_marginal_diminishing_returns_iff`)."""
    if V < 2 or m < 0 or k < 1:
        raise ValueError(f"Invalid parameters: V={V}, m={m}, k={k}")
    log_vm = math.log(V + m)
    log_ratio = math.log((V + m + k) / (V + m))
    marginal_compression_gain = (n_before - n_after) * log_vm
    marginal_branching_penalty = n_after * log_ratio
    net_marginal_delta = marginal_branching_penalty - marginal_compression_gain
    return {
        "V": int(V),
        "m": int(m),
        "k": int(k),
        "n_before": float(n_before),
        "n_after": float(n_after),
        "marginal_compression_gain_nats": float(marginal_compression_gain),
        "marginal_branching_penalty_nats": float(marginal_branching_penalty),
        "net_marginal_delta_nats": float(net_marginal_delta),
        "degrades_search": bool(net_marginal_delta > 1e-12),
    }


def evaluate_recovery_policy(
    trace: ExecutionTrace,
    *,
    retryable_codes: frozenset[str] = frozenset(
        {"transient_timeout", "cache_miss", "rate_limited"}
    ),
) -> dict[str, Any]:
    """Evaluate downstream four-wire fault-recovery routing (`composeWithRecovery`)
    distinguishing clean acceptance, transient retry recovery, residual-gated
    escalation, fatal abort, and cyclic deadlock."""
    if not trace.acyclic:
        return {
            "action": "DEADLOCK_CYCLE",
            "recovered": False,
            "residual_count": len(trace.residuals),
            "provenance_len": len(trace.provenance),
        }
    if trace.final_tag == "ok":
        return {
            "action": "ACCEPT",
            "recovered": True,
            "residual_count": len(trace.residuals),
            "provenance_len": len(trace.provenance),
        }
    if trace.residuals:
        return {
            "action": "ESCALATE_RESIDUAL",
            "recovered": False,
            "residual_count": len(trace.residuals),
            "provenance_len": len(trace.provenance),
        }
    if trace.fail_code in retryable_codes:
        return {
            "action": "RETRY_RECOVER",
            "recovered": True,
            "residual_count": 0,
            "provenance_len": len(trace.provenance),
        }
    return {
        "action": "ABORT_FATAL",
        "recovered": False,
        "residual_count": 0,
        "provenance_len": len(trace.provenance),
    }


def compute_wire_schema_footprint(
    dag: WorkflowDAG, *, four_wire: bool = True
) -> dict[str, Any]:
    """Quantify deterministic schema serialization footprint (fields and bytes)
    of a workflow DAG under four-wire contracts vs. one-wire successes-only."""
    n_nodes = len(dag.nodes)
    n_macros = sum(1 for n in dag.nodes.values() if n.is_macro)
    fields_per_node = 5 if four_wire else 1
    total_fields = n_nodes * fields_per_node
    # Deterministic JSON-equivalent schema byte count per node & macro contract
    est_bytes = 0
    for node in dag.nodes.values():
        base = 24 + len(node.node_id) + len(node.op)
        if four_wire:
            extra = (
                42
                + len(node.guard_key or "")
                + len(node.fail_code or "")
                + len(node.residual_obligation or "")
                + (36 * len(node.internal_nodes) if node.is_macro else 0)
            )
            est_bytes += base + extra
        else:
            est_bytes += base
    return {
        "four_wire": four_wire,
        "num_nodes": n_nodes,
        "num_macros": n_macros,
        "fields_per_node": fields_per_node,
        "total_wire_fields": total_fields,
        "schema_bytes": est_bytes,
    }


def _is_exact_rational_scalar(x: Any) -> bool:
    return isinstance(x, (int, Fraction)) and not isinstance(x, bool)


def _solve_linear_system_exact(
    A: list[list[Fraction]], b: list[Fraction]
) -> list[Fraction]:
    """Exact Gaussian elimination over Q for nonsingular finite-state Markov systems."""
    m = len(b)
    aug = [list(A[i]) + [b[i]] for i in range(m)]
    for col in range(m):
        piv = next((r for r in range(col, m) if aug[r][col] != 0), None)
        if piv is None:
            raise ValueError("Singular linear system in exact WFA termination solver")
        if piv != col:
            aug[col], aug[piv] = aug[piv], aug[col]
        pv = aug[col][col]
        for j in range(col, m + 1):
            aug[col][j] /= pv
        for r in range(m):
            if r != col and aug[r][col] != 0:
                fac = aug[r][col]
                for j in range(col, m + 1):
                    aug[r][j] -= fac * aug[col][j]
    return [aug[i][m] for i in range(m)]


def check_stochastic_wfa_realization(
    initial: Sequence[float | Fraction],
    transitions: dict[Any, Sequence[Sequence[float | Fraction]]],
    final: Sequence[float | Fraction],
    tol: float = 1e-9,
) -> dict[str, Any]:
    """Validate whether a weighted finite automaton defines a valid probabilistic word law (R36 / Phase VIII v5).

    Fixes the v4 floating-tolerance two-sided misclassification bug (ChatGPT Review IX, P15):
      - When inputs are exact rational (`int | Fraction`), performs 100% EXACT rational
        nonnegativity, unit initial sum, exact row-sum checks, exact positive-edge reachability,
        and exact rational `(I - M_SS)^{-1} f_S` termination-mass computation (ZERO tolerance error!).
      - For both exact rational and floating-point inputs, uses strictly positive (`> 0`, NEVER `> tol`!)
        reachability from positive initial mass (`reachable`) and reverse reachability from positive
        terminal weights (`can_term`), enforcing that EVERY reachable state has a positive path to
        stopping (`reachable <= can_term`) and unit row sum!
      - Correctly REJECTS an absorbing nonterminal state with tiny positive initial mass (e.g. 1/2,000,000),
        AND correctly ACCEPTS a geometric process with tiny stopping probability (e.g. 2^{-34})!
    """
    n = len(initial)
    if len(final) != n:
        raise ValueError(f"final vector length {len(final)} != state count {n}")
    for sym, mat_raw in transitions.items():
        if len(mat_raw) != n or any(len(r) != n for r in mat_raw):
            raise ValueError(f"Transition matrix for {sym!r} must have shape ({n}, {n})")

    is_exact = (
        all(_is_exact_rational_scalar(x) for x in initial)
        and all(_is_exact_rational_scalar(x) for x in final)
        and all(
            _is_exact_rational_scalar(v)
            for mat_raw in transitions.values()
            for r in mat_raw
            for v in r
        )
    )

    if is_exact:
        init_q = [Fraction(x) for x in initial]
        fin_q = [Fraction(x) for x in final]
        nonneg_init = all(x >= 0 for x in init_q)
        nonneg_fin = all(x >= 0 for x in fin_q)
        init_sum_q = sum(init_q, Fraction(0))
        init_unit = bool(init_sum_q == 1)
        init_subprob = bool(init_sum_q <= 1)

        nonneg_trans = True
        row_sums_q = list(fin_q)
        M_q = [[Fraction(0) for _ in range(n)] for _ in range(n)]
        for mat_raw in transitions.values():
            for i in range(n):
                for j in range(n):
                    val_q = Fraction(mat_raw[i][j])
                    if val_q < 0:
                        nonneg_trans = False
                    row_sums_q[i] += val_q
                    M_q[i][j] += val_q

        nonneg_all = bool(nonneg_init and nonneg_fin and nonneg_trans)
        max_row_sum_q = max(row_sums_q) if n > 0 else Fraction(0)
        min_row_sum_q = min(row_sums_q) if n > 0 else Fraction(0)
        sub_stochastic = bool(max_row_sum_q <= 1)
        strict_row_sums = bool(n > 0 and all(rs == 1 for rs in row_sums_q))
        valid_subprob_law = bool(nonneg_all and init_subprob and sub_stochastic)

        finite_word_mass_q: Fraction | None = None
        missing_loop_mass_q: Fraction | None = None
        almost_sure_termination = False
        all_reachable_can_terminate = False
        if valid_subprob_law and n > 0:
            # Forward BFS from strictly positive initial mass (`init_q[i] > 0`)
            fwd_adj: list[list[int]] = [[] for _ in range(n)]
            rev_adj: list[list[int]] = [[] for _ in range(n)]
            for u in range(n):
                for v in range(n):
                    if M_q[u][v] > 0:
                        fwd_adj[u].append(v)
                        rev_adj[v].append(u)
            reachable: set[int] = {i for i in range(n) if init_q[i] > 0}
            qf = deque(sorted(reachable))
            while qf:
                u = qf.popleft()
                for v in fwd_adj[u]:
                    if v not in reachable:
                        reachable.add(v)
                        qf.append(v)
            # Reverse BFS from strictly positive stop weights (`fin_q[j] > 0`)
            can_term: set[int] = {j for j in range(n) if fin_q[j] > 0}
            qr = deque(sorted(can_term))
            while qr:
                v = qr.popleft()
                for u in rev_adj[v]:
                    if u not in can_term:
                        can_term.add(u)
                        qr.append(u)
            all_reachable_can_terminate = bool(reachable.issubset(can_term))
            all_reachable_unit_row = all(row_sums_q[i] == 1 for i in reachable)

            h_vec_q = [Fraction(0)] * n
            if can_term:
                S = sorted(can_term)
                m_s = len(S)
                A_q = [
                    [(Fraction(1) if a == b else Fraction(0)) - M_q[S[a]][S[b]] for b in range(m_s)]
                    for a in range(m_s)
                ]
                f_s_q = [fin_q[st] for st in S]
                h_s_q = _solve_linear_system_exact(A_q, f_s_q)
                for pos, st in enumerate(S):
                    h_vec_q[st] = h_s_q[pos]
            finite_word_mass_q = sum((init_q[i] * h_vec_q[i] for i in range(n)), Fraction(0))
            missing_loop_mass_q = max(Fraction(0), init_sum_q - finite_word_mass_q)
            almost_sure_termination = bool(
                init_unit
                and all_reachable_can_terminate
                and all_reachable_unit_row
                and finite_word_mass_q == 1
            )
        elif valid_subprob_law and n == 0:
            finite_word_mass_q = Fraction(0)
            missing_loop_mass_q = Fraction(0)
            almost_sure_termination = False

        valid_prob_law = bool(valid_subprob_law and init_unit and almost_sure_termination)
        return {
            "valid_probabilistic_realization": valid_prob_law,
            "valid_subprobability_law": valid_subprob_law,
            "almost_sure_termination": almost_sure_termination,
            "all_reachable_can_terminate": all_reachable_can_terminate,
            "exact_rational_mode": True,
            "finite_word_mass": float(finite_word_mass_q) if finite_word_mass_q is not None else None,
            "finite_word_mass_exact": str(finite_word_mass_q) if finite_word_mass_q is not None else None,
            "missing_infinite_loop_mass": float(missing_loop_mass_q) if missing_loop_mass_q is not None else None,
            "strict_stochastic": bool(valid_prob_law and strict_row_sums),
            "nonneg_all": nonneg_all,
            "init_sum": float(init_sum_q),
            "min_row_sum": float(min_row_sum_q),
            "max_row_sum": float(max_row_sum_q),
        }

    # Floating-point path: STILL uses strictly > 0.0 reachability (NEVER > tol!)
    init = [float(x) for x in initial]
    fin = [float(x) for x in final]
    nonneg_init = all(x >= -tol for x in init)
    nonneg_fin = all(x >= -tol for x in fin)
    init_sum = float(sum(init))
    init_unit = bool(abs(init_sum - 1.0) <= tol)
    init_subprob = bool(init_sum <= 1.0 + tol)

    nonneg_trans = True
    row_sums = list(fin)
    M = np.zeros((n, n), dtype=np.float64)
    for mat_raw in transitions.values():
        for i in range(n):
            for j in range(n):
                val = float(mat_raw[i][j])
                if val < -tol:
                    nonneg_trans = False
                row_sums[i] += val
                M[i, j] += val

    nonneg_all = bool(nonneg_init and nonneg_fin and nonneg_trans)
    max_row_sum = float(max(row_sums)) if n > 0 else 0.0
    min_row_sum = float(min(row_sums)) if n > 0 else 0.0
    sub_stochastic = bool(max_row_sum <= 1.0 + tol)
    strict_row_sums = bool(n > 0 and max_row_sum <= 1.0 + tol and min_row_sum >= 1.0 - tol)
    valid_subprob_law = bool(nonneg_all and init_subprob and sub_stochastic)

    finite_word_mass: float | None = None
    missing_loop_mass: float | None = None
    almost_sure_termination = False
    all_reachable_can_terminate = False
    if valid_subprob_law and n > 0:
        fwd_adj_f: list[list[int]] = [[] for _ in range(n)]
        rev_adj_f: list[list[int]] = [[] for _ in range(n)]
        for u in range(n):
            for v in range(n):
                if M[u, v] > 0.0:
                    fwd_adj_f[u].append(v)
                    rev_adj_f[v].append(u)
        reachable_f: set[int] = {i for i in range(n) if init[i] > 0.0}
        qf = deque(sorted(reachable_f))
        while qf:
            u = qf.popleft()
            for v in fwd_adj_f[u]:
                if v not in reachable_f:
                    reachable_f.add(v)
                    qf.append(v)
        can_term_f: set[int] = {j for j in range(n) if fin[j] > 0.0}
        qr = deque(sorted(can_term_f))
        while qr:
            v = qr.popleft()
            for u in rev_adj_f[v]:
                if u not in can_term_f:
                    can_term_f.add(u)
                    qr.append(u)
        all_reachable_can_terminate = bool(reachable_f.issubset(can_term_f))
        all_reachable_unit_row = all(abs(row_sums[i] - 1.0) <= tol for i in reachable_f)
        h_vec = np.zeros(n, dtype=np.float64)
        if can_term_f:
            S = sorted(can_term_f)
            M_ss = M[np.ix_(S, S)]
            f_s = np.array([fin[i] for i in S], dtype=np.float64)
            A = np.eye(len(S), dtype=np.float64) - M_ss
            h_s = np.linalg.solve(A, f_s)
            for pos, st in enumerate(S):
                h_vec[st] = float(np.clip(h_s[pos], 0.0, 1.0))
        finite_word_mass = float(sum(init[i] * h_vec[i] for i in range(n)))
        missing_loop_mass = float(max(0.0, init_sum - finite_word_mass))
        almost_sure_termination = bool(
            init_unit
            and all_reachable_can_terminate
            and all_reachable_unit_row
            and abs(finite_word_mass - 1.0) <= tol
        )
    elif valid_subprob_law and n == 0:
        finite_word_mass = 0.0
        missing_loop_mass = 0.0
        almost_sure_termination = False

    valid_prob_law = bool(valid_subprob_law and init_unit and almost_sure_termination)
    return {
        "valid_probabilistic_realization": valid_prob_law,
        "valid_subprobability_law": valid_subprob_law,
        "almost_sure_termination": almost_sure_termination,
        "all_reachable_can_terminate": all_reachable_can_terminate,
        "exact_rational_mode": False,
        "finite_word_mass": finite_word_mass,
        "finite_word_mass_exact": None,
        "missing_infinite_loop_mass": missing_loop_mass,
        "strict_stochastic": bool(valid_prob_law and strict_row_sums),
        "nonneg_all": nonneg_all,
        "init_sum": init_sum,
        "min_row_sum": min_row_sum,
        "max_row_sum": max_row_sum,
    }


# ===========================================================================
# 7. Phase VI Null Controls: Frequency/Huffman Pricing (P15-1) & Shuffled Proofs (P15-2)
# ===========================================================================


def _huffman_code_lengths(weights: dict[Any, float]) -> dict[Any, int]:
    """Compute exact optimal binary Huffman code lengths (in bits) deterministically."""
    import heapq

    items = sorted(weights.items(), key=lambda kv: (kv[1], repr(kv[0])))
    if not items:
        return {}
    if len(items) == 1:
        return {items[0][0]: 1}

    # Heap entries: (weight, tie_id, subtree) where subtree is token or (left, right)
    heap: list[tuple[float, int, Any]] = []
    uid = 0
    for tok, w in items:
        heapq.heappush(heap, (float(w), uid, ("LEAF", tok)))
        uid += 1

    while len(heap) > 1:
        w1, _, n1 = heapq.heappop(heap)
        w2, _, n2 = heapq.heappop(heap)
        heapq.heappush(heap, (w1 + w2, uid, ("NODE", n1, n2)))
        uid += 1

    lengths: dict[Any, int] = {}

    def _walk(node: Any, depth: int) -> None:
        if node[0] == "LEAF":
            lengths[node[1]] = max(1, depth)
        else:
            _walk(node[1], depth + 1)
            _walk(node[2], depth + 1)

    _walk(heap[0][2], 0)
    return lengths


def frequency_weighted_pricing_audit(
    train_traces: Sequence[Sequence[Any]],
    test_traces: Sequence[Sequence[Any]],
    *,
    max_macros: int = 250,
    base_vocab: Iterable[Any] | None = None,
    base_vocab_size: int | None = None,
    eval_checkpoints: Sequence[int] = (0, 5, 10, 20, 40, 80, 150, 250),
    laplace_alpha: float = 1.0,
    val_traces: Sequence[Sequence[Any]] | None = None,
    freeze_source_vocab: bool = True,
) -> dict[str, Any]:
    """Compare uniform Prop-26 token pricing against smoothed unigram cross-entropy
    and exact Huffman code-length pricing fitted strictly on `train_traces` (P15-1 / R35).

    Phase VII Integrity (R35):
      - Freezes vocabulary strictly from `base_vocab` (if supplied) or `train_traces`
        plus an explicit `<UNK>` symbol (NEVER unioning target `test_traces` tokens!).
      - When `val_traces` is supplied (e.g. 25% source validation files), selects EACH
        pricing rule's OWN source-validated budget (`m_star_uniform`, `m_star_freq_ce`,
        `m_star_huffman`) on `val_traces` and evaluates each rule on held-out `test_traces`
        at its OWN source-selected budget as well as fixed checkpoints!
    """
    raw_train = [list(tr) for tr in train_traces if len(tr) > 0]
    raw_test = [list(tr) for tr in test_traces if len(tr) > 0]
    raw_val = [list(tr) for tr in val_traces if len(tr) > 0] if val_traces is not None else None
    if not raw_train or not raw_test:
        raise ValueError("train_traces and test_traces must be nonempty")

    unk_tok = "<UNK>"
    if base_vocab is not None:
        frozen_vocab = set(base_vocab)
    else:
        frozen_vocab = {tok for tr in raw_train for tok in tr}
    if freeze_source_vocab:
        frozen_vocab.add(unk_tok)

    def _map_seq(seqs: list[list[Any]]) -> tuple[list[list[Any]], int]:
        if not freeze_source_vocab:
            return [list(tr) for tr in seqs], 0
        out: list[list[Any]] = []
        n_unk = 0
        for tr in seqs:
            row = []
            for tok in tr:
                if tok in frozen_vocab:
                    row.append(tok)
                else:
                    row.append(unk_tok)
                    n_unk += 1
            out.append(row)
        return out, n_unk

    mapped_train, _ = _map_seq(raw_train)
    mapped_test, test_unk_count = _map_seq(raw_test)
    mapped_val, val_unk_count = _map_seq(raw_val) if raw_val is not None else (None, 0)

    if base_vocab_size is not None:
        V = int(base_vocab_size)
    else:
        V = max(2, len(frozen_vocab))
    n_test_proofs = len(mapped_test)
    test_n0 = sum(len(tr) for tr in mapped_test)

    def _price_corpora(
        tr_cur: list[list[Any]],
        ev_cur: list[list[Any]],
        m_now: int,
        active_vocab_keys: set[Any],
    ) -> dict[str, float]:
        tr_counts: Counter[Any] = Counter(tok for tr in tr_cur for tok in tr)
        ev_counts: Counter[Any] = Counter(tok for tr in ev_cur for tok in tr)
        n_tr = sum(tr_counts.values())
        n_ev = sum(ev_counts.values())
        n_ev_proofs = max(1, len(ev_cur))
        vocab_eff = max(V + m_now, len(active_vocab_keys))
        denom = float(n_tr) + laplace_alpha * float(vocab_eff)

        ce_nats_total = 0.0
        for tok, cnt in ev_counts.items():
            p = (float(tr_counts.get(tok, 0)) + laplace_alpha) / denom
            ce_nats_total += float(cnt) * (-math.log(p))

        # Exact Huffman code lengths trained STRICTLY on source vocabulary + active macros (zero target peeking!)
        all_keys = set(active_vocab_keys) | set(tr_counts.keys())
        if not freeze_source_vocab:
            all_keys |= set(ev_counts.keys())
        huff_weights = {tok: float(tr_counts.get(tok, 0)) + laplace_alpha for tok in all_keys}
        huff_lens = _huffman_code_lengths(huff_weights)
        unk_len = float(huff_lens.get(unk_tok, max(huff_lens.values(), default=1)))
        huff_bits_total = sum(
            float(cnt) * float(huff_lens.get(tok, unk_len)) for tok, cnt in ev_counts.items()
        )
        huff_nats_total = huff_bits_total * math.log(2.0)

        unif_nats_total = float(n_ev) * math.log(V + m_now)
        return {
            "test_tokens": float(n_ev),
            "uniform_nats_per_proof": unif_nats_total / n_ev_proofs,
            "freq_ce_nats_per_proof": ce_nats_total / n_ev_proofs,
            "huffman_nats_per_proof": huff_nats_total / n_ev_proofs,
            "huffman_bits_per_proof": huff_bits_total / n_ev_proofs,
        }

    tr0_counts: Counter[Any] = Counter(tok for tr in mapped_train for tok in tr)
    tr0_total = sum(tr0_counts.values())
    train_unigram_entropy = -sum(
        (c / tr0_total) * math.log(c / tr0_total) for c in tr0_counts.values() if c > 0
    )

    cur_train = [list(tr) for tr in mapped_train]
    cur_test = [list(tr) for tr in mapped_test]
    cur_val = [list(tr) for tr in mapped_val] if mapped_val is not None else None
    active_keys: set[Any] = set(frozen_vocab)
    base_p0 = _price_corpora(cur_train, cur_test, 0, active_keys)

    # Track source-validated own budget for each pricing rule when val_traces is provided
    best_val_unif_m, best_val_ce_m, best_val_huff_m = 0, 0, 0
    best_val_unif = float("inf")
    best_val_ce = float("inf")
    best_val_huff = float("inf")
    test_at_m: dict[int, dict[str, float]] = {0: base_p0}

    if cur_val is not None:
        val_p0 = _price_corpora(cur_train, cur_val, 0, active_keys)
        best_val_unif = val_p0["uniform_nats_per_proof"]
        best_val_ce = val_p0["freq_ce_nats_per_proof"]
        best_val_huff = val_p0["huffman_nats_per_proof"]

    checkpoints_set = set(eval_checkpoints)
    curve: list[dict[str, Any]] = []

    def _entry(m_now: int, pm_cur: dict[str, float]) -> dict[str, Any]:
        return {
            "m": int(m_now),
            "test_tokens_after": int(pm_cur["test_tokens"]),
            "token_reduction_pct": round(100.0 * (1.0 - pm_cur["test_tokens"] / test_n0), 4),
            "uniform_nats_per_proof": round(pm_cur["uniform_nats_per_proof"], 4),
            "uniform_delta_nats_per_proof": round(
                pm_cur["uniform_nats_per_proof"] - base_p0["uniform_nats_per_proof"], 4
            ),
            "freq_ce_nats_per_proof": round(pm_cur["freq_ce_nats_per_proof"], 4),
            "freq_ce_delta_nats_per_proof": round(
                pm_cur["freq_ce_nats_per_proof"] - base_p0["freq_ce_nats_per_proof"], 4
            ),
            "huffman_nats_per_proof": round(pm_cur["huffman_nats_per_proof"], 4),
            "huffman_delta_nats_per_proof": round(
                pm_cur["huffman_nats_per_proof"] - base_p0["huffman_nats_per_proof"], 4
            ),
            "beats_uniform": bool(pm_cur["uniform_nats_per_proof"] < base_p0["uniform_nats_per_proof"] - 1e-12),
            "beats_freq_ce": bool(pm_cur["freq_ce_nats_per_proof"] < base_p0["freq_ce_nats_per_proof"] - 1e-12),
            "beats_huffman": bool(pm_cur["huffman_nats_per_proof"] < base_p0["huffman_nats_per_proof"] - 1e-12),
        }

    if 0 in checkpoints_set:
        curve.append(_entry(0, base_p0))

    for step in range(1, max_macros + 1):
        pair_counts = _count_nonoverlapping_pairs(cur_train, protect_wire_boundaries=False)
        if not pair_counts:
            break
        best_pair, best_freq = min(pair_counts.items(), key=lambda kv: (-kv[1], repr(kv[0])))
        if best_freq < 2:
            break
        macro_tok = f"M{step}"
        active_keys.add(macro_tok)
        cur_train, _ = _apply_pair_contraction(cur_train, best_pair, macro_tok)
        cur_test, _ = _apply_pair_contraction(cur_test, best_pair, macro_tok)
        if cur_val is not None:
            cur_val, _ = _apply_pair_contraction(cur_val, best_pair, macro_tok)
            vp = _price_corpora(cur_train, cur_val, step, active_keys)
            improved_any = False
            if vp["uniform_nats_per_proof"] < best_val_unif - 1e-12:
                best_val_unif = vp["uniform_nats_per_proof"]
                best_val_unif_m = step
                improved_any = True
            if vp["freq_ce_nats_per_proof"] < best_val_ce - 1e-12:
                best_val_ce = vp["freq_ce_nats_per_proof"]
                best_val_ce_m = step
                improved_any = True
            if vp["huffman_nats_per_proof"] < best_val_huff - 1e-12:
                best_val_huff = vp["huffman_nats_per_proof"]
                best_val_huff_m = step
                improved_any = True
            if improved_any or (step in checkpoints_set):
                pm_cur = _price_corpora(cur_train, cur_test, step, active_keys)
                test_at_m[step] = pm_cur
                if step in checkpoints_set:
                    curve.append(_entry(step, pm_cur))
        elif step in checkpoints_set:
            pm_cur = _price_corpora(cur_train, cur_test, step, active_keys)
            curve.append(_entry(step, pm_cur))

    own_budget_eval: dict[str, Any] | None = None
    if cur_val is not None:
        own_budget_eval = {
            "uniform": {
                "source_validated_m_star": int(best_val_unif_m),
                **_entry(best_val_unif_m, test_at_m[best_val_unif_m]),
            },
            "freq_ce": {
                "source_validated_m_star": int(best_val_ce_m),
                **_entry(best_val_ce_m, test_at_m[best_val_ce_m]),
            },
            "huffman": {
                "source_validated_m_star": int(best_val_huff_m),
                **_entry(best_val_huff_m, test_at_m[best_val_huff_m]),
            },
        }

    return {
        "V": int(V),
        "source_vocab_frozen": bool(freeze_source_vocab),
        "unknown_val_tokens_mapped_to_unk": int(val_unk_count),
        "unknown_test_tokens_mapped_to_unk": int(test_unk_count),
        "log_V_nats": round(math.log(V), 4),
        "train_unigram_entropy_nats": round(train_unigram_entropy, 4),
        "m0_uniform_nats_per_proof": round(base_p0["uniform_nats_per_proof"], 4),
        "m0_freq_ce_nats_per_proof": round(base_p0["freq_ce_nats_per_proof"], 4),
        "m0_huffman_nats_per_proof": round(base_p0["huffman_nats_per_proof"], 4),
        "unigram_prior_alone_saving_nats_per_proof": round(
            base_p0["freq_ce_nats_per_proof"] - base_p0["uniform_nats_per_proof"], 4
        ),
        "huffman_prior_alone_saving_nats_per_proof": round(
            base_p0["huffman_nats_per_proof"] - base_p0["uniform_nats_per_proof"], 4
        ),
        "laplace_alpha": float(laplace_alpha),
        "own_source_selected_budget_eval": own_budget_eval,
        "curve": curve,
    }


def shuffled_proof_null_audit(
    train_traces: Sequence[Sequence[Any]],
    test_traces: Sequence[Sequence[Any]],
    *,
    m_eval: int = 80,
    base_vocab: Iterable[Any] | None = None,
    base_vocab_size: int | None = None,
    n_shuffles: int = 5,
    seed: int = 20261215,
) -> dict[str, Any]:
    """Shuffled-proof null control (P15-2 / §4.3 Test 5): compares real proofs against
    (1) within-proof shuffled proofs and (2) corpus-wide shuffled proofs (preserving
    exact proof lengths and exact token frequencies while destroying sequential idioms),
    evaluated under BOTH uniform Prop-26 pricing and smoothed frequency pricing.
    """
    import random as _random

    raw_train = [list(tr) for tr in train_traces if len(tr) > 0]
    raw_test = [list(tr) for tr in test_traces if len(tr) > 0]

    def _run_once(tr_seq: list[list[Any]], te_seq: list[list[Any]]) -> dict[str, float]:
        aud = frequency_weighted_pricing_audit(
            tr_seq,
            te_seq,
            max_macros=m_eval,
            base_vocab=base_vocab,
            base_vocab_size=base_vocab_size,
            eval_checkpoints=(0, m_eval),
        )
        pt = aud["curve"][-1]
        return {
            "token_reduction_pct": float(pt["token_reduction_pct"]),
            "uniform_delta_nats_per_proof": float(pt["uniform_delta_nats_per_proof"]),
            "freq_ce_delta_nats_per_proof": float(pt["freq_ce_delta_nats_per_proof"]),
            "huffman_delta_nats_per_proof": float(pt["huffman_delta_nats_per_proof"]),
            "beats_uniform": 1.0 if pt["beats_uniform"] else 0.0,
            "beats_freq_ce": 1.0 if pt["beats_freq_ce"] else 0.0,
        }

    real_res = _run_once(raw_train, raw_test)

    within_runs: list[dict[str, float]] = []
    corpus_runs: list[dict[str, float]] = []
    rng = _random.Random(seed)

    for _ in range(n_shuffles):
        # 1) Within-proof shuffle (preserves per-proof multiset & global unigram frequencies)
        tr_w = [list(tr) for tr in raw_train]
        te_w = [list(tr) for tr in raw_test]
        for tr in tr_w:
            rng.shuffle(tr)
        for te in te_w:
            rng.shuffle(te)
        within_runs.append(_run_once(tr_w, te_w))

        # 2) Corpus-wide shuffle (preserves exact proof lengths & exact global unigram frequencies)
        tr_flat = [tok for tr in raw_train for tok in tr]
        te_flat = [tok for tr in raw_test for tok in tr]
        rng.shuffle(tr_flat)
        rng.shuffle(te_flat)
        tr_c: list[list[Any]] = []
        pos = 0
        for tr in raw_train:
            L = len(tr)
            tr_c.append(tr_flat[pos : pos + L])
            pos += L
        te_c: list[list[Any]] = []
        pos = 0
        for te in raw_test:
            L = len(te)
            te_c.append(te_flat[pos : pos + L])
            pos += L
        corpus_runs.append(_run_once(tr_c, te_c))

    def _mean_dict(runs: list[dict[str, float]]) -> dict[str, float]:
        keys = runs[0].keys()
        return {k: round(sum(r[k] for r in runs) / len(runs), 4) for k in keys}

    within_mean = _mean_dict(within_runs)
    corpus_mean = _mean_dict(corpus_runs)

    unigram_share_red = (
        within_mean["token_reduction_pct"] / max(real_res["token_reduction_pct"], 1e-9)
    )
    corpus_share_red = (
        corpus_mean["token_reduction_pct"] / max(real_res["token_reduction_pct"], 1e-9)
    )
    unigram_share_nats = (
        within_mean["uniform_delta_nats_per_proof"] / real_res["uniform_delta_nats_per_proof"]
        if abs(real_res["uniform_delta_nats_per_proof"]) > 1e-9
        else 0.0
    )

    return {
        "m_eval": int(m_eval),
        "n_shuffles": int(n_shuffles),
        "real": {k: round(v, 4) for k, v in real_res.items()},
        "within_proof_shuffled_null": within_mean,
        "corpus_wide_shuffled_null": corpus_mean,
        "within_null_share_of_real_reduction_pct": round(100.0 * unigram_share_red, 2),
        "corpus_null_share_of_real_reduction_pct": round(100.0 * corpus_share_red, 2),
        "within_null_share_of_real_uniform_nats_pct": round(100.0 * unigram_share_nats, 2),
        "genuine_sequential_residual_reduction_pp": round(
            real_res["token_reduction_pct"] - within_mean["token_reduction_pct"], 4
        ),
        "genuine_sequential_residual_vs_corpus_reduction_pp": round(
            real_res["token_reduction_pct"] - corpus_mean["token_reduction_pct"], 4
        ),
        "genuine_sequential_residual_uniform_nats": round(
            real_res["uniform_delta_nats_per_proof"] - within_mean["uniform_delta_nats_per_proof"], 4
        ),
        "genuine_sequential_residual_freq_ce_nats": round(
            real_res["freq_ce_delta_nats_per_proof"] - within_mean["freq_ce_delta_nats_per_proof"], 4
        ),
    }
