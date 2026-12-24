# Editorial source record: Urban Studio maps city indicators across scales

Prepared 18 November 2026, Asia/Tokyo.

## Scope

- Previous reviewed root: `f5ab1a61af809f4f5f5ef1b8cafe4fa0084ec80f`, “Theories of the case in space and time, searched for by evolution, read under the law and tested (ADR 0127)”.
- Reviewed root: `6f264c5dd1f662ad404afaf4ba5958646c8ba74e`, “The indexes of cities, and models of them across scales, in the Urban Studio (ADR 0128)”.
- One new root commit, 45 changed files, 10,995 insertions and 16 deletions.
- This package was prepared locally. No application build or test run, server session, live model call, data acquisition, commit, push or publication occurred.
- Initial worktree status had only the existing untracked temporary note and `docs/news/`; no tracked changes. This package adds only its three named files in `docs/news/`.

## Repository evidence

Read from the reviewed root unless noted:

- Root history, commit diff/stat and section 4 of `development/release-notes/2026-11-18.md`.
- `development/decisions/0128-indexes-and-cities-across-scales.md`: rationale, design, published run description, catalogue status, model boundaries, reported Melbourne results and unfinished work.
- `domains/urban-science/theory/indexes-across-scales.md`: aggregation rule, withheld-cell treatment, growth and vacancy examples, fit/held-out periods, and explicit non-forecast boundary.
- `applications/urban-studio/plugins/scales/README.md`, template `melbourne-2002-2024.json` and `docs/gallery.md`, section 46: user-facing views, five tools, source attribution, 603 blocks/13 areas/2002–2024 scope and image context.
- `data/products/city_scales.py`: block/area/city hierarchy, CLUE row totals, suppressed cells, prior values and the declared bounds. It produces the dataset but is not an independent validation of the estimates.
- Targeted tools `indexes.py`, `withheld.py`, `growth.py` and `vacancy.py`: ratio-of-sums versus mean-of-ratios reporting, bounded/estimated withheld cells, held-out growth evaluation and explicit declarations for missing rents and unidentifiable rates.
- `api/cpp/science/scales.hpp`, `api/python/science/scales.py` and `api/tests/check_scales.py`: named missing inputs, input sources, aggregation, change-of-support, withholding and synthetic closed-form checks. Source was inspected; checks were not run.
- `applications/urban-studio/tests/drive-scales.mjs`, `applications/urban-studio/tests/run-tests.mjs`, `visualization/tests/scales-checks.mjs` and `domains/urban-science/tests/run-tests.mjs`: expected gallery/UI and catalogue checks. These were read as test intent, not fresh results.
- `research/literature/reports/Indexes of cities across scales.md`: the design survey's scope and marker system. It records 772 bibliographic items, 725 marked verified, 22 secondary and 24 memory-derived. The markers concern bibliographic records; this article does not turn the report into independent validation of the product.

## External primary context

Opened live during review:

- City of Melbourne Open Data, Floor space per space use for blocks: https://data.melbourne.vic.gov.au/explore/dataset/floor-space-by-use-by-block/ — CLUE floor space by block, space use and small area for 2002–2024. The portal says cells for two or fewer businesses are suppressed while row totals include them, and identifies the data as CC BY. The article relies on the project for its 30% aggregate calculation and estimates.
- City of Melbourne Open Data, Blocks for CLUE: https://data.melbourne.vic.gov.au/explore/dataset/blocks-for-census-of-land-use-and-employment-clue/table/ — block spatial layer and the 2002–2024 dataset relationship. The portal notes boundary realignment in 2025; article uses the project's reviewed 603-block product, not a claim that the present public boundary layer is identical.
- Meyer, H. and Pebesma, E. (2021), “Predicting into unknown space? Estimating the area of applicability of spatial prediction models,” *Methods in Ecology and Evolution* 12, 1620–1633: https://besjournals.onlinelibrary.wiley.com/doi/10.1111/2041-210X.13650 — source for the general area-of-applicability context. It does not validate this project's estimator, thresholds or urban application.

## Claim checks and boundaries

- The first template is City of Melbourne CLUE blocks within CLUE small areas within the city, 2002–2024. It is one prepared example, not a general empirical study of all cities.
- The plugin computes specified indexes at block, area and city level using named operators. Ratios are calculated from summed numerator and denominator; indexes such as Gini, dissimilarity, entropy and median are recomputed from units beneath where required. It does not establish universal correctness of every catalogue entry.
- The 2024 6.3% city vacancy and 5.7% mean-of-block-rates comparison is a project calculation stated in the theory/tool record. It contains the project's treatment of suppressed floor space. It is not an official City of Melbourne statistic, an independent reproduction or a claim about every possible vacancy definition.
- Suppressed CLUE cells are not read as zeros. The project bounds a blank cell from zero to its row's withheld amount and distributes the withheld total via a prior-weighted dasymetric carriage. This preserves row totals but cannot recover confidential true cell values.
- The project reports 30.0% of floor space withheld over 2002–2024. This is an aggregate calculated in the project's product, not a number stated by the City data portal.
- Its estimator withholds predictions that fail its stated conditions, including failure to beat a mean baseline, outside-area status or intervals exceeding a declared tolerance. These operational rules and the estimator itself have not been independently validated here.
- Growth was fitted through 2016 and judged on 2017–2024. The project's reported 5%-of-blocks shares (70% homes, 90% office) and correlations are conditional on data preparation, use grouping and the modelling exercise. The city-level change is supplied to the model, so neither growth exercise is a forecast.
- The vacancy model's rents and four rates are not identified by the 13-area, 14-year fit according to the project. Default ranges are declared and screened. Outputs under them express those declarations; they do not estimate actual rents, forecast vacancy, or provide a policy recommendation.
- The catalogue contains 1,536 entries, 1,366 quantitative and 170 qualitative, and maps the 4,591-keyword atlas to indexes or exclusion reasons. It was drafted with a language model without browsing; definitions, formulas and sources are unchecked grade-C project data. Article explicitly says it must not be used as an authoritative reference.
- No independent benchmark, municipal deployment, policy impact, model accuracy on another city, legal/statistical certification or causal conclusion is claimed.

## Media

Visually inspected three selected gallery images. Each is byte-identical to its blob at the reviewed root:

- `assets/gallery/urban-scales-01-blocks.jpg`: SHA-256 `9475adeb4a1152cc269f3dd4af8b09c3d6e5c64e68b9ad6db9a6c9980eaf7931`. Figure 1 and cover: selected index read across blocks at an area level.
- `assets/gallery/urban-scales-03-model.jpg`: SHA-256 `2378b9b4516b6386f6194994f06e561631af03d3d44384dd5de3f724e8d41e34`. Figure 2: vacancy-cycle diagram, model inputs and values to be declared.
- `assets/gallery/urban-scales-04-catalogue.jpg`: SHA-256 `13a03be5761789a6005ab212d0315a85d60c90e6ae1dc624ab68769c438b7535`. Figure 3: catalogue warning, counts and opened candidate entries.

All repository and image URLs in the article are pinned to the reviewed root. Screenshot MIT attribution is separate from City of Melbourne data attribution.

## Package verification

Passed final checks of matching title, summary, date and visible credits; UTF-8 integrity; three figure links and matching cover; four pinned repository/image targets; and byte identity of each selected local gallery image to its reviewed Git blob. The article contains 1,306 whitespace-delimited words including title, summary, captions and credits.

Reviewed HEAD remains `6f264c5dd1f662ad404afaf4ba5958646c8ba74e`, with no staged files. Application suites were not rerun for these editorial-only additions.
