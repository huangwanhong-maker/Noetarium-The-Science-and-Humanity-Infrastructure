# Editorial Source Record

Prepared for *Noetarium Traces Living Cells, Resistant Bacteria and Vascular Branching*, 26 December 2026, Asia/Tokyo.

## Scope

Founding of `cell-biology`, `microbiology` and `physiology` (coupled to `anatomy::vessels` and `genomics::regulation`), together with supporting histology and biopolymer modules. The reviewed snapshot is [main at 19a4ade1cb](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/19a4ade1cba2bbd7854a1241d06b6c237ee086c0), following [41176e7d6f](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/41176e7d6f15446d5ab8bc279e24071d1937c124). Full experiment outputs are recorded in [`experiment_summary.json`](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/experiment_summary.json).

## Calculations and checks

### Cellular systems (`domains/cell-biology`)

In `experiment_summary.json`, the Huang–Ferrell three-tier MAPK cascade yields effective Hill coefficients of 2.295, 8.974 and 27.770 across tiers 1 to 3. The Tyson–Novák mitotic cycle recovers a steady period of 138.65 minutes. Aerobic flux-balance analysis yields exactly 32 ATP per glucose molecule. Restricting DHODH activity reduces cellular UTP to 0.06 mM, producing a cotranscriptional escape probability of 0.5201 in the bridge to `domains/genomics/regulation/include/genomics/regulation/five_prime_expansion.hpp`. All values come from deterministic mechanistic simulations.

### Microbiology (`domains/microbiology`)

The Monod chemostat achieves maximum productivity at dilution rate 0.8438 h⁻¹ (matching the exact SymPy analytical optimum to `0.00e+00`). The Scott–Hwa proteome model gives growth rate 0.8712 h⁻¹. The exact Ma–Sandri–Sarkar Luria–Delbrück distribution gives a Fano factor (variance-to-mean ratio) of 7.422. Under the Regoes Hill pharmacodynamic parameters, the Mutant Selection Window spans 0.2135 to 8.0 µg/mL.

### Physiology (`domains/physiology`)

Coupling Poiseuille conductance onto `anatomy::vessels::Tree` with Murray bifurcation exponent 3.000 yields a fitted Murray exponent of 3.00000002, Kirchhoff junction flow residual of `4.34e-19`, and wall shear stress coefficient of variation `0.00e+00`. The three-element Windkessel model yields systolic pressure 122.11 mmHg, diastolic pressure 74.35 mmHg and mean arterial pressure 95.46 mmHg. Kleiber scaling yields 1.496 × 10⁹ lifetime heartbeats identically across body masses (mouse vs whale relative error `1.11e-16`).

## Verification

All C++20 domain tests compile cleanly under `-std=c++20 -Wall -Wextra -Wpedantic -Werror` and pass under root CTest (60/60 new domain tests passing in 0.30 s). Core biophysics invariants are proved in `formal/lean/Noetarium/Biophysics/LivingAndPlanetaryLaws.lean` (32 pure-`Init` Lean 4.36.0 theorems, zero warnings, zero `sorry`). Symbolic parity against SymPy is checked in `api/tests/check_multiscale_life_earth.py` and the master script `research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/verify_all.py`.

## Illustrations

| Plate | Archive copy relative to docs/news | Public original |
| --- | --- | --- |
| Fig 1 | `assets/2026-12-26-cell-biology-and-5prime-bridge.png` | [fig1_cell_biology_and_5prime_bridge.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig1_cell_biology_and_5prime_bridge.png) |
| Fig 2 | `assets/2026-12-26-microbiology-laws-and-msw.png` | [fig2_microbiology_laws_and_msw.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig2_microbiology_laws_and_msw.png) |
| Fig 3 | `assets/2026-12-26-physiology-vascular-murray-and-windkessel.png` | [fig3_physiology_vascular_murray_and_windkessel.png](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig3_physiology_vascular_murray_and_windkessel.png) |

All three public PNGs returned HTTP 200 (`image/png`) on 26 December 2026 and match the archived copies byte for byte. The offline edition at `assets/2026-12-26-noetarium-traces-living-cells-resistant-bacteria-and-vascular-branching.html` embeds the same images.

## Relevant commit

| Commit | Change |
| --- | --- |
| [19a4ade1cb](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/commit/19a4ade1cba2bbd7854a1241d06b6c237ee086c0) | Expand Noetarium across 25 domains: 60 pure C++20 modules, 280 Lean 4.36.0 theorems, 100 SymPy checks, 2 zero-CDN workbenches & 16-page Gate-7 synthesis paper (ADRs 0283–0293) |
