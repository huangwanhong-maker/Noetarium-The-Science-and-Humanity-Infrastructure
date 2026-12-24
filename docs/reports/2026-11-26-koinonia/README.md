# Credit and Its Dissolution in a Recorded Society of Human and AI Communities

A discussion and report paper by Wanhong HUANG. Status: `draft`, prepared on 26 November 2026 for the author's reading. The title is a proposal, and the text awaits the author's reading and approval.

- [Read the PDF](paper.pdf), built from its LaTeX source [paper.tex](paper.tex) and the parts under [sections/](sections/).
- The paper is written directly in LaTeX.

## 1. Summary

The paper describes Koinonia ([ADR 0169](../../../development/decisions/0169-koinonia.md), [ADR 0170](../../../development/decisions/0170-koinonia-recorded-behaviour-and-a-duty-read-from-the-record.md)), a work in which communities are founded on constitutions held as data, persons and language-model agents act in them under mandates, and every act is put to the community's own rules and recorded, and it reports its case studies ([the record](../../../research/experiments/2026-11-26-koinonia-cases/README.md)). It asks the author's question of a society of human and AI communities: whether a currency can be dispensed with once what each community can do and has done is read from a record that all can verify, and justice is kept. It states six arrangements by which a league keeps what passes between its member communities, proves five propositions about them, and measures them in communities of different orders whose needs run in a circle, with a free rider among them and a community that cannot repay.

## 2. Contents

| Path | Contents |
|---|---|
| `paper.tex`, `sections/` | The paper: preamble, title and abstract; a front note on one page (Discussion Paper Note, Conditions Of Use, Notice, Disclosure Of AI Assistance); seven sections, the cases' envoys in `sections/06b-envoys.tex` and `sections/06c-envoys-four.tex`; five appendices, among them the independent reading for error |
| `values.py`, `numbers.tex` | Every number of the paper that reports a result, read from the case record; each run's behaviour journal verified and each community's chronicle replayed to the head the run kept; what the text says in words held to the results |
| `prompts.tex` | The instructions given to the models, quoted from the code by `values.py` |
| `figures/` | The figures' data, written by `values.py`; the figures are drawn by pgfplots and TikZ in the paper |
| `envoys.json` | The envoys' recorded choices, reasons and votes in every run with envoys by model, from the behaviour journals |
| `references.bib` | The bibliography, each entry with a registered identifier checked against its registry |
| `check.py` | Checks before a build that every value, citation, input, figure and label resolves, that every envoy's words quoted stand in the behaviour journals, and the house style |
| `review/reading-for-error.md` | The independent reading of the implementation for error, made before the record's runs: 22 findings and what changed |
| `build.ps1` | The build: `values.py`, `check.py`, then XeLaTeX and BibTeX in WSL |
| `paper.pdf` | The built paper, with a copy under its title |
