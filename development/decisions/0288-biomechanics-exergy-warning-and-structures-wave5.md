# ADR 0288: Cellular Biomechanics, Exergy Accounting, Accelerating-Failure Warning, and Structural Stiffness (Wave 5)

*Date: 2026-12-25. Status: accepted.*

## Context

Four distinct domains across life sciences, social metabolism, hazard monitoring, and civil infrastructure still held canonical, mathematically clean `planned` modules in their specifications whose governing conservation and variational laws bridge directly into Noetarium's pure header-only C++20 and Lean 4.36.0 verification stack:

1. `domains/cell-biology/mechanics` (cytoskeletal elasticity and Brownian-ratchet molecular motors),
2. `domains/industrial-ecology/energy` (First-Law multi-stage energy balances and Second-Law exergy accounting),
3. `domains/disaster-risk/warning` (Fukuzono–Voight inverse-velocity accelerating-failure early warning),
4. `domains/civil-engineering/structures` (2D Direct Stiffness Method truss analysis, Clapeyron energy, and Euler–Bernoulli bending/buckling).

## Decision

Implement all four planned modules as zero-I/O pure header-only C++20 libraries, wire them into their domain `CMakeLists.txt` targets and CTest suites, and formally verify 20 underlying algebraic and thermodynamic theorems in pure-`Init` Lean 4.36.0:

1. **`cell_biology::mechanics`** (`domains/cell-biology/mechanics/include/cell_biology/mechanics/mechanics.hpp`):
   - Marko–Siggia (1995) Worm-Like Chain polymer force–extension law, exact small-extension entropic Hooke stiffness $3 k_B T / (2 L L_p)$, and Euler buckling critical load $\pi^2 k_B T L_p / L^2$ contrasting F-actin and microtubules.
   - Two-state molecular motor / Brownian ratchet load–velocity law (Peskin–Odell–Oster 1993), exact kinetic stall force $(k_B T / \delta)\ln(k_+/k_-)$, golden-section peak mechanical power load, and ATP thermodynamic efficiency bound $\eta \le 1$.
2. **`industrial_ecology::energy`** (`domains/industrial-ecology/energy/include/industrial_ecology/energy/energy.hpp`):
   - Multi-stage First-Law energy balance chain with exact stage and global conservation residuals.
   - Carnot quality factor $1 - T_0 / T$, exact ideal-gas physical flow exergy (strictly non-negative, zero iff dead state), Gouy–Stodola exergy destruction $I = T_0 S_{\text{gen}}$, and Second-Law exergy efficiency $\psi$ contrasting combustion heating ($<8\%$ Second-Law efficiency at $95\%$ First-Law efficiency) against electric heat pumps ($\psi = \mathrm{COP}/\mathrm{COP}_{\text{Carnot}}$).
3. **`disaster_risk::warning`** (`domains/disaster-risk/warning/include/disaster_risk/warning/warning.hpp`):
   - Exact closed-form Voight (1988) accelerating-creep failure time $t_f = t_0 + [A(\alpha - 1) v_0^{\alpha - 1}]^{-1}$, analytical velocity and displacement trajectories, and Fukuzono (1985) generalized inverse-velocity OLS estimator with delta-method failure-time standard error (explicitly flagged Grade B/C research diagnostic).
4. **`civil_engineering::structures`** (`domains/civil-engineering/structures/include/civil_engineering/structures/structures.hpp`):
   - Exact 2D pin-jointed truss Direct Stiffness Method solver ($K_{ff} u_f = F_f$) handling both statically determinate and indeterminate trusses, certifying nodal & global force/moment equilibrium and the exact Clapeyron work–energy identity $\frac{1}{2} F^T u = \frac{1}{2} u^T K u = \sum_e \frac{N_e^2 L_e}{2 E_e A_e}$.
   - Closed-form Euler–Bernoulli simply-supported beam reactions, moments, and deflections plus Euler column buckling load $\pi^2 E I / (K L)^2$.
5. **Formal Verification (`formal/lean/Noetarium/Mechanics/MotorsExergyTrussAndWarningLaws.lean`)**:
   - 20 machine-checked pure-`Init` Lean 4.36.0 theorems (`E01`–`E20`, zero Mathlib, zero `sorry`, zero warnings), bringing the session's verified pure-`Init` Lean proof corpus to **180 theorems** across 7 libraries.

## Consequences

- Closes four additional `planned` modules across `cell-biology`, `industrial-ecology`, `disaster-risk`, and `civil-engineering` (**42 new pure C++20 modules across 17 domains** total in the session).
- All four new headers pass strict `-std=c++20 -Wall -Wextra -Wpedantic -Werror` with zero I/O headers and zero regressions on sibling CTests.
