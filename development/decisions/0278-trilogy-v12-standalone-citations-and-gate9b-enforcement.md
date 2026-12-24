# ADR 0278: Standalone Scholarly Citation Hygiene (v1.2) Across the Geometry-Information, Crystalline Stabilizer, and Symphonic Performance Crystal Manuscripts and Permanent Gate 9b Enforcement

- **Status:** Accepted and Sealed (`2026-12-24`)
- **Scope:** Three manuscripts upgraded to `v1.2` (`TRJ-0419`, `TRJ-0420`, `TRJ-0421`, superseding `TRJ-0416`, `TRJ-0417`, `TRJ-0418`) plus workspace publication gate `.agents/skills/publishable-paper-checklist/`

## Context

During editorial review of the abstract for *Multi-Phase Choral-Symphonic Dynamics and Performance Crystals*, the author identified non-standard internal series-number self-citations such as `(Monograph XII)` and `(Monograph XIII)` inside the abstract, as well as residual internal numbering labels (`Monograph I..XIV`, `M-I..M-XIV`, `Twelve-/Thirteen-/Fourteen-Monograph`, `(Monograph I..XIII)` BibTeX suffixes, and parenthetical Roman series headers `(XIII)`/`(XIV)`) across the three closely related manuscripts. Standard peer-reviewed academic monographs and journal articles require self-contained, citation-free abstracts and standard author-year bibliographic citations (`\citep{...}` / `\citet{...}`) with clean standalone preprint titles rather than internal series numbers.

## Decision

1. **Permanent Workspace Gate 9b Enforcement:** Updated `.agents/skills/publishable-paper-checklist/SKILL.md` and `.agents/skills/publishable-paper-checklist/scripts/audit_paper.py` with hard **Gate 9b (`gate9_series_hard`)**, automatically blocking internal series-number labels (`Monograph I..XIV`, `M-I..M-XV`, `Ten..Fifteen-Monograph`, parenthetical high Roman series tags `(VIII..XV)` excluding single-letter variable `(X)`), `\cite` commands inside `\begin{abstract}...\end{abstract}`, and `(Monograph ...)` or `number = {Monograph ...}` metadata in `.bib` files. Enabled native Linux `pdftotext` inside `audit_paper.py` so Gate 4 PDF density and Gate 8 frontmatter checks run natively alongside Gate 9b.
2. **Standalone Citation Cleanup Across All Three `v1.2` Manuscripts:**
   - Rewrote abstracts in the crystalline stabilizer and symphonic performance crystal papers to be 100% standalone and citation-free (matching the geometry-information translation manuscript).
   - Replaced all internal series-number prose, captions, table entries, and headers (`Monograph I..XIV`, `M-I..M-XIV`, `(XIII)/(XIV)`, `trilogy`) across all generators, section files, and `manuscript.tex` with domain-descriptive scholarly phrasing and standard author-year BibTeX citations.
   - Regenerated milestone figures (`fig_07`) across all three papers using explicit domain labels (`Textile`, `Couture`, `Fractal`, `Poem-M`, `Poem-D`, `EEG-1`, `EEG-N`, `Braids`, `Protein`, `Grammar`, `Mol-Mus`, `Geo-Info`, `Crystals`, `Symphony`) and updated architecture figures (`fig_01`) in the second and third manuscripts.
   - Stripped all `(Monograph I..XIII)` title suffixes and `number = {Monograph ...}` fields from all three `references.bib` files, standardized `institution = {Independent Research Preprint}`, and protected proper-noun and acronym capitalization (`{Fock}`, `{EEG}`, `{Kuramoto}--{Higgs}`, `{Hodge}--{Fisher}`).
   - Removed a stale `v1.0` shorter-named duplicate PDF from `paper-geometry-information-translation-dynamics/` so each paper folder contains strictly two byte-identical PDFs (`manuscript.pdf` and its canonical titled PDF).
   - Left all `895` zero-`sorryAx` Lean 4.36.0 theorems, all `2x` bit-exact C++20/Python derived JSON artifacts, and all `24/24` studio FluidR3 WAV recordings cryptographically untouched.

## Certified v1.2 Sealing Summary

| Manuscript | Pages | Words | Bytes | BibTeX | Log | Hard Fails | Gate 9b | 3-Pass PDF SHA-256 | Trajectory |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :--- | :---: |
| Geometry-Information Translation (`v1.2`) | 76 | 43,322 | 1,806,874 | 56/56 | 0/0/0/0/0/0 | 0 | 0 | `4d6e8cb0c71b7efe7fb9ed573c05e004fbd4ca1c9d681c220b71e8aadef148de` | `TRJ-0419` |
| Crystalline Stabilizers (`v1.2`) | 71 | 37,868 | 1,711,340 | 44/44 | 0/0/0/0/0/0 | 0 | 0 | `d2ba65b3b2690d06ef7faab050ba140d44b720b4993146655b34190978ef4540` | `TRJ-0420` |
| Performance Crystals (`v1.2`) | 70 | 36,769 | 2,187,691 | 39/39 | 0/0/0/0/0/0 | 0 | 0 | `a9796767149a8110dd7bf8d9a7e412792da0465be849a4b41dc8fdfd1c23a1d9` | `TRJ-0421` |

## Verification

- **Automated Audit (`audit_paper.py`):** `0` hard failures, `0` advisories, `0` Gate 9b hits, `0` sparse pages (`< 1200` chars), `0/0/0/0/0/0` LuaLaTeX logs, and Gate 8 `CC BY-NC 4.0` + AI Disclosure `OK` across all three manuscripts.
- **Subagent-Isolated Gate 7 Visual QA (150 DPI):** Inspected `26` pages across the initial `v1.2` pass (`9` + `8` + `9`), caught and resolved the Table 2 `(XIII)/(XIV)` header leak in the third paper plus BibTeX acronym capitalization across all three bibliographies, and verified `4/4` `PASS` in the subsequent delta visual QA pass with zero defects before terminating all QA subagents and purging `/tmp/qa_*`.
