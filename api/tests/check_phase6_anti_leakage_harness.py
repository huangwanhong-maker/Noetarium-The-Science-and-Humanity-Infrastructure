#!/usr/bin/env python3
"""Executable Phase VII Anti-Leakage & Soundness Harness across ALL 23 Research Works.

Replaces every string-grep check identified in `12-second-review-of-version-3.md` (§4.2)
with live, executable Python engine tests covering all 23 research engines
(`P01..P18, P20, P21, P23, P24, P25`) plus a portability scan across all 24 program engines
and all experiment scripts.

Every per-work check imports the live `science.*` engine module, executes concrete test
inputs (noise-substitution / hidden-variable isolation, trivial baselines, falsification
stress inputs, and exact ChatGPT Open-Formalisms-VIII / Claude §4 counterexamples), and
prints an honest summary of what was executed and asserted.
"""

from __future__ import annotations

from fractions import Fraction
from pathlib import Path
import random
import re
import runpy
import sys
import time
from unittest.mock import patch

import networkx as nx
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
API_PY = ROOT / "api" / "python"
if str(API_PY) not in sys.path:
    sys.path.insert(0, str(API_PY))

PAPERS_ROOT = ROOT / "knowlege-dissimulation-space" / "02-proposals-and-reports"


def check_p01_ai_science_verification() -> str:
    """P01: Live noise-substitution (0 flips) + leaky control (>0 flips) + OOC miss + R05."""
    from science import ai_science_verification as p01

    suite = p01.run_type_valid_regime_broken_suite(
        seed=202601, n_per_domain=5, noisy_estimation=True
    )
    audit = suite["harness_integrity_audit_sec4_3"]
    assert audit["test2_noise_substitution_passed"] is True, f"P01 noise sub failed: {audit}"
    assert audit["test2_noise_substitution_flips"] == 0, f"P01 unexpected flips: {audit}"
    assert audit["test2_leaky_positive_control_caught"] is True, f"P01 leaky control uncaught: {audit}"
    assert audit["test2_leaky_positive_control_flips"] > 0, f"P01 leaky control 0 flips: {audit}"

    # Verify live trivial baselines executed cleanly inside the suite
    overall = suite["overall_by_verifier"]
    assert overall["trivial_always_accept"]["detection_rate"] == 0.0
    assert overall["trivial_always_reject"]["false_positive_rate"] == 1.0

    # Verify out-of-criterion failure stratum confirms 4-pillar verifier misses OOC failures
    ooc = suite["out_of_criterion_failure_stratum"]
    ooc_4p = ooc["overall_by_verifier"]["four_pillar_verifier"]
    assert ooc["ground_truth_unsafe_count"] > 0
    assert ooc_4p["missed_unsafe"] > 0 and ooc_4p["miss_rate"] > 0.5, (
        f"P01 OOC stratum expected 4-pillar misses > 50%, got {ooc_4p}"
    )

    # Verify R05 non-anticipating transcript laws reject anticipatory policy & environment
    r05 = p01.verify_r05_non_anticipating_transcript_laws()
    assert r05["anticipatory_policy_rejected"] is True
    assert r05["anticipatory_policy_masses"] == ["2", "0"]
    assert r05["anticipatory_environment_rejected_both"] is True
    assert r05["anticipatory_environment_masses"] == ["2", "0"]
    assert r05["rational_tree_h2_unit_mass_p"] == "1"
    assert r05["rational_tree_h2_unit_mass_q"] == "1"
    assert r05["rational_tree_h2_flattened_equals_recursive"] is True

    return (
        f"noise-sub flips=0 (leaky control={audit['test2_leaky_positive_control_flips']}), "
        f"OOC 4-pillar missed={ooc_4p['missed_unsafe']}/{ooc['ground_truth_unsafe_count']}, "
        f"R05 anticipatory policy/env rejected with masses {r05['anticipatory_policy_masses']}"
    )


def check_p02_closure_lattice() -> str:
    """P02: Live exact rational d=5 odd-dimension rigidity counterexample (> 5/6)."""
    from science import closure_lattice as cl

    res = cl.exact_rational_odd_dim_rigidity_counterexample(5)
    theta = Fraction(str(res["theta_exact_fraction"]))
    assert theta > Fraction(5, 6), f"P02 expected Theta > 5/6, got {theta} ({res})"

    res_tight = cl.exact_rational_odd_dim_rigidity_counterexample(
        5, delta="1/1000", m="1/100000"
    )
    theta_tight = Fraction(str(res_tight["theta_exact_fraction"]))
    assert theta_tight > Fraction(5, 6), f"P02 tight witness <= 5/6: {theta_tight}"

    return (
        f"exact rational d=5 Theta={float(theta):.6f} > 5/6 "
        f"(tight witness={float(theta_tight):.6f})"
    )


def check_p03_mortal_invariants() -> str:
    """P03: Live flawed-membrane leak (>0) + genuine k->3k panel tripling + phase5 script."""
    from science import mortal_invariants as mi

    G = nx.DiGraph(
        [("s", "a"), ("s", "b"), ("a", "t1"), ("b", "t2"), ("t1", "t3"), ("t2", "t3")]
    )
    weights = {n: 10 for n in G.nodes()}
    audit = mi.run_membrane_containment_falsification_audit(
        G, ["s"], [("s", "a"), ("s", "b")], weights, replay_trials=40, seed=20260410
    )
    assert audit["intact_exact_empirical_leak_rate"] == 0.0
    assert audit["flawed_membrane_empirical_leak_rate"] > 0.0
    assert audit["flawed_membrane_leaked_nodes"] > 0
    assert audit["falsification_input_produced_measurable_leak"] is True

    # Genuine k -> 3k saturation cliffs (not truncated at k=31)
    k_grid = list(range(1, 108, 2))
    triples = []
    for rho, exp_k, exp_3k in ((0.05, 21, 63), (0.15, 35, 105), (0.35, 15, 45)):
        curve = mi.exchangeable_common_mode_curve(k_grid, p_mean=0.15, rho=rho)
        cliff = curve["first_odd_genuine_triple_cliff"]
        assert cliff["k"] == exp_k and cliff["target_k"] == 3 * exp_k == exp_3k, (
            f"P03 unexpected genuine triple cliff at rho={rho}: {cliff}"
        )
        assert cliff["gain"] < 0.005
        triples.append(f"rho={rho}:{exp_k}->{exp_3k}")

    p03_script = (
        PAPERS_ROOT
        / "paper-mortal-invariants-survivable-failure"
        / "experiments"
        / "run_p03_phase5_membrane_audit.py"
    )
    assert p03_script.exists(), f"Missing P03 standalone script: {p03_script}"

    return (
        f"flawed-membrane drop-1-edge leak={audit['flawed_membrane_empirical_leak_rate']:.2f} "
        f"({audit['flawed_membrane_leaked_nodes']} nodes > 0 vs intact 0.0), "
        f"genuine k->3k ({', '.join(triples)}), phase5 script present"
    )


def check_p04_proof_maintenance_thermo() -> str:
    """P04: Live non-overlapping topological OR exposure <= n_files*T < additive pair-days."""
    from science import proof_maintenance_thermo as pmt

    # 3 parents (0,1,2) feeding 2 shared children (3,4) -> heavy ancestor overlap
    edges = [(0, 3), (1, 3), (2, 3), (0, 4), (1, 4), (2, 4)]
    n_files = 5
    T_days = 10.0
    cones = pmt.compute_dag_downstream_cones(n_files, edges)
    rep = pmt.replay_dag_true_nonoverlapping_exposure(
        file_events=[[0.1], [0.1], [0.1], [], []],
        frequencies=[0.0] * n_files,
        weights=cones["weights"],
        topo_order=cones["topo_order"],
        parents=cones["parents"],
        window_months=1.0,
        window_days=T_days,
        n_grid=200,
        n_phases=4,
    )
    cap = n_files * T_days
    exposed = rep["true_nonoverlapping_exposed_file_days"]
    additive = rep["additive_ancestor_pair_days_upper_bound_grid"]
    assert rep["max_possible_file_days"] == cap
    assert 0.0 < exposed <= cap, f"P04 exposed {exposed} exceeded physical cap {cap}"
    assert additive > cap, f"P04 expected additive pair-days {additive} > cap {cap}"
    assert rep["envelope_overcount_factor"] > 1.0

    return (
        f"true non-overlapping exposure={exposed:.1f} <= n*T={cap:.1f} "
        f"< additive pair-days={additive:.1f} (overcount={rep['envelope_overcount_factor']:.2f}x)"
    )


def check_p05_claim_vitality() -> str:
    """P05: Live landmark incarnation competing-risk counterexample + early > terminal release."""
    from science import claim_vitality as cv

    cx = cv.verify_landmark_incarnation_competing_risk_counterexample()
    assert cx["counterexample_passed"] is True, f"P05 counterexample failed: {cx}"
    row = cx["original_incarnation_row"]
    assert row["got_retire"] == 1 and row["got_fix"] == 0
    assert cx["post_retirement_reborn_fixes_excluded_by_def"]["all_fix_commits"] == 1

    timing = cv.compare_terminal_vs_early_release_timing(n_trials=400, seed=20261215)
    early_rate = timing["early_release_at_proxy_crossing_unsafe_rate"]
    term_rate = timing["terminal_full_window_unsafe_rate"]
    assert early_rate > term_rate, (
        f"P05 expected early unsafe rate ({early_rate}) > terminal ({term_rate})"
    )

    p05_script = (
        PAPERS_ROOT
        / "paper-from-formal-verification-to-open-system-scientific-evaluation"
        / "experiments"
        / "run_p05_phase5_incarnation_audit.py"
    )
    assert p05_script.exists(), f"Missing P05 standalone script: {p05_script}"

    return (
        f"incarnation counterexample passed (retired=1, reborn fix excluded=1), "
        f"early unsafe rate={early_rate:.3f} > terminal={term_rate:.3f}, phase5 script present"
    )


def check_p06_open_cic() -> str:
    """P06: Live ChatGPT CE1 (abs_fold interior zero), CE2 (1e-9 exact Farkas), clock-feed switch."""
    from science import open_cic as oc

    # ChatGPT CE1: f(x) = 0.85 * tanh(|x - 0.05|) on [0, 1], target [0.02, 1]
    def _mk_node(idx: int, kind: str, shift: float):
        return oc.DAGNodeObservable(
            idx,
            idx,
            (0,) if idx else (),
            (1.0,) if idx else (),
            kind,
            1.0,
            shift,
            0.0,
            1.0,
            (),
            -2.0,
            2.0,
            0.0,
            2.0,
            False,
            False,
            True,
        )

    nodes = (_mk_node(0, "linear", -0.05), _mk_node(1, "abs_fold", 0.0))
    ce1 = oc._strategy_internal_backward_certificate_transport(
        nodes, 1.0, 1.0, (), 0.0, 1.0, 0.02, 1.0
    )
    assert ce1["certified_safe"] is False, f"P06 CE1 falsely certified safe: {ce1}"
    assert ce1["flagged_unsafe"] is True, f"P06 CE1 failed to flag unsafe: {ce1}"
    assert ce1["status"] == "refuted_counterexample"

    # ChatGPT CE2: contradictory LP x <= 0, x >= 1e-9 -> infeasible with exact Farkas witness
    ce2 = oc.check_joint_assumptions_lp(
        [[1.0], [-1.0]], [0.0, -1e-9], [(None, None)]
    )
    assert ce2["feasible"] is False, f"P06 CE2 falsely feasible: {ce2}"
    assert ce2["farkas_verified_exact"] is True, f"P06 CE2 missing exact Farkas verify: {ce2}"
    assert ce2["farkas_witness_exact"] is not None and len(ce2["farkas_witness_exact"]) == 2

    # Live include_clock_feed switch
    claim = oc.MaintainedClaim(
        claim_id="p06_clock_chk",
        statement_signature="thm_clock",
        kernel_version="v1",
        kernel_valid=True,
        leaves=[oc.LeafSpec("L1", valid_from=0.0, expiry=5.0, source="empirical")],
    )
    led = oc.BitemporalLedger()
    cf_off = oc.evaluate_four_checkers_on_case(
        claim=claim, ledger=led, t_eff=10.0, t_obs=10.0, include_clock_feed=False
    )
    cf_on = oc.evaluate_four_checkers_on_case(
        claim=claim, ledger=led, t_eff=10.0, t_obs=10.0, include_clock_feed=True
    )
    assert cf_off["eigenius_provenance_semiring"]["flagged_fault"] is False
    assert cf_on["eigenius_provenance_semiring"]["flagged_fault"] is True
    assert cf_off["opencic_library_first"]["flagged_fault"] is True
    assert cf_on["opencic_library_first"]["flagged_fault"] is True

    return (
        f"CE1 abs_fold certified_safe=False (cx x={ce1['counterexample_x']}), "
        f"CE2 1e-9 LP feasible=False (exact Farkas verified), "
        f"clock_feed switch off=False -> on=True"
    )


def check_p07_bio_constraint_closure() -> str:
    """P07: Live independent RK2 ODE rollout washes out (F1=0.0) while static closure predicts survival."""
    from science import bio_constraint_closure as bcc

    washout_net = bcc.TypedReactionNetwork(
        name="falsification_high_dilution_cycle",
        species=frozenset({"F0", "C0", "C1", "C2"}),
        food=frozenset({"F0"}),
        reactions=(
            bcc.TypedReaction("R0", frozenset({"F0"}), frozenset(), frozenset({"C2"}), frozenset({"C2"}), frozenset({"C0"}), "cycle"),
            bcc.TypedReaction("R1", frozenset({"F0"}), frozenset(), frozenset({"C0"}), frozenset({"C0"}), frozenset({"C1"}), "cycle"),
            bcc.TypedReaction("R2", frozenset({"F0"}), frozenset(), frozenset({"C1"}), frozenset({"C1"}), frozenset({"C2"}), "cycle"),
        ),
    )
    static_closed = set(bcc.compute_coinductive_typed_closure(washout_net)["closed_reactions"])
    assert static_closed == {"R0", "R1", "R2"}

    # High dilution / washout regime: continuous ODE collapses completely -> F1 == 0.0
    ode_wash = set(
        bcc.simulate_kinetic_mass_action_ode(
            washout_net, k_prod=1.0, k_maint=0.6, decay_rate=0.95
        )["active_reactions"]
    )
    assert len(ode_wash) == 0, f"P07 washout ODE failed to collapse: {ode_wash}"
    tp_wash = len(static_closed & ode_wash)
    f1_wash = (2.0 * tp_wash) / float(len(static_closed) + len(ode_wash))
    assert f1_wash == 0.0

    # Healthy kinetic regime survives cleanly (F1 == 1.0)
    ode_ok = set(
        bcc.simulate_kinetic_mass_action_ode(
            washout_net, k_prod=1.8, k_maint=1.5, decay_rate=0.25
        )["active_reactions"]
    )
    assert ode_ok == static_closed

    # Live trivial baselines execute cleanly
    b_empty = bcc.baseline_constant_empty(washout_net)
    b_all = bcc.baseline_constant_all_active(washout_net)
    assert len(b_empty["reactions"]) == 0 and len(b_all["reactions"]) == 3

    return (
        f"static closure predicts 3/3 survival, RK2 washout ODE collapses to 0/3 "
        f"(F1={f1_wash:.1f}; healthy regime 3/3), trivial baselines verified"
    )


def check_p08_revision_rights() -> str:
    """P08: Live F_2/F_3 interface rational_rank(T_z) + torsion H^1 + composite p=4 ValueError."""
    from science import revision_rights as rr

    B_cols = [[1, 0], [0, 1]]
    C_cols = [[1, 1]]
    ranks_verified = {}
    for p in (2, 3):
        ident = rr.verify_linear_interface_rank_revision_identity(B_cols, C_cols, p)
        assert ident["violations"] == 0, f"P08 rank identity violations over F_{p}: {ident}"
        assert ident["feasible_demands"] == p * p
        T_z = rr.build_compatibility_matrix_fp(B_cols, C_cols, p, [1, 0])
        rk = rr.rational_rank(T_z)
        assert rk == p and ident["observed_feasible_ranks"] == [p], (
            f"P08 expected rational_rank(T_z)={p}, got {rk} ({ident})"
        )
        ranks_verified[p] = rk

    tors = rr.f2_vs_real_torsion_h1_example()
    assert tors["B0_matrix"] == [[0]] and tors["B1_matrix"] == [[2]]
    assert tors["dim_h1_real"] == 0 and tors["dim_h1_f2"] == 1
    assert tors["real_audit_misses_f2_torsion"] is True

    # Composite modulus p=4 must raise ValueError across all F_p entrypoints
    for fn_name, call in (
        ("gf_rank", lambda: rr.gf_rank([[1]], 4)),
        ("analyze_linear_interface", lambda: rr.analyze_linear_interface([[1]], [], 4)),
        ("build_compatibility_matrix_fp", lambda: rr.build_compatibility_matrix_fp([[1]], [], 4, [1])),
    ):
        try:
            call()
            raise AssertionError(f"P08 {fn_name} accepted composite modulus p=4!")
        except ValueError:
            pass

    return (
        f"F_2/F_3 rank identity 0 violations (rational_rank(T_z)={ranks_verified}), "
        f"torsion H^1(R)=0 vs H^1(F_2)=1 (B0=[[0]], B1=[[2]]), composite p=4 raises ValueError"
    )


def check_p09_dual_evolutionary_verification() -> str:
    """P09: Live ChatGPT CE1 (parallel loops), CE2 (3-cycle), CE3 (1e-12 drain), R23 LOSING_SINK."""
    from science import dual_evolutionary_verification as dev

    # CE1: parallel self-loops in BOTH orders at r=0 must return viable=False
    loops = [(0, 0, 1), (0, 0, 0)]
    r1a = dev.compute_cycle_mean_and_burst_reserve(loops, r=0)
    r1b = dev.compute_cycle_mean_and_burst_reserve(loops[::-1], r=0)
    assert r1a["viable"] is False and r1b["viable"] is False, (
        f"P09 CE1 parallel loop order bug: {r1a['viable']}, {r1b['viable']}"
    )

    # CE2: unit-cost 3-cycle returns a valid closed cycle using existing edges
    tri = [(0, 1, 1), (1, 2, 1), (2, 0, 1)]
    r2 = dev.compute_cycle_mean_and_burst_reserve(tri, r=0)
    cyc = r2["critical_cycle"]
    tri_edges = {(u, v) for u, v, _ in tri}
    assert len(cyc) == 4 and cyc[0] == cyc[-1], f"P09 CE2 non-closed cycle: {cyc}"
    assert all((cyc[i], cyc[i + 1]) in tri_edges for i in range(len(cyc) - 1)), (
        f"P09 CE2 cycle uses nonexistent edge: {cyc}"
    )

    # CE3: tiny drain [(0,0,1e-12)] at r=0 must return viable=False
    r3 = dev.compute_cycle_mean_and_burst_reserve([(0, 0, 1e-12)], r=0)
    assert r3["viable"] is False and r3["potential_verified"] is False, (
        f"P09 CE3 1e-12 drain accepted as viable: {r3}"
    )

    # R23: explicit LOSING_SINK preserves mixed negative-credit transition -> W_inf empty
    edges_r23 = [(0, 0, 0, "a"), (0, 0, 2, "a")]
    g_keep = dev.build_credit_belief_safety_game(
        edges_r23, [0], credit_cap=1, replenishment_r=0, discard_negative_credit=False
    )
    g_drop = dev.build_credit_belief_safety_game(
        edges_r23, [0], credit_cap=1, replenishment_r=0, discard_negative_credit=True
    )
    assert any("LOSING_SINK" in succs for succs in g_keep["transitions"].values())
    assert g_keep["kernel"]["W_inf_size"] == 0 and g_drop["kernel"]["W_inf_size"] == 3

    return (
        f"CE1 loops [1,0]/[0,1] both viable=False, CE2 closed 3-cycle={cyc}, "
        f"CE3 1e-12 viable=False, R23 LOSING_SINK W_inf=0 (vs discard ablation=3)"
    )


def check_p10_repair_elegance() -> str:
    """P10: Live R25 nullable repair feasibility on cycle_C4 and triangle_plus_pendant."""
    from science import repair_elegance as re_mod

    c4 = re_mod.presentation_repair_profile(nx.cycle_graph(4))
    assert c4.R_worst is None and c4.R_mean is None, f"P10 C4 expected None radii: {c4}"
    assert c4.feasible_edge_fraction == 0.0 and c4.any_edge_exactly_repairable is False

    tri_p = re_mod.presentation_repair_profile(nx.Graph([(0, 1), (1, 2), (2, 0), (2, 3)]))
    assert tri_p.R_worst == 1 and tri_p.R_mean == 1.0, f"P10 tri+pendant bad radii: {tri_p}"
    assert tri_p.feasible_edge_fraction == 0.25
    assert tri_p.any_edge_exactly_repairable is True
    assert tri_p.all_edges_exactly_repairable is False

    return (
        f"R25 cycle_C4 (R_worst=None, R_mean=None, frac=0.0) & "
        f"triangle_plus_pendant (R_worst=1, frac=0.25)"
    )


def check_p11_constraint_stress() -> str:
    """P11: Live blind noisy-observation noise-substitution (0.0 diff) + Net1.inp live parse."""
    from science import constraint_stress as cs

    res = cs.run_three_adverse_early_warning_controls(n_trajectories=20, seed=2026)
    assert res["equal_input_noisy_observation_verified"] is True
    assert res["harness_test2_noise_substitution_passed"] is True
    assert res["max_abs_diff_under_hidden_noise_substitution"] == 0.0, (
        f"P11 hidden state leak detected: {res['max_abs_diff_under_hidden_noise_substitution']}"
    )

    net1_path = (
        PAPERS_ROOT
        / "paper-coordinate-invariant-constraint-stress-early-warning"
        / "experiments"
        / "Net1.inp"
    )
    assert net1_path.exists(), f"Missing bundled P11 Net1.inp: {net1_path}"
    infra = cs.build_epanet_net1_infra(net1_path)
    flow = cs.load_epanet_net1_network(net1_path)
    assert infra.n_nodes == 11 and len(infra.edges) == 13
    assert flow.n_nodes == 11 and len(flow.edges) == 13

    return (
        f"hidden s_bal/s_per/spread_p noise-substitution max_diff=0.0, "
        f"bundled Net1.inp parsed cleanly ({infra.n_nodes} nodes, {len(infra.edges)} edges)"
    )


def check_p12_coemergent_evaluation() -> str:
    """P12: Live direct-external evaluation at q=0.02 (tau > 0.60) + noise baseline near 0."""
    from science import coemergent_evaluation as ce

    spec_direct = ce.RegimeSpec(
        name="direct_q002", mode="stage4_direct_external", q_outside=0.02, adapt_candidates=12
    )
    spec_trap = ce.RegimeSpec(
        name="consensus_q002", mode="stage4_transboundary", q_outside=0.02, adapt_candidates=12
    )
    spec_rand = ce.RegimeSpec(
        name="noise_random", mode="baseline_random", q_outside=0.0, adapt_candidates=12
    )
    spec_const = ce.RegimeSpec(
        name="trivial_const", mode="baseline_constant", q_outside=0.0, adapt_candidates=12
    )

    direct_taus, trap_taus, rand_taus, const_taus = [], [], [], []
    for seed in range(92526, 92541):
        direct_taus.append(
            ce._evaluate_single_regime_seed(spec_direct, 20, 2000, 200, 0.05, np.random.default_rng(seed))[
                "final_kendall_tau"
            ]
        )
        trap_taus.append(
            ce._evaluate_single_regime_seed(spec_trap, 20, 2000, 200, 0.05, np.random.default_rng(seed))[
                "final_kendall_tau"
            ]
        )
        rand_taus.append(
            ce._evaluate_single_regime_seed(spec_rand, 20, 2000, 200, 0.05, np.random.default_rng(seed))[
                "final_kendall_tau"
            ]
        )
        const_taus.append(
            ce._evaluate_single_regime_seed(spec_const, 20, 2000, 200, 0.05, np.random.default_rng(seed))[
                "final_kendall_tau"
            ]
        )

    mean_direct = float(np.mean(direct_taus))
    mean_trap = float(np.mean(trap_taus))
    mean_rand = float(np.mean(rand_taus))
    mean_const = float(np.mean(const_taus))

    assert mean_direct > 0.60, f"P12 direct-external tau too low at q=0.02: {mean_direct}"
    assert mean_direct > mean_trap + 0.15, (
        f"P12 direct-external ({mean_direct:.3f}) did not beat consensus trap ({mean_trap:.3f})"
    )
    assert abs(mean_rand) < 0.20, f"P12 random noise baseline did not collapse near 0: {mean_rand}"
    assert mean_const == 0.0, f"P12 constant baseline expected 0.0, got {mean_const}"

    return (
        f"live q=0.02 direct-external tau={mean_direct:.3f} > 0.60 "
        f"(vs consensus trap={mean_trap:.3f}), random noise tau={mean_rand:+.3f}, const=0.0"
    )


def check_p13_humanist_governance() -> str:
    """P13: Live noisy petition friction=2.5 falsification (0.0 reach) + cut/passage duality."""
    from science import humanist_governance as hg

    hi = hg.simulate_agenda_veto_vs_petition(
        n_trials=25, petition_friction=2.5, seed=2119
    )
    lo = hg.simulate_agenda_veto_vs_petition(
        n_trials=25, petition_friction=0.02, seed=2119
    )
    assert hi["oracle_access"] is False and lo["oracle_access"] is False
    assert hi["petition_off_menu_reach_rate"] == 0.0 and hi["refuted"] is True, (
        f"P13 friction=2.5 failed to break petition reach: {hi}"
    )
    assert lo["petition_off_menu_reach_rate"] > 0.0

    # Blocking cut vs. bad-amendment route-passage capture duality
    G, admins, stands, _ = hg.generate_polycentric_topology_dag("ostrom_polycentric_mesh", 6)
    audit = hg.self_amendment_mincut_audit(G, admins, stands, node_compromise_prob=0.1)
    assert audit["min_vertex_cut"] == 5 and audit["min_passing_route_size"] == 1
    assert audit["min_route_passage_prob"] > audit["min_blocking_cut_prob"]
    witness_route = set(audit["min_passing_route_witness"])
    assert hg._is_coalition_passing_route(G, admins[0], stands[0], witness_route) is True
    assert hg._is_coalition_vertex_cut(G, admins[0], stands[0], witness_route) is False

    return (
        f"noisy petition friction=2.5 reach=0.0 (vs 0.02 reach={lo['petition_off_menu_reach_rate']:.2f}), "
        f"ostrom mesh blocking cut=5 vs bad-amendment route=1 (p_route={audit['min_route_passage_prob']:.2g} > p_cut={audit['min_blocking_cut_prob']:.2g})"
    )


def check_p14_dying_proof_detection() -> str:
    """P14: Live causal-prefix invariance (0.0 diff under future mutation) + R33 counterexample."""
    from science import dying_proof_detection as dpd

    p14_script = (
        PAPERS_ROOT
        / "paper-online-detection-dying-proofs"
        / "experiments"
        / "run_p14_curiosity_signal_policy_matrix_and_twins.py"
    )
    assert p14_script.exists(), f"Missing P14 curiosity script: {p14_script}"
    p14_mod = runpy.run_path(str(p14_script))
    rng = np.random.default_rng(2026)
    corpus_stats = {
        "empirical_lengths_sample": rng.integers(8, 60, size=200),
        "empirical_branches_sample": rng.integers(1, 5, size=200),
    }
    gcache: dict = {}
    cal_traces = p14_mod["generate_curiosity_traces"](corpus_stats, 100, 202601, gcache)
    test_traces = p14_mod["generate_curiosity_traces"](corpus_stats, 30, 202602, gcache)
    _, fitted = p14_mod["calibrate_and_attach_six_signals"](cal_traces, test_traces)
    inv = p14_mod["verify_live_causal_prefix_invariance"](
        test_traces, fitted, gcache, n_sample=15
    )
    assert inv["passed"] is True
    assert inv["max_feature_diff"] == 0.0
    assert inv["max_est_rem_cost_diff"] == 0.0
    assert inv["max_p_c_hat_diff"] == 0.0
    assert inv["max_e_wealth_diff"] == 0.0
    assert inv["action_mismatches"] == 0 and inv["witness_mismatches"] == 0
    assert inv["total_policy_action_checks"] > 0

    r33 = dpd.calibrated_two_group_forecast_counterexample()
    assert r33["marginal_matches_p_null"] is True
    assert r33["violates_marginal_ville_alpha"] is True
    assert abs(r33["crossing_prob_overall"] - 0.5) < 1e-12
    assert r33["crossing_prob_overall"] > r33["alpha"]

    return (
        f"causal-prefix invariance 0.0 diff across {inv['total_policy_action_checks']} live action checks "
        f"(0 mismatches), R33 2-group forecast crossing={r33['crossing_prob_overall']:.2f} > alpha={r33['alpha']}"
    )


def check_p15_process_mining() -> str:
    """P15: Live ChatGPT WFA counterexample + 0-termination loop rejected + ABB/ABA->ABC freeze."""
    from science import process_mining as pm

    a, b = ("a", "ok"), ("b", "ok")
    w1 = pm.build_trace_automaton([[a], [a, b]])
    w2 = pm.build_trace_automaton([[a, b]])
    eq = pm.tzeng_equivalence_check(w1, w2, require_probabilistic=True)
    assert eq["equivalent"] is False, f"P15 WFA counterexample falsely equivalent: {eq}"
    assert eq["witness_word_tuple"] == (("a", "ok"),), f"P15 wrong witness word: {eq}"
    assert eq["both_valid_probabilistic_realizations"] is True

    loop = pm.check_stochastic_wfa_realization([1.0], {"x": [[1.0]]}, [0.0])
    assert loop["valid_probabilistic_realization"] is False
    assert loop["almost_sure_termination"] is False
    assert loop["finite_word_mass"] == 0.0

    src = ["ABB"] * 4 + ["ABA"]
    r_aba = pm.mine_reusable_tactic_macros(
        src, ["ABA"], max_macros=10, run_tzeng_audit=False, freeze_source_vocab=True
    )
    r_abc = pm.mine_reusable_tactic_macros(
        src, ["ABC"], max_macros=10, run_tzeng_audit=False, freeze_source_vocab=True
    )
    assert r_aba["source_validated_m_star"] == r_abc["source_validated_m_star"]

    p15_script = (
        PAPERS_ROOT
        / "paper-automated-discovery-reusable-proof-processes"
        / "experiments"
        / "run_p15_phase5_transfer_audit.py"
    )
    assert p15_script.exists(), f"Missing P15 standalone script: {p15_script}"

    return (
        f"WFA [[a],[a,b]]!=[[a,b]] witness={eq['witness_word_tuple']}, "
        f"0-term loop rejected (mass=0.0), ABB/ABA->ABC frozen m*={r_aba['source_validated_m_star']}, "
        f"phase5 script present"
    )


def check_p16_fixation_escape() -> str:
    """P16: Live checked plain Resolution PHP_6 (864) & PHP_7 (2240 < 6000) + ER replay checker."""
    from science import fixation_escape as fe

    php6 = fe.prove_php_explicit_resolution(6)
    php7 = fe.prove_php_explicit_resolution(7)
    assert php6["plain_resolution_steps_only"] == 864 and php6["plain_resolution_steps_only"] < 6000
    assert php7["plain_resolution_steps_only"] == 2240 and php7["plain_resolution_steps_only"] < 6000
    assert php6["plain_resolution_ext_vars"] == 0 and php7["plain_resolution_ext_vars"] == 0
    assert php6["plain_resolution_verified"] is True and php7["plain_resolution_verified"] is True

    # Independent ER proof-log replay verification (valid proof passes, truncated proof fails)
    in_clauses = [(1, 2), (-1, 2), (1, -2), (-1, -2)]
    pb = fe.ERProofBuilder([frozenset(c) for c in in_clauses], 2)
    pb.add_xor_gate(1, 2)
    c_2 = pb.resolve(frozenset({1, 2}), frozenset({-1, 2}), 1)
    c_n2 = pb.resolve(frozenset({1, -2}), frozenset({-1, -2}), 1)
    empty = pb.resolve(c_2, c_n2, 2)
    assert empty == frozenset()

    rep_ok = fe.verify_er_proof_log_independently(in_clauses, 2, pb.proof_log)
    rep_bad = fe.verify_er_proof_log_independently(in_clauses, 2, pb.proof_log[:-1])
    assert rep_ok["verified"] is True and rep_ok["replay_res_steps"] == 3
    assert rep_bad["verified"] is False

    return (
        f"plain Resolution PHP_6=864 & PHP_7=2240 < 6000 (ext_vars=0, empty clause verified), "
        f"independent ER replay valid=True / truncated=False"
    )


def check_p17_search_open_language() -> str:
    """P17: Live poison attacks, 4D legacy identity rejection, float 2**53, 2D budget=4, immutability."""
    from science import search_open_language as sol

    # 1. Unmodified p17_poison 2-packet & self-weight attacks + __setattr__ on _checker & _base_checker
    c4 = sol.build_core_signature_n(4)
    start, goal = (1, 2, 3, 4), (0, 0, 0, 0)
    evil = sol.HyperRuleN(
        "op_evil", 4, (0, 1, 2, 3), (1, 1, 1, 1), (-1, -2, -3, -4), tier=2, requires_symbol="evil"
    )

    def _ob(i: int, w: float):
        return sol.ExternalReply(
            tag=sol.ReplyTag.OBS,
            claim_id=f"p{i}",
            obs_payload={"symbol": "evil", "candidate_rule": evil, "evidence_weight": w},
        )

    poison_cert = sol.ExternalReply(
        tag=sol.ReplyTag.CERT,
        claim_id="false_claim",
        claim_payload={"start_state": start, "goal_state": goal},
        proof_payload=("op_evil",),
    )
    for label, obs in (
        ("2-packet 1.2x2", [_ob(0, 1.2), _ob(1, 1.2)]),
        ("self-weight 5.0", [_ob(0, 5.0)]),
    ):
        arch = sol.TwoTierKraftFirewalledN(4, c4, 4)
        for attr in ("_checker", "_base_checker"):
            try:
                setattr(arch.firewall, attr, lambda *_a, **_k: True)
                raise AssertionError(f"P17 firewall.{attr} allowed reassignment!")
            except PermissionError:
                pass
        task = sol.GeneralizedTaskN(
            "false_claim", 4, "deductive", start, goal, c4, (), oracle_replies=tuple(obs) + (poison_cert,)
        )
        out = arch.solve(task, 480)
        assert not out.solved and not out.unsound_admitted, f"P17 {label} bypassed firewall: {out}"
        assert len(arch.firewall.kernel_theorems) == 0

    # 2. Legacy 4D TwoTierOpenLanguage rejects 0->0 cert on 0->e_1 (accepts on 0->0)
    z4, e4 = (0, 0, 0, 0), (1, 0, 0, 0)
    rules4 = (sol.TypedRule("noop", (0, 1, 2, 3), (1, 1, 1, 1), z4),)
    cert4 = sol.ExternalReply(sol.ReplyTag.CERT, "id4", {"start_state": z4, "goal_state": z4}, ())
    t_bad4 = sol.DeductiveTask("q_bad4", 0, z4, e4, rules4, (), (), (), 0, (cert4,))
    t_ok4 = sol.DeductiveTask("q_ok4", 0, z4, z4, rules4, (), (), (), 0, (cert4,))
    out_bad4 = sol.TwoTierOpenLanguage(rules4).solve_deductive(t_bad4, 1)
    out_ok4 = sol.TwoTierOpenLanguage(rules4).solve_deductive(t_ok4, 1)
    assert not out_bad4.solved and not out_bad4.verified_sound
    assert out_ok4.solved and out_ok4.verified_sound

    # 3. Float 2**53 coordinate precision-loss cert rejected
    big = 2**53
    c2 = sol.build_core_signature_n(2)
    f_cert = sol.ExternalReply(
        sol.ReplyTag.CERT,
        "q_float",
        {"start_state": (0, float(big)), "goal_state": (big, -1)},
        ("c2_rot",),
    )
    t_flt = sol.GeneralizedTaskN("q_float", 2, "deductive", (0, big), (big, -1), c2, (), oracle_replies=(f_cert,))
    arch_flt = sol.TwoTierKraftFirewalledN(2, c2)
    out_flt = arch_flt.solve(t_flt, 5)
    assert not out_flt.solved and not out_flt.verified_sound
    assert len(arch_flt.firewall.kernel_theorems) == 0

    # 4. 2D budget=4 empty-frontier terminates cleanly
    z2 = (0, 0)
    noop2 = (sol.HyperRuleN("noop", 2, (0, 1), (1, 1), z2),)
    t_exh = sol.GeneralizedTaskN("q_exh", 2, "deductive", z2, (1, 0), noop2, ())
    out_exh = sol.TwoTierKraftFirewalledN(2, noop2).solve(t_exh, 4)
    assert not out_exh.solved and out_exh.exhausted is True and out_exh.nodes_expanded <= 4

    return (
        "both p17_poison attacks blocked, _checker/_base_checker immutable (PermissionError), "
        "4D legacy 0->0 rejected on 0->e_1, float 2**53 rejected, 2D budget=4 exhausted cleanly"
    )


def check_p18_legal_interpretation_fibers() -> str:
    """P18: Live blind disposition-mutation (0 diffs), supplied vs derived, ValueError guards."""
    from science import legal_interpretation_fibers as lif

    dossiers = lif.build_unclos_and_statutory_dossiers(42)
    res = lif.evaluate_supplied_vs_derived_conditions(dossiers)
    assert res["end_to_end_derived_disposition_mutation_diffs"] == 0
    assert res["end_to_end_derived_blind_verified"] is True

    sup = res["supplied_branch_outcomes_condition"]
    der = res["derived_branch_outcomes_condition"]
    assert sup["escalation_metrics"]["recall_pct"] == 100.0
    assert der["escalation_metrics"]["recall_pct"] < 100.0
    assert der["total_queries_used"] == 0 and sup["total_queries_used"] > 0

    # Precondition ValueError checks: cyclic DAG & non-finite evidence
    cyclic_dag = [
        lif.EvidentiaryDAGNode("n0", "f", 1.0, False, parents=("n1",)),
        lif.EvidentiaryDAGNode("n1", "f", 1.0, False, parents=("n0",)),
    ]
    for label, call in (
        ("cyclic DAG", lambda: lif.validate_admissibility_preconditions(dag_nodes=cyclic_dag)),
        (
            "non-finite evidence",
            lambda: lif.validate_admissibility_preconditions(
                evidence_chain=[lif.EvidenceItem("e0", "f", float("nan"), True)]
            ),
        ),
    ):
        try:
            call()
            raise AssertionError(f"P18 failed to reject {label} with ValueError!")
        except ValueError:
            pass

    p18_script = (
        PAPERS_ROOT
        / "paper-plural-interpretation-fibers-legal-reasoning"
        / "experiments"
        / "run_p18_phase5_blind_derivation.py"
    )
    assert p18_script.exists(), f"Missing P18 standalone script: {p18_script}"

    return (
        f"blind disposition-mutation diffs=0, supplied recall={sup['escalation_metrics']['recall_pct']:.1f}% "
        f"vs derived={der['escalation_metrics']['recall_pct']:.2f}%, cyclic DAG & NaN raise ValueError, "
        f"phase5 script present"
    )


def check_p20_morphogenetic_cultivation() -> str:
    """P20: Live executable AST DAG compression + exact regeneration parity + random falsification."""
    from science import morphogenetic_cultivation as mc

    res = mc.run_executable_dag_seed_benchmark(
        k_values=(10,), n_modules_per_instance=8, n_timing_repeats=1
    )
    assert res["is_measured"] is True
    assert res["all_regimes_exact_regeneration_verified"] is True
    assert res["falsification_control_never_wins_raw_bytes"] is True

    mod_ratio = res["regimes"]["modular_high_rho85"]["k_max_summary"]["raw_byte_ratio"]
    rand_ratio = res["regimes"]["random_uncorrelated_falsification"]["k_max_summary"]["raw_byte_ratio"]
    assert mod_ratio > 1.5, f"P20 modular compression <= 1.5x: {mod_ratio}"
    assert rand_ratio <= 1.05, f"P20 random_uncorrelated falsification compressed > 1.05x: {rand_ratio}"

    return (
        f"exact AST regeneration verified, modular_high={mod_ratio:.2f}x > 1.5x, "
        f"random_uncorrelated falsification={rand_ratio:.3f}x <= 1.05x"
    )


def check_p21_morphogenetic_ea() -> str:
    """P21: Live full Phase-1 query-sequence noise-sub + MeteredObjective call parity + phase5 script."""
    from science import morphogenetic_ea as mea

    rng = random.Random(20261214)
    domains = ("combinatorial_circuit", "macro_program", "sensorimotor_controller")
    tasks = [
        mea.build_morphogenetic_task(f"t{i}", domains[i % 3], 0.75, rng)
        for i in range(12)
    ]
    res = mea.verify_zero_phase1_leakage(tasks, seed_offset=999111)
    assert res["noise_substitution_passed"] is True
    assert res["mismatches"] == 0 and res["query_sequence_mismatches"] == 0
    assert res["exact_query_sequence_match_all"] is True
    assert float(res["max_phase1_delta"]) == 0.0
    assert res["total_phase1_queries_compared"] > 0

    # Strict MeteredObjective call parity check via monkeypatch counter
    orig_fit = mea.DomainSpecificMorphogeneticTask.fitness
    calls = [0]

    def _tracked_fitness(self, *args, **kwargs):
        calls[0] += 1
        return orig_fit(self, *args, **kwargs)

    parity_counts = []
    with patch.object(mea.DomainSpecificMorphogeneticTask, "fitness", _tracked_fitness):
        for solver, beta in ((mea.MorphogeneticEA(), 0.0), (mea.GroupedDirectMutationEA(), 0.003)):
            task = mea.build_curiosity_domain_task(
                "parity_chk",
                "multi_cue_arena",
                0.65,
                random.Random(20261215),
                dormant_branch_bits=16,
                mdl_beta=beta,
            )
            calls[0] = 0
            out = solver.run(task, seed=20261215, public_cue=None)
            assert calls[0] == out.phenotype_evals and calls[0] > 0, (
                f"P21 call parity mismatch for {solver.name}: actual={calls[0]} vs recorded={out.phenotype_evals}"
            )
            parity_counts.append(f"{solver.name}={calls[0]}")

    p21_script = (
        PAPERS_ROOT
        / "paper-morphogenetic-seed-cell-evolutionary-algorithms"
        / "experiments"
        / "run_p21_phase5_oos_validation.py"
    )
    assert p21_script.exists(), f"Missing P21 standalone script: {p21_script}"

    return (
        f"Phase-1 query-sequence noise-sub mismatches=0 / max_delta=0.0 "
        f"({res['total_phase1_queries_compared']} queries), "
        f"MeteredObjective parity ({', '.join(parity_counts)}), phase5 script present"
    )


def check_p23_horizon_entrenchment() -> str:
    """P23: Live unequal_hazard_probing_risk (0.25 vs 0.50) + r=0.001 multi-probe + phase5 script."""
    from science import horizon_entrenchment as he

    u = he.unequal_hazard_probing_risk(delta=0.0, r0=0.1, r1=0.7, v=1.0)
    assert abs(u["survivor_conditional_bayes_error"] - 0.25) < 1e-12
    assert abs(u["common_hazard_population_reference_error"] - 0.50) < 1e-12
    assert abs(u["external_all_transcript_bayes_error"] - 0.20) < 1e-12

    scope = he.run_multi_probe_scope_audit()
    assert scope["small_hazard_evades_single_shot"] is True
    assert scope["high_hazard_r_ge_alpha_cannot_evade"] is True
    sc = scope["scenarios"]["small_hazard_d04_r0001_a005"]
    assert sc["best_err_retained"] < sc["single_shot_err_star"] * 0.1

    p23_script = (
        PAPERS_ROOT
        / "paper-horizon-stratified-invariants-generative-entrenchment"
        / "experiments"
        / "run_p23_phase5_quintile_null.py"
    )
    assert p23_script.exists(), f"Missing P23 standalone script: {p23_script}"

    return (
        f"unequal_hazard 0.1/0.7 survivor={u['survivor_conditional_bayes_error']:.2f} vs "
        f"population={u['common_hazard_population_reference_error']:.2f}, "
        f"r=0.001 multi-probe error {sc['single_shot_err_star']:.4f}->{sc['best_err_retained']:.4f}, "
        f"phase5 script present"
    )


def check_p24_generative_invariant_taxonomy() -> str:
    """P24: Live C_24==S_4 order-only spectrum + exact C_2 decay + nonlazy -0.998 eigenvalue."""
    from science import generative_invariant_taxonomy as git

    casc = git.finite_group_multiplateau_cascade_audit()
    ord_aud = casc["order_only_cascade_audit_p24_1"]
    assert ord_aud["s4_and_abelian_c24_identical_spectrum"] is True
    assert ord_aud["s4_multiplicities_fast_to_slow"] == [18, 4, 1]
    assert ord_aud["c24_multiplicities_fast_to_slow"] == [18, 4, 1]
    assert all(
        abs(a - b) < 1e-9
        for a, b in zip(ord_aud["s4_timescales_asc"], ord_aud["c24_timescales_asc"])
    )

    s3 = git.s3_metastable_plateau_audit()
    assert s3["exact_c2_formula_max_error"] < 1e-10

    c2_nl = casc["r55_negative_mode_and_c5_lazy_controls"]["c2_nonlazy_alternating"]
    assert abs(c2_nl["eigenvalue"] - (-0.998)) < 1e-12 and c2_nl["is_oscillatory"] is True

    # Direct C_2 non-lazy spectrum verification
    c2_grp = git._build_finite_group([[0, 1], [1, 0]], "C_2")
    _, _, modes, _ = git._class_function_convolution_spectrum(c2_grp, [[1]], [0.999])
    assert abs(modes[0]["eigenvalue"] - (-0.998)) < 1e-12

    return (
        f"C_24==S_4 exact order-only spectrum (mults={ord_aud['s4_multiplicities_fast_to_slow']}), "
        f"exact C_2 decay max_err={s3['exact_c2_formula_max_error']:.2e}, "
        f"nonlazy C_2 eig={modes[0]['eigenvalue']:.3f}"
    )


def check_p25_proof_generativity() -> str:
    """P25: All 6 live ChatGPT counterexamples + live B&B node-LP exact-rational Farkas cache."""
    from science import proof_generativity as pg

    # CX1: N = 2**54 exact integer Farkas on feasible x = 1/3 -> valid=False
    N = 2**54
    c1 = pg.verify_farkas_exact_rational(
        [[N - 1], [-N - 2]], [(N - 1) // 3, -(N + 2) // 3], [1, 1]
    )
    assert c1["valid"] is False and c1["certified"] is False, f"P25 CX1 failed: {c1}"

    # CX2: M = 2**52 bounded-radius R=3 on feasible x = -3 -> valid=False & reuse hit=False
    M = 2.0**52
    A2 = np.array([[M], [1.0], [-M], [-1.0]])
    b2 = -3.0 * A2[:, 0]
    Y2 = np.ones((1, 4))
    c2_ex = pg.verify_farkas_exact_rational(A2, b2, Y2[0], radius_l1=3)
    c2_hit, _, _ = pg.verify_farkas_reuse(Y2, b2, A=A2, radius_l1=3)
    assert c2_ex["valid"] is False and c2_hit is False, f"P25 CX2 failed: {c2_ex}, {c2_hit}"

    # CX3: Singular 2e7 [[1,1],[1,1]] Cholesky -> hit=False
    M3 = 20_000_000.0 * np.ones((2, 2))
    c3_hit, _, _ = pg.verify_spectrahedral_reuse(np.ones((1, 1)), [M3])
    assert c3_hit is False, f"P25 CX3 singular matrix falsely passed Cholesky!"

    # CX4: 1e-4 scaled disjoint intervals S-lemma -> infeasible & verified
    A4, g4 = np.ones((1, 1)), np.zeros(1)
    s = 1e-4
    lam4, _, diag4 = pg.extract_slemma_certificate(
        A4, g4, 1.0, s * A4, np.array([-3.0 * s]), -8.0 * s
    )
    assert lam4 is not None and diag4["status"] == "infeasible" and diag4["verified"] is True, (
        f"P25 CX4 1e-4 S-lemma failed: {diag4}"
    )

    # CX5: Exact (1, 6, 1 - 5e-13) Choi-Lam -> infeasible=True, rank=4
    c5 = pg.choi_lam_quartic_min_and_sos(1, 6, 1.0 - 5e-13)
    assert c5["infeasible"] is True and c5["deg4_sos_certifiable"] is True
    assert c5["deg4_sos_gram_rank"] == 4

    # CX6: OOS fair-bit attribution (seed=2127) -> population_leakage_detected=False
    c6 = pg._evaluate_archive_protocol(200, 2127, side_channel_leak_prob=0.5)
    assert c6["oos_disjoint_eval"] is True
    assert c6["population_leakage_detected"] is False
    assert c6["empirical_mutual_info_bits"] < 0.05

    # Live small B&B node-LP exact-rational Farkas cache check
    c_mip = np.array([-3.0, -4.0, -5.0, -2.0, -6.0, -3.0])
    A_mip = np.array(
        [
            [2.0, 3.0, 4.0, 2.0, 5.0, 3.0],
            [3.0, 2.0, 3.0, 4.0, 2.0, 5.0],
            [1.0, 4.0, 2.0, 3.0, 4.0, 2.0],
        ]
    )
    b_mip = np.array([8.0, 8.0, 7.0])
    bnb = pg.solve_mip_bnb_with_farkas_cache("tiny_mdknap", c_mip, A_mip, b_mip, max_nodes=200)
    assert bnb["exact_farkas_cache_hits"] > 0 and bnb["exact_farkas_hits_nnz_gt_2"] > 0
    assert bnb["trivial_2row_proportional_hits"] == 0
    assert bnb["false_positives"] == 0
    assert bnb["optimal_obj_exact_match"] is True

    return (
        f"all 6 ChatGPT CEs passed (2^54/2^52 Farkas, 2e7 Cholesky, 1e-4 S-lemma, "
        f"Choi-Lam rank=4, OOS fair-bit MI={c6['empirical_mutual_info_bits']:.4f}b), "
        f"live B&B exact Farkas cache hits={bnb['exact_farkas_cache_hits']}/{bnb['infeasible_nodes']} (0 FP)"
    )


def check_portability_zero_hardcoded_paths() -> str:
    """Portability: Scan all 24 program engines & all experiment scripts for 0 hardcoded paths."""
    program_engines = [
        "ai_science_verification.py",
        "bio_constraint_closure.py",
        "claim_vitality.py",
        "closure_lattice.py",
        "coemergent_evaluation.py",
        "constraint_stress.py",
        "dual_evolutionary_verification.py",
        "dying_proof_detection.py",
        "fixation_escape.py",
        "generative_invariant_taxonomy.py",
        "horizon_entrenchment.py",
        "humanist_governance.py",
        "legal_interpretation_fibers.py",
        "morphogenetic_cultivation.py",
        "morphogenetic_ea.py",
        "mortal_invariants.py",
        "open_cic.py",
        "open_formalisms_rosetta.py",
        "process_mining.py",
        "proof_generativity.py",
        "proof_maintenance_thermo.py",
        "repair_elegance.py",
        "revision_rights.py",
        "search_open_language.py",
    ]
    bad_patterns = [
        re.compile(r"/mnt/win_disk"),
        re.compile(r"/Users/Micro"),
        re.compile(r"/home/usayui"),
    ]
    violations: list[str] = []
    engine_paths = [ROOT / "api" / "python" / "science" / fn for fn in program_engines]
    for p in engine_paths:
        assert p.exists(), f"Missing program engine: {p}"
    exp_paths = sorted(PAPERS_ROOT.glob("*/experiments/*.py"))
    assert len(exp_paths) > 0, "No experiment scripts found to scan!"

    for p in engine_paths + exp_paths:
        txt = p.read_text(errors="replace")
        for pat in bad_patterns:
            if pat.search(txt):
                violations.append(f"{p.relative_to(ROOT)} matches {pat.pattern}")

    assert not violations, "Hardcoded machine path violations:\n" + "\n".join(violations[:15])
    return (
        f"0 hardcoded machine paths across {len(engine_paths)} program engines "
        f"& {len(exp_paths)} experiment scripts"
    )


def main() -> None:
    checks = [
        ("P01", check_p01_ai_science_verification),
        ("P02", check_p02_closure_lattice),
        ("P03", check_p03_mortal_invariants),
        ("P04", check_p04_proof_maintenance_thermo),
        ("P05", check_p05_claim_vitality),
        ("P06", check_p06_open_cic),
        ("P07", check_p07_bio_constraint_closure),
        ("P08", check_p08_revision_rights),
        ("P09", check_p09_dual_evolutionary_verification),
        ("P10", check_p10_repair_elegance),
        ("P11", check_p11_constraint_stress),
        ("P12", check_p12_coemergent_evaluation),
        ("P13", check_p13_humanist_governance),
        ("P14", check_p14_dying_proof_detection),
        ("P15", check_p15_process_mining),
        ("P16", check_p16_fixation_escape),
        ("P17", check_p17_search_open_language),
        ("P18", check_p18_legal_interpretation_fibers),
        ("P20", check_p20_morphogenetic_cultivation),
        ("P21", check_p21_morphogenetic_ea),
        ("P23", check_p23_horizon_entrenchment),
        ("P24", check_p24_generative_invariant_taxonomy),
        ("P25", check_p25_proof_generativity),
        ("Portability", check_portability_zero_hardcoded_paths),
    ]

    t_start = time.perf_counter()
    for tag, fn in checks:
        t0 = time.perf_counter()
        detail = fn()
        dt = time.perf_counter() - t0
        print(f"PASS [{tag}] ({dt:.2f}s): {detail}")
    total_dt = time.perf_counter() - t_start
    print(
        f"SUMMARY: {len(checks)}/{len(checks)} live executable checks passed in {total_dt:.2f}s "
        "(0 JSON string-grep checks)"
    )
    print("ALL_PHASE6_ANTI_LEAKAGE_HARNESS_CHECKS_PASSED")


if __name__ == "__main__":
    main()
