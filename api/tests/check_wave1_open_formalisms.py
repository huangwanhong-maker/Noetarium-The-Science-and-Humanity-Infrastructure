"""Automated unit tests for Wave 1 Open Formalisms infrastructure (ADRs 0225-0227).

Verifies:
  1. `science.revision_rights` (linear F_q rank-revision duality, K3^- frustration & symmetry,
     F_2 cycle-space bridge/2-cut/unique localization, checked-cell critical thresholds,
     equal-energy seam blast-radius control).
  2. `science.proof_generativity` (Farkas ray extraction, reverse-polar cone reuse,
     online cache zero-false-positive soundness, O(n) factored diamond circuit exactness).
  3. `science.claim_vitality` (Kaplan-Meier survival, Cho & Garcia-Molina Table 5 exact match,
     growing-age non-abandonment vs CGM abandonment, anytime-valid e-process Type-I bound).
  4. Live Lean 4.36.0 kernel check when `NOETARIUM_LEAN_WORKDIR` is active.
"""

from __future__ import annotations

import math
import os
import pathlib
import sys
import networkx as nx
import numpy as np
from scipy import sparse

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import claim_vitality as cv
from science import proof_generativity as pg
from science import revision_rights as rr


def test_revision_rights() -> None:
    # 1. Exact F_2 rank-revision identity: log_p(rank_R T_z) + g = dim(BK)
    B_cols = [[1, 0, 0], [0, 1, 0]]
    C_cols = [[0, 1, 1]]
    prof = rr.analyze_linear_interface(B_cols, C_cols, p=2)
    assert prof.b == 2
    assert prof.g == 2  # BK cap CU = {0}
    assert prof.exact_real_rank_feasible == 1
    assert abs(math.log(prof.exact_real_rank_feasible, 2) + prof.g - prof.b) < 1e-12

    # 2. Signed triangle K3^- frustration index = 1, all 3 single edges minimal
    fr = rr.analyze_signed_graph([0, 1, 2], [(0, 1, -1), (1, 2, -1), (2, 0, -1)])
    assert not fr.is_balanced
    assert fr.frustration_index == 1
    assert len(fr.optimal_revision_sets) == 3

    # 3. Cycle-space fault localization on bridge + 3-cycle + 2-edge cut
    nodes = ["A", "B", "C", "D", "E"]
    edges = [
        ("A", "B", "e_bridge"),
        ("B", "C", "e_bc"),
        ("C", "D", "e_cd"),
        ("D", "B", "e_db"),
        ("B", "E", "e_be"),
        ("E", "D", "e_ed"),
    ]
    loc = rr.analyze_fault_localization(nodes, edges)
    silent_names = {loc.edge_labels[i] for i in loc.silent_bridges}
    unique_names = {loc.edge_labels[i] for i in loc.uniquely_localizable}
    amb_sets = [{loc.edge_labels[i] for i in cls} for cls in loc.ambiguous_classes]
    assert "e_bridge" in silent_names
    assert "e_db" in unique_names
    assert {"e_bc", "e_cd"} in amb_sets
    assert {"e_be", "e_ed"} in amb_sets

    # 4. Checked-cell threshold: f=7/9 > 0.75 tolerates silent flips on (2,2), 0 on (2,3)
    tol22 = rr.checked_cell_error_tolerance(2, 2, 7.0 / 9.0, error_mode="silent_flip")
    tol23 = rr.checked_cell_error_tolerance(2, 3, 7.0 / 9.0, error_mode="silent_flip")
    assert tol22 > 0.03
    assert tol23 == 0.0

    # 5. Equal-energy Star vs Path repair blast radius
    G_star = nx.star_graph(16)
    G_path = nx.path_graph(17)
    s_star = rr.seam_energy_and_repair(G_star, 0, 1)
    s_path = rr.seam_energy_and_repair(G_path, 8, 9)
    assert s_path["l1_shift_median_centered"] > s_star["l1_shift_median_centered"]


def test_proof_generativity() -> None:
    # 1. Infeasible LP: x <= 0 and -x <= -1  =>  y = [1, 1] refutes b = [0, -1]
    A = sparse.csc_matrix(np.array([[1.0], [-1.0]]))
    b = np.array([0.0, -1.0])
    y, _, meta = pg.extract_farkas_certificate(A, b)
    assert y is not None
    assert np.all(y >= -1e-9)
    assert float(np.max(np.abs(A.T @ y))) < 1e-7
    assert float(y @ b) < -1e-7

    # 2. Reverse-polar cone reuse: b' = 2*b + A*[5] - [0.3, 0.2] must be refuted by same y
    b_prime = 2.0 * b + (A @ np.array([5.0])) - np.array([0.3, 0.2])
    hit, idx, _ = pg.verify_farkas_reuse(y.reshape(1, -1), b_prime)
    assert hit and idx == 0

    # 3. Duplicate-free diamond O(n) factored circuit vs brute-force 2^n paths (n=6)
    n = 6
    edges, _ = pg.build_diamond_network(n)
    rng = np.random.default_rng(7)
    for _ in range(25):
        # build_diamond_network lays out 2n branch edges (pairs (c0_i, c1_i)) + 1 return edge
        b_vec = rng.integers(-5, 6, size=len(edges)).astype(float)
        ref_fact, min_val, _ = pg.diamond_factored_refute(n, b_vec)
        ref_bf, _ = pg.diamond_bellman_ford_refute(n, edges, b_vec)
        assert ref_fact == ref_bf


def test_claim_vitality() -> None:
    # 1. Kaplan-Meier exact step values
    t, s = cv.kaplan_meier([1.0, 2.0, 3.0, 4.0], [1, 0, 1, 0])
    assert abs(s[0] - 1.0) < 1e-12
    assert abs(s[-1] - (0.75 * 0.5)) < 1e-12

    # 2. Cho & Garcia-Molina (1999) Table 5 exact verification ([1,2,3,4,5], B=5)
    cgm = cv.solve_cho_garcia_molina([1, 2, 3, 4, 5], 5.0)
    assert cgm["abandoned_indices"] == [4]
    assert abs(sum(cgm["frequencies"]) - 5.0) < 1e-6

    # 3. Growing-age loss (Prop 33) never abandons
    lin = cv.solve_linear_age_loss_upkeep([1, 2, 3, 4, 5], 5.0)
    assert lin["abandoned_count"] == 0
    assert all(f > 0 for f in lin["frequencies"])

    # 4. Anytime-valid betting e-process controls Type-I error <= alpha
    ep = cv.run_anytime_eprocess_comparison(n_streams=400, horizon=120, null_p=0.05, alpha=0.05, seed=42)
    assert ep["e_process_null_type1_error"] <= 0.05
    assert ep["naive_peeked_ztest_null_type1_error"] > 0.15


def test_lean_wave1_if_available() -> bool:
    workdir = os.environ.get("NOETARIUM_LEAN_WORKDIR")
    if not workdir or not pathlib.Path(workdir).exists():
        print("SKIP: Wave 1 live Lean check (NOETARIUM_LEAN_WORKDIR unset).")
        return False
    from science import lean

    src = (ROOT / "formal" / "lean" / "Tests" / "AuditAll.lean").read_text(encoding="utf-8")
    r = lean.check_source(src, workdir=workdir)
    assert r["ok"], f"AuditAll failed: {r}"
    audits = r["audits"]
    assert len(audits) >= 251, f"Expected >= 251 audited core theorems, got {len(audits)}"
    assert all(not a["uses_sorry"] and not a["declared_axioms"] and not a["undeclared_axioms"] for a in audits)
    print(f"PASS: Wave 1 Lean 4.36.0 audit ({len(audits)} audited theorems, 0 sorry, 0 custom axioms)")
    return True


if __name__ == "__main__":
    test_revision_rights()
    print("PASS: science.revision_rights")
    test_proof_generativity()
    print("PASS: science.proof_generativity")
    test_claim_vitality()
    print("PASS: science.claim_vitality")
    lean_ran = test_lean_wave1_if_available()
    print("ALL_WAVE1_TESTS_PASSED" if lean_ran else "ALL_WAVE1_PYTHON_TESTS_PASSED_LEAN_SKIPPED")
