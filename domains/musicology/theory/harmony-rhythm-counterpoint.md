# Harmony, Rhythm & Counterpoint: Exact Arithmetic, Holonomy & Artin Braids

*Theory note for [`domains/musicology`](../README.md) (`musicology::rhythm`, `musicology::harmony`, `musicology::counterpoint`). Verified numerically by five C++20 suites and formally proved in [`formal/lean/Noetarium/Musicology/HarmonyCounterpoint.lean`](../../../formal/lean/Noetarium/Musicology/HarmonyCounterpoint.lean) (`M01`–`M32`).*

## 1. Exact Rational Rhythm & Euclidean Maximally Even Cycles (`musicology::rhythm`)

- **Exact `morphe::arithmetic::Rational` Metric Lattices:** Every duration and polyrhythmic subdivision is computed in exact rational arithmetic (zero floating-point beat drift), recovering exact LCM phase return periods for arbitrary cross-rhythms ($p:q$).
- **Bjorklund / Euclidean Rhythms $E(k, n)$:** Distributes $k$ onsets across $n$ pulses with maximal evenness (Toussaint 2005), reproducing canonical cross-cultural timelines ($E(3,8)$ tresillo, $E(5,8)$ cinquillo, $E(5,16)$ bossa nova, $E(7,12)$ West African bell), accompanied by chord-distance evenness, Longuet-Higgins & Lee (1984) syncopation, and inter-onset interval (IOI) Shannon entropy.

## 2. Psychoacoustic Roughness, Neo-Riemannian Tonnetz & Comma Holonomy (`musicology::harmony`)

- **Plomp–Levelt (1965) / Sethares (1993) Sensory Roughness:** Evaluates critical-bandwidth dissonance over arbitrary harmonic/inharmonic spectra and arbitrary tuning systems from `musicology::tuning`, verifying exact zero roughness on single-partial unison and smooth minima at pure frequency ratios ($3/2$, $4/3$, $5/4$).
- **Neo-Riemannian Tonnetz 2-Complex Torus ($\chi = V - E + F = 12 - 36 + 24 = 0$):** Implements the $P, L, R$ involutions generating the dihedral group $D_{12}$ (`M01`–`M16`).
- **5-Limit Universal-Cover Comma Holonomy:** Lifting closed 12-TET PLR cycles to exact 5-limit prime-exponent coordinates $(e_2, e_3, e_5) \in \mathbb{Z}^3$ reveals exact non-trivial $U(1)$ holonomy loops (`M17`–`M24`):
  - Coltrane hexatonic $(PL)^3$: **Lesser Diesis** $128/125$ ($+41.06\text{ cents}$),
  - Octatonic $(PR)^4$: **Greater Diesis** $648/625$ ($+62.57\text{ cents}$),
  - Mediants $(LR)^4 PL$: **Syntonic Comma** $81/80$ ($+21.51\text{ cents}$),
  - Circle of fifths: **Pythagorean Comma** $531441/524288$ ($+23.46\text{ cents}$).
- **Tymoczko Voice-Leading Orbifold $\mathbb{T}^n / S_n$:** Computes exact minimal $L_1$ and $L_2$ permutation-invariant voice-leading distances between pitch-class multisets.

## 3. First-Species Counterpoint & Polyphonic Artin Braids (`musicology::counterpoint`)

- **Fux / Palestrina First-Species Verification:** Certifies consonance inventory, opening/closing perfect cadences, forbidden parallel/direct fifths and octaves, melodic leap constraints, and contrary/stepwise motion ratios.
- **Voice-Crossing Braid Extraction onto `morphe::algebra::Braid`:** Extracts chronological voice crossings as Artin braid words $\sigma_i^{\pm 1}$, applies Dehornoy handle reduction to detect trivial vs. genuinely knotted polyphonic braids, computes exact writhe and induced strand permutation, and proves braid-invariant parity (`M25`–`M32`).
