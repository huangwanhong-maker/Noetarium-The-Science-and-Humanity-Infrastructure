# Editorial source record — 7 November 2026

## Scope

- Article: Noetarium adds global 3D city mapping, flood exposure and travel-time analysis
- Previous article endpoint: 3e9f46349ee19ef93afcf326a9a52b1437330d7d.
- Reviewed endpoint: 79b945633b81e4c59624c21b4f6abf59554322d7.
- New commit: 79b9456, "The whole Earth in the Urban Science Workbench: one 3D GIS, any city, the world's development data (ADR 0078)".
- Repository: https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure
- Repository claims and image URLs are pinned to the reviewed endpoint. The article concerns this committed update, not concurrently edited or untracked source files.
- Prepared as a local draft; no publication, commit or push performed.

## Repository evidence

All paths below refer to the reviewed commit.

| Source | Editorial use |
| --- | --- |
| development/release-notes/2026-11-07.md | Scope of worldwide GIS, territory, flood-risk and access additions. |
| development/decisions/0078-the-whole-earth-in-the-urban-workbench.md | Previous city-specific arrangement; on-demand world geometry; height hierarchy; source limitations; local and global analytical scope. |
| applications/urban-science-workbench/plugins/territory/README.md | Development layers; H3 resolution; national/economy poverty data limitations; survey vintages; descriptive composite weights. |
| applications/urban-science-workbench/plugins/flood-risk/README.md | Freetown imported assessment, processed portfolio, depth-map overviews, exposure versus damage, annual-loss calculation limitations. |
| applications/urban-science-workbench/plugins/access/README.md | Simplified walking and road reach; network-edge and routing assumptions; Melbourne counter shares against 12 previous same-weekday observations. |
| data/products/freetown_flood.py | Approximately 4 m overview use; catalogue duration inferred from reported annual loss; sum of BuildingTIV, ContentsTIV, BITIV and OtherTIV as the portfolio value at each location. |
| data/registry/freetown-flood-risk.json | Assessment provenance, data scope and CC BY 4.0 licence. |
| data/registry/overture-maps.json | Overture release, on-demand geometry and attribution. |
| data/registry/ghs-built-h.json | JRC height grid, 2018 reference epoch and average-cell interpretation. |
| data/registry/worldbank-pip.json | Economy-level poverty surveys, purchasing-power basis and data limitations. |
| data/registry/space2stats.json | H3 regional statistics and source attribution. |
| data/registry/jrc-flood-hazard.json | River-flood hazard scope; distinction from the detailed Freetown case. |
| assets/gallery/urban-world-01-kathmandu.jpg | Visually inspected: 154,092 buildings; 8% with recorded height or floors; estimated-height legend; source credits. |
| assets/gallery/urban-world-04-freetown-reached.jpg | Visually inspected: 7,293 of 153,435 building records; 4.8%; approximately USD 384m portfolio exposure above 15 cm; reported annual loss USD 808,904.91; event-catalogue inference explicitly disclosed. |

The gallery's new eight-image sequence and its captions were reviewed; the two images used in the article were opened for visual inspection. Exact image-byte and referenced-path checks are recorded below after validation.

## External primary sources consulted

- World Bank, Freetown, Sierra Leone Flood Risk Assessment:
  https://datacatalog.worldbank.org/search/dataset/0066934/freetown-sierra-leone-flood-risk-assessment
  Search retrieval confirmed the official catalogue description: 1 m river/surface-water maps, six return periods, building exposure, 1,943 stochastic events and CC BY 4.0. Its catalogue count is 153,436; the article deliberately uses the processed workbench count of 153,435. The loader skips rows with unparseable required fields, but no row-by-row reconciliation was conducted to establish the precise cause of the one-record difference.
- European Commission, GHS-BUILT-H R2023A:
  https://human-settlement.emergency.copernicus.eu/ghs_buH2023.php
  https://human-settlement.emergency.copernicus.eu/download.php?ds=builtH
  Supports the 2018 reference epoch and roughly 100 m grid. This is an estimated average, not a present-day survey of each building.
- World Bank Poverty and Inequality Platform:
  https://pip.worldbank.org/about
  Survey-based income/consumption basis.
- World Bank Poverty and Equity Briefs:
  https://www.worldbank.org/en/topic/poverty/publication/poverty-and-equity-briefs
  Supports the USD 3.00 international line at 2021 purchasing-power parity.
- World Bank Space2Stats:
  https://worldbank.github.io/DECAT_Space2Stats/readme.html
  https://worldbank.github.io/DECAT_Space2Stats/why_hexagons.html
  Confirms H3-based summaries and geographic aggregation.
- Overture building schema:
  https://docs.overturemaps.org/schema/v1.18.0/reference/buildings/building/
  Confirms that building height is an optional attribute.

## Interpretation and boundaries

- This is news of software and data integration, not a claim of a newly discovered scientific law, independently validated risk model or universal current digital twin.
- Worldwide geometry depends on source coverage. The detailed flood assessment is specific to Freetown; pedestrian-counter comparisons are specific to Melbourne.
- The Kathmandu screenshot reports an 8% recorded-height-or-floor-count share over its full 154,092-building view. A different central-tile percentage is not substituted for this extent.
- National/economy poverty values shown on hexagons are not neighbourhood estimates. Sources differ in spatial resolution, epoch, survey year and meaning.
- Composite weights express choices. No empirical claim that the resulting ranking measures objective urban quality is made.
- The Freetown USD 384m is exposed portfolio value, including several insured-value components. It is not estimated flood loss or a sum of current building sale prices.
- The approximately USD 809,000 annual loss comes from the existing assessment. The catalogue duration of 10,000 years is inferred from summed event losses divided by the published annual average. Reproducing that average therefore does not provide independent validation.
- Differences between integration of sparse loss-curve points and an event-table average are not presented as a new damage forecast.
- The article's suggested benefits for research, education and public discussion are explicitly prospective editorial interpretations, not measured social outcomes.
- No quotations, interviews, institutional endorsements or peer-review claims were invented.
- No scientific engines, data-acquisition jobs, application services or full test suites were run for this writing task.
- Image credits transcribe the sources shown in the gallery, with the Freetown assessment credited separately. Commit-pinned public URLs are supplied; local existence does not establish remote publication or HTTP availability.

## Validation

- Editorial checks passed: publishing JSON parses; article title and summary match metadata; date, category, author, editor and contact match the requested fields; visible end credits are present.
- Article package contains approximately 1,147 words including metadata/captions/credits under the validation script's plain-text count; summary contains 50 words.
- All six commit-pinned repository/image links in the article resolve to Git objects at the reviewed endpoint.
- Both images opened for inspection are byte-for-byte identical to their committed counterparts.
  - Kathmandu SHA-256: `065b9bcf254ac8b1231404583c7a3c5e9ba7b04f76ecd98fffc28f1a53fb4046`.
  - Freetown SHA-256: `6dc839989defb504f91a65b52281c73078099ce3ca12c0590862b2a0a6ed279c`.
- HEAD remained at `79b945633b81e4c59624c21b4f6abf59554322d7` at validation; exactly one commit follows the previous article's reviewed endpoint.
- Concurrent changes outside `docs/news/` were visible during research and validation, including network and spacetime source files. They were neither edited nor incorporated into the article.
- This task created only the new article, its publishing JSON and this source record. Existing news drafts were preserved.
