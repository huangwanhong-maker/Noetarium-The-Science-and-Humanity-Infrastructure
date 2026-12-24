#!/usr/bin/env python3
"""Wave 7 / Phase VIII End-to-End Verification Gate for Paper P19 (Capstone Rosetta Treatise).

Verifies all Wave 7 + Phase VIII (IX & X) acceptance controls:
  1. All 23 Wave 1--6 Python engines import cleanly and pass live contract probes.
  2. P19 Theorem 1 exact rational DP, strict pre-conversion scalar validation
     (rejecting `np.longdouble`, `Decimal`, `np.float32`, `np.float16`, `bool`,
     `NaN`, `Inf`, negative weights, empty rows, inverted intervals, and non-simplex
     weights; verifying `opposite_signs` on `1/2 - 2^-57` vs `1/2 - 2^-58` and tiny
     genuine rational `10^-330` display-underflow exact decision), renormalization
     soundness, and 16 random 2-level trees against 32,768 exact world assignments.
  3. Fixed-mixture vs. action-restricted & class-wide (all no-external mixtures)
     Common-World bounds, preserving all 6 exact fixed-mixture thresholds
     `(5945/8624, 5500/12909, 520/1179)` independent and `(275/1178, 5500/21943,
     2600/10619)` shared, plus action-restricted elimination of independent strict
     intervals for S1/S2 and exact class-wide worst-case bounds over pure vertices.
  4. Disjunctive support, exact 2,048-case 3-leaf hitting-set duality (rosetta +
     open_cic), empty-collection distinction (`None` vs `[]` vs `[[]]`), three-clock
     chronology (`t_eff`, `t_obs`, `recorded_at`), non-finite clock rejection,
     equal-timestamp tie invariance, proof-digest vs snapshot-identity separation,
     earliest-expiry vs disjunctive survival, and `Bridges.lean` `interface_gap`
     rejection vs `with_bridges` certification.
  5. Dynamic non-decoupled Phase VIII cross-domain integrity ledger across all 23
     works (33 companion JSONs, SHA-256 verified, AST zero-literal / zero-.get() audit,
     pre-rounding predicate enforcement) + ALL controlled mutations:
       - P18 30-leak + 35/70 vs 56/70 dynamic ledger/prose/flag/figure propagation;
       - P21 `mismatches=1` leakage flag flip + prose switch (no "Zero-leak") + Fig 1;
       - P14 `false_stop_rate_given_solvable=0.00004` pre-rounding flag flip +
         nonzero prose + Fig 1 label preservation (never rounded to `0.0%`);
       - P25 capped-status mutation agreement;
       - Missing-field `KeyError` rejection (zero silent fallback).
  6. Exact kernel-derived Phase VIII Lean 4.36.0 matrix (`1,060 = 1,059 thm + 1 def`,
     `110` zero-axiom + `950` standard-axiom, `45` modules, `OpenFormalismsSynthesis=20`)
     reconciled against `science.lean.KERNEL_AUDIT_REGISTRY` and `AuditAll.lean`.
  7. Bit-exact host determinism, disk sync, all 4 vector PDF figures, and optional live Lean check.
"""

from __future__ import annotations

import ast
from decimal import Decimal
from fractions import Fraction
import hashlib
import inspect
import itertools
import json
import math
import os
import pathlib
import random
import runpy
import subprocess
import sys
from typing import Any
from unittest.mock import patch

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import lean as lean_registry
from science import open_formalisms_rosetta as rosetta

BOOK_DIR = (
    ROOT
    / "knowlege-dissimulation-space"
    / "02-proposals-and-reports"
    / "book-evolving-science-through-open-self-evolving-languages"
)
RESULTS_JSON = BOOK_DIR / "results" / "p19_results.json"
LEGACY_JSON = BOOK_DIR / "experiments" / "p19_rosetta_results.json"
FIG_SCRIPT = BOOK_DIR / "experiments" / "generate_p19_figures.py"


def _assert_raises(exc_type: type[BaseException] | tuple[type[BaseException], ...], fn: Any, label: str) -> None:
    try:
        fn()
    except exc_type:
        return
    raise AssertionError(f"Expected {exc_type} for {label}, but no matching exception was raised")


def _assert_canonical_equal(a: Any, b: Any, float_tol: float = 1e-12, path: str = "$") -> None:
    """Recursively check exact structure/types/categoricals/digests and `<= float_tol` floats."""
    assert type(a) is type(b), f"Type mismatch at {path}: {type(a).__name__} != {type(b).__name__}"
    if isinstance(a, dict):
        assert list(a.keys()) == list(b.keys()), (
            f"Dict key/order mismatch at {path}: {set(a.keys()) ^ set(b.keys())}"
        )
        for k in a:
            _assert_canonical_equal(a[k], b[k], float_tol=float_tol, path=f"{path}.{k}")
    elif isinstance(a, list):
        assert len(a) == len(b), f"List length mismatch at {path}: {len(a)} != {len(b)}"
        for i, (x, y) in enumerate(zip(a, b)):
            _assert_canonical_equal(x, y, float_tol=float_tol, path=f"{path}[{i}]")
    elif isinstance(a, float):
        assert math.isfinite(a) and math.isfinite(b), f"Non-finite float at {path}: {a!r}, {b!r}"
        assert abs(a - b) <= float_tol, f"Float drift at {path}: {a} vs {b} (diff={abs(a - b)})"
    else:
        assert a == b, f"Exact value mismatch at {path}: {a!r} != {b!r}"


def check_1_all_23_engine_contracts() -> None:
    audit = rosetta.audit_all_wave1_to_6_engines()
    assert audit["total_engines"] == 23, f"Expected 23 engines, got {audit['total_engines']}"
    assert audit["passed_engines"] == 23 and audit["all_passed"], f"Engine failures: {audit}"
    print("[PASS] 1. All 23 Wave 1--6 Python engine live contract probes pass (23/23)")


def check_2_theorem1_scalar_validation_and_dp() -> None:
    def _det_tree(x: Any, y: Any) -> rosetta.RectNode:
        return rosetta.RectNode(
            ("A", "B"),
            (1, 0),
            (0, 1),
            (((1,),), ((1,),)),
            ((rosetta.RectLeaf(x, x),), (rosetta.RectLeaf(y, y),)),
            simplex_tol=0,
        )

    # --- Phase VIII / IX Strict Pre-Conversion Scalar Rejection ---
    # Must reject np.longdouble, Decimal, non-binary64 NumPy floats, bool, and strings BEFORE float() coercion!
    ld_x = np.longdouble(0.5) - np.ldexp(np.longdouble(1), -57)
    frac_x = Fraction(1, 2) - Fraction(1, 2**57)
    frac_y = Fraction(1, 2) - Fraction(1, 2**58)

    _assert_raises(TypeError, lambda: _det_tree(ld_x, frac_y), "np.longdouble rejected before conversion")
    _assert_raises(TypeError, lambda: rosetta.RectLeaf(Decimal("0.5"), Decimal("0.5")), "Decimal rejected")
    _assert_raises(TypeError, lambda: rosetta.RectLeaf(np.float32(0.5), np.float32(0.5)), "np.float32 rejected")
    _assert_raises(TypeError, lambda: rosetta.RectLeaf(np.float16(0.5), np.float16(0.5)), "np.float16 rejected")
    _assert_raises(TypeError, lambda: rosetta.RectLeaf(True, True), "bool rejected")
    _assert_raises(TypeError, lambda: rosetta.RectLeaf(np.bool_(True), np.bool_(True)), "np.bool_ rejected")
    _assert_raises(TypeError, lambda: rosetta.RectLeaf("0.5", "0.5"), "str rejected")

    # Exact opposite_signs control (ReleaseControls.lean): x - y = -1/2^58 (never flips to +1/2^58!)
    if np.finfo(np.longdouble).nmant > 55:
        assert Fraction(*ld_x.as_integer_ratio()) == frac_x
    res_xy = rosetta.solve_rectangular_common_world_dp(_det_tree(frac_x, frac_y))
    assert res_xy["common_world_L_exact"] == f"-1/{2**58}"
    assert res_xy["common_world_U_exact"] == f"-1/{2**58}"
    assert res_xy["witness_verified"] is True
    assert res_xy["strict_advantage_certified"] is False

    res_yx = rosetta.solve_rectangular_common_world_dp(_det_tree(frac_y, frac_x))
    assert res_yx["common_world_L_exact"] == f"1/{2**58}"
    assert res_yx["witness_verified"] is True
    assert res_yx["strict_advantage_certified"] is True

    # Tiny positive rational 10^-330: float display underflows to 0.0 while exact rational certifies strictly!
    tiny_330 = Fraction(1, 10**330)
    res_330 = rosetta.solve_rectangular_common_world_dp(_det_tree(tiny_330, Fraction(0)))
    assert res_330["common_world_L"] == 0.0
    assert res_330["float_display_underflowed_nonzero_L"] is True
    assert Fraction(res_330["common_world_L_exact"]) == tiny_330
    assert res_330["conservative_strict_margin_exact"] == "0"
    assert f"L_exact=1/{10**330} > margin_exact=0" == res_330["exact_decision_summary"]
    assert res_330["witness_verified"] is True
    assert res_330["strict_advantage_certified"] is True

    # --- R46 Mandatory Counterexamples & Renormalization Soundness ---
    _assert_raises(
        ValueError,
        lambda: rosetta.RectNode(
            ("only",), (1.0 + 5e-10,), (1.0,), (((1.0,),),), ((rosetta.RectLeaf(1.0, 1.0),),)
        ),
        "default simplex rejects 1 + 5e-10",
    )
    _assert_raises(
        ValueError,
        lambda: rosetta.RectNode(
            ("only",), (2.0,), (1.0,), (((1.0,),),), ((rosetta.RectLeaf(1.0, 1.0),),)
        ),
        "default simplex rejects weight 2",
    )

    for pi_w, tol in (
        (1.0 + 5e-10, 1e-9),
        (Fraction(1) + Fraction(5, 10**10), Fraction(5, 10**10)),
    ):
        node_renorm = rosetta.RectNode(
            ("only",),
            (pi_w,),
            (1.0,),
            (((1.0,),),),
            ((rosetta.RectLeaf(1.0, 1.0),),),
            simplex_tol=tol,
        )
        res_renorm = rosetta.solve_rectangular_common_world_dp(node_renorm)
        assert res_renorm["bounds_finite_and_ordered"] is True
        assert res_renorm["witness_verified"] is True
        assert res_renorm["max_trajectory_row_factors"] == 2
        assert res_renorm["conservative_strict_margin"] > res_renorm["common_world_L"]
        assert res_renorm["strict_advantage_certified"] is False

    # NaN, Inf, -Inf, negative weights, empty rows, inverted intervals raise ValueError
    _assert_raises(
        ValueError,
        lambda: rosetta.RectNode(
            ("only",), (float("nan"),), (1.0,), (((1.0,),),), ((rosetta.RectLeaf(1.0, 1.0),),)
        ),
        "NaN policy weight",
    )
    _assert_raises(
        ValueError,
        lambda: rosetta.RectNode(
            ("only",), (float("inf"),), (1.0,), (((1.0,),),), ((rosetta.RectLeaf(1.0, 1.0),),)
        ),
        "+Inf policy weight",
    )
    _assert_raises(
        ValueError,
        lambda: rosetta.RectNode(
            ("a", "b"), (-0.1, 1.1), (0.5, 0.5),
            (((1.0,),), ((1.0,),)),
            ((rosetta.RectLeaf(0.0, 1.0),), (rosetta.RectLeaf(0.0, 1.0),)),
        ),
        "negative policy weight",
    )
    _assert_raises(
        ValueError,
        lambda: rosetta.RectNode(
            ("only",), (1.0,), (1.0,), (((float("nan"),),),), ((rosetta.RectLeaf(1.0, 1.0),),)
        ),
        "NaN response row",
    )
    _assert_raises(
        ValueError,
        lambda: rosetta.RectNode(
            ("only",), (1.0,), (1.0,), ((),), ((rosetta.RectLeaf(1.0, 1.0),),)
        ),
        "empty vertex set",
    )
    _assert_raises(
        ValueError,
        lambda: rosetta.RectNode(
            ("only",), (1.0,), (1.0,), (((),),), ((rosetta.RectLeaf(1.0, 1.0),),)
        ),
        "empty probability row",
    )
    _assert_raises(ValueError, lambda: rosetta.RectLeaf(0.8, 0.2), "inverted RectLeaf lo > hi")
    _assert_raises(ValueError, lambda: rosetta.RectLeaf(float("nan"), 1.0), "NaN RectLeaf")
    _assert_raises(ValueError, lambda: rosetta.RectLeaf(0.0, float("inf")), "Inf RectLeaf")

    # 16 two-level random trees checked against independent exact enumeration (32,768 worlds)
    rng = random.Random(20261214)

    def _pair() -> tuple[Fraction, Fraction]:
        p = Fraction(rng.randrange(11), 10)
        return (p, Fraction(1) - p)

    def _create(inner: bool) -> Any:
        sets = tuple((_pair(), _pair()) for _ in range(2))
        return (
            _pair(),
            _pair(),
            sets,
            tuple(_create(False) if inner and i == 1 else tuple(sorted(_pair())) for i in range(4)),
        )

    def _to_tree(t: Any) -> rosetta.RectTree:
        if len(t) == 2:
            return rosetta.RectLeaf(float(t[0]), float(t[1]))
        pi, si, sets, ch = t
        return rosetta.RectNode(
            ("a", "b"),
            tuple(map(float, pi)),
            tuple(map(float, si)),
            tuple(tuple(tuple(map(float, row)) for row in rows) for rows in sets),
            tuple(tuple(_to_tree(x) for x in ch[j : j + 2]) for j in (0, 2)),
        )

    def _worlds(t: Any) -> list[tuple[Fraction, Fraction]]:
        if len(t) == 2:
            return [(v, v) for v in t]
        pi, si, sets, ch = t
        pairs = []
        for rows in itertools.product(*sets):
            coefs = [(pi[j] * rows[j][k], si[j] * rows[j][k]) for j in range(2) for k in range(2)]
            for vals in itertools.product(*(_worlds(x) for x in ch)):
                pairs.append(
                    tuple(sum(c[k] * v[k] for c, v in zip(coefs, vals)) for k in (0, 1))
                )
        return pairs

    for _ in range(16):
        t = _create(True)
        diffs = [a - b for a, b in _worlds(t)]
        assert len(diffs) == 2048
        dp_r = rosetta.solve_rectangular_common_world_dp(_to_tree(t))
        assert dp_r["witness_verified"] is True
        assert abs(dp_r["common_world_L"] - float(min(diffs))) < 1e-12
        assert abs(dp_r["common_world_U"] - float(max(diffs))) < 1e-12

    print(
        "[PASS] 2. Theorem 1 exact rational DP, strict scalar validation (longdouble/Decimal/bool/NaN), "
        "opposite_signs (-1/2^58), 10^-330 display underflow & 32,768-world audit verified"
    )


def check_3_fixed_mixture_vs_action_restricted_comparator() -> None:
    comp = rosetta.run_common_world_four_stage_comparator()
    assert comp["model_type"] == "illustrative_rectangular_comparator_model"
    assert comp["arithmetic_mode"] == "exact_rational_fraction"
    assert comp["is_empirical_measurement"] is False
    assert "Petrik" in comp["prior_art_scope_note"]
    assert "single_shot_posterior_error_below_half" in comp["single_shot_vs_dynamic_scope_note"]

    # 3-Protocol Lab
    lab = comp["three_protocol_lab"]
    ident = lab["identical_C"]
    assert ident["common_world_L_exact"] == "3/20" and ident["common_world_U_exact"] == "3/20"
    assert ident["separate_interval_L_exact"] == "-1/4" and ident["separate_interval_U_exact"] == "11/20"
    assert ident["witness_verified"] is True and ident["spurious_separate_reversal"] is True
    assert lab["unrestricted_followup"]["common_world_L_exact"] == "-1/20"
    assert lab["unrestricted_followup"]["common_world_U_exact"] == "7/20"
    for row in lab["theta_sweep"]:
        assert row["max_formula_err"] == 0.0
        assert row["strict_advantage"] is (row["theta_max"] < 0.5 - 1e-9)
    nr = lab["nonrectangular_countermodel"]
    assert nr["true_coupled_diff"] == 0.0 and nr["rectangular_relaxation_L"] == -1.0 and nr["rectangular_relaxation_U"] == 1.0

    # All 6 exact published fixed-mixture thresholds
    thr = comp["certified_dominance_thresholds"]
    assert thr["stage1_closed_binary"]["rectangular_common_world_rho_star_exact"] == "5945/8624"
    assert thr["stage2_static_multiaxis"]["rectangular_common_world_rho_star_exact"] == "5500/12909"
    assert thr["stage3_endogenous"]["rectangular_common_world_rho_star_exact"] == "520/1179"
    assert thr["stage1_closed_binary"]["coupled_single_world_rho_star_exact"] == "275/1178"
    assert thr["stage2_static_multiaxis"]["coupled_single_world_rho_star_exact"] == "5500/21943"
    assert thr["stage3_endogenous"]["coupled_single_world_rho_star_exact"] == "2600/10619"

    s050 = comp["summary_at_shift_050"]
    assert s050["stage1_closed_binary"]["stage4_minus_stage_common_L_exact"] == "-1121/80000"
    assert s050["stage1_closed_binary"]["stage4_minus_stage_coupled_single_world_L_exact"] == "157/3125"
    assert s050["stage2_static_multiaxis"]["stage4_minus_stage_common_L_exact"] == "1909/400000"
    assert s050["stage3_endogenous"]["stage4_minus_stage_common_L_exact"] == "139/80000"

    # Exact pre-clipping critical widening radii at rho = 1/2
    crit = comp["exact_critical_widening_radii_at_050"]
    assert abs(crit["stage3_endogenous"]["critical_radius_h_star"] - 0.002171875) < 1e-12
    assert abs(crit["stage2_static_multiaxis"]["critical_radius_h_star"] - 0.0047725) < 1e-12
    assert crit["stage1_closed_binary"]["critical_radius_h_star"] is None
    sens_003 = next(r for r in comp["sensitivity_at_shift_050"] if abs(r["widen_delta"] - 0.003) < 1e-9)
    assert sens_003["comparisons"]["stage3_endogenous"]["strict_advantage_certified"] is False

    # Phase VIII / X: Action-restricted comparators (exact agreement with comparison.txt)
    ar = comp["action_restricted_and_class_wide_comparison"]
    rc = ar["action_restricted_comparators"]
    assert rc["stage1_closed_binary"]["independent_rows"]["strict_interval_empty"] is True
    assert rc["stage1_closed_binary"]["independent_rows"]["half_shift_L_exact"] == "-7309/160000"
    assert rc["stage1_closed_binary"]["coupled_shared_row"]["rho_star_exact"] == "1325/5197"
    assert rc["stage1_closed_binary"]["coupled_shared_row"]["half_shift_L_exact"] == "2547/50000"

    assert rc["stage2_static_multiaxis"]["independent_rows"]["strict_interval_empty"] is True
    assert rc["stage2_static_multiaxis"]["independent_rows"]["half_shift_L_exact"] == "-385217/13600000"
    assert rc["stage2_static_multiaxis"]["coupled_shared_row"]["rho_star_exact"] == "16375/51583"
    assert rc["stage2_static_multiaxis"]["coupled_shared_row"]["half_shift_L_exact"] == "18833/850000"

    assert rc["stage3_endogenous"]["independent_rows"]["rho_star_exact"] == "38000/89467"
    assert rc["stage3_endogenous"]["independent_rows"]["half_shift_L_exact"] == "40401/15200000"
    assert rc["stage3_endogenous"]["coupled_shared_row"]["rho_star_exact"] == "2375/9799"
    assert rc["stage3_endogenous"]["coupled_shared_row"]["half_shift_L_exact"] == "15147/950000"

    # Class-wide all no-external mixtures (3 pure vertices e_0, e_1, e_2)
    cw = ar["class_wide_all_no_external_mixtures"]
    assert cw["independent_rows"]["uniform_strict_interval_empty"] is True
    assert [v["rho_star_exact"] for v in cw["independent_rows"]["pure_vertices"]] == [None, None, None]
    assert cw["independent_rows"]["worst_half_shift_L_exact"] == "-19707/160000"

    assert cw["coupled_shared_row"]["uniform_strict_interval_empty"] is True
    assert [v["rho_star_exact"] for v in cw["coupled_shared_row"]["pure_vertices"]] == ["1325/5197", "502/649", None]
    assert cw["coupled_shared_row"]["worst_half_shift_L_exact"] == "-809/40000"

    for row in comp["shift_frontier"]:
        for stg in rosetta.STAGE_NAMES:
            assert row["stages"][stg]["witness_verified"] is True

    print(
        "[PASS] 3. Fixed-mixture (6 exact thresholds) vs. action-restricted & class-wide "
        "Common-World comparator bounds verified"
    )


def check_4_disjunctive_support_hitting_set_chronology_and_bridges() -> None:
    audit = rosetta.run_p19_disjunctive_support_and_chronology_audit()

    # 1. Exhaustive 2,048-case 3-leaf hitting-set duality across BOTH engines
    exh = audit["exhaustive_3leaf_duality"]
    assert exh["total_family_failure_pairs"] == 2048
    assert exh["rosetta_engine_disagreements"] == 0
    assert exh["open_cic_engine_disagreements"] == 0
    assert exh["exact_2048_agreement"] is True

    # 2. Strict empty-collection distinction under all leaves withdrawn
    emp = audit["two_empty_collections_probe"]
    assert emp["none_default"]["valid"] is False and emp["none_default"]["surviving_families"] == 0
    assert emp["empty_family"]["valid"] is False and emp["empty_family"]["surviving_families"] == 0
    assert emp["empty_family"]["minimal_cuts"] == [[]]
    assert emp["family_with_empty_support"]["valid"] is True and emp["family_with_empty_support"]["surviving_families"] == 1
    assert emp["family_with_empty_support"]["minimal_cuts"] == []
    assert emp["single_leaf_p"]["valid"] is False and emp["single_leaf_p"]["surviving_families"] == 0

    # 3. Three-clock historical availability separation (recorded_at = 5, window [0, 9])
    tc = audit["three_clock_historical_availability"]
    assert tc["at_t2_t2"] == {
        "retrospective_valid": True,
        "historically_available": False,
        "available_and_valid": False,
    }
    assert tc["at_t2_t5"] == {
        "retrospective_valid": True,
        "historically_available": True,
        "available_and_valid": True,
    }

    # 4. Type-change non-monotonicity & insertion-order-invariant tie handling
    ties = audit["type_change_chronology_and_ties"]
    assert ties["verdicts_at_obs_0_1_2"] == [True, False, True]
    assert ties["equal_timestamp_without_seq_invariant"] is True
    assert ties["equal_timestamp_with_commit_seq_invariant"] is True

    # Also verify strict reject_conflicting_ties=True raises ValueError on unsequenced conflicting ties
    led_tie = rosetta.ThreeClockChronologyLedger()
    led_tie.record_type_change(rosetta.ThreeClockTypeChangeEvent("D", 1.0, "other", "x"))
    led_tie.record_type_change(rosetta.ThreeClockTypeChangeEvent("D", 1.0, "expected", "y"))
    cl_tie = rosetta.ThreeClockClaim(
        "c", "s", "v", True, [rosetta.ThreeClockLeafSpec("p", 0.0, 2.0)], dep_type_hashes={"D": "expected"}
    )
    _assert_raises(
        ValueError,
        lambda: led_tie.evaluate_claim(cl_tie, 1.0, 1.0, reject_conflicting_ties=True),
        "strict reject_conflicting_ties rejects unsequenced equal-timestamp conflict",
    )

    # 5. Snapshot identity separation, non-finite clock rejection, earliest expiry vs disjunctive survival
    snap = audit["snapshot_identity_and_clock_controls"]
    assert snap["same_proof_digest_under_support_variation"] is True
    assert snap["distinct_snapshot_identity_under_support_variation"] is True
    assert snap["opposite_validities_under_support_variation"] == [False, True]
    assert snap["nan_clock_rejected_before_comparison"] is True
    assert snap["staggered_earliest_leaf_expiry"] == 1.0
    assert snap["staggered_disjunctive_valid_at_1_5"] is True

    _assert_raises(
        ValueError,
        lambda: rosetta.ThreeClockLeafSpec("p", float("nan"), 1.0),
        "NaN leaf valid_from rejected",
    )
    _assert_raises(
        ValueError,
        lambda: rosetta.ThreeClockClaim("c", "s", "v", True, [], recorded_at=float("inf")),
        "Inf recorded_at rejected",
    )
    _assert_raises(
        TypeError,
        lambda: rosetta.ThreeClockClaim("c", "s", "v", True, [], recorded_at=Decimal("1.0")),
        "Decimal clock rejected",
    )

    # 6. Bridges.lean countermodel (`interface_gap`) rejected vs `with_bridges` certified + broken input binding rejected
    br = audit["bridges_lean_operational_audit"]
    gap = br["interface_gap_countermodel"]
    assert gap["internal_record_valid"] is True
    assert gap["external_checker_accepts"] is False
    assert gap["derivability_bridge_holds"] is False
    assert gap["coverage_bridge_holds"] is False
    assert gap["operational_currency_certified"] is False

    good = br["bridged_synthesis_record"]
    assert good["internal_record_valid"] is True
    assert good["derivability_bridge_holds"] is True
    assert good["input_binding_holds"] is True
    assert good["coverage_bridge_holds"] is True
    assert good["exact_two_way_duality_holds"] is True
    assert good["operational_currency_certified"] is True

    # Broken original input binding (bad_leaf_predicate ignores ledger withdrawal of '1') MUST fail input_binding_holds
    bad_bind_led = rosetta.ThreeClockChronologyLedger()
    bad_bind_led.record_withdrawal(rosetta.ThreeClockWithdrawalEvent("1", 0.0, 0.0))
    bad_bind_cl = rosetta.ThreeClockClaim(
        "0", True, "v1", True, [rosetta.ThreeClockLeafSpec("1", 0.0, 2.0)], recorded_at=0.0, support_families=[["1"]]
    )
    bad_bind_rec = rosetta.BridgedSynthesisRecord(
        claim=bad_bind_cl,
        cuts=(("1",),),
        bad_leaf_predicate=lambda _lid: False,
        t_eff=1.0,
        t_obs=1.0,
    )
    bad_bind_res = rosetta.verify_bridged_synthesis_record(bad_bind_rec, bad_bind_led, lambda stmt: stmt is True)
    assert bad_bind_res["input_binding_holds"] is False
    assert bad_bind_res["operational_currency_certified"] is False

    print(
        "[PASS] 4. Disjunctive support (2,048/2,048 duality, [] vs [[]]), three-clock chronology, "
        "tie-order invariance, snapshot identity & Bridges.lean obligations verified"
    )


def check_5_phase8_integrity_ledger_mutations_and_figures() -> None:
    # Ensure retired flawed v1/v2 runners stay permanently absent
    assert not hasattr(rosetta, "run_five_domain_rosetta")
    assert not hasattr(rosetta, "run_paired_lineage_math_benchmark")

    # AST audit: ZERO literal summary strings, ZERO literal disclosure flags, ZERO `.get(...)` silent fallbacks
    src = inspect.getsource(rosetta.compute_phase6_cross_domain_integrity_ledger)
    tree = ast.parse(src)
    for node in ast.walk(tree):
        if isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute) and node.func.attr == "get":
            raise AssertionError("Found forbidden dict.get(...) fallback in integrity ledger!")
    entry_nodes = next(
        n.value.elts
        for n in ast.walk(tree)
        if isinstance(n, ast.AnnAssign) and isinstance(n.target, ast.Name) and n.target.id == "entries"
    )
    assert len(entry_nodes) == 23
    for node in entry_nodes:
        assert isinstance(node, ast.Dict)
        keys = [k.value for k in node.keys]
        sum_val = node.values[keys.index("summary")]
        flag_val = node.values[keys.index("honest_null_or_reversal_reported")]
        assert not isinstance(sum_val, ast.Constant), "Found literal summary string in ledger!"
        assert not isinstance(flag_val, ast.Constant), "Found literal disclosure flag in ledger!"

    # Baseline ledger verification
    ledger = rosetta.compute_phase6_cross_domain_integrity_ledger()
    assert ledger["cross_domain_composite_averaging"] is False
    assert ledger["dynamic_prose_and_flags"] is True
    assert ledger["pre_rounding_predicates_enforced"] is True
    assert ledger["total_companion_works_audited"] == 23
    assert ledger["works_reporting_honest_null_or_reversal"] == 23
    assert ledger["source_json_count"] == 33

    by_paper = {e["paper"]: e["metrics"] for e in ledger["entries"]}
    by_entry = {e["paper"]: e for e in ledger["entries"]}

    # Spot-check Phase VIII verified values across key updated papers
    assert abs(by_paper["P01"]["noisy_4pillar_acc"] - 0.925) < 0.002
    assert by_paper["P02"]["odd_dim_conjecture_refuted"] is True
    assert abs(by_paper["P06"]["noisy_400dag_backward_acc"] - 0.8775) < 0.001
    assert by_paper["P06"]["ground_truth_corner_sweep_extra_unsafe"] == 14
    assert by_paper["P06"]["dag_0139_corner_unsafe_not_certified_safe"] is True
    assert by_paper["P06"]["test6_lipschitz_blindspot_demonstrated"] is True
    assert by_paper["P14"]["blind_e_valuator_fs_exact_zero"] is True
    assert by_paper["P14"]["blind_e_valuator_audited_false_stops"] == 0
    assert by_paper["P14"]["blind_e_valuator_audited_exposure_n"] == 226
    assert by_paper["P14"]["phase8_repaired_order_diamonds_flagged"] == 0
    assert by_paper["P14"]["phase8_buggy_order_diamonds_flagged_before_solve"] == 61
    assert by_paper["P18"]["blind_plural_derivation"] == "10/70"
    assert by_paper["P18"]["native_transitive_taint_leaks_2000"] == 0
    assert by_paper["P21"]["noise_sub_mismatches"] == 0 and by_paper["P21"]["noise_sub_zero_leak_verified"] is True
    assert "Zero-leak (0/120 mismatches)" in by_entry["P21"]["summary"]
    assert by_paper["P25"]["exp3_bnb_exact_farkas_hits_nnz_gt_2"] == 112
    assert by_paper["P25"]["exp3_bnb_total_infeasible_nodes"] == 188
    assert by_paper["P25"]["exp3_bnb_capped600_node_cap_reached"] == 2
    assert by_paper["P25"]["exp3_bnb_uncapped_exact_farkas_hits_nnz_gt_2"] == 114
    assert by_paper["P25"]["exp3_bnb_uncapped_total_infeasible_nodes"] == 199
    assert by_paper["P25"]["exp3_bnb_uncapped_all_certified_optimal"] is True

    # Verify SHA-256 digests of all 33 companion JSON files on disk
    for rel_path, rec in ledger["source_manifest"].items():
        actual_sha = hashlib.sha256((ROOT / rel_path).read_bytes()).hexdigest()
        assert actual_sha == rec["sha256"], f"Digest mismatch for {rel_path}"

    # --- Controlled Mutations from IX/synthesis.py + Capped-Status + Missing-Field Rejection ---
    orig_loader = rosetta._load_sealed_json

    def _row(ld: dict[str, Any], paper: str) -> dict[str, Any]:
        return next(e for e in ld["entries"] if e["paper"] == paper)

    # Combined mutation matching IX/checks/synthesis.py (P18 30 leaks & 35/70 vs 56/70, P14 0.00004 FS, P21 1 mismatch)
    def _synth_mutated_loader(folder: str, filename: str) -> tuple[dict[str, Any], str, str]:
        d, rel, sha = orig_loader(folder, filename)
        if filename == "p18_curiosity_results.json":
            c = d["experiment_a_multijurisdiction_and_taint"]["transitive_taint_2000_probe_audit"]["p18_transitive_taint"]
            rate = round(100.0 * 30 / c["hop0_probes"], 2)
            c.update(total_leaks=30, overall_leakage_pct=1.5, hop0_leaks=30, hop0_leakage_pct=rate)
            c["by_hop"]["0"].update(leaks=30, leakage_pct=rate)
        elif filename == "p18_phase5_blind_derivation_audit.json":
            d["plural_blind_evidence_derivation_exact"] = "35/70"
            d["plural_supplied_union_baseline_exact"] = "56/70"
        elif filename == "p14_results.json":
            d["signal_policy_benchmark"]["policy_matrix"]["structural_witness"]["e_valuator"]["false_stop_rate_given_solvable"] = 0.00004
        elif filename == "p21_results.json":
            d["tier2_shifting_benchmark"]["leakage_audit_noise_substitution"]["mismatches"] = 1
        else:
            return d, rel, sha
        return d, rel, hashlib.sha256(json.dumps(d).encode("utf-8")).hexdigest()

    with patch.object(rosetta, "_load_sealed_json", _synth_mutated_loader):
        amended = rosetta.compute_phase6_cross_domain_integrity_ledger()

    assert amended["source_manifest"] != ledger["source_manifest"]
    assert amended["works_reporting_honest_null_or_reversal"] == 20  # P14, P18, P21 all flipped False!

    # (a) P18 mutation check
    p18_m = _row(amended, "P18")
    assert p18_m["metrics"]["native_transitive_taint_leaks_2000"] == 30
    assert p18_m["metrics"]["native_taint_isolation_verified"] is False
    assert p18_m["honest_null_or_reversal_reported"] is False
    assert "30/2,000 leaks" in p18_m["summary"] and "ISOLATION FAILED" in p18_m["summary"]

    # (b) P21 mutation check: NEVER prints "Zero-leak" when mismatches=1!
    p21_m = _row(amended, "P21")
    assert p21_m["metrics"]["noise_sub_mismatches"] == 1
    assert p21_m["metrics"]["noise_sub_zero_leak_verified"] is False
    assert p21_m["honest_null_or_reversal_reported"] is False
    assert "Zero-leak" not in p21_m["summary"], f"Stale Zero-leak prose on mismatch=1: {p21_m['summary']}"
    assert "Leakage detected (1/120 mismatches)" in p21_m["summary"]

    # (c) P14 pre-rounding check: 0.00004 MUST flip flag to False and MUST NOT print 0.0% FS!
    p14_m = _row(amended, "P14")
    assert p14_m["metrics"]["blind_e_valuator_fs_given_solvable"] == 0.00004
    assert p14_m["metrics"]["blind_e_valuator_fs_exact_zero"] is False
    assert p14_m["honest_null_or_reversal_reported"] is False, (
        "P14 disclosure flag stayed True under 0.00004 FS rate (pre-rounding check violated)!"
    )
    assert "0.0% exact FS" not in p14_m["summary"]
    assert "0.004% (nonzero) FS" in p14_m["summary"], f"Unexpected P14 summary: {p14_m['summary']}"

    # (d) Verify Fig 1 dynamically propagates ALL THREE mutations (P18 bars, P14 label, P21 label)!
    fig_mod = runpy.run_path(str(FIG_SCRIPT))
    plt = fig_mod["plt"]

    def _inspect_fig1(ld: dict[str, Any]) -> tuple[list[str], list[float], list[float]]:
        with patch.object(plt.Figure, "savefig"), patch.object(plt, "close"):
            fig_mod["make_fig1_phase6_non_averaged_ledger"]({"phase6_cross_domain_integrity_ledger": ld})
            f = plt.gcf()
            ax_a, ax_b = f.axes[0], f.axes[1]
            yt_a = [lbl.get_text() for lbl in ax_a.get_yticklabels()]
            yt_b = [lbl.get_text() for lbl in ax_b.get_yticklabels()]
            idx_blind = next(i for i, t in enumerate(yt_b) if "P18 Blind" in t)
            idx_taint = next(i for i, t in enumerate(yt_b) if "P18 Taint" in t)
            blind_bars = [bars.patches[idx_blind].get_width() for bars in ax_b.containers]
            taint_bars = [bars.patches[idx_taint].get_width() for bars in ax_b.containers]
        plt.close(f)
        return yt_a, blind_bars, taint_bars

    base_ya, base_blind, base_taint = _inspect_fig1(ledger)
    am_ya, am_blind, am_taint = _inspect_fig1(amended)
    assert abs(base_taint[0] - 0.0) < 1e-9 and abs(am_taint[0] - 1.5) < 1e-9
    assert abs(base_blind[0] - 100.0 * 10.0 / 70.0) < 1e-9 and abs(base_blind[1] - 100.0) < 1e-9
    assert abs(am_blind[0] - 50.0) < 1e-9 and abs(am_blind[1] - 80.0) < 1e-9
    p14_lbl_am = next(t for t in am_ya if "P14" in t)
    p21_lbl_am = next(t for t in am_ya if "P21 Unann." in t)
    assert "0.004% FS" in p14_lbl_am and "0.0% FS" not in p14_lbl_am, f"Fig 1 P14 rounded nonzero FS: {p14_lbl_am}"
    assert "[LEAK:1]" in p21_lbl_am, f"Fig 1 P21 did not flag leakage: {p21_lbl_am}"

    # (e) P25 capped-status mutation trial
    def _p25_capped_mut_loader(folder: str, filename: str) -> tuple[dict[str, Any], str, str]:
        d, rel, sha = orig_loader(folder, filename)
        if filename == "p25_results.json":
            d["summary"]["exp3_bnb_capped600_n_node_cap_reached"] = 0
            d["summary"]["exp3_bnb_capped600_n_certified_optimal"] = 9
            d["summary"]["exp3_bnb_capped600_mdknap2_status"] = "optimal"
            d["summary"]["exp3_bnb_complete_uncapped"]["all_certified_optimal"] = False
            sha = hashlib.sha256(json.dumps(d).encode("utf-8")).hexdigest()
        return d, rel, sha

    with patch.object(rosetta, "_load_sealed_json", _p25_capped_mut_loader):
        p25_mut = rosetta.compute_phase6_cross_domain_integrity_ledger()
    p25_r = _row(p25_mut, "P25")
    assert p25_r["metrics"]["exp3_bnb_capped600_incomplete"] is False
    assert p25_r["honest_null_or_reversal_reported"] is False
    assert "0 capped" in p25_r["summary"] and "incomplete" in p25_r["summary"]

    # (f) Missing-field rejection test (ZERO silent fallback)
    def _missing_field_loader(folder: str, filename: str) -> tuple[dict[str, Any], str, str]:
        d, rel, sha = orig_loader(folder, filename)
        if filename == "p21_results.json":
            del d["tier2_shifting_benchmark"]["leakage_audit_noise_substitution"]["mismatches"]
        return d, rel, sha

    with patch.object(rosetta, "_load_sealed_json", _missing_field_loader):
        _assert_raises(
            KeyError,
            rosetta.compute_phase6_cross_domain_integrity_ledger,
            "missing required field in p21_results.json raises KeyError",
        )

    print(
        "[PASS] 5. Phase VIII integrity ledger (33 JSONs, pre-rounding predicates, AST zero-literal/zero-get) "
        "+ P18/P21/P14/P25 mutations + missing-field KeyError + dynamic Fig 1 propagation verified"
    )


def check_6_phase8_lean_matrix_and_phase_map() -> None:
    pm = rosetta.compute_program_architecture_matrix()
    assert pm["derived_from_lean_environment"] is True
    assert pm["total_works"] == 25
    assert pm["total_clusters"] == 8
    assert pm["project_modules_total"] == 45
    assert pm["declaration_bearing_modules"] == 43
    assert pm["program_f2_theorems"] == 846
    assert pm["prior_core_theorems"] == 194
    assert pm["total_audited_core_theorems"] == 1040
    assert pm["case_study_theorems"] == 20
    assert pm["total_verified_noetarium_theorems"] == 1060
    assert pm["lean_theorem_count"] == 1059
    assert pm["lean_def_count"] == 1
    assert pm["non_theorem_declarations"][0]["name"] == "Noetarium.Category.assemble_epi"
    assert pm["zero_axiom_count"] == 110
    assert pm["standard_axiom_count"] == 950
    assert pm["sorry_count"] == 0 and pm["custom_axiom_count"] == 0
    assert pm["phase8_net_new_declarations"] == 13
    assert pm["synthesis_module_theorems"] == 20
    assert pm["synthesis_module_theorem_count"] == 20 and pm["synthesis_module_def_count"] == 0

    # Reconcile 1-to-1 against science.lean.KERNEL_AUDIT_REGISTRY
    assert pm["per_module_kernel_counts"] == lean_registry.KERNEL_AUDIT_REGISTRY["per_module_theorem_counts"]

    mods = pm["per_module_kernel_counts"]
    assert mods["Noetarium.Category.AlgebraicSpaces"]["total_audited"] == 7
    assert mods["Noetarium.Category.Factorization"]["total_audited"] == 16
    assert mods["Noetarium.Category.Factorization"]["theorem_count"] == 15
    assert mods["Noetarium.Category.Factorization"]["def_count"] == 1
    assert mods["Noetarium.Category.ProofGenerativity"]["total_audited"] == 31
    assert mods["Noetarium.Field.DualEvolutionaryVerification"]["total_audited"] == 35
    assert mods["Noetarium.Semantics.OpenCIC"]["total_audited"] == 32
    assert mods["Noetarium.Semantics.OpenFormalismsSynthesis"]["total_audited"] == 20
    assert mods["Noetarium.Semantics.SearchOpenLanguage"]["total_audited"] == 51
    assert mods["Noetarium.Semantics.SearchOpenLanguage"]["zero_axiom"] == 2

    phase = rosetta.compute_horizon_vitality_governance_phase_map()
    assert phase["model_type"] == "illustrative_analytical_phase_surface"
    assert phase["is_empirical_measurement"] is False
    assert phase["below_qc_max_truth_from_z025"] < 0.30
    assert phase["above_qc_min_truth_from_z025"] > 0.9999

    print(
        "[PASS] 6. Phase VIII kernel-derived Lean 4.36.0 matrix "
        "(1,060 = 1,059 thm + 1 def; 110z + 950a; 45 mods; OpenFormalismsSynthesis=20) & phase surface verified"
    )


def check_7_bit_exact_determinism_and_figures() -> None:
    assert RESULTS_JSON.exists(), f"Missing {RESULTS_JSON}"
    assert LEGACY_JSON.exists(), f"Missing {LEGACY_JSON}"
    raw_disk = RESULTS_JSON.read_bytes()
    assert raw_disk == LEGACY_JSON.read_bytes(), (
        "results/p19_results.json and experiments/p19_rosetta_results.json differ"
    )

    fresh_1 = rosetta.run_full_p19_rosetta_synthesis(seed=20261213)
    fresh_2 = rosetta.run_full_p19_rosetta_synthesis(seed=20261213)
    raw_fresh_1 = (json.dumps(fresh_1, indent=2, sort_keys=False) + "\n").encode("utf-8")
    raw_fresh_2 = (json.dumps(fresh_2, indent=2, sort_keys=False) + "\n").encode("utf-8")
    assert raw_fresh_1 == raw_fresh_2, "Consecutive host recomputations are not bit-identical!"

    disk_obj = json.loads(raw_disk.decode("utf-8"))
    _assert_canonical_equal(disk_obj, fresh_1, float_tol=1e-12)
    same_hash = hashlib.sha256(raw_disk).hexdigest() == hashlib.sha256(raw_fresh_1).hexdigest()
    assert same_hash, "Sealed disk JSON hash differs from fresh synthesis run!"

    for fname in (
        "fig1_rosetta_domain_comparison.pdf",
        "fig2_rectangular_uncertainty_frontier.pdf",
        "fig3_program_architecture_coupling.pdf",
        "fig4_horizon_vitality_governance_phase.pdf",
    ):
        fpath = BOOK_DIR / "figures" / fname
        assert fpath.exists() and fpath.stat().st_size > 10_000, f"Missing/tiny figure: {fpath}"

    print(
        f"[PASS] 7. Bit-exact JSON determinism (host_sha256_exact={same_hash}) "
        "and all 4 vector PDF figures verified"
    )


def check_8_optional_live_lean_audit() -> None:
    lean_workdir = os.environ.get("NOETARIUM_LEAN_WORKDIR")
    if not lean_workdir:
        print("[SKIP] 8. NOETARIUM_LEAN_WORKDIR unset; static AuditAll.lean & kernel reconciliation already verified")
        return
    cmd = ["lake", "env", "lean", "Tests/AuditAll.lean"]
    proc = subprocess.run(cmd, cwd=lean_workdir, capture_output=True, text=True, check=False)
    assert proc.returncode == 0, f"Lean AuditAll failed:\n{proc.stderr}\n{proc.stdout}"
    assert "sorryAx" not in proc.stdout and "sorryAx" not in proc.stderr
    n_theorems = sum(
        1
        for ln in proc.stdout.splitlines()
        if "depends on axioms:" in ln or "does not depend on any axioms" in ln
    )
    assert n_theorems >= 1060, f"Expected >= 1,060 live Lean audits, got {n_theorems}"
    print(f"[PASS] 8. Live Lean 4.36.0 AuditAll verified ({n_theorems} declarations, 0 sorry)")


def main() -> None:
    check_1_all_23_engine_contracts()
    check_2_theorem1_scalar_validation_and_dp()
    check_3_fixed_mixture_vs_action_restricted_comparator()
    check_4_disjunctive_support_hitting_set_chronology_and_bridges()
    check_5_phase8_integrity_ledger_mutations_and_figures()
    check_6_phase8_lean_matrix_and_phase_map()
    check_7_bit_exact_determinism_and_figures()
    check_8_optional_live_lean_audit()
    print("\nALL_WAVE7_P19_PHASE8_ROSETTA_CHECKS_PASSED")


if __name__ == "__main__":
    main()
