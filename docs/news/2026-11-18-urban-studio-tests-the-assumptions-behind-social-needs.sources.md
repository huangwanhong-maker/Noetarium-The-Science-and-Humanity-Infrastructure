# Source record: Urban Studio tests the assumptions behind findings of social need

- Prepared: 18 November 2026, Asia/Tokyo.
- Previous reviewed root: `541d45c1e1136c46f8218096c50096a09d67ce13`.
- Reviewed root: `fb6454d00f0bf9a3d16794be500008678bd085f0`.
- Range: one new commit, "Needs read under their terms, and a model in every part (ADR 0126)", 43 files, 2,216 insertions and 93 deletions.
- Repository: https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure
- Previous package: `2026-11-18-urban-studio-evolutionary-search-for-social-needs`.
- Scope: an editorial package, prepared locally. No publication, commit, application build, live model request or new data acquisition.

## Repository evidence

Read from or compared against the pinned root:

- Root log, status and diff/stat; `development/release-notes/2026-11-18.md`.
- `development/decisions/0126-needs-read-under-their-terms-and-a-model-in-every-part.md`: interpretation framework, gates, model roles, results and explicit unfinished work.
- `docs/gallery.md`, section 45.1: captured scenarios and image context.
- `applications/urban-studio/plugins/needs/README.md` and `domains/needs/README.md`: updated interface and domain descriptions.
- `domains/needs/theory/needs-and-their-discovery.md`: interpretation, rivals, causal readings and search changes.
- `data/products/needs_tables.py`: four income indicators, two reference readings, non-private-dwelling area proxy, declared graphs and rivals. Income cutoffs align with census categories; they are not official poverty lines.
- Targeted `api/python/science/needs.py`: proposal vocabulary and role requests; `provenance` implementation inspected in full. It creates statement entities, generation/operator activities, agents and parent derivations, marking model agents grade C.
- Targeted `domains/needs/evidence/tests/check_evidence.cpp` and `api/tests/check_needs.py`: expected handling of interpretations, rival explanations and proposals. Test source was read; suites were not run for this editorial task.
- `research/experiments/2026-11-18-needs-in-melbourne`: `git diff --quiet` across the reviewed range returned zero. Existing experiment records therefore do not independently substantiate the new run totals. The new article attributes demonstration results to ADR 0126 and the gallery.

## External primary sources

Opened live during this review:

- ABS, 2021 Census Dictionary, Total personal income (weekly) (INCP): https://www.abs.gov.au/census/guide-census-data/census-dictionary/2021/variables-topic/income-and-work/total-personal-income-weekly-incp — population aged 15 and over, usual weekly personal income before deductions, and category boundaries. No claim that ABS endorses the project's need classifications.
- W3C, PROV Overview: https://www.w3.org/TR/prov-overview/ — provenance concerns entities, activities and people and supports exchange of provenance information. The overview is a Working Group Note. The article does not call PROV-JSON a W3C Recommendation or claim certified conformance/interoperability of this implementation.

## Claim checks and boundaries

- Four income lines (A$400, A$500, A$650, A$800) times two references produce eight declared readings for relevant comparative income statements. "The rest" excludes the group; "everyone" includes it. These are references within the analysis frame, not all Australians.
- The women's comparative income example passes all eight readings in the inspected gallery image. The high-mobility-area example passes three of eight according to ADR 0126. Its renting rival explains about half the gap in that record. These are discovery-stage diagnostics, not full-city prevalence estimates or causal findings.
- Clear/arguable/untenable refer to all/some/none of the admissible declared readings. They do not replace the separate confirmation procedure or cover all possible interpretations. Nine admitted statements in the reported default run concern no declared interpretation point; do not imply that every statement was tested under eight readings.
- Source precedence is configurable and declared. A source tagged authority has not thereby been independently authenticated as authoritative.
- Rival gaps are pooled within declared strata with fixed-effect weighting. Partial explanation or persistence of a gap is an association diagnostic, not proof that a rival causes, or cannot cause, a difference.
- The non-private-dwelling proxy is derived from G01 totals and persons in occupied private dwellings, bounded below at zero. It is not an individual aged-care residence variable. Avoid repeating the source's categorical wording that aged-care homes do not explain older groups' need.
- Declared rivals can affect admission; model-proposed rivals qualify the record but do not defeat it. Proposed readings widen the separately displayed proposed analysis without altering the record's class.
- Alternative income readings can be treated as equivalent for search distance and the stronger discovery variant can supersede another. This does not make all overlapping groups distinct or identify the correct normative threshold. The article does not claim universal de-duplication of needs.
- The four model roles are seed, mutate, cross and reflect. Allocation uses proposal survival, not independently assessed truth. Models also propose interpretations, rivals and causal graphs. Ordinary statements generated by a model can subsequently pass the regular tests; that does not turn every model interpretation into accepted evidence.
- ADR reports 33 model statements entering, 21 with parent links, and a retained/confirmed refinement concerning unpaid caring. The article attributes these results to the project. It avoids the record's age wording: the displayed `age > 45` uses age-band lower-bound codes and selects 55-plus, rather than all women older than 45.
- ADR and gallery differ in their phrasing of the causal-graph proposal counts. Article reports only the supported common event: one graph rejected for a cycle. Structural validity is not causal identification.
- New default-run totals in ADR/gallery are 548 judged, 52 admitted, 36 kept and 27 confirmed, with 16 superseded; 42 admitted clear, one arguable and nine with no declared point. These are not the old experiment's 537/55/37/28 totals. Neither set is used as a performance benchmark in this article.
- A personal income difference does not establish household hardship; unpaid caring does not directly measure unmet support. Confirmation uses held-aside areas from the same source and is not independent replication.
- Possible research, planning and public-discussion benefits are prospective. No municipal deployment, policy outcome or measured social benefit is claimed.
- Law and policy integration, dependent readings, page-based entry of user readings and Melbourne normative-level alternatives remain unimplemented according to the decision record.

## Media

Visually inspected all three images. Each decodes at 1600 by 1060 pixels and is byte-identical to its Git blob at the reviewed root:

- `assets/gallery/urban-needs-10-readings.jpg`: SHA-256 `24a854631bbbcc1e7daf86d1cfb5e3f7d2c4ceb94b265ecd23af7dfcd6735195`. Cover and first figure: eight readings of the women's income statement.
- `assets/gallery/urban-needs-14-structure.jpg`: SHA-256 `42ec62270528b27c0efa02f66b978ec103573d7206eee4208d1164a81261a46b`. Declared terms and model-proposed structure, with a cycle refusal visible.
- `assets/gallery/urban-needs-15-model-run.jpg`: SHA-256 `a536fe52f8f8b3a537224d95bfe03f114d8eb250e326c36a2d21e9a471696af4`. Continued model-assisted run; its generation and retained counts differ from the earlier default-run screenshot. Captions do not treat them as one simultaneous state.

All article repository and image links use the reviewed root. Screenshot MIT attribution is separate from underlying ABS and CLUE CC BY 4.0 attribution. Visible on-screen source labels and model claims are not independent verification of those sources or results.

## Package verification

Passed final consistency checks of JSON, matching title/summary/date, visible author/editor/contact credits, UTF-8 integrity, three images and matching cover, and existence of all four pinned repository/image targets. Article length is 1,183 whitespace-delimited words including title, summary, captions and credits.

Reviewed HEAD remains `fb6454d00f0bf9a3d16794be500008678bd085f0`. There are no staged or unstaged tracked changes. Status still lists the pre-existing untracked temporary note and `docs/news/`; this task added only its three named package files. No application suites were rerun for these editorial-only additions.
