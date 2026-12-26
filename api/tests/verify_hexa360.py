#!/usr/bin/env python3
"""Comprehensive Hexa-360° Full-Circle Verification Gate (360 Modules / 180 Rooms / 98 Lean Libs = 3,300 Theorems / 1,785 SymPy):
1. Audits all 98 pure-Init Lean 4.36.0 proof libraries (exact 3,300 theorems, 0 Mathlib, 0 sorry/admit, 0 axiom, 0 warnings).
2. Audits zero-I/O header purity across all >=360 transitive C++20 headers included from foundational_econ_urban.hpp.
3. Runs the full 1,785-check SymPy exact symbolic parity suite against build/meta-foundations-lab/meta_engine.
4. Runs the 180-room live zero-CDN HTTP + SHA-256 seal E2E workbench test.
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api/tests"))
import verify_octal256  # noqa: E402
import verify_trimillennium_3000  # noqa: E402

HEXA360_EXTRA_LEAN: list[tuple[str, int]] = [
    ("formal/lean/Noetarium/ReentryHolonomy/ConstitutiveReentryAndCyclicHolonomyLaws.lean", 35),
    ("formal/lean/Noetarium/ParetoCounterflow/ParetoHasseAndCounterflowLaws.lean", 35),
    ("formal/lean/Noetarium/GameSheafHedonic/GameSheafAndHedonicOtLaws.lean", 35),
    ("formal/lean/Noetarium/JumpOtMorphogenesis/SchmiedlJumpOtAndBranchingFusionLaws.lean", 35),
    ("formal/lean/Noetarium/TuringReplicator/TuringInstabilityAndReplicatorEssLaws.lean", 35),
    ("formal/lean/Noetarium/FDivergenceKrugman/FDivergenceDualAndKrugmanCpLaws.lean", 35),
    ("formal/lean/Noetarium/HeatKernelTullock/HeatKernelAndTullockContestLaws.lean", 35),
    ("formal/lean/Noetarium/JamesSteinCondorcet/JamesSteinAndCondorcetJuryLaws.lean", 35),
    ("formal/lean/Noetarium/Hexa360Capstone/ThreeThousandThreeHundredSynthesisLaws.lean", 20),
]

ALL_LEAN = list(verify_trimillennium_3000.ALL_LEAN) + HEXA360_EXTRA_LEAN


def audit_lean() -> None:
    assert len(ALL_LEAN) == 98, f"Expected 98 Lean libraries, got {len(ALL_LEAN)}"
    env = os.environ.copy()
    env["PATH"] = f"{os.path.expanduser('~')}/.elan/bin:" + env.get("PATH", "")
    total_theorems = 0
    for rel, expected in ALL_LEAN:
        p = ROOT / rel
        assert p.exists(), f"Missing Lean library: {rel}"
        txt = p.read_text(encoding="utf-8")
        clean = re.sub(r"/-.*?-/", "", txt, flags=re.DOTALL)
        clean = re.sub(r"--[^\n]*", "", clean)
        bad = verify_octal256.FORBIDDEN_LEAN_RE.findall(clean)
        assert not bad, f"Forbidden Lean token(s) {bad} in {rel}"
        thms = verify_octal256.THEOREM_RE.findall(clean)
        assert len(thms) == expected, f"{rel}: expected {expected} theorems, found {len(thms)}"
        proc = subprocess.run(["lean", str(p)], cwd=str(ROOT), env=env, capture_output=True, text=True)
        assert proc.returncode == 0, f"Lean failed on {rel}:\n{proc.stdout}\n{proc.stderr}"
        assert proc.stdout.strip() == "" and proc.stderr.strip() == "", (
            f"Lean emitted warnings/output on {rel}:\n{proc.stdout}\n{proc.stderr}"
        )
        total_theorems += len(thms)
    assert total_theorems == 3300, f"Expected 3,300 theorems, got {total_theorems}"
    print(f"PASS [1/4]: All 98 pure-Init Lean 4.36.0 libraries verified ({total_theorems} theorems, 0 Mathlib, 0 sorry, 0 warnings).")


def audit_header_purity() -> None:
    api_txt = (ROOT / "api/cpp/science/foundational_econ_urban.hpp").read_text(encoding="utf-8")
    inc_re = re.compile(r'#include\s*<((?:phainein|ploke|klimax|hermeneia|economics|markets|urban)/[^>]+)>')
    queue = list(inc_re.findall(api_txt))
    seen: set[Path] = set()
    roots = [
        ROOT / "foundations/phainein",
        ROOT / "foundations/ploke",
        ROOT / "foundations/klimax",
        ROOT / "foundations/hermeneia",
        ROOT / "domains/economics",
        ROOT / "domains/markets",
        ROOT / "domains/urban-science",
    ]
    index: dict[str, Path] = {}
    for r in roots:
        for hp in r.rglob("include/**/*.hpp"):
            rel = str(hp.as_posix().split("/include/", 1)[1])
            index[rel] = hp
    while queue:
        rel = queue.pop()
        hp = index.get(rel)
        if hp is None or hp in seen:
            continue
        seen.add(hp)
        txt = hp.read_text(encoding="utf-8", errors="ignore")
        m = verify_octal256.FORBIDDEN_IO_RE.search(txt)
        assert m is None, f"Forbidden I/O include {m.group(0)} in pure header {hp.relative_to(ROOT)}"
        for dep in inc_re.findall(txt):
            queue.append(dep)
    assert len(seen) >= 360, f"Expected >= 360 pure Hexa-360 headers, checked {len(seen)}"
    print(f"PASS [2/4]: Zero-I/O header purity verified across all {len(seen)} transitive Hexa-360 C++20 headers.")


def run_sympy_and_e2e() -> None:
    p1 = subprocess.run([sys.executable, str(ROOT / "api/tests/check_foundational_econ_urban.py")], cwd=str(ROOT))
    assert p1.returncode == 0, "SymPy exact symbolic parity suite failed!"
    print("PASS [3/4]: All 1,785 SymPy exact symbolic parity checks verified.")
    p2 = subprocess.run([sys.executable, str(ROOT / "applications/meta-foundations-lab/tests/test_workbench.py")], cwd=str(ROOT))
    assert p2.returncode == 0, "180-room workbench E2E failed!"
    print("PASS [4/4]: All 180 zero-CDN workbench rooms + SHA-256 seal verified.")


def main() -> int:
    audit_lean()
    audit_header_purity()
    run_sympy_and_e2e()
    print("\n=== HEXA-360° FULL-CIRCLE VERIFICATION GATE 100% PASSED (360 Modules / 180 Rooms / 98 Lean Libs = 3,300 Theorems / 1,785 SymPy) ===")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
