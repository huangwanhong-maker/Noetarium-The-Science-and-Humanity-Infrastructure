# ADR 0290: Earth Rotation Dynamics, Seafloor Thermal Subsidence, Tissue Histology, and ASPIC+ Formal Logic (Wave 7)

*Date: 2026-12-25. Status: accepted.*

## Context

Completing four further planned modules across `geodesy`, `oceanography`, `anatomy`, and `philosophy` bridges rotational geodynamics, marine lithospheric cooling, micro-scale tissue oxygen diffusion, and structured formal argumentation directly into Noetarium's verified pure C++20 and Lean 4.36.0 architecture, reaching the milestone of **50 newly added pure header-only C++20 modules across 21 domains** and **220 pure-`Init` Lean 4.36.0 theorems**.

## Decision

Implement all four modules as zero-I/O pure header-only C++20 libraries wired directly into their domain `CMakeLists.txt` files and the root build system, verified by 20 new pure-`Init` Lean 4.36.0 theorems:

1. **`geodesy::rotation`** (`domains/geodesy/rotation/include/geodesy/rotation/rotation.hpp`):
   - Rigid-Earth Euler free-precession period $T_{\text{Euler}} = A/(C-A) \approx 304.45\ \text{sidereal days}$, elastic mantle-ocean Chandler wobble lengthening $T_C = T_{\text{Euler}}/(1 - k_2/k_s)$, exact axial angular-momentum conservation coupling inertia and atmospheric AAM changes directly to millisecond Length-of-Day perturbations, and lunisolar general precession ($\approx 50.3''/\text{yr}$, $25{,}770\text{-yr}$ cycle).
2. **`oceanography::seafloor`** (`domains/oceanography/seafloor/include/oceanography/seafloor/seafloor.hpp`):
   - Half-space lithospheric cooling square-root-of-age bathymetry ($d(t) = d_r + C_{\text{sub}}\sqrt{t_{\text{Myr}}}$) and conductive seafloor heat flow ($q(t) \propto t^{-1/2}$), paired with the exact cooling-plate Fourier series (Parsons–Sclater 1977; Stein–Stein 1992) reproducing abyssal flattening of old oceanic crust.
3. **`anatomy::histology`** (`domains/anatomy/histology/include/anatomy/histology/histology.hpp`):
   - Delesse–Weibel unbiased tissue stereology ($V_V = P_P$, $S_V = 2 I_L$, Cauchy–Crofton mean chord length $\bar{L} = 4 V_V / S_V$), exact Krogh (1919) tissue-cylinder radial oxygen diffusion solution satisfying $(K/r)\frac{d}{dr}(r\frac{dP}{dr}) = M_0$ and exact zero outer-boundary flux, and Weibel (1970) pulmonary alveolar barrier diffusing capacity.
4. **`philosophy::logic`** (`domains/philosophy/logic/include/philosophy/logic/logic.hpp`):
   - Classical propositional formula AST, exact finite-signature satisfiability, tautology, semantic entailment ($\Gamma \models \varphi$), Minimal Inconsistent Subset (MUS) extraction, and ASPIC+ structured argument attack induction (exact Rebuttal, Undercutting, and Undermining edges) feeding directly into `apodeixis::argumentation::Framework`.
5. **Formal Verification (`formal/lean/Noetarium/GeodesyHistologyLogic/RotationSeafloorKroghAndLogicLaws.lean`)**:
   - 20 machine-checked pure-`Init` Lean 4.36.0 theorems (`G01`–`G20`, zero Mathlib, zero `sorry`, zero warnings), bringing the session's formal proof corpus to **220 pure-`Init` theorems** across 9 formal libraries.

## Consequences

- Closes four additional planned modules (`geodesy::rotation`, `oceanography::seafloor`, `anatomy::histology`, `philosophy::logic`).
- Total verified session expansion: **50 new pure header-only C++20 modules across 21 Noetarium domains**, all passing `-std=c++20 -Wall -Wextra -Wpedantic -Werror` with zero I/O headers and 50/50 root CTest passes, certified by **220 pure-`Init` Lean 4.36.0 theorems** across 9 formal libraries.
