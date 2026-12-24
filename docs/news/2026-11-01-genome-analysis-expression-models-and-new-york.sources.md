# Editorial source record

Article: `2026-11-01-genome-analysis-expression-models-and-new-york.md`  
Research date: 2026-11-01  
Previous coverage endpoint: `8b494cd5326091e4ec747bceda12f93e5a67e540`  
Reviewed endpoint: `2eee15b64e11414f5f9ae2eea4b2bebe2f6e2d25`

The preceding article was `2026-11-01-melbourne-streets-and-building-heat.md`. This follow-up covers the two subsequent commits:

| Commit | Recorded date | Change |
| --- | --- | --- |
| `fab3567` | 2026-11-01 | New York in the Urban Building Workbench, ADR 0065 |
| `2eee15b` | 2026-11-01 | Abnormal genomes: description, detection and expression, ADR 0064 |

All repository sources below were read from the reviewed Git commit, rather than from unrelated uncommitted work.

## Repository evidence

Paths in this table are relative to the repository root. Public links in the article use the full reviewed commit.

| Source | What it supports |
| --- | --- |
| `development/release-notes/2026-11-01.md` | Overview of the genome additions and their relation to earlier work |
| `development/decisions/0064-abnormal-genomes-their-description-and-expression.md` | Five new views, supported notation, reference/transcript interpretation, simulated detection, experimental data, limits and reported checks |
| `applications/genome-workbench/README.md` | Draft research/learning status; user-facing view descriptions and operations |
| `domains/genomics/nomenclature/README.md` | HGVS grammar, canonical representations, semantic/reference checks and protein consequences |
| `domains/genomics/karyotype/README.md` | ISCN support and reconstruction of chromosomes from reference pieces |
| `domains/genomics/structural/README.md` | Simulated paired-read evidence, structural calls, repeat/junction/long-read limitations |
| `domains/genomics/somatic/README.md` | Simulated tumour/normal analysis, synthetic signatures, unfinished haplotype and subclonal copy-number work |
| `domains/genomics/regulation/README.md` | Bacterial promoter modelling, yeast training and held-out results, motif comparisons |
| `data/registry/paxdb-ecoli.json` | Measured bacterial protein abundance and provenance |
| `data/registry/dream-promoters.json` | 71,103 sequences in the challenge test dataset; yeast measurements; 110-base sequence length; source and licence |
| `domains/evolution/association/README.md` | Simulated cohorts, association and expression analyses, real-panel limitations |
| `development/decisions/0065-new-york-in-the-workbench.md` | Lower Manhattan geometry, Financial District counts, historical counter, five-month gap, activity/height/weather limitations |
| `data/registry/valdrada-nyc.json` | Pinned Valdrada data revision and attribution |
| `data/registry/nyc-brooklyn-bridge-pedestrians.json` | NYC DOT data provenance and historical coverage |
| `docs/gallery.md` | Existing cover's content and interpretation |

## External primary sources

- [HGVS Nomenclature](https://hgvs-nomenclature.org/stable/), accessed 2026-11-01: official description of its purpose and scope; displayed version 21.1.5, dated 2026-09-17. The article does not claim that the workbench implements every current HGVS or ISCN rule.
- Rafi et al., [A community effort to optimize sequence-based deep learning models of gene regulation](https://pubmed.ncbi.nlm.nih.gov/39394483/), *Nature Biotechnology* 43, 1373–1383 (2025), DOI `10.1038/s41587-024-02414-w`. PubMed metadata and abstract checked. The paper establishes the wider challenge and experimentally measured yeast expression data; it does not validate this project's implementation or reported scores.
- [Random Promoter DREAM Challenge dataset](https://zenodo.org/records/10633252), DOI `10.5281/zenodo.10633252`. Public record checked; exact subset, file checksum and split interpretation come from the committed registry and regulation documentation. The full training set was not downloaded for this article.
- [Valdrada](https://github.com/mkturkcan/valdrada): primary project page consulted. The article's exact imported area, revision, geometry and limitations are supported by ADR 0065 and the committed registry, not by assuming the upstream main branch matches the imported data.
- [NYC DOT Brooklyn Bridge pedestrian counts](https://data.cityofnewyork.us/d/6fi9-q3ta): source page opened, but its script-rendered data were not available through the web reader; the metadata API also failed through that reader. Exact coverage and missing months are therefore attributed to the project's committed source record. No independent reanalysis of the raw hourly series was performed.

The Nature publisher page redirected through an inaccessible login/cookie route; PubMed supplied the paper's verified bibliographic record and abstract instead. General web search also returned secondary pages that were not used as scientific evidence.

## Interpretation boundaries

- This is news about additions to draft research software, not a report of a newly discovered biological mechanism or validated clinical pipeline.
- Notation parsing, reference interpretation and biological validity are distinct. The article does not claim complete standards coverage or base-resolution breakpoints from chromosome-band descriptions.
- The structural, tumour and association demonstrations use simulations. Real reference sequences do not make their simulated individuals or cohorts observational datasets.
- Tumour signature examples are synthetic. The article makes no claim of using COSMIC's measured/reference signature collection.
- The yeast exercise trains on 8,500 promoters and evaluates on 3,556 sequences from held-out families. Pearson correlations 0.66 (k-mer elastic net) and 0.56 (small CNN) are project-reported, not independently rerun.
- Those training/evaluation subsets are drawn from the DREAM Challenge's published test dataset, containing 71,103 sequences. This is a separate local benchmark, not an official DREAM Challenge evaluation or leaderboard comparison. No general conclusion about neural networks follows from it.
- Matching learned filters to known motifs supplies a possible interpretation, not experimental proof of regulatory function.
- Project checks were inspected as documentation, not executed or independently certified. The recorded whole-repository result is 9,515/9,520, with five failures described as pre-existing; the article makes no claim that all tests pass.
- New York's pedestrian record is one historical counter, not a live or citywide measurement system. The Financial District's activity inputs include declared assumptions; its heat and pedestrian outputs are model results, not demonstrated planning outcomes.
- Possible research, teaching and public benefits are editorial analysis of the inspectable methods, not measured social impacts.
- No invented interviews or quotations were used.

## Image and attribution

Cover: `assets/gallery/genome-01-ecoli-origin.jpg`, linked at the reviewed commit. Visually inspected: an E. coli circular genome, reference features and gene predictions. The image predates these additions and is explicitly labelled as an earlier view in both article and metadata. No files under `assets/gallery/` or `docs/gallery.md` changed in the reviewed interval; no new-view or New York screenshot is implied.

Credit: The Science Infrastructures; reference genome NCBI RefSeq. Public URL:

`https://raw.githubusercontent.com/huangwanhong-maker/The-Science-Infrastructures/2eee15b64e11414f5f9ae2eea4b2bebe2f6e2d25/assets/gallery/genome-01-ecoli-origin.jpg`

If a New York map image is added later, retain the attribution required by the source record: Valdrada (M. K. Turkcan), from NYC Open Data; © OpenStreetMap contributors. No New York image is included in this package.

## Delivery

Prepared a local article, publishing metadata and this source record. No publication, Git commit or push was requested or performed. Existing news files and unrelated working-tree changes were preserved. Scientific suites and application services were not run for the writing task.

Validation: publishing JSON parsed successfully; title, date, category, author, editor and email were checked against the article; all eight distinct commit-pinned repository/image paths in the article exist at the reviewed commit; the working copy of the cover matches its committed bytes. Cover SHA-256: `dc8cf680043b02d708b6f37e54fb60062dccb61dbf24bcfe2f4482c2314407d9`. The gallery diff is empty. UTF-8 decoding and final newlines were checked, with no replacement characters found. Repository HEAD remained at the reviewed commit.

The local `origin/main` tracking reference contains the reviewed commit and the origin URL is `https://github.com/huangwanhong-maker/The-Science-Infrastructures.git`. Attempts to retrieve the exact public commit page and raw cover URL through the web reader returned cache misses. The URL construction and Git contents were verified locally; live public HTTP availability was not established by that reader.
