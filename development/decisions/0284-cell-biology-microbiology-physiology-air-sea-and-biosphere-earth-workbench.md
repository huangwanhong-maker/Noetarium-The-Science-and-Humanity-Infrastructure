# 0284. Founding `cell-biology`, `microbiology`, `physiology` (on `anatomy::vessels`), and `air-sea`: Completing All Planned Domains in Noetarium

- **Status:** Proposed
- **Date:** 2026-12-25
- **Decided by:** Autonomous project self-evolution session (Noetarium)

## 1. Context

Since ADR 0007 and ADR 0061, four structural keystone domains in the Noetarium DAG remained `status: "planned"` with zero C++ implementation:
1. `domains/cell-biology` (height 1, unlocking the upper Life Sciences tower and directly adjacent to ADR 0279's `genomics::regulation::five_prime_expansion`),
2. `domains/microbiology` (height 2, standing on `genomics`, `evolution`, and `cell-biology`),
3. `domains/physiology` (height 2, explicitly tasked by ADR 0070 with building blood flow and Murray's Law directly atop `anatomy::vessels::Tree`),
4. `domains/air-sea` (height 3, the missing ocean–atmosphere exchange bridge directly beneath `domains/climate`).

## 2. Decision

Found all four remaining planned domains as pure header-only C++20 libraries (zero I/O, `-Wall -Wextra -Wpedantic -Werror` clean), wire them into root `CMakeLists.txt` in exact DAG order, certify their core invariants in Lean 4.36.0, and expose them through a unified multiscale API and interactive scientific workbench:

1. **`domains/cell-biology` (5 modules, `status: "draft"`):**
   - `cell_biology::regulation` (Thomas signed circuit rules, Gardner toggle switch, Elowitz repressilator, exact telegraph bursting + Gillespie SSA, Kauffman Boolean attractors);
   - `cell_biology::signalling` (exact Goldbeter–Koshland ultrasensitivity, Huang–Ferrell 3-tier MAPK cascade amplification, Barkai–Leibler integral feedback perfect adaptation, Milo FFL census);
   - `cell_biology::metabolism` (stoichiometric conservation laws $\ker S^T$, exact two-phase Simplex FBA reproducing 32/17/2 ATP/Glc yields, and live bridge into `genomics::regulation::solve_initiation_2complex` coupling DHODH inhibition and uridine salvage to cotranscriptional 5' expansion rescue);
   - `cell_biology::membranes` (CODATA Nernst & GHK potentials, Boyle–van 't Hoff osmosis, Hodgkin–Huxley 1952 action potential);
   - `cell_biology::cycle` (Tyson–Novák 2001 4-variable CDK1–APC/C mitotic oscillator reproducing exact period $\ln 2/\mu = 138.6\ \mathrm{min}$ and DNA-damage checkpoint arrest, plus Sizer/Adder/Timer homeostasis).
2. **`domains/microbiology` (4 modules, `status: "draft"`):**
   - `microbiology::growth` (Monod chemostat washout & optimal productivity, Scott–Hwa 2010 dual linear proteome allocation laws, Balaban 2004 exact biphasic persistence, Ma–Sandri–Sarkar 1992 exact Luria–Delbrück fluctuation distribution);
   - `microbiology::communities` (Aitchison 1986 Euclidean simplex geometry: closure, perturbation, powering, CLR, orthonormal Helmert ILR, Hill diversity, Bray–Curtis, MacArthur–Marsland cross-feeding syntrophy);
   - `microbiology::phages` (Levin–Stewart–Chao 1977 chemostat bacteria–phage dynamics, MOI-dependent phage $\lambda$ CI–Cro switch built directly on `cell_biology::regulation::simulate_toggle_switch`, CRISPR herd-immunity threshold);
   - `microbiology::infection` (Nowak–May 2000 within-host viral $T$–$I$–$V$ eradication threshold $\epsilon_c = 1 - 1/R_0$, Regoes 2004 Hill pharmacodynamics & Mutant Selection Window `[MSC, MPC]`).
3. **`domains/physiology` (4 modules, `status: "draft"`):**
   - `physiology::circulation` (Pries–Secomb Fåhræus–Lindqvist rheology, exact Kirchhoff-exact Poiseuille–Hagen tree flow solver directly consuming `anatomy::vessels::Tree` & `Rooted`, proving uniform wall shear stress `CV == 0` on Murray $\gamma = 3$ trees, 3-element Windkessel arterial waveform, Moens–Korteweg PWV & Womersley number);
   - `physiology::respiration` (alveolar gas equation, Hill & 4-site Adair–Klotz $\mathrm{Hb}\text{--}\mathrm{O}_2$ binding with Bohr shift, Fick $D\mathrm{O}_2/V\mathrm{O}_2$ budget, Henderson–Hasselbalch pH);
   - `physiology::regulation` (Bergman 1979 glucose–insulin IVGTT minimal model, baroreflex feedback gain, Kleiber–WBE $M^{3/4}$/$M^0$ allometry);
   - `physiology::plants` (Farquhar–von Caemmerer–Berry 1980 $C_3$ leaf photosynthesis with Bernacchi 2001 Arrhenius kinetics, coupled Ball–Berry stomatal conductance, SPAC xylem hydraulics & Weibull PLC).
4. **`domains/air-sea` (2 modules, `status: "draft"`):**
   - `air_sea::fluxes` (COARE 3.5 Monin–Obukhov bulk fluxes with Charnock roughness, Weiss 1974 $\mathrm{CO}_2$ solubility matching Table 1 to $0.016\%$, Wanninkhof 2014 transfer velocity & flux);
   - `air_sea::waves` (exact Newton–Raphson finite-depth dispersion $\omega^2 = gk\tanh kh$ to $< 10^{-15}$, shoaling, JONSWAP / Pierson–Moskowitz spectra with exact $H_s = 0.21 U_{10}^2 / g$, Stokes drift & Langmuir number).
5. **Formal Proofs, Unified API, Plates & Interactive Workbench:**
   - `formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean` — 32 core Lean 4.36.0 theorems (`B01`–`B32`, pure `Init`, 0 Mathlib, 0 `sorry`, 0 warnings).
   - `api/cpp/science/multiscale_life_earth.hpp`, `build/biosphere-earth-lab/multiscale_engine`, `api/python/science/multiscale_life_earth.py`, SymPy exact symbolic parity suite (`api/tests/check_multiscale_life_earth.py`), publication plates (`research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/`), and zero-CDN interactive workbench `applications/biosphere-earth-lab/` (port 9300, visually verified in headless Chrome).

## 3. Verification & Consequences

- **Zero `status: "planned"` domains remain anywhere in `domains/*/module.json`.**
- All 15 newly founded domain CTest suites pass both standalone and via root `CMakeLists.txt` (`CELL_BIOLOGY_CHECKS`, `MICROBIOLOGY_CHECKS`, `PHYSIOLOGY_CHECKS`, `AIR_SEA_CHECKS`).
- Cross-domain DAG integrity is preserved and actively exercised: `cell-biology` $\to$ `genomics::regulation`, `microbiology::phages` $\to$ `cell_biology::regulation`, `physiology::circulation` $\to$ `anatomy::vessels`, and `air-sea::fluxes` $\to$ `climate::coupled` (ADR 0285).
