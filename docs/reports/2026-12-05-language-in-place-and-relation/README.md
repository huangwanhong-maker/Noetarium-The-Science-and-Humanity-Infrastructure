# Language in Place and Relation: A Generative Relational Multimodal Corpus of Languages in the City

A research paper by Wanhong HUANG. Status: `draft`, prepared on 5 December 2026 for the author's reading. The title is the author's, chosen on 6 December 2026, when the abstract was shortened to stand on one page with the keywords; the rest of the text awaits the author's reading and approval.

- [Read the PDF](paper.pdf), built from its LaTeX source [paper.tex](paper.tex) and the parts under [sections/](sections/).
- The paper is written directly in LaTeX. Its text is under CC BY-NC 4.0 ([REPORT_LICENCE.md](REPORT_LICENCE.md)).

## 1. Summary

When a visitor says "I love this art" beside a statue, the utterance happened at a place and a time, it attests a relation between its speaker and a particular work, and a sentence like it could have been made. The paper argues that a corpus of urban language keeps all three only if it reads relations from testimony and never stores them.

The corpus is read in the three registers of the author's Generative Relational framework. Items and materials are manifest. The relations items attest are relational. Persons, works, places and languages are ontological, referred to and never established.

The paper proves the reading's main properties:
- it is causal in valid time;
- it is piecewise constant, with spans computed exactly;
- it is defeasible as evidence is admitted;
- nothing made or proposed by a model establishes a relation.

It also proves that access by protocol and consent gives each reader a view that grows with the reader.

The same corpus reads made languages, each sentence fixed by its grammar's digest and a seed. Two further results concern standard methods. A silent catalogue bounds a language's visibility on signs without lowering it, and a turning series of census shares lies on no path of the standard model of language shift. A third concerns relational events: the dyadic model is inconsistent when actors act first, and the actor-conditioned model is not.

The study is made on public records of Melbourne and an invented layer that says so in every part. It is drawn by Glossotheca. The paper reports the errors found while building, each a point where the form of a record, or its silence, had been read as a fact about the world, and closes with a philosophical discussion of the corpus as an archive of testimony.

The study's record is [research/experiments/2026-12-05-language-in-place-and-relation](../../../research/experiments/2026-12-05-language-in-place-and-relation/README.md). The decision is [ADR 0215](../../../development/decisions/0215-language-in-place-and-relation.md) (proposed). The theory note is [domains/linguistics/theory/language-in-place-and-relation.md](../../../domains/linguistics/theory/language-in-place-and-relation.md).

## 2. Contents

| Path | Contents |
|---|---|
| `paper.tex`, `sections/` | The paper: preamble, title, abstract, licence and AI disclosure; a front note; fifteen sections (the traditions, the registers, the corpus, the reading, access, made languages, the languages of a place, the dynamics of relations, the web, the implementation, the case in Melbourne, the errors, the discussion, the conclusion); four appendices (notation, Telari in full, reproduction, preparation of the study) |
| `values.py`, `numbers.tex` | Every number that reports a result, read from the study's results. `values.py` also asserts the statements the text makes in words about them, so a rerun that changed a finding stops the build |
| `figures.py`, `figures/` | The five figures drawn from the study's results, and three of Glossotheca's screenshots copied from the gallery |
| `references.bib` | The bibliography |
| `build.sh` | The build: `values.py`, `figures.py`, the screenshots, then XeLaTeX and BibTeX; it stops on a missing value, citation or label |
| `paper.pdf` | The built paper (49 pages), with a copy under its title |

## 3. Build

```
sh build.sh
```

The build runs in Linux or WSL with XeLaTeX (TeX Gyre Pagella, Noto Serif for the phonetic symbols, Latin Modern Mono), BibTeX, Python 3 and matplotlib. Auxiliary files are kept in `.build/`.
