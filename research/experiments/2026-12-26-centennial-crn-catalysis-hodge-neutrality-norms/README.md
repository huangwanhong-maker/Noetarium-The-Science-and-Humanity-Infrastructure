# Reaction-Network Catalysis and Dynamical Institutional Neutrality Across Compositional Economic and Urban Systems

Centennial reproducible research archive for Waves V through Y and the 104-module / 910-theorem / 505-SymPy / 52-room synthesis.

## Contents

- `paper/manuscript.tex` and `paper/manuscript.pdf`: Classical monochrome academic manuscript (`0/0/0/0/0/0` LuaLaTeX build, Gate-7 visually certified).
- `figures/fig_tikz01.tex` .. `fig_tikz03.tex`: Monochrome TikZ architecture and mechanism diagrams.
- `scripts/build_plates.py`: Regenerates all 4 vector-PDF empirical plates (`figures/fig01_*.pdf` .. `fig04_*.pdf`) and `results/monograph8_metrics_ledger.json` directly from `build/meta-foundations-lab/meta_engine`.
- `scripts/verify_all.py`: Centennial master verification runner certifying all 26 pure-`Init` Lean 4.36.0 libraries (910 theorems), all 505 SymPy symbolic parity checks, all 52 Meta-Foundations Workbench endpoints, and all 8 technical monographs.

## Quick Verification

```bash
python3 scripts/build_plates.py
(cd paper && lualatex -interaction=nonstopmode manuscript.tex && bibtex manuscript && lualatex -interaction=nonstopmode manuscript.tex && lualatex -interaction=nonstopmode manuscript.tex)
python3 scripts/verify_all.py
```
