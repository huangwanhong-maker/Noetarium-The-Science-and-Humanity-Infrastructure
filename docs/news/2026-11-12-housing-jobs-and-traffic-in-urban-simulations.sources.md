# Editorial source record: Housing, jobs and traffic

Prepared 12 November 2026, Asia/Tokyo. Companion to the article and publishing JSON with the same filename stem; not part of the reader-facing article.

## Commit boundary

- Previous coverage ended at `eee5efe1f001d3302494ddeb65db0d7fce298aff` (Market Studio).
- One subsequent root commit reviewed: `16783b81eda9a60964ef04d2128f425bd62843db`, “Land use and transport interacting (ADR 0094)”, dated 12 November 2026.
- The commit updates the nomos submodule to `ae253db13c25e3111d68cb344b3e54991169841b`; its pinned README was also inspected.
- At the start of review, Design Studio, architecture, street-section work, 25 Design Studio images and documentation edits were uncommitted. They are excluded from this news. All feature and research evidence was read with `git show` against the reviewed commit, including documentation whose working copies were modified.
- The existing untracked temporary note and older news packages were left intact. No application source edits, commits, pushes or publication were requested or performed.

## Primary repository evidence

Paths refer to root commit `16783b81eda9a60964ef04d2128f425bd62843db` unless stated otherwise.

| Source | Use |
| --- | --- |
| `development/release-notes/2026-11-12.md` | Committed release scope: interactive scenarios, annual feedback, reusable API, commuting data and New York study. |
| `development/decisions/0094-land-use-and-transport-interacting.md` | Model composition, nomos methods, API role, data pipeline, example findings, reported implementation checks and limits. |
| `applications/urban-science-workbench/plugins/land-use/README.md` | Ten/twenty-year runs, baseline comparison, map display, declared assumptions, population and floor-space proxies, one-mode limitation and numerical convergence limits. |
| `domains/urban-science/theory/land-use-and-transport.md`, opening sections | Annual construction/location/travel/access sequence and lagged relationships. |
| `research/experiments/2026-11-12-land-use-and-transport/README.md` | Questions, selected years, geographical scope, distance costs, calibration, conditional comparisons, negative land-use result and missing variables. |
| `research/experiments/2026-11-12-land-use-and-transport/study.cpp`, targeted sections | Later-year row/column totals supplied to gravity comparisons; tract selection; model fit to total growth; log-change correlation, R-squared and uniform-growth comparator. |
| `research/experiments/2026-11-12-land-use-and-transport/results/summary.json` | Committed numerical results. |
| `research/experiments/2026-11-12-land-use-and-transport/results/tracts.csv` | Independent editorial recomputation of the key model-comparison arithmetic. |
| `data/products/commuting.py` | LODES8 `od_main_JT00`, S000 count, both endpoints within five boroughs, block-to-2020-tract aggregation, activity-weighted tract points and ten chosen years. |
| `docs/gallery.md`, section 29 and credits | Melbourne scenario and study figures; image sources and licensing. |
| nomos `README.md` at `ae253db13c25e3111d68cb344b3e54991169841b` | General spatial interaction and congestion methods beneath the urban model; not treated as inventions of the current project. |

## External primary sources

Read through web tools during this review:

- US Census Bureau, LEHD data page: https://lehd.ces.census.gov/data/. Supports LODES geographic/data structure and the warning that public LEHD statistics are tabulated and modelled administrative data subject to error. The article links this source near its data interpretation.
- US Census Bureau, *LODES Technical Document, Format Version 8.3*: https://lehd.ces.census.gov/data/lodes/LODES8/LODESTechDoc8.3.pdf. Supports OD jobs linked to home/workplace blocks, JT00 as all jobs, main-file structure and 2020 geographic crosswalk. Used for field semantics, not as evidence that version 8.3 contains the project's 2023 data or is the current release.

The article's study window is the project's selection, not a claim about the latest available Census year. No external source is presented as an endorsement or replication of Noetarium's results.

## Numerical verification

The editor parsed committed JSON and CSV directly from Git and recalculated the following without running the model:

- Tracts in committed table: 2,327.
- Comparison set: 2,215, selecting 2010 resident job count at least 200, positive 2019 count, finite accessibility in both years.
- Total growth: `0.23883388934419347` (23.8834%, reported as 23.9%).
- Correlation of modelled/recorded log changes: `-0.041976478000822035` (reported as −0.04).
- Prediction R-squared: `-0.09099406445705815`; matches committed summary within rounding. Summary's uniform-growth R-squared is about `-0.00000577`, supporting its better score.
- Summary records beta `0.146483` in 2002 and `0.127106` in 2023; 2010-to-2019 common-part score `0.597978`, compared with `0.596994` using 2019 beta.
- Melbourne counts 211,708 and 208,905 and +1.34% are from the committed gallery caption and inspected screenshot. They are scenario outputs, not observed household totals.

The source files' use of “resident workers” is qualified in the article as jobs associated with residents. JT00 can count multiple jobs per person. Only within-city home–work pairs are retained; the article does not generalise growth to all New York residents or households.

## Interpretation boundaries

- The New York study uses fixed great-circle distances, not the congested road network or subway travel times. It is not validation of workbench traffic or journey-time predictions.
- The later-year flow exercise supplies observed origin and destination totals. It tests conditional transfer of a fitted distance relationship, not a fully prospective forecast.
- Tract representative points are weighted over all fetched years; the article makes no claim of a strict historical data holdout.
- Matching total growth is deliberate calibration, not predictive success. The spatial pattern performs poorly on the reported comparison.
- The negative accessibility association is not causal identification. The record lacks observed rents, rezonings and individual moves. No claim is made that improved transport causes decline or that accessibility can never affect construction.
- The source README's approximate −17.1% interpretation is not reproduced; the article reports the association's direction without treating a log coefficient as an exact percentage effect.
- Project-reported solver checks are not peer review or empirical validation. No scientific suite or full experiment was rerun for this editorial task.
- The release remains draft research software; uses by authorities or community organisations are potential applications, not documented deployments.

## Selected images

Both selected files were visually inspected, decoded with Pillow and byte-compared with the reviewed Git blobs. Both working copies match the commit.

| Role | File | Dimensions | SHA-256 |
| --- | --- | --- | --- |
| Cover and figure 1 | `assets/gallery/luti-01-fishermans-bend.jpg` | 1500 × 950 | `5f036707261f1fac2a07f53e01530f5672bd91c079b259ad36e0e0976428ce4d` |
| Figure 2 | `assets/gallery/luti-07-model.jpg` | 1600 × 1000 | `ca33cf5005b57426ec19239ca776fe6ca9ff18e5d41e590db590a37c2e6d826d` |

The screenshot is the project's MIT visualization with underlying source-specific map/data rights preserved. The model-comparison figure uses US Census Bureau LODES8 data. Cover metadata and captions include attribution. Raw image URLs are pinned to the reviewed commit; remote delivery was not tested.

## Final package checks

- Publishing JSON parsed; title, 53-word summary, cover URL and end credits agree with the article.
- Article has 1,109 whitespace-delimited words including headline, date, summary, captions and credits, after stripping link destinations; exactly two figures.
- All six distinct commit-pinned repository/image paths in the article exist in Git. UTF-8 contains no replacement characters.
- Final HEAD remained `16783b81eda9a60964ef04d2128f425bd62843db`. Existing unrelated changes remain in the working tree; this task created only its three news-package files.
- Article remains local and unpublished.
