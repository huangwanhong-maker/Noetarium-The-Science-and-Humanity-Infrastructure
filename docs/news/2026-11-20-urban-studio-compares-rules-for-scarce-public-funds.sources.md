# Editorial source record: Urban Studio compares rules for distributing scarce public funds

Prepared 20 November 2026, Asia/Tokyo.

## Scope and provenance

- **Previous reviewed root:** `d082a809485571a37cf208af2b39135e1ecd778c`, the boundary of the preceding critical-transition article.
- **Reviewed root:** `43302c976a3d876499f6c87930fc606d9cf53a18`, “Allocation under scarcity: who first, what and how much, and by what procedure (ADR 0136)”, committed 20 November 2026 at 15:18:07 +09:00.
- **Range:** one root commit; 67 files changed, 8,753 insertions and 15 deletions. The nomos submodule changes from `61a022b7f83a4df40f008892a5adbe8279f3c4f7` to `e7de77546f026e39a2c4aa84ba3df72426b58497`.
- **Focus:** the Urban Studio plug-in, allocation comparisons, stated principles and the three prepared cases. The article does not repeat the survey's broader impossibility or novelty claims as independently established results.
- **Preparation:** committed source and image inspection, live primary-source browsing and read-only arithmetic on existing cached products. No engine, application server, model, solver, build or test suite was run; no dataset was acquired; no commit, push or publication was performed for this package.
- **Existing work:** modified and untracked development ideas, the temporary note, previous news and `docs/reports/` were preserved. Only this package's three files were added.

## Committed evidence inspected

All root paths refer to `43302c976a3d876499f6c87930fc606d9cf53a18`:

- `development/decisions/0136-allocation-under-scarcity.md` and `development/release-notes/2026-11-20.md`: implemented scope, recorded case outputs, data sources and planned work. The check counts recorded by the release are 50 in nomos, 84 in the domain, 30 at the API, 10 in the data library, 19 for visualization and 10 added in the Urban Studio suite; these were not rerun for the article.
- `domains/allocation/README.md` and `domains/allocation/theory/allocation-under-scarcity.md`: stages, shares of the remaining pool, residual claims, partial comparison under several declared principles, finite candidate sets, recorded procedure, appeals and incidence assumptions.
- `applications/urban-studio/plugins/allocation/README.md`: the page and tools, three templates, draft status and scope of model assistance.
- `applications/urban-studio/plugins/allocation/templates/{england-councils,melbourne-care,warsaw-budget}.json`: declared funds and policy settings, source years and the Warsaw default satisfaction setting, cost.
- `applications/urban-studio/plugins/allocation/tools/_allocation.py`: the exact English and Melbourne rounds, declared principles and per-person readings; the budget rule configurations and comparison with recorded project selections.
- `applications/urban-studio/plugins/allocation/tools/budget.py`: comparison of greedy, equal shares and sequential Phragmén, the definition of voters with no approved project funded and the scope of representation checks.
- `applications/urban-studio/plugins/allocation/tools/targeting.py`: the fund is distributed to selected neighbourhoods in proportion to population; the target share assumes each area spreads its award over its population. Re-spending and capitalisation use declared responses.
- `applications/urban-studio/plugins/allocation/routes.py`, selected excerpts: proposed stages and articulated appeals remain proposals until a person takes or files them. The article does not claim that models choose allocations or determine an appeal's merits.
- `api/tests/check_allocation.py`, selected assertions: stage reasons, conservation examples, dominance comparisons, record and review sequencing, an upheld correction changing all three awards in a small example, relevance and ethicality left undecided, and stand-in model handling.
- `applications/urban-studio/tests/run-tests.mjs`, allocation section: conditional checks of England's distribution and comparison, the whole-round effect of an appeal, the targeting exercise, Melbourne's pivot and Warsaw's greedy selection matching the recorded selection. Source assertions were inspected, not executed.
- `data/products/allocation_cases.py`, `data/formats/pabulib.py` and registry entries `mhclg-iod-2025.json` and `pabulib.json`: data transformations, approval ballots, source and licensing statements, small-area deprivation rates multiplied by population denominators, and the Melbourne source fields.
- `docs/gallery.md`, section 50: the six allocation images and the case descriptions. The three selected images were also inspected directly.

## Primary external sources checked live

- **Pabulib:** https://pabulib.org/
  - Its Warsaw 2023 entry states 78,904 votes, 138 projects, approval voting and budget PLN 30,339,246. These agree with the prepared case.
  - It identifies the dataset as municipal participatory budgeting; the article calls it the dataset labelled Warszawa 2023 and does not infer the calendar date when ballots were cast.
- **Method of Equal Shares:** https://equalshares.net/ and https://equalshares.net/implementation/
  - The method's own site explains equal notional budget shares supporting approved projects. Used for this mechanism only. Its promotional claims of fairness and representation guarantees are not treated as this implementation's verified properties on all 78,904 ballots.
- **MHCLG, English indices of deprivation 2025:** https://www.gov.uk/government/statistics/english-indices-of-deprivation-2025
  - The official publication page identifies the data and File 7, which the project reads.
  - **Statistical release:** https://www.gov.uk/government/statistics/english-indices-of-deprivation-2025/english-indices-of-deprivation-2025-statistical-release
  - **FAQ:** https://www.gov.uk/government/statistics/english-indices-of-deprivation-2025/english-indices-of-deprivation-2025-frequently-asked-questions
  - The release explains that the indices are relative area measures, do not identify individual deprived people and are not absolute measures over time. Its income domain is a population proportion. The article distinguishes aggregate estimated income deprivation from a description of every resident.
- **ABS, 2021 Census dictionary, Core activity need for assistance (ASSNP):** https://www.abs.gov.au/census/guide-census-data/census-dictionary/2021/variables-topic/disability-and-carers/core-activity-need-assistance-assnp
  - The definition concerns assistance with self-care, mobility or communication because of long-term conditions, disability or older age. It is not a comprehensive measure of every care or disability need. The article retains the narrower variable name and 2021 reference period.

## Read-only checks on existing data products

No source products were regenerated and no allocation algorithm was rerun:

- `data/cache/products/allocation/england-iod2025.json`, SHA-256 `c34229aec627875f8f7a7d0e9638255a2aa8a4073eb03b424f2807596beed984`:
  - 296 districts and 33,755 small areas.
  - Summing the prepared income-deprived population in the most deprived decile and dividing by its total population gives `0.549820229777397...`, the fund share under proportional-to-population awards and uniform within-area allocation.
  - The share of the prepared estimated income-deprived population outside that decile is `0.761846610603839...`.
  - These independently reproduce the rounded 55% and 76% arithmetic from the cached aggregate fields; they do not test actual programme receipt or audit the source-to-product transformation.
- `data/cache/products/allocation/pabulib-Poland_Warszawa_2023.json`, SHA-256 `c9ca27f2e299e11cd2e8e2816c037046fc38ddc54ece42261b542638267fadd6`:
  - 78,904 approval sets, 138 projects, 22 recorded selections and budget PLN 30,339,246.
  - Direct intersection of each approval set with the recorded selection finds 6,246 voters with no approved project selected, `0.079159484943729083`, or 7.9% rounded.
  - The equal-shares 60-project and 4.7% results are reported from the committed release and inspected screenshot. The solver was not rerun to reproduce them in this editorial session.

## Meaning and limits of the comparisons

- England's £1 billion and Melbourne's A$2 million funds, per-person claims, eligibility, stage shares and bands are illustrative project declarations. Neither is an official grant programme or recommendation.
- A funding stage takes a share of what remains. Moving the Melbourne low-income proportional stage before the priority stage changes the later pool; the article does not imply a fixed three-quarter/one-quarter split survives reversal.
- The Melbourne case applies a declared 500-person eligibility threshold. The article does not equate failing that threshold with an area having no residents or no care needs. Its low-income measure follows the prepared needs product's cutoff, not an asserted official poverty threshold.
- The shortfall criterion is evaluated on outcomes per person needing assistance; the article does not misreport it as a simple count of areas.
- “Undominated” is relative to the compared options and declared criteria. It does not establish justice, optimality among all policies, or absence of harmful consequences.
- The diagram's order groups entities by the first stage giving an award, then by the award's size within a stage. It is not a schedule of when actual public payments occur.
- “No approved project funded” is a ballot-representation measure. It is not absence of all benefit, a welfare estimate or evidence of discriminatory treatment. Number of projects funded is not a quality score.
- Full EJR checking in the tool enumerates voter groups only for small cases; the Warsaw display explicitly does not claim to perform it at this scale.
- Review outcomes are recorded human decisions; an upheld correction triggers recomputation for all affected recipients. Named sources and a consistent journal do not establish the truth of inputs or the ethical acceptability of the rule.
- Re-spending and capitalisation calculations depend on declared shares and responses, without observed counterfactual outcomes. They are not measured multipliers or urban impact evaluations.

## Media

Three selected images were visually inspected. Local bytes matched the corresponding committed blobs at the reviewed root:

- `assets/gallery/allocation-06-warsaw.jpg`: blob `52a3981400d80ead2e385a1ff31e3d4b46f1db8b`; SHA-256 `46737e07559b29bcef87b8089b59829b97f86b15659d3b2d1576166484cfe07c`. Figure 1 and cover: Warsaw rule table and neighbourhood comparison.
- `assets/gallery/allocation-01-channel.jpg`: blob `ead95a957e2d11e79a36ec940a80fa8df2f0c7bd`; SHA-256 `9e5e0792627a51e0baa2594c8256d0fe412747410b4806a871c2bccd8913b544`. Figure 2: the illustrative English fund and its two stages.
- `assets/gallery/allocation-05-melbourne.jpg`: blob `1706cf17f8233b59221fe47abf83b40b2e5fe18d`; SHA-256 `560567b8158d18b1e8d3bf2da7b246f0670a1a71afa9ad1fc564573d2f95cc60`. Figure 3: the Melbourne care scenario, two undominated options and amounts at stake.

Article repository and image URLs are pinned to `43302c976a3d876499f6c87930fc606d9cf53a18`. Screenshots are credited as Noetarium under MIT. Underlying MHCLG and ABS credits remain distinct. The Pabulib view contains derived results; no raw ballots are reproduced or added to the package.

## Package verification

- JSON, title, summary, date, author, editor, email and commit boundaries checked.
- Three figure links and the cover checked against committed Git objects; cover is Figure 1.
- Strict UTF-8, whitespace and repository link targets checked for this package.
- Article length is approximately 1,280 whitespace-delimited words, including title, summary, captions and credits.
