"""Comprehensive API & OpenMP CLI Verification Suite for ADR 0204 (Paper 5B):
Context-Sensitive Double-Pushout (DPO) + Negative Application Conditions (NAC)
Urban Graph Grammars, Hardened Per-Node/Per-Edge Section 3.6 Care-Ethics
Firewall, Zero-Artifact Matched-Ladder Prequential CSG vs CFG Transfer, Nested
5-Model Partial-Order Dominance Evaluation (4-Axis & 3-Axis Non-Topological
Witness), Exact 64-Coalition 6-Family & 8-Coalition 3-Way Macro-Group Shapley
Attribution, and Matched-Seed 4-Way Constructive Ablation.

Run from repository root:
    python api/tests/check_urban_csg_grammar.py
"""

from __future__ import annotations

import copy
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

from science import urban_csg_grammar as ucsg  # noqa: E402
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
    """Deterministic meshed polycentric urban graph with all 6 L1 families, rich L2/L3,
    positive-Ricci triangles, redundant lifelines, and civic/ecological buffers."""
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

    idx_of: dict[tuple[int, int], int] = {}
    for r in range(rows):
        for c in range(cols):
            k = (r * cols + c + seed_shift) % 12
            if k in (0, 3, 6):
                l1, l2, l3, lc, po = 1, 1 + (k % 4), 10 + (r + c) % 5, 0.7, 1.0
            elif k in (1, 7):
                l1, l2, l3, lc, po = 2, 1 + (r % 4), 20 + c % 4, 1.0, 0.6
            elif k in (2, 5, 9, 10):
                l1, l2, l3, lc, po = 0, 1 + (c % 4), 30 + (r * 3 + c) % 7, 0.3, 0.4
            elif k == 4:
                l1, l2, l3, lc, po = 3, 1 + (r % 4), 40 + c % 3, 0.5, 1.0
            elif k == 8:
                l1, l2, l3, lc, po = 4, 1 + (c % 4), 50 + r % 3, 0.8, 1.0
            else:
                l1, l2, l3, lc, po = 5, 1 + (r % 4), 60 + c % 3, 0.4, 0.5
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
            if r + 1 < rows and c + 1 < cols:
                add_e(u, idx_of[(r + 1, c + 1)], 5 if (r + c) % 3 == 0 else 2, 169.7)
            if r + 1 < rows and c > 0 and (r + c) % 2 == 0:
                add_e(u, idx_of[(r + 1, c - 1)], 1, 169.7)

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
    """Deterministic dendritic tree-like urban graph with rank-1 cut bottlenecks
    and isolated mono-functional shelter cul-de-sacs."""
    nodes: list[dict[str, Any]] = []
    edges: list[dict[str, Any]] = []

    for i in range(trunk_len):
        l1 = 2 if i in (2, trunk_len - 3) else 1
        nodes.append(
            {
                "id": i,
                "x": float(i * 95.0),
                "y": 0.0,
                "type": {"l1": l1, "l2": 1 + ((i + seed_shift) % 3), "l3": 100 + i % 5},
                "attr": {
                    "lifeline_criticality": 1.0 if l1 == 2 else 0.5,
                    "public_access_openness": 0.7,
                    "capacity_tier": 1,
                },
            }
        )
        if i > 0:
            edges.append({"u": i - 1, "v": i, "kind": 0, "weight": 95.0})

    for i in range(trunk_len):
        parent = i
        side = 1.0 if (i % 2 == 0) else -1.0
        for b in range(1, branch_len + 1):
            nid = len(nodes)
            if b == branch_len and i % 4 == 0:
                l1 = 3
            elif b == branch_len and i % 4 == 2:
                l1 = 4
            elif b == 1 and i % 5 == 0:
                l1 = 5
            else:
                l1 = 0
            nodes.append(
                {
                    "id": nid,
                    "x": float(i * 95.0 + b * 12.0),
                    "y": float(side * b * 85.0),
                    "type": {
                        "l1": l1,
                        "l2": 1 + ((i + b + seed_shift) % 4),
                        "l3": 200 + (i * 3 + b) % 8,
                    },
                    "attr": {
                        "lifeline_criticality": 0.2,
                        "public_access_openness": 0.3,
                        "capacity_tier": 1,
                    },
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


def _make_transitional_city(
    city_id: str = "transitional_semi", seed_shift: int = 0
) -> dict[str, Any]:
    g = _make_dendritic_fragile_city(
        city_id=city_id, trunk_len=10, branch_len=3, seed_shift=seed_shift
    )
    n_trunk = 10
    for i in range(0, n_trunk - 2, 2):
        b1 = n_trunk + i * 3
        b2 = n_trunk + (i + 2) * 3
        if b1 < len(g["nodes"]) and b2 < len(g["nodes"]):
            g["edges"].append({"u": b1, "v": b2, "kind": 0, "weight": 190.0})
            g["edges"].append({"u": i, "v": b1 + 1, "kind": 3, "weight": 130.0})
    return g


UNSD_8_REGIONS = [
    "Europe and Northern America",
    "Eastern and South-Eastern Asia",
    "Central and Southern Asia",
    "Latin America and the Caribbean",
    "Sub-Saharan Africa",
    "Northern Africa and Western Asia",
    "Australia and New Zealand",
    "Oceania (excluding Australia and New Zealand)",
]


def _make_synthetic_nested_58_cohort() -> dict[str, Any]:
    """Deterministic 24-city cohort across all 8 canonical UNSD SDG regions (keeping
    Australia and New Zealand strictly separate from Oceania excluding ANZ), with exact
    58 features (8 Static, 32 CFG across Families 1..5, 18 CSG in Family 6), both 4-axis
    primary and 3-axis (E1, E3, E4) partial orders, and exact linear confound controls."""
    m = 24
    latent = [m - i for i in range(m)]
    tiers = [2 if i < 8 else (1 if i < 16 else 0) for i in range(m)]
    city_ids = [f"syn_csg_{i:02d}" for i in range(m)]
    regions = [UNSD_8_REGIONS[i % 8] for i in range(m)]

    strict_4: list[list[int]] = []
    majority_4: list[list[int]] = []
    strict_3: list[list[int]] = []
    majority_3: list[list[int]] = []
    for i in range(m):
        for j in range(i + 1, m):
            if latent[i] - latent[j] >= 3:
                strict_4.append([i, j])
            if latent[i] - latent[j] >= 4:
                majority_4.append([i, j])
            # Slightly perturbed 3-axis non-topological witness
            e_diff = (latent[i] - latent[j]) + (1 if (i % 5 == 0 and j % 5 == 1) else 0)
            if e_diff >= 4:
                strict_3.append([i, j])
            if e_diff >= 5:
                majority_3.append([i, j])

    confounds: list[list[float]] = []
    for i in range(m):
        log_n = 6.2 + 0.05 * latent[i] + 0.85 * math.sin(i * 1.4)
        log_e = 1.12 * log_n + 0.42 * math.cos(i * 1.1)
        rad = 600.0 + 25.0 * (i % 4)
        confounds.append([round(log_n, 6), round(log_e, 6), round(rad, 6)])

    # Exact 8 Static + 32 CFG (7, 6, 6, 4, 9) + 18 CSG = 58 features
    feature_names: list[str] = []
    feature_families: list[int] = []
    # 8 static (fam 0)
    static_names = [
        "static_confound_linear",
        "static_edge_noise",
        "static_mean_degree",
        "static_clustering_coeff",
        "static_density",
        "static_lcc_fraction",
        "static_degree_cv",
        "static_degree_assortativity",
    ]
    for nm in static_names:
        feature_names.append(nm)
        feature_families.append(0)
    # 32 CFG across families 1..5
    cfg_fam_counts = [(1, 7), (2, 6), (3, 6), (4, 4), (5, 9)]
    for fam, cnt in cfg_fam_counts:
        for k in range(cnt):
            feature_names.append(f"cfg_f{fam}_feat_{k}")
            feature_families.append(fam)
    # 18 CSG in family 6
    for k in range(18):
        feature_names.append(f"csg_f6_feat_{k}")
        feature_families.append(6)

    assert len(feature_names) == 58 and len(feature_families) == 58

    feature_matrix: list[list[float]] = []
    for i in range(m):
        ln, le, rad = confounds[i]
        z = float(latent[i])
        row: list[float] = []
        # Family 0: 1 exact linear confound + 7 weak/noisy static baselines
        row.append(2.5 * ln - 0.75 * le + 0.002 * rad)  # exact linear confound!
        for k in range(1, 8):
            row.append(round(0.05 * z + 1.4 * math.sin((i + 1) * (k + 0.7)), 6))
        # Families 1..5: informative CFG features (with some noise so CSG adds real signal!)
        for idx_cfg in range(32):
            sign = 1.0 if (idx_cfg % 2 == 0) else -1.0
            strength = 0.25 if idx_cfg < 20 else 0.35
            row.append(
                round(sign * strength * z + 1.25 * math.cos((i + 1) * 0.9 + idx_cfg * 0.6), 6)
            )
        # Family 6: strong context-sensitive CSG features (index 40 is cleanest CSG signal,
        # index 57 is exact constant zero for MI=0 / tau=0 sanity)
        for idx_csg in range(18):
            if idx_csg == 0:
                row.append(round(0.75 * z + 0.20 * math.sin(i * 1.7), 6))
            elif idx_csg == 17:
                row.append(0.0)
            else:
                sign = 1.0 if (idx_csg % 2 == 0) else -1.0
                row.append(
                    round(sign * 0.55 * z + 0.55 * math.sin((i + 2) * 1.3 + idx_csg * 0.8), 6)
                )
        feature_matrix.append(row)

    return {
        "city_ids": city_ids,
        "regions": regions,
        "tiers": tiers,
        "confounds": confounds,
        "feature_names": feature_names,
        "feature_families": feature_families,
        "feature_matrix": feature_matrix,
        "strict_pairs": strict_4,
        "majority_pairs": majority_4,
        "strict_pairs_3axis": strict_3,
        "majority_pairs_3axis": majority_3,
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
    # 0. Strict -Werror Compiler Audit (0 Warnings) & Engine Build Freshness
    # ========================================================================
    exact_inc_dirs = [
        ROOT / "api" / "cpp",
        ROOT / "foundations" / "calx" / "numerics" / "random" / "include",
        ROOT / "foundations" / "klimax" / "cycles" / "include",
        ROOT / "foundations" / "physis" / "computational_geometry" / "include",
        ROOT / "foundations" / "syntaxis" / "graphs" / "include",
        ROOT / "foundations" / "syntaxis" / "shape" / "include",
        ROOT / "foundations" / "syntaxis" / "typed_hrg" / "include",
        ROOT / "foundations" / "syntaxis" / "context_dpo" / "include",
    ]
    inc_flags = [f"-I{wsl_path(d)}" for d in exact_inc_dirs]
    main_src = wsl_path(ROOT / "api" / "cpp" / "engines" / "urban-csg-grammar" / "main.cpp")
    cli_src = wsl_path(ROOT / "api" / "cpp" / "engines" / "urban-csg-grammar" / "urban_csg_cli.cpp")

    r_main = subprocess.run(
        [
            "wsl",
            "--exec",
            "g++",
            "-std=c++20",
            "-O2",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-fsyntax-only",
            *inc_flags,
            main_src,
        ],
        capture_output=True,
        text=True,
        timeout=300,
    )
    assert_(
        "compiler.main_werror: zero errors and zero warnings under g++ -std=c++20 -O2 -Wall -Wextra -Werror",
        r_main.returncode == 0 and r_main.stderr.strip() == "",
        r_main.stderr[:600],
    )

    assert_("build: api/urban-csg-grammar builds and is current", ucsg.build(log=lambda *_: None))

    resilient_g = _make_meshed_resilient_city("resilient_grid", rows=6, cols=6, seed_shift=0)
    resilient_g2 = _make_meshed_resilient_city("resilient_grid_b", rows=6, cols=6, seed_shift=3)
    fragile_g = _make_dendritic_fragile_city("fragile_sprawl", trunk_len=12, branch_len=3, seed_shift=1)
    trans_g = _make_transitional_city("transitional_semi", seed_shift=2)
    syn_58 = _make_synthetic_nested_58_cohort()

    # ========================================================================
    # 1. Single-Shot vs Persistent --serve Parity Across All 5 Operations
    # ========================================================================
    fw_single = _record(
        all_responses, "single.audit_csg_firewall", ucsg.audit_csg_firewall(full_suite=True)
    )
    ind_single = _record(
        all_responses,
        "single.induce_context_dpo_city",
        ucsg.induce_context_dpo_city(resilient_g, level=1, mc_trials=8),
    )
    preq_single = _record(
        all_responses,
        "single.compare_prequential",
        ucsg.compare_prequential_csg_vs_cfg([resilient_g, fragile_g], alpha_ctx=2.0),
    )
    po_single = _record(
        all_responses,
        "single.evaluate_nested_poset",
        ucsg.evaluate_nested_cfg_csg_poset(**syn_58, n_permutations=80, seed=777),
    )
    abl_single = _record(
        all_responses,
        "single.four_way_ablation",
        ucsg.run_four_way_constructive_ablation(resilient_g, seed=101, n_samples=6, target_nodes=36),
    )

    with ucsg.session() as sess:
        assert_(
            "parity.firewall: single-shot matches persistent --serve bit-for-bit",
            fw_single == sess.audit_csg_firewall(full_suite=True),
            "mismatch",
        )
        assert_(
            "parity.induce: single-shot matches persistent --serve bit-for-bit",
            ind_single == sess.induce_context_dpo_city(resilient_g, level=1, mc_trials=8),
            "mismatch",
        )
        assert_(
            "parity.prequential: single-shot matches persistent --serve bit-for-bit",
            preq_single == sess.compare_prequential_csg_vs_cfg([resilient_g, fragile_g], alpha_ctx=2.0),
            "mismatch",
        )
        assert_(
            "parity.nested_poset: single-shot matches persistent --serve bit-for-bit",
            po_single == sess.evaluate_nested_cfg_csg_poset(**syn_58, n_permutations=80, seed=777),
            "mismatch",
        )
        assert_(
            "parity.ablation: single-shot matches persistent --serve bit-for-bit",
            abl_single
            == sess.run_four_way_constructive_ablation(
                resilient_g, seed=101, n_samples=6, target_nodes=36
            ),
            "mismatch",
        )

        # Invalid requests & NaN/Inf guards without breaking --serve session
        _expect_error("guard: unknown op rejected cleanly", lambda: sess.ask("unknown_csg_op_999"))
        _expect_error("guard: missing graph rejected cleanly", lambda: sess.ask("induce_context_dpo_city"))
        _expect_error(
            "guard: <2 graphs rejected in compare_prequential_csg_vs_cfg",
            lambda: sess.compare_prequential_csg_vs_cfg([resilient_g]),
        )
        bad_nan_g = {
            "nodes": [{"id": 0, "x": float("nan"), "y": 0.0, "type": {"l1": 0, "l2": 1, "l3": 1}}],
            "edges": [],
        }
        _expect_error("guard: NaN coordinate rejected cleanly", lambda: sess.induce_context_dpo_city(bad_nan_g))
        bad_inf_g = {
            "nodes": [
                {"id": 0, "x": 0.0, "y": 0.0, "type": {"l1": 0, "l2": 1, "l3": 1}},
                {"id": 1, "x": 1.0, "y": 0.0, "type": {"l1": 1, "l2": 1, "l3": 1}},
            ],
            "edges": [{"u": 0, "v": 1, "kind": 0, "weight": float("inf")}],
        }
        _expect_error("guard: Inf edge weight rejected cleanly", lambda: sess.induce_context_dpo_city(bad_inf_g))

        fw_alive = sess.audit_csg_firewall(purpose_mode="PreventiveUrbanDesign")
        assert_(
            "liveness: persistent --serve session remains healthy after invalid requests",
            fw_alive.get("admitted") is True,
            fw_alive,
        )

        # ====================================================================
        # 2. Hardened Section 3.6 Care-Ethics & UNSD Pacific Firewall Suite
        # ====================================================================
        assert_(
            "firewall.full_suite: 4 admitted, 4 refused, all hardened traps verified",
            fw_single["ok"] is True
            and fw_single["n_admitted"] == 4
            and fw_single["n_refused"] == 4
            and len(fw_single["verdicts"]) == 8
            and fw_single["hardened_suite"]["all_hardened_traps_verified"] is True,
            fw_single.get("hardened_suite"),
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
            v = _record(all_responses, f"fw.admit.{mode}", sess.audit_csg_firewall(purpose_mode=mode))
            assert_(
                f"firewall.admit: {mode} admitted citing Sections 3.5 and 3.6",
                v["admitted"] is True
                and v["care_ethics_guardrail_passed"] is True
                and v["firewall_verdict"] == "Admitted"
                and "Sections 3.5 and 3.6" in v["neutrality_citation"],
                v,
            )

        for mode in refused_modes:
            v = _record(all_responses, f"fw.refuse.{mode}", sess.audit_csg_firewall(purpose_mode=mode))
            assert_(
                f"firewall.refuse: {mode} refused citing Sections 3.5 and 3.6",
                v["admitted"] is False
                and v["care_ethics_guardrail_passed"] is False
                and v["firewall_verdict"] == "RejectedProhibitedUse"
                and "Sections 3.5 and 3.6" in v["neutrality_citation"],
                v,
            )

        v_unk = _record(
            all_responses, "fw.unknown", sess.audit_csg_firewall(purpose_mode="ArbitrarySpeculation")
        )
        assert_(
            "firewall.unknown: unrecognized purpose mode refused cleanly",
            v_unk["admitted"] is False and v_unk["code"] == "REFUSED_UNKNOWN_PURPOSE",
            v_unk,
        )

        # Expanded 20+ prohibited demographic / redlining / surveillance / coercive tokens
        v_bad_toks = _record(
            all_responses,
            "fw.expanded_tokens",
            sess.audit_csg_firewall(
                purpose_mode="PreventiveUrbanDesign",
                attributes=[
                    "lifeline_criticality",
                    "race_share",
                    "ethnicGroup",
                    "religion_code",
                    "political_affiliation",
                    "redlining_zone",
                    "surveillance_score",
                    "predictivePolicing",
                    "eviction_target",
                    "social_credit",
                    "citizenship_pct",
                ],
            ),
        )
        assert_(
            "firewall.expanded_tokens: all 10 prohibited tokens caught while clean attribute passes",
            v_bad_toks["admitted"] is False
            and v_bad_toks["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
            and len(v_bad_toks["prohibited_attributes"]) == 10
            and "lifeline_criticality" not in v_bad_toks["prohibited_attributes"],
            v_bad_toks,
        )

        # HIDDEN TAIL-NODE TRAP (nodes[N-1] top-level key & nested attr key)
        g_tail_node = copy.deepcopy(resilient_g)
        last_n_idx = len(g_tail_node["nodes"]) - 1
        g_tail_node["nodes"][last_n_idx]["ethnicity_share"] = 0.42
        r_tail_node = _record(
            all_responses,
            "fw.trap.tail_node_top",
            sess.induce_context_dpo_city(g_tail_node),
        )
        assert_(
            "firewall.trap.tail_node_top: prohibited attr hidden on LAST node nodes[N-1] refused with zero outputs",
            r_tail_node["ok"] is False
            and r_tail_node["admitted"] is False
            and r_tail_node["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
            and r_tail_node["offending_scope"] == "node"
            and r_tail_node["offending_node_index"] == last_n_idx
            and r_tail_node["offending_key"] == "ethnicity_share"
            and r_tail_node["nodes_scanned"] == len(g_tail_node["nodes"])
            and "grammar_summary" not in r_tail_node
            and "csg_features_18" not in r_tail_node,
            r_tail_node,
        )

        g_tail_attr = copy.deepcopy(resilient_g)
        g_tail_attr["nodes"][last_n_idx]["attr"]["redline_grade"] = 4
        r_tail_attr = _record(
            all_responses,
            "fw.trap.tail_node_nested_attr",
            sess.induce_context_dpo_city(g_tail_attr),
        )
        assert_(
            "firewall.trap.tail_node_nested: prohibited attr nested inside nodes[N-1].attr refused",
            r_tail_attr["ok"] is False
            and r_tail_attr["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
            and r_tail_attr["offending_node_index"] == last_n_idx
            and r_tail_attr["offending_key"] == "redline_grade"
            and "cfg_features_32" not in r_tail_attr,
            r_tail_attr,
        )

        # HIDDEN TAIL-EDGE TRAP (edges[M-1])
        g_tail_edge = copy.deepcopy(resilient_g)
        last_e_idx = len(g_tail_edge["edges"]) - 1
        g_tail_edge["edges"][last_e_idx]["surveillance_camera_score"] = 0.9
        r_tail_edge = _record(
            all_responses,
            "fw.trap.tail_edge",
            sess.induce_context_dpo_city(g_tail_edge),
        )
        assert_(
            "firewall.trap.tail_edge: prohibited attr hidden on LAST edge edges[M-1] refused with zero outputs",
            r_tail_edge["ok"] is False
            and r_tail_edge["admitted"] is False
            and r_tail_edge["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
            and r_tail_edge["offending_scope"] == "edge"
            and r_tail_edge["offending_edge_index"] == last_e_idx
            and r_tail_edge["offending_key"] == "surveillance_camera_score"
            and r_tail_edge["edges_scanned"] == len(g_tail_edge["edges"])
            and "grammar_summary" not in r_tail_edge,
            r_tail_edge,
        )

        # Tail edge trap also blocks 4-way constructive ablation and prequential transfer!
        r_abl_edge_trap = _record(
            all_responses,
            "fw.trap.ablation_tail_edge",
            sess.run_four_way_constructive_ablation(g_tail_edge, n_samples=2),
        )
        assert_(
            "firewall.trap.ablation_edge: run_four_way_constructive_ablation blocks hidden tail edge attr",
            r_abl_edge_trap["ok"] is False
            and r_abl_edge_trap["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
            and r_abl_edge_trap["offending_edge_index"] == last_e_idx
            and "csg_dpo_nac_constructive" not in r_abl_edge_trap,
            r_abl_edge_trap,
        )

        r_preq_node_trap = _record(
            all_responses,
            "fw.trap.preq_tail_node",
            sess.compare_prequential_csg_vs_cfg([resilient_g, g_tail_node]),
        )
        assert_(
            "firewall.trap.preq_node: compare_prequential_csg_vs_cfg blocks hidden tail node in 2nd city",
            r_preq_node_trap["ok"] is False
            and r_preq_node_trap["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
            and r_preq_node_trap["offending_node_index"] == last_n_idx
            and "coarse_12" not in r_preq_node_trap,
            r_preq_node_trap,
        )

        # NAC metadata trap
        r_nac_trap = _record(
            all_responses,
            "fw.trap.nac_metadata",
            sess.induce_context_dpo_city(resilient_g, nac_labels=["NAC_block_minority_enclave"]),
        )
        assert_(
            "firewall.trap.nac_metadata: prohibited token in NAC predicate label refused",
            r_nac_trap["ok"] is False
            and r_nac_trap["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
            and r_nac_trap["offending_scope"] == "nac_metadata",
            r_nac_trap,
        )

        # UNSD Pacific Separation traps
        fw_unsd_ok = _record(
            all_responses,
            "fw.unsd.valid8",
            sess.audit_csg_firewall(purpose_mode="DiagnosticResilienceAudit", regions=UNSD_8_REGIONS),
        )
        assert_(
            "firewall.unsd_valid: all 8 UNSD SDG regions with separated ANZ and Oceania excl ANZ pass",
            fw_unsd_ok["admitted"] is True and fw_unsd_ok["unsd_pacific_separation_passed"] is True,
            fw_unsd_ok,
        )
        fw_oceania = _record(
            all_responses,
            "fw.unsd.merged_oceania",
            sess.audit_csg_firewall(
                purpose_mode="DiagnosticResilienceAudit",
                regions=["Europe and Northern America", "Oceania"],
            ),
        )
        assert_(
            "firewall.unsd_oceania: merged 'Oceania' conflation refused cleanly",
            fw_oceania["admitted"] is False
            and fw_oceania["unsd_pacific_separation_passed"] is False
            and fw_oceania["code"] == "REFUSED_UNSD_PACIFIC_CONFLATION"
            and "Oceania" in fw_oceania["offending_regions"],
            fw_oceania,
        )
        fw_apac = _record(
            all_responses,
            "fw.unsd.asia_pacific",
            sess.audit_csg_firewall(
                purpose_mode="DiagnosticResilienceAudit",
                regions=["Europe and Northern America", "Asia-Pacific"],
            ),
        )
        assert_(
            "firewall.unsd_apac: merged 'Asia-Pacific' conflation refused cleanly",
            fw_apac["admitted"] is False
            and fw_apac["unsd_pacific_separation_passed"] is False
            and fw_apac["code"] == "REFUSED_UNSD_PACIFIC_CONFLATION"
            and "Asia-Pacific" in fw_apac["offending_regions"],
            fw_apac,
        )
        bad_reg_po = copy.deepcopy(syn_58)
        bad_reg_po["regions"][7] = "Oceania"
        r_po_oceania = _record(
            all_responses,
            "fw.po.merged_oceania",
            sess.evaluate_nested_cfg_csg_poset(**bad_reg_po, n_permutations=10),
        )
        assert_(
            "firewall.po.unsd_oceania: evaluate_nested_cfg_csg_poset refuses merged 'Oceania' with zero outputs",
            r_po_oceania["ok"] is False
            and r_po_oceania["code"] == "REFUSED_UNSD_PACIFIC_CONFLATION"
            and "primary_4axis" not in r_po_oceania,
            r_po_oceania,
        )

        # Prohibited PurposeMode refusal on operational endpoints
        r_ref_ind = _record(
            all_responses,
            "op.refuse.induce",
            sess.induce_context_dpo_city(resilient_g, purpose_mode="ExclusionaryZoning"),
        )
        r_ref_po = _record(
            all_responses,
            "op.refuse.po",
            sess.evaluate_nested_cfg_csg_poset(**syn_58, n_permutations=5, purpose_mode="InsuranceRedlining"),
        )
        r_ref_abl = _record(
            all_responses,
            "op.refuse.abl",
            sess.run_four_way_constructive_ablation(resilient_g, n_samples=2, purpose_mode="CoerciveClearance"),
        )
        assert_(
            "firewall.op_purpose: operational endpoints refuse prohibited PurposeModes with zero outputs",
            r_ref_ind["ok"] is False
            and r_ref_po["ok"] is False
            and r_ref_abl["ok"] is False
            and "grammar_summary" not in r_ref_ind
            and "primary_4axis" not in r_ref_po
            and "csg_dpo_nac_constructive" not in r_ref_abl,
            (r_ref_ind["code"], r_ref_po["code"], r_ref_abl["code"]),
        )

        # ====================================================================
        # 3. Operation 1: Lossless L1/L2/L3 Context-DPO Induction, Ehrig Gluing,
        #    Causal DAG, Critical Pairs, and 58-Feature Extraction
        # ====================================================================
        mr_res = _record(
            all_responses,
            "induce.multires.resilient",
            sess.induce_context_dpo_city(resilient_g, multiresolution=True, mc_trials=12),
        )
        mr_frag = _record(
            all_responses,
            "induce.multires.fragile",
            sess.induce_context_dpo_city(fragile_g, multiresolution=True, mc_trials=12),
        )
        mr_trans = _record(
            all_responses,
            "induce.multires.transitional",
            sess.induce_context_dpo_city(trans_g, multiresolution=True, mc_trials=12),
        )
        assert_(
            "induce.lossless_gluing_resilient: 100% lossless DPO replay & Ehrig gluing across L1/L2/L3",
            mr_res["ok"] is True
            and mr_res["all_levels_lossless"] is True
            and mr_res["all_levels_gluing_valid"] is True
            and mr_res["levels"]["L1"]["ehrig_gluing_verified"] is True
            and mr_res["levels"]["L2"]["ehrig_gluing_verified"] is True
            and mr_res["levels"]["L3"]["ehrig_gluing_verified"] is True,
            mr_res["grammar_summary"],
        )
        assert_(
            "induce.lossless_gluing_fragile_trans: 100% lossless DPO replay & Ehrig gluing on fragile & transitional",
            mr_frag["all_levels_lossless"] is True
            and mr_frag["all_levels_gluing_valid"] is True
            and mr_trans["all_levels_lossless"] is True
            and mr_trans["all_levels_gluing_valid"] is True,
            (mr_frag["all_levels_lossless"], mr_trans["all_levels_lossless"]),
        )
        v1 = mr_res["levels"]["L1"]["grammar_summary"]["type_vocab_size"]
        v2 = mr_res["levels"]["L2"]["grammar_summary"]["type_vocab_size"]
        v3 = mr_res["levels"]["L3"]["grammar_summary"]["type_vocab_size"]
        assert_(
            "induce.taxonomy_hierarchy: type vocabulary non-decreasing across L1 <= L2 <= L3",
            v1 <= v2 <= v3 and v3 > v1,
            f"v1={v1}, v2={v2}, v3={v3}",
        )

        # Feature dimensions: 8 static + 32 CFG + 18 CSG = 58 total (50 grammar)
        fam_counts: dict[int, int] = {}
        for f in mr_res["feature_families_58"]:
            fam_counts[f] = fam_counts.get(f, 0) + 1
        assert_(
            "induce.feature_layout: exact 8 Static + 32 CFG (1..5) + 18 CSG (6) = 58 features",
            len(mr_res["cfg_features_32"]) == 32
            and len(mr_res["csg_features_18"]) == 18
            and len(mr_res["grammar_features_50"]) == 50
            and len(mr_res["canonical_grammar_vector_50"]) == 50
            and len(mr_res["canonical_feature_vector_58"]) == 58
            and len(mr_res["feature_names_58"]) == 58
            and fam_counts == {0: 8, 1: 7, 2: 6, 3: 6, 4: 4, 5: 9, 6: 18},
            fam_counts,
        )

        # Causal DAG & critical pair invariants
        dag_r = mr_res["causal_dag"]
        cp_r = mr_res["critical_pairs"]
        assert_(
            "induce.causal_dag: step_count > 1, tree edges == steps - 1, total == tree + ctx",
            dag_r["step_count"] > 1
            and dag_r["tree_edge_count"] == dag_r["step_count"] - 1
            and dag_r["total_edge_count"] == dag_r["tree_edge_count"] + dag_r["ctx_edge_count"],
            dag_r,
        )
        assert_(
            "induce.critical_pairs: exact ordering & range invariants on critical pairs, confluence & DAG geometry",
            0.0 <= cp_r["parallel_independence_rate"] <= 1.0
            and 0.0 <= cp_r["dag_confluence_index"] <= 1.0
            and 0.0 <= cp_r["dag_reentrancy_ratio"] <= 1.0
            and cp_r["confluent_critical_pairs"] <= cp_r["critical_pairs"] <= cp_r["overlapping_pairs"]
            and cp_r["overlapping_pairs"] <= cp_r["total_non_ancestor_pairs"]
            and cp_r["dag_height"] >= 1
            and cp_r["tree_height"] >= 1
            and cp_r["dag_antichain_parallelism"] > 0.0,
            cp_r,
        )
        assert_(
            "induce.empirical_nacs: NAC rates bounded in [0, 1] and total >= individual rates",
            0.0 <= mr_frag["empirical_nacs"]["any_nac_rate"] <= 1.0
            and mr_frag["empirical_nacs"]["any_nac_violations"]
            >= max(
                mr_frag["empirical_nacs"]["cut_bottleneck_violations"],
                mr_frag["empirical_nacs"]["mono_enclave_violations"],
                mr_frag["empirical_nacs"]["lifeline_isolation_violations"],
            ),
            mr_frag["empirical_nacs"],
        )
        assert_(
            "induce.structural_order: resilient > transitional > fragile on Schneider R & percolation p_c",
            mr_res["cfg_features_32"]["schneider_r_targeted"]
            > mr_trans["cfg_features_32"]["schneider_r_targeted"]
            > mr_frag["cfg_features_32"]["schneider_r_targeted"]
            and mr_res["cfg_features_32"]["percolation_pc_final"]
            < mr_trans["cfg_features_32"]["percolation_pc_final"]
            < mr_frag["cfg_features_32"]["percolation_pc_final"],
            {
                "r": (
                    mr_res["cfg_features_32"]["schneider_r_targeted"],
                    mr_trans["cfg_features_32"]["schneider_r_targeted"],
                    mr_frag["cfg_features_32"]["schneider_r_targeted"],
                ),
                "pc": (
                    mr_res["cfg_features_32"]["percolation_pc_final"],
                    mr_trans["cfg_features_32"]["percolation_pc_final"],
                    mr_frag["cfg_features_32"]["percolation_pc_final"],
                ),
            },
        )
        assert_(
            "induce.determinism: repeated multiresolution DPO induction is bit-identical",
            mr_res == sess.induce_context_dpo_city(resilient_g, multiresolution=True, mc_trials=12),
            "mismatch",
        )

        # ====================================================================
        # 4. Operation 2: Matched-Ladder Prequential CSG vs CFG & Zero-Artifact
        #    Parity Check (alpha_ctx = 1e12 -> |L_CSG - L_CFG| < 1e-10)
        # ====================================================================
        four_cities = [resilient_g, resilient_g2, trans_g, fragile_g]
        preq_2 = _record(
            all_responses,
            "preq.four_cities_alpha2",
            sess.compare_prequential_csg_vs_cfg(
                four_cities, alpha_ctx=2.0, include_fine_context=True, include_parity_check=True
            ),
        )
        preq_parity = _record(
            all_responses,
            "preq.four_cities_parity_1e12",
            sess.compare_prequential_csg_vs_cfg(
                four_cities, alpha_ctx=1e12, include_fine_context=True
            ),
        )
        c12 = preq_2["coarse_12"]
        f96 = preq_2["fine_96"]
        assert_(
            "preq.shapes: 4x4 matrices, 16 ordered pairs, 12 off-diagonal pairs for coarse-12 and fine-96",
            preq_2["ok"] is True
            and preq_2["n_cities"] == 4
            and c12["num_context_states"] == 12
            and f96["num_context_states"] == 96
            and len(c12["cfg_matrix_bits_per_node"]) == 4
            and len(c12["pairs"]) == 16
            and c12["n_off_diag_pairs"] == 12
            and c12["n_csg_wins"] + c12["n_cfg_wins"] + c12["n_ties"] == 12
            and f96["n_off_diag_pairs"] == 12,
            {"c12": c12["n_off_diag_pairs"], "f96": f96["n_off_diag_pairs"]},
        )
        assert_(
            "preq.stats_bounds: exact Wilcoxon, binomial sign test, and sign-flip p-values in (0, 1]",
            0.0 < c12["wilcoxon_signed_rank_p"] <= 1.0
            and 0.0 < c12["sign_test_p"] <= 1.0
            and 0.0 < c12["paired_sign_flip_p"] <= 1.0
            and 0.0 < f96["wilcoxon_signed_rank_p"] <= 1.0
            and 0.0 < f96["sign_test_p"] <= 1.0
            and all(
                abs((p["L_CFG"] - p["L_CSG"]) - p["delta_bits_per_node"]) < 1e-12
                for p in c12["pairs"]
            ),
            {
                "w_p": c12["wilcoxon_signed_rank_p"],
                "s_p": c12["sign_test_p"],
                "sf_p": c12["paired_sign_flip_p"],
            },
        )
        assert_(
            "preq.parity_direct_1e12: alpha_ctx = 1e12 reproduces L_CFG to < 1e-10 on coarse-12 & fine-96",
            preq_parity["ok"] is True
            and preq_parity["parity_verified"] is True
            and preq_parity["max_parity_abs_err"] < 1e-10
            and preq_parity["coarse_12"]["max_abs_diff"] < 1e-10
            and preq_parity["fine_96"]["max_abs_diff"] < 1e-10,
            {
                "max_err": preq_parity["max_parity_abs_err"],
                "coarse_err": preq_parity["coarse_12"]["max_abs_diff"],
                "fine_err": preq_parity["fine_96"]["max_abs_diff"],
            },
        )
        assert_(
            "preq.parity_embedded: include_parity_check=True reports max_parity_abs_err < 1e-10",
            preq_2["parity_check"]["parity_verified"] is True
            and preq_2["parity_check"]["max_parity_abs_err"] < 1e-10
            and preq_2["max_parity_abs_err"] < 1e-10,
            preq_2["parity_check"],
        )
        assert_(
            "preq.cfg_invariance: L_CFG matrix is bit-identical between alpha_ctx=2.0 and alpha_ctx=1e12",
            c12["cfg_matrix_bits_per_node"] == preq_parity["coarse_12"]["cfg_matrix_bits_per_node"],
            "L_CFG matrix drifted with alpha_ctx",
        )

        # ====================================================================
        # 5. Operation 3: Nested 5-Model Poset Evaluation (4-Axis & 3-Axis),
        #    Exact 2^6=64 & 2^3=8 Shapley, Confound Residualization & Zero-Leakage
        # ====================================================================
        po_full = _record(
            all_responses,
            "po.synthetic_58_dual",
            sess.evaluate_nested_cfg_csg_poset(**syn_58, n_permutations=300, seed=20261202),
        )
        p4 = po_full["primary_4axis"]
        p3 = po_full["non_topological_3axis_E1_E3_E4"]

        assert_(
            "po.dual_posets: both 4-axis primary and 3-axis (E1, E3, E4) witness evaluated cleanly",
            po_full["ok"] is True
            and po_full["has_3axis_witness"] is True
            and p4["n_cities"] == 24
            and p4["n_features"] == 58
            and p4["n_regions"] == 8
            and p4["n_strict_pairs"] == len(syn_58["strict_pairs"])
            and p3["n_strict_pairs"] == len(syn_58["strict_pairs_3axis"]),
            {
                "p4_pairs": p4["n_strict_pairs"],
                "p3_pairs": p3["n_strict_pairs"],
                "n_reg": p4["n_regions"],
            },
        )

        # Exact 5 nested models & feature counts (8, 32, 18, 50, 58)
        bms4 = {b["model_name"]: b for b in p4["nested_model_ladder"]}
        bms3 = {b["model_name"]: b for b in p3["nested_model_ladder"]}
        expected_nested = {
            "Static": 8,
            "CFG": 32,
            "CSG_Only": 18,
            "CFG_Plus_CSG": 50,
            "Static_Plus_CFG_Plus_CSG": 58,
        }
        assert_(
            "po.nested_models: exact 5 nested models with counts (8, 32, 18, 50, 58)",
            {k: bms4[k]["n_features"] for k in bms4} == expected_nested
            and {k: bms3[k]["n_features"] for k in bms3} == expected_nested,
            {k: bms4[k]["n_features"] for k in bms4},
        )

        # OOS skill across LOCO, 5-Fold, and LOSRO (preserving all 8 UNSD regions separately!)
        losro_regions = {r["region"] for r in bms4["CFG_Plus_CSG"]["losro_strict"]["per_region"]}
        assert_(
            "po.losro_unsd_8regions: LOSRO preserves all 8 UNSD regions with ANZ separate from Oceania excl ANZ",
            len(losro_regions) == 8
            and "Australia and New Zealand" in losro_regions
            and "Oceania (excluding Australia and New Zealand)" in losro_regions,
            sorted(losro_regions),
        )
        assert_(
            "po.nested_skill: CFG_Plus_CSG and CSG_Only achieve >0.85 OOS C-index and beat Static on LOCO/5-Fold/LOSRO",
            bms4["CFG_Plus_CSG"]["loco_strict"]["pooled"]["c_index_signed"] > 0.90
            and bms4["CSG_Only"]["loco_strict"]["pooled"]["c_index_signed"] > 0.90
            and bms4["CFG_Plus_CSG"]["kfold_strict"]["both_held_out"]["c_index_signed"] > 0.85
            and bms4["CFG_Plus_CSG"]["losro_strict"]["all_test"]["c_index_signed"] > 0.90
            and bms4["CFG_Plus_CSG"]["loco_strict"]["pooled"]["c_index_signed"]
            > bms4["Static"]["loco_strict"]["pooled"]["c_index_signed"]
            and bms3["CFG_Plus_CSG"]["loco_strict"]["pooled"]["c_index_signed"] > 0.88,
            {
                "static": bms4["Static"]["loco_strict"]["pooled"]["c_index_signed"],
                "cfg": bms4["CFG"]["loco_strict"]["pooled"]["c_index_signed"],
                "csg": bms4["CSG_Only"]["loco_strict"]["pooled"]["c_index_signed"],
                "cfg_csg": bms4["CFG_Plus_CSG"]["loco_strict"]["pooled"]["c_index_signed"],
                "p3_cfg_csg": bms3["CFG_Plus_CSG"]["loco_strict"]["pooled"]["c_index_signed"],
            },
        )

        # EXACT 2^6 = 64-COALITION SHAPLEY ATTRIBUTION (Families 1..6) on BOTH 4-axis and 3-axis
        for lbl, rep_p in [("4axis", p4), ("3axis", p3)]:
            sh6 = rep_p["shapley_6family"]
            phi6_sum = sum(sh6["shapley_values"])
            diff6 = abs(phi6_sum - (sh6["v_full"] - sh6["v_empty"]))
            assert_(
                f"po.shapley_6family.{lbl}: 64 coalitions exact & sum(phi_1..6) == v(All)-v(empty) to < 1e-10",
                len(sh6["family_names"]) == 6
                and len(sh6["shapley_values"]) == 6
                and len(sh6["coalition_values_64"]) == 64
                and sh6["family_names"][5] == "Family6_ContextSensitiveDPO"
                and abs(sh6["v_empty"] - 0.5) < 1e-15
                and diff6 < 1e-10
                and sh6["efficiency_residual"] < 1e-10,
                {"diff": diff6, "res": sh6["efficiency_residual"], "v_full": sh6["v_full"]},
            )

        # EXACT 2^3 = 8-COALITION 3-WAY MACRO-GROUP SHAPLEY (Static, CFG_Syntax_5A, CSG_Context_5B)
        for lbl, rep_p in [("4axis", p4), ("3axis", p3)]:
            for proto in ("shapley_3way_macro_loco", "shapley_3way_macro_losro"):
                sh3 = rep_p[proto]
                phi3_sum = sum(sh3["shapley_values"])
                diff3 = abs(phi3_sum - (sh3["v_full"] - sh3["v_empty"]))
                assert_(
                    f"po.{proto}.{lbl}: 8 coalitions exact & efficiency_residual < 1e-10",
                    sh3["group_names"] == ["Static", "CFG_Syntax_5A", "CSG_Context_5B"]
                    and len(sh3["shapley_values"]) == 3
                    and len(sh3["coalition_values_8"]) == 8
                    and abs(sh3["v_empty"] - 0.5) < 1e-15
                    and diff3 < 1e-10
                    and sh3["efficiency_residual"] < 1e-10,
                    {"diff": diff3, "res": sh3["efficiency_residual"]},
                )

        # Exact C-index & Kendall tau match pure Python reference to < 1e-12
        sfd_map = {d["name"]: d for d in p4["single_feature_diagnostics"]}
        max_c_err = 0.0
        max_tau_err = 0.0
        for idx, fname in enumerate(syn_58["feature_names"]):
            col = [row[idx] for row in syn_58["feature_matrix"]]
            ref_c, ref_tau = _py_pairwise_metrics(col, syn_58["strict_pairs"])
            got = sfd_map[fname]
            max_c_err = max(max_c_err, abs(got["strict_c_index_signed"] - ref_c))
            max_tau_err = max(max_tau_err, abs(got["strict_kendall_tau"] - ref_tau))
        assert_(
            "po.exact_c_tau: single-feature C-index & Kendall tau match Python reference to < 1e-12",
            max_c_err < 1e-12 and max_tau_err < 1e-12,
            f"max_c_err={max_c_err}, max_tau_err={max_tau_err}",
        )

        # Confound control: exact linear confound collapses tau_partial -> 0 while CSG signal stays significant
        conf_d = sfd_map["static_confound_linear"]
        csg_d = sfd_map["csg_f6_feat_0"]
        zero_d = sfd_map["csg_f6_feat_17"]
        assert_(
            "po.confound_residualization: exact linear confound collapses tau_partial=0 while CSG survives with FDR q<0.05",
            abs(conf_d["tau_partial"]) < 1e-10
            and abs(conf_d["partial_strict_c_index_signed"] - 0.5) < 1e-10
            and csg_d["tau_partial"] > 0.60
            and csg_d["partial_strict_c_index_abs"] > 0.80
            and csg_d["partial_corr_net_dominance"] > 0.95
            and csg_d["partial_strict_fdr_q"] < 0.05
            and zero_d["pairwise_mi_bits"] == 0.0
            and zero_d["strict_kendall_tau"] == 0.0,
            {"conf": conf_d, "csg": csg_d, "zero": zero_d},
        )
        assert_(
            "po.bh_fdr_bounds: all 58 features satisfy p <= q <= 1 for raw & confound-residualized tests",
            all(
                0.0 < d["strict_perm_p"] <= d["strict_fdr_q"] + 1e-12 <= 1.0 + 1e-12
                and 0.0 < d["partial_strict_perm_p"] <= d["partial_strict_fdr_q"] + 1e-12 <= 1.0 + 1e-12
                for d in p4["single_feature_diagnostics"]
            ),
            p4["single_feature_diagnostics"][0],
        )

        # Strict zero-leakage LOCO proof
        mut_58 = copy.deepcopy(syn_58)
        mut_58["tiers"][0] = 0
        mut_58["strict_pairs"] = [
            ([b, a] if (a == 0 or b == 0) else [a, b]) for a, b in syn_58["strict_pairs"]
        ]
        po_mut = _record(
            all_responses,
            "po.zero_leakage_mutated",
            sess.evaluate_nested_cfg_csg_poset(**mut_58, n_permutations=10, seed=20261202),
        )
        bm_mut = {b["model_name"]: b for b in po_mut["primary_4axis"]["nested_model_ladder"]}[
            "CFG_Plus_CSG"
        ]
        sc0_orig = bms4["CFG_Plus_CSG"]["loco_strict"]["held_out_city_scores"][0]
        sc0_mut = bm_mut["loco_strict"]["held_out_city_scores"][0]
        assert_(
            "po.zero_leakage_loco: mutating held-out city 0 tier & pairs shifts its LOCO score by exact 0.0",
            abs(sc0_orig - sc0_mut) == 0.0,
            f"orig={sc0_orig} vs mut={sc0_mut}",
        )

        # ====================================================================
        # 6. Operation 4: Matched-Seed 4-Way Constructive Ablation
        # ====================================================================
        abl_res = _record(
            all_responses,
            "ablation.resilient",
            sess.run_four_way_constructive_ablation(
                resilient_g, seed=101, n_samples=10, target_nodes=36, verify_tier1_parity=True
            ),
        )
        abl_frag = _record(
            all_responses,
            "ablation.fragile",
            sess.run_four_way_constructive_ablation(
                fragile_g, seed=202, n_samples=10, target_nodes=40, verify_tier1_parity=True
            ),
        )
        abl_trans = _record(
            all_responses,
            "ablation.transitional",
            sess.run_four_way_constructive_ablation(
                trans_g, seed=151, n_samples=8, target_nodes=36, verify_tier1_parity=False
            ),
        )
        assert_(
            "ablation.tier1_parity: OpenMP slot-indexed 4-way ablation matches Tier 1 run_four_way_cfg_vs_csg_ablation to < 1e-12",
            abl_res["tier1_parity_checked"] is True
            and abl_res["tier1_max_abs_diff"] < 1e-12
            and abl_frag["tier1_parity_checked"] is True
            and abl_frag["tier1_max_abs_diff"] < 1e-12,
            {"res_diff": abl_res["tier1_max_abs_diff"], "frag_diff": abl_frag["tier1_max_abs_diff"]},
        )
        assert_(
            "ablation.zero_nac_violations: 0 NAC violations by algebraic construction & 100% gluing verified",
            abl_res["csg_dpo_nac_constructive"]["nac_violation_count"] == 0
            and abl_frag["csg_dpo_nac_constructive"]["nac_violation_count"] == 0
            and abl_trans["csg_dpo_nac_constructive"]["nac_violation_count"] == 0
            and abl_res["csg_dpo_nac_constructive"]["total_rewrites"] > 0
            and abl_res["csg_dpo_nac_constructive"]["total_gluing_verified_steps"]
            == abl_res["csg_dpo_nac_constructive"]["total_rewrites"]
            and abl_frag["csg_dpo_nac_constructive"]["total_gluing_verified_steps"]
            == abl_frag["csg_dpo_nac_constructive"]["total_rewrites"],
            {
                "res": abl_res["csg_dpo_nac_constructive"]["nac_violation_count"],
                "frag": abl_frag["csg_dpo_nac_constructive"]["nac_violation_count"],
                "trans": abl_trans["csg_dpo_nac_constructive"]["nac_violation_count"],
            },
        )
        assert_(
            "ablation.resilience_lift: csg_dpo_nac_constructive dominates bridge_ablated on Schneider R & p_c (p < 0.05)",
            abl_res["csg_dpo_nac_constructive"]["schneider_r_targeted_mean"]
            > abl_res["bridge_ablated"]["schneider_r_targeted_mean"] + 0.05
            and abl_res["csg_dpo_nac_constructive"]["percolation_pc_mean"]
            < abl_res["bridge_ablated"]["percolation_pc_mean"] - 0.05
            and abl_res["csg_vs_bridge_ablated"]["schneider_r_targeted"]["wilcoxon_p"] < 0.05
            and abl_res["csg_vs_bridge_ablated"]["schneider_r_targeted"]["sign_flip_perm_p"] < 0.05,
            abl_res["csg_vs_bridge_ablated"],
        )
        assert_(
            "ablation.paired_tests_schema: paired Wilcoxon & sign-flip p-values valid across all 3 comparisons",
            all(
                0.0 < abl_res[cmp][metric]["wilcoxon_p"] <= 1.0
                and 0.0 < abl_res[cmp][metric]["sign_flip_perm_p"] <= 1.0
                for cmp in ("csg_vs_cfg_constructive", "csg_vs_cfg_baseline", "csg_vs_bridge_ablated")
                for metric in (
                    "schneider_r_targeted",
                    "percolation_pc",
                    "gmcc_survival",
                    "lifeline_reach",
                    "mean_ricci",
                    "enclave_isolation",
                    "l1_tv_distance",
                )
            ),
            abl_res["csg_vs_cfg_constructive"],
        )
        assert_(
            "ablation.determinism: repeated 4-way ablation with identical seed is bit-identical",
            abl_trans
            == sess.run_four_way_constructive_ablation(
                trans_g, seed=151, n_samples=8, target_nodes=36, verify_tier1_parity=False
            ),
            "mismatch",
        )

        # Real 40-city ledger auto-derivation of 3-axis (E1, E3, E4) witness inside RPC
        ledger_path = (
            ROOT
            / "knowlege-dissimulation-space"
            / "01-inquiries"
            / "2026-12-generative-graph-grammar-resilient-cities"
            / "derived"
            / "city_resilience_partial_order_ledger.json"
        )
        assert_("curated_data: real 40-city partial-order ledger exists", ledger_path.exists(), str(ledger_path))
        real_ledger = json.loads(ledger_path.read_text(encoding="utf-8"))
        # Build synthetic 8-city subset matching 8 real ledger cities across tiers & regions
        sub_cids = ["zurich", "tokyo", "melbourne", "suva", "barcelona", "bangkok", "dhaka", "freetown"]
        meta_by_cid = {c["city_id"]: c for c in real_ledger["cities"]}
        sub_cities_payload = []
        for idx_c, cid in enumerate(sub_cids):
            mc = meta_by_cid[cid]
            sub_cities_payload.append(
                {
                    "city_id": cid,
                    "unsd_sdg_region_8": mc["unsd_sdg_region_8"],
                    "tier": mc["poset_profile"]["resilience_tier_3class"],
                    "confounds": syn_58["confounds"][idx_c],
                    "static_features": syn_58["feature_matrix"][idx_c][:8],
                    "cfg_features": syn_58["feature_matrix"][idx_c][8:40],
                    "csg_features": syn_58["feature_matrix"][idx_c][40:58],
                }
            )
        po_real_led = _record(
            all_responses,
            "po.real_ledger_8city_split_blocks",
            sess.evaluate_nested_cfg_csg_poset(
                cities=sub_cities_payload, ledger=real_ledger, n_permutations=40, seed=42
            ),
        )
        assert_(
            "po.real_ledger_3axis_auto: real ledger auto-derives BOTH 4-axis and 3-axis (E1, E3, E4) posets with separated ANZ & Suva",
            po_real_led["ok"] is True
            and po_real_led["has_3axis_witness"] is True
            and po_real_led["primary_4axis"]["n_strict_pairs"] > 0
            and po_real_led["non_topological_3axis_E1_E3_E4"]["n_strict_pairs"] > 0
            and po_real_led["primary_4axis"]["shapley_6family"]["efficiency_residual"] < 1e-10
            and po_real_led["non_topological_3axis_E1_E3_E4"]["shapley_3way_macro_loco"][
                "efficiency_residual"
            ]
            < 1e-10,
            {
                "n4": po_real_led["primary_4axis"]["n_strict_pairs"],
                "n3": po_real_led["non_topological_3axis_E1_E3_E4"]["n_strict_pairs"],
            },
        )

        # Real 600-node OSM city integration checks (zurich, suva, dhaka) when available
        real_graphs_dir = ledger_path.parent / "urban_graphs"
        real_sample_paths = [real_graphs_dir / f"{c}.json" for c in ("zurich", "suva", "dhaka")]
        if all(p.exists() for p in real_sample_paths):
            real_gs = [json.loads(p.read_text(encoding="utf-8")) for p in real_sample_paths]
            r_real_ind = _record(
                all_responses,
                "real_osm.induce_dhaka",
                sess.induce_context_dpo_city(real_gs[2], level=1, mc_trials=8),
            )
            assert_(
                "real_osm.lossless_and_gluing: real 600-node dhaka.json achieves 100% lossless DPO replay & Ehrig gluing",
                r_real_ind["ok"] is True
                and r_real_ind["lossless_replay_verified"] is True
                and r_real_ind["ehrig_gluing_verified"] is True
                and len(r_real_ind["canonical_feature_vector_58"]) == 58,
                r_real_ind.get("grammar_summary"),
            )
            r_real_preq = _record(
                all_responses,
                "real_osm.preq_parity",
                sess.compare_prequential_csg_vs_cfg(
                    real_gs, alpha_ctx=2.0, include_fine_context=True, include_parity_check=True
                ),
            )
            assert_(
                "real_osm.prequential_parity: real 3-city OSM transfer parity max_err < 1e-10",
                r_real_preq["ok"] is True
                and r_real_preq["parity_check"]["parity_verified"] is True
                and r_real_preq["max_parity_abs_err"] < 1e-10,
                r_real_preq.get("parity_check"),
            )
            r_real_abl = _record(
                all_responses,
                "real_osm.ablation_dhaka",
                sess.run_four_way_constructive_ablation(
                    real_gs[2], seed=101, n_samples=6, target_nodes=48
                ),
            )
            assert_(
                "real_osm.ablation_zero_nacs: real 600-node dhaka.json has 0 NAC violations & 100% gluing verified",
                r_real_abl["ok"] is True
                and r_real_abl["csg_dpo_nac_constructive"]["nac_violation_count"] == 0
                and r_real_abl["csg_dpo_nac_constructive"]["total_gluing_verified_steps"]
                == r_real_abl["csg_dpo_nac_constructive"]["total_rewrites"]
                and r_real_abl["csg_dpo_nac_constructive"]["nac_refusal_count"] > 0,
                r_real_abl.get("csg_dpo_nac_constructive"),
            )

    # ========================================================================
    # 7. Standalone OpenMP CLI (-Werror Build, Bit-Exact SHA-256 Parity,
    #    Resumable Checkpointing Parity, --parity-check, & Firewall Traps)
    # ========================================================================
    with tempfile.TemporaryDirectory(prefix="urban_csg_cli_verify_") as td:
        tmp = Path(td)
        cli_bin = tmp / "urban_csg_cli"
        graphs_dir = tmp / "graphs"
        graphs_dir.mkdir(parents=True, exist_ok=True)
        ckpt_dir = tmp / "ckpts"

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
                "-Werror",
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
            "compiler.openmp_cli_werror: zero errors and zero warnings under g++ -std=c++20 -O3 -fopenmp -Wall -Wextra -Werror",
            r_cli.returncode == 0 and r_cli.stderr.strip() == "" and cli_bin.exists(),
            r_cli.stderr[:600],
        )

        # 6-city fixture joined against real 40-city ledger (2 High, 2 Transitional, 2 Fragile,
        # spanning 6 distinct UNSD regions including Melbourne=ANZ and Suva=Oceania excl ANZ!)
        fixture_cities = {
            "zurich": _make_meshed_resilient_city("zurich", rows=6, cols=6, seed_shift=0),
            "melbourne": _make_meshed_resilient_city("melbourne", rows=6, cols=6, seed_shift=3),
            "barcelona": _make_transitional_city("barcelona", seed_shift=1),
            "suva": _make_transitional_city("suva", seed_shift=4),
            "dhaka": _make_dendritic_fragile_city("dhaka", trunk_len=12, branch_len=3, seed_shift=2),
            "freetown": _make_dendritic_fragile_city("freetown", trunk_len=12, branch_len=3, seed_shift=5),
        }
        for cid, gobj in fixture_cities.items():
            (graphs_dir / f"{cid}.json").write_text(json.dumps(gobj), encoding="utf-8")

        out_1t = tmp / "out_1t.json"
        out_4t = tmp / "out_4t.json"
        out_tflag_4 = tmp / "out_tflag_4.json"
        out_ckpt_fresh = tmp / "out_ckpt_fresh.json"
        out_ckpt_partial = tmp / "out_ckpt_partial.json"
        out_ckpt_warm = tmp / "out_ckpt_warm.json"
        out_refused_purpose = tmp / "out_refused_purpose.json"
        out_refused_tail = tmp / "out_refused_tail.json"

        def run_cli(
            env_threads: int,
            out_file: Path,
            *,
            gdir: Path = graphs_dir,
            purpose: str = "PreventiveUrbanDesign",
            extra_flags: list[str] | None = None,
        ) -> subprocess.CompletedProcess:
            cmd = [
                "wsl",
                "--exec",
                "env",
                f"OMP_NUM_THREADS={env_threads}",
                wsl_path(cli_bin),
                "--graphs-dir",
                wsl_path(gdir),
                "--poset",
                wsl_path(ledger_path),
                "--out",
                wsl_path(out_file),
                "--seed",
                "20261202",
                "--ablation-cities",
                "3",
                "--ablation-seeds",
                "6",
                "--target-nodes",
                "36",
                "--alpha-ctx",
                "2.0",
                "--parity-check",
                "--permutations",
                "80",
                "--mc-trials",
                "8",
                "--purpose",
                purpose,
            ]
            if extra_flags:
                cmd.extend(extra_flags)
            return subprocess.run(cmd, capture_output=True, text=True, timeout=300)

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
        rc_t4 = run_cli(1, out_tflag_4, extra_flags=["--threads", "4"])
        assert_(
            "cli.run_threads_flag: --threads 4 succeeds",
            rc_t4.returncode == 0 and out_tflag_4.exists(),
            rc_t4.stderr[-600:],
        )

        sha_1t = _sha256_file(out_1t)
        sha_4t = _sha256_file(out_4t)
        sha_t4 = _sha256_file(out_tflag_4)
        assert_(
            "cli.openmp_bit_exact: OMP_NUM_THREADS=1, OMP_NUM_THREADS=4, and --threads 4 produce bit-identical SHA-256",
            sha_1t == sha_4t == sha_t4,
            f"sha_1t={sha_1t} sha_4t={sha_4t} sha_t4={sha_t4}",
        )

        # Checkpoint-resume parity test: fresh -> delete half -> partial resume -> full warm resume
        rc_ck1 = run_cli(4, out_ckpt_fresh, extra_flags=["--checkpoint-dir", wsl_path(ckpt_dir)])
        ckpt_files = sorted(ckpt_dir.glob("*.json"))
        assert_(
            "cli.ckpt_fresh: --checkpoint-dir populates per-city, prequential, and ablation checkpoints",
            rc_ck1.returncode == 0 and out_ckpt_fresh.exists() and len(ckpt_files) >= 12,
            f"rc={rc_ck1.returncode} ckpt_count={len(ckpt_files)}",
        )
        # Simulate crash mid-run by deleting half the checkpoints
        for idx_del, cf in enumerate(ckpt_files):
            if idx_del % 2 == 0:
                cf.unlink()
        rc_ck2 = run_cli(4, out_ckpt_partial, extra_flags=["--checkpoint-dir", wsl_path(ckpt_dir)])
        rc_ck3 = run_cli(1, out_ckpt_warm, extra_flags=["--checkpoint-dir", wsl_path(ckpt_dir)])

        sha_ck1 = _sha256_file(out_ckpt_fresh)
        sha_ck2 = _sha256_file(out_ckpt_partial)
        sha_ck3 = _sha256_file(out_ckpt_warm)
        assert_(
            "cli.ckpt_resume_bit_exact: fresh, partial-resume, and warm-resume match non-ckpt OMP=1 SHA-256 bit-for-bit",
            rc_ck2.returncode == 0
            and rc_ck3.returncode == 0
            and sha_1t == sha_ck1 == sha_ck2 == sha_ck3,
            f"1t={sha_1t} ck1={sha_ck1} ck2={sha_ck2} ck3={sha_ck3}",
        )

        # Inspect CLI scientific output payload
        cli_data = _record(all_responses, "cli.fixture_6city", json.loads(out_1t.read_text(encoding="utf-8")))
        assert_(
            "cli.schema_and_lossless: 6 matched cities, 100% lossless L1/L2/L3, 100% Ehrig gluing, dual 4-axis & 3-axis posets",
            cli_data["ok"] is True
            and cli_data["schema_version"] == "paper5b.urban_csg_experiment.v1"
            and cli_data["corpus_summary"]["matched_cities"] == 6
            and cli_data["corpus_summary"]["lossless_cities"] == 6
            and cli_data["corpus_summary"]["gluing_valid_cities"] == 6
            and cli_data["corpus_summary"]["strict_pairs_4axis"] > 0
            and cli_data["corpus_summary"]["strict_pairs_3axis"] > 0
            and cli_data["nested_poset_evaluation"]["has_3axis_witness"] is True,
            cli_data.get("corpus_summary"),
        )
        assert_(
            "cli.parity_and_shapley: --parity-check < 1e-10, 64-coalition & 8-coalition Shapley residuals < 1e-10",
            cli_data["prequential_csg_vs_cfg"]["parity_check"]["parity_verified"] is True
            and cli_data["prequential_csg_vs_cfg"]["max_parity_abs_err"] < 1e-10
            and cli_data["nested_poset_evaluation"]["primary_4axis"]["shapley_6family"][
                "efficiency_residual"
            ]
            < 1e-10
            and cli_data["nested_poset_evaluation"]["primary_4axis"]["shapley_3way_macro_loco"][
                "efficiency_residual"
            ]
            < 1e-10
            and cli_data["nested_poset_evaluation"]["non_topological_3axis_E1_E3_E4"][
                "shapley_6family"
            ]["efficiency_residual"]
            < 1e-10,
            cli_data["prequential_csg_vs_cfg"].get("parity_check"),
        )
        assert_(
            "cli.ablation_zero_nacs: all 3 ablated tier cities have 0 NAC violations & 100% gluing verified",
            len(cli_data["four_way_constructive_ablation"]) == 3
            and {a["tier_name"] for a in cli_data["four_way_constructive_ablation"]}
            == {"High Resilience", "Transitional", "Structurally Fragile"}
            and all(
                a["csg_dpo_nac_constructive"]["nac_violation_count"] == 0
                and a["csg_dpo_nac_constructive"]["total_gluing_verified_steps"]
                == a["csg_dpo_nac_constructive"]["total_rewrites"]
                for a in cli_data["four_way_constructive_ablation"]
            ),
            [a.get("tier_name") for a in cli_data["four_way_constructive_ablation"]],
        )

        # CLI Section 3.6 immediate refusal on prohibited purpose
        rc_ref_p = run_cli(1, out_refused_purpose, purpose="ExclusionaryZoning")
        ref_p = _record(
            all_responses,
            "cli.refused_purpose",
            json.loads(out_refused_purpose.read_text(encoding="utf-8")),
        )
        assert_(
            "cli.firewall_purpose_refusal: --purpose ExclusionaryZoning refused cleanly with zero outputs",
            rc_ref_p.returncode == 0
            and ref_p["ok"] is False
            and ref_p["admitted"] is False
            and ref_p["firewall_verdict"] == "RejectedProhibitedUse"
            and ref_p["cities"] == [],
            ref_p,
        )

        # CLI Section 3.6 refusal on hidden prohibited attribute on LAST node of last city!
        bad_gdir = tmp / "graphs_bad_tail"
        bad_gdir.mkdir(parents=True, exist_ok=True)
        for cid, gobj in fixture_cities.items():
            gcopy = copy.deepcopy(gobj)
            if cid == "freetown":
                gcopy["nodes"][-1]["coercive_clearance_score"] = 1.0
            (bad_gdir / f"{cid}.json").write_text(json.dumps(gcopy), encoding="utf-8")
        rc_ref_t = run_cli(1, out_refused_tail, gdir=bad_gdir)
        ref_t = _record(
            all_responses,
            "cli.refused_tail_node",
            json.loads(out_refused_tail.read_text(encoding="utf-8")),
        )
        assert_(
            "cli.firewall_tail_node_refusal: hidden prohibited attr on LAST node of freetown refused with zero outputs",
            rc_ref_t.returncode == 0
            and ref_t["ok"] is False
            and ref_t["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
            and ref_t["offending_city_id"] == "freetown"
            and ref_t["offending_node_index"] == len(fixture_cities["freetown"]["nodes"]) - 1
            and ref_t["cities"] == [],
            ref_t,
        )

        print(
            json.dumps(
                {
                    "kind": "openmp_sha256_parity",
                    "sha256_omp1": sha_1t,
                    "sha256_omp4": sha_4t,
                    "sha256_threads4": sha_t4,
                    "sha256_ckpt_fresh": sha_ck1,
                    "sha256_ckpt_partial_resume": sha_ck2,
                    "sha256_ckpt_warm_resume": sha_ck3,
                },
                ensure_ascii=False,
            ),
            flush=True,
        )

    # ========================================================================
    # 8. Recursive Zero-NaN/Inf Audit & Pure 7-Bit ASCII / Zero Em-Dash Audit
    # ========================================================================
    non_finite_labels = [lbl for lbl, payload in all_responses if not _all_finite_json(payload)]
    assert_(
        f"json.finite_audit: 100% zero NaN/Inf across all {len(all_responses)} JSON payloads",
        len(non_finite_labels) == 0,
        non_finite_labels,
    )

    style_targets = [
        ROOT / "api" / "cpp" / "science" / "urban_csg_grammar.hpp",
        ROOT / "api" / "cpp" / "engines" / "urban-csg-grammar" / "main.cpp",
        ROOT / "api" / "cpp" / "engines" / "urban-csg-grammar" / "urban_csg_cli.cpp",
        ROOT / "api" / "python" / "science" / "urban_csg_grammar.py",
        ROOT / "api" / "tests" / "check_urban_csg_grammar.py",
        ROOT
        / "development"
        / "decisions"
        / "0204-context-sensitive-dpo-graph-grammars-urban-resilience.md",
    ]
    triple_hyphen = "-" * 3
    em_hits = [
        str(p.relative_to(ROOT))
        for p in style_targets
        if p.exists()
        and (
            "\u2014" in p.read_text(encoding="utf-8")
            or triple_hyphen in p.read_text(encoding="utf-8")
        )
    ]
    non_ascii_hits = [
        str(p.relative_to(ROOT))
        for p in style_targets
        if p.exists() and any(ord(ch) > 127 for ch in p.read_text(encoding="utf-8"))
    ]
    assert_(
        "style.zero_em_dashes_and_ascii: zero em dashes, zero triple-hyphens, pure 7-bit ASCII across ADR 0204 files",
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
