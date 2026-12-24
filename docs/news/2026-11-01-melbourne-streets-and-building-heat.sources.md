# Editorial source record

Reporting date: 1 November 2026 (Asia/Tokyo). Article: `2026-11-01-melbourne-streets-and-building-heat.md`. CMS fields: `2026-11-01-melbourne-streets-and-building-heat.publishing.json`.

## Reviewed scope

Previous article endpoint: `e7e810baa608bd75b1c3342eb8292f87f1f68bb4`. Reviewed endpoint: `8b494cd5326091e4ec747bceda12f93e5a67e540`. Six new root commits:

- `ee3674e`, 31 October: urban science, Street Oceanography, Urban Building Workbench and planned architecture (ADR 0060).
- `fd3e747`, 31 October: the workbench on the README front page.
- `0b40b11`, 31 October: six planned domains related to the life sciences (ADR 0061).
- `846b173`, 31 October: Landscape Dynamics and implemented architecture modules (ADR 0062).
- `64a9bfa`, 31 October: district editing, connected building volumes and district heat (ADR 0063).
- `8b494cd`, 1 November: focused tabs, condensed findings and interface refinements.

Project reads used the reviewed commit, including release notes for 31 October and 1 November, application and plug-in READMEs, ADRs 0060–0063, the architecture README, the landscape theory note and the gallery. Later working-tree changes were excluded. These include additional city/Valdrada/New York data, altered urban room/building tools and UI, revised data products, and ongoing Economy Atlas work. No companion repository changes are claimed by this article.

## Evidence and interpretation

### Street Oceanography

- `applications/urban-building-workbench/README.md` and `plugins/street-oceanography/README.md` identify the map sources, the recurring-count fits, the directional animation, the corridor model and their limitations. ADR 0060 supplies the implementation record. The selected gallery images are saved examples, not live city conditions.
- The city model contains 15,038 buildings in this snapshot. The gallery marks 86% as using default heights. The article therefore says most heights are defaults; it does not portray every rendered building as a measured reconstruction. Some heights can be inferred from mapped levels. The deliberately lowered gallery view is also identified.
- The water-like height is a visualization scale of one metre per hundred pedestrian crossings per hour. It is not a model or prediction of flooding. The calendar fit is a statistical baseline. The Christmas example is a contrast with recorded counts, not proof of a holiday's causal effect or an out-of-sample forecasting result. A project claim of an ordinary day's aggregate fit within 1% was not promoted as general predictive accuracy.
- Directional figures are animated from aggregate counts and an assumed walking speed. They are not tracked people, origin–destination trajectories or observations of individual route choices. Sensors are sampled cross-sections, not a city boundary; multiple crossings and unobserved arrivals prevent interpreting net crossings as the change in the city's population.
- Weather comes from reanalysis near the city centre, not a local gauge on each street. Correlations with weather or calendar variables do not by themselves establish causation. Counts do not measure visitors' needs, purposes, language or relationships. The shop pathway is a declared model, distinct from recorded co-location. The article avoids unverified claims about psychological or social attributes.
- The Swanston corridor uses mapped crossings, recorded input counts and a kinematic-wave calculation. Turns into side streets are absent; the plug-in explicitly identifies overestimated downstream flow. Modelled signals and walking parameters should not be treated as a calibrated operational crowd-safety system. The article presents scenario exploration, not a recommendation for an actual street intervention.

### Landscape Dynamics and architecture

- `plugins/landscape-dynamics/README.md`, ADRs 0062–0063 and `domains/urban-science/theory/landscape-dynamics.md` support the editable junction/segment/block representation, event history, modelled spacetime, simplified descriptions and memory.
- Free edits are subdivision of a street, opening a passage and joining blocks. Regularity checks concern the mathematical structure. They do not establish legal permission, planning compliance or physical constructability.
- Stores, institutional transitions, attraction/stay rates, thermal parameters and the rule for a recognised passage are declared assumptions. The model's recognition status changes allowed events by construction. It is not an empirical discovery of meaning, institutional behaviour or a universal sociological law. The article frames it as a specific rule that can be inspected.
- Results described by the project as exact apply to the specified finite model and its mathematical conditions. The article does not call the software an exact predictor of a real district or claim independent formal verification of the proofs.
- The shared-wall example has 440 building volumes and 565 shared walls in the constructed district model. Those are project-derived representation counts, not a new building survey. The buildings and ground blocks are not yet one fully subdivided complex: ADR 0063 notes that their representations are associated by location and courtyard holes are not carved. The article avoids claiming a completely unified indoor/outdoor spatial model.
- Architecture has implemented `space` and `environment` modules, while its standalone application plug-in and other modules remain planned. Generated rooms are regular grids fitted to bounding geometry, not measured floor plans. Fabric properties and air conditions are declared. Heat transfer uses shared walls and solar/ambient gains; transfer across room edits preserves the model's heat accounting. No measured energy performance, calibrated indoor temperatures, thermal comfort outcome or whole-city weather model is asserted.
- The 1 November interface refinement is distinguished from the scientific capabilities introduced on 31 October. No new Landscape Dynamics screenshot was present in the reviewed gallery; the figures are captioned as Street Oceanography views, and none is fabricated to illustrate later features.

### Planned life-science domains

- ADR 0061 explicitly marks molecular science, cell biology, microbiology, physiology, developmental biology and ecology as `planned`. Their new READMEs and manifests establish scope and dependencies. They do not establish six functioning scientific engines. Existing genomics, evolution and neuroscience are separate from this planning change.

## Public sources and data checks

Primary web sources consulted:

- City of Melbourne, *Pedestrian Counting System (counts per hour)*: https://data.melbourne.vic.gov.au/explore/dataset/pedestrian-counting-system-monthly-counts-per-hour/ — hourly counts and sensor-location considerations. Its descriptive text says directional readings are not included; see the discrepancy below.
- City of Melbourne, *Business establishments location and industry classification*: https://data.melbourne.vic.gov.au/explore/dataset/business-establishments-with-address-and-industry-classification/ — CLUE data, 2002–2024, establishment locations and industry classifications. An establishment is a location, not necessarily a distinct enterprise.
- OpenStreetMap, *Copyright and License*: https://www.openstreetmap.org/copyright — contributor attribution and the Open Database License. Captions and metadata credit the map contributors and link the terms.

The dataset-page direction note differs from the acquired file. The committed registry requests `direction_1`, `direction_2` and `pedestriancount`. The local acquisition at `data/cache/melbourne-pedestrian-counts/current/counts.csv` was inspected read-only: its header contains those fields, and the first three sampled rows have directional values 2 + 5 = 7, 0 + 3 = 3 and 2 + 5 = 7. The accompanying `retrieval.json` records the City's export URL, retrieval at `2026-10-30T15:14:25+00:00`, 103,189,072 bytes and SHA-256 `b25a776fe5738ed53ee9da7449ce46a8f55ea8a6bfcc04a14d4fd1760048ff2b`. Editorial validation checks that hash against the cached file. This supports the presence of directions in the acquired snapshot; it does not establish that all provider descriptions are current.

An attempt to inspect a one-record response from the live dataset API failed in the web tool, and a read-only Python request was denied by the local network sandbox (WinError 10013). No escalation was needed: the article relies on the inspected cached acquisition, the committed application sources and attributed gallery examples for the directional feature. It does not assert a fresh independent download of the complete dataset.

The committed registry records a gap between November 2022 and October 2024 in the acquired historical coverage. The tide fits use the recent record beginning in October 2024. The article does not imply an uninterrupted series since 2009. The current hourly-count metadata has no explicit licence according to the project's registry; the article credits the City without independently assigning CC BY 4.0 to those counts. CLUE and other datasets retain their separately recorded terms.

## Images

All six new urban gallery images were visually inspected: `urban-01-tide.jpg`, `urban-02-high-water.jpg`, `urban-03-currents.jpg`, `urban-04-surge.jpg`, `urban-05-waves.jpg`, and `urban-06-tides-and-currents.jpg`. The article uses three, each pinned to `8b494cd5326091e4ec747bceda12f93e5a67e540`:

- Cover: `urban-01-tide.jpg`, the fitted pedestrian rhythm in the map, 13 March 2025 at 17:30. Buildings are lowered and missing heights are marked.
- `urban-04-surge.jpg`, recorded counts at 13:00 on Christmas Day 2025 compared with the fitted calendar baseline.
- `urban-05-waves.jpg`, a model of the Swanston corridor, with queues, signals and controls for crowd/space scenarios.

Image credits: The Science Infrastructures; counts: City of Melbourne; map data: © OpenStreetMap contributors, ODbL. Images are project screenshots, not photography of the streets or independently reproduced analyses. Their local bytes are checked against the reviewed git blobs. No imagery was generated or edited.

## Editorial verification

Checks cover metadata JSON, title/date/cover consistency, visible author/editor/email at article end, the three image references, UTF-8 integrity, the existence of linked source and image paths in the specified commit, matching gallery blobs, the acquisition-file hash and the presence of the three new deliverables. The reviewed HEAD is checked again before delivery. The previous news package is preserved.

No scientific or application test suite was rerun for this writing task, and the live application was not launched from the dirty working tree. Project-reported demonstrations, proofs and check counts are not recast as independent validation. Exact commit URLs are verified against local git objects, not guaranteed publicly retrievable through HTTP. Research, educational and public-discussion benefits are editorial possibilities rather than demonstrated adoption or policy outcomes. No application code was changed and nothing was published, committed or pushed.
