# kybernesis

**kybernesis: A Revisable Meta-Foundation for Evolutionary Evidence-Based Policy Making**

Technical report by Wanhong HUANG. The current edition includes keywords, a technical-report note, usage and scope, licence and notice material, and an AI-assistance disclosure. The title block retains matching typography, the author email and the date-free presentation.

- [Read the PDF](report.pdf).
- [Edit the Word manuscript](report.docx).
- [Edit the manuscript](manuscript.md).
- [Read the browser edition](report.html).
- [Inspect sources, scope and verification](SOURCE_RECORD.md).
- [Read the report licence](REPORT_LICENCE.md).
- [Reuse the bibliography](refs/references.bib).
- [Inspect the citation ledger](refs/VERIFICATION_LEDGER.tsv).
- [Inspect the figure inventory and checksums](figures/manifest.json).

The manuscript develops architecture admission, finite method checking, recorded acts, transfer and ontology migration. Its publication figures derive from the existing conceptual diagrams. Figures 1 and 7 have positive labels and descriptive panel captions; their original versions are preserved in `figures/original/`. The figure manifest records the source and publication identities.

The source snapshot is Noetarium `259bf8af9c58e35f9a30e3d6a7cce982dc43062d`, with kybernesis `f0393add1d848b2383e30c7efb7717f20c2cef42`. The existing foundation suite was rerun: **162 of 162 checks passed**. Application case-study results were not regenerated for this report.

## Rebuild

On the present Windows/WSL environment:

```powershell
powershell -NoProfile -File .\build.ps1
python .\verify_artifacts.py
```

Inside the source repository, `node .\verify_browser.mjs` also checks the browser edition in headless Chrome at desktop and mobile widths.

The build uses WSL Pandoc, citeproc, a local cross-reference filter and XeLaTeX to produce PDF, Word, HTML and LaTeX from the Markdown manuscript. The PDF uses vector figures, top-of-page floats and plain page style. Word uses PNG figures and native equations. The browser edition presents self-contained SVGs and MathML. Semantic labels connect figures, the table and numbered equations to references in the prose. The checker needs Python and `pypdf`. Build intermediates are confined to `.build/`.

The bibliography and selected related-work discussion were checked against primary publication, author or institutional records. The source record states the access scope. The author's original report text and diagrams are offered under CC BY 4.0; associated software and repository assets retain their MIT notices. The front matter records usage, scope, attribution and AI assistance.
