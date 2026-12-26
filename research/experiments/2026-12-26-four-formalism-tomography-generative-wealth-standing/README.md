# Constructive Four-Formalism Tomography, Generative Wealth Scaffolding, and Partial-Order Epistemic Standing in Economic and Urban Systems

Reproducible research archive for Waves T and U and the 88-module / 770-theorem synthesis.

## Contents

- `paper/manuscript.tex` and `paper/manuscript.pdf`: Classical monochrome academic manuscript (`0/0/0/0/0/0` LuaLaTeX build, Gate-7 visually certified).
- `figures/fig_tikz01.tex` .. `fig_tikz03.tex`: Monochrome TikZ architecture and mechanism diagrams.
- `scripts/build_plates.py`: Regenerates all 4 vector-PDF empirical plates (`figures/fig01_*.pdf` .. `fig04_*.pdf`) and `results/monograph7_metrics_ledger.json` directly from `build/meta-foundations-lab/meta_engine`.
- `scripts/verify_all.py`: Master verification runner certifying all 22 pure-`Init` Lean 4.36.0 libraries (770 theorems), all 425 SymPy symbolic parity checks, all 44 Meta-Foundations Workbench endpoints, and all 7 technical monographs.

## Quick Verification

```bash
python3 scripts/build_plates.py
(cd paper && lualatex -interaction=nonstopmode manuscript.tex && bibtex manuscript && lualatex -interaction=nonstopmode manuscript.tex && lualatex -interaction=nonstopmode manuscript.tex)
python3 scripts/verify_all.py
```
