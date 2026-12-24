# Editorial source record: Urban Studio and the urban forest

Prepared 13 November 2026, Asia/Tokyo.

## Coverage

- Baseline: `45ca08d1fde953a59c4be85103ea4da4384f7dd2`, covered by the Category Studio article.
- New commits: `5cf639fcbe859109a38afa3d16f6f03b3e318322` (Workbench switches and engine-listing changes) and `ea03ce3b879716d5f7113352f6c200154d258071` (ecology and Urban Studio).
- Main article pinned to `ea03ce3b879716d5f7113352f6c200154d258071`.
- Pending dynamics-lab, kinesis, dynamics API/visualization, literature, ideas and dirty foundation work excluded. No source changes, scientific runs, commit, push or publication.
- Deliverables: article, publishing JSON and this editorial source record only.

## Committed sources reviewed

- `development/release-notes/2026-11-13.md`: release and reported demonstration results.
- `development/decisions/0101-ecology-founded-the-urban-forest.md`: five ecology modules; assumptions; foundation additions; reported checks and missing work.
- `development/decisions/0102-the-urban-studio.md`: project workspace, methods register, Python tools, plugins, document exchange with Workbench and limits.
- `applications/urban-studio/README.md` and `plugins/ecology/README.md`: interface, ten tools, two templates, declared schemes, future work.
- `domains/ecology/theory/the-urban-forest.md`: species-rank denominators; coverage comparisons; allometry; independent-removal moments; model-derived survival; planting equilibrium; connectivity caveats.
- `applications/urban-studio/plugins/ecology/tools/canopy.py`: finite rows, arithmetic mean versus dwelling-weighted cover, threshold shares.
- `data/products/urban_forest.py`: 2021 canopy polygons rasterised at 2 m in a local frame and aggregated by CLUE block; dwellings from the latest year in the locally available block table; canopy output grid at 25 m. Tree inventory and canopy have distinct coverage.
- `data/registry/melbourne-urban-forest.json`, `melbourne-tree-canopies.json`, `melbourne-clue-blocks.json`: data provenance, inventory update 2025-09-22, 2021 canopy, CC BY 4.0 attribution.
- `docs/gallery.md`, section 33 and general screenshot licence statement: example screenshots and captions. No visual appearance is treated as independent empirical validation.
- `applications/urban-science-workbench/README.md` and commit 5cf639f: switches for plugins, shadows, pixel resolution and tile extent. Reported speed improvement is not reproduced or quoted as an independent benchmark.

Foundation gitlinks recorded, not audited in full:
- calx `8748dde494d57056f22a81e5657d21719b2b3fed`.
- peira `55c9c68a3c4e00b8ab336ff62e4ccef8ea57d4d8`.
- physis `7609f7e76450662549bcea3fb1c6fdb1335c2cc6`.
- tyche `8b428e738dd8da0555a430181853d526ead12526`.

## External primary context

Opened the City of Melbourne tree-inventory and 2021 canopy dataset pages live:
- https://data.melbourne.vic.gov.au/explore/dataset/trees-with-species-and-dimensions-urban-forest/
- https://data.melbourne.vic.gov.au/explore/dataset/tree-canopies-2021-urban-forest/

The pages expose JavaScript placeholders through the web tool. Their existence was verified, but current row counts/licence metadata could not be independently read there. Detailed provenance rests on the committed registry and supplied cached records, not a claim of a freshly downloaded current census.

USDA Forest Service primary publication record for Jenkins et al. (2003), *National-scale biomass estimators for United States tree species*: https://research.fs.usda.gov/treesearch/6996. Abstract read through search, supporting the US-tree origin and diameter-based biomass approach. No claim of Melbourne calibration.

## Arithmetic and image checks

Read existing local output notes for forest composition/carbon, stages and canopy. These cache files are supplementary evidence consistent with the committed documentation and screenshots; they are not themselves committed.

Recomputed the canopy summaries independently from `data/cache/products/urban-forest/melbourne-areas.csv`, without rerunning the application:
- 603 finite cover/weight rows.
- 114,150 dwellings.
- Equal-block mean: 0.201249087893864.
- Dwelling-weighted mean: 0.15763516513359616.
- Dwelling share in blocks below 0.20 canopy: 0.74688567674113.

The cached stage result is 105,215 trees sustained at 3,000 planted per year, rounded to roughly 105,000. The cached carbon result is 19,969 tonnes for 37,172 usable-diameter trees, rounded to roughly 20,000; 44,892 trees lack an estimate. These are project model outputs, not independently rerun scientific results.

Both selected JPEGs were visually inspected, decoded successfully with Pillow, and found byte-identical to their pinned Git blobs. Dimensions: 1600 x 960.
- `urban-studio-01-the-forest.jpg`: SHA-256 `8ba269cf203d1da3e1bae82829ec3dfc459a38b9627f13969fc9248feb2e5e9c`.
- `urban-studio-07-the-canopy-homes-stand-under.jpg`: SHA-256 `1b22dd0e780cd544df265aa78bbee9ebbce27bc0935208880ce84ddd9a128c4f`.

The first screenshot's legend/project contains 82,064 places, but its log says only the first 30,000 are drawn. The caption therefore describes the inventory in the project rather than claiming all trees appear as individual points.

## Editorial boundaries

- The inventory covers City-managed trees in the municipality, not every tree in metropolitan Melbourne; canopy includes public and private land.
- The 20.1% is the unweighted average of block cover, not area-weighted municipal canopy cover. The 15.8% weights block cover by dwellings. Neither measures shade at a dwelling or human heat exposure.
- Data vintages differ. No present-day or longitudinal change claim is made.
- Santamour comparisons use the named-at-rank denominator and a declared guideline, not a legal standard or proof of ecological harm.
- A recorded species count is not complete metropolitan biodiversity. The uncertain extrapolated richness of 707 is omitted.
- Planting equilibrium assumes constant model rates. Its sensitivity is not observed treatment efficacy.
- Independent-removal uncertainty does not include uncertain parameters or correlated losses.
- Carbon is a modelled stock for a subset, not measured storage, a citywide total, annual sequestration or a carbon-credit claim.
- Circuit output depends on a hypothetical resistance surface and is not observed wildlife movement.
- Project checks are not peer review or field validation. Future scientific/social value is framed as a possible use.

