"""Automated unit tests for Wave 6 Open Formalisms infrastructure (ADRs 0244-0247)."""

from __future__ import annotations

import os
import pathlib
import sys
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import generative_invariant_taxonomy as git_mod
from science import horizon_entrenchment as he
from science import morphogenetic_cultivation as mc
from science import morphogenetic_ea as mea


def test_wave6_engines() -> None:
    # P23: Survival-constrained probing exact check
    e = he.survival_constrained_probing_error(delta=0.4, r_risk=0.2, alpha_budget=0.05)
    val = e["err_star"] if isinstance(e, dict) else float(e)
    assert abs(val - 0.42) < 1e-12
    print("PASS: science.horizon_entrenchment")

    # P24: Open invariant generation subspace Df = Bw
    D = np.array([[1.0, 0.0], [0.0, 1.0]])
    B = np.array([[1.0], [1.0]])
    sub = git_mod.open_invariant_generation_subspace(D, B)
    assert sub["dim_ker"] == 1 and sub["dim_formula_exact_match"]
    print("PASS: science.generative_invariant_taxonomy")

    # P20: Schur-complement mixed teratogenesis S = -x*y
    sc = mc.schur_transferred_differential(
        np.array([[0.0]]), np.array([[2.0]]), np.array([[3.0]]), np.array([[1.0]])
    )
    assert abs(float(sc["D_eff"][0, 0]) - (-6.0)) < 1e-12
    print("PASS: science.morphogenetic_cultivation")

    # P21: Adaptive training stopping DP monotonicity in rho
    dp0 = mea.solve_adaptive_training_stopping_dp(rho=0.0, horizon=10, reward_grid=np.linspace(0, 1, 6))
    dp2 = mea.solve_adaptive_training_stopping_dp(rho=0.2, horizon=10, reward_grid=np.linspace(0, 1, 6))
    assert dp0.expected_value_from_start > dp2.expected_value_from_start
    print("PASS: science.morphogenetic_ea")


def test_lean_wave6() -> bool:
    workdir = os.environ.get("NOETARIUM_LEAN_WORKDIR")
    if not workdir or not pathlib.Path(workdir).exists():
        print("SKIP: Wave 6 live Lean check (NOETARIUM_LEAN_WORKDIR unset).")
        return False
    from science import lean

    src = (ROOT / "formal" / "lean" / "Tests" / "AuditAll.lean").read_text(encoding="utf-8")
    r = lean.check_source(src, workdir=workdir)
    assert r["ok"], f"AuditAll failed: {r}"
    audits = r["audits"]
    assert len(audits) >= 725, f"Expected >= 725 audited core theorems, got {len(audits)}"
    assert all(not a["uses_sorry"] and not a["declared_axioms"] and not a["undeclared_axioms"] for a in audits)
    print(f"PASS: Wave 6 Lean 4.36.0 audit ({len(audits)} audited theorems, 0 sorry, 0 custom axioms)")
    return True


if __name__ == "__main__":
    test_wave6_engines()
    lean_ran = test_lean_wave6()
    print("ALL_WAVE6_TESTS_PASSED" if lean_ran else "ALL_WAVE6_PYTHON_TESTS_PASSED_LEAN_SKIPPED")
