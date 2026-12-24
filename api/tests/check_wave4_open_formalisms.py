"""Automated unit tests for Wave 4 Open Formalisms infrastructure (ADRs 0235-0238)."""

from __future__ import annotations

import math
import os
import pathlib
import sys
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import bio_constraint_closure as bcc
from science import coemergent_evaluation as ce
from science import dual_evolutionary_verification as dev
from science import humanist_governance as hg


def test_wave4_engines() -> None:
    # P07: Funk 2020 lung-to-gas-bladder model & archive repair dim
    net = bcc.funk_2020_lung_gas_bladder_enablement_model()["network"]
    co = bcc.compute_coinductive_typed_closure(net)
    assert co["is_fixed_point"] and co["is_nonempty"] and co["strictly_extends_inductive"]
    print("PASS: science.bio_constraint_closure")

    # P09: Switched instability negative control rho(A)=rho(B)=0.5, lambda_max(BA) > 4.25
    A = np.array([[0.5, 2.0], [0.0, 0.5]])
    B = np.array([[0.5, 0.0], [2.0, 0.5]])
    sw = dev.switched_system_stability_audit(A, B, horizon=10)
    assert abs(sw["rho_A"] - 0.5) < 1e-12 and sw["lambda_max_BA"] > 4.25
    print("PASS: science.dual_evolutionary_verification")

    # P12: Exact bistable thresholds q_c = 3 - 2*sqrt(2) and 1/9
    q2 = ce.bistable_consensus_bifurcation([0.10, 0.14, 0.20], response_law="quadratic")
    q3 = ce.bistable_consensus_bifurcation([0.08, 0.14, 0.20], response_law="cubic")
    assert abs(q2["q_c"] - (3.0 - 2.0 * math.sqrt(2.0))) < 1e-12
    assert abs(q3["q_c"] - (1.0 / 9.0)) < 1e-12
    print("PASS: science.coemergent_evaluation")

    # P13: Dushnik-Miller order dim & List-Pettit dilemma
    dd = hg.check_discursive_dilemma([(True, True, True), (True, False, False), (False, True, False)])
    assert dd["discursive_dilemma_triggered"] and not dd["majority_consistent"] and dd["premise_precedence_consistent"]
    print("PASS: science.humanist_governance")


def test_lean_wave4() -> bool:
    workdir = os.environ.get("NOETARIUM_LEAN_WORKDIR")
    if not workdir or not pathlib.Path(workdir).exists():
        print("SKIP: Wave 4 live Lean check (NOETARIUM_LEAN_WORKDIR unset).")
        return False
    from science import lean

    src = (ROOT / "formal" / "lean" / "Tests" / "AuditAll.lean").read_text(encoding="utf-8")
    r = lean.check_source(src, workdir=workdir)
    assert r["ok"], f"AuditAll failed: {r}"
    audits = r["audits"]
    assert len(audits) >= 503, f"Expected >= 503 audited core theorems, got {len(audits)}"
    assert all(not a["uses_sorry"] and not a["declared_axioms"] and not a["undeclared_axioms"] for a in audits)
    print(f"PASS: Wave 4 Lean 4.36.0 audit ({len(audits)} audited theorems, 0 sorry, 0 custom axioms)")
    return True


if __name__ == "__main__":
    test_wave4_engines()
    lean_ran = test_lean_wave4()
    print("ALL_WAVE4_TESTS_PASSED" if lean_ran else "ALL_WAVE4_PYTHON_TESTS_PASSED_LEAN_SKIPPED")
