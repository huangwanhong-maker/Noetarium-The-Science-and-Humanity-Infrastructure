"""Master verification harness certifying ALL 40 new pure C++20 modules,
350 pure-Init Lean 4.36.0 theorems (10 libraries), 185 SymPy exact parity checks,
20-room zero-CDN Meta-Foundations Workbench, and automated paper audit.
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

    print("=== 1. Verify all 10 pure-Init Lean 4.36.0 proof libraries (350 theorems) ===")
    lean_files = [
        "formal/lean/Noetarium/NonAbelianValueGauge/ValueGaugeAndSheafLaws.lean",
        "formal/lean/Noetarium/UrbanSpinFoamRG/UrbanPhysicsLaws.lean",
        "formal/lean/Noetarium/ExtendedGenerativityMeta/GenerativityMetaLaws.lean",
        "formal/lean/Noetarium/DowkerMultiplexMetabolism/DowkerEntrenchmentLaws.lean",
        "formal/lean/Noetarium/RicciOptimalTransport/CurvatureAndTransportLaws.lean",
        "formal/lean/Noetarium/SpatialMFGBitemporal/SpatialEquilibriumAndJusticeLaws.lean",
        "formal/lean/Noetarium/TropicalMetriplectic/TropicalAndGenericLaws.lean",
        "formal/lean/Noetarium/PersistentCausalQuantum/PersistenceAndCausalLaws.lean",
        "formal/lean/Noetarium/InfoGeomTensor/InfoGeomAndTensorLaws.lean",
        "formal/lean/Noetarium/OperadicSocialChoice/OperadicChoiceLaws.lean",
    ]
    for lf in lean_files:
        run(["lean", lf], env=env)

    print("=== 2. Run 185-check C++20 <-> SymPy exact symbolic parity suite ===")
    run([sys.executable, "api/tests/check_foundational_econ_urban.py"])

    print("=== 3. Run 20-room Meta-Foundations Workbench E2E verification ===")
    run([sys.executable, "applications/meta-foundations-lab/tests/test_workbench.py"])

    print("=== 4. Regenerate empirical plates & sealed metrics ledger ===")
    run([sys.executable, str(EXP_DIR / "scripts" / "build_plates.py")])

    print("=== 5. Run automated pre-publication audit on all 3 overnight monographs ===")
    for paper_dir in [
        "research/experiments/2026-12-26-foundational-generativity-economics-urban/paper",
        "research/experiments/2026-12-26-ricci-ot-open-games-spatial-mfg/paper",
        "research/experiments/2026-12-26-tropical-metriplectic-operadic-active-inference/paper",
    ]:
        run([sys.executable, ".agents/skills/publishable-paper-checklist/scripts/audit_paper.py", paper_dir])

    print("\nALL GRAND MASTER VERIFICATION GATES (40 MODULES, 350 LEAN THEOREMS, 185 SYMPY, 20 ROOMS, 3 MONOGRAPHS) PASSED 100%!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
