# Sources and verification record

Technical report: *kybernesis: A Revisable Meta-Foundation for Evolutionary Evidence-Based Policy Making*. Preparation record: 19 November 2026, Asia/Tokyo.

## Source snapshots

- Noetarium: `259bf8af9c58e35f9a30e3d6a7cce982dc43062d`.
- kybernesis: `f0393add1d848b2383e30c7efb7717f20c2cef42`.
- Original seed and figures introduced in Noetarium `411dfb476f70c55ecbe975658131e8005fd8c2b2`. Publication figures derive from that source; wording adaptations and preserved originals are identified in the figure manifest.
- All original source files and application services are preserved. Only this report package is added. Existing untracked news packages and the temporary note are outside its scope.

The accompanying `verification/source-state.txt` records the checked revisions and dependency state. The source checkout of kybernesis was clean when inspected. The report is not evidence of an independent replication or an institutional deployment.

During preparation the shared Noetarium checkout advanced to `de3206b27e928861d8c47e3067cb02029612ec5e` (ADR 0134, diplomacy), and a separate untracked `foundations/kinesis/transitions/` directory appeared. These concurrent changes were not edited or incorporated. The manuscript remains pinned to the source snapshot above; the kybernesis revision is unchanged.

## Repository evidence

| Material | Pinned primary source | Use |
|---|---|---|
| Original idea and discussion | [From evidence to action](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/development/ideas/2026-11-18-from-evidence-to-action.md) | State, meaning and value; parallel evaluations; three loops; doctrine and transfer design |
| Conceptual figures and captions | [Publication figures](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/development/ideas/2026-11-18-from-evidence-to-action/publication) | Source geometry and references, with publication wording adaptations in Figures 1 and 7 |
| Founding decision | [ADR 0130](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/development/decisions/0130-kybernesis-steering-by-evidence.md) | Architecture as data; finite admission; foundation boundaries |
| Current foundation | [README](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/README.md), [theory](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/docs/theory.md) | Current modules, definitions, proofs, finite representatives and limitations |
| Executable architecture | [standard.arch](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/architectures/standard.arch) | 3 registers, 4 stages, 23 kinds, 15 types, 13 blocks, 25 wires, 5 delayed wires |
| Architecture and schema checks | [Architecture checks](https://github.com/huangwanhong-maker/kybernesis/tree/f0393add1d848b2383e30c7efb7717f20c2cef42/architecture/tests), [schema](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/schema/framework.cat) | Distinction between graph constraints and functorial properties; 42 schema statements |
| Methods and worked arithmetic | [Example](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/methods/include/kybernesis/methods/example.hpp), [checks](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/methods/tests/check_methods.cpp) | Invented riverside system, Bayes update, semantic interval, face-value counterexample |
| Record and transfer | [Record](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/record/README.md), [transfer](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/transfer/README.md) | Acts, authority, bounds, replay, PROV, commuting in relations and laws |
| Method choice and ontology revision | [Decision 0005](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/development/decisions/0005-choices-carrying-and-the-ontology-of-facts.md), [ontology](https://github.com/huangwanhong-maker/kybernesis/blob/f0393add1d848b2383e30c7efb7717f20c2cef42/ontology/README.md) | Latest additions beyond the seed; forward migration and deferred authority changes |
| Urban engagement | [ADR 0131](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/development/decisions/0131-an-engagement-with-a-city.md), [example JSON](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/applications/urban-studio/plugins/engagement/examples/freetown-from-miyako.json) | Integration and illustrative Freetown/Miyako transfer; explicit assumptions and absence of official-plan status |
| Existing evolutionary precedent | [Needs theory](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/domains/needs/theory/needs-and-their-discovery.md) | Cluster split, Thresholdout, online confirmation, information separation and recorded limitations |

## Interpretive decisions in the report

1. **Latest implementation supersedes the seed's implementation status.** The original idea still lists transfer and constitution as seeds. Transfer and ontology revision were subsequently implemented. General policy evolution and constitutional governance of authority changes remain proposed. They are not reported as built.
2. **Record-schema constraints.** The source schema contains nine constraints and the schema session answers 42 assertions. These assertions are included in the reported foundation-suite result. The manuscript caption describes the commutativity constraints through their analytical role.
3. **Three related declarations.** The conceptual schema's kind counts, the executable architecture's 23 kinds and the later ontology script serve different purposes. Their counts are not combined or treated as contradictory versions of one object.
4. **Finite checking.** Admission uses labels, supports and representative laws. The report does not claim universal program verification, enumeration of all real-valued beliefs, empirical calibration or proof of arbitrary infinite-space algorithms.
5. **Measurement.** The prose requires meaningful predicates to respect admissible transformations, including transforming a numeric standard with its scale where necessary. It does not imply that a fixed numeric threshold can remain unchanged after a unit change.
6. **Transfer.** Agreement of mechanisms within a tolerance is distinguished from beneficial outcomes and from causal identification from data. Two failing mechanisms may agree.
7. **Verification wording.** The report calls the rerun a check of the pinned implementation. It does not call it independent validation. City data pipelines, application tests and needs-domain tests were not rerun here.
8. **Authorship and provenance.** Wanhong Huang is named from the repository's current contributor record. No affiliation is inferred. AI assistance is disclosed as assistance, not a human coauthor. Author review remains pending.

## External literature checked on 19 November 2026

Only primary papers, publication records and author/institutional records support the related-work discussion. This is a selected bibliography, not a systematic review. The bibliography retains published years even where an arXiv deposit is earlier or later.

| Key | Record checked | Access and scope |
|---|---|---|
| `cartwright2012` | [Oxford University Press](https://academic.oup.com/book/11611) | Book record, abstract and contents support discussion of target conditions and support factors; no inaccessible chapter is quoted |
| `andrews2013` | [Publisher record](https://www.sciencedirect.com/science/article/pii/S0305750X13001320) | Publisher summary, authors, year, volume, pages and DOI; used for the stated PDIA motivation |
| `haasnoot2013` | [TU Delft author-institution record](https://research.tudelft.nl/en/publications/dynamic-adaptive-policy-pathways-a-method-for-crafting-robust-dec/) | Author record and abstract; direct publisher retrieval returned 403 |
| `kiser1987` | [Indiana University Digital Library of the Commons](https://dlc.dlib.indiana.edu/dlc/items/4de87def-b484-44cd-9bfb-6d63472efe11) | Kiser and Ostrom, 1987; the primary record's abstract states the three levels and their relation to the 1982 work |
| `kaelbling1998` | [Publisher record](https://www.sciencedirect.com/science/article/pii/S000437029800023X) | Metadata and abstract; author-hosted PDF exceeded browsing tool's size limit |
| `fritz2020` | [Author-deposited paper](https://arxiv.org/abs/1908.07021) | Title, author, abstract and journal metadata; framework definitions are also traced to the local theory and implementation |
| `capucci2022` | [Author-deposited paper](https://arxiv.org/abs/2105.06332), [EPTCS paper](https://cgi.cse.unsw.edu.au/~eptcs/paper.cgi?ACT2021.17.pdf=) | Authors, abstract, 2022 publication, pages and DOI |
| `spivak2012` | [Author-deposited paper](https://arxiv.org/abs/1009.1166) | Schema/instance and migration account; published journal year and DOI distinguished from preprint |
| `dwork2015` | [IBM Research](https://research.ibm.com/publications/the-reusable-holdout-preserving-validity-in-adaptive-data-analysis), [publication metadata](https://pubmed.ncbi.nlm.nih.gov/26250683/) | Author-institution record plus DOI and author verification; the initial guessed Microsoft and Penn URLs were unavailable and are not cited as accessed full text |
| `xu2024` | [PMLR proceedings](https://proceedings.mlr.press/v238/xu24a.html) | Paper, abstract and official BibTeX; e-value error-control claim kept conditional on valid inputs |
| `stevens1946` | [Original paper scan](https://faculty.ucmerced.edu/jvevea/classes/290_21/readings/week%208/Stevens%201946.pdf) | Original article hosted by a university; publisher page returned 403; group/scale context also supplied by local kernel theory |
| `pearl2014` | [Author-deposited paper](https://arxiv.org/abs/1503.01603) | Transportability abstract and journal metadata; no identification result is claimed for the lens alone |
| `prov2013` | [W3C Recommendation](https://www.w3.org/TR/2013/REC-prov-dm-20130430/) | Primary standard for entities, activities and agents |

## Verification artefacts

- `verification/kybernesis-checks.log`: complete output of the existing foundation harness, ending `162 of 162 checks passed.`
- `verification/source-state.txt`: source and dependency snapshots.
- `figures/manifest.json`: SHA-256 and Git content identities of the publication assets, with source identities and preserved originals for adapted figures. SVG content identities use LF normalisation. Figure 1 has positive reference and example labels; Figure 7 has noun-based panel captions. Original geometry and schema references are retained.
- `verification/artifact-checks.json`: document, citation, figure and PDF checks produced by `verify_artifacts.py`.
- `verification/pdf-layout.txt`: build/page/font information and any reviewed layout diagnostics.
- `verification/browser-checks.json`: headless Chrome checks at desktop and mobile widths, covering figures, MathML, numbered equations, bibliography entries, internal references and page width.

The current rendered edition is documented in `verification/pdf-layout.txt` and `verification/artifact-checks.json`. The PDF is the visually reviewed print edition. Word verification examines the document structure, figures and native equations.

## Writing review

The user supplied `C:\Users\Micro\Downloads\WRITING_PRINCIPLES.md` for this revision. The manuscript uses positive specification, descriptive structural headings and captions, plain page style, top-positioned figure and table floats, semantic cross-references, numbered equation environments and ragged-bottom spacing. Repeated exclusions and development-history commentary were consolidated into the evidential-scope account.

`refs/references.bib` is the canonical bibliography. `refs/VERIFICATION_LEDGER.tsv` consolidates the primary-source checks performed during initial drafting before the retained citations were used. The bibliography was retained during the writing revision. The pre-review edition is preserved locally in `.build/before-writing-review/`.

The title uses a uniform typeface and point size. The visible date is omitted. The author contact is `huangwanhong@serendip.ngo`, linked beneath the author name in PDF, Word and HTML. `verification/title-style.json` records PDF title fonts and sizes and the Word front matter.

## Technical-report front matter and licence

At the user's request, the report includes a visible keyword line and dedicated pages for a technical-report note, usage and scope, licence, notice and disclosure of AI assistance. The keywords are evidence-based policy making; evolutionary governance; categorical verification; provenance; policy transfer. Page breaks are represented in PDF and Word, with print boundaries in HTML.

The licence notice follows the CC BY 4.0 model supplied by the user for the author's original report text and diagrams. Existing MIT permissions and associated-material notices are retained. The [official licence deed](https://creativecommons.org/licenses/by/4.0/) and [legal code](https://creativecommons.org/licenses/by/4.0/legalcode.en) were checked online before the notice was drafted. These administrative links are recorded here separately from the scientific bibliography. `REPORT_LICENCE.md` provides the corresponding package notice.

The first sandboxed harness attempt skipped compilation because WSL was inaccessible. It reported zero checks, which was not treated as a pass. The subsequent WSL-enabled run built the suite and passed all 162 checks. A complete transcript was captured for this package.
