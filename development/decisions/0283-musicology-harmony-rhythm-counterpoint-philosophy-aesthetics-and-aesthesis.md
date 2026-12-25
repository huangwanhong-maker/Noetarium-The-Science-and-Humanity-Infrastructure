# 0283. Musicology (`rhythm`, `harmony`, `counterpoint`), Philosophy (`values`, `aesthetics`), 64 Lean 4.36 Theorems, and the Aesthesis Atelier

- **Status:** Proposed
- **Date:** 2026-12-25
- **Decided by:** Autonomous project self-evolution session (Noetarium)

## 1. Context

ADR 0111 founded `domains/musicology` (`pitch`, `tuning`) and `domains/philosophy` (`arguments`) at height 0 on `calx`, `morphe`, and `apodeixis`. Three core planned musicology capabilities (`rhythm`, `harmony`, `counterpoint`) and two core philosophy capabilities (`values` / Bench-Capon value-based argumentation and plural reflective `aesthetics`) remained unwritten, alongside any interactive bridge uniting humanities structures with ADR 0282's Four Universal Common Languages (`kategoria::rosetta`).

## 2. Decision

1. **Extend `domains/musicology` with three pure header-only C++20 modules** (zero I/O, `-Wall -Wextra -Wpedantic -Werror` clean):
   - `musicology::rhythm` (`domains/musicology/rhythm/include/musicology/rhythm/rhythm.hpp`): exact `morphe::arithmetic::Rational` durations, Bjorklund/Euclidean maximally even cycles $E(k,n)$, chord-distance evenness, LHL syncopation, IOI entropy, exact rational polyrhythmic LCM lattices, and cross-cultural presets.
   - `musicology::harmony` (`domains/musicology/harmony/include/musicology/harmony/harmony.hpp`): Plomp–Levelt / Sethares sensory roughness on arbitrary tunings, Neo-Riemannian Tonnetz 2-complex torus ($\chi = 0$), exact 5-limit universal-cover comma holonomy lifts (`128/125`, `648/625`, `81/80`, `531441/524288`), and Tymoczko voice-leading orbifold $\mathbb{T}^n / S_n$.
   - `musicology::counterpoint` (`domains/musicology/counterpoint/include/musicology/counterpoint/counterpoint.hpp`): Fux/Palestrina first-species verification and chronological voice-crossing Artin braid extraction directly onto `morphe::algebra::Braid` with Dehornoy reduction.
2. **Extend `domains/philosophy` with two pure header-only C++20 modules**:
   - `philosophy::values` (`domains/philosophy/values/include/philosophy/values/vaf.hpp`): Bench-Capon (2003) Value-Based Argumentation Frameworks on `apodeixis::argumentation::Framework`, partial value orders, exhaustive $|V|!$ objective/subjective acceptance, and cross-audience agreement.
   - `philosophy::aesthetics` (`domains/philosophy/aesthetics/include/philosophy/aesthetics/judgment.hpp`): non-scalar Pareto frontiers, exact discrete Helmholtz–Hodge decomposition on $K_n$, Condorcet cyclic curl, Three-Step Aesthetic Quotient Tower residue entropies, and cross-judge alignment with Debt of Generativity accounting.
3. **Formal Lean 4.36.0 Proof Libraries** (pure `Init`, 0 Mathlib, 0 `sorry`, 0 warnings):
   - `formal/lean/Noetarium/Musicology/HarmonyCounterpoint.lean` — 32 core theorems (`M01`–`M32`).
   - `formal/lean/Noetarium/Philosophy/AestheticJudgment.lean` — 32 core theorems (`A01`–`A32`).
4. **Unified C++/Python API & Interactive Atelier**:
   - `api/cpp/science/aesthesis.hpp`, native C++20 binary `build/aesthesis/aesthesis_engine`, Python client `api/python/science/aesthesis.py` (7/7 SymPy exact parity checks passing), and zero-CDN interactive web instrument `applications/aesthesis/` (port 9290, 6 rooms, Web Audio exact-ratio synthesis, SHA-256 session seal, visually verified in headless Chrome).

## 3. Epistemic Honesty & Verification

- **Grade A (Exact Mathematical / Formal):** Rational rhythm lattices, Tonnetz $D_{12}$ action, 5-limit comma holonomy ratios, Artin braid reduction, VAF objective/subjective acceptance, discrete Hodge orthogonality, and all 64 Lean 4.36.0 theorems.
- **Grade B (Standard Literature Empirical Parameterizations):** Plomp–Levelt / Sethares roughness curve constants ($a = 3.5, b = 5.75$).
- **Grade C (Exploratory Bridge Mappings):** 10-fiber Rosetta expressivity projections of humanities structures in `aesthesis.hpp`.
- **Verification:** 5/5 `musicology` and 3/3 `philosophy` CTest suites pass both standalone and via root `CMakeLists.txt`; 64 Lean theorems verify with 0 errors/warnings; 7/7 SymPy parity checks and `applications/aesthesis/tests/check_server.py` pass 100%.

## 4. Consequences

Musicology and philosophy now span exact pitch, tuning, rhythm, harmony, counterpoint, argument maps, value-based argumentation, and non-scalar aesthetic judgment, wired into root `CMakeLists.txt` (`MUSICOLOGY_CHECKS`, `PHILOSOPHY_CHECKS`) and bridged directly into ADR 0282's Four-Language Rosetta compiler framework.
