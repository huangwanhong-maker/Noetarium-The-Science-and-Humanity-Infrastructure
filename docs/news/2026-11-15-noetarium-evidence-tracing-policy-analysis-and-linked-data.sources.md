# Editorial source record: Evidence, policy and linked data

Prepared 15 November 2026, Asia/Tokyo.

## Coverage

- Previous reviewed root: `5c2b56964983a3c4c93ed10fcef7273a9a1ac035`, Histos Harmonia redesign article.
- Reviewed root: `258ba897af49c53732bee2b88d29497694ccfc09`.
- New commits: `fea071c2340ebf1c9cf8a0b5c99c0445417642b1` (finer interface controls in Histos Harmonia), `bbaafdbb0d49b328b46aa771c9fdccd009880cd9` (logic, evidence, archives, law, policy and social-analysis layers), `258ba897af49c53732bee2b88d29497694ccfc09` (symploke).
- The article concentrates on the substantial new research components. The intervening Histos Harmonia control styling is not presented as a separate scientific advance.
- Initial tracked modifications: CLAUDE.md and README.md. Untracked temporary notes and docs/news also existed. All implementation evidence was read from pinned Git objects, leaving working changes untouched.
- Only a new article, publishing JSON and this source record were created. No implementation edits, model calls, data harvesting, test-suite reruns, commit, push or publication.

## Pinned foundations consulted

Pins taken from the reviewed root's Git tree:
- apodeixis: `62a252118f769757448245972d2726023d6e7fa5`.
- tekmerion: `e830a6d4b21cfda2b9cc9f93e08a65521f022946`.
- archeion: `10cec0cba74f5e7caf07ecb88e31e8d995e768cd`.
- zetesis: `ec185f3171de0f4232e439b4dd0428000d08f38a`.
- symploke: `135be0c0eb844297aa85cb806b02f3f3d726c732`.
- nomos: `c379490d42507b8efd31473605cfd1c25b35e79d`.
- tyche: `319e243086c17488126d01132466bdcadd6e8c5f`.
- peira: `99435f32dd6dd4910b44007f94edf286d73f5a08`.
- The root also pins morphe `bc2d13d91778055164046def5c02ce9965ca177f` and kategoria `a925f1c9c119d53daad56d1e09afc58d6d5d6967`; no new independent examination of their mathematical implementations was undertaken.

## Primary project sources

- Root commit log, range diff and `development/release-notes/2026-11-15.md`.
- ADR 0112: apodeixis, tekmerion, interpretation and evidence.
- ADR 0113: archeion, law, the distinction between occurrence, finding and documentary trace, declared rules.
- ADR 0114: policy domain, decisions and interpretation by models.
- ADR 0115: precedent, proceedings, schema migration, timelines and archival packaging.
- ADR 0116: data/evidence archives, social-analysis methods, CESSDA harvesting and limitations.
- ADR 0117: zetesis and researcher-declared choices.
- ADR 0118: symploke capabilities, partial coverage and planned studio.
- `domains/law/README.md`: implemented modules, schema and synthetic checks; current scope supersedes older “not built” sections in earlier ADRs.
- `domains/policy/README.md`: theory of change, pooling and grading, transfer, appraisal, adoption and limitations.
- `domains/law/exhibits/tests/check_exhibits.cpp`: synthetic deed and notary statement; custody break undercuts support in the formal evidence chart; a second exhibit restores support; altered bytes detected. These are test expectations, not a real legal dispute.
- `domains/policy/adoption/tests/check_adoption.cpp`: hypothetical school-meals option, uncertain effects, study-first expectation, changed delay factor preferring adoption. All valuations, costs and effects are stipulated.
- `api/python/science/interpret.py`, especially accept/propose: model responses checked against declared reading names and open points; malformed responses refused; accepted output attributed and graded as proposal. No claim that rationale is verified or a live model has been evaluated.
- Foundation READMEs at the pins above for apodeixis, tekmerion, archeion, zetesis and symploke.
- Targeted module documentation: nomos microsimulation/psychometrics, tyche mixed/latent, peira small_areas/disclosure.
- `data/products/social_studies.py`, `data/registry/cessda-data-catalogue.json`: OAI-PMH harvest of study-level metadata, cache-only handling, no acquisition of the underlying study datasets.
- `docs/gallery.md`, sections 38 and 39: legal schema figures and MIT licence. Gallery explicitly states that precedent, proceedings, timelines and policy have checks but no application pictures.

## External primary context

- W3C, RDF 1.1 Primer, https://www.w3.org/TR/rdf11-primer/, opened live. Used only to explain RDF resources, relationships, shared identifiers and connecting datasets. Does not establish symploke standards conformance.
- CESSDA Data Catalogue, OAI-PMH endpoint documentation, https://datacatalogue.cessda.eu/documentation/oai-pmh-api.html, opened live. Confirms endpoint, DDI 2.5 metadata and selective harvesting.
- CESSDA's catalogue overview was returned by search and describes over 40,000 collections, whereas the project's pinned registry reports an endpoint completeListSize of 33,169. These may differ in scope or timing. Neither count is used in the article.
- A local, uncommitted cache summary was inspected read-only: 200 study descriptions, harvested 2026-11-15T03:32:49+00:00. It is not treated as committed release evidence, and no complete-catalogue acquisition is claimed.
- No real legal conclusion, financial recommendation or policy-effect estimate is asserted. External legal authorities are therefore not invoked to validate the illustrative model.

## Media verification

Two figures were visually inspected, decoded with Pillow at 1500 × 950, and verified byte-identical to the reviewed root:
- `assets/gallery/law-03-sample.jpg`: SHA-256 `e41e03de83e85f7547e7bfd3e1d519a16d168f44bec212c8b3d429d5b89d29a6`. Cover and first figure.
- `assets/gallery/law-02-standing.jpg`: SHA-256 `c5e09a4be96308704987b8a23347b9a3d4e48b46039e39edfc7dcf4e66a648e4`.

Both are labelled as illustrative legal-record structures, not screenshots of a newly delivered legal workbench or proof of historical events.

## Editorial boundaries

- Components and domain libraries are draft implementations. Social-data/linked-data and law workbenches are planned at this pin; Histos Harmonia's archive has not been asserted to use archeion already.
- Do not total early ADR check counts or foundation counts: they reflect different implementation stages and occasionally inconsistent summaries. The article makes no aggregate count claim.
- Hashes and custody records check integrity and supplied provenance, not the truth or external authenticity of a document's contents.
- Formal proof checking establishes conformance to supplied rules, not truth of empirical premises; bounded search may remain undecided.
- Interpretation labels are relative to declared/admissible readings. The implementation does not adjudicate which reading is legally correct.
- The case examples and numerical checks are project-provided synthetic examples. No independent validation, real-case adjudication or replication is claimed.
- QCA solutions depend on supplied calibration and thresholds; process tracing depends on supplied mechanisms, priors and likelihoods. No automatic causal discovery is implied.
- Policy decisions depend on modelled effects, transfer arguments, declared values/costs and study assumptions. Correlated options and full programme monitoring remain limitations.
- Static microsimulation holds income and behaviour fixed. General statements about improved welfare or forecast accuracy are not made.
- Metadata harvesting is separate from downloading research microdata, acquiring rights or completing catalogue ingestion.
- RDF support is partial. Query and inference are supported subsets, and structural constraint checks do not establish empirical truth. No complete SPARQL/OWL/SHACL standards certification is claimed.
- Prospective research and societal value is editorial interpretation, explicitly conditional on integration and evaluation.
- Software/domain checks were read, not rerun for this editorial task.

## Final verification

- Article title, summary, date, cover and visible author/editor/contact agree with the publishing JSON; UTF-8 integrity checks passed.
- All eleven project-source and image URLs resolve to local Git objects at the reviewed revisions. Foundation links match the root's submodule pins. Both figure hashes match the pinned blobs.
- Reviewed HEAD stayed at `258ba897af49c53732bee2b88d29497694ccfc09`.
- Final status additionally showed untracked linked-data API files and `applications/archive-studio/`. They were not authored, modified or used as release evidence by this editorial task. The article's statement about the studio refers to the committed release, not ongoing working-tree development.
- Files are prepared locally and have not been published.

