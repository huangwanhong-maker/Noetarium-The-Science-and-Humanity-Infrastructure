# Editorial source record: Materials, emissions, water and appraisal

Prepared 13 November 2026, Asia/Tokyo.

## Scope

- Previous reviewed root: `2628b64b45fe992414571ea0355adfc0c3d7d8ab`, Dynamics Lab article.
- Reviewed root: `e0e7cf6abfac75b68b10227cccbbd4a685e373f3`, Materials, emissions, water and appraisal: industrial ecology and civil engineering founded (ADR 0106–0109).
- Read pinned Git objects. At initial review only existing temporary notes and docs/news were untracked; no tracked modifications.
- Created only article, publishing JSON and this source record. No implementation edits, scientific reruns, commit, push or publication.

## Committed sources reviewed

- `development/release-notes/2026-11-13.md`, section 1: final scope, seven materials/water tools, four appraisal tools and examples.
- ADRs `0106-industrial-ecology-founded.md`, `0107-civil-engineering-founded-water-networks.md`, `0108-appraisal-futures-and-the-agreement-of-coders.md`, `0109-ecosystem-services.md`: domains, methods, checks, assumptions and limitations.
- `applications/urban-studio/plugins/materials/README.md`: six original materials tools and two original examples, source credits, floor-area assumptions and intensity/lifetime limits. This README predates the seventh water tool within the commit; the final release notes, water tool and gallery establish seven tools/three examples.
- `applications/urban-studio/plugins/appraisal/README.md`: four tools and analyst-declared values.
- `domains/industrial-ecology/theory/material-and-energy-accounts.md`: stock accounting, reconciliation, life-cycle assessment, input–output accounts and balances.
- `domains/industrial-ecology/buildings/include/industrial_ecology/buildings/buildings.hpp`, opening and intensity/aggregation code: least lower, greatest upper and arithmetic mean of central values over compatible scheme rows; monotone aggregation with fixed floor areas.
- `applications/urban-studio/plugins/materials/tools/building_stock.py`: counts, material totals, unknown use/structure and assumptions in outputs.
- `applications/urban-studio/plugins/materials/tools/footprint.py`: fixed-coefficient domestic account, direct household emissions, categories, imported-production exclusion and no-output industry exclusion.
- `domains/civil-engineering/theory/water-networks.md`: solver, pressure-dependent demand, comparison with EPANET, service and limitations.
- `applications/urban-studio/plugins/materials/tools/water_network.py`: simulation and initial-instant outputs; time-step event limitation and fresh-tank assumption for steady water age.
- `applications/urban-studio/plugins/appraisal/tools/compare.py`: screening before ranking, weighted/TOPSIS/PROMETHEE choices and reported sensitivity.
- `applications/tabula/plugins/research/plugin.js`: verifies that five new research templates were implemented despite ADR 0108 still listing them as planned.
- `data/registry/rasmi-material-intensities.json`, `epanet-examples.json`: source versions, data definitions, credits and example-network scope.
- `docs/gallery.md`, section 36: ten pictures and demonstration results.

## External primary context

- Fishman et al. (2024), RASMI: Global ranges of building material intensities differentiated by region, structure, and function, Scientific Data 11:418, https://pmc.ncbi.nlm.nih.gov/articles/PMC11039455/. Primary-paper search text reviewed: regional, structural and functional intensity ranges, mass per floor area, dataset provenance. Direct Nature-page retrieval hit a redirect error; Zenodo full-page retrieval timed out. Search indexed the original dataset record at https://zenodo.org/records/10782341. No fresh dataset download or independent re-estimation claimed.
- US EPA, EPANET, https://www.epa.gov/water-research/epanet, opened live. Supports EPANET's provenance and water-distribution modelling purpose. EPANET's full capabilities are not attributed to Noetarium's implementation.

## Numerical evidence and media checks

Supplementary cached output notes were read without regeneration:
- `data/cache/urban-studio/projects/the-material-stock-of-melbournes-centre-4/results/p-stock.json`: 1,524 buildings; 11.92 million m²; central mass 11.23 million tonnes; lower 794.34 thousand and upper 50.44 million tonnes; 61% concrete; no structure recorded, 254 unknown uses.
- Same project's `p-renewal.json`: 3.42 million m² replaced in 2025–2050; 3.27 million tonnes out, 3.09 million in; Weibull mean 80, shape 3; 564.44 thousand m² lacking construction year or match excluded; no refurbishment; replacement intensity based on recent buildings.
- `what-the-european-unions-final-demand-em/results/p-ghg.json`: 3.60 billion tonnes CO2-equivalent, households 57%, exports 23%; fixed input shares; imports' foreign production excluded; no-output industry U excluded (12,425.6 tonnes).
- `a-water-network-epanets-net3-2/results/w-lost.json`: 19 of 117 closures reduce delivery; most disruptive leaves 58.8% served, at required pressure 20 m, minimum 0 m, initial tank conditions.

These cache files are supplementary, not committed source evidence. Figures are also present in the pinned documentation and screenshots. No application or domain test suite was rerun for this editorial task. EPANET millimetre comparison remains project-reported, bounded to Net1 at its first instant.

Three selected images were visually inspected, decoded with Pillow at 1600 x 960, and verified byte-identical to pinned Git blobs:
- `urban-studio-materials-01-what-the-buildings-hold.jpg`: SHA-256 `3a1fb575526cd9ffbd19c75b07cef31959d7d57b24b7fe5c7be38ebe1547ca3b`.
- `urban-studio-materials-05-what-final-demand-emits.jpg`: SHA-256 `5c3eb8d4f30f14e0cb3a5a5aa90f606632d979e6c0c643624ce6f2ceae34bc49`.
- `urban-studio-materials-09-pipes-lost.jpg`: SHA-256 `5b005367ef4080c0edf9ead91394dc7123b0d4dc6e85cc2c77c2d33af339ce16`.

## Editorial boundaries

- Material mass is estimated from footprint-derived floor areas and regional intensities, not measured. Footprint area times storeys approximates floor area; shared footprints are divided equally. The range spans compatible structural/function rows using selected percentile endpoints, not an aggregate confidence interval or guaranteed bound on reality. Floor-area uncertainty is not contained in that envelope.
- The central intensity averages matching row medians; it is not a surveyed distribution of Melbourne structures.
- Renewal is conditional on constant floor area, declared lifetime and replacement intensity; it is not actual demolition scheduling or a validated circular-economy scenario. Refurbishment/reuse outcomes are not computed.
- Emissions are allocated by a fixed-coefficient domestic input–output model. The total includes exports and direct household emissions; it is not the global consumption footprint of EU residents, a purely territorial inventory, or a causal policy-response prediction.
- Test-network closures are hypothetical single-pipe scenarios at the initial conditions, not attacks/incidents on an identified operational utility. They establish neither real-world service reliability nor outage probabilities.
- No water-age number is reported: the steady approximation and fresh tank-discharge assumption need more explanation than this article's scope.
- Millimetre agreement on Net1 does not imply whole-day/event agreement or all EPANET features. No chlorine or full water-quality transport capability is claimed.
- Appraisal criteria, rights-like limits and preferences must be supplied by the analyst; the software neither determines rights nor proves an objectively best policy. Coder agreement is not truth; compatible future configurations are not forecasts.
- Ecosystem-service formulas are library code, not a new grid-based Studio tool or the complete InVEST suite.
- Existing peer-reviewed source methods do not confer independent validation on this implementation. Prospective scientific/social uses are framed as possibilities.

