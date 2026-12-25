"""One-command master verification suite for the 2026-12-25 Noetarium self-evolution corpus.

Verifies independently:
  1. 56-domain Noetarium DAG acyclicity, zero remaining `status: "planned"` domains, and zero I/O
     headers across all 60 newly added pure header-only C++20 modules across 25 domains.
  2. All 12 pure-Init Lean 4.36.0 proof libraries (280 theorems, 0 Mathlib, 0 sorry, 0 warnings).
  3. All 100 independent SymPy exact symbolic parity checks (aesthesis 7 + multiscale 68 + wave8 10 + wave9 10 + wave10 5).
  4. Both zero-CDN interactive web workbenches (Aesthesis 6 rooms port 9290 + Multiscale Workbench 10 rooms port 9300).
  5. Automated pre-flight publication audit (`audit_paper.py`) on `paper/` (0/0/0/0/0/0).
"""

from __future__ import annotations

import glob
import json
import os
import re
import subprocess
import sys
from pathlib import Path

EXP_DIR = Path(__file__).resolve().parent
REPO_ROOT = EXP_DIR.parents[2]

NEW_HEADERS = [
    "domains/musicology/rhythm/include/musicology/rhythm/rhythm.hpp",
    "domains/musicology/harmony/include/musicology/harmony/harmony.hpp",
    "domains/musicology/counterpoint/include/musicology/counterpoint/counterpoint.hpp",
    "domains/philosophy/values/include/philosophy/values/vaf.hpp",
    "domains/philosophy/aesthetics/include/philosophy/aesthetics/judgment.hpp",
    "domains/cell-biology/regulation/include/cell_biology/regulation/regulation.hpp",
    "domains/cell-biology/signalling/include/cell_biology/signalling/signalling.hpp",
    "domains/cell-biology/metabolism/include/cell_biology/metabolism/metabolism.hpp",
    "domains/cell-biology/membranes/include/cell_biology/membranes/membranes.hpp",
    "domains/cell-biology/cycle/include/cell_biology/cycle/cycle.hpp",
    "domains/cell-biology/mechanics/include/cell_biology/mechanics/mechanics.hpp",
    "domains/microbiology/growth/include/microbiology/growth/growth.hpp",
    "domains/microbiology/communities/include/microbiology/communities/communities.hpp",
    "domains/microbiology/phages/include/microbiology/phages/phages.hpp",
    "domains/microbiology/infection/include/microbiology/infection/infection.hpp",
    "domains/physiology/circulation/include/physiology/circulation/circulation.hpp",
    "domains/physiology/respiration/include/physiology/respiration/respiration.hpp",
    "domains/physiology/regulation/include/physiology/regulation/regulation.hpp",
    "domains/physiology/plants/include/physiology/plants/plants.hpp",
    "domains/air-sea/fluxes/include/air_sea/fluxes/fluxes.hpp",
    "domains/air-sea/waves/include/air_sea/waves/waves.hpp",
    "domains/meteorology/moist/include/meteorology/moist/moist.hpp",
    "domains/meteorology/boundary_layer/include/meteorology/boundary_layer/boundary_layer.hpp",
    "domains/meteorology/radiation_budget/include/meteorology/radiation_budget/radiation_budget.hpp",
    "domains/climate/coupled/include/climate/coupled/coupled.hpp",
    "domains/climate/variability/include/climate/variability/variability.hpp",
    "domains/climate/orbital_forcing/include/climate/orbital_forcing/orbital_forcing.hpp",
    "domains/developmental-biology/patterning/include/developmental_biology/patterning/patterning.hpp",
    "domains/developmental-biology/clocks/include/developmental_biology/clocks/clocks.hpp",
    "domains/developmental-biology/fate/include/developmental_biology/fate/fate.hpp",
    "domains/oceanography/seawater/include/oceanography/seawater/seawater.hpp",
    "domains/oceanography/biogeochemistry/include/oceanography/biogeochemistry/biogeochemistry.hpp",
    "domains/geophysics/gravity/include/geophysics/gravity/gravity.hpp",
    "domains/ecology/fisheries/include/ecology/fisheries/fisheries.hpp",
    "domains/ecology/behaviour/include/ecology/behaviour/behaviour.hpp",
    "domains/demography/mortality/include/demography/mortality/mortality.hpp",
    "domains/demography/decomposition/include/demography/decomposition/decomposition.hpp",
    "domains/demography/migration/include/demography/migration/migration.hpp",
    "domains/planetary-science/interiors/include/planetary_science/interiors/interiors.hpp",
    "domains/planetary-science/atmospheres/include/planetary_science/atmospheres/atmospheres.hpp",
    "domains/industrial-ecology/energy/include/industrial_ecology/energy/energy.hpp",
    "domains/industrial-ecology/circularity/include/industrial_ecology/circularity/circularity.hpp",
    "domains/disaster-risk/warning/include/disaster_risk/warning/warning.hpp",
    "domains/civil-engineering/structures/include/civil_engineering/structures/structures.hpp",
    "domains/navigation/charts/include/navigation/charts/charts.hpp",
    "domains/metrology/astronomical_constants/include/metrology/astronomical_constants/astronomical_constants.hpp",
    "domains/geodesy/rotation/include/geodesy/rotation/rotation.hpp",
    "domains/oceanography/seafloor/include/oceanography/seafloor/seafloor.hpp",
    "domains/anatomy/histology/include/anatomy/histology/histology.hpp",
    "domains/philosophy/logic/include/philosophy/logic/logic.hpp",
    "domains/economics/prices/include/economics/prices/prices.hpp",
    "domains/geodesy/reference_systems/include/geodesy/reference_systems/reference_systems.hpp",
    "domains/climate/cryosphere/include/climate/cryosphere/cryosphere.hpp",
    "domains/meteorology/chemistry/include/meteorology/chemistry/chemistry.hpp",
    "domains/musicology/form/include/musicology/form/form.hpp",
    "domains/demography/households/include/demography/households/households.hpp",
    "domains/microbiology/genomes/include/microbiology/genomes/genomes.hpp",
    "domains/molecular-science/biopolymers/include/molecular_science/biopolymers/biopolymers.hpp",
    "domains/markets/competition/include/markets/competition/competition.hpp",
    "domains/linguistics/phonetics/include/linguistics/phonetics/phonetics.hpp",
]

LEAN_FILES = [
    "formal/lean/Noetarium/Musicology/HarmonyCounterpoint.lean",
    "formal/lean/Noetarium/Philosophy/AestheticJudgment.lean",
    "formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean",
    "formal/lean/Noetarium/Planetary/ClimateAndAtmosphereLaws.lean",
    "formal/lean/Noetarium/Emergence/PatternIsostasyAndEcologyLaws.lean",
    "formal/lean/Noetarium/Worlds/DemographyAndPlanetaryLaws.lean",
    "formal/lean/Noetarium/Mechanics/MotorsExergyTrussAndWarningLaws.lean",
    "formal/lean/Noetarium/Precision/RadiationEllipsoidAndCircularityLaws.lean",
    "formal/lean/Noetarium/GeodesyHistologyLogic/RotationSeafloorKroghAndLogicLaws.lean",
    "formal/lean/Noetarium/CryoChemRefEcon/PricesItrfCryoChemLaws.lean",
    "formal/lean/Noetarium/FormHouseholdsGenomesBiopolymers/FormHouseholdsGenomesBiopolymersLaws.lean",
    "formal/lean/Noetarium/CompetitionPhonetics/CompetitionAndPhoneticsLaws.lean",
]


def run_step(cmd: list[str], env: dict[str, str] | None = None) -> str:
    proc = subprocess.run(cmd, cwd=REPO_ROOT, env=env, text=True, capture_output=True, check=False)
    if proc.returncode != 0:
        raise RuntimeError(f"Command failed ({proc.returncode}): {' '.join(cmd)}\n{proc.stdout}\n{proc.stderr}")
    return proc.stdout


def main() -> int:
    # 1. DAG & zero-I/O purity audit
    planned = []
    deps: dict[str, list[str]] = {}
    for p in sorted(glob.glob(str(REPO_ROOT / "domains/*/module.json"))):
        d = json.loads(Path(p).read_text())
        dom = Path(p).parent.name
        if d.get("status") == "planned":
            planned.append(dom)
        deps[dom] = d.get("depends", [])
    assert not planned, f"Remaining planned domains: {planned}"

    vis: dict[str, int] = {}
    def dfs(u: str) -> bool:
        vis[u] = 1
        for v in deps.get(u, []):
            if vis.get(v) == 1 or (vis.get(v, 0) == 0 and dfs(v)):
                return True
        vis[u] = 2
        return False
    assert not any(dfs(u) for u in deps if vis.get(u, 0) == 0), "Cycle detected in domain DAG"

    io_pat = re.compile(r"#\s*include\s*<(iostream|fstream|cstdio|stdio\.h|filesystem|sys/|netinet|socket)")
    domains_touched = set()
    for rel in NEW_HEADERS:
        fp = REPO_ROOT / rel
        assert fp.exists(), f"Missing header: {rel}"
        assert not io_pat.search(fp.read_text()), f"I/O violation in {rel}"
        domains_touched.add(rel.split("/")[1])
    print(f"[PASS] DAG & Purity: {len(deps)} total domains, 0 planned, acyclic, {len(NEW_HEADERS)} pure headers across {len(domains_touched)} domains")

    # 2. Lean 4.36.0 verification across all 9 pure-Init libraries (220 theorems)
    env = os.environ.copy()
    elan_bin = Path.home() / ".elan" / "bin"
    if elan_bin.exists():
        env["PATH"] = f"{elan_bin}:{env.get('PATH', '')}"
    total_thms = 0
    for lf in LEAN_FILES:
        out = run_step(["lean", lf], env=env)
        assert not out.strip(), f"Lean emitted warnings/output on {lf}:\n{out}"
        n = sum(1 for ln in (REPO_ROOT / lf).read_text().splitlines() if ln.startswith("theorem "))
        total_thms += n
    assert total_thms == 280, f"Expected 280 Lean theorems, got {total_thms}"
    print(f"[PASS] Lean 4.36.0: {total_thms} pure-Init theorems across {len(LEAN_FILES)} libraries (0 errors, 0 warnings, 0 sorry)")

    # 3. SymPy exact symbolic parity checks (100 checks)
    run_step([sys.executable, "api/tests/check_aesthesis.py"])
    run_step([sys.executable, "api/tests/check_multiscale_life_earth.py"])
    run_step([sys.executable, "api/tests/check_wave8_symbolic.py"])
    run_step([sys.executable, "api/tests/check_wave9_symbolic.py"])
    run_step([sys.executable, "api/tests/check_wave10_symbolic.py"])
    print("[PASS] SymPy Exact Symbolic Parity: aesthesis (7) + multiscale (68) + wave8 (10) + wave9 (10) + wave10 (5) = 100 checks")

    # 4. Both interactive web workbench servers (6 + 10 = 16 rooms)
    run_step([sys.executable, "applications/aesthesis/tests/check_server.py"])
    run_step([sys.executable, "applications/biosphere-earth-lab/tests/check_server.py"])
    print("[PASS] Web Workbenches: Aesthesis Atelier (6 rooms, port 9290) + Multiscale Workbench (10 rooms, port 9300)")

    # 5. Publishable paper pre-flight audit
    audit_out = run_step([
        sys.executable,
        ".agents/skills/publishable-paper-checklist/scripts/audit_paper.py",
        str(EXP_DIR / "paper"),
    ])
    assert "0 hard failure count(s)" in audit_out and "0/0/0/0/0/0" in audit_out
    print("[PASS] Synthesis Paper Pre-Flight Audit: 0 hard failures, 0/0/0/0/0/0 TeX log")

    print("\nALL_NOETARIUM_SELF_EVOLUTION_CHECKS_PASSED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
