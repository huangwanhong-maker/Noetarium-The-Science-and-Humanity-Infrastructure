# ADR 0312: Wave Q Economics & Urban Science Realizations and 36-Room Meta-Foundations Workbench

- **Status:** Accepted
- **Date:** 2026-12-26
- **Scope:** `domains/economics/signature_rmt_markets`, `domains/economics/lorentzian_auctions`, `domains/urban-science/kpz_urban_fronts`, `domains/urban-science/signature_mobility_matroids`, `api/cpp/science/foundational_econ_urban.hpp`, `api/python/science/foundational_econ_urban.py`, `api/tests/check_foundational_econ_urban.py`, `applications/meta-foundations-lab/`

## Context

To translate the four Wave P meta-foundations (`ADR 0311`) directly into algebraic economics and urban physics with symmetric cross-domain coverage (every Wave P foundation exercised in both an Economics module and an Urban Science module), we instantiate four domain realizations and integrate them into the unified native C++20 engine, Python API, SymPy symbolic parity harness, and zero-CDN interactive workbench.

## Decision

1. **Economics Realizations (`domains/economics/CMakeLists.txt`):**
   - `economics::signature_rmt_markets`: Composes `ploke::rough_path_signatures` and `phainein::free_probability_rmt` to quantify reparametrization-invariant market lead–lag Lévy areas, Marchenko–Pastur covariance noise edges, Voiculescu free additive convolution, and supercritical BBP systemic factor detachment.
   - `economics::lorentzian_auctions`: Composes `hermeneia::lorentzian_matroids` and `klimax::cole_hopf_kpz` to certify weighted $k$-demand uniform-matroid Gross-Substitutes auctions via Lorentzian Hessians across all homogenized slices, expose complementarity-induced 2-positive-eigenvalue and greedy welfare failure, and linearize order-book liquidity shocks via exact Cole–Hopf Rankine–Hugoniot waves.
2. **Urban Science Realizations (`domains/urban-science/CMakeLists.txt`):**
   - `urban::kpz_urban_fronts`: Composes `klimax::cole_hopf_kpz` and `phainein::free_probability_rmt` to solve nonlinear periodic arterial congestion shocks via exact spectral Cole–Hopf evolution converging to tropical inviscid Hopf–Lax limits, certify exact 1D KPZ Galilean exponents $(\alpha, z, \beta) = (1/2, 3/2, 1/3)$, and separate urban IoT sensor events from Marchenko–Pastur noise via BBP detachment.
   - `urban::signature_mobility_matroids`: Composes `ploke::rough_path_signatures` and `hermeneia::lorentzian_matroids` to compute reparametrization-invariant diurnal commuter loop Lévy circulation areas and contrast Lorentzian Gross-Substitutes curb-space allocation against complementary bundling failure.
3. **Engine, SymPy Parity & 36-Room Workbench:**
   - Expose Ops 33–36 (`signature-rmt-markets`, `lorentzian-auctions`, `kpz-urban-fronts`, `signature-mobility-matroids`) in `api/cpp/science/foundational_econ_urban.hpp` (unified 72-module `meta_engine`), `api/python/science/foundational_econ_urban.py`, and `applications/meta-foundations-lab/` (Rooms 33–36, zero external CDNs, canonical SHA-256 sealing).
   - Expand `api/tests/check_foundational_econ_urban.py` by 40 exact symbolic SymPy parity checks (**345 total checks**).

## Verification

- All four domain C++20 unit tests compile and pass with `-std=c++20 -O2 -Wall -Wextra -Werror`.
- The unified 72-module engine compiles cleanly with `-Werror` and passes all **345/345 SymPy exact symbolic parity checks**.
- The 36-room Meta-Foundations Workbench passes its E2E HTTP + zero-CDN + SHA-256 seal suite and visual QA across Rooms 33–36 in both Porcelain Day and Velvet Night themes.
