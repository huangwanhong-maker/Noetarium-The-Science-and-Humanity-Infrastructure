# ADR 0289: Atmospheric Radiation Budget, Spherical Navigation Charts, IAU/Ellipsoid Constants, and Material Circularity (Wave 6)

*Date: 2026-12-25. Status: accepted.*

## Context

Four additional canonical `planned` modules across `meteorology`, `navigation`, `metrology`, and `industrial-ecology` represent the quantitative precision spine of planetary radiative transfer, spherical navigation, geodetic/astronomical reference standards, and circular material flows. In addition, `domains/industrial-ecology` was not yet registered in the root `CMakeLists.txt`.

## Decision

Wire `domains/industrial-ecology` into the root `CMakeLists.txt`, implement all four planned modules as zero-I/O pure header-only C++20 libraries, verify every CTest suite via root CMake, and certify 20 core theorems in pure-`Init` Lean 4.36.0:

1. **`meteorology::radiation_budget`** (`domains/meteorology/radiation_budget/include/meteorology/radiation_budget/radiation_budget.hpp`):
   - Exact Planck blackbody spectral radiance $B_\lambda(T)$ & $B_\nu(T)$, Wien displacement peak $\lambda_{\max} = b / T$, Stefan–Boltzmann exitance $\sigma T^4$, Schwarzschild isothermal slab Kirchhoff transfer ($\varepsilon + \tau_{\text{tr}} = 1$), exact $N$-layer gray greenhouse stack $T_{\text{sfc}} = (N+1)^{1/4} T_{\text{eq}}$, Earth TOA budget, stabilizing Planck feedback, and Myhre et al. (1998) logarithmic $\mathrm{CO}_2$ forcing.
2. **`navigation::charts`** (`domains/navigation/charts/include/navigation/charts/charts.hpp`):
   - Exact spherical great-circle distance, initial/final azimuth bearings, slerp waypoints, Mercator Gudermannian isometric latitude round-trip, and constant-bearing rhumb lines (loxodromes) verifying exact equatorial/meridional equality and strict trans-oceanic geodesic savings ($>350\ \mathrm{km}$ on Tokyo–San Francisco).
3. **`metrology::astronomical_constants`** (`domains/metrology/astronomical_constants/include/metrology/astronomical_constants/astronomical_constants.hpp`):
   - Exact versioned IAU 2012 Resolution B2 (`AU = 149,597,870,700 m`) and IAU 2015 Resolution B3 nominal solar, terrestrial, and Jovian conversion constants, plus WGS 84 and GRS 80 reference ellipsoids with exact eccentricity identities ($a^2(1 - e^2) = b^2$, $e'^2 b^2 = e^2 a^2$), principal radii of curvature $N(\phi), M(\phi)$, closed-form surface area, and authalic/equal-volume radii.
4. **`industrial_ecology::circularity`** (`domains/industrial-ecology/circularity/include/industrial_ecology/circularity/circularity.hpp`):
   - Ellen MacArthur Material Circularity Indicator (LFI & MCI), exact closed-loop finite/infinite geometric recycling retention $(1 - r^N)/(1 - r) \to 1/(1 - r)$, and quality-weighted open-loop downcycling cascades.
5. **Formal Verification (`formal/lean/Noetarium/Precision/RadiationEllipsoidAndCircularityLaws.lean`)**:
   - 20 machine-checked pure-`Init` Lean 4.36.0 theorems (`R01`–`R20`, zero Mathlib, zero `sorry`, zero warnings), achieving a verified total of **200 machine-checked pure-`Init` theorems** across 8 formal libraries.

## Consequences

- `domains/industrial-ecology` is now built and verified directly from the top-level `CMakeLists.txt`.
- Completes **46 new pure header-only C++20 modules across 19 Noetarium domains** (including founding all 4 remaining planned domains so zero `status: "planned"` domains remain anywhere in Noetarium), certified by **200 pure-`Init` Lean 4.36.0 theorems**.
