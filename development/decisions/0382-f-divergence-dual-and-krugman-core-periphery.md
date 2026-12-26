# ADR 0382: Csiszar f-Divergence Variational Duality and Krugman Core–Periphery Bifurcation (Wave CI, Ops 175–176)

- **Date:** 2026-12-26
- **Status:** Accepted and Verified (Phase VI Hexa-360° Full-Circle Milestone)
- **Epistemic Grade:** Register R (Pure-Init Lean 4.36.0 + Pure Zero-I/O C++20 + SymPy Exact Parity)

## Decision

Unifies Total Variation, squared Hellinger, KL, and Pearson chi-square f-divergences with exact Legendre–Fenchel variational dual witnesses and the Pinsker/Le Cam inequality chain (`phainein::f_divergence_variational_dual` -> `economics::f_divergence_ambiguity_pricing`), alongside the exact Forslid–Ottaviano–Krugman Core–Periphery New Economic Geography tomahawk bifurcation, exact break point `phi_B`, sustain point `phi_S`, and hysteresis band (`klimax::krugman_core_periphery` -> `urban::krugman_new_econ_geography`).

## Verification Anchor

- **Lean 4.36.0:** `formal/lean/Noetarium/FDivergenceKrugman/FDivergenceDualAndKrugmanCpLaws.lean` (#95, 35 theorems) — zero Mathlib, zero `sorry`/`admit`, zero `axiom`, zero warnings.
- **C++20:** Header-only zero-I/O modules compiled under `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`.
- **SymPy & Workbench:** Exact symbolic parity checks and zero-CDN interactive Rooms `175–176` in `applications/meta-foundations-lab`.
