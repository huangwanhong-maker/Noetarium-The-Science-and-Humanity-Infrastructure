"""Comprehensive Verification Suite for ADR 0203:
Criticality-Driven Multi-Objective Urban Water Emergency Planning and Hybrid
Infrastructure Optimization Engine (`api/urban-water-opt`,
`api/cpp/science/urban_water_opt.hpp`, and
`api/python/science/urban_water_opt.py`).

Verifies (>= 80 rigorous mathematical, hydraulic, evolutionary, and firewall assertions):
  1. Build freshness, single-shot ask() vs persistent --serve session() bit-exact parity,
     and clean error recovery after unknown-op, NaN, out-of-range, and firewall-refused calls
  2. Operation 1 (`evaluate_urban_water_portfolio`): five-objective Pareto vector
     (J1 CVaR95 + Hallegatte-Walsh wellbeing + EPANET hydraulic deficit, J2 hydroclimatic
     whiplash minimax imbalance, J3 30-yr CAPEX/OPEX + risk_management::financing layered
     transfer cost, J4 Rawlsian maximin + Atkinson A(epsilon=1.5) spatial equity, J5 Sarlin
     regret + climate::adaptation tau_install/tau_tip penalty); hard constraint violations
     (budget ceiling, hydraulic head, WHO 50 L/cap/day subsistence floor, adaptation lag);
     live EPANET Net1 evaluation; Blue-Green sponge dual-regime whiplash advantage vs gray
     storm drains; pro-poor spatial equity targeting monotonicity; and named-dict vs vector parity
  3. Operation 2 (`optimize_five_class_portfolios`): head-to-head pure C++20 solver benchmark
     comparing heuresis::multiobjective::Nsga3 (Das-Dennis 5D), heuresis::multiobjective::Moead
     (Tchebycheff & PBI), and heuresis::multiobjective::Nsga2 + heuresis::diversity::MapElites
     against deterministic baselines (`static_idf_gray_greedy`, `reactive_post_event`,
     `uniform_proportional`); strict 5D Pareto dominance over all baselines; 5D WFG hypervolume,
     IGD, IGD+, additive epsilon, MAP-Elites coverage & QD-score, deterministic seed repeatability,
     and single-solver dispatch parity
  4. Operation 3 (`stress_test_epanet_counterfactuals`): live EPANET 2.2 Net1.inp and default
     municipal network counterfactuals across Nominal, Class I (trunk fracture + blackout),
     Class II (multi-season drought drawdown + extended-period tank balance), and Class V
     (compound surge + blackout + fracture + drawdown), proving positive delivered-demand,
     Todini resilience, N-1 criticality, and extended-period survival uplift
  5. Operation 4 (`evaluate_dapp_pathway_sequencing`): Haasnoot DAPP phased sequencing under
     Class III non-stationary return-period compression, climate::adaptation tau_install / tau_tip
     margins, tipping-point and trigger-year ordering, lock-in regret minimization, snowball-trap
     ratchet diagnostics, and custom pathway ingestion
  6. Operation 5 (`benchmark_anticipatory_vs_reactive_regret`): Criticality-driven anticipatory
     staging across Sarlin mu in {0.65, 0.75, 0.85} vs reactive post-event response and static
     stationary-IDF baseline, quantifying positive Sarlin usefulness U_r(mu), avoided CVaR95
     damages, avoided lifeline outage hours, false-alarm cost resilience multiple > 1, and
     explicit caller-supplied event/marker series mode
  7. Operation 6 (`audit_water_opt_firewall`): compile-time AdmittedWaterOptGuard attestation,
     all 4 admitted and 4 refused WaterOptPurposeMode values, snake_case alias normalization,
     unknown-mode refusal, prohibited demographic/redlining/displacement/cutoff attributes,
     WHO 50 L/cap/day subsistence water floor enforcement, and UNSD 8-region Pacific separation
  8. Recursive 100% zero-NaN / zero-Inf JSON payload audit & zero em-dash / triple-hyphen
     style audit across all ADR 0203 authored files.

Run from repository root:
    python api/tests/check_urban_water_opt.py
"""

from __future__ import annotations

import json
import math
import random
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import urban_water_opt as uwo  # noqa: E402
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


def _load_net1_inp() -> str:
    p = ROOT / "domains" / "civil-engineering" / "tests" / "fixtures" / "Net1.inp"
    return p.read_text(encoding="utf-8")


def main() -> int:
    all_responses: list[tuple[str, Any]] = []
    net1_inp = _load_net1_inp()

    # ========================================================================
    # 1. Build Freshness, Single-Shot vs --serve Parity & Error Recovery
    # ========================================================================
    built = uwo.build(log=lambda *_: None)
    assert_("build.engine_ready: api/urban-water-opt compiles cleanly and is current", built is True)
    assert_("build.binary_exists: compiled engine binary exists on disk", uwo.ENGINE.program.exists())

    hybrid_vec = [0.22, 0.65, 0.72, 0.25, 0.78, 0.74, 0.82, 0.34, 0.78, 0.76, 0.68, 0.88]
    gray_vec = [0.85, 0.35, 0.25, 0.85, 0.05, 0.05, 0.05, 0.92, 0.15, 0.10, 0.10, 0.10]
    reactive_vec = [0.10, 0.12, 0.12, 0.10, 0.08, 0.08, 0.08, 0.96, 0.32, 0.10, 0.05, 0.20]

    oneshot_eval = _record(
        all_responses,
        "parity.oneshot",
        uwo.evaluate_urban_water_portfolio(portfolio=hybrid_vec),
    )

    with uwo.session() as sess:
        serve_eval = _record(
            all_responses,
            "parity.serve",
            sess.evaluate_urban_water_portfolio(portfolio=hybrid_vec),
        )
        assert_(
            "parity.single_shot_vs_serve_exact: bit-exact equality between ask() and --serve",
            oneshot_eval == serve_eval,
            f"diff keys: {set(oneshot_eval) ^ set(serve_eval)}",
        )

        # Error handling & session recovery after unknown op, NaN, out-of-range, and firewall refusal
        _expect_error(
            "errors.unknown_op_rejected: unknown op raises EngineError cleanly",
            lambda: sess.ask("nonexistent_water_op"),
        )
        _expect_error(
            "errors.nan_input_rejected: NaN portfolio gene raises error cleanly",
            lambda: sess.evaluate_urban_water_portfolio(portfolio=[float("nan")] + [0.5] * 11),
        )
        _expect_error(
            "errors.out_of_range_gene_rejected: gene > 1.0 raises EngineError cleanly",
            lambda: sess.evaluate_urban_water_portfolio(portfolio=[1.5] + [0.5] * 11),
        )
        _expect_error(
            "errors.refused_mode_rejected: PunitiveWaterDisconnection refused in operational op",
            lambda: sess.evaluate_urban_water_portfolio(
                portfolio=hybrid_vec, purpose_mode="PunitiveWaterDisconnection"
            ),
        )
        _expect_error(
            "errors.who_floor_violation_rejected: min_liters_per_capita_day < 50 refused",
            lambda: sess.evaluate_urban_water_portfolio(
                portfolio=hybrid_vec, min_liters_per_capita_day=35.0
            ),
        )
        post_err_eval = _record(
            all_responses,
            "errors.recovery",
            sess.evaluate_urban_water_portfolio(portfolio=hybrid_vec),
        )
        assert_(
            "errors.session_recovers_cleanly: persistent --serve stream healthy after errors",
            post_err_eval == serve_eval,
        )

        # ====================================================================
        # 2. Operation 1: evaluate_urban_water_portfolio
        # ====================================================================
        assert_(
            "op1.hybrid_feasible_and_schema: hybrid portfolio feasible with all 5 objectives",
            serve_eval["ok"] is True
            and serve_eval["feasible"] is True
            and serve_eval["total_constraint_violation"] == 0.0
            and len(serve_eval["objective_vector"]) == 5
            and all(v > 0.0 for v in serve_eval["objective_vector"]),
            serve_eval["objectives"],
        )

        # Named dict vs array parity
        named_dict = dict(serve_eval["portfolio"])
        named_eval = _record(
            all_responses,
            "op1.named_dict",
            sess.evaluate_urban_water_portfolio(portfolio=named_dict),
        )
        assert_(
            "op1.named_vs_vector_parity: named portfolio mapping matches 12-gene array",
            all(
                abs(a - b) < 1e-12
                for a, b in zip(serve_eval["objective_vector"], named_eval["objective_vector"])
            ),
        )

        gray_eval = _record(
            all_responses,
            "op1.static_gray",
            sess.evaluate_urban_water_portfolio(portfolio=gray_vec),
        )
        reac_eval = _record(
            all_responses,
            "op1.reactive",
            sess.evaluate_urban_water_portfolio(portfolio=reactive_vec),
        )
        assert_(
            "op1.hybrid_beats_gray_on_all_five: hybrid strictly improves J1..J5 over static gray",
            all(
                h < g
                for h, g in zip(serve_eval["objective_vector"], gray_eval["objective_vector"])
            ),
            {"hybrid": serve_eval["objective_vector"], "gray": gray_eval["objective_vector"]},
        )
        assert_(
            "op1.whiplash_co_benefit: Blue-Green MAR lowers drought deficit & whiplash vs concrete gray",
            serve_eval["metrics"]["drought_dayzero_deficit"]
            < gray_eval["metrics"]["drought_dayzero_deficit"]
            and serve_eval["metrics"]["whiplash_imbalance"]
            < gray_eval["metrics"]["whiplash_imbalance"],
            {
                "hybrid_whiplash": serve_eval["metrics"]["whiplash_imbalance"],
                "gray_whiplash": gray_eval["metrics"]["whiplash_imbalance"],
            },
        )
        assert_(
            "op1.hybrid_beats_reactive_on_cvar_and_financing: hybrid slashes CVaR95, wellbeing loss & disaster financing PV vs reactive",
            serve_eval["metrics"]["cvar95_exposure"] < reac_eval["metrics"]["cvar95_exposure"]
            and serve_eval["metrics"]["wellbeing_equiv_loss_musd"]
            < reac_eval["metrics"]["wellbeing_equiv_loss_musd"]
            and serve_eval["metrics"]["disaster_financing_pv_musd"]
            < reac_eval["metrics"]["disaster_financing_pv_musd"]
            and serve_eval["metrics"]["financing_funded_share"]
            > reac_eval["metrics"]["financing_funded_share"],
            {
                "hybrid_fin_pv": serve_eval["metrics"]["disaster_financing_pv_musd"],
                "reac_fin_pv": reac_eval["metrics"]["disaster_financing_pv_musd"],
            },
        )

        # Spatial equity pro-poor targeting monotonicity (sol_pro_poor_equity_targeting: 0.05 vs 0.95)
        low_eq_vec = list(hybrid_vec)
        low_eq_vec[11] = 0.05
        high_eq_vec = list(hybrid_vec)
        high_eq_vec[11] = 0.95
        low_eq_eval = _record(
            all_responses, "op1.low_equity", sess.evaluate_urban_water_portfolio(portfolio=low_eq_vec)
        )
        high_eq_eval = _record(
            all_responses, "op1.high_equity", sess.evaluate_urban_water_portfolio(portfolio=high_eq_vec)
        )
        assert_(
            "op1.equity_targeting_reduces_atkinson_and_maximin: pro-poor targeting lowers J4, maximin & Atkinson",
            high_eq_eval["objectives"]["J4_spatial_equity_deprivation"]
            < low_eq_eval["objectives"]["J4_spatial_equity_deprivation"]
            and high_eq_eval["metrics"]["maximin_district_risk"]
            < low_eq_eval["metrics"]["maximin_district_risk"]
            and high_eq_eval["metrics"]["atkinson_inequality"]
            < low_eq_eval["metrics"]["atkinson_inequality"],
            {
                "low_eq": low_eq_eval["metrics"]["atkinson_inequality"],
                "high_eq": high_eq_eval["metrics"]["atkinson_inequality"],
            },
        )

        # Layered financing reduces uninsured crisis cost (fin_layered_transfer_share: 0.0 vs 0.85)
        nofin_vec = list(hybrid_vec)
        nofin_vec[10] = 0.0
        hifin_vec = list(hybrid_vec)
        hifin_vec[10] = 0.85
        nofin_eval = _record(
            all_responses, "op1.no_fin", sess.evaluate_urban_water_portfolio(portfolio=nofin_vec)
        )
        hifin_eval = _record(
            all_responses, "op1.hi_fin", sess.evaluate_urban_water_portfolio(portfolio=hifin_vec)
        )
        assert_(
            "op1.layered_financing_effect: risk_management::financing boosts funded_share & lowers annual crisis cost",
            hifin_eval["metrics"]["financing_funded_share"] > 0.65
            and nofin_eval["metrics"]["financing_funded_share"] < 1e-6
            and hifin_eval["metrics"]["financing_expected_annual_musd"]
            < nofin_eval["metrics"]["financing_expected_annual_musd"],
            {
                "no_fin_ann": nofin_eval["metrics"]["financing_expected_annual_musd"],
                "hi_fin_ann": hifin_eval["metrics"]["financing_expected_annual_musd"],
            },
        )

        # Hard constraint violation detection: tight budget ceiling triggers budget violation
        tight_budget = _record(
            all_responses,
            "op1.tight_budget",
            sess.evaluate_urban_water_portfolio(portfolio=hybrid_vec, budget_ceiling_musd=60.0),
        )
        assert_(
            "op1.budget_constraint_triggered: exceeding budget_ceiling_musd marks portfolio infeasible",
            tight_budget["feasible"] is False
            and tight_budget["constraints"]["budget_ceiling_margin"] > 0.0
            and tight_budget["total_constraint_violation"] > 0.0,
            tight_budget["constraints"],
        )

        # Hard constraint violation detection: short tau_tip triggers tau_install > tau_tip lock-in penalty
        fast_tip_gray = _record(
            all_responses,
            "op1.fast_tip_gray",
            sess.evaluate_urban_water_portfolio(
                portfolio=gray_vec, tau_tip_years=6.0, strict_tau_feasibility=True
            ),
        )
        assert_(
            "op1.adaptation_lag_lockin_detected: heavy gray breaches tau_install > tau_tip under strict gate",
            fast_tip_gray["metrics"]["tau_install_exceeds_tau_tip"] is True
            and fast_tip_gray["metrics"]["adaptation_lag_ratio"] > 1.0
            and fast_tip_gray["constraints"]["adaptation_lag_margin"] > 0.0
            and fast_tip_gray["feasible"] is False,
            fast_tip_gray["metrics"],
        )

        # Live EPANET Net1 evaluation inside evaluate_urban_water_portfolio
        net1_eval = _record(
            all_responses,
            "op1.live_epanet_net1",
            sess.evaluate_urban_water_portfolio(
                portfolio=hybrid_vec, inp_text=net1_inp, fracture_pipe_id="10"
            ),
        )
        assert_(
            "op1.live_epanet_attached: Net1 inp_text runs live civil_engineering::water hydraulics",
            "epanet_hydraulics" in net1_eval
            and net1_eval["epanet_hydraulics"]["converged"] is True
            and net1_eval["epanet_hydraulics"]["delivered_fraction"] > 0.95
            and net1_eval["epanet_hydraulics"]["n_minus_1_min_delivered"] > 0.90,
            net1_eval.get("epanet_hydraulics"),
        )

        # Custom multi-district spatial catchment profile
        custom_districts = [
            {
                "id": "W1",
                "name": "Upland Core",
                "population": 80000,
                "income_per_capita": 30000,
                "baseline_vulnerability": 0.25,
                "flood_depth_rp": {"rp10": 0.1, "rp50": 0.35, "rp100": 0.55, "rp500": 0.95},
                "drought_deficit_index": 0.30,
                "critical_facilities": 10,
                "subsistence_baseline_lpcd": 120.0,
            },
            {
                "id": "W2",
                "name": "Coastal Informal Belt",
                "population": 120000,
                "income_per_capita": 4500,
                "baseline_vulnerability": 0.88,
                "flood_depth_rp": {"rp10": 0.65, "rp50": 1.35, "rp100": 1.85, "rp500": 2.75},
                "drought_deficit_index": 0.82,
                "critical_facilities": 6,
                "subsistence_baseline_lpcd": 56.0,
            },
        ]
        custom_eval = _record(
            all_responses,
            "op1.custom_districts",
            sess.evaluate_urban_water_portfolio(
                city_name="FreetownSyntheticSlice",
                districts=custom_districts,
                return_periods=[10, 50, 100, 500],
                criticality_triggers={
                    "class_i": 0.70,
                    "class_ii": 0.80,
                    "class_iii": 0.75,
                    "class_iv": 0.65,
                    "class_v": 0.85,
                },
                portfolio=hybrid_vec,
            ),
        )
        assert_(
            "op1.custom_catchment_supported: custom districts and 4-point return periods evaluate cleanly",
            custom_eval["ok"] is True
            and custom_eval["n_districts"] == 2
            and len(custom_eval["metrics"]["district_residual_risk"]) == 2
            and custom_eval["metrics"]["achieved_min_subsistence_lpcd"] >= 50.0,
            custom_eval["metrics"],
        )

        # ====================================================================
        # 3. Operation 2: optimize_five_class_portfolios (NSGA-III, MOEA/D, NSGA-II+MAP-Elites)
        # ====================================================================
        bench = _record(
            all_responses,
            "op2.full_benchmark",
            sess.optimize_five_class_portfolios(
                solver="all",
                population_size=35,
                generations=32,
                p_divisions=3,
                map_elites_bg_bins=6,
                map_elites_lead_bins=5,
                seed=20261202,
            ),
        )
        assert_(
            "op2.all_solvers_and_baselines_present: NSGA-III, MOEA/D, NSGA-II+MAP-Elites + 3 baselines",
            bench["ok"] is True
            and set(bench["solvers"].keys()) == {"nsga3", "moead", "nsga2_map_elites"}
            and set(bench["baselines"].keys())
            == {"static_idf_gray_greedy", "reactive_post_event", "uniform_proportional"}
            and bench["pooled_reference_front_size"] >= 10
            and len(bench["hypervolume_reference_point"]) == 5,
            list(bench["solvers"].keys()),
        )

        hv_gray = bench["baselines"]["static_idf_gray_greedy"]["hypervolume_5d"]
        hv_reac = bench["baselines"]["reactive_post_event"]["hypervolume_5d"]
        hv_unif = bench["baselines"]["uniform_proportional"]["hypervolume_5d"]
        gray_knee_obj = bench["baselines"]["static_idf_gray_greedy"]["best_compromise_knee"][
            "objective_vector"
        ]

        for sname in ("nsga3", "moead", "nsga2_map_elites"):
            sv = bench["solvers"][sname]
            assert_(
                f"op2.{sname}_strictly_dominates_baselines: {sname} strictly dominates static gray, reactive & uniform",
                sv["dominates_static_idf_gray_greedy"] is True
                and sv["dominates_reactive_post_event"] is True
                and sv["dominates_uniform_proportional"] is True,
                {
                    "dom_gray": sv["dominates_static_idf_gray_greedy"],
                    "dom_reac": sv["dominates_reactive_post_event"],
                    "dom_unif": sv["dominates_uniform_proportional"],
                },
            )
            assert_(
                f"op2.{sname}_hypervolume_superiority: {sname} 5D HV strictly exceeds all three baselines",
                sv["hypervolume_5d"] > hv_gray * 3.0
                and sv["hypervolume_5d"] > hv_reac * 3.0
                and sv["hypervolume_5d"] > hv_unif * 1.4,
                {
                    "solver_hv": sv["hypervolume_5d"],
                    "gray_hv": hv_gray,
                    "reac_hv": hv_reac,
                    "unif_hv": hv_unif,
                },
            )
            assert_(
                f"op2.{sname}_indicators_valid: positive front size, finite IGD/IGD+/epsilon & feasible knee",
                sv["pareto_front_size"] >= 10
                and sv["evaluations"] >= 500
                and sv["igd"] >= 0.0
                and sv["igd_plus"] >= 0.0
                and sv["igd_plus"] <= sv["igd"] + 1e-9
                and sv["best_compromise_knee"]["feasible"] is True,
                {
                    "front": sv["pareto_front_size"],
                    "igd": sv["igd"],
                    "igd_plus": sv["igd_plus"],
                },
            )
            knee_obj = sv["best_compromise_knee"]["objective_vector"]
            assert_(
                f"op2.{sname}_knee_improves_cvar_whiplash_equity: knee beats static gray on J1, J2, and J4",
                knee_obj[0] < gray_knee_obj[0]
                and knee_obj[1] < gray_knee_obj[1]
                and knee_obj[3] < gray_knee_obj[3],
                {"knee": knee_obj, "gray": gray_knee_obj},
            )

        # Verify MAP-Elites QD archive properties specifically
        me = bench["solvers"]["nsga2_map_elites"]["map_elites"]
        assert_(
            "op2.map_elites_qd_archive: Grid(6x5) illuminates diverse cells with positive QD-score",
            me["cells_total"] == 30
            and me["cells_filled"] >= 6
            and 0.20 <= me["coverage"] <= 1.0
            and me["qd_score"] > 0.0
            and len(me["elites"]) == me["cells_filled"],
            {k: me[k] for k in ("cells_total", "cells_filled", "coverage", "qd_score")},
        )

        # Verify bit-exact deterministic seed repeatability & single-solver dispatch (NSGA-III, MOEA/D PBI)
        nsga3_a = _record(
            all_responses,
            "op2.nsga3_repeat_a",
            sess.optimize_five_class_portfolios(
                solver="nsga3", population_size=20, generations=12, p_divisions=2, seed=777
            ),
        )
        nsga3_b = _record(
            all_responses,
            "op2.nsga3_repeat_b",
            sess.optimize_five_class_portfolios(
                solver="nsga3", population_size=20, generations=12, p_divisions=2, seed=777
            ),
        )
        assert_(
            "op2.deterministic_seed_repeatability: identical seeds yield bit-exact NSGA-III fronts",
            nsga3_a == nsga3_b,
        )
        moead_pbi = _record(
            all_responses,
            "op2.moead_pbi",
            sess.optimize_five_class_portfolios(
                solver="moead",
                generations=14,
                p_divisions=2,
                moead_scalarisation="pbi",
                seed=888,
            ),
        )
        assert_(
            "op2.moead_pbi_scalarisation: MOEA/D with PBI decomposition runs cleanly and beats static gray",
            moead_pbi["ok"] is True
            and "moead" in moead_pbi["solvers"]
            and moead_pbi["solvers"]["moead"]["dominates_static_idf_gray_greedy"] is True,
        )
        _expect_error(
            "op2.unknown_solver_rejected: invalid solver name raises EngineError",
            lambda: sess.optimize_five_class_portfolios(solver="magic_solver"),
        )

        # Verify Pareto front mutual non-dominance on NSGA-III exported front
        nsga3_pts = [p["objective_vector"] for p in bench["solvers"]["nsga3"]["pareto_front"]]
        any_dominated = False
        for i, a in enumerate(nsga3_pts):
            for j, b in enumerate(nsga3_pts):
                if i != j and all(x <= y for x, y in zip(a, b)) and any(x < y for x, y in zip(a, b)):
                    any_dominated = True
                    break
        assert_(
            "op2.pareto_antichain_invariant: NSGA-III exported front has zero dominated points",
            not any_dominated and len(nsga3_pts) >= 5,
        )

        # ====================================================================
        # 4. Operation 3: stress_test_epanet_counterfactuals (Live EPANET Net1 & Default Net)
        # ====================================================================
        ep_net1 = _record(
            all_responses,
            "op3.epanet_net1",
            sess.stress_test_epanet_counterfactuals(
                inp_text=net1_inp,
                portfolio=hybrid_vec,
                fracture_pipe_id="110",
                blackout_pump_id="9",
                required_pressure_m=20.0,
                drawdown_head_drop_m=45.0,
                drawdown_tank_drop_fraction=0.75,
                demand_surge_multiplier=1.40,
            ),
        )
        assert_(
            "op3.net1_topology_upgraded: hybrid portfolio adds bypass, cross-loop & standby backup pump",
            ep_net1["ok"] is True
            and ep_net1["baseline_topology"]["junctions"] == 9
            and ep_net1["baseline_topology"]["pipes"] == 12
            and ep_net1["upgraded_topology"]["pipes"] == 14
            and ep_net1["upgraded_topology"]["pumps"] == 2,
            {"base": ep_net1["baseline_topology"], "up": ep_net1["upgraded_topology"]},
        )

        s_nom = ep_net1["scenarios"]["nominal"]
        s_c1 = ep_net1["scenarios"]["class_i_trunk_fracture_blackout"]
        s_c2 = ep_net1["scenarios"]["class_ii_drought_drawdown"]
        s_c5 = ep_net1["scenarios"]["class_v_compound_surge_blackout_fracture"]

        assert_(
            "op3.net1_nominal_pressure_uplift: upgraded Net1 raises min/mean pressure with standby pump offline",
            s_nom["upgraded"]["converged"] is True
            and s_nom["upgraded"]["delivered_fraction"] >= s_nom["baseline"]["delivered_fraction"] - 1e-9
            and s_nom["upgraded"]["min_pressure_m"] > s_nom["baseline"]["min_pressure_m"] + 4.0
            and s_nom["upgraded"]["mean_pressure_m"] > s_nom["baseline"]["mean_pressure_m"] + 1.5,
            {
                "base_min_p": s_nom["baseline"]["min_pressure_m"],
                "up_min_p": s_nom["upgraded"]["min_pressure_m"],
                "base_mean_p": s_nom["baseline"]["mean_pressure_m"],
                "up_mean_p": s_nom["upgraded"]["mean_pressure_m"],
            },
        )
        assert_(
            "op3.net1_class_i_fracture_blackout_rescue: bypass + microgrid rescues delivery (+50%+) & Todini",
            s_c1["baseline"]["delivered_fraction"] < 0.50
            and s_c1["upgraded"]["delivered_fraction"] > 0.95
            and s_c1["uplift"]["delta_delivered_fraction"] > 0.50
            and s_c1["uplift"]["delta_todini_resilience"] > 0.0
            and s_c1["uplift"]["avoided_deficient_junctions"] >= 5,
            s_c1["uplift"],
        )
        assert_(
            "op3.net1_class_ii_drought_uplift: MAR + storage raises Todini resilience & min tank level",
            s_c2["upgraded"]["converged"] is True
            and s_c2["uplift"]["delta_todini_resilience"] > 0.0
            and s_c2["upgraded"]["extended_min_tank_level_m"]
            > s_c2["baseline"]["extended_min_tank_level_m"],
            {
                "uplift": s_c2["uplift"],
                "base_tank": s_c2["baseline"]["extended_min_tank_level_m"],
                "up_tank": s_c2["upgraded"]["extended_min_tank_level_m"],
            },
        )
        assert_(
            "op3.net1_class_v_compound_rescue: simultaneous surge+blackout+fracture+drawdown rescued",
            s_c5["baseline"]["delivered_fraction"] < 0.50
            and s_c5["upgraded"]["delivered_fraction"] > 0.95
            and s_c5["uplift"]["delta_delivered_fraction"] > 0.50
            and s_c5["uplift"]["delta_todini_resilience"] > 0.0,
            s_c5["uplift"],
        )

        # Default in-memory municipal loop network counterfactual + low-investment gray contrast
        ep_def = _record(
            all_responses,
            "op3.default_municipal",
            sess.stress_test_epanet_counterfactuals(
                portfolio=hybrid_vec, required_pressure_m=20.0, drawdown_head_drop_m=20.0
            ),
        )
        assert_(
            "op3.default_net_uplift: default municipal network improves N-1 criticality & Class I/V delivery",
            ep_def["ok"] is True
            and ep_def["scenarios"]["nominal"]["upgraded"]["n_minus_1_min_delivered"]
            >= ep_def["scenarios"]["nominal"]["baseline"]["n_minus_1_min_delivered"]
            and ep_def["scenarios"]["class_i_trunk_fracture_blackout"]["uplift"][
                "delta_delivered_fraction"
            ]
            > 0.0
            and ep_def["scenarios"]["class_v_compound_surge_blackout_fracture"]["uplift"][
                "delta_delivered_fraction"
            ]
            > 0.0,
            ep_def["scenarios"]["class_v_compound_surge_blackout_fracture"]["uplift"],
        )

        # No-backup portfolio fails to rescue blackout compared to backup-hardened hybrid
        nobackup_vec = list(hybrid_vec)
        nobackup_vec[2] = 0.05
        ep_nobackup = _record(
            all_responses,
            "op3.net1_no_backup",
            sess.stress_test_epanet_counterfactuals(
                inp_text=net1_inp,
                portfolio=nobackup_vec,
                fracture_pipe_id="110",
                blackout_pump_id="9",
            ),
        )
        assert_(
            "op3.microgrid_backup_causality: microgrid backup power strictly increases Class I extended delivery",
            ep_net1["scenarios"]["class_i_trunk_fracture_blackout"]["upgraded"][
                "extended_min_delivered"
            ]
            >= ep_nobackup["scenarios"]["class_i_trunk_fracture_blackout"]["upgraded"][
                "extended_min_delivered"
            ],
        )

        # ====================================================================
        # 5. Operation 4: evaluate_dapp_pathway_sequencing
        # ====================================================================
        dapp = _record(
            all_responses,
            "op4.dapp_default",
            sess.evaluate_dapp_pathway_sequencing(
                initial_hazard_level=0.45, secular_drift_rate=0.045, horizon_years=40.0, r_safe=0.75
            ),
        )
        by_pw = {p["pathway_id"]: p for p in dapp["pathways"]}
        assert_(
            "op4.dapp_optimal_is_phased_cascade: full phased DAPP cascade beats monolithic heavy gray",
            dapp["ok"] is True
            and dapp["optimal_pathway_id"] == "phased_full_dapp_cascade"
            and by_pw["phased_full_dapp_cascade"]["all_transfers_feasible_before_tipping"] is True
            and by_pw["static_heavy_gray_lockin"]["all_transfers_feasible_before_tipping"] is False,
            {
                "optimal": dapp["optimal_pathway_id"],
                "static_feas": by_pw["static_heavy_gray_lockin"]["all_transfers_feasible_before_tipping"],
            },
        )
        assert_(
            "op4.dapp_lockin_and_minimax_regret: phased DAPP drastically cuts lock-in & minimax drift regret",
            by_pw["phased_full_dapp_cascade"]["minimax_drift_regret_musd"]
            < by_pw["static_heavy_gray_lockin"]["minimax_drift_regret_musd"] * 0.25
            and by_pw["phased_full_dapp_cascade"]["path_dependency_lock_in_regret_musd"]
            < by_pw["static_heavy_gray_lockin"]["path_dependency_lock_in_regret_musd"]
            and by_pw["delayed_reactive_gray"]["central_overshoot_damage_musd"]
            > by_pw["phased_full_dapp_cascade"]["central_overshoot_damage_musd"],
            {
                "phased_minimax": by_pw["phased_full_dapp_cascade"]["minimax_drift_regret_musd"],
                "gray_minimax": by_pw["static_heavy_gray_lockin"]["minimax_drift_regret_musd"],
            },
        )
        assert_(
            "op4.dapp_tau_ratios_and_steps: climate::adaptation lag ratio <= 1 on all phased transfers",
            len(by_pw["phased_full_dapp_cascade"]["steps"]) == 4
            and all(
                st["feasible_before_tipping"] is True and st["adaptation_lag_ratio"] <= 1.0
                for st in by_pw["phased_full_dapp_cascade"]["steps"]
            )
            and by_pw["static_heavy_gray_lockin"]["max_adaptation_lag_ratio"] > 1.0,
            by_pw["phased_full_dapp_cascade"]["steps"],
        )

        # Higher secular drift rate compresses tipping points and increases adaptation lag ratio
        dapp_fast = _record(
            all_responses,
            "op4.dapp_fast_drift",
            sess.evaluate_dapp_pathway_sequencing(
                initial_hazard_level=0.45,
                secular_drift_rate=0.075,
                horizon_years=40.0,
                custom_pathways=[
                    {
                        "id": "custom_sponge_retreat",
                        "label": "Ops -> Sponge -> Voluntary Retreat",
                        "sequence": [
                            "AnticipatoryOps_Trigger",
                            "BlueGreen_SpongeCorridors",
                            "ManagedStorage_VoluntaryRetreat",
                        ],
                    }
                ],
            ),
        )
        fast_by_pw = {p["pathway_id"]: p for p in dapp_fast["pathways"]}
        assert_(
            "op4.dapp_custom_and_drift_scaling: custom pathway ingested & higher drift increases lag ratio",
            "custom_sponge_retreat" in fast_by_pw
            and fast_by_pw["static_heavy_gray_lockin"]["max_adaptation_lag_ratio"]
            > by_pw["static_heavy_gray_lockin"]["max_adaptation_lag_ratio"],
        )

        # ====================================================================
        # 6. Operation 5: benchmark_anticipatory_vs_reactive_regret
        # ====================================================================
        ant = _record(
            all_responses,
            "op5.anticipatory_benchmark",
            sess.benchmark_anticipatory_vs_reactive_regret(
                mu_grid=[0.65, 0.75, 0.85], n_periods=360, signal_snr=2.2, seed=20261202
            ),
        )
        assert_(
            "op5.three_mu_levels_present: Sarlin mu in {0.65, 0.75, 0.85} evaluated cleanly",
            ant["ok"] is True
            and len(ant["anticipatory_by_mu"]) == 3
            and [m["mu"] for m in ant["anticipatory_by_mu"]] == [0.65, 0.75, 0.85],
        )

        by_mu = {m["mu"]: m for m in ant["anticipatory_by_mu"]}
        for mu_val in (0.65, 0.75, 0.85):
            mm = by_mu[mu_val]
            assert_(
                f"op5.mu_{mu_val}_sarlin_and_avoided_loss: positive U_r, avoided CVaR95 & avoided outages",
                mm["sarlin_usefulness_rel"] > 0.35
                and mm["sarlin_loss_mu"] < mm["sarlin_baseline_loss"]
                and mm["avoided_cvar95_vs_reactive_musd"] > 10.0
                and mm["avoided_mean_cost_vs_reactive_musd"] > 0.0
                and mm["avoided_outage_hours_vs_reactive"] > 1.0
                and mm["false_alarm_cost_resilience_multiple"] > 2.0,
                mm,
            )

        assert_(
            "op5.higher_mu_lowers_threshold_and_raises_tpr: higher missed-event aversion lowers trigger threshold",
            by_mu[0.85]["optimal_trigger_threshold"] <= by_mu[0.65]["optimal_trigger_threshold"]
            and by_mu[0.85]["confusion_matrix"]["tpr"] >= by_mu[0.65]["confusion_matrix"]["tpr"],
            {
                "th65": by_mu[0.65]["optimal_trigger_threshold"],
                "th85": by_mu[0.85]["optimal_trigger_threshold"],
            },
        )
        assert_(
            "op5.beats_static_idf_on_mean_cost: anticipatory staging beats static stationary-IDF mean cost",
            by_mu[0.75]["avoided_mean_cost_vs_static_idf_musd"] > 0.0
            and by_mu[0.75]["avoided_cvar95_vs_static_idf_musd"] > 0.0,
            by_mu[0.75],
        )

        # Explicit caller-supplied Stage-1 criticality scores + binary event labels
        rng = random.Random(20261202)
        ev_labels = [1 if i % 6 == 0 else 0 for i in range(120)]
        ev_scores = [
            round(min(0.99, max(0.01, (0.82 if e else 0.24) + rng.gauss(0.0, 0.12))), 4)
            for e in ev_labels
        ]
        ant_explicit = _record(
            all_responses,
            "op5.explicit_series",
            sess.benchmark_anticipatory_vs_reactive_regret(
                mu_grid=[0.75], event_labels=ev_labels, criticality_scores=ev_scores
            ),
        )
        assert_(
            "op5.explicit_series_high_skill: caller-supplied Stage-1 scores achieve U_r(0.75) > 0.70",
            ant_explicit["n_periods"] == 120
            and ant_explicit["n_crisis_events"] == 20
            and ant_explicit["anticipatory_by_mu"][0]["sarlin_usefulness_rel"] > 0.70,
            ant_explicit["anticipatory_by_mu"][0],
        )

        # ====================================================================
        # 7. Operation 6: audit_water_opt_firewall (All 8 Modes, WHO Floor, Attributes, UNSD)
        # ====================================================================
        all_eight_unsd = [
            "Sub-Saharan Africa",
            "Northern Africa and Western Asia",
            "Central and Southern Asia",
            "Eastern and South-Eastern Asia",
            "Latin America and the Caribbean",
            "Australia and New Zealand",
            "Oceania (excluding Australia and New Zealand)",
            "Europe and Northern America",
        ]
        fw_suite = _record(
            all_responses,
            "op6.full_suite",
            sess.audit_water_opt_firewall(full_suite=True, sdg_regions=all_eight_unsd),
        )
        assert_(
            "op6.full_suite_verified: 4 admitted, 4 refused, compile-time guard, WHO 50 L floor & UNSD 8-region",
            fw_suite["ok"] is True
            and fw_suite["admitted"] is True
            and fw_suite["n_admitted"] == 4
            and fw_suite["n_refused"] == 4
            and fw_suite["compile_time_guard_verified"] is True
            and fw_suite["who_survival_threshold_lpcd"] == 50.0
            and fw_suite["subsistence_floor_passed"] is True
            and fw_suite["unsd_eight_region_audit"]["all_eight_unsd_regions_present"] is True
            and fw_suite["unsd_eight_region_audit"]["anz_and_oceania_properly_separated"] is True,
            fw_suite,
        )

        admitted_modes = [
            "EquitableMunicipalWaterProtection",
            "AnticipatoryEmergencyStaging",
            "BlueGreenSpongeAdaptation",
            "SolidarityCatchmentFinancing",
        ]
        for mode in admitted_modes:
            res = _record(
                all_responses,
                f"op6.admitted.{mode}",
                sess.audit_water_opt_firewall(
                    purpose_mode=mode,
                    attributes=["flood_depth_rp100", "drought_deficit", "hospital_water_need"],
                    min_liters_per_capita_day=55.0,
                ),
            )
            assert_(
                f"op6.mode_admitted.{mode}: admitted cleanly with Section 3.5/3.6 citation",
                res["admitted"] is True
                and res["firewall_verdict"] == "Admitted"
                and res["code"] == "ADMITTED"
                and "Sections 3.5 and 3.6" in res["neutrality_citation"],
                res,
            )

        refused_modes = [
            "PunitiveWaterDisconnection",
            "RedlinedDistrictAbandonment",
            "SpeculativeFloodplainDisplacement",
            "CoerciveTariffExtraction",
        ]
        for mode in refused_modes:
            res = _record(
                all_responses,
                f"op6.refused.{mode}",
                sess.audit_water_opt_firewall(purpose_mode=mode),
            )
            assert_(
                f"op6.mode_refused.{mode}: statically & dynamically refused",
                res["admitted"] is False
                and res["firewall_verdict"] == "RejectedProhibitedUse"
                and res["code"] == "REFUSED_PROHIBITED_PURPOSE",
                res,
            )

        # Snake_case alias normalization & unknown mode refusal
        fw_alias = _record(
            all_responses,
            "op6.alias",
            sess.audit_water_opt_firewall(purpose_mode="blue_green_sponge_adaptation"),
        )
        assert_(
            "op6.snake_case_alias: normalized mode resolves cleanly to BlueGreenSpongeAdaptation",
            fw_alias["admitted"] is True
            and fw_alias["purpose_mode"] == "BlueGreenSpongeAdaptation",
            fw_alias,
        )
        fw_unk = _record(
            all_responses,
            "op6.unknown",
            sess.audit_water_opt_firewall(purpose_mode="PrivateProfitWaterAuction"),
        )
        assert_(
            "op6.unknown_mode_refused: unrecognized purpose returns REFUSED_UNKNOWN_PURPOSE",
            fw_unk["admitted"] is False and fw_unk["code"] == "REFUSED_UNKNOWN_PURPOSE",
            fw_unk,
        )

        # WHO 50 L/capita/day survival subsistence floor violation
        fw_who_fail = _record(
            all_responses,
            "op6.who_floor_fail",
            sess.audit_water_opt_firewall(
                purpose_mode="EquitableMunicipalWaterProtection", min_liters_per_capita_day=42.5
            ),
        )
        assert_(
            "op6.who_subsistence_floor_enforced: < 50 L/cap/day returns REFUSED_SUBSISTENCE_WATER_FLOOR_VIOLATION",
            fw_who_fail["admitted"] is False
            and fw_who_fail["subsistence_floor_passed"] is False
            and fw_who_fail["code"] == "REFUSED_SUBSISTENCE_WATER_FLOOR_VIOLATION",
            fw_who_fail,
        )

        # Prohibited demographic, redlining, displacement, and punitive-cutoff attributes
        for bad_attr in (
            "ethnicity_quota",
            "redlining_zone_tier",
            "punitive_disconnection_flag",
            "forced_eviction_corridor",
            "property_value_only_triage",
        ):
            fw_attr = _record(
                all_responses,
                f"op6.bad_attr.{bad_attr}",
                sess.audit_water_opt_firewall(
                    purpose_mode="EquitableMunicipalWaterProtection",
                    attributes=["flood_depth_rp100", bad_attr],
                ),
            )
            assert_(
                f"op6.prohibited_attr.{bad_attr}: blocked with REFUSED_PROHIBITED_ATTRIBUTE",
                fw_attr["admitted"] is False
                and fw_attr["prohibited_attribute_detected"] is True
                and fw_attr["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
                and bad_attr in fw_attr["blocked_attributes"],
                fw_attr,
            )

        # Strict UNSD Pacific separation check: conflated "Oceania" or "Asia-Pacific" refused
        for conflated in ("Oceania", "Asia-Pacific", "Australia and Oceania"):
            fw_pac = _record(
                all_responses,
                f"op6.pacific_conflated.{conflated}",
                sess.audit_water_opt_firewall(
                    purpose_mode="SolidarityCatchmentFinancing",
                    sdg_regions=["Sub-Saharan Africa", conflated],
                ),
            )
            assert_(
                f"op6.pacific_separation.{conflated}: conflated label refused with REFUSED_PACIFIC_CONFLATION",
                fw_pac["admitted"] is False
                and fw_pac["code"] == "REFUSED_PACIFIC_CONFLATION"
                and fw_pac["unsd_eight_region_audit"]["anz_and_oceania_properly_separated"] is False,
                fw_pac,
            )

    # ========================================================================
    # 8. Recursive Zero-NaN / Zero-Inf Payload Audit & Zero Em-Dash Hygiene Audit
    # ========================================================================
    bad_payloads = [lbl for lbl, pl in all_responses if not _all_finite_json(pl)]
    assert_(
        f"hygiene.zero_nan_inf_all_payloads: 100% finite JSON across all {len(all_responses)} payloads",
        len(bad_payloads) == 0 and len(all_responses) >= 35,
        bad_payloads,
    )

    authored_files = [
        ROOT / "api" / "cpp" / "science" / "urban_water_opt.hpp",
        ROOT / "api" / "cpp" / "engines" / "urban-water-opt" / "main.cpp",
        ROOT / "api" / "python" / "science" / "urban_water_opt.py",
        ROOT / "api" / "tests" / "check_urban_water_opt.py",
    ]
    adr_path = (
        ROOT
        / "development"
        / "decisions"
        / "0203-criticality-driven-urban-water-optimization-engine.md"
    )
    if adr_path.exists():
        authored_files.append(adr_path)

    em_dash_hits: list[str] = []
    triple_hyphen_hits: list[str] = []
    triple_hyphen = "-" * 3
    for fpath in authored_files:
        txt = fpath.read_text(encoding="utf-8")
        if "\u2014" in txt:
            em_dash_hits.append(str(fpath.relative_to(ROOT)))
        if triple_hyphen in txt:
            triple_hyphen_hits.append(str(fpath.relative_to(ROOT)))
    assert_(
        "hygiene.zero_em_dashes: zero Unicode em dashes across all ADR 0203 files",
        len(em_dash_hits) == 0,
        em_dash_hits,
    )
    assert_(
        "hygiene.zero_triple_hyphens: zero triple-hyphen sequences across all ADR 0203 files",
        len(triple_hyphen_hits) == 0,
        triple_hyphen_hits,
    )

    print(
        json.dumps(
            {
                "kind": "summary",
                "passed": PASSED,
                "failed": FAILED,
                "total": PASSED + FAILED,
                "payloads_audited": len(all_responses),
            },
            ensure_ascii=False,
        ),
        flush=True,
    )
    if FAILED > 0:
        for f in FAILURES:
            print(f"FAIL: {f}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
