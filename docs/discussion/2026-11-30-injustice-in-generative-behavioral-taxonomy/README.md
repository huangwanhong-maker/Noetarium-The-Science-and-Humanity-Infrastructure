# Injustice in a Generative Behavioral Taxonomy

Academic discussion paper developing a three-coordinate generative behavioral taxonomy ($\mathcal{G}_\sigma^+$, $\llbracket C \rrbracket_{\sigma,s}$, $\mathbf{Traj}$) and proving ten structural results on epistemic, combinatorial, procedural, and causal injustice.

## Contents

- `paper.tex` — main manuscript (Noetarium academic discussion paper template, TeX Gyre Pagella + unicode-math + natbib).
- `sections/` — modular manuscript sections (`abstract.tex`, `00-front.tex`, `01-introduction.tex` through `09-discussion.tex`, `10-appendix.tex`).
- `figures/` — four standalone TikZ diagrams (`fig1-generative-slice.tex` through `fig4-power-poset.tex`).
- `references.bib` — verified bibliography.
- `check_models.py` — zero-dependency Python verification suite checking all finite formal witnesses, exact rational calculations, hitting-time bounds, and Koinonia archival counts.
- `build.ps1` — runs `check_models.py`, then compiles via XeLaTeX + BibTeX in WSL and audits the log for missing glyphs, undefined references, and overfull boxes.

## Build & Verify

```powershell
python .\check_models.py
powershell -NoProfile -File .\build.ps1
```
