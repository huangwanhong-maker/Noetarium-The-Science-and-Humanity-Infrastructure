# A Three-Register Operator Formalism for Initial Manifesture Norm Formation

**Author:** Wanhong HUANG (`huangwanhong@serendip.ngo`)

## Overview

This directory contains the complete LaTeX source, reproducible Python verification/figure suite, verified BibTeX database, and compiled PDF for *A Three-Register Operator Formalism for Initial Manifesture Norm Formation*—a formal presentation of the three-register Generative Relational (GR) operator framework over complexed spacetime $\mathcal{K}$.

## Package Layout

- `paper.tex` — Master LaTeX document (Noetarium academic template: `TeX Gyre Pagella` + `TeX Gyre Pagella Math`, `amsthm`, `natbib`).
- `paper.pdf` and `A Three-Register Operator Formalism for Initial Manifesture Norm Formation.pdf` — Compiled manuscript PDF.
- `sections/` — Modular sections (`abstract.tex`, `00-front.tex`, `01-introduction.tex` through `08-empirical-scope-conclusion.tex`, and `appendix-proofs.tex` containing complete proofs of all ten formal results).
- `figures/fig_architecture.tex` — TikZ diagram of the three-register endogenous operator architecture.
- `figures/fig_*.pdf` — Publication figures generated reproducibly by `code/simulate_formalism.py`.
- `code/simulate_formalism.py` — Standalone verification and plotting script auditing Theorems 2–8 and Propositions 1, 9, and 10.
- `data/metrics.json` — Machine-readable audited numerical invariants.
- `references.bib` — 42 verified bibliographic entries (100% cited, 0 BibTeX warnings).
- `build.ps1` — End-to-end build script (runs Python verification + 4-pass WSL `xelatex`/`bibtex` + log warning check).

## Reproducing Verification & PDF Build

From Windows PowerShell (with Python `numpy`/`scipy`/`matplotlib` in workspace `.venv` or PATH, and `xelatex`/`bibtex` installed in WSL):

```powershell
powershell -NoProfile -File .\build.ps1
```
