"""Comprehensive API verification suite for ADR 0197:
`klimax::cycles`, `climate::cascades`, `climate::rtipping`,
`climate::attribution`, and `climate::adaptation`.

Verifies:
  - All 6 new `science.climate_dynamics` operations (13-18) via both single-shot
    `ask()` and persistent `--serve` `session()`
  - Both new domain-agnostic `science.multiscale_norms` operations (20-21)
  - Exact mathematical invariants across all five C++20 modules
  - Neutrality Declaration s3.6 Care-Ethics Firewall enforcement (refusing all
    four prohibited ranking purpose modes cleanly)
  - Bit-exact determinism across repeated calls
  - Strict invalid/NaN/Inf rejection without breaking `--serve` sessions
  - Recursive zero-NaN / zero-Inf audit over every returned JSON payload

Run from repository root:
    python api/tests/check_snowball_and_climate_ext.py
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path
from typing import Any

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import climate_dynamics as cd  # noqa: E402
from science import multiscale_norms as mn  # noqa: E402
from science.engines import EngineError  # noqa: E402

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


def _make_spiral_data(
    n_turns: int = 6,
    pts_per_turn: int = 32,
    growth_per_turn: float = 1.0,
    damage_per_turn: float = 0.60,
) -> tuple[list[list[float]], list[float]]:
    n = n_turns * pts_per_turn + 1
    X: list[list[float]] = []
    D: list[float] = []
    for k in range(n):
        turn = k / float(pts_per_turn)
        theta = 2.0 * math.pi * turn
        r = growth_per_turn ** turn
        X.append([r * math.cos(theta), r * math.sin(theta)])
        D.append(damage_per_turn * turn)
    return X, D


def run_all() -> int:
    all_responses: list[tuple[str, Any]] = []

    # ========================================================================
    # 0. Engine Freshness & Single-Shot vs. Persistent --serve Session Parity
    # ========================================================================
    assert_("build: api/climate-dynamics is built and current", cd.build(log=lambda *_: None))
    assert_("build: api/multiscale-norms is built and current", mn.build(log=lambda *_: None))

    tri_edges = [
        {"from": 0, "to": 1, "weight": 1.0},
        {"from": 1, "to": 2, "weight": 1.5},
        {"from": 2, "to": 0, "weight": 2.0},
    ]
    res_single = _record(
        all_responses,
        "cd.ask.detect_snowball_cycles.circulation",
        cd.ask(
            "detect_snowball_cycles",
            mode="circulation",
            n_vertices=3,
            edges=tri_edges,
            two_cells=[[0, 1, 2]],
        ),
    )

    with cd.session() as sess:
        res_sess = _record(
            all_responses,
            "sess.detect_snowball_cycles.circulation",
            sess.detect_snowball_cycles(
                mode="circulation",
                n_vertices=3,
                edges=tri_edges,
                two_cells=[[0, 1, 2]],
            ),
        )
        assert_(
            "parity: single-shot ask() matches persistent --serve session() bit-for-bit",
            res_single == res_sess,
            f"diff single vs session",
        )

        # ====================================================================
        # 1. detect_snowball_cycles (klimax::cycles)
        # ====================================================================

        # 1a. Exact gradient 1-form null C(gamma) == 0
        phi = [0.4, -1.2, 2.5, 0.9]
        grad_edges = [
            {"from": 0, "to": 1, "weight": phi[1] - phi[0]},
            {"from": 1, "to": 2, "weight": phi[2] - phi[1]},
            {"from": 2, "to": 3, "weight": phi[3] - phi[2]},
            {"from": 3, "to": 0, "weight": phi[0] - phi[3]},
            {"from": 0, "to": 2, "weight": phi[2] - phi[0]},
        ]
        grad_rep = _record(
            all_responses,
            "cycles.circulation.gradient_null",
            sess.detect_snowball_cycles(mode="circulation", n_vertices=4, edges=grad_edges),
        )
        assert_(
            "cycles.circulation: exact gradient 1-form has C(gamma)==0 and zero non_gradient_norm",
            grad_rep["ok"]
            and abs(grad_rep["max_circulation"]) < 1e-12
            and grad_rep["non_gradient_norm"] < 1e-12
            and grad_rep["n_snowball_cycles"] == 0
            and grad_rep["orthogonality_residual"] < 1e-12,
            grad_rep,
        )

        # 1b. Non-conservative triangle: exact circulation, Pythagorean split, 2-cell Stokes curl
        w_sq = res_sess["total_omega_norm"] ** 2
        pyth_err = abs(w_sq - (res_sess["gradient_norm"] ** 2 + res_sess["non_gradient_norm"] ** 2))
        assert_(
            "cycles.circulation: non-conservative triangle has C=4.5, Stokes curl=4.5, exact HH split",
            res_sess["ok"]
            and abs(res_sess["max_circulation"] - 4.5) < 1e-12
            and res_sess["n_snowball_cycles"] == 1
            and pyth_err < 1e-12
            and res_sess["orthogonality_residual"] < 1e-12
            and len(res_sess["two_cell_curls"]) == 1
            and abs(res_sess["two_cell_curls"][0]["stokes_curl"] - 4.5) < 1e-12,
            f"max_circ={res_sess['max_circulation']} pyth_err={pyth_err}",
        )

        # 1c. Gauge invariance under adding exact gradient dPsi
        psi = [1.7, -0.8, 3.1]
        shifted_edges = [
            {"from": e["from"], "to": e["to"], "weight": e["weight"] + (psi[e["to"]] - psi[e["from"]])}
            for e in tri_edges
        ]
        shifted_rep = _record(
            all_responses,
            "cycles.circulation.gauge_invariance",
            sess.detect_snowball_cycles(mode="circulation", n_vertices=3, edges=shifted_edges),
        )
        assert_(
            "cycles.circulation: adding exact gradient dPsi preserves non_gradient_norm & circulation",
            abs(shifted_rep["non_gradient_norm"] - res_sess["non_gradient_norm"]) < 1e-12
            and abs(shifted_rep["max_circulation"] - res_sess["max_circulation"]) < 1e-12,
            f"ng diff={abs(shifted_rep['non_gradient_norm'] - res_sess['non_gradient_norm'])}",
        )

        # 1d. Non-Hermitian holonomy: normal scaled rotation loop
        ang = math.pi / 4.0
        scale_r = 1.1
        rot_edge = [
            [scale_r * math.cos(ang), -scale_r * math.sin(ang)],
            [scale_r * math.sin(ang), scale_r * math.cos(ang)],
        ]
        hol_rot = _record(
            all_responses,
            "cycles.holonomy.scaled_rotation",
            sess.detect_snowball_cycles(
                mode="holonomy",
                dim=2,
                edges=[rot_edge, rot_edge, rot_edge],
                cycle_period=3.0,
            ),
        )
        assert_(
            "cycles.holonomy: normal 2D scaled rotation matches rho=1.1^3, |phase|=3pi/4, Petermann=1",
            hol_rot["ok"]
            and abs(hol_rot["spectral_radius"] - (scale_r ** 3)) < 1e-11
            and abs(abs(hol_rot["monodromy_phase"]) - 3.0 * math.pi / 4.0) < 1e-11
            and abs(hol_rot["petermann_factor"] - 1.0) < 1e-11
            and hol_rot["normality_defect"] < 1e-12
            and hol_rot["is_exponential_snowball"] is True,
            hol_rot,
        )

        # 1e. Gauge-invariant Pancharatnam-Berry phase on Bloch-sphere octant triangle
        # Projectors onto |0>, (|0>+|1>)/sqrt(2), (|0>+i|1>)/sqrt(2) give exact PB phase = +pi/4
        def _proj(v0: complex, v1: complex, twist: float = 0.0) -> dict[str, list[float]]:
            ph = complex(math.cos(twist), math.sin(twist))
            mat = [
                ph * v0 * v0.conjugate(),
                ph * v0 * v1.conjugate(),
                ph * v1 * v0.conjugate(),
                ph * v1 * v1.conjugate(),
            ]
            return {"real_data": [z.real for z in mat], "imag_data": [z.imag for z in mat]}

        s2 = 1.0 / math.sqrt(2.0)
        pb_base = _record(
            all_responses,
            "cycles.holonomy.pancharatnam_base",
            sess.detect_snowball_cycles(
                mode="holonomy",
                dim=2,
                edges=[_proj(1.0 + 0j, 0.0 + 0j), _proj(s2 + 0j, s2 + 0j), _proj(s2 + 0j, 1j * s2)],
            ),
        )
        pb_twisted = _record(
            all_responses,
            "cycles.holonomy.pancharatnam_twisted",
            sess.detect_snowball_cycles(
                mode="holonomy",
                dim=2,
                edges=[
                    _proj(1.0 + 0j, 0.0 + 0j, 0.7),
                    _proj(s2 + 0j, s2 + 0j, -1.9),
                    _proj(s2 + 0j, 1j * s2, 2.3),
                ],
            ),
        )
        assert_(
            "cycles.holonomy: Bloch octant Pancharatnam-Berry phase == +pi/4 and U(1) gauge-invariant",
            pb_base["pancharatnam_well_defined"]
            and abs(pb_base["pancharatnam_phase"] - math.pi / 4.0) < 1e-11
            and abs(pb_twisted["pancharatnam_phase"] - pb_base["pancharatnam_phase"]) < 1e-12
            and abs(pb_base["pancharatnam_visibility"] - 1.0 / (2.0 * math.sqrt(2.0))) < 1e-11,
            f"pb={pb_base['pancharatnam_phase']} twisted={pb_twisted['pancharatnam_phase']}",
        )

        # 1f. Near-exceptional-point non-normal shear loop (rho < 1 yet transient_snowball_risk == True)
        hol_ep = _record(
            all_responses,
            "cycles.holonomy.nonnormal_transient",
            sess.detect_snowball_cycles(
                mode="holonomy",
                dim=2,
                edges=[[[0.87, 3.8], [0.0, 0.85]]],
                max_transient_powers=24,
                transient_surge_threshold=1.5,
            ),
        )
        assert_(
            "cycles.holonomy: near-EP non-normal loop triggers Petermann > 10 & transient_snowball_risk despite rho < 1",
            hol_ep["ok"]
            and hol_ep["spectral_radius"] < 1.0
            and hol_ep["is_exponential_snowball"] is False
            and hol_ep["petermann_factor"] > 10.0
            and hol_ep["near_exceptional_point"] is True
            and hol_ep["transient_snowball_risk"] is True
            and hol_ep["max_transient_norm"] > 5.0,
            hol_ep,
        )

        # 1g. Schnakenberg detailed balance vs. driven ratchet
        rates_db = [
            [0.0, 2.0, 1.0],
            [1.0, 0.0, 3.0],
            [1.0, 6.0, 0.0],
        ]
        sch_db = _record(
            all_responses,
            "cycles.schnakenberg.detailed_balance",
            sess.detect_snowball_cycles(mode="schnakenberg", rates=rates_db),
        )
        assert_(
            "cycles.schnakenberg: Kolmogorov detailed-balance chain has zero affinity, EPR & DB violation",
            sch_db["ok"]
            and sch_db["satisfies_detailed_balance"] is True
            and sch_db["detailed_balance_violation"] < 1e-12
            and sch_db["max_abs_affinity"] < 1e-12
            and sch_db["total_entropy_production_rate"] < 1e-12,
            sch_db,
        )

        rates_driven = [
            [0.0, 6.0, 1.0],
            [1.0, 0.0, 5.0],
            [2.0, 1.0, 0.0],
        ]
        sch_dr = _record(
            all_responses,
            "cycles.schnakenberg.driven_ratchet",
            sess.detect_snowball_cycles(mode="schnakenberg", rates=rates_driven),
        )
        assert_(
            "cycles.schnakenberg: driven 3-state ratchet has exact affinity log(60) and Sigma_tot == J*A",
            sch_dr["ok"]
            and sch_dr["satisfies_detailed_balance"] is False
            and abs(sch_dr["max_abs_affinity"] - math.log(60.0)) < 1e-11
            and sch_dr["total_entropy_production_rate"] > 0.1
            and sch_dr["schnakenberg_identity_residual"] < 1e-12
            and len(sch_dr["cycles"]) == 1
            and sch_dr["cycles"][0]["is_driven_ratchet"] is True,
            sch_dr,
        )

        # 1h. Early-intervention minimal cycle-cutting (shared hub edge)
        hub_edges = [
            {"from": 0, "to": 1, "gain": 1.4, "damage_weight": 0.5, "intervention_cost": 2.0},  # shared hub
            {"from": 1, "to": 2, "gain": 1.2, "damage_weight": 0.4, "intervention_cost": 1.8},
            {"from": 2, "to": 0, "gain": 1.1, "damage_weight": 0.3, "intervention_cost": 1.8},
            {"from": 1, "to": 3, "gain": 1.2, "damage_weight": 0.4, "intervention_cost": 1.8},
            {"from": 3, "to": 0, "gain": 1.1, "damage_weight": 0.3, "intervention_cost": 1.8},
        ]
        int_rep = _record(
            all_responses,
            "cycles.intervention.hub_cut",
            sess.detect_snowball_cycles(
                mode="intervention",
                n_vertices=4,
                edges=hub_edges,
                target_gain_threshold=0.95,
                intervention_time=4.0,
                time_to_irreversibility=10.0,
            ),
        )
        assert_(
            "cycles.intervention: shared hub edge ranks #1 and is sole optimal cut with FeasibleBeforeIrreversibility",
            int_rep["ok"]
            and int_rep["all_cycles_stabilized"] is True
            and int_rep["n_snowball_cycles_before"] == 2
            and int_rep["n_snowball_cycles_after"] == 0
            and int_rep["selected_edge_indices"] == [0]
            and abs(int_rep["total_intervention_cost"] - 2.0) < 1e-12
            and int_rep["ranked_edges"][0]["edge_index"] == 0
            and int_rep["ranked_edges"][0]["snowball_cycle_participation"] == 2
            and int_rep["feasibility"] == "FeasibleBeforeIrreversibility"
            and abs(int_rep["runway_margin"] - 6.0) < 1e-12,
            int_rep,
        )

        int_late = _record(
            all_responses,
            "cycles.intervention.insufficient_runway",
            sess.detect_snowball_cycles(
                mode="intervention",
                n_vertices=4,
                edges=hub_edges,
                intervention_time=12.0,
                time_to_irreversibility=10.0,
            ),
        )
        assert_(
            "cycles.intervention: intervention_time >= T_crit reports InsufficientRunway",
            int_late["feasibility"] == "InsufficientRunway" and int_late["runway_margin"] < 0.0,
            int_late,
        )

        # 1i. Combined mode="all" & cross-engine parity with science.multiscale_norms
        all_req = {
            "mode": "all",
            "circulation": {"n_vertices": 3, "edges": tri_edges},
            "holonomy": {"dim": 2, "edges": [rot_edge, rot_edge, rot_edge], "cycle_period": 3.0},
            "schnakenberg": {"rates": rates_driven},
            "intervention": {"n_vertices": 4, "edges": hub_edges},
        }
        cd_all = _record(all_responses, "cd.detect_snowball_cycles.all", sess.detect_snowball_cycles(**all_req))
        mn_all = _record(all_responses, "mn.detect_snowball_cycles.all", mn.detect_snowball_cycles(**all_req))
        assert_(
            "cycles.all: mode='all' returns all 4 sub-reports and multiscale_norms matches climate_dynamics bit-for-bit",
            cd_all["ok"]
            and set(("circulation", "holonomy", "schnakenberg", "intervention")).issubset(cd_all.keys())
            and cd_all == mn_all,
            "mismatch between climate_dynamics and multiscale_norms detect_snowball_cycles",
        )

        # ====================================================================
        # 2. analyze_trajectory_snowball (klimax::cycles)
        # ====================================================================

        # 2a. Collinear 1D drift -> exact zero Levy area & ReversibleOrNull
        X_col = [[float(k) * 0.1, float(k) * 0.2] for k in range(64)]
        D_col = [0.0] * 64
        tr_col = _record(
            all_responses,
            "traj.collinear",
            sess.analyze_trajectory_snowball(X_col, D_col, n_surrogates=100, seed=42),
        )
        assert_(
            "traj: collinear 1D drift has zero Levy area and ReversibleOrNull verdict",
            tr_col["ok"]
            and tr_col["circulation_frobenius"] < 1e-12
            and tr_col["verdict"] == "ReversibleOrNull"
            and tr_col["time_to_irreversibility"] is None,
            tr_col,
        )

        # 2b. Reversible closed ellipse (zero secular damage) -> OscillatoryNoRatchet
        X_ell, D_ell = _make_spiral_data(n_turns=6, pts_per_turn=32, growth_per_turn=1.0, damage_per_turn=0.0)
        tr_ell = _record(
            all_responses,
            "traj.ellipse",
            sess.analyze_trajectory_snowball(X_ell, D_ell, dt=0.5, n_surrogates=200, seed=101),
        )
        assert_(
            "traj: reversible closed ellipse detects loops with zero secular drift -> OscillatoryNoRatchet",
            tr_ell["ok"]
            and tr_ell["n_loops"] >= 4
            and tr_ell["p_value_circulation"] <= 0.05
            and abs(tr_ell["mean_loop_damage_delta"]) < 1e-9
            and tr_ell["verdict"] == "OscillatoryNoRatchet"
            and tr_ell["time_to_irreversibility"] is None,
            tr_ell,
        )

        # 2c. Exact time-reversal antisymmetry of Levy area tensor
        tr_ell_rev = _record(
            all_responses,
            "traj.ellipse_reversed",
            sess.analyze_trajectory_snowball(list(reversed(X_ell)), list(reversed(D_ell)), dt=0.5, n_surrogates=50, seed=101),
        )
        assert_(
            "traj: exact time-reversal antisymmetry A_01(X^rev) == -A_01(X)",
            abs(tr_ell_rev["levy_area_matrix"][0][1] + tr_ell["levy_area_matrix"][0][1]) < 1e-11,
            f"fwd={tr_ell['levy_area_matrix'][0][1]} rev={tr_ell_rev['levy_area_matrix'][0][1]}",
        )

        # 2d. Snowball ratchet spiral -> ConfirmedSnowballRatchet + exact T_crit lead time
        X_sb, D_sb = _make_spiral_data(n_turns=6, pts_per_turn=32, growth_per_turn=1.0, damage_per_turn=0.60)
        # Current terminal damage is 6 * 0.60 = 3.60; set D_crit = 6.60 => 5 cycles remaining, T_crit = 5 * (32*0.5) = 80
        tr_sb = _record(
            all_responses,
            "traj.snowball_spiral",
            sess.analyze_trajectory_snowball(
                X_sb, D_sb, dt=0.5, n_surrogates=250, seed=777, damage_threshold=6.60
            ),
        )
        assert_(
            "traj: snowball ratchet spiral -> ConfirmedSnowballRatchet, 12*pi winding & accurate T_crit",
            tr_sb["ok"]
            and tr_sb["verdict"] == "ConfirmedSnowballRatchet"
            and tr_sb["p_value_circulation"] <= 0.05
            and tr_sb["p_value_secular_drift"] <= 0.05
            and abs(tr_sb["dominant_winding_angle"] - 12.0 * math.pi) < 0.1
            and abs(tr_sb["mean_loop_damage_delta"] - 0.60) < 0.06
            and tr_sb["has_finite_lead_time"] is True
            and tr_sb["remaining_cycles_to_crit"] is not None
            and abs(tr_sb["remaining_cycles_to_crit"] - 5.0) < 0.6
            and tr_sb["time_to_irreversibility"] is not None
            and abs(tr_sb["time_to_irreversibility"] - 80.0) < 6.0,
            tr_sb,
        )

        # 2e. Already-exceeded D_crit -> already_irreversible == True and T_crit == 0
        tr_irrev = _record(
            all_responses,
            "traj.already_irreversible",
            sess.analyze_trajectory_snowball(
                X_sb, D_sb, dt=0.5, n_surrogates=50, seed=777, damage_threshold=2.0
            ),
        )
        assert_(
            "traj: already-exceeded D_crit reports already_irreversible=True & T_crit==0",
            tr_irrev["already_irreversible"] is True
            and tr_irrev["time_to_irreversibility"] == 0.0
            and tr_irrev["remaining_cycles_to_crit"] == 0.0,
            tr_irrev,
        )

        # 2f. Cross-engine parity with science.multiscale_norms.analyze_trajectory_snowball
        mn_sb = _record(
            all_responses,
            "mn.traj.snowball_spiral",
            mn.analyze_trajectory_snowball(
                X_sb, D_sb, dt=0.5, n_surrogates=250, seed=777, damage_threshold=6.60
            ),
        )
        assert_(
            "traj: multiscale_norms.analyze_trajectory_snowball matches climate_dynamics bit-for-bit",
            mn_sb == tr_sb,
            "mismatch between climate_dynamics and multiscale_norms analyze_trajectory_snowball",
        )

        # ====================================================================
        # 3. analyze_tipping_cascades (climate::cascades + klimax::cycles)
        # ====================================================================
        cas_all = _record(
            all_responses,
            "cascades.earth6.all",
            sess.analyze_tipping_cascades(
                mode="all",
                preset="earth_system_6",
                forcing={
                    "profile": "linear_ramp",
                    "T_start_C": 0.0,
                    "T_peak_C": 2.5,
                    "t_peak_yr": 100.0,
                    "t_end_yr": 1500.0,
                    "dt_yr": 2.0,
                },
            ),
        )
        assert_(
            "cascades: earth_system_6 preset runs domino, simulate & snowball_loops with 6 elements & 12 couplings",
            cas_all["ok"]
            and cas_all["n_elements"] == 6
            and cas_all["n_couplings"] == 12
            and cas_all["element_ids"] == ["GIS", "WAIS", "AMOC", "AMAZ", "PERM", "MONS"],
            cas_all.get("element_ids"),
        )

        amoc_dom = next(e for e in cas_all["domino"]["elements"] if e["id"] == "AMOC")
        assert_(
            "cascades.domino: AMOC coupled threshold is significantly lowered by GIS/WAIS domino shift",
            amoc_dom["bracketed"]
            and amoc_dom["T_crit_coupled_C"] < amoc_dom["T_crit_isolated_C"]
            and amoc_dom["domino_shift_C"] < -0.3
            and cas_all["domino"]["max_destabilizing_shift_C"] < -0.3,
            amoc_dom,
        )

        assert_(
            "cascades.simulate: 2.5 C linear ramp triggers multi-element domino cascade",
            cas_all["simulation"]["ok"]
            and cas_all["simulation"]["avalanche_size"] >= 3
            and cas_all["simulation"]["initiator_id"] in ("GIS", "WAIS", "PERM"),
            cas_all["simulation"],
        )

        loops = cas_all["snowball_loops"]
        assert_(
            "cascades.loops: live klimax::cycles detects reinforcing Earth-system loop, Petermann & intervention",
            loops["ok"]
            and loops["has_dominant_loop"] is True
            and len(loops["dominant_loop_ids"]) >= 2
            and loops["dominant_loop_gain"] > 0.0
            and loops["dominant_loop_petermann"] >= 1.0
            and loops["circulation"]["n_snowball_cycles"] >= 1
            and loops["intervention"]["ok"] is True
            and loops["highest_leverage_coupling_index"] >= 0,
            {k: loops[k] for k in ("has_dominant_loop", "dominant_loop_ids", "dominant_loop_gain", "dominant_loop_petermann")},
        )

        # Overshoot rescue vs. sustained warming
        cas_sustained = _record(
            all_responses,
            "cascades.sustained",
            sess.analyze_tipping_cascades(
                mode="simulate",
                preset="earth_system_6",
                forcing={
                    "profile": "constant",
                    "T_peak_C": 2.2,
                    "t_end_yr": 1500.0,
                    "dt_yr": 2.0,
                },
            ),
        )
        cas_rescue = _record(
            all_responses,
            "cascades.overshoot_rescue",
            sess.analyze_tipping_cascades(
                mode="simulate",
                preset="earth_system_6",
                forcing={
                    "profile": "overshoot_and_decline",
                    "T_start_C": 0.0,
                    "T_peak_C": 2.2,
                    "T_final_C": 0.8,
                    "t_peak_yr": 40.0,
                    "t_dwell_yr": 10.0,
                    "t_return_yr": 80.0,
                    "t_end_yr": 1500.0,
                    "dt_yr": 2.0,
                },
            ),
        )
        assert_(
            "cascades.overshoot: rapid overshoot-and-decline rescues slow elements vs. sustained 2.2 C",
            cas_rescue["simulation"]["avalanche_size"] < cas_sustained["simulation"]["avalanche_size"],
            f"rescue={cas_rescue['simulation']['avalanche_size']} sustained={cas_sustained['simulation']['avalanche_size']}",
        )

        # Custom 3-element tipping network
        cas_custom = _record(
            all_responses,
            "cascades.custom_3elem",
            sess.analyze_tipping_cascades(
                mode="all",
                preset="custom",
                elements=[
                    {"id": "A", "T_crit_C": 1.5, "tau_yr": 50.0},
                    {"id": "B", "T_crit_C": 3.0, "tau_yr": 40.0},
                    {"id": "C", "T_crit_C": 3.5, "tau_yr": 60.0},
                ],
                couplings=[
                    {"from": 0, "to": 1, "strength": 0.35, "intervention_cost": 1.5},
                    {"from": 1, "to": 2, "strength": 0.35, "intervention_cost": 2.0},
                    {"from": 2, "to": 0, "strength": 0.25, "intervention_cost": 2.5},
                ],
                forcing={"profile": "linear_ramp", "T_peak_C": 2.0, "t_peak_yr": 50.0, "t_end_yr": 800.0},
            ),
        )
        assert_(
            "cascades.custom: custom 3-element cycle lowers domino thresholds & identifies A->B->C loop",
            cas_custom["ok"]
            and cas_custom["n_elements"] == 3
            and cas_custom["domino"]["elements"][1]["domino_shift_C"] < -0.2
            and cas_custom["snowball_loops"]["has_dominant_loop"] is True,
            cas_custom["domino"],
        )

        # ====================================================================
        # 4. analyze_rate_induced_tipping (climate::rtipping, all 4 models)
        # ====================================================================

        # 4a. CompostBomb critical rate, safe, near-threshold, and tipped regimes
        cb_crit = _record(
            all_responses,
            "rtipping.compost_bomb.crit",
            sess.analyze_rate_induced_tipping(model="compost_bomb", mode="critical_rate"),
        )
        r_cb = cb_crit["r_crit"]
        assert_(
            "rtipping.compost_bomb: finite r_crit found with zero_static_bifurcation_verified=True",
            cb_crit["ok"]
            and cb_crit["has_critical_rate"] is True
            and cb_crit["zero_static_bifurcation_verified"] is True
            and r_cb is not None
            and r_cb > 0.0
            and cb_crit["relative_bracket_width"] < 1e-5,
            cb_crit,
        )

        cb_safe = _record(
            all_responses,
            "rtipping.compost_bomb.safe",
            sess.analyze_rate_induced_tipping(model="compost_bomb", ramp_rate=0.5 * r_cb),
        )
        cb_near = _record(
            all_responses,
            "rtipping.compost_bomb.near",
            sess.analyze_rate_induced_tipping(model="compost_bomb", ramp_rate=0.9 * r_cb),
        )
        cb_tip = _record(
            all_responses,
            "rtipping.compost_bomb.tipped",
            sess.analyze_rate_induced_tipping(model="compost_bomb", ramp_rate=1.4 * r_cb, return_series=True),
        )
        assert_(
            "rtipping.compost_bomb: SafeTracking (0.5x), NearRateThreshold (0.9x), RateTipped (1.4x) with escape_time",
            cb_safe["status"] == "SafeTracking"
            and cb_safe["tipped"] is False
            and cb_safe["escape_time"] is None
            and cb_near["status"] == "NearRateThreshold"
            and 0.8 <= cb_near["safety_margin"] < 1.0
            and cb_tip["status"] == "RateTipped"
            and cb_tip["tipped"] is True
            and cb_tip["escape_time"] is not None
            and cb_tip["escape_time"] > 0.0
            and abs(cb_tip["max_safe_forcing_rate"] - 0.8 * r_cb) < 1e-4
            and len(cb_tip["t"]) > 10,
            f"safe={cb_safe['status']} near={cb_near['status']} tip={cb_tip['status']} t_esc={cb_tip['escape_time']}",
        )

        # 4b. ShiftedDoubleWell exact infinite-ramp analytical comparison
        dw_rep = _record(
            all_responses,
            "rtipping.shifted_double_well",
            sess.analyze_rate_induced_tipping(
                model="shifted_double_well",
                ramp_rate=0.25,
                lambda_start=0.0,
                lambda_end=10.0,
                dw_tau=1.0,
                dw_mu0=0.0,
            ),
        )
        exact_dw = math.sqrt(4.0 / 27.0)
        assert_(
            "rtipping.shifted_double_well: zero static bifurcation & numerical r_crit matches sqrt(4/27)",
            dw_rep["ok"]
            and dw_rep["zero_static_bifurcation_verified"] is True
            and abs(dw_rep["r_crit_exact"] - exact_dw) < 1e-12
            and abs(dw_rep["r_crit"] - exact_dw) / exact_dw < 0.02
            and dw_rep["status"] == "SafeTracking",
            dw_rep,
        )

        # 4c. ShiftedQuadraticBasin exact transcendental r_crit & steady tracking lag
        qb_rep = _record(
            all_responses,
            "rtipping.shifted_quadratic_basin",
            sess.analyze_rate_induced_tipping(
                model="shifted_quadratic_basin",
                ramp_rate=0.30,
                lambda_start=0.0,
                lambda_end=4.0,
                qb_tau=1.0,
                qb_alpha=0.5,
            ),
        )
        assert_(
            "rtipping.shifted_quadratic_basin: numerical r_crit matches exact transcendental formula & steady lag",
            qb_rep["ok"]
            and qb_rep["zero_static_bifurcation_verified"] is True
            and qb_rep["r_crit"] is not None
            and qb_rep["r_crit_exact"] is not None
            and abs(qb_rep["r_crit"] - qb_rep["r_crit_exact"]) / qb_rep["r_crit_exact"] < 1e-3
            and qb_rep["steady_lag_exact"] is not None
            and abs(qb_rep["peak_pullback_lag"] - qb_rep["steady_lag_exact"]) < 1e-2,
            qb_rep,
        )

        # 4d. ShiftedQuadraticBasin sub-threshold span -> r_crit == None (finite_or_null!)
        qb_inf = _record(
            all_responses,
            "rtipping.shifted_quadratic_basin.unbounded_rcrit",
            sess.analyze_rate_induced_tipping(
                model="shifted_quadratic_basin",
                ramp_rate=2.0,
                lambda_start=0.0,
                lambda_end=1.0,  # <= 2*sqrt(0.5) ~ 1.414
                qb_tau=1.0,
                qb_alpha=0.5,
            ),
        )
        assert_(
            "rtipping.shifted_quadratic_basin: short span produces finite_or_null r_crit=None & SafeTracking",
            qb_inf["ok"]
            and qb_inf["has_critical_rate"] is False
            and qb_inf["r_crit"] is None
            and qb_inf["max_safe_forcing_rate"] is None
            and qb_inf["status"] == "SafeTracking",
            qb_inf,
        )

        # 4e. AmocRateRamp zero-bifurcation pure rate-induced AMOC collapse
        amoc_crit = _record(
            all_responses,
            "rtipping.amoc.crit",
            sess.analyze_rate_induced_tipping(model="amoc_rate_ramp", mode="critical_rate"),
        )
        r_amoc = amoc_crit["r_crit"]
        amoc_slow = _record(
            all_responses,
            "rtipping.amoc.slow",
            sess.analyze_rate_induced_tipping(model="amoc_rate_ramp", ramp_rate=0.4 * r_amoc),
        )
        amoc_fast = _record(
            all_responses,
            "rtipping.amoc.fast",
            sess.analyze_rate_induced_tipping(model="amoc_rate_ramp", ramp_rate=1.6 * r_amoc),
        )
        assert_(
            "rtipping.amoc_rate_ramp: zero static bifurcation, slow tracks ON branch, fast collapses AMOC",
            amoc_crit["zero_static_bifurcation_verified"] is True
            and r_amoc is not None
            and r_amoc > 0.0
            and amoc_slow["status"] == "SafeTracking"
            and amoc_slow["tipped"] is False
            and amoc_fast["status"] == "RateTipped"
            and amoc_fast["tipped"] is True
            and amoc_fast["escape_time"] is not None,
            f"r_amoc={r_amoc} slow={amoc_slow['status']} fast={amoc_fast['status']}",
        )

        # ====================================================================
        # 5. attribute_climate_fingerprint (climate::attribution)
        # ====================================================================
        rng = np.random.default_rng(20261202)
        p_dim = 16
        # High-dimensional rank-deficient control ensemble (N_ctl = 10 < p = 16)
        ctl_low_n = rng.normal(0.0, 0.35, size=(10, p_dim))
        cov_rep = _record(
            all_responses,
            "attr.covariance.rank_deficient",
            sess.attribute_climate_fingerprint(
                mode="covariance",
                control_samples=ctl_low_n,
                return_matrices=True,
            ),
        )
        assert_(
            "attribution.covariance: Ledoit-Wolf shrinkage makes N_ctl < p strictly SPD with finite cond",
            cov_rep["ok"]
            and cov_rep["p"] == p_dim
            and cov_rep["rank_empirical"] < p_dim
            and cov_rep["strictly_spd"] is True
            and 0.0 < cov_rep["shrinkage_intensity"] <= 1.0
            and cov_rep["condition_number"] is not None
            and cov_rep["effective_dof"] > 1.0,
            {k: cov_rep[k] for k in ("rank_empirical", "strictly_spd", "shrinkage_intensity", "condition_number")},
        )

        # Two-signal optimal fingerprinting (ANT + NAT) with realistic control covariance
        ctl_full = rng.normal(0.0, 0.20, size=(80, p_dim))
        idx_vec = np.linspace(-1.0, 1.0, p_dim)
        x_ant = 1.2 + 0.9 * idx_vec
        x_nat = 0.7 * np.cos(math.pi * idx_vec)
        eps_obs = rng.normal(0.0, 0.18, size=p_dim)
        y_obs = 1.0 * x_ant + 0.85 * x_nat + eps_obs

        fp_rep = _record(
            all_responses,
            "attr.fingerprint.two_signal",
            sess.attribute_climate_fingerprint(
                mode="fingerprint",
                y_obs=y_obs,
                signal_columns=[x_ant, x_nat],
                control_samples=ctl_full,
                ensemble_sizes=[20.0, 20.0],
                signal_names=["ANT", "NAT"],
                return_whitened=True,
            ),
        )
        assert_(
            "attribution.fingerprint: GLS & TLS detect & attribute ANT with consistent chi-square residuals",
            fp_rep["ok"]
            and fp_rep["n_signals"] == 2
            and fp_rep["residual_dof"] == p_dim - 2
            and fp_rep["gls_results"][0]["signal_name"] == "ANT"
            and fp_rep["gls_results"][0]["verdict"] == "DetectedAndAttributed"
            and fp_rep["tls_results"][0]["verdict"] == "DetectedAndAttributed"
            and fp_rep["gls_residual_consistent"] is True
            and fp_rep["tls_residual_consistent"] is True
            and fp_rep["gls_results"][0]["beta_lo_95"] < fp_rep["gls_results"][0]["beta_lo_90"]
            and fp_rep["gls_results"][0]["beta_hi_90"] < fp_rep["gls_results"][0]["beta_hi_95"],
            {
                "gls0": fp_rep["gls_results"][0],
                "tls0": fp_rep["tls_results"][0],
                "p_gls": fp_rep["gls_residual_p_value"],
            },
        )

        # Allen-Stott TLS errors-in-variables debiasing vs. GLS attenuation bias (averaged over 25 draws)
        sigma_id = np.eye(p_dim) * (0.5 ** 2)
        x_true = np.linspace(0.4, 2.0, p_dim)
        n_m_small = 2.0
        gls_betas, tls_betas = [], []
        for trial in range(25):
            r_tr = np.random.default_rng(9000 + trial)
            x_noisy = x_true + r_tr.normal(0.0, 0.5 / math.sqrt(n_m_small), size=p_dim)
            y_noisy = 1.0 * x_true + r_tr.normal(0.0, 0.5, size=p_dim)
            res_t = sess.attribute_climate_fingerprint(
                mode="fingerprint",
                y_obs=y_noisy,
                signal_columns=[x_noisy],
                sigma0=sigma_id,
                ensemble_sizes=[n_m_small],
            )
            gls_betas.append(res_t["gls_results"][0]["beta_hat"])
            tls_betas.append(res_t["tls_results"][0]["beta_hat"])
        mean_gls = float(np.mean(gls_betas))
        mean_tls = float(np.mean(tls_betas))
        assert_(
            "attribution.tls_debiasing: Allen-Stott TLS removes GLS finite-ensemble attenuation bias",
            mean_gls < 0.98 and abs(mean_tls - 1.0) < abs(mean_gls - 1.0) and mean_tls > mean_gls,
            f"mean_gls={mean_gls:.4f} mean_tls={mean_tls:.4f}",
        )

        # Pure-noise null -> NotDetected; misspecified residual -> residual_consistent == False
        y_null = rng.normal(0.0, 0.15, size=p_dim)
        fp_null = _record(
            all_responses,
            "attr.fingerprint.null",
            sess.attribute_climate_fingerprint(
                mode="fingerprint", y_obs=y_null, signal_columns=[x_ant], sigma0=np.eye(p_dim) * 0.25
            ),
        )
        y_bad = 1.0 * x_ant + 4.0 * np.sin(3.0 * math.pi * idx_vec)
        fp_bad = _record(
            all_responses,
            "attr.fingerprint.misspecified",
            sess.attribute_climate_fingerprint(
                mode="fingerprint", y_obs=y_bad, signal_columns=[x_ant], sigma0=np.eye(p_dim) * 0.04
            ),
        )
        assert_(
            "attribution.verdicts: null noise -> NotDetected; unmodeled residual fails chi-square consistency",
            fp_null["gls_results"][0]["verdict"] == "NotDetected"
            and fp_bad["gls_residual_consistent"] is False
            and fp_bad["gls_residual_p_value"] < 0.05,
            f"null={fp_null['gls_results'][0]['verdict']} bad_p={fp_bad['gls_residual_p_value']}",
        )

        # Time of Emergence: white baseline vs. AR(1) autocorrelated baseline
        years = np.arange(1900.0, 2020.0, 1.0)
        n_yr = len(years)
        ramp = np.where(years >= 1950.0, 0.032 * (years - 1950.0), 0.0)
        r_toe = np.random.default_rng(314159)
        white = r_toe.normal(0.0, 0.20, size=n_yr)
        toe_white = _record(
            all_responses,
            "attr.toe.white",
            sess.attribute_climate_fingerprint(
                mode="toe",
                years=years,
                series=ramp + white,
                baseline_start=1900.0,
                baseline_end=1949.0,
                smoothing="loess",
            ),
        )
        assert_(
            "attribution.toe: forced warming emerges monotonically through SN1 < SN2 < SN3 (Unknown_SN3)",
            toe_white["ok"]
            and toe_white["emerged_sn1"] is True
            and toe_white["emerged_sn2"] is True
            and toe_white["emerged_sn3"] is True
            and toe_white["toe_year_sn1"] < toe_white["toe_year_sn2"] < toe_white["toe_year_sn3"]
            and toe_white["status"] == "Unknown_SN3"
            and len(toe_white["snr_series"]) == n_yr,
            {k: toe_white[k] for k in ("toe_year_sn1", "toe_year_sn2", "toe_year_sn3", "status")},
        )

        # Strongly autocorrelated AR(1) noise (phi = 0.75)
        ar1 = np.zeros(n_yr)
        innov = r_toe.normal(0.0, 0.20 * math.sqrt(1.0 - 0.75 ** 2), size=n_yr)
        for i in range(1, n_yr):
            ar1[i] = 0.75 * ar1[i - 1] + innov[i]
        toe_ar1_on = _record(
            all_responses,
            "attr.toe.ar1_on",
            sess.attribute_climate_fingerprint(
                mode="toe",
                years=years,
                series=ramp + ar1,
                baseline_start=1900.0,
                baseline_end=1949.0,
                ar1_adjustment=True,
            ),
        )
        toe_ar1_off = _record(
            all_responses,
            "attr.toe.ar1_off",
            sess.attribute_climate_fingerprint(
                mode="toe",
                years=years,
                series=ramp + ar1,
                baseline_start=1900.0,
                baseline_end=1949.0,
                ar1_adjustment=False,
            ),
        )
        assert_(
            "attribution.toe.ar1: AR(1) adjustment inflates sigma_eff and prevents false early emergence",
            toe_ar1_on["ar1_phi"] > 0.4
            and toe_ar1_on["ar1_inflation_factor"] > 1.3
            and toe_ar1_on["sigma_eff"] > toe_ar1_off["sigma_eff"]
            and (
                (not toe_ar1_on["emerged_sn2"] and toe_ar1_off["emerged_sn2"])
                or (
                    toe_ar1_on["emerged_sn2"]
                    and toe_ar1_off["emerged_sn2"]
                    and toe_ar1_on["toe_year_sn2"] > toe_ar1_off["toe_year_sn2"]
                )
            ),
            f"phi={toe_ar1_on['ar1_phi']} inf={toe_ar1_on['ar1_inflation_factor']} on={toe_ar1_on['toe_year_sn2']} off={toe_ar1_off['toe_year_sn2']}",
        )

        # Pure stationary noise -> NotEmerged with None ToE years
        toe_null = _record(
            all_responses,
            "attr.toe.not_emerged",
            sess.attribute_climate_fingerprint(
                mode="toe", years=years, series=white, baseline_start=1900.0, baseline_end=1949.0
            ),
        )
        assert_(
            "attribution.toe: pure stationary noise reports NotEmerged and None ToE years",
            toe_null["status"] == "NotEmerged"
            and toe_null["toe_year_sn1"] is None
            and toe_null["toe_year_sn2"] is None
            and toe_null["toe_year_sn3"] is None,
            toe_null["status"],
        )

        # Combined mode="both"
        attr_both = _record(
            all_responses,
            "attr.both",
            sess.attribute_climate_fingerprint(
                mode="both",
                fingerprint={"y_obs": y_obs, "signal_columns": [x_ant, x_nat], "control_samples": ctl_full},
                toe={"years": years, "series": ramp + white, "baseline_start": 1900.0, "baseline_end": 1949.0},
            ),
        )
        assert_(
            "attribution.both: combined mode returns both fingerprint and toe sub-reports cleanly",
            attr_both["ok"]
            and attr_both["mode"] == "both"
            and attr_both["fingerprint"]["ok"] is True
            and attr_both["toe"]["ok"] is True,
            attr_both.keys(),
        )

        # ====================================================================
        # 6. evaluate_adaptation_resilience (climate::adaptation + s3.6 Firewall)
        # ====================================================================

        # 6a. Timescale diagnostics & exact reduction target
        ts_lock = _record(
            all_responses,
            "adapt.timescales.lock_in",
            sess.evaluate_adaptation_resilience(
                mode="timescales",
                hazard_rate=0.05,
                phase_transition_distance=1.5,
                tau_recognition=6.0,
                tau_governance=10.0,
                tau_build=20.0,
                r_safe=0.75,
            ),
        )
        ts_fixed = _record(
            all_responses,
            "adapt.timescales.restored",
            sess.evaluate_adaptation_resilience(
                mode="timescales",
                hazard_rate=0.05,
                phase_transition_distance=1.5,
                tau_recognition=6.0,
                tau_governance=10.0,
                tau_build=20.0 - ts_lock["required_tau_reduction"],
                r_safe=0.75,
            ),
        )
        assert_(
            "adaptation.timescales: exact tau_adapt=36, tau_phase=30, R_adapt=1.2 (AdaptationLagLockIn) & exact target",
            ts_lock["ok"]
            and abs(ts_lock["tau_adapt"] - 36.0) < 1e-12
            and abs(ts_lock["tau_phase"] - 30.0) < 1e-12
            and abs(ts_lock["adaptation_lag_ratio"] - 1.2) < 1e-12
            and abs(ts_lock["tracking_deficit"] - 0.05 * 36.0) < 1e-12
            and ts_lock["regime"] == "AdaptationLagLockIn"
            and abs(ts_fixed["adaptation_lag_ratio"] - 0.75) < 1e-12,
            ts_lock,
        )

        # 6b. Multi-cycle disaster-depletion ratchet trap vs. proactive system
        trap_params = {
            "H0": 0.62,
            "hazard_rate": 0.012,
            "cycle_amplitude": 0.45,
            "cycle_period": 5.0,
            "H_prot_base": 0.35,
            "H_prot_gain": 1.20,
            "damage_exponent": 2.0,
            "tau_recognition": 6.0,
            "tau_governance": 5.0,
            "tau_build": 7.0,
            "eps_buffer": 0.06,
            "buffer_exponent": 1.6,
            "gamma_deg": 0.45,
            "B_eq": 0.72,
            "tau_recov": 20.0,
            "kappa_loss": 0.95,
            "c_inv": 0.20,
            "B_floor": 0.06,
            "A0": 0.32,
            "B0": 0.68,
            "t_end": 40.0,
            "dt": 0.05,
        }
        rat_trap = _record(
            all_responses,
            "adapt.ratchet.trap",
            sess.evaluate_adaptation_resilience(mode="ratchet", return_series=True, **trap_params),
        )
        proactive_params = dict(
            trap_params,
            tau_recognition=0.5,
            tau_governance=0.5,
            tau_build=1.0,
            B0=0.85,
            B_eq=0.90,
            tau_recov=3.0,
        )
        rat_pro = _record(
            all_responses,
            "adapt.ratchet.proactive",
            sess.evaluate_adaptation_resilience(mode="ratchet", **proactive_params),
        )
        assert_(
            "adaptation.ratchet: trapped regime hits snowball trap & buffer exhaustion; proactive escapes with much lower loss",
            rat_trap["ok"]
            and rat_trap["entered_snowball_trap"] is True
            and rat_trap["buffer_exhausted"] is True
            and rat_trap["time_to_buffer_exhaustion"] is not None
            and rat_trap["time_to_buffer_exhaustion"] > 0.0
            and rat_trap["mean_ratchet_ratio"] > 1.05
            and abs(rat_trap["levy_circulation_HB"]) > 1e-4
            and rat_pro["entered_snowball_trap"] is False
            and rat_pro["buffer_exhausted"] is False
            and rat_pro["time_to_buffer_exhaustion"] is None
            and rat_pro["total_cumulative_damage"] < 0.25 * rat_trap["total_cumulative_damage"],
            f"trap_D={rat_trap['total_cumulative_damage']} pro_D={rat_pro['total_cumulative_damage']}",
        )

        # 6c. Early-intervention counterfactual sweep escaping snowball trap
        sweep_base = dict(
            H0=0.56,
            hazard_rate=0.008,
            cycle_amplitude=0.36,
            cycle_period=5.0,
            H_prot_base=0.32,
            H_prot_gain=0.95,
            damage_exponent=2.0,
            tau_recognition=9.0,
            tau_governance=1.0,
            tau_build=1.5,
            eps_buffer=0.08,
            buffer_exponent=1.5,
            gamma_deg=0.30,
            B_eq=0.60,
            tau_recov=14.0,
            kappa_loss=0.80,
            c_inv=0.15,
            B_floor=0.08,
            A0=0.24,
            B0=0.48,
            t_end=40.0,
            dt=0.05,
        )
        sweep_rep = _record(
            all_responses,
            "adapt.sweep",
            sess.evaluate_adaptation_resilience(
                mode="sweep",
                sweep={
                    "base_params": sweep_base,
                    "tau_recognition_reductions": [0.0, 4.5, 8.5],
                    "buffer_injections": [0.0, 0.25, 0.48],
                    "buffer_eq_boost_fraction": 0.80,
                    "cost_per_year_tau_reduction": 0.05,
                    "cost_per_unit_buffer_injection": 0.45,
                    "damage_valuation_scale": 2.5,
                },
            ),
        )
        assert_(
            "adaptation.sweep: early intervention shifts system OUT of snowball trap with BCR > 1",
            sweep_rep["ok"]
            and sweep_rep["baseline"]["entered_snowball_trap"] is True
            and sweep_rep["any_escaped_snowball_trap"] is True
            and sweep_rep["best_bcr_index"] >= 0
            and sweep_rep["minimal_cost_escape_index"] >= 0
            and sweep_rep["scenarios"][sweep_rep["best_bcr_index"]]["benefit_to_cost_ratio"] > 1.0
            and sweep_rep["scenarios"][sweep_rep["minimal_cost_escape_index"]]["escaped_snowball_trap"] is True,
            {
                "base_trap": sweep_rep["baseline"]["entered_snowball_trap"],
                "escaped": sweep_rep["any_escaped_snowball_trap"],
                "best_bcr_idx": sweep_rep["best_bcr_index"],
            },
        )

        # 6d. Cross-territory ranking (admissible modes + Neutrality Declaration s3.6 firewall)
        sample_territories = [
            {
                "territory_id": "M49_NORD",
                "territory_name": "Proactive Nordic",
                "hazard_rate": 0.02,
                "phase_transition_distance": 2.0,
                "ndgain_readiness": 0.85,
                "ndgain_vulnerability": 0.20,
                "disaster_loss_rate": 0.002,
                "fiscal_buffer_ratio": 0.85,
            },
            {
                "territory_id": "M49_MID",
                "territory_name": "Moderate Coastal",
                "hazard_rate": 0.04,
                "phase_transition_distance": 1.5,
                "ndgain_readiness": 0.50,
                "ndgain_vulnerability": 0.45,
                "disaster_loss_rate": 0.015,
                "fiscal_buffer_ratio": 0.40,
            },
            {
                "territory_id": "M49_FRONT",
                "territory_name": "Frontline Atoll",
                "hazard_rate": 0.08,
                "phase_transition_distance": 1.0,
                "ndgain_readiness": 0.22,
                "ndgain_vulnerability": 0.78,
                "disaster_loss_rate": 0.065,
                "fiscal_buffer_ratio": 0.12,
            },
        ]
        rank_ok = _record(
            all_responses,
            "adapt.rank.preventive",
            sess.evaluate_adaptation_resilience(
                mode="rank",
                purpose_mode="preventive_resilience_support",
                territories=sample_territories,
            ),
        )
        assert_(
            "adaptation.rank: preventive_resilience_support admitted & ranks frontline #1, proactive last",
            rank_ok["ok"]
            and rank_ok["admitted"] is True
            and rank_ok["care_ethics_guardrail_passed"] is True
            and rank_ok["firewall_verdict"] == "Admitted"
            and rank_ok["n_territories"] == 3
            and rank_ok["ranked_territories"][0]["territory_id"] == "M49_FRONT"
            and rank_ok["ranked_territories"][0]["snowball_risk_tier"] == "CriticalSnowballTrap"
            and rank_ok["ranked_territories"][-1]["territory_id"] == "M49_NORD"
            and rank_ok["ranked_territories"][-1]["snowball_risk_tier"] == "LowProactive",
            rank_ok,
        )

        for adm_mode in ("adaptation_finance_prioritization", "diagnostic_vulnerability_audit"):
            r_adm = _record(
                all_responses,
                f"adapt.rank.{adm_mode}",
                sess.evaluate_adaptation_resilience(
                    mode="rank", purpose_mode=adm_mode, territories=sample_territories
                ),
            )
            assert_(
                f"adaptation.rank: admissible purpose '{adm_mode}' passes s3.6 guardrail",
                r_adm["ok"] and r_adm["admitted"] is True and r_adm["firewall_verdict"] == "Admitted",
                r_adm,
            )

        # ALL FOUR prohibited Neutrality Declaration s3.6 modes MUST be refused cleanly!
        for bad_mode in (
            "punitive_exclusion",
            "risk_redlining",
            "insurance_or_credit_denial",
            "coercive_risk_scoring",
        ):
            r_ref = _record(
                all_responses,
                f"adapt.rank.prohibited.{bad_mode}",
                sess.evaluate_adaptation_resilience(
                    mode="rank", purpose_mode=bad_mode, territories=sample_territories
                ),
            )
            assert_(
                f"adaptation.s3.6_firewall: prohibited mode '{bad_mode}' refused with RejectedProhibitedUse & empty rankings",
                r_ref["ok"] is False
                and r_ref["admitted"] is False
                and r_ref["care_ethics_guardrail_passed"] is False
                and r_ref["firewall_verdict"] == "RejectedProhibitedUse"
                and r_ref["ranked_territories"] == []
                and "s3.6" in r_ref["neutrality_citation"]
                and len(r_ref["refusal_reason"]) > 20,
                r_ref,
            )

        # Combined mode="all" for adaptation
        adapt_all = _record(
            all_responses,
            "adapt.all",
            sess.evaluate_adaptation_resilience(
                mode="all",
                timescales={"hazard_rate": 0.05, "phase_transition_distance": 1.5},
                ratchet=trap_params,
                sweep={"base_params": sweep_base, "tau_recognition_reductions": [0.0, 2.0], "buffer_injections": [0.0, 0.3]},
                rank={"purpose_mode": "preventive_resilience_support", "territories": sample_territories},
            ),
        )
        assert_(
            "adaptation.all: combined mode returns timescales, ratchet, sweep & rank",
            adapt_all["ok"]
            and set(("timescales", "ratchet", "sweep", "rank")).issubset(adapt_all.keys())
            and adapt_all["rank"]["admitted"] is True,
            adapt_all.keys(),
        )

        # ====================================================================
        # 7. Bit-Exact Determinism Across Repeated Calls
        # ====================================================================
        det_cyc = sess.detect_snowball_cycles(**all_req)
        det_tr = sess.analyze_trajectory_snowball(
            X_sb, D_sb, dt=0.5, n_surrogates=250, seed=777, damage_threshold=6.60
        )
        det_cas = sess.analyze_tipping_cascades(
            mode="all",
            preset="earth_system_6",
            forcing={"profile": "linear_ramp", "T_start_C": 0.0, "T_peak_C": 2.5, "t_peak_yr": 100.0, "t_end_yr": 1500.0, "dt_yr": 2.0},
        )
        det_rt = sess.analyze_rate_induced_tipping(model="compost_bomb", ramp_rate=0.5 * r_cb)
        det_fp = sess.attribute_climate_fingerprint(
            mode="fingerprint",
            y_obs=y_obs,
            signal_columns=[x_ant, x_nat],
            control_samples=ctl_full,
            ensemble_sizes=[20.0, 20.0],
            signal_names=["ANT", "NAT"],
            return_whitened=True,
        )
        det_ad = sess.evaluate_adaptation_resilience(
            mode="rank", purpose_mode="preventive_resilience_support", territories=sample_territories
        )
        assert_(
            "determinism: bit-exact repeatability across all 6 new climate_dynamics operations",
            det_cyc == cd_all
            and det_tr == tr_sb
            and det_cas == cas_all
            and det_rt == cb_safe
            and det_fp == fp_rep
            and det_ad == rank_ok,
            "non-determinism detected in climate_dynamics",
        )

        mn_det_tr = mn.analyze_trajectory_snowball(
            X_sb, D_sb, dt=0.5, n_surrogates=250, seed=777, damage_threshold=6.60
        )
        assert_(
            "determinism: bit-exact repeatability on multiscale_norms.analyze_trajectory_snowball",
            mn_det_tr == mn_sb,
            "non-determinism detected in multiscale_norms",
        )

        # ====================================================================
        # 8. Strict Invalid / NaN / Inf Rejection Without Breaking --serve
        # ====================================================================
        _expect_error(
            "guard: NaN edge weight rejected in detect_snowball_cycles",
            lambda: sess.detect_snowball_cycles(
                mode="circulation",
                n_vertices=3,
                edges=[{"from": 0, "to": 1, "weight": float("nan")}],
            ),
        )
        _expect_error(
            "guard: Inf matrix entry rejected in holonomy",
            lambda: sess.detect_snowball_cycles(
                mode="holonomy", dim=1, edges=[{"real_data": [float("inf")]}]
            ),
        )
        _expect_error(
            "guard: negative transition rate rejected in schnakenberg",
            lambda: sess.detect_snowball_cycles(
                mode="schnakenberg", rates=[[0.0, -1.0], [1.0, 0.0]]
            ),
        )
        _expect_error(
            "guard: NaN damage_threshold rejected in analyze_trajectory_snowball",
            lambda: sess.analyze_trajectory_snowball(X_sb, D_sb, damage_threshold=float("nan")),
        )
        _expect_error(
            "guard: short trajectory (N < 16) rejected in analyze_trajectory_snowball",
            lambda: sess.analyze_trajectory_snowball([[0.0, 1.0]] * 8, [0.0] * 8),
        )
        _expect_error(
            "guard: non-positive tau_yr rejected in analyze_tipping_cascades",
            lambda: sess.analyze_tipping_cascades(
                mode="simulate",
                preset="custom",
                elements=[{"id": "X", "T_crit_C": 2.0, "tau_yr": -5.0}],
            ),
        )
        _expect_error(
            "guard: unknown forcing profile rejected in analyze_tipping_cascades",
            lambda: sess.analyze_tipping_cascades(
                mode="simulate", preset="earth_system_6", forcing={"profile": "sinusoid_invalid"}
            ),
        )
        _expect_error(
            "guard: non-positive ramp_rate rejected in analyze_rate_induced_tipping",
            lambda: sess.analyze_rate_induced_tipping(model="compost_bomb", ramp_rate=-0.1),
        )
        _expect_error(
            "guard: unknown model rejected in analyze_rate_induced_tipping",
            lambda: sess.analyze_rate_induced_tipping(model="unknown_model", ramp_rate=0.2),
        )
        _expect_error(
            "guard: NaN in y_obs rejected in attribute_climate_fingerprint",
            lambda: sess.attribute_climate_fingerprint(
                mode="fingerprint",
                y_obs=[float("nan")] + [0.0] * (p_dim - 1),
                signal_columns=[x_ant],
                sigma0=np.eye(p_dim),
            ),
        )
        _expect_error(
            "guard: non-monotonic years rejected in ToE",
            lambda: sess.attribute_climate_fingerprint(
                mode="toe", years=[2000.0, 2002.0, 2001.0, 2003.0, 2004.0, 2005.0], series=[0.1, 0.2, 0.3, 0.4, 0.5, 0.6]
            ),
        )
        _expect_error(
            "guard: unknown purpose_mode rejected in evaluate_adaptation_resilience",
            lambda: sess.evaluate_adaptation_resilience(
                mode="rank", purpose_mode="not_a_real_mode", territories=sample_territories
            ),
        )
        _expect_error(
            "guard: out-of-range ndgain_readiness > 1 rejected in evaluate_adaptation_resilience",
            lambda: sess.evaluate_adaptation_resilience(
                mode="rank",
                purpose_mode="preventive_resilience_support",
                territories=[dict(sample_territories[0], ndgain_readiness=1.5)],
            ),
        )
        _expect_error(
            "guard: NaN rejected in multiscale_norms.detect_snowball_cycles",
            lambda: mn.detect_snowball_cycles(
                mode="circulation", n_vertices=2, edges=[{"from": 0, "to": 1, "weight": float("inf")}]
            ),
        )
        _expect_error(
            "guard: Inf rejected in multiscale_norms.analyze_trajectory_snowball",
            lambda: mn.analyze_trajectory_snowball(
                [[float("inf"), 0.0]] * 20, [0.0] * 20
            ),
        )

        # Verify persistent --serve session survived all errors cleanly!
        alive = _record(
            all_responses,
            "sess.post_error_health",
            sess.evaluate_adaptation_resilience(mode="timescales", hazard_rate=0.02, phase_transition_distance=2.0),
        )
        assert_(
            "session_resilience: persistent --serve session stays healthy after 13 consecutive invalid requests",
            alive["ok"] is True and alive["regime"] == "ProactiveBuffer",
            alive,
        )

    # ========================================================================
    # 9. Recursive Zero-NaN / Zero-Inf JSON Payload Audit
    # ========================================================================
    non_finite_labels = [label for label, payload in all_responses if not _all_finite_json(payload)]
    assert_(
        f"json_audit: zero NaN/Inf across all {len(all_responses)} returned JSON payloads",
        len(all_responses) >= 35 and len(non_finite_labels) == 0,
        f"non-finite in: {non_finite_labels}",
    )

    print(
        json.dumps(
            {
                "kind": "summary",
                "passed": PASSED,
                "failed": FAILED,
                "total": PASSED + FAILED,
                "payloads_audited": len(all_responses),
            }
        ),
        flush=True,
    )
    if FAILED:
        for msg in FAILURES:
            print(f"FAIL: {msg}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(run_all())
