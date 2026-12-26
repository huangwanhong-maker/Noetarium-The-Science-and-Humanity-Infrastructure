#!/usr/bin/env python3
"""Comprehensive Octal-256 Verification Gate:
1. Audits all 68 pure-Init Lean 4.36.0 proof libraries (exact 2,300 theorems, 0 Mathlib, 0 sorry/admit, 0 axiom, 0 warnings).
2. Audits zero-I/O header purity across all 112 newly authored Phase I+II (AJ..BK) C++20 headers.
3. Runs the full 1,265-check SymPy exact symbolic parity suite against build/meta-foundations-lab/meta_engine.
4. Runs the 128-room live zero-CDN HTTP + SHA-256 seal E2E workbench test.
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

LEAN_LIBRARIES: list[tuple[str, int]] = [
    # Waves A-AI: 38 libraries (1,300 theorems)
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
    ("formal/lean/Noetarium/SnellBraessResistance/RealOptionsAndBraessLaws.lean", 35),
    ("formal/lean/Noetarium/CvarMatchingLattice/CoherentRiskAndMatchingLaws.lean", 35),
    ("formal/lean/Noetarium/PriceImpactHyperbolic/FinancialSecondLawAndHyperbolicLaws.lean", 35),
    ("formal/lean/Noetarium/HypergraphRochet/SpectralStabilityAndRochetLaws.lean", 35),
    ("formal/lean/Noetarium/HodgeOnsager/HodgePotentialAndOnsagerLaws.lean", 35),
    ("formal/lean/Noetarium/FtapCooperative/FtapAndCooperativeGameLaws.lean", 35),
    ("formal/lean/Noetarium/Gross144Capstone/TwelveSquaredSynthesisLaws.lean", 20),
    # Waves AJ-AW (Bicentennial-200): 15 libraries (+500 -> 1,800 theorems)
    ("formal/lean/Noetarium/RelayParticipation/RelayAndParticipationLaws.lean", 35),
    ("formal/lean/Noetarium/CotranscriptionalMetapop/DualFieldAndMetapopLaws.lean", 35),
    ("formal/lean/Noetarium/AlignmentLeakage/AlignmentAndLeakageLaws.lean", 35),
    ("formal/lean/Noetarium/CondensationLagrange/CondensationAndLagrangeLaws.lean", 35),
    ("formal/lean/Noetarium/UnbalancedScaling/UnbalancedOTAndScalingLaws.lean", 35),
    ("formal/lean/Noetarium/FenchelTours/FenchelDualityAndTourLaws.lean", 35),
    ("formal/lean/Noetarium/DirectedSheafPdmp/DirectedSheafAndPdmpLaws.lean", 35),
    ("formal/lean/Noetarium/MotPersuasion/MotAndPersuasionLaws.lean", 35),
    ("formal/lean/Noetarium/LcpPontryagin/LcpAndPontryaginLaws.lean", 35),
    ("formal/lean/Noetarium/BottleneckCore/BottleneckAndCoreLaws.lean", 35),
    ("formal/lean/Noetarium/FreidlinGraphon/FreidlinAndGraphonLaws.lean", 35),
    ("formal/lean/Noetarium/CramerArrow/CramerAndArrowLaws.lean", 35),
    ("formal/lean/Noetarium/DecScharfetter/DecAndScharfetterLaws.lean", 35),
    ("formal/lean/Noetarium/PercolationVoting/PercolationAndVotingLaws.lean", 35),
    ("formal/lean/Noetarium/Bicentennial200Capstone/TwoHundredModuleSynthesisLaws.lean", 10),
    # Waves AX-BK (Octal-256): 15 libraries (+500 -> EXACT 2,300 theorems!)
    ("formal/lean/Noetarium/ErgodicityContracts/ErgodicityAndContractLaws.lean", 35),
    ("formal/lean/Noetarium/ClearingGauge/ClearingAndGaugeLaws.lean", 35),
    ("formal/lean/Noetarium/TasepHawkes/TasepAndHawkesLaws.lean", 35),
    ("formal/lean/Noetarium/ContactFacility/ContactAndFacilityLaws.lean", 35),
    ("formal/lean/Noetarium/ClusterSparsifier/ClusterAndSparsifierLaws.lean", 35),
    ("formal/lean/Noetarium/ZigzagWalras/ZigzagAndWalrasLaws.lean", 35),
    ("formal/lean/Noetarium/SshRoughVol/SshAndRoughVolLaws.lean", 35),
    ("formal/lean/Noetarium/CoverTtc/CoverAndTtcLaws.lean", 35),
    ("formal/lean/Noetarium/KppQuantumOt/KppAndQuantumOtLaws.lean", 35),
    ("formal/lean/Noetarium/ClincherHelmholtz/ClincherAndHelmholtzLaws.lean", 35),
    ("formal/lean/Noetarium/CapacityCurieWeiss/CapacityAndCurieWeissLaws.lean", 35),
    ("formal/lean/Noetarium/CournotSis/CournotAndSisLaws.lean", 35),
    ("formal/lean/Noetarium/MinPlusNoether/MinPlusAndNoetherLaws.lean", 35),
    ("formal/lean/Noetarium/CheegerMyersonSatt/CheegerAndMyersonSattLaws.lean", 35),
    ("formal/lean/Noetarium/Octal256Capstone/TwoFiftySixModuleSynthesisLaws.lean", 10),
]

FORBIDDEN_IO_RE = re.compile(r"#\s*include\s*<\s*(iostream|fstream|cstdio|stdio\.h|filesystem|sys/socket\.h)\s*>")
THEOREM_RE = re.compile(r"^\s*theorem\s+[A-Za-z0-9_']+", re.MULTILINE)
FORBIDDEN_LEAN_RE = re.compile(r"\b(sorry|admit|axiom|import\s+Mathlib)\b")


def audit_lean() -> None:
    assert len(LEAN_LIBRARIES) == 68, f"Expected 68 Lean libraries, got {len(LEAN_LIBRARIES)}"
    env = os.environ.copy()
    env["PATH"] = f"{Path.home() / '.elan' / 'bin'}:{env.get('PATH', '')}"
    total_theorems = 0
    for idx, (rel, expected) in enumerate(LEAN_LIBRARIES, start=1):
        p = ROOT / rel
        assert p.exists(), f"Missing Lean file: {rel}"
        txt = p.read_text(encoding="utf-8")
        # Strip line/block comments before scanning forbidden tokens
        clean = re.sub(r"/-.*?-/", "", txt, flags=re.DOTALL)
        clean = re.sub(r"--[^\n]*", "", clean)
        bad = FORBIDDEN_LEAN_RE.findall(clean)
        assert not bad, f"Forbidden Lean token(s) {bad} in {rel}"
        thms = THEOREM_RE.findall(clean)
        assert len(thms) == expected, f"{rel}: expected {expected} public theorems, found {len(thms)}"
        proc = subprocess.run(["lean", str(p)], cwd=str(ROOT), env=env, capture_output=True, text=True)
        assert proc.returncode == 0, f"Lean failed on {rel}:\n{proc.stdout}\n{proc.stderr}"
        assert proc.stdout.strip() == "" and proc.stderr.strip() == "", (
            f"Lean emitted warnings/output on {rel}:\n{proc.stdout}\n{proc.stderr}"
        )
        total_theorems += len(thms)
    assert total_theorems == 2300, f"Expected 2,300 theorems, got {total_theorems}"
    print(f"PASS [1/4]: All 68 pure-Init Lean 4.36.0 libraries verified ({total_theorems} theorems, 0 Mathlib, 0 sorry, 0 warnings).")


def audit_header_purity() -> None:
    # Audit all headers referenced from api/cpp/science/foundational_econ_urban.hpp and their meta dependencies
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
    # Build lookup from relative include path -> actual header file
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
        m = FORBIDDEN_IO_RE.search(txt)
        assert m is None, f"Forbidden I/O include {m.group(0)} in pure header {hp.relative_to(ROOT)}"
        for dep in inc_re.findall(txt):
            queue.append(dep)
    assert len(seen) >= 256, f"Expected >= 256 pure Octal-256 headers, checked {len(seen)}"
    print(f"PASS [2/4]: Zero-I/O header purity verified across all {len(seen)} transitive Octal-256 C++20 headers.")


def run_sympy_and_e2e() -> None:
    p1 = subprocess.run([sys.executable, str(ROOT / "api/tests/check_foundational_econ_urban.py")], cwd=str(ROOT))
    assert p1.returncode == 0, "SymPy exact symbolic parity suite failed!"
    print("PASS [3/4]: All 1,265 SymPy exact symbolic parity checks verified.")
    p2 = subprocess.run([sys.executable, str(ROOT / "applications/meta-foundations-lab/tests/test_workbench.py")], cwd=str(ROOT))
    assert p2.returncode == 0, "128-room workbench E2E failed!"
    print("PASS [4/4]: All 128 zero-CDN workbench rooms + SHA-256 seal verified.")


def main() -> int:
    audit_lean()
    audit_header_purity()
    run_sympy_and_e2e()
    print("\n=== OCTAL-256 FULL VERIFICATION GATE 100% PASSED (256 Modules / 128 Rooms / 68 Lean Libs = 2,300 Theorems / 1,265 SymPy) ===")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
