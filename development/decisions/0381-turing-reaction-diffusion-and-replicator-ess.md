# ADR 0381: Turing Reaction–Diffusion Zoning Morphogenesis and Replicator ESS Dynamics (Wave CH, Ops 173–174)

- **Date:** 2026-12-26
- **Status:** Accepted and Verified (Phase VI Hexa-360° Full-Circle Milestone)
- **Epistemic Grade:** Register R (Pure-Init Lean 4.36.0 + Pure Zero-I/O C++20 + SymPy Exact Parity)

## Decision

Formalizes 2-species activator–inhibitor Turing diffusion-driven instability with exact critical diffusivity ratio `d_c`, critical wavenumber `k_c^2`, and dominant zoning wavelength (`klimax::turing_reaction_diffusion` -> `urban::turing_urban_zoning_spots`), paired with Maynard Smith Hawk–Dove evolutionary stable strategy `p* = V/C`, exact Shahshahani KL Lyapunov decay `dD_KL/dt = -(C/2)(p - p*)^2`, and conserved Rock–Paper–Scissors simplex volume (`hermeneia::replicator_ess_evolution` -> `economics::evolutionary_ess_market_shares`).

## Verification Anchor

- **Lean 4.36.0:** `formal/lean/Noetarium/TuringReplicator/TuringInstabilityAndReplicatorEssLaws.lean` (#94, 35 theorems) — zero Mathlib, zero `sorry`/`admit`, zero `axiom`, zero warnings.
- **C++20:** Header-only zero-I/O modules compiled under `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`.
- **SymPy & Workbench:** Exact symbolic parity checks and zero-CDN interactive Rooms `173–174` in `applications/meta-foundations-lab`.
