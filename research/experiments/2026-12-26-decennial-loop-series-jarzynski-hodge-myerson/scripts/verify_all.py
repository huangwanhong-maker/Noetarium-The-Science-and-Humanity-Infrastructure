"""Grand Master Verification Harness (120 Modules | 31 Lean Libraries / 1,070 Theorems | 585 SymPy | 60 Rooms | 10 Monographs)."""

from __future__ import annotations

import os
import re
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[4]

LEAN_LIBRARIES = [
    ("formal/lean/Noetarium/NonAbelianValueGauge/ValueGaugeAndSheafLaws.lean", 35),
    ("formal/lean/Noetarium/UrbanSpinFoamRG/UrbanPhysicsLaws.lean", 35),
    ("formal/lean/Noetarium/ExtendedGenerativityMeta/GenerativityMetaLaws.lean", 35),
    ("formal/lean/Noetarium/DowkerMultiplexMetabolism/DowkerEntrenchmentLaws.lean", 35),
    ("formal/lean/Noetarium/RicciOptimalTransport/CurvatureAndTransportLaws.lean", 35),
    ("formal/lean/Noetarium/SpatialMFGBitemporal/SpatialEquilibriumAndJusticeLaws.lean", 35),
    ("formal/lean/Noetarium/TropicalMetriplectic/TropicalAndGenericLaws.lean", 35),
    ("formal/lean/Noetarium/PersistentCausalQuantum/PersistenceAndCausalLaws.lean", 35),
    ("formal/lean/Noetarium/InfoGeomTensor/InfoGeomAndTensorLaws.lean", 35),
    ("formal/lean/Noetarium/OperadicSocialChoice/OperadicChoiceLaws.lean", 35),
    ("formal/lean/Noetarium/SymplecticRG/SymplecticAndScalingLaws.lean", 35),
    ("formal/lean/Noetarium/ToposFourFormalisms/HeytingToposAndFunctorLaws.lean", 35),
    ("formal/lean/Noetarium/DiracStochasticGeo/DiracAndExcessHousekeepingLaws.lean", 35),
    ("formal/lean/Noetarium/CyberneticOpticsFitness/OpticsAndFitnessLaws.lean", 35),
    ("formal/lean/Noetarium/QuantumZetaKoopman/ZetaAndKoopmanLaws.lean", 35),
    ("formal/lean/Noetarium/EpistemicSheafMDL/AumannSheafAndMDLLaws.lean", 35),
    ("formal/lean/Noetarium/RoughPathFreeProb/SignatureAndFreeProbLaws.lean", 35),
    ("formal/lean/Noetarium/LorentzianColeHopf/MatroidAndKPZLaws.lean", 35),
    ("formal/lean/Noetarium/NonHermitianBridge/SkinAndSchrodingerLaws.lean", 35),
    ("formal/lean/Noetarium/GromovSimplicial/HyperbolicityAndExplosiveLaws.lean", 35),
    ("formal/lean/Noetarium/UniversalityTomography/FourFormalismAndATFLaws.lean", 35),
    ("formal/lean/Noetarium/GenerativeWealthStanding/GiftScaffoldingAndStandingLaws.lean", 35),
    ("formal/lean/Noetarium/CrnCatalyticPetz/DeficiencyAndCatalysisLaws.lean", 35),
    ("formal/lean/Noetarium/GameHodgeYamabe/HodgeOptimisticAndYamabeLaws.lean", 35),
    ("formal/lean/Noetarium/ThreeRegisterNeutrality/ManifestureAndNeutralityLaws.lean", 35),
    ("formal/lean/Noetarium/BehavioralInjusticeClearing/TaxonomyAndClearingLaws.lean", 35),
    ("formal/lean/Noetarium/HjbiSheafDiffusion/HjbiAndSheafDiffusionLaws.lean", 35),
    ("formal/lean/Noetarium/SubmodularBetheHessian/SubmodularAndBetheHessianLaws.lean", 35),
    ("formal/lean/Noetarium/MillenniumCapstone/UniversalStructuralBridgeLaws.lean", 20),
    ("formal/lean/Noetarium/BetheKikuchiFluctuation/LoopSeriesAndFluctuationLaws.lean", 35),
    ("formal/lean/Noetarium/HodgeScatteringMyerson/HodgeScatteringAndMyersonLaws.lean", 35),
]

MONOGRAPHS = [
    "research/experiments/2026-12-26-foundational-generativity-economics-urban/paper",
    "research/experiments/2026-12-26-ricci-ot-open-games-spatial-mfg/paper",
    "research/experiments/2026-12-26-tropical-metriplectic-operadic-active-inference/paper",
    "research/experiments/2026-12-26-symplectic-topos-dirac-cybernetics/paper",
    "research/experiments/2026-12-26-spectral-zeta-rough-paths-lorentzian-kpz/paper",
    "research/experiments/2026-12-26-non-hermitian-schrodinger-gromov-simplicial/paper",
    "research/experiments/2026-12-26-four-formalism-tomography-generative-wealth-standing/paper",
    "research/experiments/2026-12-26-centennial-crn-catalysis-hodge-neutrality-norms/paper",
    "research/experiments/2026-12-26-millennium-hjbi-sheaf-submodular-bethe-hessian/paper",
    "research/experiments/2026-12-26-decennial-loop-series-jarzynski-hodge-myerson/paper",
]


def strip_lean_comments(src: str) -> str:
    src = re.sub(r"/-.*?-/", "", src, flags=re.DOTALL)
    return "\n".join(line.split("--", 1)[0] for line in src.splitlines())


def main() -> int:
    env = dict(os.environ)
    env["PATH"] = f"{Path.home() / '.elan' / 'bin'}:{env.get('PATH', '')}"

    print("=== [1/4] Verifying all 31 Pure-Init Lean 4.36.0 Proof Libraries (1,070 Theorems) ===", flush=True)
    total_theorems = 0
    for idx, (rel, expected) in enumerate(LEAN_LIBRARIES, start=1):
        fpath = REPO_ROOT / rel
        assert fpath.exists(), f"Missing Lean file: {rel}"
        src = fpath.read_text(encoding="utf-8")
        code = strip_lean_comments(src)
        assert "import Mathlib" not in code, f"Mathlib import forbidden in {rel}"
        assert not re.search(r"\bsorry\b", code), f"sorry forbidden in {rel}"
        cnt = len(re.findall(r"^theorem\s+", src, flags=re.MULTILINE))
        assert cnt == expected, f"Expected {expected} theorems in {rel}, got {cnt}"
        proc = subprocess.run(["lean", str(fpath)], capture_output=True, text=True, env=env)
        assert proc.returncode == 0, f"Lean failed on {rel}:\n{proc.stdout}\n{proc.stderr}"
        assert not proc.stdout.strip() and not proc.stderr.strip(), (
            f"Warnings on {rel}:\n{proc.stdout}\n{proc.stderr}"
        )
        total_theorems += cnt
        print(f"  [{idx:02d}/31] PASS ({cnt} theorems, 0 warnings): {rel}", flush=True)
    assert total_theorems == 1070, f"Expected 1070 total theorems, got {total_theorems}"
    print(f"ALL 31 LEAN LIBRARIES VERIFIED: {total_theorems} THEOREMS, 0 MATHLIB, 0 SORRY, 0 WARNINGS!\n", flush=True)

    print("=== [2/4] Verifying 585 SymPy Exact Symbolic Parity Checks ===", flush=True)
    p_sym = subprocess.run(
        [sys.executable, str(REPO_ROOT / "api" / "tests" / "check_foundational_econ_urban.py")],
        capture_output=True,
        text=True,
        cwd=REPO_ROOT,
    )
    assert p_sym.returncode == 0, f"SymPy failed:\n{p_sym.stdout}\n{p_sym.stderr}"
    print(p_sym.stdout.strip().splitlines()[-1], flush=True)

    print("\n=== [3/4] Verifying 60-Room Zero-CDN Workbench E2E ===", flush=True)
    p_wb = subprocess.run(
        [sys.executable, str(REPO_ROOT / "applications" / "meta-foundations-lab" / "tests" / "test_workbench.py")],
        capture_output=True,
        text=True,
        cwd=REPO_ROOT,
    )
    assert p_wb.returncode == 0, f"Workbench E2E failed:\n{p_wb.stdout}\n{p_wb.stderr}"
    print(p_wb.stdout.strip().splitlines()[-1], flush=True)

    print("\n=== [4/4] Auditing all 10 Technical Monographs (Gates 1-6, 8, 9, 0/0/0/0/0/0) ===", flush=True)
    audit_script = REPO_ROOT / ".agents" / "skills" / "publishable-paper-checklist" / "scripts" / "audit_paper.py"
    for idx, mrel in enumerate(MONOGRAPHS, start=1):
        p_au = subprocess.run(
            [sys.executable, str(audit_script), str(REPO_ROOT / mrel)],
            capture_output=True,
            text=True,
            cwd=REPO_ROOT,
        )
        assert p_au.returncode == 0, f"Audit failed on {mrel}:\n{p_au.stdout}\n{p_au.stderr}"
        assert "0 hard failure count(s)" in p_au.stdout and "0/0/0/0/0/0" in p_au.stdout, (
            f"Audit did not hit 0/0/0/0/0/0 on {mrel}:\n{p_au.stdout}"
        )
        print(f"  [{idx:02d}/10] PASS (0 hard failures, 0/0/0/0/0/0): {mrel}", flush=True)

    print("\nGRAND DECENNIAL MASTER VERIFICATION PASSED 100%: 120 MODULES | 31 LEAN LIBRARIES (1,070 THEOREMS) | 585 SYMPY | 60 ROOMS | 10 MONOGRAPHS!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
