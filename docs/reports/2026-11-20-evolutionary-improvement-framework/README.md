# Towards a Non-Equilibrium Evolutionary Agent Ecology for Science Infrastructure under Evidentially and Humanistically Reconstructed World Dynamics

A proposal paper by Wanhong HUANG, circulated to present insights and an initial design and to invite discussion. The framework is at the design stage. Status: `draft`.

- [Read the PDF](report.pdf), built with its LaTeX source [report.tex](report.tex).
- [Edit the manuscript](manuscript/), kept in parts.
- [Inspect sources, scope and verification](SOURCE_RECORD.md).
- [Read the licence](REPORT_LICENCE.md).
- [Reuse the bibliography](refs/references.bib), and [inspect the citation ledger](refs/VERIFICATION_LEDGER.tsv).
- [Inspect the figure inventory and checksums](figures/manifest.json).

## 1. Summary

Recursive self-improvement with language-model agents is studied as a closed loop with a fixed evaluator. The paper formulates a different problem, the improvement of a science infrastructure whose worth is decided by a world outside it that is changing, reflexive and plural in its values, and whose dynamics are reconstructed from evidence that passes through a chain of collection, estimation, representation, interpretation and presentation. It calls the loop *recursion through an environment*. It proposes an ecology in which every evolutionary operation resides in the agents: a ground of invariants, lineages of agents whose machinery of reproduction is one of their own organs, evaluation as interaction, an environment that enters as demand and as records carrying the chain of their witnesses, reconstructions of the world staked as predictions, and people at the boundary as sources, witnesses and stewards, who shape the representation of the world while the evaluation of agents remains among the agents.

It proves nine propositions and four corollaries, reports two minimal numerical models, compares the framework with thirty-six existing systems, and sets out a programme of evaluation, provisions for oversight and a list of open questions. Its origin is the design record `development/ideas/2026-11-19-an-ecology-that-improves-the-infrastructure.md`; its account of evidence and of human participation follows the author's monograph *Humanist Evolutionary Evidence-Based Policymaking and Justice* (DOI 10.17613/t6kkr-mgm86).

## 2. Contents

| Path | What it holds |
|---|---|
| `manuscript/` | The paper in fifteen parts of Pandoc Markdown, joined in name order |
| `figures/` | `make.mjs` draws the fifteen figures as SVG at print size on `lib.mjs`; `render.mjs` makes the PDF and PNG of each; `manifest.json` lists them with checksums |
| `experiments/` | `models.mjs`, the two minimal models; `run.mjs`, which writes `results.json` |
| `refs/` | `references.bib`; `verify.py`, which checks every entry against Crossref, arXiv and Open Library; `VERIFICATION_LEDGER.tsv` |
| `build.ps1`, `crossrefs.lua` | The build: Pandoc, citeproc, a filter for cross-references and tables, XeLaTeX |
| `check.py` | Checks citations, labels and figures before a build |
| `report.tex`, `report.pdf` | The LaTeX source and the PDF, written by the build |

## 3. Build Procedure

On the present Windows and WSL environment, from this folder:

```powershell
node experiments/run.mjs          # the minimal models; writes experiments/results.json (about a minute)
node figures/make.mjs             # the figures, as SVG
node figures/render.mjs           # their PDF and PNG, with headless Chrome and Source Serif 4
python check.py                   # citations, labels, figures
powershell -NoProfile -File .\build.ps1
```

The build uses Pandoc 3, citeproc and XeLaTeX with TeX Gyre Pagella in WSL. Citations are resolved before the filter runs, so that those inside tables are set. Figures are drawn 720 units wide for a text width of 162 mm, so that no lettering is smaller than 7 pt in print; they carry labels and notation only, and what explains them is in their captions. Build intermediates are confined to `.build/`.

`python refs/verify.py` repeats the check of the bibliography. Its requests hold only the DOI, the arXiv identifier, or the title and first author of a cited work.

## 4. Points Awaiting the Author

The [source record](SOURCE_RECORD.md) lists what was verified and what was not, the interpretive decisions taken in drafting, and the points that await the author's confirmation: the title, from which the word "Autonomous" of the author's wording was left out; the licence; the wording of the disclosure of AI assistance; the names of the framework's parts; the use made of the monograph; and the description of the infrastructure.
