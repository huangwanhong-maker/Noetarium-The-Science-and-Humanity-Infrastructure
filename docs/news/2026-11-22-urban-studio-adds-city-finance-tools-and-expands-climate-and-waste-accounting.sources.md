# Editorial source record: Urban Studio adds city finance tools and expands climate and waste accounting

Prepared 22 November 2026, Asia/Tokyo. One article covers the two new committed updates after the preceding merged package. Calculations and demonstrations are reported from pinned sources; no engine, simulation or scientific test was rerun for this article.

## Review boundary

- **Previous news root:** `1325f99d486341dcf498b41fb4796b9b8533580e`.
- **Reviewed root:** `7036f702c05f75f26af8a55c1b9f03f93293f996`.
- **Commits:** `63a38da1f9badee38db374a5c476e15ed624b437` (22 November 2026, 04:07:04 +09:00, ADRs 0144–0146) and `7036f702c05f75f26af8a55c1b9f03f93293f996` (04:42:10 +09:00, ADRs 0147–0148).
- **Range:** 83 files changed, 11,652 insertions and 23 deletions. The kybernesis pin advances to `3bf29cc16edee54a0747c0527b25d11782286110`.
- **Scope:** programme evidence and ordinal scorecards; fiscal scenarios and national local-government data; land value capture and readjustment; emissions inventories and mitigation overlap; municipal waste accounts. One coherent news package is used, following the user's preference to merge related stories.
- **Existing work:** at the start, risk/vulnerability/well-being implementation files, data work and ADRs 0149–0150 were modified or untracked. They are excluded from this review. Existing news, reports and temporary notes were preserved. All implementation claims use committed Git objects at the reviewed root, including files whose working versions are changing.
- **Actions:** read-only Git/source review, cached-data inspection and counting, primary-source browsing, followed by writing and checking this editorial package. No application, engine, solver, simulation, scientific test suite, model call, build, acquisition pipeline, figure generator, repository commit, push or publication was run.

## Committed design and implementation evidence

All root paths below refer to `7036f702c05f75f26af8a55c1b9f03f93293f996`.

- `development/release-notes/2026-11-22.md`, sections 2 and 3: all five decisions, illustrative results, new plug-in and materials tools.
- `development/decisions/0144-knowledge-programmes-and-scorecards.md`, full source: ordinal aggregation, declared numeric values, score evidence, assessors, needs/actions/results and contribution requirements. Nine needs, one unreached, and two of three supported claims are from the invented cohort. Independent substantiation, follow-up non-response and versioned published scorecards remain unfinished. The module does not identify causal contributions independently of supplied evidence grades and rival explanations.
- `development/decisions/0145-the-finances-of-local-governments.md`, full source: accounts mapped by a caller's chart, ratios stated through terms, declared thresholds, projections, debt-service floor, stock ceiling, Eurostat S1313 and debt paths. The article describes conditional model capacity, not a legal borrowing limit or a validated credit rating. Its earlier remaining-work reference to land value capture is superseded by ADR 0146.
- `development/decisions/0146-land-value-capture-and-readjustment.md`, full source: values with/without a project supplied as counterfactuals, instruments and payer streams, cost recovery versus capture of uplift versus statutory rate, combined charges, land-area/value identities and plot assignment. Estimating uplift, incidence, owner consent and automatic transfer of captured revenue into fiscal projections remain unfinished.
- `development/decisions/0147-community-emissions-and-their-mitigation.md`, full source: GPC-structured entries, reporting levels and gaps, declared warming potentials, simple uncertainty, overlapping measures, Shapley attribution and pathways. Records the invented seven-measure results of approximately 0.85 versus 0.87 Mt and the missed 2030 target. Complete reporting forms, factor libraries, demand transfers, discounting and correlated uncertainty remain unfinished.
- `development/decisions/0148-municipal-solid-waste-and-sdg-11-6-1.md`, full source: stratified clustered generation estimate, cumulative facility criteria, gate accounting of residues, indicator and survey interval. The template criteria are placeholders; the published WaCT checklist was not transcribed into the implementation. Facility measurement error is not included in the carried interval.
- `applications/urban-studio/plugins/programmes/README.md`: five tools, invented three-city cohort, invented public accounts and tram scenario, distinct Eurostat sector example.
- `applications/urban-studio/plugins/materials/README.md`, selected new descriptions: inventory, mitigation and waste templates, invented town/city records and data context. Older material-stock and input–output footprint functions are not presented as new.
- `applications/urban-studio/plugins/programmes/tools/capture.py`, selected output and readjustment sections: displayed present values, separate cost/uplift ratios, diverted revenue, combined-charge warnings, plot settlements and declared limits.
- `applications/urban-studio/plugins/materials/tools/mitigation.py`, selected output/pathway sections: standalone, ordered and Shapley reductions; joint/overlap values; declared growth, staged measures and target gap. The standalone curve's full-effect figures are distinct from the time-path scenario.
- `applications/urban-studio/plugins/materials/templates/a-towns-emissions.json`, selected declarations: invented 2024 inventory, BASIC+ reporting, energy/waste growth 1% annually, transport growth 1.5%, 2030 target reduction 40% and projection through 2035. These template settings are distinguished from the tool's different defaults.
- `domains/industrial-ecology/emissions/include/industrial_ecology/emissions/emissions.hpp`, selected uncertainty and curve declarations: independence assumption, Shapley calculation, joint saving and overlap. Source was read, not independently validated as a complete standards implementation.
- `domains/industrial-ecology/waste/include/industrial_ecology/waste/waste.hpp`, selected flow and interval source: recovered quantities and disposal gate weights, residue imbalance, controlled quantities, total-generation denominator and survey-bound propagation.
- `data/products/local_government_finance.py`, opening metadata and final product construction: Eurostat gov_10a_main, fourth-quarter gov_10q_ggdebt and nama_10_gdp; local-government sector S1313; country versus aggregate flags; derived primary balances, effective rates and stock-flow adjustments.

## Check sources and examples

These were inspected as source evidence, not executed:

- `api/tests/check_programmes.py`, selected assertions: ordinal parts and profile, evidence missing from a score, nine needs, six action states, unaddressed rival, conditional loan capacity and the France sector example. Two contribution claims pass the fictional requirements; this is not an evaluation of an actual capacity-building programme.
- `api/tests/check_emissions.py`, full check source: entry validation, reporting-level completeness, explicit missing categories and the 400-tonne two-measure fixture. Efficiency alone saves 80 t, cleaner energy alone 200 t, joint saving 240 t and overlap 40 t. Ordered allocations are 80/160 or 40/200, giving Shapley credits 60/180. These values are worked expectations in the committed check, not a new emissions forecast.
- The same emissions check states that the invented town is BASIC-complete but BASIC+-incomplete because livestock is not estimated. The article retains that limitation beside its mitigation/pathway results.
- `applications/urban-studio/plugins/materials/templates/data/measures.csv`: seven invented measures, reductions, annual costs, start years and ramp durations. `inventory.csv`, selected entries: activity, factors, uncertainty inputs, notation and flags. These are scenario declarations, not observed city emissions or a sourced factor library.
- `api/tests/check_waste.py`, selected assertions: hand-worked survey total/variance, facility ladder, 0.4 t recovered plus 2.6 t disposed counting 3 t under control, residue imbalance and indicator interval. The final full-template assertions were not separately rerun.
- `applications/urban-studio/plugins/materials/templates/data/waste-ladder.csv`: invented criteria for cumulative levels. No claim is made that this file reproduces the official WaCT checklist.
- `domains/economics/capture/tests/check_capture.cpp`, selected final checks: excessive combined charges, area/value balances, reserve revenue and a small assignment compared with enumeration.

The article's 77% cost recovery, 82% uplift capture, seven-measure 0.85/0.87 Mt comparison and approximately 0.46 Mt 2030 gap are attributed to the committed demonstration record. The illustrative figures do not establish empirical investment returns, real emissions savings or programme effects.

## Cached real-data inspection

`data/cache/products/local-government-finance/eurostat-s1313.json` was read without modification. SHA-256: `135703056f4616edfe0fc725665e2a05fb5f12f6ea275491f489ba94003357c3`.

- Sector: `S1313 (local government)`.
- 32 entries: 28 countries and four marked aggregates, EA19, EA20, EA21 and EU27_2020.
- Germany and France each have 25 non-missing year-end debt observations from 2000 through 2024 in the inspected product.
- Product retrieval stamp: `2026-11-21T17:41:42+00:00`.
- The article uses the country/aggregate scope and describes the studio's France example. It does not report an actual municipality's fiscal position or claim that the displayed country records were re-fetched or independently reconciled to the providers during this editorial task.

## External primary sources

Browsed on 22 November 2026:

- **GHG Protocol, GHG Protocol for Cities:** <https://ghgprotocol.org/ghg-protocol-cities>. Publisher overview read for GPC 1.1 and its community-scale accounting purpose. The full standard was not independently audited against every implementation path. No claim of certification, official endorsement or complete reporting-form support is made.
- **UN SDG metadata for indicator 11.6.1**, version updated 23 April 2025: <https://unstats.un.org/sdgs/metadata/files/Metadata-11-06-01.pdf>. Definition and relevant controlled-facility/accounting passages consulted. Supports the distinction between waste amounts managed under control and population access to collection; the article reports the former indicator.
- **UN-Habitat, Waste Wise Cities Tool:** <https://unhabitat.org/knowledge/publications/waste-wise-cities-tool>. Search results supplied the publisher's seven-step/household-survey description, but opening the page and a brief-note PDF returned 403. Those attempts are not represented as reading the full checklist or guide. The article cites the accessible official SDG metadata for its indicator explanation.
- **Eurostat, government finance statistics overview:** <https://ec.europa.eu/eurostat/web/government-finance-statistics/overview>. Page accessed for provider context; the detailed metadata endpoint attempted was inaccessible to the browser tool. The article's specific S1313 scope and counts come from the inspected data product and its pinned acquisition source, not a claim of fresh provider-level validation.

External material is briefly paraphrased. No long quotation is used. Project demonstrations supply the numerical examples; standards sources supply methodological context, not endorsement of the software.

## Scientific and operational boundaries

- The programme cohort, municipal accounts, tram parcels, emissions town and waste city are invented. Their evidence ratings and outcomes are not observations of real cities.
- Programme contribution is conditional on declared evidence and whether rivals are recorded as addressed. Independent substantiation and field evaluation are substantive future work.
- Ordinal scores preserve order; numerical means require a declared numerical interpretation. The article does not endorse an arbitrary capacity index or equate ordinal levels with equal intervals.
- Finance calculations depend on the stated chart, cash flows, growth, loan terms and thresholds. National S1313 data must not be presented as individual-city accounts. Historical-variation fans are not default probabilities, credit ratings or a statutory capacity assessment.
- Land uplift is an input counterfactual, not estimated by the module. A combined charge exceeding uplift is an accounting flag, not an automatic legal conclusion. Plot assignment does not settle owners' preferences or consent.
- Climate reductions depend on declared activity/factor scalings and the entered inventory. Incomplete BASIC+ categories remain unknown; omitted categories are not assumed to have zero real emissions. Full-effect curves differ from ramped, growing pathways.
- Shapley attribution averages modelled marginal savings across orders; it is not evidence of actual abatement or a uniquely correct ethical credit allocation. Transfers between entries need additional modelling.
- Emissions uncertainty uses a simple independence approximation and does not capture shared-factor correlations. Waste intervals propagate household-survey uncertainty while treating facility amounts as measured inputs and classification criteria as declared.
- The waste tool's control ladder is not the complete published WaCT instrument. The account does not establish that an actual facility complies with UN guidance or local regulations.
- Captured revenue is not yet automatically carried into fiscal projections, and the waste account is not joined to the GPC inventory. The headline and body describe several tools, not a completed cross-sector decision pipeline.
- Prospective value for urban planning and risk management is an editorial implication. No claim of deployed city use or improved real-world outcomes is made.

## Gallery and publication

No gallery images were added or changed in the reviewed range. The article uses the small emissions-attribution table and no image; optional cover URL and credit are empty. It does not reuse an older screenshot as evidence of the new plug-in or templates.

## Package verification

- Publishing JSON parses; headline, summary, date, slug and visible author/editor/email credits match. The previous pin matches the preceding merged package's reviewed root.
- All three files pass strict UTF-8, replacement-character and trailing-whitespace checks. The article is approximately 1,329 words excluding link destinations.
- All seven article repository links name Git objects at the reviewed root. There is no article image, and both optional cover fields are empty.
- Previous news and unrelated work were preserved. The review remains anchored to the two stated commits. Prepared locally for review; not published.

