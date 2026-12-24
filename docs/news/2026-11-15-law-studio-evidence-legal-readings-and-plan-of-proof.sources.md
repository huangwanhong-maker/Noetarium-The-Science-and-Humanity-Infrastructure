# Editorial source record: Law Studio

Prepared 15 November 2026, Asia/Tokyo.

## Scope

- Previous reviewed root: `03d4a4ce6e2791f555ca6d06bca67af4593dc54d`, Archive Studio continued.
- New reviewed root: `6f43074f676181f9cccd95a36803e69ae82b531d`, “The Law Studio: evidence, readings and the plan of proof, on international privacy law first (ADR 0121)”.
- One new root commit, 98 changed files. Initial status contained existing untracked temporary notes and docs/news, with no tracked modifications.
- Read pinned Git objects and visually inspected committed gallery assets. Wrote only this article's Markdown, publishing JSON and source record. No engine build, application test run, server session, live model call, commit, push or publication.

## Sources consulted

- Root history, commit diff/stat and section 6 of `development/release-notes/2026-11-15.md`.
- `applications/law-studio/README.md`: five views, examples, evidence review, authority policy, scope and unfinished features.
- `development/decisions/0121-the-law-studio.md`: design and composition of schemes, authority, evidence and plans.
- `docs/gallery.md`, section 41 and screenshot provenance: invented examples, expected states and image descriptions. The gallery reports that model-proposal images were captured with a live provider; no provider was called for this editorial review.
- `applications/law-studio/plugins/privacy/templates/a-transfer-to-the-united-states/matter.json`: invented parties and health-data transfer, declared forum, disputed facts and example assumptions.
- `api/python/science/recognise.py`: recognition against declared facts, quotation occurrence checks with whitespace normalisation, refusal of unmatched quotations, candidate status and attribution.
- `api/python/science/law.py` and `applications/law-studio/engine/main.cpp`, targeted inspection of the Python interface and C++ composition entry point.
- `applications/law-studio/tests/check_models.py`: stand-in model, two located passages and one absent quotation, duplicate refusal, human acceptance and journal expectations, model readings fixing nothing by themselves.
- `applications/law-studio/tests/run-tests.mjs`, targeted expectations: invented park custody break, date-sensitive authority classification, changed fact standing, privacy question arguable, four establish/three resist routes, and absent allegations omitted from the plan.
- These test sources were read, not executed. The article reports the checks' intended coverage without asserting a fresh passing run.

## External primary context

Consulted EUR-Lex's official GDPR publication through web search:

- https://eur-lex.europa.eu/legal-content/EN/TXT/PDF/?from=E&uri=CELEX%3A32016R0679
- Verified the subject of Chapter V and Article 44 from the returned official text. The initial HTML request to `https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng` returned a JavaScript challenge.
- Used only to establish the chapter's subject. No independent legal opinion, present litigation status or exhaustive verification of the project's formalisation is claimed.

## Media

Visually inspected and decoded all three images at 1500 × 940 pixels. Each local file was byte-identical to its blob at the reviewed root:

- `law-studio-08-outline.jpg`: SHA-256 `9843f283f1859626d958902e8a505c86e83417a3d70c847376ea8094512ffcb0`.
- `law-studio-13-plan.jpg`: SHA-256 `c9a4c78d1f3fced7bbb3bae972b904fad6d17dca757ad6badb127c3a784ed095`.
- `law-studio-15-model.jpg`: SHA-256 `bbd29d3f5290cf5d2368166ae80edadebd3190a5d73f3e6b990c5159a76b21d7`.

Image URLs are pinned to the reviewed commit. Captions identify the invented matter and distinguish model output from real legal findings. Existing screenshot attribution follows the repository's MIT licence.

## Editorial boundaries

- The new application integrates existing project foundations; no claim to invent formal legal reasoning or evidence assessment is made.
- The privacy matter, names, allegations and documents are fictional. Real instruments are represented by an authored, incomplete scheme.
- “Arguable”, the four establishing routes and three resisting routes are outputs under that scheme and record. They are not judicial findings, exhaustive legal options or a prediction of a real case.
- Binding/persuasive/excluded classifications follow declared authority rules. They are not independently certified descriptions of every forum's practice.
- Locating a quotation establishes occurrence, not entailment, contextual adequacy, authenticity, completeness or model accuracy. Acceptance is a workflow decision, not proof of truth.
- File digests and custody consistency do not independently authenticate documents. Avoided the source's unqualified “authentic” terminology.
- Tests and gallery captures are project evidence. No independent benchmark, legal validation, peer review, deployment outcome or professional-performance improvement is claimed.
- Research, teaching, governance and public accountability are prospective uses, framed conditionally.
- Omitted claims about an unaddressed legal-model gap, current appeals, treaty entry into force and the universal completeness of the scheme.
- No quotes from a person were invented. Author, editor and contact appear in the article and metadata.

## Package verification

- Passed UTF-8 integrity and matching title/summary/date/credits checks. Confirmed three image links, the cover image, six commit-pinned repository/image links and existence of every linked Git object. Article contains 1,141 whitespace-delimited words including its summary, captions and credits.
- Confirmed unchanged reviewed HEAD and no staged or unstaged tracked modifications before delivery. Status remains the existing untracked temporary note and docs/news directory.
- Source tests were not rerun for this editorial-only change; validation concerns the article and its evidence package.
