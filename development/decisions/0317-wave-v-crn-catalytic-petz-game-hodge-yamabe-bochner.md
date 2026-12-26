# ADR 0317: Wave V — CRN Deficiency-Zero Thermodynamics, Catalytic Majorization & Petz Recovery, Candogan Game Hodge-OGDA & Discrete Yamabe-Bochner Geometry

- **Status:** Accepted & Verified (`-std=c++20 -O2 -Wall -Wextra -Werror`, Pure-`Init` Lean 4.36.0 Libraries #23–#24)
- **Date:** 2026-12-26
- **Context:** Extends the meta-foundation layer to **48 pure header-only C++20 modules** (total **96 modules** with Wave W) by formalizing four 2025–2026 frontier algebraic-physics and resource-theoretic engines spanning chemical reaction networks, quantum/classical resource catalysis, game-theoretic Hodge-symplectic dynamics, and discrete conformal curvature flows.

## Decision

Add four strictly pure, zero-I/O C++20 meta-foundation headers:

1. **`klimax::crn_deficiency_thermo`** (`foundations/klimax/crn_deficiency_thermo/`):
   - Weakly reversible Feinberg Deficiency-Zero ($\delta = n - \ell - s = 0$) catalytic 3-cycle with exact Kirchhoff spanning-tree complex-balanced equilibrium, Wegscheider cycle affinity, and monotonically decreasing Horn–Jackson / Rao–Esposito relative entropy Lyapunov functional ($\mathcal{L} \to 0$).
   - Deficiency-One ($\delta = 1$) Schlögl autocatalytic cubic network ($-(x-1)(x-3)(x-5)$, exact discriminant $\Delta = 256 > 0$) demonstrating multi-stable autocatalytic lock-in.
2. **`phainein::catalytic_resource_petz`** (`foundations/phainein/catalytic_resource_petz/`):
   - Exact Lorenz majorization and canonical Jonathan–Plenio catalytic trumping ($x=(0.4,0.4,0.1,0.1)$ and $y=(0.5,0.25,0.25,0)$ are directly incomparable, yet $x \otimes c \prec y \otimes c$ holds identically with untouched catalyst $c=(0.6,0.4)$).
   - Classical/Quantum Petz transpose recovery map $R_{ji} = \sigma_j T_{ij}/(T\sigma)_i$ certifying prior preservation, sufficiency recovery, exact coarse-graining recovery equality $D_{\mathrm{KL}}(\rho\|\sigma) - D_{\mathrm{KL}}(T\rho\|T\sigma) = D_{\mathrm{KL}}(\rho\|R(T\rho))$, and the noisy-channel Fawzi–Renner inequality.
3. **`hermeneia::game_hodge_optimistic`** (`foundations/hermeneia/game_hodge_optimistic/`):
   - Exact Candogan–Menache–Ozdaglar–Parrilo orthogonal Potential–Harmonic Hodge decomposition on $2\times 2$ bimatrix games ($\langle d_{\mathrm{pot}}, d_{\mathrm{harm}} \rangle = 0$, exact Pythagorean norm identity).
   - Bilinear zero-sum saddle comparison proving explicit GDA diverges as $(1 + \eta^2 a^2)^{T/2}$, Symplectic Alternating GDA preserves modified Hamiltonian $H_{\mathrm{mod}}(x,y) = x^2 + y^2 - \eta a x y$ identically (`drift ~ 1.55e-15`), and Optimistic GDA (OGDA) achieves geometric last-iterate Nash convergence with exact spectral radius $\rho(\eta) = \sqrt{(1+\sqrt{1-4\eta^2})/2} < 1$.
4. **`ploke::yamabe_bochner_geometry`** (`foundations/ploke/yamabe_bochner_geometry/`):
   - Exact combinatorial Bochner–Weitzenböck decomposition of 1-Hodge Laplacians on filled $K_3$ ($\Delta_1 = 3I_3, \beta_1=0$) and $K_4$ ($\Delta_1 = 4I_6, \beta_1=0$) versus hollow $C_4$ ($\beta_1=1, \lambda_{\min}=0$).
   - Strictly convex combinatorial discrete Yamabe conformal metric flow driving heterogeneous core-periphery curvature to exact uniformity (`max_dev ~ 1.78e-15`) while widening combinatorial Fiedler algebraic connectivity (`0.5737 -> 0.8945`, `+56%`).

## Verification
- All 4 unit tests compile cleanly under `-Werror` and register in `klimax`, `phainein`, `hermeneia`, and `ploke` `CMakeLists.txt`.
- Formally certified by 70 new pure-`Init` Lean 4.36.0 theorems across Libraries #23 (`Noetarium.CrnCatalyticPetz`, `M01`–`M35`) and #24 (`Noetarium.GameHodgeYamabe`, `B01`–`B35`), bringing total proofs to **840 theorems across 24 libraries**.

