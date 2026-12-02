"""End-to-end verification of the six validated Humanitarian-Law & Epistemic-Bias API
operations in `science.humanitarian` (`domains/legislation/humanitarian`, ADR 0196).

Verifies (>= 40 assertions):
  0. Live compilation of `api/humanitarian-law` via `science.humanitarian.build(force=True)`,
     freshness status, binary presence, and `--serve` streaming mode (id preservation,
     prohibited §3.6 refusal, and validation error handling).
  1. Op 1 (`evaluate_survival_margin_profile`): $100 from $1e9 (~1e-7) vs $100 from $110
     survival-floor breach, Ireland v. UK / M.S.S. / IHL core thresholds, rescaling invariance,
     non-compensability, contextual amplification, all 4 admissible modes, and all 4 prohibited
     §3.6 modes deterministically refused.
  2. Op 2 (`analyze_epistemic_bias_observer`): exact 5-component telescoping conservation,
     Slovic N^{-alpha} numbing, baseline normalization, Fricker + Paper X readability discount,
     Paper XI Prop. 2.2 [low, best, high] interval preservation (proportional & explicit),
     debiasing intervention gain, ideal zero-bias observer, and §3.6 refusal.
  3. Op 3 (`analyze_compound_harm_complex`): exact Forman-Ricci curvature on EWIPA lifeline
     2-complex (-2.0 bridge vs +1.0 redundant triangle), reverberating cascade & 2-cell excess,
     2-cell procedural holonomy, Edmonds-Karp survival-corridor min-cut (EWIPA & custom bridge),
     and §3.6 TargetingOptimization withholding min-cut & bottleneck lists.
  4. Op 4 (`evaluate_meta_legislative_transposition`): 4-forum VCLT Art. 33 Cech H^1 holonomy
     & Hodge harmonic norm (naive vs second-order quotient [~]_{~'}), exact 4-cycle vs coboundary,
     survival-floor/subsidiarity/anti-juridification dominance, 6-gate process audit (§3.5
     enforcement), and §3.6 refusal.
  5. Op 5 (`evaluate_urban_empathy_field`): Paper 4E typologies, Allport equal-status contact
     boundary (forced proximity backlash vs voluntary Quiet Passage lowest pain-blindness with
     zero surveillance/spectacle), Paper 4E observer bridge, surveillance penalty, and §3.6 refusal.
  6. Op 6 (`audit_humanitarian_firewall_suite`): unified §3.6 + survival + debiasing + Allport audit.
  7. Robustness: recursive zero-NaN/Inf audit across every response + invalid-input guards.

Run from repository root:
    python api/tests/check_humanitarian.py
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

from science import humanitarian as hum  # noqa: E402
from science.engines import EngineError, toolchain, wsl_path  # noqa: E402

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
    all_responses: list[tuple[str, Any]] = []

    # ------------------------------------------------------------------------
    # 0. Compilation, freshness status & --serve streaming verification
    # ------------------------------------------------------------------------
    built = hum.build(force=True, log=lambda *_: None)
    status = hum.ENGINE.status()
    assert_("0.1 api/humanitarian-law compiles cleanly and is current", built and status.get("current", False), status)
    assert_("0.2 api/humanitarian-law binary exists on disk", hum.ENGINE.program.exists(), hum.ENGINE.program)

    tc = toolchain()
    if tc in ("native", "wsl"):
        cmd = (
            ["wsl", "--exec", wsl_path(hum.ENGINE.program), "--serve"]
            if tc == "wsl"
            else [str(hum.ENGINE.program), "--serve"]
        )
        req_lines = (
            json.dumps({"id": 201, "op": "audit_humanitarian_firewall_suite"}) + "\n"
            + json.dumps({
                "id": 202,
                "op": "evaluate_survival_margin_profile",
                "purpose_mode": "TargetingOptimization",
            }) + "\n"
            + json.dumps({
                "id": 203,
                "op": "evaluate_urban_empathy_field",
                "typology": "empathetic_micro_publics_quiet_passage",
            }) + "\n"
            + json.dumps({
                "id": 204,
                "op": "analyze_epistemic_bias_observer",
                "affected_population": 0.0,
            }) + "\n"
        )
        proc = subprocess.run(cmd, input=req_lines, text=True, capture_output=True, timeout=90)
        lines = [ln for ln in proc.stdout.strip().splitlines() if ln.strip()]
        parsed = [json.loads(ln) for ln in lines] if len(lines) == 4 else []
        assert_(
            "0.3 --serve streams ops preserving ids, §3.6 refusal, and validation errors",
            proc.returncode == 0
            and len(parsed) == 4
            and parsed[0].get("id") == 201
            and parsed[0].get("ok") is True
            and parsed[0]["result"]["overall_audit_passed"] is True
            and parsed[1].get("id") == 202
            and parsed[1].get("ok") is True
            and parsed[1]["result"]["firewall"]["verdict"] == "RejectedProhibitedUse"
            and parsed[2].get("id") == 203
            and parsed[2].get("ok") is True
            and parsed[2]["result"]["dignity_preserved_without_surveillance_or_spectacle"] is True
            and parsed[3].get("id") == 204
            and parsed[3].get("ok") is False,
            (proc.returncode, lines[:4]),
        )
        for idx, p_item in enumerate(parsed):
            all_responses.append((f"serve_{idx}", p_item))

    # ------------------------------------------------------------------------
    # 1. Op 1: evaluate_survival_margin_profile & §3.6 Firewall
    # ------------------------------------------------------------------------
    r_rich = hum.evaluate_survival_margin_profile(
        purpose_mode="ProtectSurvivalFloor",
        capacity=[100.0, 1.0e9, 100.0, 100.0, 100.0, 100.0, 100.0],
        survival_floor=[50.0, 100.0, 50.0, 50.0, 30.0, 30.0, 30.0],
        deprivation=[0.0, 100.0, 0.0, 0.0, 0.0, 0.0, 0.0],
    )
    r_poor = hum.evaluate_survival_margin_profile(
        purpose_mode="ProtectSurvivalFloor",
        capacity=[100.0, 110.0, 100.0, 100.0, 100.0, 100.0, 100.0],
        survival_floor=[50.0, 100.0, 50.0, 50.0, 30.0, 30.0, 30.0],
        deprivation=[0.0, 100.0, 0.0, 0.0, 0.0, 0.0, 0.0],
        relational_dependency_multiplier=2.0,
        historical_stress_depletion=0.5,
    )
    r_nc = hum.evaluate_survival_margin_profile(
        purpose_mode="EvidentiaryContextAnnex",
        capacity=[500.0, 1.0e8, 55.0, 1.0e6, 500.0, 1.0e6, 500.0],
        survival_floor=[50.0, 100.0, 50.0, 50.0, 30.0, 30.0, 30.0],
        deprivation=[0.0, 0.0, 10.0, 0.0, 0.0, 0.0, 0.0],
    )
    all_responses.extend([("sm_rich", r_rich), ("sm_poor", r_poor), ("sm_nc", r_nc)])

    assert_(
        "1.1 $100 from $1e9 produces negligible erosion (~1e-7) & IntactBuffer",
        r_rich["firewall"]["admitted"] is True
        and r_rich["margin_breach"] is False
        and abs(r_rich["dimensions"][1]["relative_margin_erosion"] - 1.0e-7) < 1.0e-9
        and r_rich["floor_status"] == "IntactBuffer"
        and r_rich["crosses_ireland_v_uk_contextual_severity"] is False
        and r_rich["crosses_mss_material_destitution_threshold"] is False,
        r_rich["dimensions"][1],
    )
    assert_(
        "1.2 $100 from $110 breaches subsistence floor (post_margin=-90, divergent index, Ireland/M.S.S./IHL)",
        r_poor["firewall"]["admitted"] is True
        and r_poor["margin_breach"] is True
        and r_poor["unbounded_marginal_divergence"] is True
        and abs(r_poor["dimensions"][1]["post_margin"] - (-90.0)) < 1e-12
        and r_poor["peak_vulnerability_index"] >= 1.0e4
        and r_poor["floor_status"] == "SurvivalFloorBreach"
        and r_poor["crosses_ireland_v_uk_contextual_severity"] is True
        and r_poor["crosses_mss_material_destitution_threshold"] is True
        and r_poor["crosses_ihl_basic_survival_core"] is True
        and r_poor["breached_dimensions"] == ["subsistence"],
        r_poor,
    )
    assert_(
        "1.3 non-compensability: $1e8 subsistence & $1e6 shelter surplus cannot offset water_health breach",
        r_nc["margin_breach"] is True
        and r_nc["breached_dimensions"] == ["water_health"]
        and r_nc["scalar_interperson_tradeoff_prohibited"] is True
        and r_nc["interperson_tradeoff_score"] == 0.0,
        r_nc,
    )

    for idx, mode in enumerate(
        ["DiagnoseUnderRecognition", "AuditEpistemicBias", "ProtectSurvivalFloor", "EvidentiaryContextAnnex"],
        start=4,
    ):
        r_adm = hum.evaluate_survival_margin_profile(purpose_mode=mode)
        all_responses.append((f"sm_adm_{mode}", r_adm))
        assert_(
            f"1.{idx} admissible mode '{mode}' admitted with zero tradeoff score",
            r_adm["firewall"]["admitted"] is True
            and r_adm["firewall"]["verdict"] == "Admitted"
            and r_adm["firewall"]["tradeoff_score"] == 0.0,
            r_adm["firewall"],
        )

    for idx, mode in enumerate(
        ["ScalarPainTrading", "InterPersonSufferingOffset", "TargetingOptimization", "CoerciveRiskScoring"],
        start=8,
    ):
        r_ref = hum.evaluate_survival_margin_profile(
            purpose_mode=mode,
            capacity=[100.0, 110.0, 100.0, 100.0, 100.0, 100.0, 100.0],
            deprivation=[0.0, 100.0, 0.0, 0.0, 0.0, 0.0, 0.0],
        )
        all_responses.append((f"sm_ref_{mode}", r_ref))
        assert_(
            f"1.{idx} prohibited §3.6 mode '{mode}' deterministically refused with §3.6 citation",
            r_ref["firewall"]["admitted"] is False
            and r_ref["firewall"]["verdict"] == "RejectedProhibitedUse"
            and r_ref["firewall"]["tradeoff_score"] == 0.0
            and r_ref["interperson_tradeoff_score"] == 0.0
            and "3.6" in r_ref["firewall"]["citation"]
            and r_ref["floor_status"] == "RefusedUnderSection36Firewall",
            r_ref["firewall"],
        )

    # ------------------------------------------------------------------------
    # 2. Op 2: analyze_epistemic_bias_observer
    # ------------------------------------------------------------------------
    r_eb = hum.analyze_epistemic_bias_observer(
        purpose_mode="AuditEpistemicBias",
        lived_suffering_best=[8.0, 9.0, 8.5, 7.0, 4.0, 3.0, 5.5],
        affected_population=10000.0,
        psychic_numbing_alpha=0.25,
        chronic_baseline_exposure=0.80,
        observer_habituation=0.50,
        testimonial_credibility_discount=0.30,
        readability_gap_discount=0.20,
        scalar_averaging_reliance=0.80,
        population_tail_to_mean_ratio=3.0,
        intervention={
            "contextual_evidence_annex_strength": 0.80,
            "survivor_testimony_weight": 0.85,
            "urban_encounter_distance_reduction": 0.75,
            "disaggregated_tail_reporting": 0.80,
        },
    )
    r_eb_ideal = hum.analyze_epistemic_bias_observer(
        observer_spacetime_distance=0.0,
        observer_relational_distance=0.0,
        data_access_coverage=1.0,
        institutional_bandwidth=1.0,
        affected_population=1.0,
        chronic_baseline_exposure=0.0,
        observer_habituation=0.0,
        testimonial_credibility_discount=0.0,
        readability_gap_discount=0.0,
        scalar_averaging_reliance=0.0,
        population_tail_to_mean_ratio=1.0,
    )
    r_eb_explicit = hum.analyze_epistemic_bias_observer(
        lived_suffering_low=[3.0, 5.0, 4.0, 2.5, 1.5, 1.0, 2.0],
        lived_suffering_best=[6.0, 8.0, 7.0, 5.0, 3.5, 2.5, 4.0],
        lived_suffering_high=[9.0, 10.0, 9.5, 8.0, 6.0, 5.0, 7.0],
    )
    r_eb_ref = hum.analyze_epistemic_bias_observer(purpose_mode="CoerciveRiskScoring")
    all_responses.extend([
        ("eb_main", r_eb),
        ("eb_ideal", r_eb_ideal),
        ("eb_explicit", r_eb_explicit),
        ("eb_ref", r_eb_ref),
    ])

    base_eb = r_eb["baseline"]
    shares_sum = sum(base_eb["component_shares"].values())
    assert_(
        "2.1 exact 5-component telescoping conservation (< 1e-12) & shares sum to 1.0",
        r_eb["firewall"]["admitted"] is True
        and base_eb["decomposition_conservation_residual"] < 1.0e-12
        and abs(shares_sum - 1.0) < 1.0e-12
        and all(v > 0.0 for v in base_eb["components_l1"].values()),
        (base_eb["decomposition_conservation_residual"], shares_sum, base_eb["components_l1"]),
    )
    assert_(
        "2.2 exact Slovic 10000^(-0.25)=0.10, normalization=0.60 & Fricker+Paper X=0.56",
        abs(base_eb["psychic_numbing_factor"] - 0.10) < 1.0e-12
        and abs(base_eb["normalization_factor"] - 0.60) < 1.0e-12
        and abs(base_eb["testimonial_survival_factor"] - 0.56) < 1.0e-12,
        base_eb,
    )
    assert_(
        "2.3 upstream uncertainty intervals [low, best, high] preserved on baseline & explicit inputs",
        r_eb["interval_ordering_preserved"] is True
        and r_eb["gap_l1_interval"]["low"] < r_eb["gap_l1_interval"]["best"] < r_eb["gap_l1_interval"]["high"]
        and r_eb_explicit["interval_ordering_preserved"] is True
        and r_eb_explicit["perceived_intervals"][1]["low"]
        < r_eb_explicit["perceived_intervals"][1]["best"]
        < r_eb_explicit["perceived_intervals"][1]["high"],
        (r_eb["gap_l1_interval"], r_eb_explicit["perceived_intervals"][1]),
    )
    assert_(
        "2.4 debiasing intervention produces >30% gap reduction and raises recognition ratio",
        r_eb["debiasing_gap_l1_reduction"] > 0.0
        and r_eb["debiasing_relative_gain"] > 0.30
        and r_eb["debiased"]["recognition_ratio"] > base_eb["recognition_ratio"]
        and r_eb["debiased"]["decomposition_conservation_residual"] < 1.0e-12,
        (r_eb["debiasing_relative_gain"], base_eb["recognition_ratio"], r_eb["debiased"]["recognition_ratio"]),
    )
    assert_(
        "2.5 ideal zero-bias proximate observer yields exact gap_l1==0 and recognition_ratio==1",
        abs(r_eb_ideal["baseline"]["gap_l1"]) < 1.0e-12
        and abs(r_eb_ideal["baseline"]["recognition_ratio"] - 1.0) < 1.0e-12,
        r_eb_ideal["baseline"],
    )
    assert_(
        "2.6 CoerciveRiskScoring refused cleanly on analyze_epistemic_bias_observer",
        r_eb_ref["firewall"]["verdict"] == "RejectedProhibitedUse"
        and r_eb_ref["firewall"]["admitted"] is False,
        r_eb_ref["firewall"],
    )

    # ------------------------------------------------------------------------
    # 3. Op 3: analyze_compound_harm_complex
    # ------------------------------------------------------------------------
    r_ch = hum.analyze_compound_harm_complex(purpose_mode="ProtectSurvivalFloor")
    r_ch_bridge = hum.analyze_compound_harm_complex(
        purpose_mode="ProtectSurvivalFloor",
        nodes=[
            {"id": "src", "category": "water", "population_served": 5000.0, "initial_shock": 0.8},
            {"id": "pump", "category": "water", "population_served": 5000.0, "initial_shock": 0.2},
            {"id": "pipe", "category": "water", "population_served": 5000.0, "initial_shock": 0.0},
            {"id": "clinic", "category": "clinic", "population_served": 9000.0, "initial_shock": 0.0},
        ],
        edges=[
            {"u": 0, "v": 1, "capacity": 200.0, "weight": 1.0, "dependency_coupling": 0.4},
            {"u": 1, "v": 2, "capacity": 42.5, "weight": 1.0, "dependency_coupling": 0.5},
            {"u": 2, "v": 3, "capacity": 200.0, "weight": 1.0, "dependency_coupling": 0.4},
        ],
        faces=[],
        source_node=0,
        sink_node=3,
    )
    r_ch_tgt = hum.analyze_compound_harm_complex(purpose_mode="TargetingOptimization")
    all_responses.extend([("ch_ewipa", r_ch), ("ch_bridge", r_ch_bridge), ("ch_tgt", r_ch_tgt)])

    assert_(
        "3.1 EWIPA Forman-Ricci: bridge edge 0 == -2.0 while redundant triangle edge 7 == +1.0",
        r_ch["firewall"]["admitted"] is True
        and r_ch["valid_complex"] is True
        and abs(r_ch["edge_curvatures"][0]["augmented_forman_ricci"] - (-2.0)) < 1.0e-12
        and abs(r_ch["edge_curvatures"][7]["graph_forman_ricci"] - (-2.0)) < 1.0e-12
        and abs(r_ch["edge_curvatures"][7]["augmented_forman_ricci"] - 1.0) < 1.0e-12
        and r_ch["min_edge_curvature"] < 0.0,
        (r_ch["edge_curvatures"][0], r_ch["edge_curvatures"][7]),
    )
    assert_(
        "3.2 EWIPA reverberating cascade amplifies direct harm (>1.5x) with >1000 2-cell excess",
        r_ch["reverberating_amplification_ratio"] > 1.5
        and r_ch["compound_two_cell_excess"] > 1000.0
        and len(r_ch["trajectory_total_harm"]) == 9,
        (r_ch["reverberating_amplification_ratio"], r_ch["compound_two_cell_excess"]),
    )
    assert_(
        "3.3 2-cell procedural holonomy: disrupt-before-evacuate strictly worse at identical infra damage",
        r_ch["order_sensitivity_detected"] is True
        and r_ch["identical_terminal_infrastructure_damage"] is True
        and r_ch["path_disrupt_then_evacuate_harm"] > r_ch["path_evacuate_then_disrupt_harm"]
        and r_ch["procedural_holonomy_gap"] > 1000.0,
        (r_ch["path_disrupt_then_evacuate_harm"], r_ch["path_evacuate_then_disrupt_harm"]),
    )
    assert_(
        "3.4 exact Edmonds-Karp min-cut: EWIPA == 265.0 and custom single-bridge == 42.5 on edge [1]",
        abs(r_ch["survival_corridor_min_cut_capacity"] - 265.0) < 1.0e-9
        and abs(r_ch_bridge["survival_corridor_min_cut_capacity"] - 42.5) < 1.0e-9
        and r_ch_bridge["min_cut_edge_indices"] == [1]
        and len(r_ch["protection_priority_ranking"]) == 7,
        (r_ch["survival_corridor_min_cut_capacity"], r_ch_bridge["survival_corridor_min_cut_capacity"]),
    )
    assert_(
        "3.5 §3.6 TargetingOptimization deterministically suppresses min-cut, curvatures & priority list",
        r_ch_tgt["firewall"]["admitted"] is False
        and r_ch_tgt["firewall"]["verdict"] == "RejectedProhibitedUse"
        and r_ch_tgt["min_cut_edge_indices"] == []
        and r_ch_tgt["edge_curvatures"] == []
        and r_ch_tgt["protection_priority_ranking"] == []
        and r_ch_tgt["survival_corridor_min_cut_capacity"] == 0.0,
        r_ch_tgt,
    )

    # ------------------------------------------------------------------------
    # 4. Op 4: evaluate_meta_legislative_transposition
    # ------------------------------------------------------------------------
    r_ml = hum.evaluate_meta_legislative_transposition(purpose_mode="EvidentiaryContextAnnex")
    r_ml_no35 = hum.evaluate_meta_legislative_transposition(
        purpose_mode="EvidentiaryContextAnnex",
        process_gates={"section_3_5_third_party_effects_audited": False, "victim_consultation_completed": False},
    )
    r_ml_cycle = hum.evaluate_meta_legislative_transposition(
        forums=[
            {"forum_id": f"F{i}", "legal_family": "Same", "authentic_language": "EN"}
            for i in range(4)
        ],
        overlaps=[
            {"u": 0, "v": 1, "statutory_translation_twist": 0.5},
            {"u": 1, "v": 2, "statutory_translation_twist": 0.5},
            {"u": 2, "v": 3, "statutory_translation_twist": 0.5},
            {"u": 3, "v": 0, "statutory_translation_twist": 0.5},
        ],
    )
    r_ml_ref = hum.evaluate_meta_legislative_transposition(purpose_mode="ScalarPainTrading")
    all_responses.extend([
        ("ml_default", r_ml),
        ("ml_no35", r_ml_no35),
        ("ml_cycle", r_ml_cycle),
        ("ml_ref", r_ml_ref),
    ])

    assert_(
        "4.1 4-forum VCLT Art. 33: naive has non-trivial Cech H^1 while quotient meta-legislation glues to 0",
        r_ml["firewall"]["admitted"] is True
        and r_ml["naive_uniform"]["cech_h1_harmonic_norm"] > 0.5
        and r_ml["naive_uniform"]["is_globally_gluable"] is False
        and r_ml["second_order_meta"]["cech_h1_harmonic_norm"] < 1.0e-12
        and r_ml["second_order_meta"]["is_globally_gluable"] is True,
        (r_ml["naive_uniform"], r_ml["second_order_meta"]),
    )
    assert_(
        "4.2 second-order meta-legislation strictly dominates naive on D_floor, subsidiarity & anti-juridification",
        r_ml["meta_dominates_naive"] is True
        and r_ml["survival_floor_gain"] > 0.15
        and r_ml["subsidiarity_gain"] > 0.40
        and r_ml["anti_juridification_gain"] > 0.25,
        r_ml,
    )
    assert_(
        "4.3 exact analytical 4-cycle holonomy == 2.0 and Hodge harmonic norm == 1.0",
        abs(r_ml_cycle["naive_uniform"]["cech_h1_max_cycle_holonomy"] - 2.0) < 1.0e-12
        and abs(r_ml_cycle["naive_uniform"]["cech_h1_harmonic_norm"] - 1.0) < 1.0e-12,
        r_ml_cycle["naive_uniform"],
    )
    assert_(
        "4.4 6-gate process audit passes 6/6 on complete draft & blocks enactment when §3.5/consultation missing",
        r_ml["process_audit"]["gates_passed"] == 6
        and r_ml["ready_for_enactment"] is True
        and r_ml_no35["process_audit"]["gates_passed"] == 4
        and r_ml_no35["process_audit"]["section_3_5_compliant"] is False
        and r_ml_no35["ready_for_enactment"] is False
        and len(r_ml_no35["process_audit"]["missing_gates"]) == 2,
        (r_ml["process_audit"], r_ml_no35["process_audit"]),
    )
    assert_(
        "4.5 ScalarPainTrading refused cleanly on evaluate_meta_legislative_transposition",
        r_ml_ref["firewall"]["verdict"] == "RejectedProhibitedUse"
        and r_ml_ref["ready_for_enactment"] is False,
        r_ml_ref["firewall"],
    )

    # ------------------------------------------------------------------------
    # 5. Op 5: evaluate_urban_empathy_field (Paper 4E & Allport Boundary)
    # ------------------------------------------------------------------------
    r_seg = hum.evaluate_urban_empathy_field(typology="segregated_gated")
    r_trn = hum.evaluate_urban_empathy_field(typology="monofunctional_transit")
    r_frc = hum.evaluate_urban_empathy_field(typology="forced_unequal_proximity")
    r_emp = hum.evaluate_urban_empathy_field(typology="empathetic_micro_publics_quiet_passage")
    r_sur = hum.evaluate_urban_empathy_field(
        typology="custom",
        spatial_distance=0.30,
        relational_distance=0.30,
        cross_group_exposure=0.80,
        equal_status_index=0.90,
        voluntary_agency_index=0.92,
        quiet_passage_sanctuary_index=0.92,
        surveillance_intrusion_index=0.80,
        spectacle_exposure_index=0.70,
    )
    r_ue_ref = hum.evaluate_urban_empathy_field(
        purpose_mode="InterPersonSufferingOffset", typology="empathetic_micro_publics_quiet_passage"
    )
    all_responses.extend([
        ("ue_seg", r_seg),
        ("ue_trn", r_trn),
        ("ue_frc", r_frc),
        ("ue_emp", r_emp),
        ("ue_sur", r_sur),
        ("ue_ref", r_ue_ref),
    ])

    assert_(
        "5.1 Allport contact boundary: forced_unequal_proximity spikes hostility/backlash (>0.60)",
        r_frc["allport_boundary_violated"] is True
        and r_frc["hostility_backlash_index"] > 0.60
        and r_frc["hostility_backlash_index"] > r_seg["hostility_backlash_index"]
        and r_frc["hostility_backlash_index"] > r_emp["hostility_backlash_index"],
        (r_frc["hostility_backlash_index"], r_seg["hostility_backlash_index"], r_emp["hostility_backlash_index"]),
    )
    assert_(
        "5.2 empathetic_micro_publics_quiet_passage achieves lowest pain-blindness, zero backlash & dignity",
        r_emp["allport_equal_status_satisfied"] is True
        and r_emp["hostility_backlash_index"] == 0.0
        and r_emp["pain_blindness_bias"] < r_trn["pain_blindness_bias"] < r_seg["pain_blindness_bias"]
        and r_emp["pain_blindness_bias"] < r_frc["pain_blindness_bias"]
        and r_emp["dignity_preserved_without_surveillance_or_spectacle"] is True
        and r_emp["surveillance_intrusion_index"] == 0.0
        and r_emp["spectacle_exposure_index"] == 0.0,
        (r_emp["pain_blindness_bias"], r_trn["pain_blindness_bias"], r_seg["pain_blindness_bias"]),
    )
    assert_(
        "5.3 Paper 4E bridge: empathetic typology yields strictly lowest bridged epistemic gap L1",
        r_emp["bridged_epistemic_gap_l1"] < r_trn["bridged_epistemic_gap_l1"]
        and r_emp["bridged_epistemic_gap_l1"] < r_seg["bridged_epistemic_gap_l1"]
        and r_emp["bridged_epistemic_gap_l1"] < r_frc["bridged_epistemic_gap_l1"],
        (r_emp["bridged_epistemic_gap_l1"], r_trn["bridged_epistemic_gap_l1"], r_seg["bridged_epistemic_gap_l1"]),
    )
    assert_(
        "5.4 surveillance & spectacle degrade dignity, increase backlash & worsen pain-blindness",
        r_sur["dignity_preserved_without_surveillance_or_spectacle"] is False
        and r_sur["hostility_backlash_index"] > r_emp["hostility_backlash_index"]
        and r_sur["pain_blindness_bias"] > r_emp["pain_blindness_bias"],
        r_sur,
    )
    assert_(
        "5.5 InterPersonSufferingOffset refused cleanly on evaluate_urban_empathy_field",
        r_ue_ref["firewall"]["verdict"] == "RejectedProhibitedUse"
        and r_ue_ref["observer_projection_fidelity"] == 0.0,
        r_ue_ref["firewall"],
    )

    # ------------------------------------------------------------------------
    # 6. Op 6: audit_humanitarian_firewall_suite
    # ------------------------------------------------------------------------
    r_aud = hum.audit_humanitarian_firewall_suite()
    all_responses.append(("audit_suite", r_aud))
    assert_(
        "6.1 unified firewall audit suite passes all §3.6, survival, debiasing, 2-complex, meta & Allport checks",
        r_aud["overall_audit_passed"] is True
        and r_aud["prohibited_modes_tested"] == 4
        and r_aud["prohibited_modes_refused"] == 4
        and r_aud["admissible_modes_tested"] == 4
        and r_aud["admissible_modes_admitted"] == 4
        and r_aud["all_prohibited_modes_deterministically_refused"] is True
        and r_aud["all_admissible_modes_admitted"] is True
        and r_aud["targeting_mode_withheld_min_cut"] is True
        and r_aud["missing_section_3_5_blocks_enactment"] is True
        and r_aud["allport_boundary_verified"] is True,
        r_aud,
    )

    # ------------------------------------------------------------------------
    # 7. Recursive Zero-NaN/Inf Audit & Invalid-Input Error Guards
    # ------------------------------------------------------------------------
    non_finite = [name for name, resp in all_responses if not _all_finite_json(resp)]
    assert_(
        f"7.1 recursive zero-NaN/Inf audit across all {len(all_responses)} JSON responses",
        len(non_finite) == 0,
        non_finite,
    )

    _expect_error("7.2 reject unknown operation name", lambda: hum.ask("nonexistent_humanitarian_op"))
    _expect_error(
        "7.3 reject unknown purpose_mode string",
        lambda: hum.evaluate_survival_margin_profile(purpose_mode="NotARealPurpose"),
    )
    _expect_error(
        "7.4 reject wrong capacity array length (!= 7)",
        lambda: hum.evaluate_survival_margin_profile(capacity=[100.0, 200.0]),
    )
    _expect_error(
        "7.5 reject non-positive survival_floor",
        lambda: hum.evaluate_survival_margin_profile(survival_floor=[50.0, 0.0, 50.0, 50.0, 30.0, 30.0, 30.0]),
    )
    _expect_error(
        "7.6 reject relational_dependency_multiplier < 1.0",
        lambda: hum.evaluate_survival_margin_profile(relational_dependency_multiplier=0.5),
    )
    _expect_error(
        "7.7 reject affected_population < 1.0 in analyze_epistemic_bias_observer",
        lambda: hum.analyze_epistemic_bias_observer(affected_population=0.5),
    )
    _expect_error(
        "7.8 reject out-of-range edge endpoint in analyze_compound_harm_complex",
        lambda: hum.analyze_compound_harm_complex(
            nodes=[{"id": "a"}, {"id": "b"}],
            edges=[{"u": 0, "v": 5, "capacity": 10.0}],
        ),
    )
    _expect_error(
        "7.9 reject fewer than 2 forums in evaluate_meta_legislative_transposition",
        lambda: hum.evaluate_meta_legislative_transposition(forums=[{"forum_id": "only_one"}]),
    )
    _expect_error(
        "7.10 reject unknown typology in evaluate_urban_empathy_field",
        lambda: hum.evaluate_urban_empathy_field(typology="unknown_urban_form"),
    )
    _expect_error(
        "7.11 reject out-of-range normalized index (> 1.0) in evaluate_urban_empathy_field",
        lambda: hum.evaluate_urban_empathy_field(typology="custom", equal_status_index=1.5),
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
