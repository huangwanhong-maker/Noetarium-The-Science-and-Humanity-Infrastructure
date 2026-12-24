# Towards a Generative Ecology of Projects

A proposal paper by Wanhong HUANG: a universal evolutionary framework for the continuing improvement of a body of work by language-model agents. Status: `draft`, prepared on 21 November 2026 for the author's reading. The title is a proposal, and the text awaits the author's reading and approval.

- [Read the PDF](paper.pdf), built from its LaTeX source [paper.tex](paper.tex) and the parts under [sections/](sections/).
- The paper is written directly in LaTeX, with no Markdown manuscript behind it.

## 1. Summary

The paper generalises the design of the earlier proposal paper (`../2026-11-20-evolutionary-improvement-framework/`) from one science infrastructure to any project. It states a framework in three layers (an invariant ground, a site declared by people, and the evolving layer), adds four ideas (the genome and body of a unit, the focus, rungs of mechanism, acts reserved to persons), proves three results with a model of renewal through a model, and reports four prototypes, three case studies on real material and four readings of the records for error. Its source is the design recorded under `development/ideas/2026-11-20-a-generative-ecology-of-projects/`, where the survey, the programs and every result are kept.

The fourth reading was of this paper and of its companion on the debt of generativity (`../2026-11-21-debt-of-generativity/`). Its two readers reported 33 distinct errors, all confirmed at their sources, of which 13 lay in the design record; the gravest was a faulty measure of the change of a text in the first prototype. The design record and both papers are corrected, and Section 7.3 of the paper reports each reading.

## 2. Contents

| Path | Contents |
|---|---|
| `paper.tex`, `sections/` | The paper: preamble, title and abstract; a front note on one page (Proposal Paper Note, Conditions Of Use, Notice, Disclosure Of AI Assistance); eight sections; five appendices |
| `numbers.py`, `numbers.tex` | Every number of the paper that reports a result, computed from the results kept in the design folder and set in the text by `\val{key}` |
| `references.bib` | The bibliography, 102 entries: records fetched by DOI or arXiv identifier, entries of the earlier paper's verified bibliography, and entries written by hand |
| `figures/` | Copies, as PDF, of the nine figures drawn for the design |
| `check.py` | Checks before a build that every value, citation, figure and label resolves |
| `build.ps1` | The build: `numbers.py`, `check.py`, then XeLaTeX and BibTeX in WSL |
| `paper.pdf` | The built paper, 47 pages, with a copy under its title |

## 3. Build Procedure

On the present Windows and WSL environment, from this folder:

```powershell
powershell -NoProfile -File .\build.ps1
```

The build stops when a value used in the text is missing from `numbers.tex`, so that every number of the paper rests on the results. To change a figure, change it in the design folder's `publication/` and copy its PDF here.

## 4. Conventions of the Text

The text follows three rules that the author set on 21 November 2026. Titles, headings, captions, table headers and figure labels are declarative noun phrases, free of question forms. Statements are made affirmatively wherever accuracy allows, in place of constructions such as "not … but", "rather than", "is … not" and "no …". The text holds no em dash.

## 5. Open Matters

- The author's reading and approval of the text, and the title.
- The names of the framework (generative ecology, site, genome and body of a unit, rung, seat), which are working names.

- Every statement about a cited work was checked against the work on 22 November 2026, by sessions of the same model (full text where open, otherwise abstract or published summary): of 113 works cited by the two papers, 96 support the statements as written, 16 statements were narrowed in the text, and one primer (Sniegowski and Murphy 2006) could not be read and is worth a check by hand.

- The commitment of the package: report packages under `docs/reports/` have so far been kept out of the repository's history.
