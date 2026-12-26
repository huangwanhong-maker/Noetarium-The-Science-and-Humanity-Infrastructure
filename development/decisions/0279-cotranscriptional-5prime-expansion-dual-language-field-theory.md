# ADR 0279: Dual-Language and Field-Theoretic Infrastructure for Cotranscriptional mRNA 5' Expansion

- **Status:** Accepted and Sealed (`2026-12-25`)
- **Date:** 2026-12-25
- **Decided by:** Wanhong Huang (with Antigravity verification workflow)
- **Scope:**
  - Native C++20 library header: `domains/genomics/regulation/include/genomics/regulation/five_prime_expansion.hpp`
  - Native Lean 4.36.0 proof module: `formal/lean/Noetarium/Genomics/FivePrimeExpansion.lean`
  - Inquiry hub: `knowlege-dissimulation-space/01-inquiries/2026-12-mrna-5prime-expansion-dual-language-field-theory/`
  - Sealed academic monograph: `knowlege-dissimulation-space/02-proposals-and-reports/paper-mrna-5prime-expansion-dual-language-field-theory/`
  - Trajectory ledger entry: `TRJ-0424`

## 1. Context

On December 17, 2026, Liu et al. (*Science* 394(6830): `eaef0738`, DOI `10.1126/science.aef0738`, PMID `43204700`) reported that eukaryotic messenger RNAs undergo cotranscriptional 5' nucleotide additions (5' expansion) of uridines or adenosines at short U/A-tract transcription start sites in response to intracellular UTP fluctuations, rescuing otherwise abortive nascent transcripts and elevating gene expression across thousands of conserved genes.

Explaining this mechanism coherently within our research workspace required uniting both overarching mathematical common languages developed across prior studies: (1) the **Self-Evolving Formal Language** formalism (metabolically parameterized slippage grammars, monoid quotients for RNA-seq soft-clipping erasure, SMMG cap-proximal 5' TOP motif rewriting, and OpenCIC reading-frame safety guards) and (2) the **Field-Theoretic and Complex-Geometry** formalism (initiation cellular two-complexes, Sugimoto RNA:DNA hybrid stability, discrete gauge holonomy, Hodge gradient-curl decomposition, Fock/Doi-Peliti renewal ladders, Hodge-Fisher sensing metrics, and Thermodynamic Uncertainty Relation dissipation floors).

## 2. Decision

1. **Native Pure C++20 Genomics Regulation Header (`genomics::regulation`):** Added zero-I/O pure-math header `domains/genomics/regulation/include/genomics/regulation/five_prime_expansion.hpp` providing:
   - Exact Sugimoto et al. (1995) 16-dinucleotide RNA:DNA hybrid free-energy evaluation (`sugimoto_rna_dna_dG37`, exhaustive 256-tetramer screening, 6-mer initiation motifs).
   - Closed-form four-state initiation two-complex absorbing renewal solver (`solve_two_complex_initiation`), discrete Hodge gradient-curl decomposition, plaquette gauge holonomy, Fisher sensitivity, and Barato-Seifert TUR ratio.
   - Exact analytical Sign-Reversal phase-diagram engine (`evaluate_sign_reversal_profile`) unifying bacterial *pyrBI* repression ($\Delta q < 0$) and eukaryotic 5' rescue ($\Delta q > 0$).
   - Exact Shannon mutual-information soft-clipping erasure evaluator (`evaluate_soft_clip_erasure`) and coupled ribosomal-UTP autocatalytic RK4 ODE solver (`sweep_dhodh_autocatalytic`) for pharmacological DHODH inhibition and exogenous uridine salvage.
2. **Native Lean 4.36.0 Proof Module (`Noetarium.Genomics.FivePrimeExpansion`):** Added standalone pure `Init`-core formalization `formal/lean/Noetarium/Genomics/FivePrimeExpansion.lean` (mirrored verbatim in the publication's `formal/Verify.lean`) proving `30` core numbered theorems (`T01` through `T30`) plus `7` supporting structural lemmas (`37` total declarations) with zero Mathlib dependencies, zero warnings, zero `sorry`, and zero custom axioms. The formalization establishes exact bidirectional isomorphism on macroscopic pumping/sensing observables (`T28`) together with irreducible Obstruction I (non-commuting mixed U/A braid collapse, `T29`) and Obstruction II (unweighted symbolic degeneracy of opposite-sign metabolic polarity, `T30`).
3. **Cross-Kingdom Real-Genome Audit and Monograph Sealing:** Grounded the framework across ten case studies using public checksum-verified molecular archives (*E. coli* K-12 Cappable-seq `n = 16,359`, *S. cerevisiae* DREAM `n = 71,103` + EPDnew `n = 5,117`, *H. sapiens* GRCh38 Chr21-22 EPDnew `n = 1,054` vs. canonical human ribosomal/translation promoters `n = 133` total / `83` primary / `32` multi-promoter isoform switches) while enforcing strict provenance boundaries on the paywalled target full text.

## 3. Verification and Sealing Summary

| Layer | Artifact | Verified Metric |
| :--- | :--- | :--- |
| Primary Bibliographic Check | PubMed `43204700` / Crossref `10.1126/science.aef0738` | Exact 12-author metadata and verbatim abstract verified live |
| Lean 4.36.0 Formal Proofs | `formal/lean/Noetarium/Genomics/FivePrimeExpansion.lean` | `37` declarations (`30` core theorems), `0` errors, `0` warnings, `0` `sorry` |
| Pure C++20 Engine | `domains/genomics/regulation/include/genomics/regulation/five_prime_expansion.hpp` | `-Wall -Wextra -Wpedantic -Werror` clean, `0` NaN/Inf, `2x` SHA-256 `a7069584...` |
| SymPy 1.13.3 Parity | `scripts/run_empirical_and_parity.py` | `4/4` exact symbolic zeros, max C++/Python diff `4.44e-16`, SHA-256 `c4049276...` |
| Monograph PDF (`CC BY-NC 4.0`) | `manuscript.pdf` & canonical titled PDF copy | `40` dense A4 pages, `22,697` words, `863,579` bytes, `48/48` BibTeX, `0/0/0/0/0/0` log, 3-pass SHA-256 `3a1b2b04b961672827934378c4d87ab9739b6c7b43a3b1bf797956485540f643` |
| Release Gates & Visual QA | `audit_paper.py`, `audit_prose_strict.py`, Gate 7 150-DPI QA | `0` hard failures, `0` advisories, `0` strict prose flags, `26`-page + `19`-page v2 + `5`-page v3 Gate 7 `PASS` (`0` defects) |

## 4. Consequences

- Reusable biophysical energetics, nonequilibrium two-complex renewal, and coupled pyrimidine-ribosome ODE algorithms live natively under `domains/genomics/regulation/` for downstream genomic and pharmacological inquiries.
- Mechanized dual-language obstruction proofs (`T28` through `T30`) provide reusable algebraic templates for future inquiries bridging self-evolving formal grammars and discrete nonequilibrium field theories.
