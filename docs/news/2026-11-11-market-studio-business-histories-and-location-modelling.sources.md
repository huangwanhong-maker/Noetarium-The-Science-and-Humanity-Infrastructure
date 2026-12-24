# Editorial source record: Market Studio

Prepared 11 November 2026. This file records the evidence and limits of the companion news article; it is not part of the reader-facing article.

## Commit boundary

- Previous article endpoint: `13c3e0335214ad64a8900050f9f8cb2f61c8f204`, the Tabula AI-agent update.
- `7ad5928f00445ca2f9d0edfd3bd9dd98d2e7ec6c`: The markets domain, and Agora (ADR 0092).
- `eee5efe1f001d3302494ddeb65db0d7fce298aff`: Market Studio: a project-based platform for market analysis (ADR 0093).
- All project documentation and code used as evidence were read from Git objects at the latter endpoint. Agora was replaced in that commit; its retained gallery images describe the earlier implementation and are not used as current screenshots.
- Initial working-tree status contained only the existing untracked temporary note and `docs/news/`. Neither constitutes evidence of a new project feature.

## Primary project sources

All paths below are relative to the repository at `eee5efe1f001d3302494ddeb65db0d7fce298aff`.

| Source | Supports |
| --- | --- |
| `development/release-notes/2026-11-11.md`, section 1 | Current Market Studio release scope; projects, own data, 14 tools, scripts, visualisations, boards, stale results and limitations. Section 2 retains the superseded Agora interface. |
| `development/decisions/0093-market-studio.md` | Agora replacement; source roles, slices, steps, propagation of staleness; shared tool contract; general C++ API; Melbourne example and reported checks; deferred capabilities. |
| `applications/market-studio/README.md` | Supported formats, tool groups, rectangular slices, views, project folder, Python extension, local use and limitations. |
| `applications/market-studio/templates/melbourne-cafes.json` | Café/restaurant filter ANZSIC 4511; trading-name/property identity; five slices, quantities, nine planned steps, sources and attribution. |
| `domains/markets/README.md` | Draft C++20 markets domain; demand, concentration, trade areas, diversion, location and sizing; observed/stated/presumed distinction; unfitted Huff parameters and equal default attractiveness. |
| `applications/market-studio/tools/market/_market.py` | Names grouped after normalising case/whitespace; optional attractiveness column; walking costs; presumed-model note and omission of buyers/outlets beyond slice. |
| `applications/market-studio/tools/market/buyers.py` | Dwellings and floor area transformed into residents/workers and budgets using assumed quantities. |
| `applications/market-studio/tools/time/turnover.py` | Histories keyed by chosen identity columns; first/last presence; intervening gaps filled; last-year identities retained; changed identity counts as closing/opening. |
| `applications/market-studio/tools/time/survival.py` | Kaplan–Meier interface, beginning cohorts, first-period exclusions, treatment of unended records and reported medians. |
| `applications/market-studio/tools/time/concentration.py` | Concentration from amounts when provided, otherwise outlet counts; trading-name grouping is not corporate-ownership resolution. |
| `docs/gallery.md`, section 28 and credits | Current screenshots and their intended interpretation; City of Melbourne CLUE and OpenStreetMap credits. |

## External methodological context

- Esri, *How Huff Model works*, official ArcGIS documentation: https://pro.arcgis.com/en/pro-app/3.4/tool-reference/business-analyst/understanding-huff-model.htm. Read this turn. Supports the general attractiveness/distance interpretation and need for calibration, not any claim that Market Studio is empirically validated. No Esri default parameter values are attributed to Market Studio.
- Huff's 1964 paper was located, but its publisher page failed to load. No quotation or substantive claim relies on having read that paper.
- City of Melbourne's current “About our data” page returned only navigation through the web reader. No confirmed survey-frequency claim is based on it. The article attributes the possible two-year updating pattern specifically to the project's development record.

## Numerical cross-check of the cached source

Read-only check of `data/cache/melbourne-clue-establishments/all/establishments.csv` (semicolon-delimited), filtered to `industry_anzsic4_code == 4511`. This unversioned cache corroborates the committed demonstration; it does not establish additional committed features or a fresh independent study.

- CSV SHA-256: `81074e569614fec4175262ed75fb9944d6953afdda59b6608ef5a3171c5af706`.
- Selected rows: 32,943; years: 23.
- Direct annual counts: 2002 = 908; 2019 = 1,802; 2024 = 1,677, matching ADR 0093.
- Normalised `(trading_name, base_property_id)` identities: 5,902; last seen before 2024: 4,226, matching ADR 0093.
- 128 identities have intervening gaps. Applying the committed turnover method's continuous-presence convention yields 1,822 identities present in 2019, rather than the raw 1,802 rows. The image caption explicitly distinguishes these measures.
- The five-year median is attributed to the committed demonstration for cohort groups beginning 2003–2022. It was not recomputed or independently validated here. The 2023–2024 group is not included in that claim.

## Image selection and verification

Both selected JPEGs were visually inspected, decoded with Pillow and byte-compared with their committed Git objects; each is 1600 × 1000 pixels and matches its working-tree counterpart.

| Role | Committed path | SHA-256 |
| --- | --- | --- |
| Cover and first figure | `assets/gallery/market-studio-01-the-project.jpg` | `50f61f97aa6ec0528040f746dcd865ff94a83dde7ebae76b72a977ff491d732b` |
| Second figure | `assets/gallery/market-studio-04-openings-and-closings.jpg` | `e51500bc8f2206b8a13a4c48d83363a4ed2baf5c383cd316334675c9394d9be2` |

The survival screenshot was also inspected but not selected. Use the article's captions, which distinguish raw records from reconstructed histories, rather than treating the gallery's shorthand as a statistical definition. Public image URLs are pinned to the reviewed commit; remote image delivery has not been tested.

## Editorial boundaries

- This is software-development news with a documented worked example, not an announcement of independently validated economic findings.
- Market scenarios are presumed Huff allocations with assumed budgets, not observed sales, forecasts validated against transactions, or investment advice.
- Census identity disappearance is not a verified business failure. Names and property identifiers do not uniquely establish corporate continuity; gaps are filled by convention.
- Avoid a claim that a new survival method or Huff model was invented. The contribution is their implementation and integration into an extensible project workflow.
- Reported implementation checks in ADR 0093 were reviewed as project claims; application and scientific suites were not rerun for this editorial task.
- Research and societal uses are framed as possibilities. No deployment by an authority or community organisation, benefit measurement, or general cross-city validation is claimed.
- Author, editor and contact appear in the article and metadata. The package remains local and unpublished.

## Final package checks

- Publishing JSON parsed successfully; headline, 52-word summary, cover URL and visible end credits agree with the article.
- Article length: 1,044 whitespace-delimited words after stripping link destinations, including title, summary, captions and credits. Exactly two figures.
- All six distinct commit-pinned source/image paths linked by the article exist in Git.
- HEAD remained `eee5efe1f001d3302494ddeb65db0d7fce298aff`. Final tracked diff was empty; status retained only the existing untracked temporary note and news directory.
- Created only the three companion files for this article. No commit, push or publication was performed.
