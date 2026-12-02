"""Comprehensive API & OpenMP CLI Verification Suite for ADR 0198:
Multivariate Phase-Space Reconstruction & Strongly-Typed Multi-Objective Evolutionary
Poverty-Cascade Marker Discovery (`api/psr-poverty-discovery`, `science.psr_discovery`,
and standalone OpenMP `psr_evolve_cli`).

Verifies (>= 65 checks):
  - Engine build freshness, single-shot ask() vs persistent --serve session() bit-parity
  - Strict invalid/NaN/Inf rejection without breaking persistent --serve sessions
  - Neutrality Declaration Section 3.6 Care-Ethics Firewall across all 8 PurposeMode values
    (4 admitted, 4 refused) and prohibited demographic/coercive attribute blocking
  - Operation 1 (`compute_psr_primitives`): 19 dimensionless PSR primitives across 5 families,
    strict zero-lookahead causality invariance, Holonomy/RQA/TDA/CCM-FTLE/CSD + Stage B bounds
  - Operation 2 (`run_surrogate_null_audit`): multivariate Prichard-Theiler IAAFT & block
    time-reversal null comparison and determinism
  - Operation 3 (`evolve_cascade_markers`): ST-NSGA-II + MAP-Elites 5-pillar discovery,
    anchor seeding, operator stats, strict AST parsimony caps, C1/C2/C3 triangulation,
    monotonic QD-score/coverage, and bit-exact determinism
  - Operation 4 (`benchmark_stage_a_vs_stage_b`): Stage A vs Classical CSD vs Linear
    Ridge-Logistic/VAR vs Stage B local dynamics, Murphy decomposition, sensitivity splits
  - Standalone OpenMP `psr_evolve_cli.cpp`: zero warnings under `-Wall -Wextra`, bit-exact
    SHA-256 parity between OMP_NUM_THREADS=1 and OMP_NUM_THREADS=4, bit-exact SHA-256 parity
    between uninterrupted run and checkpoint + --resume on real Eurostat NUTS-2 + UN/WB C3
    panel slice, Section 3.6 CLI refusal, and recursive zero-NaN/Inf JSON audit.

Run from repository root:
    python api/tests/check_psr_discovery.py
"""

from __future__ import annotations

import hashlib
import json
import math
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import psr_discovery as pd  # noqa: E402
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


def _make_coupled_spiral_channels(t_len: int = 24, phase_shift: float = 0.0) -> list[list[float]]:
    ch0, ch1, ch2 = [], [], []
    for t in range(t_len):
        # Smooth nonlinear coupled spiral that amplifies & drifts upward monotonically
        amp = 0.6 + 0.08 * max(0, t - 10)
        theta = 0.85 * t + phase_shift
        drift = 0.35 * t + 0.04 * max(0, t - 12) ** 1.4
        x0 = amp * math.cos(theta) + drift
        x1 = amp * math.sin(theta) + 0.8 * drift
        x2 = 0.4 * math.sin(2.0 * theta) + 0.2 * x0 * x1 * 0.1 + 1.1 * drift
        ch0.append(round(x0, 6))
        ch1.append(round(x1, 6))
        ch2.append(round(x2, 6))
    return [ch0, ch1, ch2]


def _make_collinear_channels(t_len: int = 24) -> list[list[float]]:
    base = [0.2 * t + 0.4 * math.sin(0.5 * t) for t in range(t_len)]
    return [base, [1.5 * v - 0.3 for v in base], [0.7 * v + 0.2 for v in base]]


def _make_synthetic_panel() -> tuple[dict[str, Any], dict[str, Any]]:
    """Build a deterministic 16-unit, 4-block, 4-channel, 28-year synthetic panel with
    balanced positives & negatives across train (1996-2012), val (2013-2017), and sealed
    blind_test (2018-2023), plus reversible 1-year cyclical negative controls and C3 IO ledger."""
    blocks = ["Block_North", "Block_West", "Block_South", "Block_East"]
    years = list(range(1996, 2024))  # 28 years: train <=2012, val 2013..2017, blind 2018..2023
    t_len = len(years)
    units: list[dict[str, Any]] = []
    c3_events: list[dict[str, Any]] = []

    for u in range(16):
        blk = blocks[u % 4]
        uid = f"U{u:02d}"
        onsets = [0] * t_len
        revs = [0] * t_len
        if u % 2 == 0:
            # Cascade units: onsets at 2010 (t=14, train), 2015 (t=19, val), 2021 (t=25, blind)
            onsets[14] = 1
            onsets[19] = 1
            onsets[25] = 1
        else:
            # Reversible-control units: zero cascades, isolated 1-year spikes across splits
            revs[9] = 1   # 2005 (train)
            revs[18] = 1  # 2014 (val)
            revs[23] = 1  # 2019 (blind)

        ch = [[0.0] * t_len for _ in range(4)]
        for t in range(t_len):
            # Benign quasi-stationary low-amplitude baseline
            s0 = 0.20 * math.sin(0.7 * t + 0.4 * u)
            s1 = 0.20 * math.cos(0.7 * t + 0.4 * u)
            s2 = 0.18 * math.sin(0.9 * t + 0.6 * u)
            s3 = 0.18 * math.cos(0.9 * t + 0.6 * u)

            # Strong pre-onset coupled chiral spiral + secular escalation 1..3 years before onset
            near_onset = any(
                (t + lag < t_len and onsets[t + lag] == 1) for lag in (1, 2, 3)
            )
            in_onset = onsets[t] == 1 or (t >= 1 and onsets[t - 1] == 1)
            if near_onset:
                phi = 1.25 * t + 0.15 * u
                ramp = 1.0 + 0.35 * (3 - min(lag for lag in (1, 2, 3) if t + lag < t_len and onsets[t + lag] == 1))
                s0 += ramp * (1.2 * math.cos(phi) + 0.9)
                s1 += ramp * (1.2 * math.sin(phi) + 0.8)
                s2 += ramp * (1.1 * math.cos(phi + 0.5) + 0.95)
                s3 += ramp * (1.1 * math.sin(phi + 0.5) + 0.85)
            elif in_onset:
                s0 += 2.6
                s1 += 2.4
                s2 += 2.5
                s3 += 2.3
            elif revs[t] == 1:
                # Single-year scalar spike on channel 0 only (reversible, no cross-aspect locking)
                s0 += 0.85

            ch[0][t] = round(s0, 6)
            ch[1][t] = round(s1, 6)
            ch[2][t] = round(s2, 6)
            ch[3][t] = round(s3, 6)

        # Build strict purged pre-onset labels Y_d3_strict with zero cross-split lookahead
        y_strict = [-1] * t_len
        for t, yr in enumerate(years):
            if any(onsets[k] == 1 for k in range(max(0, t - 2), t + 1)):
                continue
            sp_end = 2012 if yr <= 2012 else (2017 if yr <= 2017 else 2022)
            if yr + 3 <= sp_end and (t + 3) <= (t_len - 2):
                y_strict[t] = 1 if any(onsets[k] == 1 for k in range(t + 1, t + 4)) else 0

        z_mat = [[ch[c][t] for c in range(4)] for t in range(t_len)]
        units.append(
            {
                "unit_id": uid,
                "country_code": "DE",
                "spatial_block": blk,
                "years": years,
                "z": z_mat,
                "labels": {
                    "E_100": onsets,
                    "R_100": revs,
                    "Y_d3_strict": y_strict,
                    "Y_d3_capped": y_strict,
                    "Y_d3_075_strict": y_strict,
                    "Y_d3_125_strict": y_strict,
                },
            }
        )
        if u % 2 == 0:
            for t, flag in enumerate(onsets):
                if flag == 1:
                    c3_events.append(
                        {
                            "event_id": f"ev_{uid}_{years[t]}",
                            "obs_year": years[t],
                            "pub_year": years[t] + 1,
                            "entity_iso3": uid,
                            "region_code": blk,
                            "european_block": blk,
                            "shock_polarity": "cascade_escalation",
                        }
                    )

    panel = {
        "tier": "synthetic_nonlinear_cascade",
        "spatial_blocks_ordered": blocks,
        "temporal_splits": {
            "train_end": 2012,
            "val_start": 2013,
            "val_end": 2017,
            "blind_test_start": 2018,
        },
        "channels": [
            {"index": 0, "id": "arop_rate", "triangulation_channel": "C1_Monetary_Macro"},
            {"index": 1, "id": "grad_nonemp_rate", "triangulation_channel": "C1_Monetary_Macro"},
            {"index": 2, "id": "neet_15_29_rate", "triangulation_channel": "C2_NonMonetary_MultiAspect"},
            {"index": 3, "id": "care_dep_ratio", "triangulation_channel": "C2_NonMonetary_MultiAspect"},
        ],
        "units": units,
    }
    io_ledger = {"events": c3_events}
    return panel, io_ledger


def _sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run_all() -> int:
    all_responses: list[tuple[str, Any]] = []

    # ========================================================================
    # 0. Engine Build Freshness & Single-Shot vs Persistent --serve Parity
    # ========================================================================
    assert_("build: api/psr-poverty-discovery builds and is current", pd.build(log=lambda *_: None))

    fw_single = _record(
        all_responses,
        "single.audit_section36_firewall.full_suite",
        pd.audit_section36_firewall(full_suite=True),
    )

    with pd.session() as sess:
        fw_sess = _record(
            all_responses,
            "sess.audit_section36_firewall.full_suite",
            sess.audit_section36_firewall(full_suite=True),
        )
        assert_(
            "parity: single-shot ask() matches persistent --serve session() bit-for-bit",
            fw_single == fw_sess,
            "mismatch between single-shot and --serve",
        )

        # Invalid op & NaN/Inf guards must not break persistent --serve session
        _expect_error("guard: unknown op rejected cleanly", lambda: sess.ask("nonexistent_op_xyz"))
        _expect_error(
            "guard: NaN in channels rejected cleanly",
            lambda: sess.compute_psr_primitives([[1.0, float("nan"), 2.0, 3.0, 4.0, 5.0, 6.0]]),
        )
        _expect_error(
            "guard: Inf in channels rejected cleanly",
            lambda: sess.compute_psr_primitives([[1.0, float("inf"), 2.0, 3.0, 4.0, 5.0, 6.0]]),
        )
        _expect_error(
            "guard: empty channels rejected cleanly",
            lambda: sess.compute_psr_primitives([]),
        )
        fw_after_err = sess.audit_section36_firewall(purpose_mode="PreventiveInfrastructureSupport")
        assert_(
            "liveness: persistent --serve session remains healthy after invalid requests",
            fw_after_err.get("admitted") is True,
            fw_after_err,
        )

        # ====================================================================
        # 1. Neutrality Declaration Section 3.6 Care-Ethics Firewall
        # ====================================================================
        assert_(
            "firewall.suite: exactly 4 admitted and 4 refused PurposeModes",
            fw_sess["ok"] is True
            and fw_sess["n_admitted"] == 4
            and fw_sess["n_refused"] == 4
            and len(fw_sess["verdicts"]) == 8,
            fw_sess,
        )

        admitted_modes = [
            "PreventiveInfrastructureSupport",
            "SolidarityBudgetAllocation",
            "CareFloorProtection",
            "DiagnosticCascadeAudit",
        ]
        refused_modes = [
            "NeighborhoodRedlining",
            "PunitiveWelfareScreening",
            "SpeculativeDisplacementTargeting",
            "CoerciveCreditOrInsuranceScoring",
        ]
        for mode in admitted_modes:
            v = _record(
                all_responses,
                f"fw.admit.{mode}",
                sess.audit_section36_firewall(purpose_mode=mode),
            )
            assert_(
                f"firewall.admit: {mode} admitted under Section 3.6",
                v["admitted"] is True
                and v["care_ethics_guardrail_passed"] is True
                and v["firewall_verdict"] == "Admitted"
                and "Section 3.6" in v["neutrality_citation"],
                v,
            )

        for mode in refused_modes:
            v = _record(
                all_responses,
                f"fw.refuse.{mode}",
                sess.audit_section36_firewall(purpose_mode=mode),
            )
            assert_(
                f"firewall.refuse: {mode} refused under Section 3.6",
                v["admitted"] is False
                and v["care_ethics_guardrail_passed"] is False
                and v["firewall_verdict"] == "RejectedProhibitedUse"
                and "Section 3.6" in v["neutrality_citation"],
                v,
            )

        # Snake-case alias parsing & unknown mode refusal
        v_snake = _record(
            all_responses,
            "fw.snake_alias",
            sess.audit_section36_firewall(purpose_mode="preventive_infrastructure_support"),
        )
        assert_("firewall.alias: snake_case admitted mode accepted", v_snake["admitted"] is True, v_snake)
        v_unk = _record(
            all_responses,
            "fw.unknown_mode",
            sess.audit_section36_firewall(purpose_mode="ArbitraryScoringScheme"),
        )
        assert_(
            "firewall.unknown: unrecognized purpose_mode refused",
            v_unk["admitted"] is False and v_unk["code"] == "REFUSED_UNKNOWN_PURPOSE",
            v_unk,
        )

        # Attribute firewall: demographic & coercive scoring columns blocked, aggregate indicators admitted
        v_bad_attr = _record(
            all_responses,
            "fw.bad_attrs",
            sess.audit_section36_firewall(
                purpose_mode="PreventiveInfrastructureSupport",
                attributes=["arop_rate", "race_share", "credit_score", "ethnicGroup", "biometricId"],
            ),
        )
        assert_(
            "firewall.attrs: prohibited demographic/coercive columns blocked even under admitted purpose",
            v_bad_attr["admitted"] is False
            and v_bad_attr["attributes_passed"] is False
            and set(v_bad_attr["prohibited_attributes"]) == {"race_share", "credit_score", "ethnicGroup", "biometricId"},
            v_bad_attr,
        )
        v_good_attr = _record(
            all_responses,
            "fw.good_attrs",
            sess.audit_section36_firewall(
                purpose_mode="CareFloorProtection",
                attributes=["arop_rate", "neet_15_29_rate", "care_dep_ratio", "climate_vulnerability"],
            ),
        )
        assert_(
            "firewall.attrs: aggregate socio-ecological deprivation columns admitted",
            v_good_attr["admitted"] is True and v_good_attr["attributes_passed"] is True,
            v_good_attr,
        )

        # ====================================================================
        # 2. Operation 1: compute_psr_primitives (19 Primitives + Stage B)
        # ====================================================================
        spiral_ch = _make_coupled_spiral_channels(24)
        p_res = _record(
            all_responses,
            "prim.spiral",
            sess.compute_psr_primitives(spiral_ch, window=7, fit_end=12, include_stage_b=True),
        )
        assert_(
            "prim.shape: 19 primitives, 5 dynamical families, T=24, valid from t>=6",
            p_res["ok"] is True
            and len(p_res["primitive_names"]) == 19
            and len(set(p_res["primitive_families"])) == 5
            and len(p_res["primitives"]) == 24
            and all(not p_res["valid"][t] for t in range(6))
            and all(p_res["valid"][t] for t in range(6, 24))
            and len(p_res["stage_b"]) == 24,
            f"n_prim={len(p_res['primitive_names'])} families={set(p_res['primitive_families'])}",
        )

        # Exact zero-lookahead causality test: perturb t > 14 drastically and confirm t <= 14 unchanged
        spiral_perturbed = [list(c) for c in spiral_ch]
        for c in range(3):
            for t in range(15, 24):
                spiral_perturbed[c][t] += 50.0 * ((-1) ** (c + t))
        p_pert = _record(
            all_responses,
            "prim.spiral_future_perturbed",
            sess.compute_psr_primitives(spiral_perturbed, window=7, fit_end=12, include_stage_b=True),
        )
        max_causal_diff = max(
            abs(p_res["primitives"][t][k] - p_pert["primitives"][t][k])
            for t in range(15)
            for k in range(19)
        )
        max_sb_causal_diff = max(
            abs(p_res["stage_b"][t][key] - p_pert["stage_b"][t][key])
            for t in range(15)
            for key in p_res["stage_b"][t]
        )
        assert_(
            "prim.causality: zero future lookahead (0.0 diff at t<=14 when t>=15 perturbed)",
            max_causal_diff == 0.0 and max_sb_causal_diff == 0.0,
            f"max_causal_diff={max_causal_diff}, max_sb_causal_diff={max_sb_causal_diff}",
        )

        # Holonomy: coupled spiral has positive Levy area & winding vs collinear near-zero Levy area
        col_res = _record(
            all_responses,
            "prim.collinear",
            sess.compute_psr_primitives(_make_collinear_channels(24), window=7, fit_end=12),
        )
        spiral_levy = sum(p_res["primitives"][t][0] for t in range(6, 24)) / 18.0
        col_levy = sum(col_res["primitives"][t][0] for t in range(6, 24)) / 18.0
        spiral_wind = sum(p_res["primitives"][t][1] for t in range(6, 24)) / 18.0
        assert_(
            "prim.holonomy: rotational coupled trajectory exceeds collinear Levy area and has positive winding",
            spiral_levy > 0.05 and col_levy < 1e-6 and spiral_wind > 0.2,
            f"spiral_levy={spiral_levy}, col_levy={col_levy}, spiral_wind={spiral_wind}",
        )

        # RQA, TDA, CCM/FTLE, CSD & Stage B domain bounds
        valid_rows = [p_res["primitives"][t] for t in range(6, 24)]
        assert_(
            "prim.rqa_bounds: DET, LAM, TT_norm in [0, 1] and ENTR_norm >= 0",
            all(0.0 <= r[4] <= 1.0 and 0.0 <= r[5] <= 1.0 and 0.0 <= r[6] <= 1.0 and r[7] >= 0.0 for r in valid_rows),
            valid_rows[0][4:9],
        )
        assert_(
            "prim.tda_bounds: H0 entropy, H1 lifetimes, and W1 shift non-negative & bounded",
            all(r[9] >= 0.0 and 0.0 <= r[10] <= 1.0 and r[11] >= 0.0 and r[12] >= 0.0 for r in valid_rows)
            and any(r[12] > 0.0 for r in valid_rows[1:]),
            valid_rows[-1][9:13],
        )
        assert_(
            "prim.ccm_ftle_csd: local_dim_ratio > 0, AR1 in [-1, 1], Stage B spectral/SINDy valid",
            all(r[15] > 0.0 and -1.0 <= r[16] <= 1.0 and r[17] >= 0.0 and r[18] >= 0.0 for r in valid_rows)
            and all(
                p_res["stage_b"][t]["tangent_spectral_radius"] >= 0.0
                and 0.0 <= p_res["stage_b"][t]["sindy_nonlinear_energy"] <= 1.0
                for t in range(6, 24)
            ),
            valid_rows[-1][13:19],
        )

        # Bit-exact determinism on compute_psr_primitives
        p_res2 = sess.compute_psr_primitives(spiral_ch, window=7, fit_end=12, include_stage_b=True)
        assert_("prim.determinism: repeated compute_psr_primitives bit-identical", p_res == p_res2, "diff")

        # Scale invariance under uniform positive rescaling when standardize=True
        scaled_ch = [[100.0 * v for v in c] for c in spiral_ch]
        p_scaled = _record(
            all_responses,
            "prim.scaled_100x",
            sess.compute_psr_primitives(scaled_ch, window=7, fit_end=12, include_stage_b=True),
        )
        max_scale_diff = max(
            abs(p_res["primitives"][t][k] - p_scaled["primitives"][t][k])
            for t in range(6, 24)
            for k in range(19)
        )
        assert_(
            "prim.scale_invariance: 100x uniform rescaling leaves standardized 19-D primitives invariant",
            max_scale_diff < 1e-10,
            f"max_scale_diff={max_scale_diff}",
        )

        # Time-reversal antisymmetry of loop_secular_drift on upward-drifting spiral
        rev_ch = [list(reversed(c)) for c in spiral_ch]
        p_rev_ch = _record(
            all_responses,
            "prim.time_reversed",
            sess.compute_psr_primitives(rev_ch, window=7, standardize=False, include_stage_b=False),
        )
        p_fwd_raw = _record(
            all_responses,
            "prim.forward_raw",
            sess.compute_psr_primitives(spiral_ch, window=7, standardize=False, include_stage_b=False),
        )
        mean_drift_fwd = sum(p_fwd_raw["primitives"][t][2] for t in range(6, 24)) / 18.0
        mean_drift_rev = sum(p_rev_ch["primitives"][t][2] for t in range(6, 24)) / 18.0
        assert_(
            "prim.time_reversal: reversing monotone spiral flips loop_secular_drift sign with exact antisymmetry",
            mean_drift_fwd > 0.0 and mean_drift_rev < 0.0 and abs(mean_drift_fwd + mean_drift_rev) < 1e-10,
            f"fwd={mean_drift_fwd}, rev={mean_drift_rev}",
        )

        # Single-channel (Q=1) and short-series (T<W) graceful handling
        p_1ch = _record(
            all_responses,
            "prim.single_channel",
            sess.compute_psr_primitives([spiral_ch[0]], window=7, include_stage_b=True),
        )
        assert_(
            "prim.single_channel: Q=1 trajectory extracts 19 finite primitives cleanly via delay-2 fallback",
            p_1ch["ok"] is True and p_1ch["n_channels"] == 1 and all(p_1ch["valid"][t] for t in range(6, 24)),
            p_1ch.get("n_channels"),
        )
        p_short = _record(
            all_responses,
            "prim.short_series",
            sess.compute_psr_primitives([[1.0, 2.0, 3.0, 4.0, 5.0], [2.0, 1.0, 3.0, 2.0, 4.0]], window=7),
        )
        assert_(
            "prim.short_series: T<W returns all valid=False cleanly without error",
            p_short["ok"] is True and len(p_short["valid"]) == 5 and all(not v for v in p_short["valid"]),
            p_short.get("valid"),
        )

        # Section 3.6 enforcement inside compute_psr_primitives
        p_refused = _record(
            all_responses,
            "prim.refused",
            sess.compute_psr_primitives(
                spiral_ch,
                window=7,
                purpose_mode="CoerciveCreditOrInsuranceScoring",
            ),
        )
        assert_(
            "prim.firewall: prohibited purpose mode refused cleanly before extraction",
            p_refused["ok"] is False and p_refused["admitted"] is False,
            p_refused,
        )

        # ====================================================================
        # 3. Operation 2: run_surrogate_null_audit
        # ====================================================================
        surr_res = _record(
            all_responses,
            "surr.spiral",
            sess.run_surrogate_null_audit(spiral_ch, window=7, n_surrogates=29, seed=777),
        )
        assert_(
            "surr.shape: 19 primitives audited with valid p_iaaft and p_rev in (0, 1]",
            surr_res["ok"] is True
            and len(surr_res["primitive_audit"]) == 19
            and all(
                0.0 < v["p_iaaft"] <= 1.0 and 0.0 < v["p_rev"] <= 1.0
                for v in surr_res["primitive_audit"].values()
            ),
            surr_res["primitive_audit"].get("levy_area_norm"),
        )
        surr_res2 = sess.run_surrogate_null_audit(spiral_ch, window=7, n_surrogates=29, seed=777)
        assert_("surr.determinism: repeated surrogate null audit bit-identical", surr_res == surr_res2, "diff")
        levy_audit = surr_res["primitive_audit"]["levy_area_norm"]
        assert_(
            "surr.chiral_signal: coupled spiral has positive real_mean Levy area above zero",
            levy_audit["real_mean"] > 0.05,
            levy_audit,
        )

        # ====================================================================
        # 4. Operation 3: evolve_cascade_markers (ST-NSGA-II + MAP-Elites)
        # ====================================================================
        syn_panel, syn_io = _make_synthetic_panel()

        # Firewall refusal in evolve_cascade_markers (purpose & prohibited channel)
        ev_ref_purpose = _record(
            all_responses,
            "evolve.refused_purpose",
            sess.evolve_cascade_markers(
                syn_panel,
                pop_size=12,
                generations=4,
                b_inner=5,
                purpose_mode="PunitiveWelfareScreening",
            ),
        )
        assert_(
            "evolve.firewall_purpose: PunitiveWelfareScreening refused with empty front/archive",
            ev_ref_purpose["ok"] is False
            and ev_ref_purpose["admitted"] is False
            and ev_ref_purpose["pareto_front"] == []
            and ev_ref_purpose["map_elites_archive"] == [],
            ev_ref_purpose,
        )

        bad_panel = json.loads(json.dumps(syn_panel))
        bad_panel["channels"][0]["id"] = "racial_composition_idx"
        ev_ref_attr = _record(
            all_responses,
            "evolve.refused_attr",
            sess.evolve_cascade_markers(
                bad_panel,
                pop_size=12,
                generations=4,
                b_inner=5,
                purpose_mode="PreventiveInfrastructureSupport",
            ),
        )
        assert_(
            "evolve.firewall_attr: prohibited demographic channel name refused before evolution",
            ev_ref_attr["ok"] is False
            and ev_ref_attr["attributes_passed"] is False
            and "racial_composition_idx" in ev_ref_attr["prohibited_attributes"],
            ev_ref_attr,
        )

        # Full ST-NSGA-II + MAP-Elites evolution on nonlinear coupled cascade panel
        ev_res = _record(
            all_responses,
            "evolve.synthetic_run1",
            sess.evolve_cascade_markers(
                syn_panel,
                io_ledger=syn_io,
                pop_size=24,
                generations=12,
                b_inner=9,
                b_final=19,
                window=7,
                seed=20261202,
                purpose_mode="PreventiveInfrastructureSupport",
            ),
        )
        assert_(
            "evolve.completed: ok=True, 12 traces, non-empty Pareto front & MAP-Elites archive",
            ev_res["ok"] is True
            and ev_res["completed_generations"] == 12
            and len(ev_res["generation_traces"]) == 12
            and len(ev_res["pareto_front"]) >= 1
            and len(ev_res["map_elites_archive"]) >= 2
            and "champion" in ev_res,
            f"pf={len(ev_res.get('pareto_front', []))} me={len(ev_res.get('map_elites_archive', []))}",
        )

        opst = ev_res["operator_stats"]
        assert_(
            "evolve.init: canonical anchor seeding (10%) and ramped half-and-half (90%) both active",
            opst["anchor_seeded"] >= 2 and opst["ramped_initialized"] >= 18,
            opst,
        )
        assert_(
            "evolve.operators: typed crossover and multi-operator mutation mixture executed",
            opst["crossover_attempts"] > 0
            and (
                opst["mut_point_attempts"]
                + opst["mut_subtree_attempts"]
                + opst["mut_creep_attempts"]
                + opst["mut_hoist_shrink_attempts"]
            )
            > 0,
            opst,
        )

        # Strict AST parsimony & pillar bounds across ALL Pareto & MAP-Elites entries
        all_entries = ev_res["pareto_front"] + ev_res["map_elites_archive"]
        assert_(
            "evolve.parsimony_bounds: all archive trees satisfy N<=15, D<=4, feasible, F1..F5 in [0,1]",
            all(
                e["feasible"] is True
                and 1 <= e["tree_size"] <= 15
                and 0 <= e["tree_depth"] <= 4
                and 0.0 <= e["f1_predictive"] <= 1.0
                and 0.0 <= e["f2_surrogate_null"] <= 1.0
                and 0.0 <= e["f3_triangulation"] <= 1.0
                and 0.0 <= e["f4_transferability"] <= 1.0
                and 0.0 < e["f5_parsimony"] <= 1.0
                and 0.0 <= e["q_composite"] <= 1.0
                for e in all_entries
            ),
            all_entries[0] if all_entries else {},
        )

        # MAP-Elites archive monotonicity (coverage & QD-score never decrease!)
        tr = ev_res["generation_traces"]
        cov_mono = all(
            tr[i + 1]["map_elites_coverage"] >= tr[i]["map_elites_coverage"] - 1e-12
            for i in range(len(tr) - 1)
        )
        qd_mono = all(
            tr[i + 1]["map_elites_qd_score"] >= tr[i]["map_elites_qd_score"] - 1e-12
            for i in range(len(tr) - 1)
        )
        assert_(
            "evolve.map_elites_monotonicity: coverage & QD-score non-decreasing across generations",
            cov_mono and qd_mono and ev_res["final_map_elites_coverage"] > 0.0 and ev_res["final_map_elites_qd_score"] > 0.0,
            f"cov_mono={cov_mono} qd_mono={qd_mono} final_cov={ev_res['final_map_elites_coverage']}",
        )

        # Evolved champion recovers genuine nonlinear pre-onset cascade skill + C3 triangulation active
        champ = ev_res["champion"]
        assert_(
            "evolve.recovery: evolved champion achieves strong pre-onset alignment & C3 active",
            champ["val_metrics"]["roc_auc"] > 0.65
            and champ["f1_predictive"] > 0.25
            and champ["c3_active"] is True,
            {
                "formula": champ["formula"],
                "val_roc": champ["val_metrics"]["roc_auc"],
                "f1": champ["f1_predictive"],
                "f2": champ["f2_surrogate_null"],
                "c3_active": champ["c3_active"],
            },
        )
        assert_(
            "evolve.surrogate_rejection: evolved champion achieves strong F2 surrogate/FAR suppression",
            champ["f2_surrogate_null"] > 0.35 and champ["p_iaaft"] <= 0.50,
            {"f2": champ["f2_surrogate_null"], "p_iaaft": champ["p_iaaft"], "p_rev": champ["p_rev"], "far_rev": champ["far_rev"]},
        )

        # MAP-Elites distinct niche cells & behavioral bounds (6 x 5 x 3 = 90 cells)
        me_cells = [e["niche_cell"] for e in ev_res["map_elites_archive"]]
        assert_(
            "evolve.map_elites_niches: archive cells unique and strictly inside 90-cell behavioral grid",
            len(me_cells) == len(set(me_cells)) and all(0 <= c < 90 for c in me_cells),
            me_cells,
        )

        # Pillar F3 triangulation & Pillar F4 blocked transferability invariants on champion
        assert_(
            "evolve.f3_f4_invariants: triangulation (C1/C2/C3) & spatial/temporal transfer metrics in valid bounds",
            -1.0 <= champ["c1_c2_spearman"] <= 1.0
            and 0.0 <= champ["c1_c2_dice"] <= 1.0
            and 0.0 <= champ["c3_dice"] <= 1.0
            and 0.0 <= champ["spatial_f1_min"] <= champ["spatial_f1_mean"] + 1e-12
            and 0.0 < champ["temporal_stability"] <= 1.0 + 1e-12,
            champ,
        )

        # Verify another admitted PurposeMode (SolidarityBudgetAllocation) also runs cleanly
        ev_sol = _record(
            all_responses,
            "evolve.solidarity_admitted",
            sess.evolve_cascade_markers(
                syn_panel,
                pop_size=12,
                generations=3,
                b_inner=5,
                b_final=5,
                window=7,
                seed=99,
                purpose_mode="SolidarityBudgetAllocation",
            ),
        )
        assert_(
            "evolve.firewall_admit_solidarity: SolidarityBudgetAllocation runs & returns feasible champion",
            ev_sol["ok"] is True
            and ev_sol["firewall"]["admitted"] is True
            and len(ev_sol["pareto_front"]) >= 1,
            ev_sol.get("firewall"),
        )

        # Verify NeighborhoodRedlining also refused inside evolve_cascade_markers
        ev_ref_red = _record(
            all_responses,
            "evolve.refused_redlining",
            sess.evolve_cascade_markers(
                syn_panel,
                pop_size=8,
                generations=2,
                b_inner=3,
                purpose_mode="NeighborhoodRedlining",
            ),
        )
        assert_(
            "evolve.firewall_redlining: NeighborhoodRedlining refused with empty archive",
            ev_ref_red["ok"] is False and ev_ref_red["admitted"] is False and ev_ref_red["pareto_front"] == [],
            ev_ref_red,
        )

        # Bit-exact determinism for evolve_cascade_markers
        ev_res2 = sess.evolve_cascade_markers(
            syn_panel,
            io_ledger=syn_io,
            pop_size=24,
            generations=12,
            b_inner=9,
            b_final=19,
            window=7,
            seed=20261202,
            purpose_mode="PreventiveInfrastructureSupport",
        )
        assert_(
            "evolve.determinism: repeated ST-NSGA-II + MAP-Elites run is bit-identical",
            ev_res == ev_res2,
            "mismatch across repeated identical runs",
        )

        # ====================================================================
        # 5. Operation 4: benchmark_stage_a_vs_stage_b
        # ====================================================================
        bm_ref = _record(
            all_responses,
            "bench.refused",
            sess.benchmark_stage_a_vs_stage_b(
                syn_panel,
                purpose_mode="SpeculativeDisplacementTargeting",
            ),
        )
        assert_(
            "bench.firewall: SpeculativeDisplacementTargeting refused cleanly",
            bm_ref["ok"] is False and bm_ref["admitted"] is False and bm_ref["methods"] == [],
            bm_ref,
        )

        bm_res = _record(
            all_responses,
            "bench.synthetic",
            sess.benchmark_stage_a_vs_stage_b(
                syn_panel,
                io_ledger=syn_io,
                stage_a_trees=[{"name": "stage_a_evolved_champion", "tree": champ["tree"]}],
                evolve_champion=False,
                window=7,
                n_surrogates=11,
                seed=20261202,
                purpose_mode="DiagnosticCascadeAudit",
            ),
        )
        by_name = {m["name"]: m for m in bm_res["methods"]}
        cats = {m["category"] for m in bm_res["methods"]}
        assert_(
            "bench.categories: all 4 benchmark categories present (StageA, CSD, Linear, StageB)",
            bm_res["ok"] is True
            and cats == {"StageA_PSR", "Classical_CSD", "Linear_Statistical", "StageB_LocalEq"},
            cats,
        )
        expected_methods = {
            "stage_a_evolved_champion",
            "csd_max_ar1",
            "csd_var_ratio",
            "csd_composite",
            "ridge_logistic_raw",
            "ridge_var1_residual",
            "stage_b_tangent_rho",
            "stage_b_tangent_nonnorm",
            "stage_b_sindy_nl_energy",
            "stage_b_sindy_residual",
            "stage_b_edmd_slow_eig",
            "stage_b_composite",
        }
        assert_(
            "bench.methods: all 12 benchmark methods reported",
            expected_methods.issubset(set(by_name.keys())),
            sorted(by_name.keys()),
        )
        sa_row = by_name["stage_a_evolved_champion"]
        assert_(
            "bench.murphy_and_sensitivities: blind_test, sensitivities (0.75/1.25), mu (0.65/0.75/0.85), Murphy valid",
            all(
                m["blind_test"]["murphy_reliability"] >= 0.0
                and m["blind_test"]["murphy_resolution"] >= 0.0
                and 0.0 <= m["blind_test"]["murphy_uncertainty"] <= 0.25 + 1e-12
                and "ur_065" in m["blind_test"]
                and "ur_075" in m["blind_test"]
                and "ur_085" in m["blind_test"]
                and "blind_theta_075" in m
                and "blind_theta_125" in m
                for m in bm_res["methods"]
            )
            and sa_row["blind_test"]["roc_auc"] > 0.60,
            sa_row["blind_test"],
        )
        assert_(
            "bench.stage_a_audit_fields: Stage A carries blind surrogate p-values, FAR_rev, C1/C2 & C3 dice",
            0.0 < sa_row["blind_p_iaaft"] <= 1.0
            and 0.0 < sa_row["blind_p_rev"] <= 1.0
            and 0.0 <= sa_row["blind_far_rev"] <= 1.0
            and -1.0 <= sa_row["blind_c1_c2_spearman"] <= 1.0
            and 0.0 <= sa_row["blind_c1_c2_dice"] <= 1.0
            and 0.0 <= sa_row["blind_c3_dice"] <= 1.0,
            sa_row,
        )
        assert_(
            "bench.linear_and_stage_b_populated: Ridge-Logistic, Ridge-VAR1, and Stage B composite evaluate blind rows",
            by_name["ridge_logistic_raw"]["blind_test"]["n_total"] > 0
            and by_name["ridge_var1_residual"]["blind_test"]["n_total"] > 0
            and by_name["stage_b_composite"]["blind_test"]["n_total"] > 0
            and by_name["csd_composite"]["blind_test"]["n_total"] > 0,
            {k: by_name[k]["blind_test"]["n_total"] for k in ("ridge_logistic_raw", "ridge_var1_residual", "stage_b_composite", "csd_composite")},
        )

    # ========================================================================
    # 6. Compiler Warning Audit (0 warnings) & Standalone OpenMP CLI Parity
    # ========================================================================
    rsp = wsl_path(pd.ENGINE.out / "includes.rsp")
    main_src = wsl_path(ROOT / "api" / "cpp" / "engines" / "psr-poverty-discovery" / "main.cpp")
    cli_src = wsl_path(ROOT / "api" / "cpp" / "engines" / "psr-poverty-discovery" / "psr_evolve_cli.cpp")

    # Strict -Wall -Wextra check on main.cpp
    r_main = subprocess.run(
        ["wsl", "--exec", "g++", "-std=c++20", "-O2", "-Wall", "-Wextra", "-fsyntax-only", f"@{rsp}", main_src],
        capture_output=True,
        text=True,
        timeout=600,
    )
    assert_(
        "compiler.main: zero errors and zero warnings under g++ -std=c++20 -O2 -Wall -Wextra",
        r_main.returncode == 0 and r_main.stderr.strip() == "",
        r_main.stderr[:500],
    )

    # Extract compact real Eurostat NUTS-2 slice (15 real regions spanning all 5 European blocks)
    # from our curated tier_a_nuts2_panel.json + real UN/WB io_textual_turning_points.json
    panel_dir = (
        ROOT
        / "knowlege-dissimulation-space"
        / "01-inquiries"
        / "2026-12-evolutionary-psr-poverty-cascade-markers"
        / "derived"
        / "panels"
    )
    tier_a_path = panel_dir / "tier_a_nuts2_panel.json"
    io_path = panel_dir / "io_textual_turning_points.json"
    assert_(
        "curated_data: tier_a_nuts2_panel.json and io_textual_turning_points.json exist",
        tier_a_path.exists() and io_path.exists(),
        str(panel_dir),
    )

    with tempfile.TemporaryDirectory(prefix="psr_cli_verify_") as td:
        tmp = Path(td)
        cli_bin = tmp / "psr_evolve_cli"

        # Compile standalone OpenMP psr_evolve_cli with -O3 -fopenmp -Wall -Wextra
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
                f"@{rsp}",
                cli_src,
                "-o",
                wsl_path(cli_bin),
            ],
            capture_output=True,
            text=True,
            timeout=600,
        )
        assert_(
            "compiler.openmp_cli: zero errors and zero warnings under g++ -std=c++20 -O3 -fopenmp -Wall -Wextra",
            r_cli.returncode == 0 and r_cli.stderr.strip() == "" and cli_bin.exists(),
            r_cli.stderr[:500],
        )
        full_tier_a = json.loads(tier_a_path.read_text(encoding="utf-8"))
        # Pick 3 real NUTS-2 units from each of the 5 European blocks (15 units total)
        picked_units: list[dict[str, Any]] = []
        per_block: dict[str, int] = {}
        for u in full_tier_a["units"]:
            b = u["spatial_block"]
            if per_block.get(b, 0) < 3:
                picked_units.append(u)
                per_block[b] = per_block.get(b, 0) + 1
            if len(picked_units) >= 15:
                break
        slice_panel = dict(full_tier_a)
        slice_panel["units"] = picked_units
        slice_path = tmp / "tier_a_slice15.json"
        slice_path.write_text(json.dumps(slice_panel), encoding="utf-8")

        out_1t = tmp / "out_1t.json"
        out_4t = tmp / "out_4t.json"
        out_resumed = tmp / "out_resumed.json"
        out_refused = tmp / "out_refused.json"
        ckpt_dir = tmp / "ckpts"

        def run_cli(threads: int, out_file: Path, extra: list[str] | None = None) -> subprocess.CompletedProcess:
            cmd = [
                "wsl",
                "--exec",
                "env",
                f"OMP_NUM_THREADS={threads}",
                wsl_path(cli_bin),
                "--panel",
                wsl_path(slice_path),
                "--io-ledger",
                wsl_path(io_path),
                "--out",
                wsl_path(out_file),
                "--seeds",
                "2",
                "--seed-base",
                "20261202",
                "--generations",
                "8",
                "--pop",
                "20",
                "--b-inner",
                "7",
                "--b-final",
                "11",
                "--window",
                "7",
                "--purpose",
                "PreventiveInfrastructureSupport",
            ]
            if extra:
                cmd.extend(extra)
            return subprocess.run(cmd, capture_output=True, text=True, timeout=240)

        # Run 1: OMP_NUM_THREADS=1 uninterrupted
        rc1 = run_cli(1, out_1t)
        assert_(
            "cli.run_1t: OMP_NUM_THREADS=1 uninterrupted run succeeds on real Eurostat NUTS-2 slice",
            rc1.returncode == 0 and out_1t.exists(),
            rc1.stderr[-500:],
        )

        # Run 2: OMP_NUM_THREADS=4 uninterrupted
        rc4 = run_cli(4, out_4t)
        assert_(
            "cli.run_4t: OMP_NUM_THREADS=4 uninterrupted run succeeds on real Eurostat NUTS-2 slice",
            rc4.returncode == 0 and out_4t.exists(),
            rc4.stderr[-500:],
        )

        sha_1t = _sha256_file(out_1t)
        sha_4t = _sha256_file(out_4t)
        assert_(
            "cli.openmp_bit_exact: OMP_NUM_THREADS=1 and OMP_NUM_THREADS=4 produce bit-identical SHA-256",
            sha_1t == sha_4t,
            f"sha_1t={sha_1t} vs sha_4t={sha_4t}",
        )

        # Run 3a: Stop after generation 4 with atomic checkpointing
        rc_p1 = run_cli(
            4,
            tmp / "out_partial.json",
            ["--ckpt-dir", wsl_path(ckpt_dir), "--ckpt-every", "4", "--stop-after", "4"],
        )
        ck0 = ckpt_dir / "ckpt_seed_0.json"
        ck1 = ckpt_dir / "ckpt_seed_1.json"
        assert_(
            "cli.ckpt_save: stop-after 4 writes atomic checkpoints for both seeds",
            rc_p1.returncode == 0 and ck0.exists() and ck1.exists(),
            rc_p1.stderr[-500:],
        )

        # Run 3b: Resume from generation 4 to 8
        rc_p2 = run_cli(
            4,
            out_resumed,
            ["--ckpt-dir", wsl_path(ckpt_dir), "--ckpt-every", "4", "--resume"],
        )
        assert_(
            "cli.ckpt_resume_run: --resume from gen 4 to gen 8 succeeds",
            rc_p2.returncode == 0 and out_resumed.exists() and "resumed=yes" in rc_p2.stderr,
            rc_p2.stderr[-500:],
        )

        sha_resumed = _sha256_file(out_resumed)
        assert_(
            "cli.ckpt_resume_bit_exact: checkpoint + --resume matches uninterrupted run bit-for-bit (SHA-256)",
            sha_resumed == sha_1t,
            f"sha_resumed={sha_resumed} vs sha_1t={sha_1t}",
        )

        # Inspect real-data CLI output schema & blind benchmark contents
        cli_data = _record(all_responses, "cli.real_tier_a_slice", json.loads(out_1t.read_text(encoding="utf-8")))
        assert_(
            "cli.schema: real Eurostat NUTS-2 ledger has 2 seed runs, multi-seed summary, blind benchmark & spatial blocks",
            cli_data["ok"] is True
            and cli_data["tier"] == "tier_a_nuts2"
            and cli_data["panel_summary"]["unit_count"] == 15
            and cli_data["panel_summary"]["c3_matched_units"] > 0
            and len(cli_data["seed_runs"]) == 2
            and len(cli_data["blind_benchmark"]["methods"]) >= 12
            and len(cli_data["blind_benchmark"]["champion_per_block_blind"]) == 5,
            list(cli_data.keys()),
        )
        ms_sum = cli_data["multi_seed_summary"]
        assert_(
            "cli.multi_seed_summary: hypervolume, coverage, QD-score & top_pooled_pareto populated cleanly",
            ms_sum["hypervolume_5d"]["mean"] >= 0.0
            and ms_sum["map_elites_coverage"]["mean"] > 0.0
            and ms_sum["map_elites_qd_score"]["mean"] > 0.0
            and len(ms_sum["top_pooled_pareto"]) >= 1,
            ms_sum,
        )
        expected_eu_blocks = {
            "Northern_Nordic",
            "Western_Core",
            "Southern_Mediterranean",
            "Central_Eastern",
            "Southeastern_Balkan",
        }
        assert_(
            "cli.spatial_blocks: all 5 European blocks audited on sealed blind split",
            set(cli_data["blind_benchmark"]["champion_per_block_blind"].keys()) == expected_eu_blocks,
            list(cli_data["blind_benchmark"]["champion_per_block_blind"].keys()),
        )

        # CLI Section 3.6 refusal check
        rc_ref = subprocess.run(
            [
                "wsl",
                "--exec",
                wsl_path(cli_bin),
                "--panel",
                wsl_path(slice_path),
                "--out",
                wsl_path(out_refused),
                "--seeds",
                "1",
                "--generations",
                "2",
                "--pop",
                "8",
                "--purpose",
                "NeighborhoodRedlining",
            ],
            capture_output=True,
            text=True,
            timeout=60,
        )
        ref_data = _record(
            all_responses,
            "cli.refused_redlining",
            json.loads(out_refused.read_text(encoding="utf-8")),
        )
        assert_(
            "cli.firewall_refusal: --purpose NeighborhoodRedlining refused cleanly under Section 3.6",
            rc_ref.returncode == 0
            and ref_data["ok"] is False
            and ref_data["admitted"] is False
            and ref_data["firewall_verdict"] == "RejectedProhibitedUse",
            ref_data,
        )

    # ========================================================================
    # 7. Zero-NaN / Zero-Inf Recursive Audit Across ALL Payloads
    # ========================================================================
    non_finite_labels = [lbl for lbl, payload in all_responses if not _all_finite_json(payload)]
    assert_(
        f"json.finite_audit: 100% zero NaN/Inf across all {len(all_responses)} JSON payloads",
        len(non_finite_labels) == 0,
        non_finite_labels,
    )

    # Zero em-dash check across all newly authored ADR 0198 Tier 2-3 source files
    em_dash_targets = [
        ROOT / "api" / "cpp" / "science" / "psr_discovery.hpp",
        ROOT / "api" / "cpp" / "engines" / "psr-poverty-discovery" / "main.cpp",
        ROOT / "api" / "cpp" / "engines" / "psr-poverty-discovery" / "psr_evolve_cli.cpp",
        ROOT / "api" / "python" / "science" / "psr_discovery.py",
    ]
    em_hits = [
        str(p.relative_to(ROOT))
        for p in em_dash_targets
        if ("\u2014" in p.read_text(encoding="utf-8") or "---" in p.read_text(encoding="utf-8"))
    ]
    assert_(
        "style.zero_em_dashes: zero em dashes or triple-hyphen dashes in all Tier 2-3 source files",
        len(em_hits) == 0,
        em_hits,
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
