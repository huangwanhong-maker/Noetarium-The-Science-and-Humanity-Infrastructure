# Aesthesis (*αἴσθησις*): The Atelier of Form, Harmony, and Reflective Judgment

*Status: draft (2026-12-25; [ADR 0283](../../development/decisions/0283-musicology-harmony-rhythm-counterpoint-philosophy-aesthetics-and-aesthesis.md)).* A research, learning, and artistic instrument composing the `musicology` domain (`pitch`, `tuning`, `rhythm`, `harmony`, `counterpoint`), the `philosophy` domain (`arguments`, `values`, `aesthetics`), and `kategoria::rosetta` (the Four Universal Common Languages and `MCF-IR^open`, ADR 0282) through a compiled native C++20 engine and live exact-ratio Web Audio synthesis.

## 1. Six Synchronized Rooms

1. **Tonnetz & Comma Holonomy:** Interactive Neo-Riemannian 2-complex torus ($V = 12, E = 36, F = 24, \chi = 0$), exact universal-cover lifts onto the 5-limit prime-exponent lattice $\mathbb{Z}^3$ exposing Lesser Diesis ($128/125$), Greater Diesis ($648/625$), Syntonic Comma ($81/80$), and Pythagorean Comma ($531441/524288$) holonomy, Tymoczko voice-leading orbifold distances, and side-by-side exact-ratio Web Audio audition.
2. **Roughness & Historical Tunings:** Plomp–Levelt / Sethares sensory dissonance spectra over all fourteen built-in historical and microtonal tunings (Pythagorean, *Sanfen Sunyi* 12-lü, Quarter-Comma Meantone, 5-Limit Just, Werckmeister III, Vallotti, al-Urmawī 17-step, 12/19/31/53-EDO) with clickable dyad audition.
3. **Euclidean Polyrhythm & Cyclic Phase Lattice:** Concentric geometric polygons on $S^1$ for cross-cultural Euclidean timelines (*Bembé*, *Aksak*, *Tresillo*, *Cinquillo*, *Bossa-Nova*, *Ruchenitsa*), exact rational LCM phase-coincidence timelines, Longuet-Higgins & Lee syncopation, and live Web Audio playback.
4. **Counterpoint & Contrapuntal Braids:** Formal Fux/Palestrina first-species counterpoint verification paired with live Artin braid extraction onto `morphe::algebra::Braid` (smooth Bezier crossing diagrams, Dehornoy handle reduction, writhe, and strand permutation).
5. **Four-Language Rosetta Loom (`MCF-IR^open`):** Interactive 10-fiber Rosetta polar loom spanning 8 musical/humanistic systems and all 24 scientific benchmarks from ADR 0282, demonstrating exact zero transit amplification and zero triangle 2-cocycle uniquely under `MCF-IR^open`.
6. **Reflective Aesthetic Judgment & Human–AI Alignment Chamber:** Non-scalar 5-register Pareto frontier, interactive pairwise relational tasting matrix decomposed live via exact discrete Helmholtz–Hodge theory (transitive potential vs. irreducible Condorcet curl), Three-Step Aesthetic Quotient residue entropies, Bench-Capon Value-Based Argumentation audience flips, cross-judge alignment diagnostics against Antigravity's explicitly declared Grade C profile, and SHA-256 sealed session export.

## 2. Running Locally

```bash
python3 applications/aesthesis/serve.py --open
```

The server automatically builds the native C++20 engine (`build/aesthesis/aesthesis_engine`) with `-std=c++20 -O3 -Wall -Wextra -Wpedantic -Werror` if needed and serves the atelier at `http://127.0.0.1:9290/`.

## 3. Checks

```bash
python3 applications/aesthesis/tests/check_server.py
```
