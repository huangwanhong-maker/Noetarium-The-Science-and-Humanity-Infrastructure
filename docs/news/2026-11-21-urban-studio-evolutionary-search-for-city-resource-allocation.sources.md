# Editorial source record: Urban Studio adds evolutionary search for city resource allocation

Prepared 21 November 2026, Asia/Tokyo. The reviewed implementation commits are dated 20 November; the article date is the preparation date.

## Review boundary

- **Previous retained news root:** `43302c976a3d876499f6c87930fc606d9cf53a18`, the allocation-rules article. The later standalone foundation draft was set aside at the user's request and is not used as the previous news boundary.
- **Reviewed root:** `2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0`, “Evolutionary allocation at the edges: the API, drawings, and the Urban Studio (ADR 0138)”.
- **Range:** three root commits, 56 files changed, 10,237 insertions and 46 deletions:
  - `c9a1decf7a799271f46b5871dffdf944dac868b4`, three foundation layers, committed 20 November at 20:02:23 +09:00;
  - `0a0d402286f78e82fc4c927fbb73a78db13156a8`, assessment and composition, ADR 0137, at 21:09:26 +09:00;
  - `2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0`, API, drawings and studio integration, ADR 0138, at 23:53:07 +09:00.
- **Editorial scope:** the now-integrated tool and its demonstration, with foundation details only where needed to explain it. This is a fresh package, not a revival of the set-aside foundation article.
- **Preparation:** committed-source and gallery inspection, primary-source browsing, a read-only count and digest of an existing area product, and package validation. No application, engine, solver, simulation, test suite, language model, build, data acquisition, commit, push or publication was run for this article.
- **Existing work:** development ideas, the temporary note, previous news and reports were preserved. Untracked `domains/economics/ledger/` appeared during review and was excluded. All implementation claims concern the reviewed Git objects, not unfinished working files.

## Committed evidence inspected

Root paths below refer to `2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0`:

- `development/decisions/0137-evolutionary-allocation-of-heterogeneous-resources.md`: composed search, declared resources and evaluators, finite enumeration, strategy comparisons, knapsack exercise and unfinished economic evaluators.
- `development/decisions/0138-evolutionary-allocation-at-the-edges.md`: partial claims, distinct retained alternatives, API, pairwise model and human review, integration and seed variability in the Melbourne demonstration.
- `development/release-notes/2026-11-20.md`, sections 3 and 4: released scope. Earlier foundation-only status in section 2 is superseded by these later sections for the composed tool.
- `domains/allocation/evolution/README.md`: resource checks, representation, grant decoding, assessment tiers, partial grants, comparison and remaining work.
- `domains/allocation/evolution/include/allocation/evolution/search.hpp`, selected excerpts: declared evaluators plus a resource-lawfulness constraint, search ranking, separate comparison under principles, diversity of retained candidates and recorded settings.
- `domains/allocation/evolution/tests/check_evolution.cpp`, selected assertions and surrounding code: enumerating 153,600 discrete combinations with canopy directions fixed south; comparing the best feasible result to the search; refusing resource violations; the 5,0,0 versus 5,3,0 partial-claim example; record verification and detection of an altered entry. These checks were read, not executed.
- `applications/urban-studio/plugins/allocation/README.md` and `templates/melbourne-evolve.json`: fourth case, resource settings, API and GUI capabilities.
- `applications/urban-studio/plugins/allocation/tools/_allocation.py`, `evolving`: the actual Melbourne case builder, eligibility filter, resource grains, capacities, precedence, declared 1.05 price factor and value terms.
- `api/python/science/allocation.py`, selected `strengths` and `judge_pairs` code: allocations described without the search metric labels, pair order reversed, repeated questions for consistency, provisional labels and a result separate from the search.
- `api/tests/check_allocation.py`, evolutionary allocation assertions and stand-in comparisons: resource constraints, all duties assigned, tiered assessment, comparison, journal, fitted strengths, presentation-order effects and omission of search metric labels from model prompts. No real model was called during this editorial review.
- `applications/urban-studio/tests/run-tests.mjs`, evolutionary allocation section: conditional integration checks on the prepared city case, 13-row output, resource validity, comparison, order witness and record verification.
- `applications/urban-studio/tests/drive-evolution.mjs`: gallery procedure and the exact six scripted button choices used to populate the apparent human-judgement bars.
- `docs/gallery.md`, section 50.1: the five new screenshots and their descriptions. Images 1–4 were inspected visually; images 1–3 are selected for the article.

At heuresis `0f896b082c8a8ba6468a6adf54b6d7afb8176614`, the root's new pin:

- `assessment/README.md`: standings, evaluator kinds, tiers before selection, noise tools and relative preference strengths, with explicit remaining limitations. The foundation's generic assessment facilities do not imply that all evaluator types are exposed through this GUI.

## Primary external context

- **ABS, 2021 Census dictionary, Core activity need for assistance (ASSNP):** https://www.abs.gov.au/census/guide-census-data/census-dictionary/2021/variables-topic/disability-and-carers/core-activity-need-assistance-assnp
  - Opened live. The reference period is 2021. The definition concerns profound or severe core activity limitations involving self-care, mobility or communication due to long-term conditions, disability or older age.
  - The variable is not a complete current care-needs assessment; the article uses its narrower name and historical reference period.
- **Bradley and Terry (1952), Rank analysis of incomplete block designs:** DOI `10.1093/biomet/39.3-4.324` was checked as background; direct retrieval was unavailable. The article describes the project's relative preference output without making a new claim based on reading the original paper.

## Data and case declarations

- Existing `data/cache/products/allocation/melbourne-areas.json`, SHA-256 `13ffbc63e7d37318dd2f245086c81d799983a8ac8561b0394b47a0471aaa90a8`, was read without modification. It contains 15 areas, of which 13 pass the example's population-at-least-500 filter. Its source credit is ABS, 2021 Census, CC BY 4.0, via the existing needs product.
- The example's A$2 million is represented as 2,000 units of A$1,000, with partial claims enabled. The six crews, at most two per area, four duties, three site labels, canopy direction, precedence and price escalation are declarations, not observed resource inventories or costs.
- The model value formula combines funded works, a crew contribution, a negative square term for duties, and site terms using low-income shares and directional alignment. It is a composite declared formula, not observed wellbeing or clinical benefit.
- Search uses that declared evaluator and retains distinct candidates. Total, leximin and shortfall comparisons are applied to the retained outcomes afterward. The article does not claim the Melbourne run directly optimises all three fairness principles simultaneously or enumerates a complete Pareto frontier.

## Scientific and procedural boundaries

- Resource-lawfulness is feasibility under declared mathematical resource types. It is not certification of legal compliance, practical service delivery, ethical acceptability or a real city's plan.
- The small exhaustive three-area fixture is separate from the 13-area Melbourne case. Its 153,600 combinations are discrete choices with canopy directions fixed south for enumeration. Finding its optimum does not establish the global optimum of the larger or general continuous problem.
- The reported seed variation of up to about 5% is from the committed demonstration record, not a reproducibility study rerun for this article.
- A rising price is the example's 5% assumption after a funded grant. Its effect on concentration is a consequence of that model, not an econometric estimate about contractors in Melbourne.
- Partial grants change what the decoder permits. In the 5,3,0 fixture, a zero award may still count as an executed grant in the implementation; the article reports amounts rather than claiming everyone received funding.
- The order matrix reports sampled-state tests. A sample that finds no counterexample is not an exhaustive proof of independence for all states.
- Human-choice bars in the gallery were populated by automated demonstration clicks. They are neither a resident survey nor evidence of actual project participants' preferences. This is stated in the article caption and image credits.
- Model comparisons are proposals and do not enter the GUI search ranking. Showing pairs in both orders and repeating some questions are diagnostics, not a proof of reliable policy judgement. The inspected model screenshot includes only one repeated pair, insufficient for any general accuracy conclusion; its numbers are not used as a benchmark in the article.
- A hash-linked record documents declarations, checks and results. It does not independently validate inputs or provide external preregistration, third-party audit or stakeholder consent.
- A conserving economic ledger, behavioural economic evaluators, sequential Warsaw-budget search and per-person auditing of human comparisons remain outside this reviewed release. No real-world impact or deployment claim is made.
- Committed checks are reported, not rerun here: ADR 0138 records 16 domain-evolution checks, 48 API allocation checks, 29 allocation visualization checks and a 145-check Urban Studio suite, plus a nine-step browser drive outside the suite.

## Media

The three selected images were visually inspected, and local bytes matched their blobs at the reviewed root:

- `assets/gallery/evolution-01-field-and-allocation.jpg`: blob `cf25c31fa50eae64524484fd04e102ae5c526075`; SHA-256 `fd9b4d9d898fc0f309b99a605f4647d9e16c841ef8188824908fdc42183d8b1a`. Figure 1 and cover: candidate field, model values and one allocation across areas.
- `assets/gallery/evolution-02-commutation-and-seals.jpg`: blob `00d116249bf488a6e8e7b356bc22cde0a0ac6809`; SHA-256 `ad8d456ea74ca58589d00a4445e0a13c9ce3e0412936b7a821e1fead5a1f585d`. Figure 2: sampled order-dependency matrix, resource-law checks and comparison controls.
- `assets/gallery/evolution-03-judgements.jpg`: blob `18b1979314ac79cc3eaacba31b698118ac8632af`; SHA-256 `c4fa9e41c59706335b155bd4f0fd10376a6a55300034b9f89cf20007ad5ecb19`. Figure 3: scripted preference demonstration and the record.

Article repository and media links use the reviewed root. Screenshots are credited as Noetarium under MIT; underlying records are attributed separately to ABS, 2021 Census, CC BY 4.0. The funds and other scenario quantities are labelled illustrative throughout.

## Package verification

- JSON, headline, date, summary, author, editor, contact and review boundaries checked.
- Three figure URLs and the cover checked against committed Git objects; cover is Figure 1.
- Strict UTF-8, Markdown whitespace and pinned repository targets checked for the package.
