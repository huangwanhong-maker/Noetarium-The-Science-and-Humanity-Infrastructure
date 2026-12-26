# ADR 0300: Wave-E Urban Physics Modules (Urban Spatial Mean-Field Games, Street Disclinations, Civic Open Petri Nets, Bitemporal Audits, and Trajectory Justice)

- **Status:** Accepted
- **Date:** 2026-12-26
- **Scope:** `domains/urban-science/{spatial_mfg,bitemporal_civic}`, `domains/urban-science/{CMakeLists.txt,module.json}`, `applications/meta-foundations-lab/`

## Context

City formation balances agglomeration attraction against congestion dispersion; street geometries harbor river-bridge curvature bottlenecks and nematic $\pm 1/2$ orientation disclinations; and democratic urban administration demands token-conserving permit workflows, retroactively auditable bitemporal records, prefix-fair multi-group turn-taking schedules, and mechanisms to escape institutional dead attractors.

## Decision

Wire `hermeneia` into `domains/urban-science`, implement two pure header-only C++20 urban-science modules, and expand the zero-CDN Meta-Foundations Workbench (`applications/meta-foundations-lab/`, port `9310`) from 8 to 12 interactive rooms:
1. **`urban::spatial_mfg`**: Composes `klimax::optimal_transport` and `ploke::discrete_ricci` to separate monocentric agglomeration ($\gamma < 0$) from polycentric congestion ($\gamma > 0$) via coupled HJB-FPK Potential Mean-Field Games, track strictly monotone Maas discrete Wasserstein-2 land-use relaxation, isolate street bottlenecks via Ollivier-Ricci flow, and classify periodic $\pm 1/2$ nematic street orientation disclinations.
2. **`urban::bitemporal_civic`**: Composes `hermeneia::open_games` and `phainein::keldysh_gft` to verify $P$-semiflow token conservation across glued civic permit Open Petri Nets, audit bitemporal retroactive revisions, evaluate multi-group trajectory-justice turn-taking fairness (Jain index, prefix proportionality, envy, starvation wait), and measure Kramers escape barriers out of dead civic attractors.
3. **12-Room Meta-Foundations Workbench**: Adds Rooms 9--12 (`/api/ricci-curvature-defects`, `/api/optimal-transport-games`, `/api/urban-spatial-mfg`, `/api/keldysh-bitemporal-civic`) backed by `build/meta-foundations-lab/meta_engine` across all 24 newly created C++20 modules.

## Verification

- Both urban modules pass `-std=c++20 -O2 -Wall -Wextra -Werror` and CTest (`check_urban_spatial_mfg`, `check_urban_bitemporal_civic`).
- Unified engine and workbench verified by 105 independent SymPy exact symbolic parity checks, 210 pure-`Init` Lean 4.36.0 theorems across 6 proof libraries, and 12-endpoint E2E + SHA-256 seal tests.
