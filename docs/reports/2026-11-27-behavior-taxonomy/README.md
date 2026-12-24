# A Taxonomy Of Behaviors On Human-AI Communities Foundation Design

This package contains the English-language working paper dated 27 November 2026, its editable XeLaTeX sources, and the data and scripts for the archival analysis. The discussion examines volunteer coordination, attribution of work, automated review and the costs of documenting participation.

## Building The Paper

From the package directory, run the following command with Python 3, XeLaTeX and BibTeX installed. The fonts are TeX Gyre Pagella, TeX Gyre Heros and Latin Modern Mono.

~~~sh
python3 build.py
~~~

On Windows with the TeX installation in WSL, run `wsl.exe --exec python3 build.py` from the package directory. The build writes `paper.pdf` and a five-page vector figure set, `figures.pdf`. Both documents use the same drawings in `figures/`. The main source is `paper.tex` and the `sections/` directory contains the text.

## Reproducing The Archival Analysis

The archival counts use committed data at Noetarium revision `8bdd29a0628617c8cfd4e65ce00add6105129449`. Extract the package anywhere inside a checkout containing that revision. A different current branch or a modified working tree does not change which bytes the audit reads. [Noetarium repository at the source revision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/8bdd29a0628617c8cfd4e65ce00add6105129449)

~~~sh
python3 analysis/audit.py --check
python3 analysis/verify_manuscript.py
~~~

The first command checks the archive manifests, behavior-journal seals and terminal records, recomputes the two distributed TSVs, and tests equality with their supplied bytes. Omit `--check` to regenerate them. `analysis/results.tsv` reports each arrangement separately. `analysis/release-events.tsv` locates each attempted release and identifies its community, outcome, and the different fields in which a reason can appear. The second command checks the manuscript against the supplemental data and references.

## Sources And Verification

`refs/references.bib` holds the external bibliography. `refs/VERIFICATION_LEDGER.tsv` records the online source, relevant passage and supported claim for each entry. `refs/project.bib` is a supplementary catalogue of the project materials. The paper identifies the primary software records in its data and materials availability section. `refs/PROJECT_SOURCES.tsv` distinguishes committed records verified against the online bytes from local design files identified by their date and SHA-256 digest.
