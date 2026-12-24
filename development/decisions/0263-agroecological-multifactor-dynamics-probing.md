# ADR 0263: Six-Factor Agro-Ecological and Policy Perturbative Probing Extension (`ecology::agroecology` and `Noetarium.AgroProbing`)

- **Status:** Accepted
- **Date:** 2026-12-23
- **Author:** Wanhong HUANG (`huangwanhong@serendip.ngo`)
- **Related ADRs:** ADR 0061 (`domains/ecology`), ADR 0213 (`ecology::soils`), ADR 0262 (`klimax::probing` and `Noetarium.Probing`)

## 1. Context

Paper 1 (`ADR 0262`) established the domain-general field-theoretic multi-scale factor decomposition and controllable perturbative probing spine (`klimax::probing` and `Noetarium.Probing.*`). Applying that framework to the global agricultural sustainability challenge (enabling smallholder and commercial farmers to thrive economically while protecting and restoring soil, water, forests, and biodiversity under locally adapted policy support) requires a dedicated domain module composing `klimax::probing` directly with four-pool active RothC and nonlinear microbial soil carbon physics (`ecology::soils`, `ADR 0213`) without duplicating upstream operators.

Following Standing Operational Rule #6 of the Knowledge Dissimulation Space governance standard, this reusable domain formalism is implemented natively under `domains/ecology/agroecology/` and `formal/lean/Noetarium/AgroProbing/`.

## 2. Decision

1. **Pure Header-Only C++20 Domain Extension (`domains/ecology/agroecology/`):**
   Add `"klimax"` to `"foundations"` in `domains/ecology/module.json` and register `ecology_module(agroecology LIBRARIES klimax::probing ecology::soils calx::linalg)` in `domains/ecology/CMakeLists.txt`. Provide zero-I/O pure header-only `include/ecology/agroecology/probing.hpp` verified by `tests/check_agroecology.cpp` (83/83 passing `calx` checks under `-std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror`, 0 warnings), implementing six agro-ecological subsystems calibrated to official Grade A FAOSTAT and World Bank Sovereign ESG medians across all eight UNSD SDG regions:
   - Six-factor, four-timescale Schur decimation and Mori--Zwanzig memory integration (`(H, P, W_surf; B, S, F)`) with coupled 4-pool active RothC versus nonlinear Michaelis--Menten microbial SOC credal envelopes;
   - Subsidy Fading Test (`ON` 0--4 yr to `OFF` 4--12 yr) tracking uncollapsed six-factor plural standing profiles $(H, S, W, F, B, L)$ across four regional archetypes;
   - Exhaustive 16-bundle policy synergy decomposition ($\Phi^{(2)}, \Phi^{(3)}$) over `{SIP, PES, Credit, SubRepurp}` and non-commutative transition operator sequencing (`Bridge-First` versus `Cut-First`);
   - Spatial--seasonal causal-reach non-fungibility, three-way criticality predicate separation (`ThroughputCritical`, `BottleneckCritical` 20--25% versus <10% habitat threshold, `TippingCritical`), and Section 3.5 third-party frontier leakage auditing via discrete Hodge decomposition on a 16-vertex, 24-edge, 7-face watershed two-complex ($\chi = -1, \beta_1 = 2$);
   - Phase-matched seasonal credit/PES resonance across 12 calendar months, non-normal soil--debt shear surges, drought/price-shock $R$-tipping ramp probing, and aquifer Active-Probe Collapse precautionary handoffs;
   - Ethically bounded agro-ecological field probing cone (`EP1`--`EP5` plus `AG1` non-withholding survival-control prohibition and `AG2` customary land-tenure consent and plural standing preservation) paired with Soil-Credal Two-Tier Twin-Discrepancy Certification.

2. **Pure Zero-Dependency Lean 4.36.0 Applied Spine (`formal/lean/Noetarium/AgroProbing/`):**
   Add four zero-dependency Lean 4.36.0 modules imported into `formal/lean/Noetarium.lean` directly composing `Noetarium.Probing.*` (37/37 kernel-verified theorems, 6 zero-axiom, 1 `propext`, 9 P/Q, 21 P/C/Q; zero `sorryAx`, zero `Lean.ofReduceBool`):
   - `AgroSixFactorSchur.lean` (10 theorems);
   - `SubsidyFadingSynergy.lean` (9 theorems);
   - `CausalReachCriticality.lean` (9 theorems);
   - `EthicalAgroProbing.lean` (9 theorems).

3. **Grade A Empirical Harmonization and Dual-Engine Parity (`01-inquiries/2026-12-agroecological-multifactor-dynamics-probing/`):**
   Harmonize seven official cryptographically hashed FAOSTAT and World Bank Sovereign ESG archives across 243 UN M49 economies (166 complete six-factor profiles, 92.57% strict Pareto incomparability, permanent separation of Australia and New Zealand from Oceania excluding ANZ, zero synthetic imputation) and cross-verify deterministic C++20 Suites `AP2`--`AP8` (2x bit-identical JSON SHA-256 `3398cf37321447fc505b334fdf36203dd079b2c7997b47e2f6fa054d284a0002`) against independent Python/NumPy/SciPy/SymPy parity (`33/33` checks passing, `max_abs_err = 4.264e-09`).

## 3. Verification and Consequences

- All 83 `ecology::agroecology` C++20 unit checks, all 37 `Noetarium.AgroProbing.*` Lean 4.36.0 theorems, and all 33 Python/SciPy/SymPy dual-engine parity checks pass cleanly with zero warnings and zero `sorryAx`.
- The companion LIMF LuaLaTeX monograph (`knowlege-dissimulation-space/02-proposals-and-reports/paper-agroecological-multifactor-dynamics-probing/manuscript.pdf`) is sealed at `40` dense A4 pages (`22,021` words, `769,404` bytes, `10` vector figures, `21` tables, `75/75` BibTeX parity, literal `0/0/0/0/0/0` build log, `0` audit failures, canonical LIMF house title block and tightened scholarly prose verified at 150 DPI, 3-pass byte-identical PDF SHA-256 `ab91d8936c512a945064ee306855aabe27aba5303d1eb34d95e53b95d711161c`).
- Together with `ADR 0262`, *The Science* now hosts an 86-theorem Lean 4.36.0 and 123-check C++20 foundational-plus-applied multi-scale perturbative probing infrastructure reusable across future ecological, hydrological, and institutional inquiries.
