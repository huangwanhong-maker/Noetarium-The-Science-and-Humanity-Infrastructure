# Editorial source record: Urban Studio tests public funding choices with city ballots and economic records

Prepared 21 November 2026, Asia/Tokyo. The article reports the reviewed implementation and its committed demonstration records. Existing local data products were inspected and simple counts recomputed read-only. Allocation searches, economic simulations and tests were not rerun for this article.

## Review boundary

- **Previous news root:** `94889840f48ea9b50090da6335f1b2103b7f082b`, covered by the AI case-study article.
- **Reviewed root:** `26d308ff89b15c87992ecf21c6f0c2ba41a97a9f`, committed 21 November 2026 at 15:00:58 +09:00, “Evolutionary allocation on real problems and records (ADR 0141)”.
- **Range:** one root commit, 47 files changed, 2,380 insertions and 48 deletions, including the heuresis pin update to `df25829bddf58e3b8f90f10ae7c95c3cd0afa9c5`.
- **Scope:** the five implemented additions in ADR 0141: benchmark readers, participatory-budget order search, learned rules on composed allocation problems, economic calibration and the economic evaluators exposed through the API and Urban Studio. Prior unfinished status in ADRs 0139 and 0140 is superseded for these additions.
- **Existing work:** modified project-evolution design documents, prototype scripts/results and the generativity note were outside this review. Existing news, reports and temporary notes were preserved. No unrelated files were edited.
- **Actions:** read-only Git and source inspection; parsing and counting existing data products; viewing and hashing two gallery images; primary-source browsing; writing and verifying this three-file package. No case acquisition, build, engine, allocation search, solver, economic simulation, scientific test suite, browser drive, model call, repository commit, push or publication was performed.

## Committed evidence inspected

Root paths below are at `26d308ff89b15c87992ecf21c6f0c2ba41a97a9f`.

- `development/decisions/0141-evolutionary-allocation-on-real-problems-and-records.md`, full decision: implementation scope, recorded benchmarks, Warsaw and Melbourne demonstrations, calibration and remaining work. Accepted provisionally. Search outputs and runtime figures are the project's reports, not results newly generated during editorial preparation.
- `development/release-notes/2026-11-21.md`, new section 5: five additions and their stated results. The article tightens rounded and general descriptions to the more specific decision and check sources.
- `docs/gallery.md`, new section 50.2 and credits: Melbourne's declared A$2 million fund; European calibration; two screenshots from the four-step browser drive; money re-spent versus declared care value; original data attribution.
- `applications/urban-studio/plugins/allocation/README.md`, changes: calibration and project-order tools, two new templates, API/studio scope and checks. Templates were read in full: `templates/melbourne-economy.json` and `templates/warsaw-orders.json`.
- `applications/urban-studio/plugins/allocation/tools/orders.py`, full source: project costs and approval ballots; comparison with recorded selection; three rule orders proposed to the search; search frontier and neighbourhood reporting. The record's Warsaw result used 200 generations; the template defaults to 100. The article does not claim its table is the result of freshly opening the default template.
- `domains/allocation/evolution/include/allocation/evolution/budget.hpp`, full source: budget decoding, maximal feasible selections under one budget, approval counts, unrepresented share, rule-order proposals and the frontier among retained selections. Seeded baselines are disclosed in the article. A maximal selection is not necessarily a globally optimal one.
- `domains/allocation/evolution/tests/check_budget.cpp`, main body: synthetic ten-project exhaustive subset comparison, feasible/maximal decoding, rule equivalences and seeded-search comparisons. This small known-answer exercise is separate from Warsaw's 138 projects; checks were read, not run.
- `applications/urban-studio/plugins/allocation/tools/_allocation.py`, new calibration and economy-case builder: eligibility population at least 500, claims of A$2,000 per person needing assistance, partial grants, month spacing, 24 periods, hypothetical model places and opening holdings, European calibration, separate economic and need-weighted log-value evaluators, and the two economic comparison principles.
- `domains/economics/ledger/include/economics/ledger/calibrate.hpp`, selected account-share, consumption-velocity and fitting source: shares read from accounts; one parameter matched by bisection conditional on opening balances and other settings; attainable range checked; unresolved quantities reported. The ratio used is household consumption over model money holdings, with a euro-area consumption/M1 target supplied by the data product.
- `domains/economics/ledger/tests/check_calibrate.cpp`, full check source: account shares, recoverable spending parameter, unreachable target, three-place calibration fixture and unidentified quantities. Its approximately 0.084 monthly spending parameter belongs to the three-place fixture; the Melbourne gallery's approximately 0.070 belongs to its own model. The article does not conflate them.
- `data/products/economy_habits.py`, full source: EU27 2022 input–output cells; euro-area household consumption; annual-average ECB M1; monthly ratio; cached reuse and credit. Its broad statement about euro-area input–output table availability is not adopted (see primary-source note below).
- `domains/allocation/evolution/tests/check_policies.cpp`, full source: 30 training and 30 held-out generated seven-area cases; all 5,040 orders per exact comparison; a 20% price increase after a positive grant; ratio of mean learned-rule value to mean exact optimum, versus per-case search. Reported 99.6% is aggregate performance within one generated family, not a guarantee on every case or a measured city result.
- `domains/allocation/evolution/tests/check_orlib.cpp`, selected composition and benchmark comparison: seven `mknap1` instances use the best of seeds 1, 2 and 3; three 100-item Chu–Beasley instances use one seed and 150 generations. Hard-case references are published best feasible values, not asserted global optima. Benchmark checks skip when files are absent.
- `data/products/or_library.py`, opening format, acquisition and cache policy: Python products and raw benchmark files. Generalised assignment files are read by the new parsers, but their composition as allocations remains future work; the article reports the composed knapsack results only.
- `api/tests/check_allocation.py` and `applications/urban-studio/tests/run-tests.mjs`, selected new tests: economic/density/learned-law evaluator access, budget orders, calibration and studio integration. The tests are code evidence, not newly executed validation. ADR 0141 reports 17 new API allocation checks (65 total) and three new studio checks (150 total).
- `applications/urban-studio/tests/drive-economy.mjs`, full source: four browser assertions, screenshots of the economy case and sampled order matrix. It takes no human preference decisions and calls no model for judgement. The article makes no survey claim.
- `domains/allocation/evolution/include/allocation/evolution/search.hpp`, selected assessment/comparison declarations: recorded resource checks, retained candidates and comparison under declared principles. The article describes the frontier of retained results and does not infer an exhaustive search of Warsaw or Melbourne.

## Data inspected without modification

- `data/cache/products/allocation/pabulib-Poland_Warszawa_2023.json`, SHA-256 `c9ca27f2e299e11cd2e8e2816c037046fc38ddc54ece42261b542638267fadd6`: 78,904 ballots, 138 projects, budget PLN 30,339,246. Read-only counting of the recorded selected-project indices confirmed 22 selected projects, 290,845 approval incidences met and 6,246 voters with none met: 7.915948% rounded to 7.9%. This verifies the recorded baseline, not the new search outputs or Equal Shares result.
- `data/cache/products/allocation/raw/Poland_Warszawa_2023.pb`, SHA-256 `b85ee36c8c698eb1d58748b9155834e123c84ced5de22d757e949203cc5c483d`: metadata inspected. The instance is labelled 2023 but its voting dates are 15–30 June 2022. The article states that distinction. Source URL: <https://pabulib.org/download/Poland_Warszawa_2023.pb>. Raw ballots are not copied into the article package.
- `data/cache/products/allocation/melbourne-areas.json`, SHA-256 `13ffbc63e7d37318dd2f245086c81d799983a8ac8561b0394b47a0471aaa90a8`: read-only eligibility/count calculation gives 13 areas, 2,237 people recorded as needing assistance and A$4,474,000 in claims under the illustrative A$2,000 rule. Area records are 2021 Census data, not current care assessments.
- `data/cache/products/economy-habits/eu27_2020-2022.json`, SHA-256 `8b7bc4e3d315f84ccc7fee0b3a80ae04fdfda11a6eecb8642414ae6d6935294b`: EU27 account shares and the constructed euro-area consumption/M1 ratio read in full. Monthly target approximately 0.051319. M1 is a monetary aggregate spanning more than household balances; the article describes the constructed ratio directly rather than calling it a direct observation of an individual household's spending behaviour.

## External primary sources

Opened during preparation on 21 November 2026:

- **Pabulib:** <https://pabulib.org/> for the repository and data context; the exact historical instance and dates were read from its existing cached file. The dataset link above is credited directly. No new raw-data download or permission to redistribute its files is claimed.
- **Method of Equal Shares, mathematical fairness guarantees:** <https://equalshares.net/benefits/mathematical-guarantees/>. Read for the distinction between proportional group-representation guarantees and aggregate counts of approvals or voters left with nothing. No claim that Noetarium's search satisfies stronger guarantees is made.
- **Eurostat, information on supply, use and input–output tables:** <https://ec.europa.eu/eurostat/web/esa-supply-use-input-tables/information-data>. Describes domestic/import relationships and inter-industry accounts. It explicitly states that consolidated European tables are compiled for both the EU and the euro area. The code/decision's general “no input–output table is published for the euro area” statement is therefore not repeated. Availability for the precise dataset/year/structure used by the project was not independently resolved; the article simply states which cached records it uses.
- **ECB, monetary aggregates:** <https://www.ecb.europa.eu/stats/money_credit_banking/monetary_aggregates/html/index.en.html>. Confirms the M1 definition and its money-holding sector. The ECB Data Portal methodology URL first attempted returned 503; the ECB's main statistics page was read instead. The 2022 values in the article's calibration context were inspected in the project's cached product, not independently re-fetched from the provider.
- **J. E. Beasley, OR-Library multidimensional knapsack descriptions:** <https://people.brunel.ac.uk/~mastjjb/jeb/orlib/mknapinfo.html>. Confirms the seven `mknap1` test instances and the Chu–Beasley files and best-feasible reference values. Performance results belong to Noetarium's committed record, not the benchmark publisher.

No long passage is quoted. Source-derived prose is limited to the relevant methodological context; figures and table values are attributed separately to the project and its data sources.

## Scientific and policy boundaries

- Warsaw order is a selection sequence, not a claim about historical payment dates. Melbourne order explicitly includes month-spaced payments in a hypothetical economy.
- Warsaw results are counterfactual selections evaluated on recorded approval ballots, not a new municipal decision, adoption or measured social benefit. Table figures for the searched orders, Equal Shares and cost-normalised greedy are attributed to ADR 0141; only the recorded baseline was independently recounted here.
- An approval count sums voter–project pairs and can count the same person several times. Unrepresented share and approval totals are declared objectives. Improvements on them do not establish greater proportionality or project quality.
- Extended justified representation was not checked at the dataset's scale. The article does not assert that Equal Shares' representation guarantees transfer to the evolved alternatives. The reported frontier is among retained candidates, not a proof of global optimality.
- Melbourne's fund, claim costs, eligibility threshold, opening holdings, representative agents, grant spacing and care-value formula are declarations. Fully meeting an area's claim is not proof that its residents received effective care.
- European national/aggregate domestic-consumption shares stand in for city-area purchasing. EU27 accounts and euro-area money also have different geographical coverage. The calibration does not establish local household behaviour, all model parameters or out-of-sample prediction accuracy.
- Unidentified assumptions include cash-shortage behaviour, outside spending and idle holdings. Accounting consistency concerns the model's books. It does not validate real economic effects or certify a public programme.
- Cumulative re-spending can exceed the original grant through repeated transactions. It is not a measurement of extra wealth or comprehensive welfare. The need-based formula is a declared, need-weighted log function, not measured benefit.
- The Melbourne comparison uses total grant-related local re-spending and the number of areas below the declared A$100,000 re-spending threshold. The care-value reading is displayed separately. Four of eight undominated retained plans is specific to that comparison and recorded run.
- Some resource decoders can count a zero award as a grant. The article describes positive funding and fulfilled claims rather than repeating the screenshot's “every area granted” as a claim that every area received money.
- Order-matrix crosses are counterexamples found at sampled states. Absence of a cross is not a general proof of independence. The record is a project journal, not an external audit or preregistration.
- Benchmark and policy comparisons have their own training/search budgets and synthetic-instance scope. They do not establish a universal solver or guarantee 99.6% performance for each unseen problem or real city.
- Future urban-development and risk-management uses are prospective. Local calibration, appropriate representation criteria, participation and outcome evidence remain substantive work.

## Media

Both new gallery screenshots were viewed at their existing local paths; local bytes matched the reviewed Git blobs. They were made by the committed browser-drive procedure, not regenerated for the article.

- `assets/gallery/allocation-economy-01-field-and-allocation.jpg`: blob `5c4876959a2aa4bfd23f3b6ff4d01c1710bfa21e`; SHA-256 `f7df8fee08f4f4a0cc59bba7903cf6ab25e4d088092efc55b75f229a8974915d`. Figure 1 and cover: calibration notes, retained allocations and one allocation on Melbourne's areas.
- `assets/gallery/allocation-economy-02-commutation.jpg`: blob `622093fc9a1e1d1738c3f46f8cde8e96653eed15`; SHA-256 `95f34b00f5f7c06481fcfdb059b7eeb2ce1ba372c00207df6c5f764b9f74abcb`. Figure 2: sampled grant-order tests, resource checks, comparison controls and record. No resident/model choices are reported from this image.

Credits: Noetarium screenshots under MIT; underlying area records ABS, 2021 Census, CC BY 4.0; economic inputs Eurostat and ECB with source acknowledgement. Pabulib is credited for Warsaw's historical ballots in the text. No raw ballot or benchmark file is redistributed.

## Package verification

- Publishing JSON parses; headline, date, summary, visible author/editor/email credits and review pins match. The previous pin matches the preceding news package's reviewed root.
- All three files pass strict UTF-8, replacement-character and trailing-whitespace checks. The article has approximately 1,407 words excluding link destinations.
- All five article project/image links name existing Git objects at the reviewed root. Two figures are present, and the cover matches the first image. Local screenshot bytes were checked against their committed blobs as recorded above.
- At completion, HEAD is the reviewed root; the local origin/main reference still points to the preceding root, `94889840f48ea9b50090da6335f1b2103b7f082b`. A GitHub API check was inaccessible to the browser tool, and the raw pinned decision returned a cache miss. Public availability of the pinned source/image URLs is therefore unverified; no push was performed.
- Earlier packages and unrelated work were preserved. Prepared locally for review; not published.

