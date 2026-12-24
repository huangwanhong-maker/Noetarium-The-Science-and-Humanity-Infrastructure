# Editorial source record: evolutionary search for social needs

Prepared 18 November 2026, Asia/Tokyo.

## Scope

- Previous coverage: population dynamics, root `25326cb3d4043734a8277feb193d2edac07673ad`.
- New reviewed root: `541d45c1e1136c46f8218096c50096a09d67ce13`, “Needs, explored and validated by evolution, in the Urban Studio (ADR 0125)”. One root commit, 76 files changed, 8,855 insertions and 30 deletions.
- New foundation pointers observed: heuresis `2f8bd9a1a37995adca501366b11506d201570ab4`; peira `df05116cd2a10b389c8e417eff6eea9180f27c7d`; tyche `f4c3324f044541a3b585ca2cc8757b997f7887b1`.
- Initial status: existing untracked temporary note and docs/news; no tracked modifications. No AGENTS.md found by repository file search.
- Read pinned objects and verified committed gallery images. Wrote only this article, its publishing JSON and source record. No application build, model run, full test suite, acquisition, server, language-model request, commit, push or publication.

## Repository sources reviewed

- Root log, diff/stat, `development/release-notes/2026-11-18.md` and gallery diff.
- `development/decisions/0125-the-evolutionary-exploration-and-validation-of-needs.md`: domain, configurable evolution, statistical protocol, model proposals, example and limitations.
- `applications/urban-studio/plugins/needs/README.md`: interface, three tools, example and declared simulation assumptions.
- `research/experiments/2026-11-18-needs-in-melbourne/README.md`, `summary.json`, `kept.csv` and targeted `run.py`: reported run and strategy comparisons; discovery statistics exported separately from confirmation estimates.
- `domains/needs/theory/needs-and-their-discovery.md`, targeted protocol, caveats and language sections.
- `data/products/needs_tables.py`, targeted source tables, age encoding, indicator denominators, area attributes, care suppliers and declared assumptions.
- `domains/needs/search/include/needs/search/search.hpp`, confirmation sequence: journal registration precedes reading confirmation outcomes; p-values are converted with `calibrate_mixture`; e-LOND uses the resulting e-value, not a direct p-versus-alpha comparison.
- `domains/needs/search/tests/check_search.cpp`, targeted checks for confirmation-outcome permutation, planted/null examples, resumption, registration order and altered journal entries. Read as test expectations, not executed.
- `api/python/science/needs.py`: proposal schema, vocabulary and best-discovery-statements prompt; model role and refusal semantics.
- `api/cpp/science/needs.hpp`, targeted `describe`: indicator values supplied to the proposer are computed on discovery only, despite the Python prompt's shorthand “over everyone”.
- `docs/gallery.md`, section 45 and credits/capture notes. The gallery reports a model-assisted capture; no model was called for this editorial review.

## External primary sources

Opened live:

- ABS 2021 Census Dictionary, Core activity need for assistance (ASSNP): https://www.abs.gov.au/census/guide-census-data/census-dictionary/2021/variables-topic/disability-and-carers/core-activity-need-assistance-assnp — definition, core activities, reasons and scope. The article's distinction between needing help and lacking provision follows what this variable measures; it is not an estimate of unmet services.
- Xu, Z. and Ramdas, A. (2024), Online multiple testing with e-values, AISTATS/PMLR 238:3997–4005: https://proceedings.mlr.press/v238/xu24a.html — e-LOND and false-discovery control under dependence. Read abstract and publication metadata; search also returned the theorem's requirement of e-values. This research does not certify the project's implementation or the validity of its clustered census inference.

## Audit of committed results

Parsed `summary.json` and `kept.csv` directly from the reviewed Git root:

- Ten generations; 537 evaluated statements; 55 admissions; 18 retirements; 37 kept. Arithmetic: 55 - 18 = 37.
- Summary records 28 confirmations over all 55 admissions. Of the 37 active CSV rows, 19 have `confirmed=True` and 18 do not. Do not say 28 of the 37 active statements are confirmed.
- Kept domains: 15 income, 10 carer-support, 12 care. Standing labels: 19 robust, 18 supported.
- Causal result: 36 undecided, one holds. Avoid the release/decision record's blanket claim that none has causal support; a model-conditioned result is still not a demonstrated causal effect in the world.
- Holdout: 118 queries, nine disclosed validation values, budget 100 and 91 remaining. The disclosure budget is not the number of queries.
- First income statement's discovery rates: 0.5577012204541943 versus 0.1698128204109208; confirmed. Its text uses `age <= 20 and area != Southbank`. Age is an age-band lower-bound code: income-eligible bands 15 and 20 represent ages 15–24, not everyone aged 20 or younger.
- The care statement `age > 65 and household_income <= 1968` has discovery rates 0.5318860244233379 versus 0.010434227912698775 and `confirmed=False`. With lower-bound coding, `age > 65` selects 75–84 and 85-plus, not all people aged over 65. Article uses “older-age group” and does not repeat the source's imprecise age wording.
- `run.py` confirms `group_value` and `reference_value` are discovery-stage quantities. They must not be presented as confirmation estimates or full-city prevalence estimates.
- Reported partition counts are 174 discovery, 73 validation and 95 confirmation areas with rows, 342 in total; the prepared dataset lists 353 areas and some have no row. Article describes the approximate allocation without implying exactly half/quarter counts.
- The reported 1.82 seconds is a project run on an unspecified machine, not an independently reproduced benchmark, and is omitted.
- Single-run strategy comparisons are not used to rank algorithms; repeated testing across alternative configurations is not claimed to have a joint, independently validated error guarantee.

## Media

Three images were visually inspected, decoded at 1600 × 1060 and verified byte-identical to their blobs at the reviewed root:

- `urban-needs-03-field.jpg`: SHA-256 `ff4500d7ca9f9b85ce23fb3539f213218fa6e943c776ce41ab1d17ca07ff4231`.
- `urban-needs-04-opened.jpg`: SHA-256 `2b99ad920dbd8a38395cc8d53d36377f34cd2645079d67d3b94800b465bc065b`.
- `urban-needs-06-ledger.jpg`: SHA-256 `c1c5c9874facb85adc76e57201f869d87213379d2921bc0ec09258c2a0489bc8`.

The selected field image shows the default plus-survival run and its 537/37/55/28 counts. Captions distinguish project classifications from census measurements. The opened statement is a different, confirmed care statement; it is not the 53%-versus-1% unconfirmed example discussed in the preceding paragraph. All image links are commit-pinned. Screenshot MIT attribution is separate from ABS and CLUE CC BY 4.0 attribution.

## Editorial boundaries

- Social need depends on a declared standard. An indicator difference alone does not establish hardship, unmet care, an entitlement or a policy priority.
- Assistance is measured by the census's specific questions. Income under A$500 is a demonstration threshold, not an official poverty designation; unpaid caring is not a direct measure of carer burden or unmet support.
- Rows aggregate sex/age groups within areas. Household income, tenancy and mobility attributes are area-level and must not be assigned to every resident individually.
- Do not identify low-income young groups as students, or high-assistance areas as aged-care homes, solely from these patterns. The latter explanation is explicitly marked as requiring evidence.
- A discovery-stage gap can remain unconfirmed; absence of confirmation is not proof of no gap. Related retained statements need not denote distinct needs.
- e-LOND's target concerns a sequence-level expected false-discovery proportion under valid statistical inputs. It is not a guarantee of truth for each statement, independent validation of this implementation, or protection from measurement bias or all later analyst adaptation.
- A census full count is treated here as a clustered sample of a generating process. Confirmation is within the same source, not prospective replication or another study.
- The reusable holdout limits information disclosed from validation. No claim that a search “cannot deceive itself” or “confirms only what holds” is repeated.
- Hash-linked journal consistency is not independently anchored, immutable certification or external preregistration.
- Capacity per floor area, catchment, causal graph and entitlement rules are declared examples. Their outputs do not demonstrate actual shortages or intervention effects.
- No clinical guidance, service allocation decision, municipal deployment, policy outcome or independently measured social benefit is claimed.
- Future research, engagement and planning uses are prospective. No new interviews, surveys or observations were conducted for the article.

## Package verification

Passed final consistency checks of matching title, summary, date and visible credits; UTF-8 integrity; three images and the cover image; five pinned repository/image links; and existence of every linked Git object. Article length is 1,268 whitespace-delimited words including summary, captions and credits.

Reviewed HEAD remains `541d45c1e1136c46f8218096c50096a09d67ce13`, with no staged or unstaged tracked modifications. Status still lists the existing untracked temporary note and docs/news. Application suites were not rerun for these editorial-only files.
