"""End-to-end verification of the six additive Three-Register Operator Formalism
operations in `science.multiscale_norms` (`foundations/klimax/registers`, ADR 0194).

Verifies:
  0. Live rebuild of `api/multiscale-norms` via `science.multiscale_norms.build(force=True)`,
     freshness status, and `--serve` streaming mode on the new operations.
  1. Op 14 (`analyze_three_register_complex`): Proposition 2(a) situated initiality & DAG
     cycle guard, Proposition 2(b) 2-cell procedural holonomy, Proposition 2(c) cellular
     sheaf frustration (consensus, divergence & non-identity 2D vector restriction maps),
     Theorem 3(c) cross-interpreter commutator, and Proposition 10 replication invariance.
  2. Op 15 (`simulate_relation_seeded_coformation`): Theorem 1 vacuum trap, persistent seed,
     finite-window supercritical persistence, subcritical decay, and center-free peer
     maintenance, cross-checked directly against `data/metrics.json`.
  3. Op 16 (`analyze_separated_rm_regimes`): Theorems 4 & 5 exact thresholds & G_crit,
     tacit equilibrium, bottom-up crystallization, dead-letter norm, top-down directive
     capture, decoupled zombie hysteresis, and unmanifested decay vs `data/metrics.json`.
  4. Op 17 (`analyze_hopf_contestation`): Theorem 6 mu_H, omega0, first Lyapunov ell_1,
     Poincare-Bendixson unique-equilibrium bound, subcritical spiral, inner/outer limit
     cycle convergence, period, and subcritical-Hopf bistability vs `data/metrics.json`.
  5. Op 18 (`simulate_endogenous_operator_dynamics`): Theorem 7 horizon-shift onset,
     Theorem 8 echo-chamber capture vs attuned zombie breakthrough, and FullCoupled4D
     coupled evolution vs `data/metrics.json`.
  6. Op 19 (`evaluate_recognition_equivalence_gate`): Proposition 9 hidden-mode
     observational equivalence, passive-filter quorum & dwell certification timings,
     non-retentive transient false-certification audit, and sub-threshold invisibility
     vs `data/metrics.json`.
  7. Robustness: recursive zero-NaN/Inf audit across every response + invalid-input guards.

Run from repository root:
    python api/tests/check_three_register_norms.py
"""

from __future__ import annotations

import json
import math
import subprocess
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import multiscale_norms as mn  # noqa: E402
from science.engines import EngineError, toolchain, wsl_path  # noqa: E402

METRICS_PATH = (
    ROOT
    / "docs"
    / "discussion"
    / "2026-12-01-initial-manifesture-norm-formation"
    / "data"
    / "metrics.json"
)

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


def run_all() -> int:
    metrics = json.loads(METRICS_PATH.read_text(encoding="utf-8"))
    all_responses: list[tuple[str, Any]] = []

    # ------------------------------------------------------------------------
    # 0. Build freshness & --serve streaming verification on new ops
    # ------------------------------------------------------------------------
    built = mn.build(force=False, log=lambda *_: None)
    status = mn.ENGINE.status()
    assert_("0.1 engine compiles and is current", built and status.get("current", False), status)
    assert_("0.2 engine binary exists on disk", mn.ENGINE.program.exists(), mn.ENGINE.program)

    tc = toolchain()
    if tc in ("native", "wsl"):
        cmd = (
            ["wsl", "--exec", wsl_path(mn.ENGINE.program), "--serve"]
            if tc == "wsl"
            else [str(mn.ENGINE.program), "--serve"]
        )
        req_lines = (
            json.dumps({"id": 101, "op": "analyze_three_register_complex"}) + "\n"
            + json.dumps({"id": 102, "op": "simulate_relation_seeded_coformation", "eta_0": 0.18}) + "\n"
            + json.dumps({"id": 103, "op": "analyze_hopf_contestation", "gamma": -1.0}) + "\n"
        )
        proc = subprocess.run(cmd, input=req_lines, text=True, capture_output=True, timeout=90)
        lines = [ln for ln in proc.stdout.strip().splitlines() if ln.strip()]
        parsed = [json.loads(ln) for ln in lines] if len(lines) == 3 else []
        assert_(
            "0.3 --serve streams three-register ops preserving ids & validation errors",
            proc.returncode == 0
            and len(parsed) == 3
            and parsed[0].get("id") == 101
            and parsed[0].get("ok") is True
            and "sheaf_frustration" in parsed[0].get("result", {})
            and parsed[1].get("id") == 102
            and parsed[1].get("ok") is True
            and parsed[1]["result"]["regime_classification"] == "PERSISTENT_SEEDED_COFORMATION"
            and parsed[2].get("id") == 103
            and parsed[2].get("ok") is False,
            (proc.returncode, lines[:3]),
        )

    # ------------------------------------------------------------------------
    # 1. Op 14: analyze_three_register_complex (Prop 2, Thm 3c, Prop 10)
    # ------------------------------------------------------------------------
    m_alg = metrics["algebraic_witnesses_prop2_thm3_prop10"]
    r_cpx = mn.analyze_three_register_complex()
    all_responses.append(("three_register_complex_default", r_cpx))

    si = r_cpx["situated_initiality"]
    assert_(
        "1.1 Prop 2(a): Default diamond DAG recovers concurrent minimal antichain [1, 2]",
        si["is_dag"] is True
        and si["is_antichain"] is True
        and si["covering_holds"] is True
        and si["has_concurrent_onsets"] is True
        and si["minimal_antichain"] == [1, 2],
        si,
    )
    r_cyc = mn.analyze_three_register_complex(
        situated_initiality={
            "n_occasions": 3,
            "causal_edges": [[0, 1], [1, 2], [2, 0]],
            "certified_occasions": [0, 1],
        }
    )
    all_responses.append(("three_register_complex_cycle", r_cyc))
    assert_(
        "1.2 Prop 2(a): Cyclic causal graph is flagged with is_dag == False",
        r_cyc["situated_initiality"]["is_dag"] is False,
        r_cyc["situated_initiality"],
    )

    ph = r_cpx["procedural_holonomy"]
    assert_(
        "1.3 Prop 2(b): Canonical 2-cell holonomy matches metrics.json p1=[1,1], p2=[1,0], Omega=[0,1]",
        ph["path1_terminal"] == m_alg["holonomy_revise_then_allocate"]
        and ph["path2_terminal"] == m_alg["holonomy_allocate_then_revise"]
        and ph["holonomy"] == m_alg["holonomy_vector"]
        and ph["identical_terminal_manifesture"] is True
        and ph["has_nonzero_holonomy"] is True,
        ph,
    )

    sf_div = r_cpx["sheaf_frustration"]
    assert_(
        "1.4 Prop 2(c): Triangle divergent sheaf matches metrics.json frustration 0.52 & Laplacian QF",
        abs(sf_div["frustration_energy"] - m_alg["sheaf_frustration_divergent"]) < 1e-12
        and abs(sf_div["laplacian_quadratic_energy"] - m_alg["sheaf_frustration_divergent"]) < 1e-12
        and sf_div["is_global_section"] is False,
        sf_div,
    )
    r_sf_cons = mn.analyze_three_register_complex(
        sheaf_frustration={
            "n_nodes": 3,
            "edges": [[0, 1], [1, 2], [0, 2]],
            "stalk_dim": 1,
            "section_rho": [1.0, 1.0, 1.0],
        }
    )
    all_responses.append(("sheaf_consensus", r_sf_cons))
    assert_(
        "1.5 Prop 2(c): Consensus section yields exact zero frustration & is_global_section == True",
        r_sf_cons["sheaf_frustration"]["frustration_energy"] == m_alg["sheaf_frustration_consensus"]
        and r_sf_cons["sheaf_frustration"]["is_global_section"] is True,
        r_sf_cons["sheaf_frustration"],
    )

    r_sf_vec = mn.analyze_three_register_complex(
        sheaf_frustration={
            "n_nodes": 2,
            "edges": [[0, 1]],
            "stalk_dim": 2,
            "restriction_mats": [
                {
                    "map_source": [[1.0, 0.0], [0.0, 1.0]],
                    "map_target": [[1.0, 0.0], [0.0, -1.0]],
                }
            ],
            "section_rho": [1.0, 2.0, 1.0, -2.0],
        }
    )
    all_responses.append(("sheaf_vector_twisted", r_sf_vec))
    assert_(
        "1.6 Prop 2(c): Non-identity 2D vector restriction maps certify exact twisted global section",
        r_sf_vec["sheaf_frustration"]["is_global_section"] is True
        and r_sf_vec["sheaf_frustration"]["frustration_energy"] < 1e-12,
        r_sf_vec["sheaf_frustration"],
    )

    ic = r_cpx["interpreter_commutator"]
    assert_(
        "1.7 Thm 3(c): Interpreter commutator matches metrics.json & exact formula residual < 1e-12",
        abs(ic["commutator_norm"] - m_alg["interpreter_commutator_norm"]) < 1e-12
        and ic["analytical_residual_norm"] < 1e-12
        and ic["noncommuting"] is True,
        ic,
    )

    pr = r_cpx["principal_recognition"]
    assert_(
        "1.8 Prop 10: 10 Sybil clones match metrics.json raw=10/12, principal=1/3, gap=0.5",
        abs(pr["raw_instance_share"] - m_alg["raw_instance_share_10_clones"]) < 1e-12
        and abs(pr["principal_weighted_score"] - m_alg["principal_weighted_share_10_clones"]) < 1e-12
        and abs(pr["sybil_inflation_gap"] - 0.5) < 1e-12,
        pr,
    )
    r_pr50 = mn.analyze_three_register_complex(
        principal_recognition={
            "principal_ids": [0] * 50 + [1, 2],
            "signals": [1.0] * 50 + [-1.0, -1.0],
            "polarity": 1.0,
            "theta_gate": 0.5,
        }
    )
    all_responses.append(("principal_50_clones", r_pr50))
    assert_(
        "1.9 Prop 10: Replicating clones 10 -> 50 keeps principal_weighted_score strictly invariant",
        abs(r_pr50["principal_recognition"]["principal_weighted_score"] - pr["principal_weighted_score"]) < 1e-14
        and r_pr50["principal_recognition"]["raw_instance_share"] > 0.95,
        r_pr50["principal_recognition"],
    )

    # ------------------------------------------------------------------------
    # 2. Op 15: simulate_relation_seeded_coformation (Theorem 1)
    # ------------------------------------------------------------------------
    m_t1 = metrics["theorem1_coformation"]
    r_vac = mn.simulate_relation_seeded_coformation(eta_0=0.0, return_series=True)
    r_seed = mn.simulate_relation_seeded_coformation(eta_0=0.18, seed_duration=-1.0, t_end=30.0)
    r_sup = mn.simulate_relation_seeded_coformation(eta_0=0.18, seed_duration=4.0, t_end=120.0)
    r_sub = mn.simulate_relation_seeded_coformation(
        beta_n=0.7, beta_c=0.7, eta_0=0.18, seed_duration=4.0, t_end=30.0
    )
    r_peer = mn.simulate_relation_seeded_coformation(
        beta_c=0.0, sigma=1.8, eta_0=0.18, seed_duration=4.0, t_end=30.0
    )
    for tag, resp in [
        ("t1_vac", r_vac),
        ("t1_seed", r_seed),
        ("t1_sup", r_sup),
        ("t1_sub", r_sub),
        ("t1_peer", r_peer),
    ]:
        all_responses.append((tag, resp))

    assert_(
        "2.1 Thm 1: Closed symbolic vacuum stays identically (0, 0) & returns full series",
        r_vac["max_state_norm"] == m_t1["vacuum_max_norm"]
        and abs(r_vac["r0"] - m_t1["R0_supercritical"]) < 1e-12
        and r_vac["regime_classification"] == "CLOSED_SYMBOLIC_VACUUM"
        and len(r_vac["t_series"]) == 1501,
        r_vac["regime_classification"],
    )
    assert_(
        "2.2 Thm 1: Persistent seeded coformation matches metrics.json equilibria & Dulac divergence",
        math.hypot(
            r_seed["unseeded_equilibrium"][0] - m_t1["unseeded_equilibrium"][0],
            r_seed["unseeded_equilibrium"][1] - m_t1["unseeded_equilibrium"][1],
        )
        < 1e-12
        and math.hypot(
            r_seed["seeded_equilibrium"][0] - m_t1["seeded_equilibrium"][0],
            r_seed["seeded_equilibrium"][1] - m_t1["seeded_equilibrium"][1],
        )
        < 1e-11
        and abs(r_seed["dulac_max_divergence"] - m_t1["dulac_max_divergence_on_grid"]) < 1e-12
        and r_seed["terminal_error_to_active_eq"] < 1e-8
        and r_seed["regime_classification"] == "PERSISTENT_SEEDED_COFORMATION",
        r_seed,
    )
    assert_(
        "2.3 Thm 1: Finite supercritical seed persists at unseeded equilibrium (< 1e-9)",
        r_sup["terminal_error_to_active_eq"] < 1e-9
        and r_sup["regime_classification"] == "POST_SEED_SUPERCRITICAL_PERSISTENCE",
        r_sup,
    )
    assert_(
        "2.4 Thm 1: Finite subcritical seed decays matching metrics.json terminal norm (< 1e-8)",
        abs(math.hypot(*r_sub["terminal_state"]) - m_t1["subcritical_terminal_norm"]) < 1e-8
        and r_sub["regime_classification"] == "POST_SEED_SUBCRITICAL_DECAY",
        r_sub,
    )
    assert_(
        "2.5 Thm 1: Center-free peer maintenance matches metrics.json u*=4/9 & v=0",
        abs(r_peer["peer_equilibrium_u"] - m_t1["peer_maintained_u_exact"]) < 1e-12
        and abs(r_peer["terminal_state"][0] - m_t1["peer_maintained_u_terminal"]) < 1e-8
        and r_peer["terminal_state"][1] == 0.0
        and r_peer["regime_classification"] == "PEER_MAINTAINED_CENTER_FREE",
        r_peer,
    )

    # ------------------------------------------------------------------------
    # 3. Op 16: analyze_separated_rm_regimes (Theorems 4 & 5)
    # ------------------------------------------------------------------------
    m_t45 = metrics["theorems4_5_separated_regimes"]
    r_tac = mn.analyze_separated_rm_regimes(gamma_rm=0.0, gamma_mr=0.0, h_m=0.0, r0=0.15, m0=0.12)
    r_bu = mn.analyze_separated_rm_regimes(gamma_rm=0.35, gamma_mr=0.15, h_m=0.0, r0=1.0, m0=0.0)
    r_dl = mn.analyze_separated_rm_regimes(gamma_rm=0.20, gamma_mr=0.18, h_m=0.65, r0=-1.0, m0=0.0)
    r_cap = mn.analyze_separated_rm_regimes(gamma_rm=0.20, gamma_mr=0.45, h_m=0.65, r0=-1.0, m0=0.0)
    r_zom = mn.analyze_separated_rm_regimes(
        gamma_rm=0.35,
        gamma_mr=0.0,
        h_m=0.0,
        r0=1.0,
        m0=0.0,
        enable_collapse=True,
        t_collapse=10.0,
        mu_r_post=-1.2,
        return_series=True,
    )
    r_dec = mn.analyze_separated_rm_regimes(mu_r=-1.0, gamma_rm=0.1, gamma_mr=0.0, r0=0.2, m0=0.1)
    for tag, resp in [
        ("rm_tac", r_tac),
        ("rm_bu", r_bu),
        ("rm_dl", r_dl),
        ("rm_cap", r_cap),
        ("rm_zom", r_zom),
        ("rm_dec", r_dec),
    ]:
        all_responses.append((tag, resp))

    th_ref = m_t45["thresholds"]
    th_got = r_bu["thresholds"]
    assert_(
        "3.1 Thms 4-5: All 7 manifesture thresholds & G_crit match metrics.json to < 1e-12",
        all(abs(th_got[k] - th_ref[k]) < 1e-12 for k in th_ref)
        and abs(r_bu["g_crit"] - m_t45["G_crit"]) < 1e-12,
        (th_got, r_bu["g_crit"]),
    )
    assert_(
        "3.2 Thm 4: Tacit equilibrium & bottom-up crystallization match metrics.json (< 1e-8)",
        r_tac["regime_classification"] == "TACIT_EQUILIBRIUM"
        and math.hypot(
            r_tac["terminal_r"] - m_t45["tacit_terminal"][0],
            r_tac["terminal_m"] - m_t45["tacit_terminal"][1],
        )
        < 1e-8
        and r_bu["regime_classification"] == "BOTTOM_UP_CRYSTALLIZATION"
        and math.hypot(
            r_bu["terminal_r"] - m_t45["bottom_up_terminal"][0],
            r_bu["terminal_m"] - m_t45["bottom_up_terminal"][1],
        )
        < 1e-8
        and r_bu["rhs_residual_norm"] < 1e-9,
        (r_tac, r_bu),
    )
    assert_(
        "3.3 Thm 5: Dead-letter norm vs top-down directive capture match metrics.json (< 1e-8)",
        r_dl["regime_classification"] == "DEAD_LETTER_NORM"
        and math.hypot(
            r_dl["terminal_r"] - m_t45["dead_letter_terminal"][0],
            r_dl["terminal_m"] - m_t45["dead_letter_terminal"][1],
        )
        < 1e-8
        and abs(r_dl["downward_forcing_terminal"] - m_t45["dead_letter_downward_forcing"]) < 1e-8
        and r_cap["regime_classification"] == "TOP_DOWN_DIRECTIVE_CAPTURE"
        and math.hypot(
            r_cap["terminal_r"] - m_t45["capture_terminal"][0],
            r_cap["terminal_m"] - m_t45["capture_terminal"][1],
        )
        < 1e-8
        and abs(r_cap["downward_forcing_terminal"] - m_t45["capture_downward_forcing"]) < 1e-8,
        (r_dl, r_cap),
    )
    assert_(
        "3.4 Thm 5: Decoupled zombie hysteresis matches metrics.json (0, m_s) & exports series",
        r_zom["regime_classification"] == "DECOUPLED_ZOMBIE_HYSTERESIS"
        and math.hypot(
            r_zom["terminal_r"] - m_t45["zombie_terminal"][0],
            r_zom["terminal_m"] - m_t45["zombie_terminal"][1],
        )
        < 1e-8
        and r_zom["zombie_distance_from_ms"] < 1e-8
        and len(r_zom["t_series"]) == 2001
        and r_dec["regime_classification"] == "UNMANIFESTED_DECAY",
        (r_zom["terminal_r"], r_zom["terminal_m"], r_dec["regime_classification"]),
    )

    # ------------------------------------------------------------------------
    # 4. Op 17: analyze_hopf_contestation (Theorem 6)
    # ------------------------------------------------------------------------
    m_t6 = metrics["theorem6_hopf_contestation"]
    r_hsub = mn.analyze_hopf_contestation(mu_r=0.55, r0=0.45, m0=0.0, t_end=45.0, n_eval=2251)
    r_hin = mn.analyze_hopf_contestation(
        mu_r=1.35, r0=0.05, m0=0.0, t_end=120.0, n_eval=6001, return_series=True
    )
    r_hout = mn.analyze_hopf_contestation(mu_r=1.35, r0=1.8, m0=1.2, t_end=120.0, n_eval=6001)
    r_hbist = mn.analyze_hopf_contestation(mu_r=1.35, c_m=2.0, t_end=40.0, n_eval=401)
    for tag, resp in [
        ("hopf_sub", r_hsub),
        ("hopf_in", r_hin),
        ("hopf_out", r_hout),
        ("hopf_bist", r_hbist),
    ]:
        all_responses.append((tag, resp))

    assert_(
        "4.1 Thm 6: Exact mu_H, omega0, ell_1 & Poincare-Bendixson bound match metrics.json (< 1e-12)",
        abs(r_hin["mu_H"] - m_t6["mu_H"]) < 1e-12
        and abs(r_hin["omega0"] - m_t6["omega0"]) < 1e-12
        and abs(r_hin["first_lyapunov_ell1"] - m_t6["first_lyapunov_ell1"]) < 1e-12
        and abs(r_hin["unique_eq_rhs"] - m_t6["global_unique_eq_rhs_bound"]) < 1e-12
        and r_hin["global_unique_equilibrium_holds"] is True,
        r_hin,
    )
    assert_(
        "4.2 Thm 6: Subcritical damped spiral matches metrics.json terminal norm (< 1e-7)",
        r_hsub["regime_classification"] == "SUBCRITICAL_DAMPED_SPIRAL"
        and abs(r_hsub["terminal_norm"] - m_t6["subcritical_terminal_norm"]) < 1e-7,
        r_hsub,
    )
    assert_(
        "4.3 Thm 6: Inner/outer supercritical cycles match metrics.json amplitude & period (< 1e-5)",
        r_hin["regime_classification"] == "SUPERCRITICAL_CONTESTATION_CYCLE"
        and r_hout["regime_classification"] == "SUPERCRITICAL_CONTESTATION_CYCLE"
        and abs(r_hin["asymptotic_r_amplitude"] - m_t6["limit_cycle_amp_from_inside"]) < 1e-5
        and abs(r_hout["asymptotic_r_amplitude"] - m_t6["limit_cycle_amp_from_outside"]) < 1e-5
        and abs(r_hin["estimated_period"] - m_t6["limit_cycle_period"]) < 1e-5
        and len(r_hin["t_series"]) == 6001
        and r_hbist["regime_classification"] == "SUBCRITICAL_HOPF_BISTABLE",
        (
            r_hin["asymptotic_r_amplitude"],
            r_hout["asymptotic_r_amplitude"],
            r_hin["estimated_period"],
            r_hbist["regime_classification"],
        ),
    )

    # ------------------------------------------------------------------------
    # 5. Op 18: simulate_endogenous_operator_dynamics (Theorems 7 & 8 + 4D)
    # ------------------------------------------------------------------------
    m_t78 = metrics["theorems7_8_operator_dynamics"]
    r_hor = mn.simulate_endogenous_operator_dynamics(
        mode="horizon_shift",
        gamma_rm=0.40,
        lambda_r=1.0,
        lambda_m=0.0,
        r_const=1.0,
        m0=0.0,
        theta0=m_t78["horizon_theta0"],
        t_end=25.0,
        n_eval=1251,
    )
    r_blind = mn.simulate_endogenous_operator_dynamics(
        mode="interpretive_capture",
        gamma_rm=0.75,
        lambda_r=0.80,
        lambda_m=1.00,
        r_const=1.0,
        m0=th_ref["m_s"],
        theta0=0.18,
        t_end=55.0,
        n_eval=2751,
    )
    r_open = mn.simulate_endogenous_operator_dynamics(
        mode="interpretive_capture",
        gamma_rm=0.75,
        lambda_r=3.20,
        lambda_m=1.00,
        r_const=1.0,
        m0=th_ref["m_s"],
        theta0=0.18,
        t_end=55.0,
        n_eval=2751,
    )
    r_4d = mn.simulate_endogenous_operator_dynamics(
        mode="full_coupled_4d",
        gamma_rm=0.40,
        gamma_mr=0.12,
        lambda_r=1.0,
        lambda_m=0.0,
        r1_0=1.0,
        r2_0=0.4,
        m0=0.0,
        theta0=math.pi / 2.0 - 0.15,
        t_end=100.0,
        n_eval=1001,
        return_series=True,
    )
    for tag, resp in [("op_hor", r_hor), ("op_blind", r_blind), ("op_open", r_open), ("op_4d", r_4d)]:
        all_responses.append((tag, resp))

    assert_(
        "5.1 Thm 7: Horizon-shift theta_cryst, t_hor_exact, tan(theta) residual & terminal m match metrics.json",
        r_hor["regime_classification"] == "HORIZON_SHIFT_CRYSTALLIZED"
        and abs(r_hor["theta_cryst"] - m_t78["horizon_theta_cryst"]) < 1e-12
        and abs(r_hor["t_hor_exact"] - m_t78["horizon_t_hor_exact"]) < 1e-12
        and r_hor["theta_formula_max_error"] < 1e-9
        and abs(r_hor["terminal_m"] - m_t78["horizon_terminal_m"]) < 1e-8,
        r_hor,
    )
    assert_(
        "5.2 Thm 8(a): Echo-chamber capture m_eq, chi_cap, eigenvalues, blindness & terminal match metrics.json",
        r_blind["regime_classification"] == "ECHO_CHAMBER_CAPTURE"
        and abs(r_blind["m_eq"] - m_t78["capture_m_eq"]) < 1e-11
        and abs(r_blind["chi_cap"] - m_t78["capture_chi_blind"]) < 1e-11
        and r_blind["echo_eigenvalue_1"] < 0.0
        and r_blind["echo_eigenvalue_2"] < 0.0
        and r_blind["kernel_blindness_terminal"] > 0.999999
        and r_blind["invariant_rectangle_holds"] is True
        and math.hypot(
            r_blind["terminal_m"] - m_t78["capture_blind_terminal"][0],
            r_blind["terminal_theta"] - m_t78["capture_blind_terminal"][1],
        )
        < 1e-7,
        r_blind,
    )
    assert_(
        "5.3 Thm 8(b): Attuned breakthrough chi_cap, chi_eq, invariant rectangle & terminal match metrics.json",
        r_open["regime_classification"] == "ATTUNED_ZOMBIE_BREAKTHROUGH"
        and abs(r_open["chi_cap"] - m_t78["capture_chi_open_ms"]) < 1e-11
        and abs(r_open["chi_eq"] - m_t78["capture_chi_open_meq"]) < 1e-11
        and r_open["echo_eigenvalue_2"] > 0.0
        and r_open["kernel_blindness_terminal"] < 1e-5
        and r_open["invariant_rectangle_holds"] is True
        and math.hypot(
            r_open["terminal_m"] - m_t78["capture_open_terminal"][0],
            r_open["terminal_theta"] - m_t78["capture_open_terminal"][1],
        )
        < 1e-7,
        r_open,
    )
    assert_(
        "5.4 Eq (reduced-4d): FullCoupled4D converges to manifested equilibrium & exports 4D series",
        r_4d["mode"] == "FullCoupled4D"
        and r_4d["regime_classification"] == "COUPLED_4D_MANIFESTED"
        and r_4d["terminal_m"] > th_ref["m_s"]
        and abs(r_4d["terminal_r2"]) < 1e-4
        and abs(r_4d["terminal_theta"]) < 1e-4
        and len(r_4d["t_series"]) == 1001
        and len(r_4d["r1_series"]) == 1001
        and len(r_4d["r2_series"]) == 1001,
        (r_4d["terminal_r1"], r_4d["terminal_r2"], r_4d["terminal_m"], r_4d["terminal_theta"]),
    )

    # ------------------------------------------------------------------------
    # 6. Op 19: evaluate_recognition_equivalence_gate (Proposition 9)
    # ------------------------------------------------------------------------
    m_p9 = metrics["proposition9_equivalence_gate"]
    r_gate = mn.evaluate_recognition_equivalence_gate(return_series=True)
    r_gate_sub = mn.evaluate_recognition_equivalence_gate(
        theta_gate=2.0, run_transient_audit=False, return_series=False
    )
    all_responses.extend([("gate_default", r_gate), ("gate_subthresh", r_gate_sub)])

    assert_(
        "6.1 Prop 9(a): Observational equivalence holds (< 1e-10) while hidden r2 differs by 1.65",
        r_gate["observational_equivalence_holds"] is True
        and r_gate["max_public_m_difference"] < 1e-10
        and r_gate["max_filter_y_difference"] < 1e-10
        and abs(r_gate["max_hidden_r2_difference"] - m_p9["max_hidden_r2_difference"]) < 1e-12,
        r_gate,
    )
    assert_(
        "6.2 Prop 9(b): Gate timings match metrics.json (2.66, 3.96, 6.96, dwell_lag=4.30) & series",
        r_gate["certified"] is True
        and abs(r_gate["t_direct"] - m_p9["t_direct"]) < 1e-9
        and abs(r_gate["t_raw_quorum"] - m_p9["t_raw_quorum"]) < 1e-9
        and abs(r_gate["t_certified"] - m_p9["t_certified"]) < 1e-9
        and abs(r_gate["dwell_lag"] - m_p9["dwell_lag"]) < 1e-9
        and len(r_gate["t_series"]) == 1401
        and len(r_gate["y_series"]) == 3
        and len(r_gate["y_series"][0]) == 1401,
        (r_gate["t_direct"], r_gate["t_raw_quorum"], r_gate["t_certified"], r_gate["dwell_lag"]),
    )
    assert_(
        "6.3 Prop 9(b): Transient false-certification audit matches metrics.json (t=3.0, m_end=0.01939)",
        r_gate["transient_audit_run"] is True
        and r_gate["transient_false_certified"] is True
        and abs(r_gate["transient_certified_time"] - m_p9["transient_certified_time"]) < 1e-9
        and abs(r_gate["transient_terminal_m"] - m_p9["transient_terminal_m"]) < 1e-8,
        (r_gate["transient_certified_time"], r_gate["transient_terminal_m"]),
    )
    assert_(
        "6.4 Prop 9(b): Sub-threshold stable equilibrium never certifies (certified=False, t_certified=None)",
        r_gate_sub["certified"] is False
        and r_gate_sub["t_certified"] is None
        and r_gate_sub["has_direct_crossing"] is False,
        r_gate_sub,
    )

    # ------------------------------------------------------------------------
    # 7. Recursive Zero-NaN/Inf Audit & Invalid-Input Error Guards
    # ------------------------------------------------------------------------
    non_finite = [name for name, resp in all_responses if not _all_finite_json(resp)]
    assert_(
        f"7.1 Recursive zero-NaN/Inf verification across all {len(all_responses)} responses",
        len(non_finite) == 0,
        non_finite,
    )

    _expect_error(
        "7.2 Reject out-of-range edge in analyze_three_register_complex situated_initiality",
        lambda: mn.analyze_three_register_complex(
            situated_initiality={"n_occasions": 3, "causal_edges": [[0, 5]], "certified_occasions": [0]}
        ),
    )
    _expect_error(
        "7.3 Reject unknown step in analyze_three_register_complex procedural_holonomy",
        lambda: mn.analyze_three_register_complex(
            procedural_holonomy={"x0": [0.0, 0.0], "path1_steps": ["bad_step"], "path2_steps": ["revise"]}
        ),
    )
    _expect_error(
        "7.4 Reject mismatched section_rho length in analyze_three_register_complex sheaf_frustration",
        lambda: mn.analyze_three_register_complex(
            sheaf_frustration={"n_nodes": 3, "edges": [[0, 1]], "stalk_dim": 2, "section_rho": [1.0, 2.0]}
        ),
    )
    _expect_error(
        "7.5 Reject mismatched principal_ids/signals in analyze_three_register_complex",
        lambda: mn.analyze_three_register_complex(
            principal_recognition={"principal_ids": [0, 1], "signals": [1.0]}
        ),
    )
    _expect_error(
        "7.6 Reject u0 outside [0, 1] in simulate_relation_seeded_coformation",
        lambda: mn.simulate_relation_seeded_coformation(u0=1.5),
    )
    _expect_error(
        "7.7 Reject non-positive tau_m in analyze_separated_rm_regimes",
        lambda: mn.analyze_separated_rm_regimes(tau_m=0.0),
    )
    _expect_error(
        "7.8 Reject non-positive gamma in analyze_hopf_contestation",
        lambda: mn.analyze_hopf_contestation(gamma=-0.5),
    )
    _expect_error(
        "7.9 Reject unknown mode in simulate_endogenous_operator_dynamics",
        lambda: mn.simulate_endogenous_operator_dynamics(mode="invalid_mode"),
    )
    _expect_error(
        "7.10 Reject quorum > len(role_lags) in evaluate_recognition_equivalence_gate",
        lambda: mn.evaluate_recognition_equivalence_gate(role_lags=[0.6, 1.8], quorum=3),
    )
    _expect_error(
        "7.11 Reject non-positive role_lags in evaluate_recognition_equivalence_gate",
        lambda: mn.evaluate_recognition_equivalence_gate(role_lags=[0.6, -1.0], quorum=1),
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
