"""End-to-end verification harness for the Wave-D/Wave-E Companion Monograph
and the integrated 24-module, 210-Lean-theorem, 105-SymPy-check infrastructure.
"""

from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

EXP_DIR = Path(__file__).resolve().parent
REPO_ROOT = EXP_DIR.parents[2]


def run(cmd: list[str], cwd: Path | None = None, env: dict[str, str] | None = None) -> None:
    print(f"$ {' '.join(cmd)}")
    subprocess.run(cmd, cwd=cwd or REPO_ROOT, env=env, check=True)


def main() -> int:
    env = os.environ.copy()
    elan = str(Path.home() / ".elan" / "bin")
    env["PATH"] = f"{elan}:{env.get('PATH', '')}"

    print("=== 1. Verify all 6 pure-Init Lean 4.36.0 proof libraries (210 theorems) ===")
    lean_files = [
        "formal/lean/Noetarium/NonAbelianValueGauge/ValueGaugeAndSheafLaws.lean",
        "formal/lean/Noetarium/UrbanSpinFoamRG/UrbanPhysicsLaws.lean",
        "formal/lean/Noetarium/ExtendedGenerativityMeta/GenerativityMetaLaws.lean",
        "formal/lean/Noetarium/DowkerMultiplexMetabolism/DowkerEntrenchmentLaws.lean",
        "formal/lean/Noetarium/RicciOptimalTransport/CurvatureAndTransportLaws.lean",
        "formal/lean/Noetarium/SpatialMFGBitemporal/SpatialEquilibriumAndJusticeLaws.lean",
    ]
    for lf in lean_files:
        run(["lean", lf], env=env)

    print("=== 2. Run 105-check C++20 <-> SymPy exact symbolic parity suite ===")
    run([sys.executable, "api/tests/check_foundational_econ_urban.py"])

    print("=== 3. Run 12-room Meta-Foundations Workbench E2E verification ===")
    run([sys.executable, "applications/meta-foundations-lab/tests/test_workbench.py"])

    print("=== 4. Regenerate empirical plates & metrics ledger ===")
    run([sys.executable, str(EXP_DIR / "scripts" / "build_plates.py")])

    print("=== 5. Run automated pre-publication audit on companion monograph ===")
    run([sys.executable, ".agents/skills/publishable-paper-checklist/scripts/audit_paper.py", str(EXP_DIR / "paper")])

    print("\nALL COMPANION VERIFICATION GATES PASSED 100%!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
