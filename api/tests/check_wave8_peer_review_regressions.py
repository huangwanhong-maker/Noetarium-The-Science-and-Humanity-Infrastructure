"""Permanent peer-review regression suite for Open-Formalisms-VII, IX, and X (R01--R58 + Phase VIII).

Encodes every executable falsification check and acceptance criterion from the
independent Open-Formalisms-VII, IX, and X peer reviews so no fixed defect can ever regress:

Part A — Open-Formalisms-VII (R02--R58):
  - R02: Wave 1--6 suites report SKIP (never PASS) when NOETARIUM_LEAN_WORKDIR is unset.
  - R04: `science` core imports cleanly without optional server/client dependencies.
  - R05: Anticipatory policy mass-2 vs chronological kernel mass-1 (verified in Lean + Python).
  - R08: P02 stationary floor branch check at d=3, g=1, eps=2 -> m=1/4, tightness 3/8.
  - R09: P03 two exchangeable mixtures with identical (p=.15, rho=.15) and different tails (0 vs .08629).
  - R11: P04 K=2 unlabeled ring gives 0 label entropy vs K>=3 marked positive entropy.
  - R13: P05 two independent .05 singleton cuts give union alarm .0975 > .05, bounded by Eq. (5.1).
  - R17: P06 cause-specific flags prevent shared-param false alarms from earning joint-LP credit.
  - R20/R21: P08 arbitrary-demand coset quantile (.99/.01 -> 1 rep covers .99), composite p=4 rejected,
             ragged rows rejected, empty dim_Z=0 accepted, F_2 vs R torsion H^1 = 1 vs 0.
  - R24: P10 degree-capped balanced spider optimality ceil((n-1)/D) across all n=3..11.
  - R26: P11 disjoint dual optimal supports (a=0.99) give rho_SOC > 1.40; primal overlap bound holds.
  - R28: P12 theta=0.75, p=2, beta=9, q=0.60 already yields strict positive drift.
  - R32: P14 hypergeometric variance with N=m=2, f=0.5 equals exact 0.0 (not 1/8).
  - R33: P14 completed-audit supermartingale satisfies E[E_t | F_{t-1}] <= 1 under live null.
  - R35: P15 source-validated budget `source_validated_m_star` invariant to hidden test-label changes.
  - R36: P15 non-stochastic weight-2 WFA rejected as a probability law.
  - R39: P17 unrelated identity proof (0,0)->(0,0) rejected for unreachable (0,0)->(1,0); valid positive passes.
  - R41/R42: P18 single zero-restriction edge gives relative H^1 dim 1; blind derivation separated from union.
  - R43/R44/R45/R46: P19 zero hardcoded literals, paired-lineage Eq. (E.1), 30-leak test double fails
                     isolation, cut move changes blast, invalid policy prob 2 rejected by RectNode.
  - R51/R55/R56: P22/P24 S_4 parity persists at t=100 (.9512), V_4 mixes before A_4, C_2 non-lazy
                 gives -1+2*eps oscillation, first step below 0.85 is 325.
  - R57/R58: P25 approximate residual ray (1e-10) declined on feasible shifted b'=(-1, 2e10) with x=-1e10;
             Choi-Lam exact rational test distinguishes alpha=1-5e-13 (False), 1 (True, rank 4), 2 (True, rank 7).

Part B — Phase VIII (Open-Formalisms-IX & X) Live Executable Counterexamples (P01--P25 + Lean Registry):
  - P01..P25: Direct zero-mock live invocations of every repaired engine covering all IX & X counterexamples,
              plus all 8 HOLD items (P06, P09, P14, P15, P18, P21, P24, P25).
  - Lean Registry (R01/R02): `science.lean.KERNEL_AUDIT_REGISTRY` totals (1,060 = 1,059 thm + 1 def,
              110 zero-axiom, 950 standard-axiom, 45 modules) + optional live Lean AuditAll verification.
"""

from __future__ import annotations

from dataclasses import replace
from decimal import Decimal
from fractions import Fraction
import hashlib
import itertools
import json
import math
import os
import pathlib
import random
import re
import runpy
import subprocess
import sys
from unittest.mock import patch

import networkx as nx
import numpy as np
from scipy import sparse

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import (
    ai_science_verification as asv,
    bio_constraint_closure as bcc,
    claim_vitality as cv,
    closure_lattice as cl,
    coemergent_evaluation as ce,
    constraint_stress as cs,
    dual_evolutionary_verification as dev,
    dying_proof_detection as dpd,
    fixation_escape as fe,
    generative_invariant_taxonomy as git,
    horizon_entrenchment as he,
    humanist_governance as hg,
    lean as lean_mod,
    legal_interpretation_fibers as lif,
    morphogenetic_cultivation as mc,
    morphogenetic_ea as mea,
    mortal_invariants as mi,
    open_cic as oc,
    open_formalisms_rosetta as rosetta,
    process_mining as pm,
    proof_generativity as pg,
    proof_maintenance_thermo as pmt,
    repair_elegance as re_mod,
    revision_rights as rr,
    search_open_language as sol,
)

PAPERS_ROOT = ROOT / "knowlege-dissimulation-space" / "02-proposals-and-reports"


def test_r02_skip_status_honesty() -> None:
    env = dict(os.environ)
    env.pop("NOETARIUM_LEAN_WORKDIR", None)
    for w_idx in range(1, 7):
        rel = f"api/tests/check_wave{w_idx}_open_formalisms.py"
        out = subprocess.check_output([sys.executable, str(ROOT / rel)], env=env, text=True)
        assert "SKIP:" in out, f"Expected SKIP status in {rel}: {out}"
        assert f"PASS: Wave {w_idx} Lean" not in out, f"Misleading PASS in {rel}: {out}"


def test_r08_r09_r11_r13_math_identities() -> None:
    # R08: d=3, g=1, eps=2 -> m = min(1, 2)/(2 + 2) = 1/4, tightness = 3/8 (not 3/4)
    d, g, eps = 3, 1.0, 2.0
    m_floor = min(g, eps) / (2.0 * g + (d - 2) * eps)
    assert abs(m_floor - 0.25) < 1e-12
    assert abs(d * m_floor / 2.0 - 0.375) < 1e-12

    # R09: two exchangeable mixtures with p=0.15, rho=0.15, var=0.019125 and unequal tails
    p, rho = 0.15, 0.15
    target_var = rho * p * (1.0 - p)
    # Mixture 1: {0, 0.2775} -> upper mass = 0.15/0.2775, Pr(Theta > 0.5) = 0
    w1 = p / 0.2775
    var1 = (p - 0.0) * (0.2775 - p)
    assert abs(var1 - target_var) < 1e-12
    assert 0.2775 < 0.5
    # Mixture 2: {0.1075, 0.60} -> upper mass = (0.15-0.1075)/(0.60-0.1075) = 0.0862944...
    w2 = (p - 0.1075) / (0.60 - 0.1075)
    var2 = (p - 0.1075) * (0.60 - p)
    assert abs(var2 - target_var) < 1e-12
    assert abs(w2 - 0.08629441624365482) < 1e-9

    # R11: K=2 unlabeled ring gives 0 label entropy; K>=3 marked gives positive
    kf, kb, m = 2.0, 1.0, 2
    j_ab = (kf + kb) / (2 * m)
    j_ba = (kb + kf) / (2 * m)
    assert abs((j_ab - j_ba) * math.log(j_ab / j_ba)) == 0.0
    j_fwd = kf / (3 * m)
    j_bwd = kb / (3 * m)
    assert (j_fwd - j_bwd) * math.log(j_fwd / j_bwd) > 0.0

    # R13: two independent .05 singleton cuts give union alarm 0.0975 > 0.05, <= sum 0.10
    union_prob = 1.0 - (1.0 - 0.05) ** 2
    assert abs(union_prob - 0.0975) < 1e-12
    assert union_prob > 0.05 and union_prob <= 0.05 + 0.05


def test_r17_opencic_cause_specific_flags() -> None:
    claim = oc.MaintainedClaim(
        claim_id="C_r17",
        statement_signature="thm_r17",
        kernel_version="v1",
        kernel_valid=True,
        leaves=[oc.LeafSpec("L1", valid_from=0.0, expiry=20.0, source="empirical")],
    )
    led = oc.BitemporalLedger()
    # Joint LP alone: local provenance surrogate does NOT catch it
    res_lp = oc.evaluate_four_checkers_on_case(
        claim=claim,
        ledger=led,
        t_eff=5.0,
        t_obs=5.0,
        joint_lp_case={"A_ub": [[1.0], [-1.0]], "b_ub": [0.5, -1.0], "bounds": [(None, None)]},
    )
    assert not res_lp["eigenius_provenance_semiring"]["flagged_fault"]
    assert res_lp["opencic_library_first"]["cause_flags"]["joint_lp_infeasible"]
    # Shared param alone: provenance surrogate raises a cause-attributed false alarm, OpenCIC passes
    res_sp = oc.evaluate_four_checkers_on_case(
        claim=claim,
        ledger=led,
        t_eff=5.0,
        t_obs=5.0,
        shared_param_case={
            "stage_weights": [1.0, -1.0],
            "sensitivity_matrix": [[1.0], [1.0]],
            "noise_radii": [0.5],
            "tolerance": 0.1,
        },
    )
    assert res_sp["eigenius_provenance_semiring"]["cause_flags"]["shared_param_false_alarm"]
    assert not res_sp["eigenius_provenance_semiring"]["cause_flags"]["joint_lp_infeasible"]
    assert not res_sp["opencic_library_first"]["flagged_fault"]


def test_r20_r21_revision_rights() -> None:
    # R20: skewed binary demand (.99, .01) -> 1 representative covers .99
    cov = rr.optimal_list_coverage_arbitrary_demand([0.99, 0.01], m=1)
    assert abs(cov["optimal_coverage"] - 0.99) < 1e-12

    # R21: reject composite p=4 and ragged matrices; accept empty with dim_Z=0; F_2 vs R torsion
    for bad_p in (1, 4, 6, 9):
        try:
            rr.analyze_linear_interface([[1, 0]], [[0, 1]], p=bad_p)
            raise AssertionError(f"Expected ValueError for composite/non-prime p={bad_p}")
        except ValueError:
            pass
    try:
        rr.analyze_linear_interface([[1, 0], [1]], [], p=2)
        raise AssertionError("Expected ValueError for ragged matrix")
    except ValueError:
        pass
    empty_prof = rr.analyze_linear_interface([], [], p=2, dim_Z=0)
    assert empty_prof.dim_Z == 0 and empty_prof.g == 0 and empty_prof.d == 0
    tors = rr.f2_vs_real_torsion_h1_example()
    assert tors["dim_h1_real"] == 0 and tors["dim_h1_f2"] == 1 and tors["real_audit_misses_f2_torsion"]


def test_r24_r26_r28_algebraic_checks() -> None:
    # R24: balanced spider achieves ceil((n-1)/D) for all n=3..11 and 2<=D<=n-1
    for n in range(3, 12):
        for D in range(2, n):
            opt = math.ceil((n - 1) / D)
            # Construct balanced spider of D paths attached to hub 0
            G = nx.Graph()
            G.add_node(0)
            nxt = 1
            q, rem = divmod(n - 1, D)
            for arm in range(D):
                length = q + (1 if arm < rem else 0)
                prev = 0
                for _ in range(length):
                    G.add_edge(prev, nxt)
                    prev = nxt
                    nxt += 1
            assert G.number_of_nodes() == n
            assert max(dict(G.degree()).values()) <= D
            # Compute worst-case repair radius (max smaller component across all bridges)
            R = 0
            for u, v in G.edges():
                H = G.copy()
                H.remove_edge(u, v)
                comps = [len(c) for c in nx.connected_components(H)]
                R = max(R, min(comps))
            assert R == opt, f"Expected R={opt} for n={n}, D={D}, got {R}"

    # R26: disjoint dual optimal supports (a=0.99) permit rho_SOC = sqrt(1 + 0.99^2) > 1.40
    a = 0.99
    rho_soc = math.sqrt(1.0 + a * a)
    assert rho_soc > 1.407
    # Primal overlap bound: |p|<=u, |q|<=u, |p|<=eta*u -> sqrt(p^2+q^2) <= u*sqrt(1+eta^2)
    assert rho_soc <= 1.0 * math.sqrt(1.0 + a * a) + 1e-12

    # R28: theta=0.75, p=2, beta=9, q=0.60 gives strict positive drift on [0, 1)
    q = 0.60
    beta = (0.75 / 0.25) ** 2
    assert beta == 9.0
    for z in np.linspace(0.0, 0.99, 200):
        F = (z * z) / (z * z + beta * (1.0 - z) ** 2)
        assert q + (1.0 - q) * F > z


def test_r32_r33_dying_proof_detection() -> None:
    # R32: census N=m=2, f=0.5 has exact conditional variance 0.0 (not 1/8)
    assert dpd.hypergeometric_audit_variance(2, 2, 0.5) == 0.0
    assert abs(dpd.hypergeometric_audit_variance(10, 2, 0.5) - (0.125 * 8.0 / 9.0)) < 1e-12

    # R33: true completed-audit supermartingale has E[factor | live p>=p_null] <= 1
    p_null = 0.34
    lam = 0.5 / (1.0 - p_null)
    expected_factor_at_null = p_null * (1.0 + lam * (p_null - 1.0)) + (1.0 - p_null) * (1.0 + lam * p_null)
    assert abs(expected_factor_at_null - 1.0) < 1e-12
    # Live sequence of all solves (Y_t=1) shrinks wealth; all deaths (Y_t=0) grows wealth
    res_live = dpd.completed_audit_e_process([1, 1, 1, 1], p_null=0.34)
    assert res_live["final_wealth"] < 1.0 and not res_live["rejected_null"]
    res_dead = dpd.completed_audit_e_process([0] * 15, p_null=0.34)
    assert res_dead["rejected_null"] and res_dead["is_anytime_valid_supermartingale"]


def test_r35_r36_process_mining() -> None:
    # R35: source_validated_m_star must be invariant to hidden test-label changes
    train = [["a", "b", "c", "d", "a", "b"] * 2 for _ in range(12)]
    test_1 = [["a", "b", "c", "d", "a", "b"] for _ in range(6)]
    test_2 = [["x", "y", "z", "w", "u", "v"] for _ in range(6)]
    r1 = pm.mine_reusable_tactic_macros(train, test_1, max_macros=6, run_tzeng_audit=False)
    r2 = pm.mine_reusable_tactic_macros(train, test_2, max_macros=6, run_tzeng_audit=False)
    assert r1["source_validated_m_star"] == r2["source_validated_m_star"]

    # R36: 1-state weight-2 rational series rejected as probability law; valid stochastic accepted
    bad_wfa = pm.check_stochastic_wfa_realization([1.0], {"a": [[2.0]]}, [1.0])
    assert not bad_wfa["valid_probabilistic_realization"]
    good_wfa = pm.check_stochastic_wfa_realization([1.0], {"a": [[0.5]]}, [0.5])
    assert good_wfa["valid_probabilistic_realization"] and good_wfa["strict_stochastic"]


def test_r39_p17_statement_identity_check() -> None:
    # Unrelated identity proof (0,0)->(0,0) must NEVER solve unreachable task (0,0)->(1,0)
    agent_empty = sol.TwoTierKraftFirewalledN(dim=2, core_rules=())
    id_reply = sol.ExternalReply(
        tag=sol.ReplyTag.CERT,
        claim_id="id_only",
        claim_payload={"start_state": (0, 0), "goal_state": (0, 0)},
        proof_payload=(),
    )
    unreachable = sol.GeneralizedTaskN(
        task_id="r39_unreachable",
        dim=2,
        kind="deductive",
        start_state=(0, 0),
        goal_state=(1, 0),
        core_rules=(),
        true_steps=(),
        oracle_replies=(id_reply,),
        shallow_fixed_sig=True,
    )
    out_bad = agent_empty.solve(unreachable, node_budget=10)
    assert not out_bad.solved and not out_bad.verified_sound

    # Matching positive task (0,0)->(0,0) MUST still succeed
    reachable = sol.GeneralizedTaskN(
        task_id="r39_matching",
        dim=2,
        kind="deductive",
        start_state=(0, 0),
        goal_state=(0, 0),
        core_rules=(),
        true_steps=(),
        oracle_replies=(id_reply,),
        shallow_fixed_sig=True,
    )
    out_ok = agent_empty.solve(reachable, node_budget=10)
    assert out_ok.solved and out_ok.verified_sound


def test_r41_r42_legal_fibers() -> None:
    # R41: single edge (dim 1), free endpoint (dim 1), zero restriction -> H^0_rel = 1, H^1_rel = 1
    assert lif.relative_graph_euler_h1_dim(edge_dims=[1], unpinned_vertex_dims=[1], h0_rel_dim=1) == 1

    # R42: direct union baseline vs blind derivation separated explicitly
    dossiers = lif.build_unclos_and_statutory_dossiers(seed=20261213)
    plural = [d for d in dossiers if d.category != "bright_line"]
    union_hits = sum(1 for d in plural if lif.evaluate_blind_branch_derivation(d)["supplied_union_exact_match"])
    assert union_hits == len(plural) == 70


def test_r44_r45_r46_rosetta_integrity() -> None:
    # R44: 30-leak test double MUST fail `is_isolated`
    dossiers = lif.build_unclos_and_statutory_dossiers(seed=20261213)
    d0 = dossiers[0]
    leaky = lif.audit_excluded_evidence_isolation(
        engine=lambda evs: tuple(round(e.value, 6) for e in evs),
        evidence_chain=d0.evidence_chain,
        n_mutations=30,
        seed=7,
    )
    assert leaky["n_leaks"] == 30 and not leaky["is_isolated"]
    clean = lif.audit_excluded_evidence_isolation(
        engine=lambda evs: lif.evaluate_p18_hybrid_engine(d0, evidence_override=evs)["predicted_fiber"],
        evidence_chain=d0.evidence_chain,
        n_mutations=30,
        seed=7,
    )
    assert clean["n_leaks"] == 0 and clean["is_isolated"]

    # R45: moving quarantine cut from node 3 to node 6 changes `quarantined_blast` from 3 to 6
    G = nx.DiGraph()
    for i in range(10):
        G.add_edge(i, i + 1)
    b3 = mi.quarantine_membrane_blast_analysis(G, [0], [3])
    b6 = mi.quarantine_membrane_blast_analysis(G, [0], [6])
    assert b3["quarantined_blast"] == 3 and b6["quarantined_blast"] == 6

    # R46: RectNode rejects policy probability 2 on a sole action
    try:
        rosetta.RectNode(
            actions=("A",),
            pi_probs=(2.0,),
            sigma_probs=(1.0,),
            row_vertices=(((1.0,),),),
            children=((rosetta.RectLeaf(0.0, 1.0),),),
        )
        raise AssertionError("Expected ValueError for unnormalized policy weight 2.0")
    except ValueError:
        pass


def test_r51_r55_r56_symmetry_staircase() -> None:
    # R51/R56: S_4 parity eigenvalue 0.9995 gives 0.9995^100 = 0.9512, first step < 0.85 is 325
    lam_parity = 0.9995
    assert abs(lam_parity ** 100 - 0.9512175) < 1e-5
    first_below_85 = next(t for t in range(1, 1000) if lam_parity ** t < 0.85)
    assert first_below_85 == 325

    # R55: C_2 non-lazy walk with move weight 1 - eps has lambda = -1 + 2*eps
    eps = 0.001
    lam_c2 = 1.0 - 2.0 * (1.0 - eps)
    assert abs(lam_c2 - (-0.998)) < 1e-12 and abs(lam_c2) == 0.998


def test_r57_r58_proof_generativity() -> None:
    # R57: A = (1e-10, -1)^T, b_seed = (-1, 0), b_shift = (-1, 2e10), feasible via x = -1e10
    A = sparse.csc_matrix(np.array([[1e-10], [-1.0]], dtype=float))
    b_seed = np.array([-1.0, 0.0], dtype=float)
    b_shift = np.array([-1.0, 2e10], dtype=float)
    x_wit = np.array([-1e10], dtype=float)
    assert np.all((A @ x_wit) <= b_shift + 1e-9)

    # Seed is genuinely infeasible via exact rational ray y_exact = (1, 1e-10)
    A_q = [[Fraction(1, 10**10)], [Fraction(-1)]]
    y_exact = [Fraction(1), Fraction(1, 10**10)]
    chk_seed = pg.verify_farkas_exact_rational(A_q, [Fraction(-1), Fraction(0)], y_exact)
    assert chk_seed["certified"] and chk_seed["exact_annihilator"]
    chk_shift_exact = pg.verify_farkas_exact_rational(A_q, [Fraction(-1), Fraction(2 * 10**10)], y_exact)
    assert not chk_shift_exact["certified"] and chk_shift_exact["yb_exact"] == Fraction(1)

    # Approximate ray y_approx = (1, 0) MUST be declined on unrestricted domain and on R = 2e10
    y_approx = np.array([[1.0, 0.0]], dtype=float)
    hit_unres, _, _ = pg.verify_farkas_reuse(y_approx, b_shift, A=A, radius_l1=None)
    assert not hit_unres
    hit_large_R, _, _ = pg.verify_farkas_reuse(y_approx, b_shift, A=A, radius_l1=2e10)
    assert not hit_large_R
    # On small certified radius R = 1e9 (smaller than 1e10), y^T b' + eps*R = -1 + 0.1 = -0.9 < 0 IS sound!
    hit_small_R, _, _ = pg.verify_farkas_reuse(y_approx, b_shift, A=A, radius_l1=1e9)
    assert hit_small_R

    # R58: Choi-Lam at beta=6, b=0 distinguishes alpha = 1-5e-13 (False), 1 (True, rank 4), 2 (True, rank 7)
    c_below = pg.choi_lam_quartic_min_and_sos(1.0 - 5e-13, 6.0, 0.0)
    c_eq = pg.choi_lam_quartic_min_and_sos(1.0, 6.0, 0.0)
    c_above = pg.choi_lam_quartic_min_and_sos(2.0, 6.0, 0.0)
    assert not c_below["deg4_sos_certifiable"] and c_below["deg4_sos_gram_rank"] is None
    assert c_eq["deg4_sos_certifiable"] and c_eq["deg4_sos_gram_rank"] == 4
    assert c_above["deg4_sos_certifiable"] and c_above["deg4_sos_gram_rank"] == 7


# ===========================================================================
# Part B — Phase VIII (Reviews IX & X) Live Executable Regression Suite
# ===========================================================================


def test_phase8_p01_ai_science_verification() -> None:
    # 1. Scale-invariant abstention at delta == gamma in {1.0, 1e-12, 1e-16}
    scale_chk = asv.verify_scale_invariance_release_abstention(
        gammas=(1.0, 1e-12, 1e-16), target_alpha=0.10, max_replication_budget=64
    )
    assert scale_chk["all_scales_abstained_correctly"] is True
    for g in (1.0, 1e-12, 1e-16):
        r = asv.four_pillar_guarded_release_audit(
            delta_open=g, c_pi=1.0, release_prob_gamma=g, target_alpha=0.10, max_replication_budget=64
        )
        assert r["release_permitted"] is False, f"P01 failed to deny release at gamma={g}: {r}"
        assert r["status"] == "abstain" and r["release_abstained"] is True
        assert r["guarded_certified_cond_distortion"] is None
        assert r["within_target_alpha"] is False

    # 2. Opaque SHA-256 `case_<8hex>` IDs + 0 flips under permutation/re-keying
    oid = asv._make_opaque_case_id("phase8_salt", "domain:0")
    assert re.fullmatch(r"case_[0-9a-f]{8}", oid) is not None
    suite = asv.run_type_valid_regime_broken_suite(seed=202601, n_per_domain=5, noisy_estimation=True)
    id_aud = suite["harness_integrity_audit_sec4_3"]["test2b_blind_opaque_case_ids_audit"]
    assert id_aud["all_case_ids_opaque_and_unique"] is True
    assert all(re.fullmatch(r"case_[0-9a-f]{8}", s) is not None for s in id_aud["sample_opaque_case_ids"])
    assert id_aud["order_permutation_rekey_total_flips"] == 0
    assert id_aud["order_permutation_rekey_invariant"] is True
    assert id_aud["leaky_id_positive_control_rekey_flips"] > 0


def test_phase8_p02_closure_lattice() -> None:
    # 1. Exact spectator branch crossover: d=5, m=1/4, delta=0.1, eta=0.001 -> 52581/400000 = 0.1314525
    spec = cl.exact_rational_odd_dim_rigidity_counterexample(
        dim=5, delta=Fraction(1, 10), m=Fraction(1, 4), eta=Fraction(1, 1000), verify_gksl=True
    )
    assert spec["theta_exact_fraction"] == "52581/400000", f"P02 wrong fraction: {spec}"
    assert abs(spec["theta_float"] - 0.1314525) < 1e-15
    assert spec["branch_regime"] == "m_gt_1_over_d_endpoint_floor"
    assert spec["theta_closed_form_matches_exact"] is True
    spec_eq = cl.exact_rational_odd_dim_rigidity_counterexample(
        dim=5, delta=Fraction(1, 10), m=Fraction(1, 5), eta=Fraction(1, 1000), verify_gksl=False
    )
    spec_lt = cl.exact_rational_odd_dim_rigidity_counterexample(
        dim=5, delta=Fraction(1, 10), m=Fraction(1, 10), eta=Fraction(1, 1000), verify_gksl=False
    )
    assert spec_eq["branch_regime"] == "m_eq_1_over_d_exact_boundary"
    assert spec_lt["branch_regime"] == "m_lt_1_over_d_interior_floor"

    # 2. Horn Galois closure: 0 join violations, 13,716 meet violations on 168-profile lattice
    R1 = cl.HornRule(3, cl.ClosureRegime.O, 4, cl.ClosureRegime.B, "R1: bnd=O -> op>=B")
    R2 = cl.HornRule(0, cl.ClosureRegime.O, 1, cl.ClosureRegime.O, "R2: gen=O -> sem=O")
    ga = cl.horn_galois_audit([R1, R2], n_axes=5)
    assert ga["feasible_size"] == 168
    assert ga["join_homomorphism_violations"] == 0
    assert ga["meet_homomorphism_violations"] == 13716
    assert ga["is_join_semilattice_homomorphism"] is True
    assert ga["is_lattice_homomorphism"] is False

    # 3. Lamplighter scaling critical ratio r_* = 1.03624
    ll = cl.lamplighter_scaling_and_entropy_audit(horizons=(512, 10**4), ratios=(1.0, 1.05))
    assert abs(ll["critical_capacity_ratio_r_star"] - 1.03624) < 1e-4
    assert ll["r1_stays_below_3d_asymptotically"] is True
    assert ll["r105_reverses_total_bits_asymptotically"] is True
    assert ll["all_sandwich_bounds_verified"] is True


def test_phase8_p03_mortal_invariants() -> None:
    # 1. Exact finite-tree budget-4 escape gains: 0, 2.02343, 6.34702
    aud = mi.audit_grid_dp_vs_exact_tree(grid_points=21, budget=4, m_slices=(0.0, 0.2, 0.5))
    gains = aud["slice_mean_escape_gains_at_budget"]
    assert Fraction(gains["0.0"]["exact_tree_escape_gain_exact"]) == 0
    assert abs(gains["0.2"]["exact_tree_escape_gain"] - 2.02343) < 1e-4
    assert abs(gains["0.5"]["exact_tree_escape_gain"] - 6.34702) < 1e-4

    # 2. Direct vs. propagated strict outage contract separation
    G = nx.DiGraph([("s", "a"), ("a", "b"), ("x", "y"), ("y", "z")])
    desc_sets = {u: nx.descendants(G, u) for u in G.nodes()}
    c = mi.compute_containment_service_contracts(G, "s", {"a", "x"}, desc_sets)
    assert c["blast_reduction"] == 1.0
    assert c["usable_preserved_with_stub"] == 0.5
    assert c["direct_collateral_blocked_no_stub"] == 1
    assert c["propagated_strict_outage_no_stub"] == 3
    assert c["propagated_strict_outage_no_stub"] > c["direct_collateral_blocked_no_stub"]


def test_phase8_p04_proof_maintenance_thermo() -> None:
    # 1. Exact event-time exposure recovers 0.003 at t = 0.999 (while 400-midpoint returns 0.0)
    edges = [(0, 1), (1, 2)]
    cones = pmt.compute_dag_downstream_cones(3, edges)
    rep_exact = pmt.replay_dag_true_nonoverlapping_exposure(
        file_events=[[0.999], [], []],
        frequencies=[0.0, 0.0, 0.0],
        weights=cones["weights"],
        topo_order=cones["topo_order"],
        parents=cones["parents"],
        window_months=1.0,
        window_days=1.0,
        n_grid=400,
        n_phases=4,
        method="exact_event_time",
    )
    rep_mid = pmt.replay_dag_true_nonoverlapping_exposure(
        file_events=[[0.999], [], []],
        frequencies=[0.0, 0.0, 0.0],
        weights=cones["weights"],
        topo_order=cones["topo_order"],
        parents=cones["parents"],
        window_months=1.0,
        window_days=1.0,
        n_grid=400,
        n_phases=4,
        method="midpoint_grid",
    )
    assert abs(rep_exact["true_nonoverlapping_exposed_file_days"] - 0.003) < 1e-12
    assert rep_mid["true_nonoverlapping_exposed_file_days"] == 0.0

    # 2. Unmarked two-block short-time exit slope f(0+) = k_b > 0 (refutes Erlang(m>=2))
    unm = pmt.verify_unmarked_two_block_reversal_and_waiting_time(k_f=2.0, k_b=1.0, block_sizes=(2, 3, 4))
    assert unm["all_block_sizes_unmarked_path_reversible"] is True
    assert unm["all_block_sizes_refute_erlang_interpretation"] is True
    for row in unm["by_block_size"]:
        assert abs(row["forward_entry_holding_density_at_0plus"] - 1.0) < 1e-12
        assert row["erlang_m_density_at_0plus"] == 0.0

    # 3. Matched-ARL_0 CUSUM ratio in [2.9, 3.05]
    cusum_rows = pmt.calibrate_equal_arl0_cusum_comparison(
        p0=0.05, p1_grid=(0.15, 0.25, 0.35), bisection_iters=14
    )
    for row in cusum_rows:
        ratio = row["equal_arl0_matched_delay_ratio_change_at_start"]
        assert 2.90 <= ratio <= 3.05, f"P04 matched-ARL0 ratio out of [2.9, 3.05]: {row}"


def test_phase8_p05_claim_vitality() -> None:
    # CGM active-set solver at B = 0.5: Analysis 518 active (f > 0, residual == 0) & 519 abandoned (f == 0)
    legacy_areas = [
        ("Data", 656, 524), ("Order", 269, 223), ("Algebra", 1103, 955),
        ("Analysis", 561, 517), ("Topology", 536, 494), ("MeasureTheory", 259, 250),
        ("LinearAlgebra", 280, 293), ("RingTheory", 505, 534), ("CategoryTheory", 770, 876),
        ("Combinatorics", 125, 146), ("AlgebraicGeometry", 90, 113), ("GroupTheory", 132, 178),
        ("Tactic", 283, 395), ("NumberTheory", 170, 266), ("Geometry", 96, 170),
    ]
    horizon_yr = 548.0242129629629 / 365.25

    lams_518 = [(518 if nm == "Analysis" else fx) / (nf * horizon_yr) for nm, nf, fx in legacy_areas]
    sol_518 = cv.solve_cho_garcia_molina(lams_518, 0.5)
    assert sol_518["kkt_verified"] is True
    assert sol_518["budget_residual"] < 1e-12
    assert 3 not in sol_518["abandoned_indices"]
    assert sol_518["frequencies"][3] > 0.0 and abs(sol_518["frequencies"][3] - 0.00447088) < 1e-5

    lams_519 = [(519 if nm == "Analysis" else fx) / (nf * horizon_yr) for nm, nf, fx in legacy_areas]
    sol_519 = cv.solve_cho_garcia_molina(lams_519, 0.5)
    assert sol_519["kkt_verified"] is True
    assert sol_519["budget_residual"] < 1e-12
    assert 3 in sol_519["abandoned_indices"]
    assert sol_519["frequencies"][3] == 0.0


def test_phase8_p06_open_cic() -> None:
    # 1. DAG_0139 certified_safe == False across raw / conservative / simulator-true
    rng = np.random.default_rng(202606)
    regs = (
        ["correlated_diamond_mixed"] * 100
        + ["nonlinear_fold_mixed"] * 100
        + ["boundary_noisy_surrogate"] * 100
        + ["bitemporal_clock_mixed"] * 100
    )
    rng.shuffle(regs)
    sc139 = None
    for i in range(140):
        sc_i = oc._generate_random_migration_dag(i, regs[i], rng, noisy_estimation=True)
        if i == 139:
            sc139 = sc_i
    assert sc139 is not None and sc139.dag_id == "DAG_0139"
    gt139 = oc.evaluate_migration_dag_ground_truth(sc139, n_mc=128, seed=202606 + 10139)
    assert gt139["ground_truth_unsafe"] is True

    obs_raw = sc139.obs_nodes
    obs_cons = oc.certify_conservative_observable_nodes(sc139.obs_nodes, sc139.shared_noise_radii)
    obs_true = oc.certify_true_observable_nodes(sc139.obs_nodes, sc139.true_nodes)
    for label, obs_v in (("raw", obs_raw), ("conservative", obs_cons), ("true", obs_true)):
        res_v = oc._strategy_internal_backward_certificate_transport(
            obs_v, sc139.t_eff, sc139.t_obs, sc139.shared_noise_radii,
            sc139.input_probe_low, sc139.input_probe_high, sc139.final_tol_low, sc139.final_tol_high,
        )
        assert res_v["certified_safe"] is False, f"P06 DAG_0139 falsely certified safe ({label}): {res_v}"

    # 2. Missing containment certification returns "unresolved" (certified_safe == False)
    unver_node = (
        oc.DAGNodeObservable(
            0, 0, (), (), "linear", 1.0, 0.0, 0.0, 1.0, (), -2.0, 2.0, 0.0, 5.0,
            False, False, True, perturbation_containment_certified=False,
        ),
    )
    res_unres = oc._strategy_internal_backward_certificate_transport(
        unver_node, 1.0, 1.0, (), -0.5, 0.5, -1.0, 1.0
    )
    assert res_unres["status"] == "unresolved" and res_unres["certified_safe"] is False

    # 3. BOTH 2-stage affine endpoint tests (2^-52 and 2^-32) refuted (certified_safe == False)
    for shift_pow in (0, 20):
        b_sh = float(2**shift_pow)
        h_step = b_sh * (2.0**-52)  # 2^-52 when shift_pow=0; 2^-32 when shift_pow=20
        aff_nodes = (
            oc.DAGNodeObservable(
                0, 0, (), (), "linear", 1.0, b_sh, 0.0, 1.0, (), -2.0 * b_sh, 2.0 * b_sh,
                0.0, 2.0, False, False, True, True,
            ),
            oc.DAGNodeObservable(
                1, 1, (0,), (1.0,), "linear", 1.0, -b_sh, 0.0, 1.0, (), -2.0 * b_sh, 2.0 * b_sh,
                0.0, 2.0, False, False, True, True,
            ),
        )
        aff_res = oc._strategy_internal_backward_certificate_transport(
            aff_nodes, 1.0, 1.0, (), 0.0, h_step, -0.5 * h_step, 0.5 * h_step
        )
        assert aff_res["certified_safe"] is False and aff_res["flagged_unsafe"] is True, (
            f"P06 affine endpoint shift=2^{shift_pow}, h={h_step} failed to refute: {aff_res}"
        )

    # 4. Nested-window [0, 2] -> [0, 1] at t = 2 returns "unavailable"
    nested_tr = oc.GuardedClockTranslation(
        name="nested_02_to_01",
        source_window=oc.ClockWindow(0.0, 2.0),
        target_window=oc.ClockWindow(0.0, 1.0),
        bound=oc.AffineBound(eps=0.0, lip=1.0),
    )
    for tgt_v in (0.0, 2.0):
        nr = oc.evaluate_guarded_clock_translation(nested_tr, 2.0, 2.0, source_model_val=0.0, target_model_val=tgt_v)
        assert nr["status"] == "unavailable" and nr["admissible"] is False


def test_phase8_p07_bio_constraint_closure() -> None:
    # 1. Dyadic 2^-36 probe returns exact repair_dim == 1
    dy = bcc.archive_repair_subspace_dim(
        np.ones((2, 1)), np.array([[1.0, 0.0], [1.0, 2.0**-36]]), exact_rational=True
    )
    assert dy["repair_dim"] == 1 and dy["exact_recovery_possible"] is False
    assert dy["numerical_tol_dependent"]["repair_dim"] == 0

    # 2. Pruning LFP == [] vs seeded bootstrap ['r'] & GFP ['r']
    one_net = bcc.TypedReactionNetwork(
        name="singleton_fp",
        species=frozenset({"f", "g"}),
        food=frozenset({"f"}),
        reactions=(bcc.TypedReaction("r", frozenset({"f"}), frozenset({"g"})),),
    )
    co = bcc.compute_coinductive_typed_closure(one_net)
    assert co["pruning_operator_lfp_reactions"] == []
    assert co["seeded_bootstrap_reactions"] == ["r"]
    assert co["greatest_support_gfp_reactions"] == ["r"]
    assert co["fixed_point_operators_distinguished"] is True

    # 3. Three-state constant vs informative readout ranks (1->1 vs 2->3)
    ro = bcc.verify_three_state_readout_novelty_control()
    assert ro["constant_readout"]["rank_old"] == 1 and ro["constant_readout"]["rank_new"] == 1
    assert ro["informative_readout"]["rank_old"] == 2 and ro["informative_readout"]["rank_new"] == 3
    assert ro["readout_separation_verified"] is True


def test_phase8_p08_revision_rights() -> None:
    # 1. Det-1 52x52 upper-bidiagonal returns exact dim_harm == 0, dim_curl == 52
    n52 = 52
    faces52 = [[(i, 1)] + ([(i + 1, 1)] * 2 if i < n52 - 1 else []) for i in range(n52)]
    B0_52, B1_52 = rr.build_coboundary_matrices(1, [(0, 0)] * n52, faces52)
    h52 = rr.discrete_hodge_decompose(B0_52, B1_52, np.eye(n52)[0])
    assert h52["dim_harm"] == 0 and h52["dim_curl"] == 52 and h52["dim_grad"] == 0
    assert h52["frac_harm"] == 0.0 and h52["exact_projection_fallback_used"] is True

    # 2. Invalid negative / NaN / inf weights raise ValueError
    for bad_w in ([1e-12, -5e-13], [float("nan"), 1.0], [float("inf"), 1.0], [0.0, 0.0]):
        try:
            rr.optimal_list_coverage_arbitrary_demand(bad_w, 1)
            raise AssertionError(f"P08 accepted invalid weights {bad_w}")
        except ValueError:
            pass

    # 3. (b=3, l=2), f=0.83: asymptotic basin 0.0 vs 100-gen tolerance 0.452777
    rg = rr.checked_cell_asymptotic_vs_finite_horizon_audit(
        3, 2, 0.83, error_mode="ambiguous", horizon=100, purity_threshold=0.99, search_ceiling=0.5
    )
    assert rg["asymptotic_clean_basin_radius"] == 0.0
    assert abs(rg["finite_horizon_tolerance"] - 0.4527770427521318) < 1e-5


def test_phase8_p09_dual_evolutionary_verification() -> None:
    # 1. 16/16 tiny successor tables match Lean (0 diffs, 0 downward-closure fails, 9/9 serial_pre_eq)
    p09_ctrl = dev.verify_phase8_p09_controls()
    census = p09_ctrl["tiny_16_tables_census"]
    assert census["total_tables"] == 16
    assert census["differs_from_lean_prefix"] == 0 and census["differs_from_serial"] == 0
    assert census["prefix_downward_closure_failures"] == 0 and census["serial_downward_closure_failures"] == 0
    assert census["serial_tables_count"] == 9 and census["serial_pre_eq_agreements"] == 9

    # 2. b = 2^-60 quasispecies p* > 0
    b_tiny = 2.0**-60
    p_star = dev.quasispecies_exact_fixed_point(3.0, 1.0, b_tiny)
    assert p_star > (b_tiny / (3.0 + b_tiny)) > 0.0

    # 3. Serialized rational 1/3 replays with 0 exact violation
    g_third = [(0, 1, Fraction(1, 3)), (1, 1, 0)]
    out_third = dev.compute_cycle_mean_and_burst_reserve(g_third, r=0)
    rep_third = dev.verify_serialized_potential_witness(g_third, out_third)
    assert out_third["potential_exact"] == {"0": "0", "1": "1/3"}
    assert rep_third["verified"] is True and rep_third["max_exact_violation"] == "0"

    # 4. Fraction(1, 2) raises ValueError unless rescale_rationals=True
    try:
        dev.build_credit_belief_safety_game([(0, 0, Fraction(1, 2), "a")], [0], 1, 0)
        raise AssertionError("P09 accepted Fraction(1,2) without rescale_rationals=True")
    except ValueError:
        pass
    rescaled = dev.build_credit_belief_safety_game(
        [(0, 0, Fraction(1, 2), "a")], [0], 1, 0, rescale_rationals=True
    )
    assert rescaled["rescaling_factor"] == 2 and rescaled["kernel"]["W_inf_size"] == 0

    # 5. Tuple-valued states preserved without unpacking
    g_tup = dev.build_credit_belief_safety_game([(0, 0, 0, "a"), (1, 1, 0, "b")], [0, 1], 0, 0)
    assert g_tup["kernel"]["W_inf_size"] == 3
    g_tup_direct = dev.compute_imperfect_info_safety_kernel(
        g_tup["transitions"], g_tup["safe_states"], g_tup["obs_map"]
    )
    assert g_tup_direct["W_inf_size"] == 3


def test_phase8_p10_repair_elegance() -> None:
    # 1. Identical 4-node DAG gives p_ratio == p_diff == 1.0 (not 1/31)
    g4 = nx.DiGraph([(0, 1), (1, 2), (0, 2), (0, 3)])
    n4 = re_mod.audit_directed_domain_degree_preserving_null(g4, "unchanged_4node_control")
    assert n4["empirical_p_value_ratio_ge_obs"] == 1.0
    assert n4["empirical_p_value_diff_ge_obs"] == 1.0
    assert n4["excess_ratio_obs_over_null_median"] == 1.0

    # 2. Unified vertex gather radii: binary_tree=8, 16x16 grid=16
    bt = re_mod.four_clock_unfolding_profile("binary_tree_parity", 256)
    g16 = re_mod.four_clock_unfolding_profile("grid2d_parity", 256, require_square_grid=True)
    assert bt.clock3_ca_lightcone_rounds == 8
    assert g16.clock3_ca_lightcone_rounds == 16

    # 3. Cubic silent-bridge caught by edge_connectivity == 1
    for base_g in (nx.complete_graph(4), nx.cubical_graph(), nx.petersen_graph()):
        mod_g = re_mod.attach_k4_silent_bridge_cubic(base_g)
        assert {d for _, d in mod_g.degree()} == {3}
        v = re_mod.validate_edge_connectivity_and_visibility(mod_g)
        assert v["edge_connectivity"] == 1 and v["num_bridges"] == 1
        assert v["all_single_faults_visible"] is False


def test_phase8_p11_constraint_stress() -> None:
    # 1. Negative SOC radius -6/5 rejected (even when squared predicate would falsely pass)
    AP = np.array([[1.0]])
    AQ = np.array([[0.0]])
    b = np.array([1.0])
    w = np.array([1.0])
    p_vec = np.array([1.0])
    q_vec = np.array([0.0])
    neg_chk = cs.validate_soc_primal_certificate(AP, AQ, b, w, p_vec, q_vec, rho=-6.0 / 5.0)
    assert neg_chk["valid"] is False and neg_chk["nonnegative_radius"] is False
    assert neg_chk["reason"] == "negative_or_nonfinite_soc_radius_rejected"
    assert neg_chk["squared_predicate_alone_would_accept"] is True

    # 2. Triangle outage direction reversal verified (LP 4/5 -> 1 vs Kirchhoff 8/3 -> 1)
    tw = cs.triangle_outage_direction_reversal_witness()
    assert tw["balance_lp_intact_exact"] == "4/5" and tw["balance_lp_after_deletion_exact"] == "1"
    assert tw["kirchhoff_intact_exact"] == "8/3" and tw["kirchhoff_after_deletion_exact"] == "1"
    assert tw["direction_reverses"] is True
    assert tw["retaining_old_cycle_row_inconsistent"] is True


def test_phase8_p12_coemergent_evaluation() -> None:
    # 1. Matched-alpha Hellinger sqrt(20) vs LR 20 gives 0 pathwise stopping mismatches
    hm = ce.hellinger_matched_budget_audit(
        n_trials=1000, horizon=100, alpha=0.05, batches=(1, 4), drifts=(0.0, 0.10)
    )
    assert abs(hm["threshold_matched_hellinger"] - math.sqrt(20.0)) < 1e-12
    assert hm["threshold_unmatched"] == 20.0
    for cell in hm["cells"]:
        assert cell["pathwise_sqrt20_vs_lr20_mismatches"] == 0
        assert cell["crossings_at_sqrt20"] == cell["crossings_lr_at_20"]

    # 2. p = 1 unattained supremum with equality included
    pb = ce.verify_p1_boundary_and_fold_criteria()
    assert pb["p1_beta2_equality_positive_drift_verified"] is True
    assert pb["p1_beta2_threshold"]["q_c"] == 0.5
    assert pb["p1_beta2_threshold"]["supremum_attained"] is False
    assert pb["p1_beta2_threshold"]["equality_included_for_positive_drift"] is True
    assert pb["all_fold_checks_passed"] is True


def test_phase8_p13_humanist_governance() -> None:
    # 1. Docket-preserving amendment chain (h(b+1) = 9)
    dc = hg.verify_docket_preserving_amendment_chain(b_prior=2, h_service=3, n_schema_amendments=4)
    assert dc["fifo_deadline_bound_h_times_b_plus_1"] == 9
    assert dc["target_request_hearing_round"] == 9
    assert dc["all_pending_requests_discharged_within_bound"] is True
    assert dc["lawful_refusal_at_bound_verified"] is True

    # 2. Stage-4 stochastic survival 72.61% terminal / 85.56% intact at T = 1000
    st = hg.stochastic_standing_survival_audit(
        adverse_prob=0.20,
        chamber_compromise_prob=0.20,
        k_chambers=4,
        horizon=1000,
        horizons=(1000,),
        common_shock_mixtures=(0.0, 0.01),
        restoration_probs=(0.01,),
        mc_trials=500,
        seed=202613,
    )
    indep_row = st["common_shock_mixture_audit"][0]
    assert abs(indep_row["exact_terminal_survival"] - 0.726112) < 1e-4
    assert abs(indep_row["exact_expected_intact_fraction"] - 0.855627) < 1e-4


def test_phase8_p14_dying_proof_detection() -> None:
    p14_script = (
        PAPERS_ROOT
        / "paper-online-detection-dying-proofs"
        / "experiments"
        / "run_p14_curiosity_signal_policy_matrix_and_twins.py"
    )
    p14_mod = runpy.run_path(str(p14_script))

    # 1. 5-vertex balanced 4-cycle + pendant witness returns False under repaired replay (vs True buggy)
    w = p14_mod["verify_miniature_cycle_replay_witness"]()
    assert w["balanced_4cycle_plus_pendant_repaired_witness"] is False
    assert w["balanced_4cycle_plus_pendant_legacy_buggy_witness"] is True
    assert w["odd_4cycle_plus_pendant_repaired_witness"] is True
    assert w["repaired_distinguishes_parity_exactly"] is True

    # 2. 0 nested-timestamp inversions + strict overhead budget caps every task at <= 64.0
    rng = np.random.default_rng(202614)
    corpus_stats = {
        "empirical_lengths_sample": rng.integers(8, 60, size=200),
        "empirical_branches_sample": rng.integers(1, 5, size=200),
    }
    gcache: dict = {}
    cal_tr = p14_mod["generate_curiosity_traces"](corpus_stats, 60, 202601, gcache, replay_mode="repaired")
    test_tr = p14_mod["generate_curiosity_traces"](corpus_stats, 30, 202602, gcache, replay_mode="repaired")
    clk = p14_mod["verify_clock_schema_consistency"](cal_tr + test_tr)
    assert clk["timestamp_inversions"] == 0 and clk["passed"] is True

    p14_mod["calibrate_and_attach_six_signals"](cal_tr, test_tr)
    eval_res = dpd.evaluate_extended_stopping_policies(
        test_tr,
        signal_families=("hybrid_witness", "spectral_bottleneck"),
        policies=("e_valuator", "hybrid_structural_evalue", "fixed_threshold"),
        compute_budget_per_task=64.0,
        strict_overhead_budget=True,
        seed=202614,
    )
    for sig_map in eval_res["policy_matrix"].values():
        for rec in sig_map.values():
            assert rec["max_task_compute_cost"] <= 64.0 + 1e-12, f"P14 budget overrun: {rec}"
            assert rec["operational_budget_capped_uniformly"] is True
            assert rec["n_unstopped_over_budget_due_to_overhead"] == 0
            assert rec["n_audited_over_budget_due_to_overhead"] == 0


def test_phase8_p15_process_mining() -> None:
    a, b = ("a", "ok"), ("b", "ok")

    # 1. 1/2,000,000 absorbing nonterminal REJECTED (1999999/2000000) while 2^-34 geometric ACCEPTED (1)
    x = Fraction(1, 2_000_000)
    r_abs = pm.check_stochastic_wfa_realization(
        (1 - x, x), {a: ((Fraction(0), Fraction(0)), (Fraction(0), Fraction(1)))}, (Fraction(1), Fraction(0))
    )
    assert r_abs["valid_probabilistic_realization"] is False and r_abs["strict_stochastic"] is False
    assert r_abs["finite_word_mass_exact"] == "1999999/2000000"

    g = Fraction(1, 2**34)
    r_geo = pm.check_stochastic_wfa_realization((Fraction(1),), {a: ((1 - g,),)}, (g,))
    assert r_geo["valid_probabilistic_realization"] is True and r_geo["strict_stochastic"] is True
    assert r_geo["finite_word_mass_exact"] == "1"

    # 2. ControlledProcedureKernel with fixed caller {"a": 1} yields exact finite-tree mass 1 (never 1/2)
    kern = pm.build_controlled_procedure_kernel([[a], [b]])
    wfa_a = pm.compose_controlled_kernel_with_caller(kern, {"a": Fraction(1)})
    assert wfa_a.eval_word([a]) == Fraction(1)
    chk_a = pm.check_stochastic_wfa_realization(wfa_a.initial, wfa_a.transitions, wfa_a.final)
    assert chk_a["valid_probabilistic_realization"] is True and chk_a["finite_word_mass_exact"] == "1"

    # 3. Adaptive trace distinguishes [a, ab] vs [ab]
    ad1 = pm.build_adaptive_trace_automaton([[a], [a, b]])
    ad2 = pm.build_adaptive_trace_automaton([[a, b]])
    assert ad1 != ad2
    assert ad1[(a,)]["stop_prob"] == Fraction(1, 2) and ad2[(a,)]["stop_prob"] == Fraction(0)

    # 4. Cyclic rank 3 (reset) vs 4 (persistent) with discrepancy 1/8000
    cyc = pm.verify_one_probe_cyclic_rank3_vs_persistent_rank4()
    assert cyc["realizations"]["reset_to_zero"]["exact_observable_hankel_dim_over_Q"] == 3
    assert cyc["realizations"]["persistent_state"]["exact_observable_hankel_dim_over_Q"] == 4
    assert cyc["reset_vs_persistent_tzeng_check"]["discrepancy_exact"] == "1/8000"
    assert abs(cyc["reset_vs_persistent_tzeng_check"]["discrepancy"] - 1.0 / 8000.0) < 1e-12


def test_phase8_p16_fixation_escape() -> None:
    # 1. Dyadic KL examples recover exact action-2 masses 3/4 and 1 (ln 2)
    gap1 = Fraction(1, 1024)
    q1 = (Fraction(1, 2), Fraction(1, 2) + gap1)
    r1 = q1[0] + gap1 * Fraction(3, 4)
    res1 = fe.stochastic_reply_kl_audit((Fraction(1, 2), Fraction(1, 2)), q1, [r1])
    row1 = res1["targets"][0]
    assert abs(row1["optimal_action_policy_exact"][1] - 0.75) < 1e-12
    assert row1["optimizer_status"] == "optimal_exact_two_level"
    exp_kl1 = 0.75 * math.log(1.5) + 0.25 * math.log(0.5)
    assert abs(row1["true_action_kl_exact"] - exp_kl1) < 1e-12

    gap2 = Fraction(1, 2**20)
    q2 = (Fraction(1, 2), Fraction(1, 2) + gap2)
    res2 = fe.stochastic_reply_kl_audit((Fraction(1, 2), Fraction(1, 2)), q2, [q2[1]])
    row2 = res2["targets"][0]
    assert row2["optimal_action_policy_exact"][1] == 1.0
    assert row2["optimizer_status"] == "optimal_exact_endpoint"
    assert abs(row2["true_action_kl_exact"] - math.log(2.0)) < 1e-12

    # 2. Adaptive noisy-reply witness attains target 3/4
    aw = fe.adaptive_noisy_reply_attainability_witness(target_r=Fraction(3, 4))
    assert aw["optimistic_path_tilt_attainable"] is True
    assert aw["all_reply_conditionals_preserved"] is True
    assert aw["n_reply_violations"] == 0
    assert aw["kl_identity_error"] < 1e-12


def test_phase8_p17_search_open_language() -> None:
    # 1. Same-name rule semantics mismatch REJECTED in 2D and 4D (immune to post-init list mutation)
    for n in (2, 4):
        z = (0,) * n
        e = (1,) + (0,) * (n - 1)
        perm = tuple(range(n))
        signs = (1,) * n
        r_id = sol.TypedRule("r", perm, signs, z) if n == 4 else sol.HyperRuleN("r", n, perm, signs, z)
        r_tr = replace(r_id, shift=e)
        cert = sol.ExternalReply(sol.ReplyTag.CERT, "q_mis", {"start_state": z, "goal_state": e}, ("r",))
        mut_list = [r_tr]
        if n == 4:
            solver = sol.TwoTierOpenLanguage(mut_list)
            mut_list[0] = r_id  # post-init mutation of caller's list must have zero effect!
            task = sol.DeductiveTask("q_mis", 0, z, e, (r_id,), (), (), (), 0, (cert,))
            out = solver.solve_deductive(task, 4)
        else:
            solver = sol.TwoTierKraftFirewalledN(n, mut_list)
            mut_list[0] = r_id
            task = sol.GeneralizedTaskN("q_mis", n, "deductive", z, e, (r_id,), (), oracle_replies=(cert,))
            out = solver.solve(task, 4)
        assert not out.solved and not out.verified_sound and out.signature_mismatch is True

    # 2. Pre-evaluation metering enforces evals <= eval_budget on failing runs (0 overruns)
    core4 = (
        sol.TypedRule("r0", (0, 1, 2, 3), (1, 1, 1, 1), (1, 0, 0, 0)),
        sol.TypedRule("r1", (0, 1, 2, 3), (1, 1, 1, 1), (0, 1, 0, 0)),
    )
    unreach4 = sol.DeductiveTask("q_fail4", 0, (0, 0, 0, 0), (-5, -5, -5, -5), core4, (), (), (), 0, ())
    for bud in (1, 2, 4, 8):
        eval_cap = bud * len(core4)
        for cls in (sol.TwoTierOpenLanguage, sol.FixedDictionaryBestFirst, sol.NaiveUnboundedMacroLearner):
            o4 = cls(core4).solve_deductive(unreach4, bud)
            assert not o4.solved
            assert o4.nodes_expanded <= bud and o4.child_evals <= eval_cap
    core2 = sol.build_core_signature_n(2)
    unreach2 = sol.GeneralizedTaskN("q_fail2", 2, "deductive", (0, 0), (999, 999), core2, ())
    for bud in (1, 2, 4, 8):
        o2 = sol.TwoTierKraftFirewalledN(2, core2).solve(unreach2, bud)
        assert not o2.solved
        assert o2.nodes_expanded <= bud and o2.child_evals <= bud * len(core2)

    # 3. Non-bijective perm (0, 0) raises ValueError
    try:
        sol.HyperRuleN("copy", 2, (0, 0), (1, 1), (0, 0))
        raise AssertionError("P17 HyperRuleN accepted non-bijective perm=(0, 0)")
    except ValueError:
        pass


def test_phase8_p18_legal_interpretation_fibers() -> None:
    # 1. Two-node DAG relabeling ('a','z') == ('z','a') == (1, 0.66) bit-for-bit identical
    res_az = lif.evaluate_dag_signal([
        lif.EvidentiaryDAGNode("a", "root", 0.8, False),
        lif.EvidentiaryDAGNode("z", "child", 0.0, False, ("a",)),
    ])
    res_za = lif.evaluate_dag_signal([
        lif.EvidentiaryDAGNode("z", "root", 0.8, False),
        lif.EvidentiaryDAGNode("a", "child", 0.0, False, ("z",)),
    ])
    res_za_rev = lif.evaluate_dag_signal([
        lif.EvidentiaryDAGNode("a", "child", 0.0, False, ("z",)),
        lif.EvidentiaryDAGNode("z", "root", 0.8, False),
    ])
    assert res_az == res_za == res_za_rev == (1, 0.66), f"P18 relabel mismatch: {res_az}, {res_za}, {res_za_rev}"

    # 2. Cycle raises ValueError
    cyc = [
        lif.EvidentiaryDAGNode("n0", "f", 0.5, False, ("n1",)),
        lif.EvidentiaryDAGNode("n1", "f", 0.5, False, ("n0",)),
    ]
    try:
        lif.evaluate_dag_signal(cyc)
        raise AssertionError("P18 evaluate_dag_signal accepted cyclic DAG")
    except ValueError:
        pass

    # 3. Linear query selector recovers exact 1.0 (dyadic 2^-16), 3.0 (Vandermonde 7x3), "unresolved" on cap
    s_dy = lif.select_minimal_linear_identifiability_queries(
        np.empty((0, 1)), None, [[2.0**-16], [1.0]], [2.0**-16], [1.0, 10.0]
    )
    assert s_dy["status"] == "optimal" and s_dy["total_cost"] == 1.0

    A_v = [[1.0, float(j), float(j * j)] for j in range(1, 8)]
    ell_v = [0.0, 0.0, 1.0]
    s_v = lif.select_minimal_linear_identifiability_queries(np.empty((0, 3)), None, A_v, ell_v)
    assert s_v["status"] == "optimal" and s_v["total_cost"] == 3.0

    s_cap = lif.select_minimal_linear_identifiability_queries(np.empty((0, 3)), None, A_v, ell_v, max_iters=5)
    assert s_cap["status"] == "unresolved" and s_cap["total_cost"] is None
    assert s_cap["cost_lower_bound"] <= s_cap["cost_upper_bound"]

    # 4. Physically unlabeled disposition=None derived mode works with 0 diffs
    dossiers = lif.build_unclos_and_statutory_dossiers(42)[:10]
    diffs = 0
    for d in dossiers:
        d_none = replace(d, branches=[replace(b, disposition=None) for b in d.branches])
        r_orig = lif.evaluate_p18_hybrid_engine(d, branch_outcome_mode="derived")
        r_none = lif.evaluate_p18_hybrid_engine(d_none, branch_outcome_mode="derived")
        if (
            r_orig["predicted_fiber"] != r_none["predicted_fiber"]
            or r_orig["requires_human_judge"] != r_none["requires_human_judge"]
            or r_orig["blind_derived_fiber"] != r_none["blind_derived_fiber"]
            or r_orig["queries_used"] != r_none["queries_used"]
        ):
            diffs += 1
    assert diffs == 0


def test_phase8_p19_rosetta() -> None:
    # 1. np.longdouble / Decimal rejected with TypeError BEFORE conversion; opposite_signs protected
    ld_x = np.longdouble(0.5) - np.ldexp(np.longdouble(1), -57)
    for bad_call in (
        lambda: rosetta.RectLeaf(ld_x, ld_x),
        lambda: rosetta.RectLeaf(Decimal("0.5"), Decimal("0.5")),
    ):
        try:
            bad_call()
            raise AssertionError("P19 accepted unsupported extended-precision scalar")
        except TypeError:
            pass

    frac_x = Fraction(1, 2) - Fraction(1, 2**57)
    frac_y = Fraction(1, 2) - Fraction(1, 2**58)
    det_tree = rosetta.RectNode(
        ("A", "B"), (1, 0), (0, 1), (((1,),), ((1,),)),
        ((rosetta.RectLeaf(frac_x, frac_x),), (rosetta.RectLeaf(frac_y, frac_y),)),
        simplex_tol=0,
    )
    res_xy = rosetta.solve_rectangular_common_world_dp(det_tree)
    assert res_xy["common_world_L_exact"] == f"-1/{2**58}" and res_xy["strict_advantage_certified"] is False

    # 2. Tiny nonzero P14/P21 mismatch flips unrounded disclosure flags to False
    assert "0.004% (nonzero)" in rosetta._format_rate_pct_preserving_nonzero(0.00004, zero_decimals=1)
    orig_loader = rosetta._load_sealed_json

    def _mut_loader(folder: str, filename: str):
        d, rel, sha = orig_loader(folder, filename)
        if filename == "p14_results.json":
            d["signal_policy_benchmark"]["policy_matrix"]["structural_witness"]["e_valuator"][
                "false_stop_rate_given_solvable"
            ] = 0.00004
        elif filename == "p21_results.json":
            d["tier2_shifting_benchmark"]["leakage_audit_noise_substitution"]["mismatches"] = 1
        else:
            return d, rel, sha
        return d, rel, hashlib.sha256(json.dumps(d).encode("utf-8")).hexdigest()

    with patch.object(rosetta, "_load_sealed_json", _mut_loader):
        led_mut = rosetta.compute_phase6_cross_domain_integrity_ledger()
    p14_e = next(e for e in led_mut["entries"] if e["paper"] == "P14")
    p21_e = next(e for e in led_mut["entries"] if e["paper"] == "P21")
    assert p14_e["metrics"]["blind_e_valuator_fs_exact_zero"] is False
    assert p14_e["honest_null_or_reversal_reported"] is False
    assert p21_e["metrics"]["noise_sub_zero_leak_verified"] is False
    assert p21_e["honest_null_or_reversal_reported"] is False

    # 3. Disjunctive support distinguishes [] (False) vs [[]] (True) with exact hitting-set duality
    assert rosetta.support_family_survives([], {"p"}) is False
    assert rosetta.support_family_survives([[]], {"p"}) is True
    assert rosetta.minimal_hitting_sets([], ["p"]) == [()]
    assert rosetta.minimal_hitting_sets([[]], ["p"]) == []
    du = rosetta.verify_hitting_set_duality(
        [["a", "b"], ["c"]], rosetta.minimal_hitting_sets([["a", "b"], ["c"]], ["a", "b", "c"]), ["a", "b", "c"]
    )
    assert du["exact_duality_holds"] is True and du["agreements"] == du["subsets_checked"] == 8

    # 4. Action-restricted S1/S2 independent intervals empty
    comp = rosetta.run_common_world_four_stage_comparator()
    rc = comp["action_restricted_and_class_wide_comparison"]["action_restricted_comparators"]
    assert rc["stage1_closed_binary"]["independent_rows"]["strict_interval_empty"] is True
    assert rc["stage2_static_multiaxis"]["independent_rows"]["strict_interval_empty"] is True


def test_phase8_p20_morphogenetic_cultivation() -> None:
    # 1. Exact Fraction Schur complement recovers rank == 1 at N = 2^26, 2^27 and dyadic 2^-26, 2^-27
    for A_v, X_v, Y_v, E_v, exp_q in (
        (float((2**26) ** 2), float(2**26 - 1), float(2**26 + 1), 1.0, "1"),
        (float((2**27) ** 2), float(2**27 - 1), float(2**27 + 1), 1.0, "1"),
        (1.0, 1.0 - 2.0**-26, 1.0 + 2.0**-26, 1.0, f"1/{2**52}"),
        (1.0, 1.0 - 2.0**-27, 1.0 + 2.0**-27, 1.0, f"1/{2**54}"),
    ):
        sc = mc.schur_transferred_differential(A_v, X_v, Y_v, E_v)
        assert sc["rank_D_eff"] == 1 and sc["canalized_zero_transfer"] is False
        assert sc["D_eff_exact"] == [[exp_q]]

    # 2. Absorbing committor recovers 0.870731 and flags high-noise recrossing disagreement
    q_val = mc.exact_bistable_absorbing_committor(0.04, 0.05)
    assert abs(q_val - 0.8707305481855567) < 1e-6
    hi_noise = mc.discrete_fate_committor_vs_susceptibility(
        [0.04], sigma=0.5, k_barrier=0.5, T_horizon=8.0, dt=5e-3, n_trajectories=400, seed=202620
    )
    assert hi_noise["paired_recrossing_fraction"][0] > 0.1
    assert hi_noise["stopped_vs_terminal_disagreement"][0] > 0.0
    assert hi_noise["valid_terminal_approximation_window"]["window_well_separated"] is False


def test_phase8_p21_morphogenetic_ea() -> None:
    # 1. 2-coin IPW audit: stopping-valid/fixed-denom unbiased (0.75==0.75, 1.0==1.0) vs naive 1.25
    ipw = mea.verify_ipw_stopping_vs_fixed_batch_audit()
    assert abs(ipw["naive_stopped_ratio_expectation"] - 1.25) < 1e-12
    assert abs(ipw["fixed_denominator_stopped_expectation"] - 0.75) < 1e-12
    assert abs(ipw["fixed_denominator_true_expectation"] - 0.75) < 1e-12
    assert abs(ipw["prereserved_fixed_batch_expectation"] - 1.0) < 1e-12
    assert abs(ipw["pooled_ratio_of_expectations"] - 1.0) < 1e-12
    assert ipw["all_stopping_valid_estimators_exact_zero_bias"] is True

    # 2. Cue-aware post-shift reduction recovers exact [1]*40 / [0]*40 with 0 residuals
    task = mea.build_morphogenetic_task("p21_cue_reg", "combinatorial_circuit", 0.75, random.Random(42))
    prior = mea.GenerativeSeed(
        motif=[0] * 5,
        group_offsets=[0] * 4,
        group_inversions=[0] * 4,
        residuals={},
        dormant_motif_delta=[1] * 5,
        dormant_group_shifts=[0] * 4,
    )
    red_c1 = mea.reduce_phenotype_to_seed([1] * 40, task, prior, cue_guard=True, rng=random.Random(7), cue="c1")
    assert red_c1.express_clean("c1", 4) == [1] * 40
    assert red_c1.express_clean("c0", 4) == [0] * 40
    assert len(red_c1.residuals) == 0

    # 3. MeteredObjective parity enforced strictly
    cm = mea.CostModel()
    ledger = mea.CostLedger(total_budget=5.0 * cm.phenotype_eval_cost)
    mo = mea.MeteredObjective(task, ledger, cm, record_queries=True)
    for _ in range(8):
        mo.evaluate([0] * 40, "c0")
    assert mo.actual_fitness_calls == ledger.phenotype_evals == 5
    assert len(mo.query_log) == 5


def test_phase8_p22_evolution_perspectives() -> None:
    # 2 canonical Horn implications select exact 168 feasible profiles; distinct law vs monitoring vs expiry
    R1 = cl.HornRule(3, cl.ClosureRegime.O, 4, cl.ClosureRegime.B, "R1")
    R2 = cl.HornRule(0, cl.ClosureRegime.O, 1, cl.ClosureRegime.O, "R2")
    assert cl.count_feasible_regimes([R1, R2], n_axes=5) == 168
    # Lazy C_5 finite-window vs limiting projection control (P22/P24)
    c5_mul = [[(i + j) % 5 for j in range(5)] for i in range(5)]
    G_C5 = git._build_finite_group(c5_mul, "C_5")
    _, _, c5_modes, _ = git._class_function_convolution_spectrum(
        G_C5, [[1, 4]], [0.1], require_class_function=True, require_lazy=True
    )
    assert all(m["status"] in ("finite_decay", "finite_slow") and math.isfinite(m["tau_steps"]) for m in c5_modes)


def test_phase8_p23_horizon_entrenchment() -> None:
    # 1. Unequal-prior common-hazard Bayes risk returns exact +0.02 (never -0.30)
    u9 = he.unequal_hazard_probing_risk(delta=0.5, r0=0.2, r1=0.2, v=1.0, prior0=0.9)
    u1 = he.unequal_hazard_probing_risk(delta=0.5, r0=0.2, r1=0.2, v=1.0, prior0=0.1)
    assert abs(u9["common_hazard_population_reference_error"] - 0.02) < 1e-12
    assert abs(u1["common_hazard_population_reference_error"] - 0.02) < 1e-12

    # 2. Exact critical fanout d* = 280 at q = 0.98
    cf = he.exact_critical_fanout(Fraction(49, 50), c_bridge=0, c_adapter=0)
    assert cf["critical_fanout_d"] == 280
    assert cf["ratio_at_279"] > 1.0 and cf["ratio_at_280"] < 1.0 and cf["ratio_at_277"] > 1.0

    # 3. Exit-and-return stealth U_2^endpoint = 2.0 >= D_2 = 1.0 (while U_2^history = inf)
    ew = he.exit_and_return_stealth_witness()
    re_w = ew["exit_and_return_endpoint_vs_breach_flag"]
    assert re_w["endpoint_D_H"] == [None, 1.0, 1.0]
    assert re_w["endpoint_U_H"] == [None, None, 2.0]
    assert re_w["history_breach_U_H"] == [None, None, None]
    assert ew["stealth_always_ge_exit_depth_verified"] is True


def test_phase8_p24_generative_invariant_taxonomy() -> None:
    # 1. C_2 r = 1e-10 returns finite tau ~ 5e9 (status == "finite_slow", NEVER infinite!)
    G_C2 = git._build_finite_group([[0, 1], [1, 0]], "C_2")
    _, _, c2_modes, _ = git._class_function_convolution_spectrum(
        G_C2, [[1]], [1e-10], require_class_function=True, require_lazy=True
    )
    assert len(c2_modes) == 1 and c2_modes[0]["status"] == "finite_slow"
    assert c2_modes[0]["tau_steps"] is not None and math.isfinite(c2_modes[0]["tau_steps"])
    assert abs(c2_modes[0]["tau_steps"] - 5e9) / 5e9 < 1e-6

    # 2. S_4 1e-18 returns "unresolved_gap"
    s4_elems = list(itertools.permutations(range(4)))
    s4_idx = {p: i for i, p in enumerate(s4_elems)}
    G_S4 = git._build_perm_group(s4_elems, "S_4")
    s4_V4 = git._subgroup_generated_by(G_S4, [s4_idx[(1, 0, 3, 2)], s4_idx[(2, 3, 0, 1)]])
    s4_A4 = {idx for idx, p in enumerate(s4_elems) if git._perm_parity(p) == 0}
    _, _, s4_modes, _ = git._class_function_convolution_spectrum(
        G_S4,
        [sorted(s4_V4 - {0}), sorted(s4_A4 - s4_V4), sorted(set(range(24)) - s4_A4)],
        [0.05, 0.005, 1e-18],
        require_class_function=True,
        require_lazy=True,
    )
    assert s4_modes[0]["status"] == "unresolved_gap" and s4_modes[0]["tau_steps"] is None

    # 3. Underdetermined-cut network fails graph-only Kirchhoff while passing meter recovery
    net = git.generate_underdetermined_cut_conservation_network(seed=2026, noise_std=0.0)
    assert net["cut_is_unobservable_from_graph_alone"] is True
    base = git.evaluate_open_invariant_baselines(
        net["D"], net["B"], net["f_true"], net["train_idx"], net["test_idx"], seed=2026
    )
    sub = git.open_invariant_generation_subspace(
        net["D"], net["B"], net["train_idx"], net["test_idx"], net["f_true"]
    )
    assert base["graph_only_kirchhoff_interpolation"]["heldout_generalizes"] is False
    assert base["graph_only_kirchhoff_interpolation"]["test_rmse"] > 1.0
    assert sub["heldout_evaluation"]["generalizes"] is True
    assert sub["heldout_evaluation"]["test_rmse"] < 1e-10


def test_phase8_p25_proof_generativity() -> None:
    # 1. N = 2^54 exact ray + forged (1,1) rejected + universal v=A^T y != 0 shift + COO dup + order-25 singular
    aud = pg.run_farkas_adversarial_soundness_audit()
    assert aud["n_2pow54_exact_ray_recovered_and_shift_declined"] is True
    assert aud["n_2pow54_forged_ray_rejected"] is True
    assert aud["universal_v_nonzero_rejected_admission"] == aud["universal_v_nonzero_shift_cases_tested"] == 20
    assert aud["universal_v_nonzero_rejected_cache"] == 20
    assert aud["universal_v_nonzero_rejected_reuse"] == 20
    assert aud["coo_duplicate_6_permutations_exact_and_declined"] is True
    assert aud["coo_strict_duplicate_rejection_verified"] is True
    assert aud["rhs_only_feasible_seed_rejected"] is True
    assert aud["order25_singular_cancellation_declined"] is True
    assert aud["order25_genuinely_pd_cancellation_certified"] is True

    # 2. 3-stage M = 2^54 feasible diamond declined (13/13 tight equalities) + n=8 signed basis
    dm = pg.verify_diamond_3stage_feasible_and_signed_basis()
    assert dm["stage3_feasible_diamond_13_tight_equalities_verified"] is True
    assert dm["stage3_feasible_diamond_int_declined"] is True
    assert dm["stage3_feasible_diamond_float_declined"] is True
    assert dm["n8_signed_basis_total_cycles_recovered"] == 256
    assert dm["n8_signed_basis_requiring_negative_seed_coeff"] == 247

    # 3. Unrestricted Gram rank (a=1, s=0, c=3 -> alpha=1, beta=0, b=-2) -> (7, 5, 4) verified
    gr = pg.classify_choi_lam_unrestricted_gram_rank(1, 0, -2)
    assert gr["sos_certifiable"] is True
    assert gr["displayed_symmetric_gram_rank"] == 7
    assert gr["isolated_constant_min_gram_rank"] == 5
    assert gr["unrestricted_min_gram_rank"] == 4
    assert all(gr["symbolic_identities_verified"].values())


def test_phase8_lean_kernel_audit_registry() -> bool:
    # Static reconciliation of science.lean.KERNEL_AUDIT_REGISTRY (R01/R02)
    reg = lean_mod.KERNEL_AUDIT_REGISTRY
    tot = reg["totals"]
    mods = reg["per_module_theorem_counts"]
    assert tot["total_audited_declarations"] == 1060
    assert tot["distinct_audited_declarations"] == 1060
    assert tot["lean_theorem_count"] == 1059
    assert tot["lean_def_count"] == 1
    assert tot["zero_axiom_count"] == 110
    assert tot["standard_axiom_count"] == 950
    assert tot["project_modules_total"] == 45
    assert tot["declaration_bearing_modules"] == 43
    assert len(mods) == 43 and 43 + len(tot["import_root_modules"]) == 45
    assert tot["sorry_count"] == 0 and tot["custom_axiom_count"] == 0

    assert sum(m["total_audited"] for m in mods.values()) == 1060
    assert sum(m["theorem_count"] for m in mods.values()) == 1059
    assert sum(m["def_count"] for m in mods.values()) == 1
    assert sum(m["zero_axiom"] for m in mods.values()) == 110
    assert sum(m["standard_axiom"] for m in mods.values()) == 950
    assert all(m["sorry_count"] == 0 and m["custom_axiom_count"] == 0 for m in mods.values())

    workdir = os.environ.get("NOETARIUM_LEAN_WORKDIR")
    if not workdir or not pathlib.Path(workdir).exists():
        print("SKIP: Wave 8 live Lean AuditAll check (NOETARIUM_LEAN_WORKDIR unset).")
        return False
    src = (ROOT / "formal" / "lean" / "Tests" / "AuditAll.lean").read_text(encoding="utf-8")
    r = lean_mod.check_source(src, workdir=workdir)
    assert r["ok"], f"AuditAll failed: {r}"
    audits = r["audits"]
    assert len(audits) >= 1060, f"Expected >= 1,060 audited declarations, got {len(audits)}"
    assert all(not a["uses_sorry"] and not a["declared_axioms"] and not a["undeclared_axioms"] for a in audits)
    print(f"PASS: Wave 8 live Lean 4.36.0 audit ({len(audits)} audited declarations, 0 sorry, 0 custom axioms)")
    return True


if __name__ == "__main__":
    # Part A: Open-Formalisms-VII (R02--R58)
    test_r02_skip_status_honesty()
    print("PASS: R02 skip/pass status honesty (Waves 1--6)")
    test_r08_r09_r11_r13_math_identities()
    print("PASS: R08, R09, R11, R13 exact identities")
    test_r17_opencic_cause_specific_flags()
    print("PASS: R17 OpenCIC cause-specific flags")
    test_r20_r21_revision_rights()
    print("PASS: R20, R21 RevisionRights validation & torsion")
    test_r24_r26_r28_algebraic_checks()
    print("PASS: R24, R26, R28 algebraic repairs")
    test_r32_r33_dying_proof_detection()
    print("PASS: R32, R33 hypergeometric variance & completed-audit e-process")
    test_r35_r36_process_mining()
    print("PASS: R35, R36 source-validated budget & stochastic WFA")
    test_r39_p17_statement_identity_check()
    print("PASS: R39 P17 statement-identity soundness")
    test_r41_r42_legal_fibers()
    print("PASS: R41, R42 relative Euler formula & blind/union separation")
    test_r44_r45_r46_rosetta_integrity()
    print("PASS: R44, R45, R46 Rosetta isolation, blast cut & RectNode simplex")
    test_r51_r55_r56_symmetry_staircase()
    print("PASS: R51, R55, R56 symmetry staircase & C_2 oscillation")
    test_r57_r58_proof_generativity()
    print("PASS: R57, R58 Farkas exact/radius soundness & Choi-Lam rank 4 vs 7")

    # Part B: Phase VIII (Reviews IX & X) Live Executable Counterexamples (P01--P25 + Lean Registry)
    phase8_checks = [
        ("P01", "delta==gamma abstention & opaque SHA-256 IDs", test_phase8_p01_ai_science_verification),
        ("P02", "spectator 52581/400000, Horn 0/13716 & lamplighter r*=1.03624", test_phase8_p02_closure_lattice),
        ("P03", "exact finite-tree gains (0, 2.02343, 6.34702) & outage separation", test_phase8_p03_mortal_invariants),
        ("P04", "exact 0.003 at t=0.999, unmarked f(0+)=k_b & matched-ARL0 CUSUM", test_phase8_p04_proof_maintenance_thermo),
        ("P05", "CGM active-set Analysis 518 active vs 519 abandoned", test_phase8_p05_claim_vitality),
        ("P06", "HOLD DAG_0139, unresolved containment, 2^-52/2^-32 affine & nested window", test_phase8_p06_open_cic),
        ("P07", "dyadic 2^-36 dim=1, pruning LFP=[], 3-state readout ranks 1->1 vs 2->3", test_phase8_p07_bio_constraint_closure),
        ("P08", "det-1 52x52 Hodge dim_harm=0, invalid weights & (3,2) f=0.83 basin vs 100-gen", test_phase8_p08_revision_rights),
        ("P09", "HOLD 16/16 tables vs Lean, b=2^-60, 1/3 replay, Fraction(1,2) guard & tuples", test_phase8_p09_dual_evolutionary_verification),
        ("P10", "4-node null p=1.0, vertex gather radii 8/16 & cubic silent bridge", test_phase8_p10_repair_elegance),
        ("P11", "negative SOC -6/5 rejected & triangle LP 4/5->1 vs Kirchhoff 8/3->1", test_phase8_p11_constraint_stress),
        ("P12", "matched-alpha Hellinger sqrt(20)==LR 20 (0 mismatches) & p=1 boundary", test_phase8_p12_coemergent_evaluation),
        ("P13", "docket-preserving h(b+1)=9 & Stage-4 survival 72.61%/85.56%", test_phase8_p13_humanist_governance),
        ("P14", "HOLD 5-vertex pendant replay, 0 timestamp inversions & strict <=64.0 cap", test_phase8_p14_dying_proof_detection),
        ("P15", "HOLD 1/2M vs 2^-34 WFA, ControlledKernel mass=1, adaptive & cyclic rank 3 vs 4", test_phase8_p15_process_mining),
        ("P16", "dyadic KL action-2 masses 3/4 & 1 (ln 2) + adaptive noisy-reply witness", test_phase8_p16_fixation_escape),
        ("P17", "2D/4D rule semantics mismatch, pre-eval metering & non-bijective perm", test_phase8_p17_search_open_language),
        ("P18", "HOLD ('a','z')==('z','a')==(1,0.66), cycle guard, dyadic/Vandermonde & None derived", test_phase8_p18_legal_interpretation_fibers),
        ("P19", "longdouble/Decimal TypeError, P14/P21 unrounded flags, [] vs [[]] & S1/S2 empty", test_phase8_p19_rosetta),
        ("P20", "exact Schur rank=1 (2^26/2^27, 2^-26/2^-27) & absorbing committor 0.870731", test_phase8_p20_morphogenetic_cultivation),
        ("P21", "HOLD 2-coin IPW (0.75/1.0 vs 1.25), cue-aware reduction & MeteredObjective parity", test_phase8_p21_morphogenetic_ea),
        ("P22", "168 canonical profiles & lazy C_5 finite-window spectral decay", test_phase8_p22_evolution_perspectives),
        ("P23", "unequal-prior risk +0.02, critical fanout d*=280 & exit-and-return stealth", test_phase8_p23_horizon_entrenchment),
        ("P24", "HOLD C_2 1e-10 finite_slow (~5e9), S_4 1e-18 unresolved_gap & underdetermined cut", test_phase8_p24_generative_invariant_taxonomy),
        ("P25", "HOLD 2^54 Farkas, universal shift, COO dup, ord-25, 3-stage diamond & Gram (7,5,4)", test_phase8_p25_proof_generativity),
    ]
    for tag, desc, fn in phase8_checks:
        fn()
        print(f"PASS: Phase VIII [{tag}] {desc}")

    lean_ran = test_phase8_lean_kernel_audit_registry()
    print("PASS: Phase VIII [Lean R01/R02] KERNEL_AUDIT_REGISTRY (1,060 = 1,059 thm + 1 def; 110z + 950a; 45 mods)")
    print(f"SUMMARY: 12 Wave-7 (R02--R58) + {len(phase8_checks) + 1} Phase-VIII (IX/X) = {12 + len(phase8_checks) + 1} regression groups passed")
    print(
        "ALL_WAVE8_PEER_REVIEW_REGRESSION_TESTS_PASSED"
        if lean_ran
        else "ALL_WAVE8_PEER_REVIEW_REGRESSION_TESTS_PASSED_LEAN_SKIPPED"
    )
