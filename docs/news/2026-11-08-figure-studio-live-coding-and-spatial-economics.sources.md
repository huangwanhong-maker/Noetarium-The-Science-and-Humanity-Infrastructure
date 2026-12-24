# Editorial source record — 8 November 2026

## Scope

- Article: Noetarium adds a figure studio, live coding and spatial economics tools
- Baseline: 79b945633b81e4c59624c21b4f6abf59554322d7, the endpoint of the previous worldwide-city-mapping article.
- Reviewed root commit: d121463696c40b701c219dfde6dbf31527cf5fd8.
- New commits, oldest first:
  - 163ef38dbf0c67e57e6e2bd18bec819120f03b8e — data in space and time, custom code in three languages, named navigation restored.
  - e8acf924eb5501ed81f4331d32404ded58694fd1 — quantitative economics in the workbench.
  - d121463696c40b701c219dfde6dbf31527cf5fd8 — the Studio.
- Tyche submodule pinned by root: 5b1419b34a238082982a911818a75955bcc9c0d5.
- Local draft only. No commit, push, publication or application changes.

## Repository evidence reviewed

All root sources were read with git show at the reviewed endpoint.

| Source | Use |
| --- | --- |
| development/release-notes/2026-11-07.md | New space/time and economics additions, separated from the previously reported worldwide GIS. |
| development/release-notes/2026-11-08.md | Studio scope and initial-for-feedback status. |
| development/decisions/0079-data-in-space-and-time.md | Import rules, five record forms, three languages, time display, restored navigation, limitations. |
| development/decisions/0080-quantitative-economics-in-the-urban-workbench.md | Shared toolbox; mapped answers; numerical demonstrations; remaining statistical limitations. |
| development/decisions/0081-the-studio.md | Canvas frames, script ordering, live revisions, failed-compilation behaviour, saved projects, planned export capabilities and capture limits. |
| applications/urban-science-workbench/plugins/studio/README.md | Supported data, library examples and limits. |
| applications/urban-science-workbench/plugins/studio/scripts/README.md | Input/output contract and language-specific execution. |
| applications/urban-science-workbench/plugins/economics/README.md | Tables, tool groups, spatial results and draft status. |
| applications/urban-science-workbench/plugins/economics/questions.js | Actual question specifications; log-log regression, HC1 covariance, counter comparison, uncorrected local tests and weather caveats. |
| applications/urban-science-workbench/src/studio/examples/crowd.js | Seeded random movement, default 400 simulated walkers; unequivocally synthetic, not observations or a validated pedestrian model. |
| applications/urban-science-workbench/src/studio/canvas.js | Export rasterizes SVG-based content into a canvas and returns image/png. |
| applications/urban-science-workbench/src/studio/main.js | Export calls canvas.image(2), downloads .png, and labels output twice the canvas dimensions. |
| data/products/city_tables.py | Table provenance and missing/confidential information handling; not all missing inputs may safely be interpreted as zero. |
| docs/gallery.md, sections 17–19 and credits | Gallery descriptions, reported outputs, demonstrations and attribution. |
| foundations/tyche/development/decisions/0013-spatial-autocorrelation.md at pinned submodule commit | Moran statistics and project-reported checks against PySAL; no claim of independent validation. |

Four gallery images were visually inspected: studio-01-canvas.jpg, studio-05-export.jpg, econ-02-residuals.jpg and spacetime-03-hexagons.jpg. The article uses the first, third and fourth.

## External primary sources

Consulted on 8 November 2026:

- Global CMT catalogue: https://www.globalcmt.org/CMTsearch.html
  Confirms coverage from 1976 and moderate-to-large-event scope. The figure of 70,451 is the project's gallery snapshot, not a newly queried catalogue total or a count of all earthquakes.
- City of Melbourne, business establishments: https://data.melbourne.vic.gov.au/explore/dataset/business-establishments-per-block-by-anzsic/
  Confirms CLUE source, 2002–2024 scope and establishment-versus-enterprise definition.
- City of Melbourne, CLUE blocks: https://data.melbourne.vic.gov.au/explore/dataset/blocks-for-census-of-land-use-and-employment-clue/table/
  Confirms geographic units; notes boundary modifications during 2025. No unqualified longitudinal causal claim is made.
- PySAL, local spatial autocorrelation: https://pysal.org/esda/stable/user-guide/local_spatial_autocorrelation.html
  Supports interpretation of local Moran tests, spatial weights and multiple-testing concerns.
- PySAL, global Moran's I: https://pysal.org/esda/stable/user-guide/global_morans_i.html
  Supports interpretation of global spatial association and permutation inference.
- NOAA NCEI, IBTrACS: https://www.ncei.noaa.gov/products/international-best-track-archive
  Confirms the nature of the tropical-cyclone track archive. Article mentions the library example without presenting it as a forecast.

The commit-pinned public cover URL returned a web-tool cache miss. Local Git object existence and byte identity are checked separately; public HTTP availability has not been established.

## Editorial decisions

- Treat all three commits as one update, led by the Studio, while keeping the economics tools in the workbench distinct from unfinished Studio integration.
- Describe actual PNG export. Release notes and gallery call charts vector, but this does not make the combined downloaded figure a vector file.
- Do not promise publication readiness, complete reproducibility, offline film export or automatic credits.
- Explain the synthetic crowd explicitly in the body, caption and cover metadata.
- Interpret the reported 0.78 log-log coefficient as an approximate association, never a causal effect of adding floor space. The reported 519 blocks and Moran's I 0.44 are project-reported demonstration results, not independently reproduced estimates.
- Describe spatial dependence as potentially undermining uncertainty estimates; do not repeat the stronger claim that standard errors must be too small in every case.
- Do not promote uncorrected local clusters to confirmed findings.
- Do not repeat the release-note rain coefficient as a causal effect, or current-dollar convergence as a robust real-income convergence finding.
- Missing/confidential data handling is not described as universally solved: source code aggregates available components, and a question description uses different language about withheld cells.
- The pedestrian gap is described as a gap in the assembled series, rather than a separately verified claim that the city published no data anywhere.
- Possible scientific, educational and public benefits are editorial interpretations and are labelled as prospects.
- No interviews, quotations, endorsements or peer-review claims invented.
- No scientific pipelines, application services or full test suites were run for this editorial task.

## Validation

- Publishing JSON parses, and title, summary, date, category and visible end credits match metadata.
- Approximate article-package word count: 1212; summary: 55 words.
- All 8 commit-pinned article links resolve to local Git objects.
- All three used gallery images match their committed bytes:
  - assets/gallery/studio-01-canvas.jpg: SHA-256 `a0fdaf0cb381ed7a03c41cb7388350b455857425045b2405387d7c7eeb991065`.
  - assets/gallery/spacetime-03-hexagons.jpg: SHA-256 `a0bc5808db6c9d021c7e02fdfb807bffacb3abbfcd3b52487d792cfae2ae6f51`.
  - assets/gallery/econ-02-residuals.jpg: SHA-256 `f9601ddfaf53b0217b810acd615bab75502088af8218680a8c6ddd855b8cf7fe`.
- Exactly three new commits since the previous article endpoint; HEAD at validation: `d121463696c40b701c219dfde6dbf31527cf5fd8`.
- Source inspection confirms the combined export is PNG; the article makes no vector-file export claim.
- Only this article, its publishing JSON and source record were created. No application or existing news files changed.
- Validation was editorial and structural; scientific results were not rerun.
