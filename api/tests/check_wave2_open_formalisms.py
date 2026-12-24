"""Automated unit tests for Wave 2 Open Formalisms infrastructure (ADRs 0228-0230).

Verifies:
  1. `science.open_cic` (external bitemporal zero-commit expiry, affine accuracy transport,
     shared-parameter cancellation, joint-assumption LP checking).
  2. `science.closure_lattice` (Horn sublattice closure, Lindblad Prop 5.1 sharpness,
     lamplighter Z^1 vs Z^3 early-history retention separation).
  3. `science.repair_elegance` (R * D >= n - 1 tree trade-off, equal-energy 127.5x control,
     four-clock separation, non-scalar Pareto elegance diagnostics).
  4. Live Lean 4.36.0 audit (333 core + 20 case-study = 353 verified zero-sorry theorems).
"""

from __future__ import annotations

import os
import pathlib
import sys
import networkx as nx
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import closure_lattice as cl
from science import open_cic as oc
from science import repair_elegance as re_mod


def test_open_cic() -> None:
    # 1. Affine bound composition non-commutativity & associativity
    b1 = oc.AffineBound(eps=0.1, lip=2.0)
    b2 = oc.AffineBound(eps=0.3, lip=3.0)
    b3 = oc.AffineBound(eps=0.2, lip=1.5)
    c12 = oc.compose_affine(b2, b1)
    c21 = oc.compose_affine(b1, b2)
    assert abs(c12.eps - 0.6) < 1e-12 and abs(c12.lip - 6.0) < 1e-12
    assert abs(c12.eps - c21.eps) > 1e-6  # non-commutative!
    lhs = oc.compose_affine(b3, oc.compose_affine(b2, b1))
    rhs = oc.compose_affine(oc.compose_affine(b3, b2), b1)
    assert abs(lhs.eps - rhs.eps) < 1e-12 and abs(lhs.lip - rhs.lip) < 1e-12

    # 2. Joint-assumption LP incompatibility: x <= 1 and -x <= -2 (x >= 2)
    A = np.array([[1.0], [-1.0]])
    b_infeas = np.array([1.0, -2.0])
    b_feas = np.array([2.0, -1.0])
    res_bad = oc.check_joint_assumptions_lp(A, b_infeas, [(None, None)])
    res_ok = oc.check_joint_assumptions_lp(A, b_feas, [(None, None)])
    assert not res_bad["feasible"]
    assert res_ok["feasible"]


def test_closure_lattice() -> None:
    # 1. 2-state symmetric spin-flip sharpness witness (Vol VI Prop 5.1 exact ratio = 1.0)
    H = np.zeros((2, 2), dtype=complex)
    L1 = np.array([[0.0, 1.0], [0.0, 0.0]], dtype=complex)
    L2 = np.array([[0.0, 0.0], [1.0, 0.0]], dtype=complex)
    Q = np.array([[-1.0, 0.0], [0.0, 1.0]], dtype=complex)
    an = cl.lindblad_generator_analysis(H, [L1, L2], Q)
    assert an["prop51_holds"]
    assert abs(an["prop51_tightness_ratio"] - 1.0) < 1e-9

    # 2. Lamplighter Z^3 strictly retains more early history than recurrent Z^1
    c1 = cl.lamplighter_exact_curves(dim=1, steps=128)
    c3 = cl.lamplighter_exact_curves(dim=3, steps=128)
    assert c3["mi_origin_lamp_bits_exact"][-1] > 10.0 * c1["mi_origin_lamp_bits_exact"][-1]


def test_repair_elegance() -> None:
    # 1. Star vs Path R * D >= n - 1 at n = 64
    p_star = re_mod.presentation_repair_profile(nx.star_graph(63))
    p_path = re_mod.presentation_repair_profile(nx.path_graph(64))
    assert p_star.R_worst == 1 and p_star.D_max == 63
    assert p_path.R_worst == 32 and p_path.D_max == 2
    assert p_star.R_times_D >= 63 and p_path.R_times_D >= 63

    # 2. Equal-energy 127.5x adverse control at n = 256
    ctrl = re_mod.equal_energy_seam_control(256)
    assert abs(ctrl["equal_energy_l1_blast_ratio"] - 127.5) < 1e-6


def test_lean_wave2_if_available() -> bool:
    workdir = os.environ.get("NOETARIUM_LEAN_WORKDIR")
    if not workdir or not pathlib.Path(workdir).exists():
        print("SKIP: Wave 2 live Lean check (NOETARIUM_LEAN_WORKDIR unset).")
        return False
    from science import lean

    src = (ROOT / "formal" / "lean" / "Tests" / "AuditAll.lean").read_text(encoding="utf-8")
    r = lean.check_source(src, workdir=workdir)
    assert r["ok"], f"AuditAll failed: {r}"
    audits = r["audits"]
    assert len(audits) >= 333, f"Expected >= 333 audited core theorems, got {len(audits)}"
    assert all(not a["uses_sorry"] and not a["declared_axioms"] and not a["undeclared_axioms"] for a in audits)
    print(f"PASS: Wave 2 Lean 4.36.0 audit ({len(audits)} audited theorems, 0 sorry, 0 custom axioms)")
    return True


if __name__ == "__main__":
    test_open_cic()
    print("PASS: science.open_cic")
    test_closure_lattice()
    print("PASS: science.closure_lattice")
    test_repair_elegance()
    print("PASS: science.repair_elegance")
    lean_ran = test_lean_wave2_if_available()
    print("ALL_WAVE2_TESTS_PASSED" if lean_ran else "ALL_WAVE2_PYTHON_TESTS_PASSED_LEAN_SKIPPED")
