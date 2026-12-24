# `klimax::probing`: Field-Theoretic Multi-Scale Factor Decomposition and Controllable Perturbative Probing

*Status: accepted (2026-12-23; ADR 0262).* Pure header-only C++20 module inside `foundations/klimax/` implementing field-theoretic multi-scale factor decimation, controllable and simulated perturbative probing, fast-slow and non-normal criticality diagnostics, Two-Tier Twin-Discrepancy certificates, cellular two-complex discrete Hodge probing, and active-probe non-identifiability diagnostics.

## Architecture and Purity

- **Header:** `include/klimax/probing.hpp` (zero file, network, or stdout I/O; zero raw `new`/`delete`; deterministic SplitMix64 + xoshiro256** PRNG; full NaN/Inf safety).
- **Dependencies:** `calx::linalg` (`dense.hpp`, `eigen.hpp`, `expm.hpp`) only; zero upstream refactors.
- **Unit Checks:** `tests/check_probing.cpp` registered automatically via `klimax_module(probing LIBRARIES calx::linalg)` in `foundations/klimax/CMakeLists.txt`.

## Subsystems

1. **Multi-Field Schur-Complement Decimation and Mori-Zwanzig Memory Kernels:** `evaluate_schur_frequency`, `evaluate_mori_zwanzig_kernel`, `separate_bare_and_mediated_from_probes`.
2. **Recursive Dyson Expansion, Probe-Conditioned Fisher Information, and Ethical Cone Gate (`EP1`--`EP5`):** `compute_dyson_expansion`, `analyze_probe_fisher`, `check_ethical_perturbation_cone`.
3. **Fast-Slow GSPT, Non-Normal Kreiss Amplification, Active-Probe Collapse Limit, and R-Tipping:** `analyze_non_normal_amplification`, `evaluate_active_collapse_limit`, `simulate_rtipping_ramp_probe`.
4. **Two-Tier Live-plus-Simulated Probing and Twin-Discrepancy Certificates:** `certify_twin_discrepancy`.
5. **Cellular Two-Complex Discrete Hodge Factor Probing and Gauge Holonomy:** `decompose_hodge_1cochain`, `check_gauge_holonomy_invariance`.
6. **Active-Probe Non-Identifiability Diagnostics:** `verify_port_equivalent_hidden_sectors`.
