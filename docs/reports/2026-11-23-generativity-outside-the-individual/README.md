# The Prolongation of Generativity

*The Prolongation of Generativity through External Carriers and Adaptive Power in Projects: Insights for Evolutionary Frameworks*,
a proposal paper by Wanhong HUANG, in draft (23 November 2026), companion to *Generative Grammar Representations for Autonomous Evolutionary Algorithms in Large-Scale Projects*.

Living things prolong their generativity through heritable material, and also through materials outside and beyond
any one of them: traces and archives that others read again, environments that a lineage builds and bequeaths,
partners maintained across generations, dormant stages revived later, and experience shared while work is done. The
paper reads evolution as the prolongation of generativity and carries these mechanisms into the evolution of projects
made by people and language-model agents. It sets out five carriers after the author's distinctions of archival
representation (static records, generators, shared workspaces, shared experience, maintained partners) and states a
formal model of an ecosystem of populations whose practices are strictly local languages, whose lineages hold weighted
grammars, and whose relations of power, budget, access, trust and dependence adapt. Five propositions are proved: the
lifetime that an exterior carrier gives a production; transfer by records and by evaluations, and the common frame
that shared refusals need; what a commons carries under concentrated evaluation; the lock-in of recognition-following
power; and the dominance that undermines itself through a starved partner. It states the archive these carriers need.
A simulation of five populations through a change of their practices and its return compares seven arms of carriers
and ten regimes of relations over forty seeds, every difference tested across them, and orders the regimes by
dominance on four measures; the order falls into six tiers.

The idea and its direction are the author's; the typology, the formal model, the prototypes and the draft are the
assistant's proposal (Appendix C of the paper). Until the author reads the paper, restates what is to be kept and
declines the rest, it has the standing of a proposal.

## Contents

| Path | What it holds |
|---|---|
| `paper.tex`, `sections/00-front.tex` to `sections/08-appendices.tex` | The paper: a front note on one page, seven sections with the conclusion, and three appendices (39 pages, eight figures, eight tables) |
| `numbers.py`, `numbers.tex`, `figures/` | Every reported number and the data of the charts, of two tables and of the order of the regimes, written from the prototypes' results, with the main statements made in words held to them by signed-rank tests across seeds |
| `check.py` | Checks values, citations, figures and labels before a build |
| `references.bib` | The bibliography, 132 entries, each verified by its identifier in the survey (assembled by `make_bib.py` from the three parts of the survey and entries written by hand) |
| `build.ps1` | Builds `paper.pdf` and `The Prolongation of Generativity.pdf` with XeLaTeX and BibTeX in WSL |
| `REPORT_LICENCE.md` | The licence of the paper |

The prototypes, their results, the survey in three parts, the examination for error and the design record are in
`development/ideas/2026-11-23-generativity-outside-the-individual/` and
`development/ideas/2026-11-23-generativity-outside-the-individual.md`.

## Build

```
powershell -NoProfile -File .\build.ps1
```

## Open Matters

- The author's reading of the typology, the formal model, the propositions and the claims of novelty.
- An independent examination for error found 59 matters (the simulation's dependence on Python's hash secret among
  them); its findings and their corrections are recorded in the design folder's `examination-1.md`.
- Practices and their changes drawn from real projects; readers of archives that weigh records by the conditions they
  were made under; shared experience across populations; generators induced by the companion paper's methods;
  institutions of review in place of the model's fixed rules.
