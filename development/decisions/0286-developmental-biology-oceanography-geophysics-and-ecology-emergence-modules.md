# 0286. Developmental Emergence, Ocean Biogeochemistry, Crustal Isostasy & Ecological Dynamics (`developmental-biology`, `oceanography`, `geophysics`, `ecology`)

- **Status:** Proposed
- **Date:** 2026-12-25
- **Decided by:** Autonomous project self-evolution session (Noetarium)

## 1. Context

Following ADRs 0283–0285, four core natural-science domains still held key planned theoretical modules that directly link cellular/molecular dynamics to tissue emergence, seawater chemistry to planetary carbon cycling, geodesy to lithospheric compensation, and populations to fisheries and behavioural optimality:
1. `domains/developmental-biology` (`patterning`, `clocks`, `fate` standing directly on `cell-biology::regulation`),
2. `domains/oceanography` (`seawater` thermodynamics/acoustics, `biogeochemistry` marine carbonate speciation & biological carbon pump),
3. `domains/geophysics` (`gravity`: WGS84 Somigliana normal gravity, Free-Air/Bouguer anomalies, Airy & Pratt isostasy),
4. `domains/ecology` (`fisheries` stock assessment & Ricker bifurcation, `behaviour` Charnov MVT & Maynard Smith ESS).

## 2. Decision

Implement all eight pure header-only C++20 modules (zero I/O, `-Wall -Wextra -Wpedantic -Werror` clean), integrate them into their domain `CMakeLists.txt` and root `CMakeLists.txt`, prove 24 core theorems in Lean 4.36.0, and connect them to `api/cpp/science/multiscale_life_earth.hpp` and the SymPy exact parity suite:

1. **`developmental_biology::patterning`:** Synthesis–diffusion–decay morphogen gradient ($\lambda = \sqrt{D/k}$), Wolpert French Flag positional boundaries, Gregor positional error, exact Turing (1952) / Gierer–Meinhardt (1972) dispersion analysis, and 1D periodic finite-difference PDE verifying spontaneous morphogen stripe emergence for $D_v \gg D_u$ vs. homogeneous decay at $D_u = D_v$.
2. **`developmental_biology::clocks`:** Lewis (2003) delayed autorepression Hes7/Her1 segmentation clock DDE (oscillating above critical delay $\tau_c$, damping at $\tau = 0$), exact Cooke–Zeeman Clock-and-Wavefront somite-size law $S = v_{\text{wf}} T$, and Kuramoto presomitic mesoderm Delta–Notch synchronization.
3. **`developmental_biology::fate` (bridged directly onto `cell_biology::regulation`):** Waddington epigenetic landscape Euler–Maruyama SDE over `cell_biology::regulation::ToggleParams` with morphogen tilt, computing lineage commitment fractions and binary polarization.
4. **`oceanography::seawater`:** Exact UNESCO (1983) EOS-80 seawater density $\rho(S, T, p)$ verified against all published 0 dbar and 10,000 dbar check values to $< 5 \times 10^{-6}\ \mathrm{kg/m^3}$, Bryden/Fofonoff potential temperature $\theta$ to $3.6 \times 10^{-6}\ ^\circ\mathrm{C}$, Brunt–Väisälä buoyancy frequency $N^2$, Millero freezing point, and Mackenzie (1981) sound speed reproducing the SOFAR acoustic channel minimum near 1000 m.
5. **`oceanography::biogeochemistry`:** Exact marine carbonate equilibrium speciation from `(DIC, TA)` via Roy (1993) $K_1, K_2$, Millero $K_W$, Weiss $K_0$, and Mucci (1983) aragonite solubility $K_{\text{sp}}^{\text{arag}}$ (DIC/alkalinity balance residuals $< 2 \times 10^{-12}\ \mu\mathrm{mol/kg}$), quantifying ocean acidification ($\Delta\mathrm{pH}, \Omega_{\text{arag}}$) and deriving the Revelle buffer factor $R_{\text{Rev}} = (\partial \ln p\mathrm{CO}_2 / \partial \ln \mathrm{DIC})_{\mathrm{TA}}$ from first principles; plus Martin (1987) biological pump attenuation and Redfield 106:16:1 stoichiometry.
6. **`geophysics::gravity`:** Exact WGS84 Somigliana normal gravity $g_0(\phi)$ (polar check error $5.9 \times 10^{-11}\ \mathrm{m/s^2}$), Free-Air and Bouguer slab anomalies, exact Airy–Heiskanen mountain roots and oceanic anti-roots ($0\ \mathrm{Pa}$ hydrostatic residual), and Pratt–Hayford crustal density compensation.
7. **`ecology::fisheries`:** Schaefer (1954) surplus production ($B_{\text{MSY}} = K/2$, $\mathrm{MSY} = rK/4$, collapse threshold $E \ge r/q$), Beverton–Holt (1957) monotone saturating recruitment, and Ricker (1954) overcompensatory period-doubling route to chaos with exact Lyapunov exponents.
8. **`ecology::behaviour`:** Charnov (1976) Marginal Value Theorem optimal foraging tangent condition ($\exp(\alpha t^*) = 1 + \alpha(\tau + t^*)$ solved to $< 10^{-12}$), and Maynard Smith & Price (1973) Hawk–Dove ESS ($p^* = \min(1, V/C)$) with replicator dynamics convergence.
9. **Formal Lean 4.36.0 Proofs:** `formal/lean/Noetarium/Emergence/PatternIsostasyAndEcologyLaws.lean` — 24 pure-`Init` theorems (`D01`–`D24`, 0 Mathlib, 0 `sorry`, 0 warnings), bringing the session total to **136 machine-checked theorems**.

## 3. Verification

All 8 CTest suites pass both under `-Wall -Wextra -Wpedantic -Werror` and inside root `CMakeLists.txt` (`ROOT_CMAKE_WAVE3_8_OF_8_PASS`), 24/24 Lean theorems compile cleanly, 37/37 SymPy exact parity checks pass across the unified multiscale API, and Plate 7 (`fig7_emergence_turing_acidification_isostasy_ecology.png`) visualizes live C++20 trajectories.
