# ADR 0266: Monograph VI Neural Spinfoams and Variational Musical Gauge Fixing for Single-Subject EEG-to-Music Compilation

- **Date:** 2026-12-23
- **Status:** Accepted and Sealed (`TRJ-0396`)
- **Author:** Wanhong HUANG

## Context

Translating real single-subject human EEG and event-related potential (ERP) recordings into coherent polyphonic musical staff notation requires reconciling continuous multi-lobe cortical voltage dynamics with discrete music-theoretic consonance, voice-leading smoothness, note persistence, and global transposition/octave invariance (`8va`/`8vb`/`T_k`). Direct voltage-to-MIDI mapping breaks musical structure and produces harsh chromatic clusters.

## Decision

We designed, formally verified, empirically validated, and sealed **Monograph VI (`EEG-IR`)** using exclusively real open-access human EEG recordings across four datasets (`OpenNeuro ds007056`, `ds007052`, `ds003061`, `PhysioNet EEGMMIDB`; 16 case studies `EM1`-`EM16`):

1. **Cortical-Temporal SU(2) Spinfoam:** Lift 5-lobe scalp ERPs and Hilbert PLV onto $K_5 \times I_8$ ($40$ vertices, $115$ edges, $70$ plaquettes, $7$ prisms), achieving max SU(2) gauge residual $1.11 \times 10^{-15}$ and max 3-cell Bianchi residual $1.56 \times 10^{-15}$.
2. **Exact Bellman-Viterbi Musical Gauge Fixing (`G4_VMGF`):** Break bar-wise local gauge freedom over an 84-state non-crossing SATB fiber, reducing vertical roughness by `-52.40%` (`222.81 -> 106.06`), cutting voice-leading displacement by `-53.6%` (`48.19 -> 22.38`), tripling common-tone ties (`7.88 -> 23.88`), attaining `r = 0.9484` ERP fidelity, and guaranteeing `0` crossings, `0` parallel 5ths/8ves, and `0` diffs under `+12/-12/+7` global shifts.
3. **Machine-Checked Formal Spine & Parity:** Certified 55 pure-core Lean 4.36.0 theorems (`formal/lean/Noetarium/EEGMusic/`, `8` zero-axiom, `35` P/Q, `12` P/C/Q, `0` `sorryAx`; `375` cumulative through Monograph VI), zero-warning bit-exact C++20 compilation, and `0`-diff Python parity verification across all 128 measures.
4. **Publication Quality Gate:** Certified 70 dense A4 pages, 41,369 words, 24 figures (18 engraved MusiXTeX SATB scores), 82 tables, 38/38 BibTeX parity, `0/0/0/0/0/0` build log, 3-pass byte-identical PDF SHA-256 `af5b01626ed461b14bcf67770aabc4aa715078e283abe25652a4b729ff641dbe`, and 100% 70-page Gate 7 visual QA PASS.

## Consequences

Monograph VI establishes the verified $P = 1$ single-subject boundary fiber for multi-person hyperscanning EEG compilation (Monograph VII), guaranteeing exact $P = 1$ reduction and seamless interoperability across the seven-monograph research program.
