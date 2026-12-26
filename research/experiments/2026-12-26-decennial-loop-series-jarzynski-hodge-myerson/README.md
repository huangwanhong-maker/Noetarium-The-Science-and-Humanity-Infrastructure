# Decennial 120-Module Capstone: Bethe-Kikuchi Loop Series, Active Fluctuation Theorems, 1-Hodge Traffic Scattering & Myerson Ironing

- **Author:** Wanhong Huang (`huangwanhong@serendip.ngo`)
- **Date:** December 2026
- **License:** CC BY-NC 4.0
- **Scale:** 120 pure header-only C++20 modules (60 Meta + 60 Domain) | 31 pure-`Init` Lean 4.36.0 libraries (**1,070** verified theorems, 0 Mathlib, 0 `sorry`, 0 warnings) | 585 SymPy exact symbolic parity checks | 60 zero-CDN interactive Workbench rooms | 31 ADRs (0294--0324) | 10 Gate-7 certified technical monographs.

## Reproduction

```bash
python3 research/experiments/2026-12-26-decennial-loop-series-jarzynski-hodge-myerson/scripts/build_plates.py
cd research/experiments/2026-12-26-decennial-loop-series-jarzynski-hodge-myerson/paper
lualatex -interaction=nonstopmode manuscript.tex && bibtex manuscript && lualatex -interaction=nonstopmode manuscript.tex && lualatex -interaction=nonstopmode manuscript.tex
cp manuscript.pdf Variational_Loop_Series_Contagion_and_Non_Equilibrium_Scattering_Laws.pdf
python3 research/experiments/2026-12-26-decennial-loop-series-jarzynski-hodge-myerson/scripts/verify_all.py
```
