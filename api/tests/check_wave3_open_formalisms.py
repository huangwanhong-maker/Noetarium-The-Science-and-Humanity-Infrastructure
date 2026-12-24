"""Automated unit tests for Wave 3 Open Formalisms infrastructure (ADRs 0231-0234)."""

from __future__ import annotations

import os
import pathlib
import sys
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import ai_science_verification as asv
from science import constraint_stress as cs
from science import mortal_invariants as mi
from science import proof_maintenance_thermo as pmt


def test_wave3_engines() -> None:
    # P01: conditional release sharpness & coupled contraction instability
    P = np.array([0.5, 0.25, 0.25])
    Q = np.array([0.5, 0.45, 0.05])
    cb = asv.conditional_release_bound(P, Q, np.array([False, True, True]))
    assert cb["bound_holds"] and abs(cb["actual_conditional_tv"] - cb["theoretical_bound"]) < 1e-12
    print("PASS: science.ai_science_verification")

    # P03: common-mode redundancy floor >= p_common
    curve = mi.common_mode_failure_curve([1, 3, 5, 11, 21], p_indep=0.10, p_common=0.05)
    assert curve["all_above_floor"] and curve["all_le_cam_above_floor"]
    print("PASS: science.mortal_invariants")

    # P04: Kalman Riccati identity & bipartite TUR >= 2
    kt = pmt.kalman_tracking_info_rate(q=1.0, r_obs=0.5, dt_grid=[0.1, 1.0, 10.0])
    assert kt["max_prop10_identity_residual"] < 1e-12 and kt["all_satisfy_prop10_bound"]
    print("PASS: science.proof_maintenance_thermo")

    # P11: exact 3/2 triangle witness & zero duality gap
    tw = cs.triangle_period_conflict_witness()
    assert abs(tw["rho_joint_primal"] - 1.5) < 1e-10
    assert abs(tw["rho_joint_dual"] - 1.5) < 1e-10
    print("PASS: science.constraint_stress")


def test_lean_wave3() -> bool:
    workdir = os.environ.get("NOETARIUM_LEAN_WORKDIR")
    if not workdir or not pathlib.Path(workdir).exists():
        print("SKIP: Wave 3 live Lean check (NOETARIUM_LEAN_WORKDIR unset).")
        return False
    from science import lean

    src = (ROOT / "formal" / "lean" / "Tests" / "AuditAll.lean").read_text(encoding="utf-8")
    r = lean.check_source(src, workdir=workdir)
    assert r["ok"], f"AuditAll failed: {r}"
    audits = r["audits"]
    assert len(audits) >= 419, f"Expected >= 419 audited core theorems, got {len(audits)}"
    assert all(not a["uses_sorry"] and not a["declared_axioms"] and not a["undeclared_axioms"] for a in audits)
    print(f"PASS: Wave 3 Lean 4.36.0 audit ({len(audits)} audited theorems, 0 sorry, 0 custom axioms)")
    return True


if __name__ == "__main__":
    test_wave3_engines()
    lean_ran = test_lean_wave3()
    print("ALL_WAVE3_TESTS_PASSED" if lean_ran else "ALL_WAVE3_PYTHON_TESTS_PASSED_LEAN_SKIPPED")
