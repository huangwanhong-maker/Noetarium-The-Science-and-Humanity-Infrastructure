"""Automated unit tests for Wave 5 Open Formalisms infrastructure (ADRs 0239-0243)."""

from __future__ import annotations

import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import dying_proof_detection as dpd
from science import fixation_escape as fe
from science import legal_interpretation_fibers as lif
from science import process_mining as pm
from science import search_open_language as sol


def test_wave5_engines() -> None:
    # P14: exact single-coin sample size N = 6,545 for 299 audits @ 5%, 95% conf
    n_req = dpd.single_coin_audit_sample_size(target_audits=299, p_audit=0.05, conf=0.95)
    assert n_req["n_stops_required"] == 6545
    print("PASS: science.dying_proof_detection")

    # P15: Prop 26 win vs bloat reversal
    g_win = pm.prop26_compression_gain(V=20, m=20, n_before=10, n_after=8)
    g_lose = pm.prop26_compression_gain(V=20, m=80, n_before=10, n_after=8)
    assert g_win["net_log_ratio"] < 0 and g_lose["net_log_ratio"] > 0
    print("PASS: science.process_mining")

    # P16: Escape-vs-Solve Markov 99.9% exit vs ~2% solve
    mk = fe.escape_vs_solve_markov(e_exit=0.5, s_solve=0.0025, horizon=10)
    assert mk["final_exit_prob"] > 0.999 and mk["final_solve_prob"] < 0.025
    print("PASS: science.fixation_escape")

    # P17: Exact depth-vs-branching reversal 2047 < 69905
    assert sol.tree_search_volume(2, 10) == 2047 and sol.tree_search_volume(16, 4) == 69905
    print("PASS: science.search_open_language")

    # P18: Relative sheaf obstruction on pinned tree A-B-C
    obs = lif.check_relative_h1_obstruction(
        edges=[("A", "B", 0.0), ("B", "C", 0.0)],
        pinned_nodes={"A": 0.0, "C": 1.0},
    )
    assert obs["has_relative_obstruction"] and not obs["has_unpinned_obstruction"]
    print("PASS: science.legal_interpretation_fibers")


def test_lean_wave5() -> bool:
    workdir = os.environ.get("NOETARIUM_LEAN_WORKDIR")
    if not workdir or not pathlib.Path(workdir).exists():
        print("SKIP: Wave 5 live Lean check (NOETARIUM_LEAN_WORKDIR unset).")
        return False
    from science import lean

    src = (ROOT / "formal" / "lean" / "Tests" / "AuditAll.lean").read_text(encoding="utf-8")
    r = lean.check_source(src, workdir=workdir)
    assert r["ok"], f"AuditAll failed: {r}"
    audits = r["audits"]
    assert len(audits) >= 630, f"Expected >= 630 audited core theorems, got {len(audits)}"
    assert all(not a["uses_sorry"] and not a["declared_axioms"] and not a["undeclared_axioms"] for a in audits)
    print(f"PASS: Wave 5 Lean 4.36.0 audit ({len(audits)} audited theorems, 0 sorry, 0 custom axioms)")
    return True


if __name__ == "__main__":
    test_wave5_engines()
    lean_ran = test_lean_wave5()
    print("ALL_WAVE5_TESTS_PASSED" if lean_ran else "ALL_WAVE5_PYTHON_TESTS_PASSED_LEAN_SKIPPED")
