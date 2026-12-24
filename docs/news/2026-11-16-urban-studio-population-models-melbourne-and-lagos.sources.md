# Editorial source record: Urban Studio population dynamics

Prepared 16 November 2026, Asia/Tokyo.

## Scope

- Previous article covered through root `46454a0d196d5befafda716f74e8e7daf4fbf702`, policy appraisal and urban evidence.
- New reviewed root: `25326cb3d4043734a8277feb193d2edac07673ad`, “Population dynamics: a place's people learned as a fluid's laws, in the Urban Studio (ADR 0124)”. One new root commit, 54 files changed, 3,209 insertions and 24 deletions.
- Pinned kinesis foundation: `ecf3777feee6fbe84a99913f201834dc26eee32c`.
- Initial status contained the existing untracked temporary note and docs/news, with no tracked modifications. No AGENTS.md found by file search.
- Read pinned Git objects and existing cached fields; inspected selected images. Only this article's three editorial files were written. No application build, engine evaluation, full test suite, data acquisition, server, commit, push or publication.

## Sources reviewed

- Root history, range diff/stat; `development/release-notes/2026-11-16.md`, section 3.
- `development/decisions/0124-population-dynamics.md`: new balance-law foundation, data transformation, API, interface, reported comparisons and unfinished features.
- `applications/urban-studio/plugins/population/README.md`: four views, five tools, templates, scenario semantics and dependencies.
- `research/experiments/2026-11-16-population-dynamics/README.md`: windows, fitting/held-out years, city comparisons, total-only growth models, interpretation and limitations. Its status is draft.
- `data/products/population_history.py`: data release and tile source, epochs, projection flags, 8-by-8 subcell resampling, land mask, excluded population accounting, local grid definitions and outputs.
- `api/cpp/science/population.hpp`, targeted sections: exclusion of projected epochs, training partition, model fitting, held-out results, scenario comparisons and total-only relative RMSE.
- kinesis `balance/include/kinesis/balance/learn.hpp` at its pinned commit: exact scoring definitions; targeted `balance/README.md` for model structure, numerical handling and intended checks.
- `api/tests/check_population.py`, targeted assertions: synthetic parameter recovery, projected-year exclusion, held-out evaluation, sources, drift, modes and invalid input. Tests were read, not executed.
- `data/tests/check_population_history.py`, targeted assertions: projection round trips, tile identity, approximate conservation on a uniform field, cached row/total agreement and optional alignment with another GHS-POP grid. Tests were read, not executed.
- `applications/urban-studio/tests/drive-population.mjs`, source/scenario and Lagos switching sequence: the driver adds a population source before switching to Lagos.
- `docs/gallery.md`, population section 44 and credit/capture sections.

## External primary context

- JRC dataset record, opened through its DOI: https://data.jrc.ec.europa.eu/dataset/2ff68a52-5b5b-4a22-8f40-c41da8332cfe (DOI 10.2905/2FF68A52-5B5B-4A22-8F40-C41DA8332CFE).
- Verified historical estimates for 1975–2020, five-year intervals, projected 2025/2030 values and disaggregation of census/administrative data using built-up information. The dataset includes 1 km Mollweide products used here.
- GHSL product page was searched and opened: https://human-settlement.emergency.copernicus.eu/ghs_pop2023.php. Search returned the substantive description, but the opened HTML exposed only a short shell. The JRC catalogue supplied readable primary documentation.
- The European Data Portal mirror opened without readable content; no unsupported claim relies on that response.
- The article identifies the actual R2023A release used. It does not call this the newest population dataset or treat its 2025 epoch as a measured count simply because that date has passed.

## Metric interpretation

- kinesis `skill` is `1 - SSE / persistence_SSE` across all cells and held-out times. It is a population-field score, not a score of totals alone, despite the interface's abbreviated “how many” label.
- `pattern_skill` rescales both the prediction and persistence baseline to each held-out map's total, then compares squared errors. Zero therefore corresponds to the unchanged spatial pattern grown proportionally; one corresponds to a perfect match. The reported Melbourne value 0.87 is not a probability or percentage of people predicted correctly.
- `total_error` is relative error at the final held-out epoch. The reported roughly 16% Melbourne shortfall and 18.2% Lagos excess refer to specific candidate models in 2020.
- The separate total-only `growth` operation computes relative root-mean-square error over 2015 and 2020. The Gompertz value of about 0.6% is that metric, not a spatial error or a claim about 2050 accuracy.
- Numerical model results are attributed to the committed project experiment. No fits, dynamic modes or growth curves were rerun for the article.
- These held-out maps are used to compare/rank candidates. The comparison is not an independent external evaluation of the selected model.

## Cached-data audit

Read existing `data/cache/products/population-history/{melbourne,lagos}/field.json` without modifying or refetching. These are cached products, not Git-tracked evidence snapshots.

- Melbourne SHA-256: `3da6575698443ab06bb7a3d1f816c4383b022c9a0fd726e4b0ede9009dbdfa6b`.
- Lagos SHA-256: `53c90c96b18f6cbedb383a304af2aa6da24c4eef35fe3df0e06581bf9a647476`.
- Both contain 12 five-year epochs from 1975 through 2030, with 2025 and 2030 explicitly flagged as projections.
- Melbourne: 80 × 80 grid in EPSG:32755, 1,000 m spacing, 5,636 land cells. Recorded aggregate estimates: 2,621,854 (1975), 3,780,373 (2010), 4,792,228 (2020); projection 5,449,654 (2030).
- Lagos: 70 × 70 grid in EPSG:32631, 1,000 m spacing, 3,047 land cells. Recorded aggregate estimates: 3,059,774 (1975), 10,748,256 (2010), 12,847,436 (2020); projection 15,423,966 (2030).
- Summing the stored, one-decimal cell values differs from independently rounded aggregate totals by at most 5.2 people in Melbourne and 2.6 in Lagos, consistent with rounding. Cached `off_land` values round to zero for all epochs in both examples.
- This verifies stored dimensions, flags and arithmetic consistency, not census accuracy, the original raster transformation or the fitted results.

## Media

All three selected images were visually inspected, decoded at 1560 × 1000 and verified byte-identical to their blobs at the reviewed root:

- `urban-population-01-recorded.jpg`: SHA-256 `ab34bd76893849fc5dffddb73408e096856b2a7b3ca0442577e578605aea2fc2`.
- `urban-population-04-laws-error.jpg`: SHA-256 `85227496796072fccd9ff2a0f619d3f58a1b1f34b642fe112ff8a9394a29ce59`.
- `urban-population-08-lagos-ahead.jpg`: SHA-256 `88ed3c1af7b3ee557e478f8e15d30b88c6472193497917e75115253b7cef4831`.

The Lagos screenshot has 2020 selected on its map, although its curve extends to 2050. It also displays an added source of 2,000 people per year, retained after switching from Melbourne. Its caption describes both facts and does not present the image as an untouched 2050 baseline map. All links are commit-pinned. Screenshot MIT attribution is separated from GHS-POP/JRC CC BY 4.0 attribution and the project's resampling.

## Editorial boundaries

- The work compares existing mathematical model families; it does not establish new universal laws of urban growth.
- Population fields are estimated residential distributions. Modelled fluxes do not identify observed migrants or causal migration mechanisms.
- Numbers apply to selected square windows and land masks, not necessarily municipal/metropolitan definitions.
- Avoided the release's unqualified “nobody lost” claim: resampling is numerical and the implementation explicitly excludes and records off-land values.
- Failure to obtain meaningful positive diffusion in these fits is not proof of no movement, no diffusion at another scale, or a universal causal explanation by buildings.
- Historical epochs share an estimation methodology informed by built-up layers; held-out agreement may partly reflect that structure.
- Dynamic modes' Melbourne advantage does not generalise to Lagos. Total-only Gompertz performance does not establish spatial accuracy or a demographic carrying capacity.
- The 2050 curves are conditional extrapolations, potentially with imposed sources. JRC comparisons are projections from the same dataset family, not observations of future truth or independent validation.
- Spatial bootstrap uncertainty, separate demographic components and planned land-use/access inputs remain unfinished. Potential planning and teaching uses are not evidence of deployment or improved decisions.

## Package verification

Passed final consistency checks of title, date, summary, visible credits and UTF-8 integrity. Confirmed three image links, the cover image, five pinned repository/image links and existence of every linked Git object. Article length is 1,156 whitespace-delimited words including summary, captions and credits.

Reviewed HEAD remains `25326cb3d4043734a8277feb193d2edac07673ad`, with no staged or unstaged tracked modifications. Status still contains the existing untracked temporary note and docs/news. No application suites were rerun for these editorial-only files.
