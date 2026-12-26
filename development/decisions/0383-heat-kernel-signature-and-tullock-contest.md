# ADR 0383: Spectral Heat Kernel District Signature and All-Pay Tullock Contest Dissipation (Wave CJ, Ops 177–178)

- **Date:** 2026-12-26
- **Status:** Accepted and Verified (Phase VI Hexa-360° Full-Circle Milestone)
- **Epistemic Grade:** Register R (Pure-Init Lean 4.36.0 + Pure Zero-I/O C++20 + SymPy Exact Parity)

## Decision

Implements exact closed-form Graph Laplacian Heat Kernel Signature `HKS(v, t)`, spectral heat trace identity, and hub-vs-leaf diffusion distance on star and cycle urban topologies (`ploke::spectral_heat_kernel_signature` -> `urban::heat_kernel_district_signature`), paired with symmetric n-player and asymmetric 2-player Tullock rent-seeking contest equilibria, exact dissipation ratio `r(n-1)/n`, and full-dissipation limit `r -> n/(n-1)` (`hermeneia::all_pay_tullock_contest` -> `economics::tullock_rent_seeking_dissipation`).

## Verification Anchor

- **Lean 4.36.0:** `formal/lean/Noetarium/HeatKernelTullock/HeatKernelAndTullockContestLaws.lean` (#96, 35 theorems) — zero Mathlib, zero `sorry`/`admit`, zero `axiom`, zero warnings.
- **C++20:** Header-only zero-I/O modules compiled under `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`.
- **SymPy & Workbench:** Exact symbolic parity checks and zero-CDN interactive Rooms `177–178` in `applications/meta-foundations-lab`.
