# Strategies of Neutrality: A Discussion from a Dynamical Systems Perspective

Academic discussion paper framing neutrality in multilateral conflict-of-interest (COI) systems as an active, far-from-equilibrium dynamical stabilization, generative value-circulation, and systemic risk-management problem, proving ten formal results verified reproducibly in Python.

## Contents

- `paper.tex` — main manuscript (Noetarium academic discussion paper template, TeX Gyre Pagella + unicode-math + natbib).
- `sections/` — modular manuscript sections (`abstract.tex`, `00-front.tex`, `01-introduction.tex` through `09-discussion.tex`, `10-appendix.tex`).
- `figures/` — four standalone TikZ diagrams (`fig1-landscape-hysteresis.tex`, `fig2-coupling-corridor.tex`, `fig3-response-epistemics.tex`, `fig4-generative-fuses.tex`).
- `references.bib` — verified multidisciplinary bibliography.
- `check_models.py` — zero-dependency Python verification suite checking all ten formal results via exact algebra, matrix inversions, RK4 ODE integrations, and Euler--Maruyama SDE checks.
- `build.ps1` — runs `check_models.py`, then compiles via XeLaTeX + BibTeX in WSL and audits the log for missing glyphs, undefined references/citations, and overfull boxes.

## Build & Verify

```powershell
python .\check_models.py
powershell -NoProfile -File .\build.ps1
```
