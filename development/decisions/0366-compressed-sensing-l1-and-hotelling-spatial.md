# ADR 0366: Wave BS — Compressed Sensing $\ell_1$ Basis Pursuit & d'Aspremont–Gabszewicz–Thisse Hotelling Linear City

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase III — Dodeca-144 / 288-Module Expansion (`Ops 143–144`, Modules `285–288`)

## Context

Recovering sparse urban anomalies from underdetermined sensor arrays ($m < n$) exposes a structural separation between naive minimum-$\ell_2$ pseudoinverses—which spread false-alarm energy across non-active locations—and $\ell_1$ Basis Pursuit, which guarantees exact zero-error localization whenever the sensing frame satisfies the Nullspace Property and nears the Welch mutual-coherence bound. In spatial competition, d'Aspremont–Gabszewicz–Thisse (1979) resolved Hotelling's linear-city paradox by proving that quadratic transport costs make inward location derivatives strictly negative everywhere, forcing maximal differentiation at the endpoints with an exact $4.0\times$ excess consumer transport cost relative to the social planner optimum at $(1/4, 3/4)$.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules across meta-foundations and domains (completing the **Dodeca-144 / 288-Module** milestone):

1. `phainein::compressed_sensing_rip_l1` (`foundations/phainein/compressed_sensing_rip_l1/include/phainein/compressed_sensing_rip_l1.hpp`) — Parametric $2 \times 3$ Mercedes-Benz Equiangular Tight Frame compressed-sensing engine certifying Welch coherence tightness ($\mu = 1/2$), Parseval frame identity $AA^T = \frac{3}{2}I_2$, exact Nullspace Property, zero-error $\ell_1$ Basis Pursuit vertex selection, and analytical $\ell_2$ leakage error.
2. `urban::sparse_urban_sensor_l1_recovery` (`domains/urban-science/sparse_urban_sensor_l1_recovery/include/urban/sparse_urban_sensor_l1_recovery.hpp`) — Urban sparse leak/pollution sensor localization realization contrasting exact $\ell_1$ recovery against $\ell_2$ false-alarm leakage.
3. `hermeneia::hotelling_spatial_differentiation` (`foundations/hermeneia/hotelling_spatial_differentiation/include/hermeneia/hotelling_spatial_differentiation.hpp`) — Exact two-stage quadratic-transport Hotelling engine certifying stage-2 Nash prices $p^*(a) = c + t(1 - 2a)$, stage-1 negative strategic derivative $-\frac{t}{6}(1 + 4a) < 0$, maximal-differentiation SPE $a^* = 0$, social optimum $a_{\mathrm{soc}} = 1/4$, and exact $4.0\times$ transport Price of Anarchy.
4. `urban::hotelling_linear_city_pricing` (`domains/urban-science/hotelling_linear_city_pricing/include/urban/hotelling_linear_city_pricing.hpp`) — Linear-city retail siting realization tracking equilibrium price markups and excess commuter transport costs.

## Verification

- **Lean 4.36.0 (`#76` & `#77`):** `formal/lean/Noetarium/CompressedHotelling/SparseL1RecoveryAndHotellingSpatialLaws.lean` (35 theorems) + `formal/lean/Noetarium/Dodeca144Capstone/TwoEightyEightModuleSynthesisLaws.lean` (20 theorems) — bringing the workspace to **EXACT 2,600 pure-`Init` machine-checked theorems across 77 libraries** (0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O in pure headers.
- **SymPy & Workbench:** Exact symbolic parity checks and Rooms `143–144` in `applications/meta-foundations-lab`.
