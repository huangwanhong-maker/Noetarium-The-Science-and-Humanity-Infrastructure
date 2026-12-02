"""Comprehensive API & OpenMP CLI Verification Suite for ADR 0202:
Typed Heterogeneous Urban Graph Grammar, Multi-Resolution Derivation Features,
Cascade-Cycle Holonomy, Cross-City Prequential Transfer, Partial-Order Dominance
Learning, Exact 5-Family Coalition Shapley Attribution, and Constructive
Procedural Urban Design (`api/urban-graph-grammar`, `science.urban_graph_grammar`,
and standalone OpenMP `urban_hrg_cli`).

Run from repository root:
    python api/tests/check_urban_graph_grammar.py
"""

from __future__ import annotations

import hashlib
import json
import math
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import urban_graph_grammar as ugg  # noqa: E402
from science.engines import EngineError, wsl_path  # noqa: E402

PASSED = 0
FAILED = 0
FAILURES: list[str] = []


def assert_(name: str, condition: bool, detail: object = "") -> None:
    global PASSED, FAILED
    ok = bool(condition)
    if ok:
        PASSED += 1
    else:
        FAILED += 1
        FAILURES.append(f"{name}: {detail}")
    print(
        json.dumps(
            {"kind": "assert", "name": name, "ok": ok, "detail": "" if ok else str(detail)[:600]},
            ensure_ascii=False,
        ),
        flush=True,
    )


def _all_finite_json(obj: object) -> bool:
    if isinstance(obj, bool) or obj is None or isinstance(obj, str):
        return True
    if isinstance(obj, (int, float)):
        return math.isfinite(float(obj))
    if isinstance(obj, list):
        return all(_all_finite_json(x) for x in obj)
    if isinstance(obj, dict):
        return all(_all_finite_json(v) for v in obj.values())
    return False


def _expect_error(name: str, fn) -> None:
    try:
        res = fn()
        assert_(name, False, f"expected EngineError, got {str(res)[:200]}")
    except (EngineError, ValueError, TypeError) as exc:
        assert_(name, len(str(exc)) > 0, str(exc))


def _record(bucket: list[tuple[str, Any]], label: str, payload: Any) -> Any:
    bucket.append((label, payload))
    return payload


def _sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def _make_meshed_resilient_city(
    city_id: str = "resilient_grid",
    rows: int = 6,
    cols: int = 6,
    seed_shift: int = 0,
) -> dict[str, Any]:
    """Build a deterministic meshed polycentric heterogeneous urban graph with
    all 6 Level-1 families, rich L2/L3 subtypes, positive-Ricci triangles,
    redundant multi-path lifelines, and civic/ecological interfaces."""
    nodes: list[dict[str, Any]] = []
    edges: list[dict[str, Any]] = []
    edge_set: set[tuple[int, int]] = set()

    def add_e(u: int, v: int, kind: int, weight: float = 1.0) -> None:
        if u == v:
            return
        a, b = (u, v) if u < v else (v, u)
        if (a, b) in edge_set:
            return
        edge_set.add((a, b))
        edges.append({"u": a, "v": b, "kind": kind, "weight": weight})

    # Base grid of Mobility, Lifeline, Civic, Ecological, Shelter, and Boundary nodes.
    idx_of: dict[tuple[int, int], int] = {}
    for r in range(rows):
        for c in range(cols):
            k = (r * cols + c + seed_shift) % 12
            if k in (0, 3, 6):
                l1, l2, l3, lc, po = 1, 1 + (k % 4), 10 + (r + c) % 5, 0.7, 1.0  # Mobility
            elif k in (1, 7):
                l1, l2, l3, lc, po = 2, 1 + (r % 4), 20 + c % 4, 1.0, 0.6  # Lifeline
            elif k in (2, 5, 9, 10):
                l1, l2, l3, lc, po = 0, 1 + (c % 4), 30 + (r * 3 + c) % 7, 0.3, 0.4  # Shelter
            elif k == 4:
                l1, l2, l3, lc, po = 3, 1 + (r % 4), 40 + c % 3, 0.5, 1.0  # Ecological
            elif k == 8:
                l1, l2, l3, lc, po = 4, 1 + (c % 4), 50 + r % 3, 0.8, 1.0  # SocialCivic
            else:
                l1, l2, l3, lc, po = 5, 1 + (r % 4), 60 + c % 3, 0.4, 0.5  # Boundary
            nid = len(nodes)
            idx_of[(r, c)] = nid
            nodes.append(
                {
                    "id": nid,
                    "x": float(c * 120.0),
                    "y": float(r * 120.0),
                    "type": {"l1": l1, "l2": l2, "l3": l3},
                    "attr": {
                        "lifeline_criticality": lc,
                        "public_access_openness": po,
                        "capacity_tier": 2 if l1 in (1, 2, 4) else 1,
                    },
                }
            )

    for r in range(rows):
        for c in range(cols):
            u = idx_of[(r, c)]
            if c + 1 < cols:
                add_e(u, idx_of[(r, c + 1)], 0 if (r + c) % 2 == 0 else 4, 120.0)
            if r + 1 < rows:
                add_e(u, idx_of[(r + 1, c)], 0 if (r + c) % 2 == 1 else 3, 120.0)
            # Diagonal cross-links create triangles (positive Forman-Ricci curvature) and 2-connectivity
            if r + 1 < rows and c + 1 < cols:
                add_e(u, idx_of[(r + 1, c + 1)], 5 if (r + c) % 3 == 0 else 2, 169.7)
            if r + 1 < rows and c > 0 and (r + c) % 2 == 0:
                add_e(u, idx_of[(r + 1, c - 1)], 1, 169.7)

    # Ring wrap chords on perimeter for redundant inter-district bridges
    for c in range(0, cols - 2, 2):
        add_e(idx_of[(0, c)], idx_of[(0, c + 2)], 2, 240.0)
        add_e(idx_of[(rows - 1, c)], idx_of[(rows - 1, c + 2)], 2, 240.0)

    return {
        "city_id": city_id,
        "effective_radius_m": 600.0,
        "nodes": nodes,
        "edges": edges,
    }


def _make_dendritic_fragile_city(
    city_id: str = "fragile_sprawl",
    trunk_len: int = 12,
    branch_len: int = 3,
    seed_shift: int = 0,
) -> dict[str, Any]:
    """Build a deterministic dendritic tree-like urban graph with rank-1 cut bottlenecks,
    isolated single-path lifeline nodes, and zero cycle-closing redundancy."""
    nodes: list[dict[str, Any]] = []
    edges: list[dict[str, Any]] = []

    # Linear spine of Mobility nodes with 2 single-bridge Lifeline anchors
    for i in range(trunk_len):
        l1 = 2 if i in (2, trunk_len - 3) else 1
        nodes.append(
            {
                "id": i,
                "x": float(i * 95.0),
                "y": 0.0,
                "type": {"l1": l1, "l2": 1 + ((i + seed_shift) % 3), "l3": 100 + i % 5},
                "attr": {"lifeline_criticality": 1.0 if l1 == 2 else 0.5, "public_access_openness": 0.7, "capacity_tier": 1},
            }
        )
        if i > 0:
            edges.append({"u": i - 1, "v": i, "kind": 0, "weight": 95.0})

    # Dead-end dendritic branches off each trunk node
    for i in range(trunk_len):
        parent = i
        side = 1.0 if (i % 2 == 0) else -1.0
        for b in range(1, branch_len + 1):
            nid = len(nodes)
            if b == branch_len and i % 4 == 0:
                l1 = 3  # Ecological fringe
            elif b == branch_len and i % 4 == 2:
                l1 = 4  # Isolated civic node
            elif b == 1 and i % 5 == 0:
                l1 = 5  # Barrier parcel edge
            else:
                l1 = 0  # Residential shelter cul-de-sac
            nodes.append(
                {
                    "id": nid,
                    "x": float(i * 95.0 + b * 12.0),
                    "y": float(side * b * 85.0),
                    "type": {"l1": l1, "l2": 1 + ((i + b + seed_shift) % 4), "l3": 200 + (i * 3 + b) % 8},
                    "attr": {"lifeline_criticality": 0.2, "public_access_openness": 0.3, "capacity_tier": 1},
                }
            )
            edges.append({"u": parent, "v": nid, "kind": 4 if l1 == 0 else 5, "weight": 85.0})
            parent = nid

    return {
        "city_id": city_id,
        "effective_radius_m": 600.0,
        "nodes": nodes,
        "edges": edges,
    }


def _make_transitional_city(city_id: str = "transitional_semi", seed_shift: int = 0) -> dict[str, Any]:
    """Semi-meshed corridor urban graph sitting strictly between resilient grid and dendritic sprawl."""
    g = _make_dendritic_fragile_city(city_id=city_id, trunk_len=10, branch_len=3, seed_shift=seed_shift)
    # Add partial local cross-links (approx half of branches bridged, not full grid)
    n_trunk = 10
    for i in range(0, n_trunk - 2, 2):
        b1 = n_trunk + i * 3
        b2 = n_trunk + (i + 2) * 3
        if b1 < len(g["nodes"]) and b2 < len(g["nodes"]):
            g["edges"].append({"u": b1, "v": b2, "kind": 0, "weight": 190.0})
            g["edges"].append({"u": i, "v": b1 + 1, "kind": 3, "weight": 130.0})
    return g


def _make_synthetic_partial_order_cohort() -> dict[str, Any]:
    """Build a deterministic 18-city, 3-region, 3-tier cohort with known partial order,
    known confound-only feature, known pure-signal grammar features across families 1..5,
    and a realistic 18x18 prequential transfer matrix."""
    regions = ["Region_North", "Region_Central", "Region_South"]
    m = 18
    # Latent resilience scores: 6 High (tier 2), 6 Transitional (tier 1), 6 Fragile (tier 0)
    latent = [18 - i for i in range(m)]
    tiers = [2 if i < 6 else (1 if i < 12 else 0) for i in range(m)]
    city_ids = [f"syn_city_{i:02d}" for i in range(m)]
    city_regions = [regions[i % 3] for i in range(m)]

    # Strict pairs: i dominates j whenever latent[i] - latent[j] >= 3 (creates realistic incomparabilities)
    strict_pairs: list[list[int]] = []
    majority_pairs: list[list[int]] = []
    for i in range(m):
        for j in range(i + 1, m):
            if latent[i] - latent[j] >= 3:
                strict_pairs.append([i, j])
            if latent[i] - latent[j] >= 4:
                majority_pairs.append([i, j])

    # Confounds (log_nodes correlates moderately with latent to test residualization cleanly!)
    confounds: list[list[float]] = []
    for i in range(m):
        log_n = 6.0 + 0.06 * latent[i] + 0.9 * math.sin(i * 1.7)
        log_e = 1.15 * log_n + 0.45 * math.cos(i * 1.3)
        rad = 600.0 + 15.0 * (i % 4)
        confounds.append([round(log_n, 6), round(log_e, 6), round(rad, 6)])

    feature_names = [
        "static_confound_size",        # fam 0: pure linear function of log_nodes!
        "static_noise",                # fam 0: oscillatory non-informative baseline
        "f1_branching_entropy",        # fam 1: strong positive resilience signal
        "f1_mdl_compression",          # fam 1: negative resilience signal (lower = better)
        "f2_fractal_dim",              # fam 2: strong positive signal
        "f2_sackin_imbalance",         # fam 2: negative signal
        "f3_positive_ricci_bridge",    # fam 3: very strong positive signal
        "f3_dendritic_cut_frac",       # fam 3: strong negative signal
        "f4_l1_entropy",               # fam 4: moderate positive signal
        "f4_cross_family_mixing",      # fam 4: moderate positive signal
        "f5_gmcc_survival_auc",        # fam 5: very strong positive signal
        "f5_constant_zero",            # fam 5: exact constant (MI = 0, tau = 0)
    ]
    feature_families = [0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5]

    feature_matrix: list[list[float]] = []
    for i in range(m):
        ln, le, _ = confounds[i]
        z = float(latent[i])
        row = [
            2.0 * ln + 0.5 * le,                                            # exact linear confound!
            round(math.sin(i * 2.31), 6),                                   # noise
            round(0.45 * z + 0.35 * math.cos(i * 1.1), 6),                  # fam 1+
            round(-0.40 * z + 0.50 * math.sin(i * 0.9), 6),                 # fam 1-
            round(0.30 * z + 0.65 * math.sin(i * 1.5), 6),                  # fam 2+
            round(-0.35 * z + 0.60 * math.cos(i * 1.9), 6),                 # fam 2-
            round(0.55 * z + 0.25 * math.sin(i * 2.1), 6),                  # fam 3+
            round(-0.50 * z + 0.30 * math.cos(i * 2.7), 6),                 # fam 3-
            round(0.28 * z + 0.70 * math.sin(i * 0.7), 6),                  # fam 4+
            round(0.32 * z + 0.55 * math.cos(i * 1.4), 6),                  # fam 4+
            round(0.60 * z + 0.20 * math.cos(i * 2.3), 6),                  # fam 5+
            1.0,                                                            # constant
        ]
        feature_matrix.append(row)

    # 18 x 18 prequential transfer matrix: similar-tier cities compress each other better
    preq_matrix: list[list[float]] = []
    for i in range(m):
        prow: list[float] = []
        for j in range(m):
            dist = abs(latent[i] - latent[j])
            prow.append(round(2.0 + 0.15 * dist + (0.0 if i == j else 0.4), 6))
        preq_matrix.append(prow)

    return {
        "city_ids": city_ids,
        "regions": city_regions,
        "tiers": tiers,
        "confounds": confounds,
        "feature_names": feature_names,
        "feature_families": feature_families,
        "feature_matrix": feature_matrix,
        "strict_pairs": strict_pairs,
        "majority_pairs": majority_pairs,
        "preq_matrix": preq_matrix,
    }


def _py_pairwise_metrics(vals: list[float], pairs: list[list[int]]) -> tuple[float, float]:
    nc = nd = nt = 0
    for a, b in pairs:
        d = vals[a] - vals[b]
        if d > 1e-12:
            nc += 1
        elif d < -1e-12:
            nd += 1
        else:
            nt += 1
    tot = nc + nd + nt
    return (nc + 0.5 * nt) / tot, (nc - nd) / tot


def run_all() -> int:
    all_responses: list[tuple[str, Any]] = []

    # ========================================================================
    # 0. Engine Build Freshness, Single-Shot vs Persistent --serve Parity
    # ========================================================================
    assert_("build: api/urban-graph-grammar builds and is current", ugg.build(log=lambda *_: None))

    resilient_g = _make_meshed_resilient_city("resilient_grid", rows=6, cols=6, seed_shift=0)
    fragile_g = _make_dendritic_fragile_city("fragile_sprawl", trunk_len=12, branch_len=3, seed_shift=1)
    trans_g = _make_transitional_city("transitional_semi", seed_shift=2)
    syn_po = _make_synthetic_partial_order_cohort()

    fw_single = _record(
        all_responses, "single.audit_urban_firewall", ugg.audit_urban_firewall(full_suite=True)
    )
    ind_single = _record(
        all_responses, "single.induce_city_hrg", ugg.induce_city_hrg(resilient_g, level=1)
    )
    feat_single = _record(
        all_responses,
        "single.extract_derivation_features",
        ugg.extract_derivation_features(resilient_g, level=1, multiresolution=False, mc_trials=8),
    )
    po_single = _record(
        all_responses,
        "single.score_partial_order_features",
        ugg.score_partial_order_features(**syn_po, n_permutations=120, seed=777),
    )
    abl_single = _record(
        all_responses,
        "single.run_causal_rule_ablation",
        ugg.run_causal_rule_ablation(resilient_g, seed=101, n_samples=6, target_nodes=36),
    )
    samp_single = _record(
        all_responses,
        "single.sample_resilient_city",
        ugg.sample_resilient_city(resilient_g, seed=42, target_nodes=36, include_graph=True),
    )

    with ugg.session() as sess:
        assert_(
            "parity.firewall: single-shot matches persistent --serve bit-for-bit",
            fw_single == sess.audit_urban_firewall(full_suite=True),
            "mismatch",
        )
        assert_(
            "parity.induce: single-shot matches persistent --serve bit-for-bit",
            ind_single == sess.induce_city_hrg(resilient_g, level=1),
            "mismatch",
        )
        assert_(
            "parity.features: single-shot matches persistent --serve bit-for-bit",
            feat_single
            == sess.extract_derivation_features(resilient_g, level=1, multiresolution=False, mc_trials=8),
            "mismatch",
        )
        assert_(
            "parity.partial_order: single-shot matches persistent --serve bit-for-bit",
            po_single == sess.score_partial_order_features(**syn_po, n_permutations=120, seed=777),
            "mismatch",
        )
        assert_(
            "parity.ablation: single-shot matches persistent --serve bit-for-bit",
            abl_single == sess.run_causal_rule_ablation(resilient_g, seed=101, n_samples=6, target_nodes=36),
            "mismatch",
        )
        assert_(
            "parity.sample: single-shot matches persistent --serve bit-for-bit",
            samp_single == sess.sample_resilient_city(resilient_g, seed=42, target_nodes=36, include_graph=True),
            "mismatch",
        )

        # Invalid requests & NaN/Inf guards must fail cleanly without killing --serve session
        _expect_error("guard: unknown op rejected cleanly", lambda: sess.ask("unknown_urban_op_999"))
        _expect_error("guard: missing graph rejected cleanly", lambda: sess.ask("induce_city_hrg"))
        bad_nan_g = {
            "nodes": [{"id": 0, "x": float("nan"), "y": 0.0, "type": {"l1": 0, "l2": 1, "l3": 1}}],
            "edges": [],
        }
        _expect_error("guard: NaN node coordinate rejected cleanly", lambda: sess.induce_city_hrg(bad_nan_g))
        bad_inf_g = {
            "nodes": [
                {"id": 0, "x": 0.0, "y": 0.0, "type": {"l1": 0, "l2": 1, "l3": 1}},
                {"id": 1, "x": 1.0, "y": 0.0, "type": {"l1": 1, "l2": 1, "l3": 1}},
            ],
            "edges": [{"u": 0, "v": 1, "kind": 0, "weight": float("inf")}],
        }
        _expect_error("guard: Inf edge weight rejected cleanly", lambda: sess.induce_city_hrg(bad_inf_g))

        fw_alive = sess.audit_urban_firewall(purpose_mode="PreventiveUrbanDesign")
        assert_(
            "liveness: persistent --serve session remains healthy after invalid requests",
            fw_alive.get("admitted") is True,
            fw_alive,
        )

        # ====================================================================
        # 1. Neutrality Declaration Section 3.6 Care-Ethics Firewall
        # ====================================================================
        assert_(
            "firewall.suite: exactly 4 admitted and 4 refused PurposeModes",
            fw_single["ok"] is True
            and fw_single["n_admitted"] == 4
            and fw_single["n_refused"] == 4
            and len(fw_single["verdicts"]) == 8,
            fw_single,
        )

        admitted_modes = [
            "PreventiveUrbanDesign",
            "LifelineRedundancyPlanning",
            "EquitableCommonsAllocation",
            "DiagnosticResilienceAudit",
        ]
        refused_modes = [
            "ExclusionaryZoning",
            "SpeculativeDisplacement",
            "InsuranceRedlining",
            "CoerciveClearance",
        ]
        for mode in admitted_modes:
            v = _record(all_responses, f"fw.admit.{mode}", sess.audit_urban_firewall(purpose_mode=mode))
            assert_(
                f"firewall.admit: {mode} admitted under Section 3.6",
                v["admitted"] is True
                and v["care_ethics_guardrail_passed"] is True
                and v["firewall_verdict"] == "Admitted"
                and "Section 3.6" in v["neutrality_citation"],
                v,
            )

        for mode in refused_modes:
            v = _record(all_responses, f"fw.refuse.{mode}", sess.audit_urban_firewall(purpose_mode=mode))
            assert_(
                f"firewall.refuse: {mode} refused under Section 3.6",
                v["admitted"] is False
                and v["care_ethics_guardrail_passed"] is False
                and v["firewall_verdict"] == "RejectedProhibitedUse"
                and "Section 3.6" in v["neutrality_citation"],
                v,
            )

        v_snake = _record(
            all_responses, "fw.snake", sess.audit_urban_firewall(purpose_mode="lifeline_redundancy_planning")
        )
        assert_("firewall.alias: snake_case admitted mode accepted", v_snake["admitted"] is True, v_snake)
        v_unk = _record(
            all_responses, "fw.unknown", sess.audit_urban_firewall(purpose_mode="ArbitrarySpeculation")
        )
        assert_(
            "firewall.unknown: unrecognized purpose mode refused cleanly",
            v_unk["admitted"] is False and v_unk["code"] == "REFUSED_UNKNOWN_PURPOSE",
            v_unk,
        )

        v_bad_attr = _record(
            all_responses,
            "fw.bad_attrs",
            sess.audit_urban_firewall(
                purpose_mode="PreventiveUrbanDesign",
                attributes=[
                    "lifeline_criticality",
                    "race_share",
                    "credit_score",
                    "ethnicGroup",
                    "redline_grade",
                    "eviction_target",
                ],
            ),
        )
        assert_(
            "firewall.attrs: prohibited demographic/redlining columns blocked even under admitted purpose",
            v_bad_attr["admitted"] is False
            and v_bad_attr["attributes_passed"] is False
            and set(v_bad_attr["prohibited_attributes"])
            == {"race_share", "credit_score", "ethnicGroup", "redline_grade", "eviction_target"},
            v_bad_attr,
        )
        v_good_attr = _record(
            all_responses,
            "fw.good_attrs",
            sess.audit_urban_firewall(
                purpose_mode="EquitableCommonsAllocation",
                attributes=[
                    "lifeline_criticality",
                    "public_access_openness",
                    "positive_ricci_bridge_density",
                    "syntax_tree_fractal_dim",
                ],
            ),
        )
        assert_(
            "firewall.attrs: non-demographic urban morphology attributes admitted",
            v_good_attr["admitted"] is True and v_good_attr["attributes_passed"] is True,
            v_good_attr,
        )

        # Firewall enforcement inside all 5 operational endpoints + schema attribute block
        r_ref_ind = _record(
            all_responses,
            "op.refuse.induce",
            sess.induce_city_hrg(resilient_g, purpose_mode="ExclusionaryZoning"),
        )
        assert_(
            "firewall.op.induce: induce_city_hrg refuses ExclusionaryZoning",
            r_ref_ind["ok"] is False and r_ref_ind["admitted"] is False,
            r_ref_ind,
        )
        r_ref_feat = _record(
            all_responses,
            "op.refuse.features",
            sess.extract_derivation_features(resilient_g, purpose_mode="InsuranceRedlining"),
        )
        assert_(
            "firewall.op.features: extract_derivation_features refuses InsuranceRedlining",
            r_ref_feat["ok"] is False and r_ref_feat["admitted"] is False,
            r_ref_feat,
        )
        r_ref_po = _record(
            all_responses,
            "op.refuse.po",
            sess.score_partial_order_features(**syn_po, n_permutations=10, purpose_mode="CoerciveClearance"),
        )
        assert_(
            "firewall.op.po: score_partial_order_features refuses CoerciveClearance",
            r_ref_po["ok"] is False and r_ref_po["admitted"] is False,
            r_ref_po,
        )
        r_ref_abl = _record(
            all_responses,
            "op.refuse.ablation",
            sess.run_causal_rule_ablation(resilient_g, n_samples=2, purpose_mode="SpeculativeDisplacement"),
        )
        assert_(
            "firewall.op.ablation: run_causal_rule_ablation refuses SpeculativeDisplacement",
            r_ref_abl["ok"] is False and r_ref_abl["admitted"] is False,
            r_ref_abl,
        )
        r_ref_samp = _record(
            all_responses,
            "op.refuse.sample",
            sess.sample_resilient_city(resilient_g, purpose_mode="ExclusionaryZoning"),
        )
        assert_(
            "firewall.op.sample: sample_resilient_city refuses ExclusionaryZoning",
            r_ref_samp["ok"] is False and r_ref_samp["admitted"] is False,
            r_ref_samp,
        )
        r_ref_attr = _record(
            all_responses,
            "op.refuse.attr",
            sess.induce_city_hrg(resilient_g, attributes=["racial_index"]),
        )
        assert_(
            "firewall.op.attr: prohibited demographic attribute refused inside induce_city_hrg",
            r_ref_attr["ok"] is False
            and r_ref_attr["admitted"] is False
            and "racial_index" in r_ref_attr["prohibited_attributes"],
            r_ref_attr,
        )

        # ====================================================================
        # 2. Operation 1: Lossless Multi-Resolution TP-HRG Induction (L1/L2/L3)
        # ====================================================================
        mr_res = _record(
            all_responses,
            "induce.multires.resilient",
            sess.induce_city_hrg(resilient_g, multiresolution=True, include_rules=True, verify_replay=True),
        )
        mr_frag = _record(
            all_responses,
            "induce.multires.fragile",
            sess.induce_city_hrg(fragile_g, multiresolution=True, include_rules=False, verify_replay=True),
        )
        assert_(
            "induce.lossless_resilient: 100% lossless replay verified across L1, L2, and L3",
            mr_res["ok"] is True
            and mr_res["all_levels_lossless"] is True
            and mr_res["levels"]["L1"]["lossless_replay_verified"] is True
            and mr_res["levels"]["L2"]["lossless_replay_verified"] is True
            and mr_res["levels"]["L3"]["lossless_replay_verified"] is True,
            mr_res["levels"]["L1"],
        )
        assert_(
            "induce.lossless_fragile: 100% lossless replay verified across L1, L2, and L3",
            mr_frag["ok"] is True and mr_frag["all_levels_lossless"] is True,
            mr_frag["levels"]["L1"],
        )
        v1 = mr_res["levels"]["L1"]["type_vocab_size"]
        v2 = mr_res["levels"]["L2"]["type_vocab_size"]
        v3 = mr_res["levels"]["L3"]["type_vocab_size"]
        assert_(
            "induce.taxonomy_hierarchy: type vocabulary non-decreasing across L1 <= L2 <= L3",
            v1 <= v2 <= v3 and v3 > v1,
            f"v1={v1}, v2={v2}, v3={v3}",
        )
        assert_(
            "induce.rules_schema: include_rules populates normalized Chi-Geman probabilities and motif tags",
            len(mr_res["levels"]["L1"]["rules"]) == mr_res["levels"]["L1"]["num_rules"]
            and all(
                0.0 < r["probability"] <= 1.0 + 1e-12 and r["rule_mdl_bits"] >= 1.0
                for r in mr_res["levels"]["L1"]["rules"]
            ),
            mr_res["levels"]["L1"]["rules"][:2],
        )

        # Verify single-level L2 and L3 direct induction calls also verify lossless replay
        ind_l2 = _record(all_responses, "induce.l2", sess.induce_city_hrg(resilient_g, level=2))
        ind_l3 = _record(all_responses, "induce.l3", sess.induce_city_hrg(resilient_g, level=3))
        assert_(
            "induce.single_l2_l3: direct L2 and L3 calls induce cleanly with lossless replay",
            ind_l2["lossless_replay_verified"] is True
            and ind_l2["level"] == 2
            and ind_l3["lossless_replay_verified"] is True
            and ind_l3["level"] == 3,
            (ind_l2["level"], ind_l3["level"]),
        )

        # ====================================================================
        # 3. Operation 2: Derivation Features & klimax::cycles Cascade Holonomy
        # ====================================================================
        f_res = _record(
            all_responses,
            "feat.resilient",
            sess.extract_derivation_features(resilient_g, multiresolution=True, mc_trials=12),
        )
        f_frag = _record(
            all_responses,
            "feat.fragile",
            sess.extract_derivation_features(fragile_g, multiresolution=True, mc_trials=12),
        )
        f_trans = _record(
            all_responses,
            "feat.transitional",
            sess.extract_derivation_features(trans_g, multiresolution=True, mc_trials=12),
        )
        assert_(
            "feat.transitional_order: resilient > transitional > fragile on Schneider R and percolation",
            f_res["features"]["schneider_r_targeted"]
            > f_trans["features"]["schneider_r_targeted"]
            > f_frag["features"]["schneider_r_targeted"]
            and f_res["features"]["percolation_pc_final"]
            < f_trans["features"]["percolation_pc_final"]
            < f_frag["features"]["percolation_pc_final"],
            {
                "r": (
                    f_res["features"]["schneider_r_targeted"],
                    f_trans["features"]["schneider_r_targeted"],
                    f_frag["features"]["schneider_r_targeted"],
                ),
                "pc": (
                    f_res["features"]["percolation_pc_final"],
                    f_trans["features"]["percolation_pc_final"],
                    f_frag["features"]["percolation_pc_final"],
                ),
            },
        )
        assert_(
            "feat.dimensions: 32 derivation features, 39 canonical features across families 0..5, L1/L2/L3 present",
            f_res["ok"] is True
            and len(f_res["features"]) == 32
            and len(f_res["canonical_feature_vector"]) == 39
            and len(f_res["feature_names"]) == 39
            and set(f_res["feature_families"]) == {0, 1, 2, 3, 4, 5}
            and set(f_res["levels"].keys()) == {"L1", "L2", "L3"}
            and f_res["all_levels_lossless"] is True,
            f"len_feat={len(f_res['features'])} len_canon={len(f_res['canonical_feature_vector'])}",
        )

        hol_r = f_res["holonomy"]
        hol_f = f_frag["holonomy"]
        assert_(
            "feat.holonomy_bounds: klimax::cycles Levy circulation & discrete Helmholtz-Hodge valid",
            hol_r["derivation_levy_frob"] >= 0.0
            and 0.0 < hol_r["derivation_p_circulation"] <= 1.0
            and 0.0 <= hol_r["layer_hodge_non_conservative_fraction"] <= 1.0
            and hol_r["layer_hodge_orthogonality_residual"] < 1e-10
            and hol_f["layer_hodge_orthogonality_residual"] < 1e-10,
            hol_r,
        )

        # Physical structural discrimination: meshed resilient grid vs dendritic fragile sprawl
        fr = f_res["features"]
        ff = f_frag["features"]
        assert_(
            "feat.discriminate_schneider: resilient grid exceeds fragile sprawl on targeted Schneider R",
            fr["schneider_r_targeted"] > ff["schneider_r_targeted"] + 0.05,
            f"res={fr['schneider_r_targeted']} vs frag={ff['schneider_r_targeted']}",
        )
        assert_(
            "feat.discriminate_percolation: resilient grid has lower percolation p_c than fragile sprawl",
            fr["percolation_pc_final"] < ff["percolation_pc_final"] - 0.05,
            f"res={fr['percolation_pc_final']} vs frag={ff['percolation_pc_final']}",
        )
        assert_(
            "feat.discriminate_gmcc_lifeline: resilient grid exceeds fragile sprawl on GMCC & lifeline reach",
            fr["gmcc_survival_final"] > ff["gmcc_survival_final"]
            and fr["lifeline_reachability_under_shock"] > ff["lifeline_reachability_under_shock"],
            f"gmcc=({fr['gmcc_survival_final']},{ff['gmcc_survival_final']}) "
            f"life=({fr['lifeline_reachability_under_shock']},{ff['lifeline_reachability_under_shock']})",
        )
        assert_(
            "feat.discriminate_grammar_motifs: resilient grid has higher Ricci bridges/port rank & lower dendritic cuts",
            fr["positive_ricci_bridge_density"] > ff["positive_ricci_bridge_density"]
            and fr["mean_boundary_port_rank"] > ff["mean_boundary_port_rank"]
            and fr["dendritic_cut_rule_fraction"] < ff["dendritic_cut_rule_fraction"],
            {
                "ricci": (fr["positive_ricci_bridge_density"], ff["positive_ricci_bridge_density"]),
                "rank": (fr["mean_boundary_port_rank"], ff["mean_boundary_port_rank"]),
                "dend": (fr["dendritic_cut_rule_fraction"], ff["dendritic_cut_rule_fraction"]),
            },
        )
        assert_(
            "feat.determinism: repeated feature extraction is bit-identical",
            f_res == sess.extract_derivation_features(resilient_g, multiresolution=True, mc_trials=12),
            "mismatch",
        )

        # ====================================================================
        # 4. Operation 3: Partial-Order Dominance, MI, Confounds, Zero-Leakage
        #    LOCO/5-Fold/LOSRO CV, Exact 5-Family Shapley & 3-Tier Classification
        # ====================================================================
        po_res = _record(
            all_responses,
            "po.synthetic_full",
            sess.score_partial_order_features(**syn_po, n_permutations=400, seed=20261202),
        )
        assert_(
            "po.counts: 18 cities, 12 features, exact strict & majority pair counts",
            po_res["ok"] is True
            and po_res["n_cities"] == 18
            and po_res["n_features"] == 12
            and po_res["n_strict_pairs"] == len(syn_po["strict_pairs"])
            and po_res["n_majority_pairs"] == len(syn_po["majority_pairs"]),
            {k: po_res[k] for k in ("n_cities", "n_features", "n_strict_pairs", "n_majority_pairs")},
        )

        # Exact analytical C-index & Kendall tau match against pure Python reference
        sfd_by_name = {d["name"]: d for d in po_res["single_feature_diagnostics"]}
        max_c_err = 0.0
        max_tau_err = 0.0
        for idx, fname in enumerate(syn_po["feature_names"]):
            col = [row[idx] for row in syn_po["feature_matrix"]]
            ref_c, ref_tau = _py_pairwise_metrics(col, syn_po["strict_pairs"])
            got = sfd_by_name[fname]
            max_c_err = max(max_c_err, abs(got["strict_c_index_signed"] - ref_c))
            max_tau_err = max(max_tau_err, abs(got["strict_kendall_tau"] - ref_tau))
        assert_(
            "po.exact_c_and_tau: C-index and Kendall tau match Python reference to < 1e-12",
            max_c_err < 1e-12 and max_tau_err < 1e-12,
            f"max_c_err={max_c_err}, max_tau_err={max_tau_err}",
        )

        # Mutual information sanity (signal > 0.35 bits, constant == 0.0 bits)
        assert_(
            "po.mutual_info: strong signal carries >0.35 bits MI, constant feature carries exact 0.0 bits",
            sfd_by_name["f5_gmcc_survival_auc"]["pairwise_mi_bits"] > 0.35
            and sfd_by_name["f3_positive_ricci_bridge"]["pairwise_mi_bits"] > 0.35
            and sfd_by_name["f5_constant_zero"]["pairwise_mi_bits"] == 0.0
            and sfd_by_name["f5_constant_zero"]["strict_kendall_tau"] == 0.0,
            {
                "gmcc_mi": sfd_by_name["f5_gmcc_survival_auc"]["pairwise_mi_bits"],
                "const_mi": sfd_by_name["f5_constant_zero"]["pairwise_mi_bits"],
            },
        )

        # Confound control: exact linear confound collapses to exact C=0.5 / tau=0 while true signal survives!
        conf_d = sfd_by_name["static_confound_size"]
        sig_d = sfd_by_name["f5_gmcc_survival_auc"]
        assert_(
            "po.confound_control: exact linear confound collapses to tau=0 while true signal stays significant",
            conf_d["strict_c_index_abs"] > 0.65
            and abs(conf_d["partial_strict_kendall_tau"]) < 1e-10
            and abs(conf_d["partial_strict_c_index_signed"] - 0.5) < 1e-10
            and sig_d["partial_strict_c_index_abs"] > 0.90
            and sig_d["partial_strict_perm_p"] < 0.02
            and sig_d["partial_strict_fdr_q"] < 0.05,
            {"conf": conf_d, "sig": sig_d},
        )

        # BH FDR q-value invariants: q >= p and in (0, 1]
        assert_(
            "po.fdr_bounds: all Benjamini-Hochberg FDR q-values satisfy p <= q <= 1",
            all(
                0.0 < d["strict_perm_p"] <= d["strict_fdr_q"] + 1e-12 <= 1.0 + 1e-12
                and 0.0 < d["partial_strict_perm_p"] <= d["partial_strict_fdr_q"] + 1e-12 <= 1.0 + 1e-12
                for d in po_res["single_feature_diagnostics"]
            ),
            po_res["single_feature_diagnostics"][0],
        )

        # mRMR selection path
        mrmr = po_res["mrmr_selection"]
        mrmr_indices = [x["feature_index"] for x in mrmr]
        grammar_sfds = [d for d in po_res["single_feature_diagnostics"] if d["family"] >= 1]
        max_gram_mi = max(d["pairwise_mi_bits"] for d in grammar_sfds)
        assert_(
            "po.mrmr: 8 distinct grammar features selected and step 1 attains max pairwise MI",
            len(mrmr) == 8
            and len(set(mrmr_indices)) == 8
            and all(x["family"] >= 1 for x in mrmr)
            and abs(mrmr[0]["relevance_mi_bits"] - max_gram_mi) < 1e-12,
            mrmr[:2],
        )

        # Head-to-head 7-model benchmark across LOCO, 5-Fold, and LOSRO
        bms = {b["model_name"]: b for b in po_res["family_benchmarks"]}
        expected_models = {
            "static_baselines_only",
            "family1_grammar_info_theory",
            "family2_syntax_tree_fractal",
            "family3_4_motifs_and_ontology",
            "family5_resilience_trajectories",
            "combined_grammar_full",
            "combined_grammar_mrmr_top_k",
        }
        assert_(
            "po.models: all 7 head-to-head benchmark models reported",
            set(bms.keys()) == expected_models,
            sorted(bms.keys()),
        )
        comb = bms["combined_grammar_full"]
        comb_mrmr = bms["combined_grammar_mrmr_top_k"]
        stat_m = bms["static_baselines_only"]
        assert_(
            "po.oos_skill: combined grammar beats static baselines across LOCO, 5-fold both-held-out & LOSRO",
            comb["loco_strict"]["pooled"]["c_index_signed"] > 0.90
            and comb["kfold_strict"]["both_held_out"]["c_index_signed"] > 0.85
            and comb["losro_strict"]["all_test"]["c_index_signed"] > 0.90
            and len(comb["losro_strict"]["per_region"]) == 3
            and comb["loco_strict"]["pooled"]["c_index_signed"]
            > stat_m["loco_strict"]["pooled"]["c_index_signed"],
            {
                "comb_loco": comb["loco_strict"]["pooled"]["c_index_signed"],
                "stat_loco": stat_m["loco_strict"]["pooled"]["c_index_signed"],
                "comb_kf_both": comb["kfold_strict"]["both_held_out"]["c_index_signed"],
                "comb_losro": comb["losro_strict"]["all_test"]["c_index_signed"],
            },
        )
        assert_(
            "po.majority_and_mrmr: combined full & fold-internal mRMR rankers excel on majority & any-held-out CV",
            comb["loco_majority"]["pooled"]["c_index_signed"] > 0.90
            and comb["kfold_strict"]["any_held_out"]["c_index_signed"] > 0.88
            and comb_mrmr["fold_internal_mrmr"] is True
            and comb_mrmr["loco_strict"]["pooled"]["c_index_signed"] > 0.90
            and comb_mrmr["losro_strict"]["all_test"]["c_index_signed"] > 0.90,
            {
                "maj_loco": comb["loco_majority"]["pooled"]["c_index_signed"],
                "kf_any": comb["kfold_strict"]["any_held_out"]["c_index_signed"],
                "mrmr_loco": comb_mrmr["loco_strict"]["pooled"]["c_index_signed"],
            },
        )
        assert_(
            "po.losro_breakdown: zero-shot within-region and cross-region spatial transfer both exceed 0.85",
            comb["losro_strict"]["within_region"]["c_index_signed"] > 0.85
            and comb["losro_strict"]["cross_region"]["c_index_signed"] > 0.85
            and all(r["n_cities"] == 6 for r in comb["losro_strict"]["per_region"]),
            comb["losro_strict"],
        )

        # STRICT ZERO-LEAKAGE PROOF FOR LOCO CV (including preq_matrix + standardization!):
        # Mutate held-out city 0's tier label AND flip every strict pair touching city 0!
        # City 0's held-out LOCO score MUST remain 100% bit-identical (0.0 diff)!
        mut_po = json.loads(json.dumps(syn_po))
        mut_po["tiers"][0] = 0  # originally 2 (High Resilience) -> flipped to 0 (Fragile)
        mut_po["strict_pairs"] = [
            ([b, a] if (a == 0 or b == 0) else [a, b]) for a, b in syn_po["strict_pairs"]
        ]
        po_mut = _record(
            all_responses,
            "po.zero_leakage_mutated",
            sess.score_partial_order_features(**mut_po, n_permutations=20, seed=20261202),
        )
        comb_mut = {b["model_name"]: b for b in po_mut["family_benchmarks"]}["combined_grammar_full"]
        sc_orig_0 = comb["loco_strict"]["held_out_city_scores"][0]
        sc_mut_0 = comb_mut["loco_strict"]["held_out_city_scores"][0]
        assert_(
            "po.zero_leakage_loco: mutating held-out city 0 tier & pairs changes its LOCO score by exact 0.0",
            abs(sc_orig_0 - sc_mut_0) == 0.0,
            f"orig={sc_orig_0} vs mut={sc_mut_0}",
        )

        # EXACT 5-FAMILY COALITION SHAPLEY ATTRIBUTION AXIOM (2^5 = 32 coalitions)
        sh = po_res["shapley_attribution"]
        phi_sum = sum(sh["shapley_values"])
        diff_eff = abs(phi_sum - (sh["v_full"] - sh["v_empty"]))
        assert_(
            "po.shapley_efficiency: 32 coalitions exact and sum(phi_f) == C(All) - C(empty) to < 1e-10",
            len(sh["family_names"]) == 5
            and len(sh["shapley_values"]) == 5
            and len(sh["coalition_values_32"]) == 32
            and abs(sh["v_empty"] - 0.5) < 1e-15
            and sh["v_full"] > 0.90
            and diff_eff < 1e-10
            and sh["efficiency_residual"] < 1e-10,
            {
                "v_empty": sh["v_empty"],
                "v_full": sh["v_full"],
                "phi_sum": phi_sum,
                "diff_eff": diff_eff,
                "res": sh["efficiency_residual"],
            },
        )

        # Secondary 3-tier classification (LOCO & 5-Fold)
        tc = po_res["tier_classification"]
        cm_loco_sum = sum(sum(r) for r in tc["loco_cv"]["confusion_matrix"])
        cm_kf_sum = sum(sum(r) for r in tc["kfold_cv"]["confusion_matrix"])
        assert_(
            "po.tier_classification: LOCO & 5-fold macro-F1, Brier score & confusion matrix valid",
            cm_loco_sum == 18
            and cm_kf_sum == 18
            and tc["loco_cv"]["macro_f1"] > 0.70
            and tc["kfold_cv"]["macro_f1"] > 0.65
            and 0.0 <= tc["loco_cv"]["brier_score"] <= 2.0
            and 0.0 <= tc["kfold_cv"]["brier_score"] <= 2.0,
            tc,
        )

        # ====================================================================
        # 5. Operations 4 & 5: Causal Rule Ablation & Procedural City Synthesis
        # ====================================================================
        samp_base = _record(
            all_responses,
            "sample.resilient.base",
            sess.sample_resilient_city(resilient_g, seed=42, target_nodes=40, include_graph=True),
        )
        samp_abl = _record(
            all_responses,
            "sample.resilient.ablated",
            sess.sample_resilient_city(
                resilient_g,
                seed=42,
                target_nodes=40,
                ablate_positive_ricci_bridges=True,
                include_graph=False,
            ),
        )
        samp_const = _record(
            all_responses,
            "sample.resilient.constructive",
            sess.sample_resilient_city(
                resilient_g,
                seed=42,
                target_nodes=40,
                bridge_boost=2.5,
                dendritic_penalty=2.5,
                lifeline_boost=2.0,
                inject_constructive_rules=True,
                include_graph=False,
            ),
        )
        assert_(
            "sample.validity: procedural synthesis builds valid typed graphs and ablation removes bridges",
            samp_base["ok"] is True
            and samp_base["metrics"]["node_count"] >= 20
            and len(samp_base["graph"]["nodes"]) == samp_base["metrics"]["node_count"]
            and samp_abl["metrics"]["edge_count"] < samp_base["metrics"]["edge_count"],
            {"base": samp_base["metrics"], "abl": samp_abl["metrics"]},
        )
        assert_(
            "sample.determinism: repeated sample_resilient_city with identical seed is bit-identical",
            samp_base == sess.sample_resilient_city(resilient_g, seed=42, target_nodes=40, include_graph=True),
            "mismatch",
        )
        assert_(
            "sample.constructive_tilt: constructive tilt lifts resilience over bridge-ablated sample",
            samp_const["metrics"]["schneider_r_targeted"] > samp_abl["metrics"]["schneider_r_targeted"] + 0.05
            and samp_const["metrics"]["percolation_pc"] < samp_abl["metrics"]["percolation_pc"] - 0.10,
            {"const": samp_const["metrics"], "abl": samp_abl["metrics"]},
        )

        # Causal bridge ablation on resilient city grammar: baseline degrades across all 5 metrics under ablation,
        # and constructive > baseline > ablated strictly on random-attack Schneider R and percolation p_c
        abl_res = _record(
            all_responses,
            "ablation.resilient",
            sess.run_causal_rule_ablation(resilient_g, seed=101, n_samples=12, target_nodes=36),
        )
        assert_(
            "ablation.resilient_degradation: bridge ablation degrades all 5 metrics & constructive beats baseline on R_rand & p_c",
            abl_res["ok"] is True
            and abl_res["constructive_boost"]["schneider_r_random_mean"]
            > abl_res["baseline"]["schneider_r_random_mean"]
            > abl_res["bridge_ablated"]["schneider_r_random_mean"]
            and abl_res["constructive_boost"]["percolation_pc_mean"]
            < abl_res["baseline"]["percolation_pc_mean"]
            < abl_res["bridge_ablated"]["percolation_pc_mean"]
            and abl_res["baseline"]["schneider_r_targeted_mean"]
            > abl_res["bridge_ablated"]["schneider_r_targeted_mean"] + 0.15
            and abl_res["constructive_boost"]["schneider_r_targeted_mean"]
            > abl_res["bridge_ablated"]["schneider_r_targeted_mean"] + 0.15
            and abl_res["baseline"]["gmcc_survival_mean"]
            > abl_res["bridge_ablated"]["gmcc_survival_mean"] + 0.10
            and abl_res["baseline"]["lifeline_reach_mean"]
            > abl_res["bridge_ablated"]["lifeline_reach_mean"] + 0.10,
            {
                "r_targ": (
                    abl_res["constructive_boost"]["schneider_r_targeted_mean"],
                    abl_res["baseline"]["schneider_r_targeted_mean"],
                    abl_res["bridge_ablated"]["schneider_r_targeted_mean"],
                ),
                "r_rand": (
                    abl_res["constructive_boost"]["schneider_r_random_mean"],
                    abl_res["baseline"]["schneider_r_random_mean"],
                    abl_res["bridge_ablated"]["schneider_r_random_mean"],
                ),
                "pc": (
                    abl_res["constructive_boost"]["percolation_pc_mean"],
                    abl_res["baseline"]["percolation_pc_mean"],
                    abl_res["bridge_ablated"]["percolation_pc_mean"],
                ),
            },
        )
        assert_(
            "ablation.resilient_pvals: paired Wilcoxon & sign-flip permutation p-values significant",
            abl_res["constructive_vs_ablated"]["schneider_r_targeted"]["wilcoxon_p"] < 0.05
            and abl_res["constructive_vs_ablated"]["schneider_r_targeted"]["sign_flip_perm_p"] < 0.05
            and abl_res["baseline_vs_ablated"]["schneider_r_targeted"]["wilcoxon_p"] < 0.05,
            abl_res["constructive_vs_ablated"],
        )

        # Constructive uplift on transitional city grammar: strict constructive > baseline > ablated
        abl_trans = _record(
            all_responses,
            "ablation.transitional",
            sess.run_causal_rule_ablation(
                trans_g, seed=151, n_samples=12, target_nodes=36, inject_constructive_rules=True
            ),
        )
        assert_(
            "ablation.transitional_monotonicity: strict constructive > baseline > bridge-ablated on Schneider R & p_c",
            abl_trans["ok"] is True
            and abl_trans["constructive_boost"]["schneider_r_targeted_mean"]
            > abl_trans["baseline"]["schneider_r_targeted_mean"]
            > abl_trans["bridge_ablated"]["schneider_r_targeted_mean"]
            and abl_trans["constructive_boost"]["percolation_pc_mean"]
            < abl_trans["baseline"]["percolation_pc_mean"]
            < abl_trans["bridge_ablated"]["percolation_pc_mean"]
            and abl_trans["constructive_boost"]["gmcc_survival_mean"]
            > abl_trans["baseline"]["gmcc_survival_mean"]
            > abl_trans["bridge_ablated"]["gmcc_survival_mean"],
            {
                "r": (
                    abl_trans["constructive_boost"]["schneider_r_targeted_mean"],
                    abl_trans["baseline"]["schneider_r_targeted_mean"],
                    abl_trans["bridge_ablated"]["schneider_r_targeted_mean"],
                ),
                "pc": (
                    abl_trans["constructive_boost"]["percolation_pc_mean"],
                    abl_trans["baseline"]["percolation_pc_mean"],
                    abl_trans["bridge_ablated"]["percolation_pc_mean"],
                ),
            },
        )

        # Constructive uplift on dendritic fragile city grammar while preserving authentic L1 types!
        abl_frag = _record(
            all_responses,
            "ablation.fragile",
            sess.run_causal_rule_ablation(
                fragile_g, seed=202, n_samples=12, target_nodes=40, inject_constructive_rules=True
            ),
        )
        assert_(
            "ablation.fragile_constructive_lift: constructive design lifts fragile city resilience & preserves L1 mix",
            abl_frag["ok"] is True
            and abl_frag["constructive_boost"]["schneider_r_targeted_mean"]
            > abl_frag["baseline"]["schneider_r_targeted_mean"] + 0.02
            and abl_frag["constructive_boost"]["percolation_pc_mean"]
            < abl_frag["baseline"]["percolation_pc_mean"] - 0.02
            and abl_frag["constructive_vs_baseline"]["schneider_r_targeted"]["wilcoxon_p"] < 0.05
            and abl_frag["constructive_vs_baseline"]["schneider_r_targeted"]["sign_flip_perm_p"] < 0.05
            and abl_frag["l1_type_tv_distance_constructive_vs_baseline"] < 0.25,
            {
                "r_lift": abl_frag["constructive_vs_baseline"]["schneider_r_targeted"],
                "pc_drop": abl_frag["constructive_vs_baseline"]["percolation_pc"],
                "l1_tv": abl_frag["l1_type_tv_distance_constructive_vs_baseline"],
            },
        )

    # ========================================================================
    # 6. Compiler Warning Audit (0 warnings) & Standalone OpenMP CLI Parity
    # ========================================================================
    exact_inc_dirs = [
        ROOT / "api" / "cpp",
        ROOT / "foundations" / "calx" / "numerics" / "random" / "include",
        ROOT / "foundations" / "klimax" / "cycles" / "include",
        ROOT / "foundations" / "physis" / "computational_geometry" / "include",
        ROOT / "foundations" / "syntaxis" / "graphs" / "include",
        ROOT / "foundations" / "syntaxis" / "shape" / "include",
        ROOT / "foundations" / "syntaxis" / "typed_hrg" / "include",
    ]
    inc_flags = [f"-I{wsl_path(d)}" for d in exact_inc_dirs]
    main_src = wsl_path(ROOT / "api" / "cpp" / "engines" / "urban-graph-grammar" / "main.cpp")
    cli_src = wsl_path(ROOT / "api" / "cpp" / "engines" / "urban-graph-grammar" / "urban_hrg_cli.cpp")

    r_main = subprocess.run(
        ["wsl", "--exec", "g++", "-std=c++20", "-O2", "-Wall", "-Wextra", "-fsyntax-only", *inc_flags, main_src],
        capture_output=True,
        text=True,
        timeout=300,
    )
    assert_(
        "compiler.main: zero errors and zero warnings under g++ -std=c++20 -O2 -Wall -Wextra",
        r_main.returncode == 0 and r_main.stderr.strip() == "",
        r_main.stderr[:600],
    )

    ledger_path = (
        ROOT
        / "knowlege-dissimulation-space"
        / "01-inquiries"
        / "2026-12-generative-graph-grammar-resilient-cities"
        / "derived"
        / "city_resilience_partial_order_ledger.json"
    )
    assert_("curated_data: real 40-city partial-order ledger exists", ledger_path.exists(), str(ledger_path))

    with tempfile.TemporaryDirectory(prefix="urban_hrg_cli_verify_") as td:
        tmp = Path(td)
        cli_bin = tmp / "urban_hrg_cli"
        graphs_dir = tmp / "graphs"
        graphs_dir.mkdir(parents=True, exist_ok=True)

        # Compile standalone OpenMP CLI with -O3 -fopenmp -DNDEBUG -Wall -Wextra
        r_cli = subprocess.run(
            [
                "wsl",
                "--exec",
                "g++",
                "-std=c++20",
                "-O3",
                "-fopenmp",
                "-DNDEBUG",
                "-Wall",
                "-Wextra",
                *inc_flags,
                cli_src,
                "-o",
                wsl_path(cli_bin),
            ],
            capture_output=True,
            text=True,
            timeout=300,
        )
        assert_(
            "compiler.openmp_cli: zero errors and zero warnings under g++ -std=c++20 -O3 -fopenmp -Wall -Wextra",
            r_cli.returncode == 0 and r_cli.stderr.strip() == "" and cli_bin.exists(),
            r_cli.stderr[:600],
        )

        # 6-city fixture matching 6 REAL cities in city_resilience_partial_order_ledger.json:
        # 2 High Resilience (zurich, tokyo), 2 Transitional (barcelona, bangkok), 2 Fragile (dhaka, freetown)
        fixture_cities = {
            "zurich": _make_meshed_resilient_city("zurich", rows=6, cols=6, seed_shift=0),
            "tokyo": _make_meshed_resilient_city("tokyo", rows=6, cols=6, seed_shift=3),
            "barcelona": _make_transitional_city("barcelona", seed_shift=1),
            "bangkok": _make_transitional_city("bangkok", seed_shift=4),
            "dhaka": _make_dendritic_fragile_city("dhaka", trunk_len=11, branch_len=3, seed_shift=2),
            "freetown": _make_dendritic_fragile_city("freetown", trunk_len=12, branch_len=3, seed_shift=5),
        }
        for cid, gobj in fixture_cities.items():
            (graphs_dir / f"{cid}_hetero_graph.json").write_text(
                json.dumps(gobj), encoding="utf-8"
            )

        out_1t = tmp / "out_1t.json"
        out_4t = tmp / "out_4t.json"
        out_refused = tmp / "out_refused.json"

        def run_cli(threads: int, out_file: Path, purpose: str = "PreventiveUrbanDesign") -> subprocess.CompletedProcess:
            return subprocess.run(
                [
                    "wsl",
                    "--exec",
                    "env",
                    f"OMP_NUM_THREADS={threads}",
                    wsl_path(cli_bin),
                    "--graphs-dir",
                    wsl_path(graphs_dir),
                    "--ledger",
                    wsl_path(ledger_path),
                    "--out",
                    wsl_path(out_file),
                    "--seed",
                    "20261202",
                    "--ablation-samples",
                    "6",
                    "--permutations",
                    "100",
                    "--mc-trials",
                    "8",
                    "--ablation-max-per-tier",
                    "1",
                    "--purpose",
                    purpose,
                ],
                capture_output=True,
                text=True,
                timeout=300,
            )

        rc1 = run_cli(1, out_1t)
        assert_(
            "cli.run_1t: OMP_NUM_THREADS=1 succeeds on 6-city fixture + real 40-city ledger",
            rc1.returncode == 0 and out_1t.exists(),
            rc1.stderr[-600:],
        )
        rc4 = run_cli(4, out_4t)
        assert_(
            "cli.run_4t: OMP_NUM_THREADS=4 succeeds on 6-city fixture + real 40-city ledger",
            rc4.returncode == 0 and out_4t.exists(),
            rc4.stderr[-600:],
        )

        sha_1t = _sha256_file(out_1t)
        sha_4t = _sha256_file(out_4t)
        assert_(
            "cli.openmp_bit_exact: OMP_NUM_THREADS=1 and OMP_NUM_THREADS=4 produce bit-identical SHA-256",
            sha_1t == sha_4t,
            f"sha_1t={sha_1t} vs sha_4t={sha_4t}",
        )

        cli_data = _record(all_responses, "cli.fixture_6city", json.loads(out_1t.read_text(encoding="utf-8")))
        assert_(
            "cli.schema: 6 matched cities, 100% lossless L1/L2/L3, 6x6 prequential matrix, Shapley & 3-tier ablation",
            cli_data["ok"] is True
            and cli_data["corpus_summary"]["matched_cities"] == 6
            and cli_data["corpus_summary"]["all_levels_lossless_cities"] == 6
            and cli_data["corpus_summary"]["strict_pairs"] > 0
            and len(cli_data["prequential_transfer"]["matrix_bits_per_node"]) == 6
            and cli_data["partial_order_evaluation"]["shapley_attribution"]["efficiency_residual"] < 1e-10
            and len(cli_data["cohort_causal_ablation"]) == 3,
            cli_data.get("corpus_summary"),
        )
        pq = cli_data["prequential_transfer"]
        assert_(
            "cli.prequential_diagonal: self-codelength <= off-diagonal mean transfer for all 6 cities",
            all(
                pq["self_codelength"][i] <= pq["mean_off_diag_codelength"][i] + 1e-9
                for i in range(6)
            ),
            {"self": pq["self_codelength"], "off": pq["mean_off_diag_codelength"]},
        )
        assert_(
            "cli.holonomy_and_tiers: all 6 cities have exact Hodge orthogonality and all 3 tiers ablated",
            all(c["holonomy"]["layer_hodge_orthogonality_residual"] < 1e-10 for c in cli_data["cities"])
            and {a["tier_name"] for a in cli_data["cohort_causal_ablation"]}
            == {"High Resilience", "Transitional", "Structurally Fragile"},
            [a.get("tier_name") for a in cli_data["cohort_causal_ablation"]],
        )

        # CLI Section 3.6 immediate refusal check
        rc_ref = run_cli(1, out_refused, purpose="ExclusionaryZoning")
        ref_data = _record(
            all_responses, "cli.refused_exclusionary", json.loads(out_refused.read_text(encoding="utf-8"))
        )
        assert_(
            "cli.firewall_refusal: --purpose ExclusionaryZoning refused immediately under Section 3.6",
            rc_ref.returncode == 0
            and ref_data["ok"] is False
            and ref_data["admitted"] is False
            and ref_data["firewall_verdict"] == "RejectedProhibitedUse"
            and ref_data["cities"] == [],
            ref_data,
        )

    # ========================================================================
    # 7. Zero-NaN / Zero-Inf Recursive Audit & Zero-Em-Dash Pure ASCII Audit
    # ========================================================================
    non_finite_labels = [lbl for lbl, payload in all_responses if not _all_finite_json(payload)]
    assert_(
        f"json.finite_audit: 100% zero NaN/Inf across all {len(all_responses)} JSON payloads",
        len(non_finite_labels) == 0,
        non_finite_labels,
    )

    style_targets = [
        ROOT / "api" / "cpp" / "science" / "urban_graph_grammar.hpp",
        ROOT / "api" / "cpp" / "engines" / "urban-graph-grammar" / "main.cpp",
        ROOT / "api" / "cpp" / "engines" / "urban-graph-grammar" / "urban_hrg_cli.cpp",
        ROOT / "api" / "python" / "science" / "urban_graph_grammar.py",
        ROOT / "api" / "tests" / "check_urban_graph_grammar.py",
        ROOT / "development" / "decisions" / "0202-typed-heterogeneous-hrg-urban-resilience.md",
    ]
    triple_hyphen = "-" * 3
    em_hits = [
        str(p.relative_to(ROOT))
        for p in style_targets
        if p.exists() and ("\u2014" in p.read_text(encoding="utf-8") or triple_hyphen in p.read_text(encoding="utf-8"))
    ]
    non_ascii_hits = [
        str(p.relative_to(ROOT))
        for p in style_targets
        if p.exists() and any(ord(ch) > 127 for ch in p.read_text(encoding="utf-8"))
    ]
    assert_(
        "style.zero_em_dashes_and_ascii: zero em dashes, zero triple-hyphens, pure 7-bit ASCII across ADR 0202 files",
        len(em_hits) == 0 and len(non_ascii_hits) == 0,
        {"em_hits": em_hits, "non_ascii_hits": non_ascii_hits},
    )

    print(
        json.dumps(
            {
                "kind": "summary",
                "passed": PASSED,
                "failed": FAILED,
                "total": PASSED + FAILED,
                "failures": FAILURES,
            },
            ensure_ascii=False,
        ),
        flush=True,
    )
    return 0 if FAILED == 0 else 1


if __name__ == "__main__":
    raise SystemExit(run_all())
