# Editorial source record: Design Studio

Prepared 12 November 2026, Asia/Tokyo. Companion to the article and publishing JSON with the same stem; not part of the reader-facing article.

## Commit boundary

- Previous article endpoint: `16783b81eda9a60964ef04d2128f425bd62843db`, land use and transport.
- New root commit: `ac0f7c344486b97fa61645c41b3dc4afef8e52cb`, “The Design Studio: a building drawn by hand, and its street (ADR 0095-0098)”, dated 12 November 2026; 107 changed files including 25 gallery images.
- The physis gitlink in this commit is `a60749ad97f1799fe63ff8d8eace3427ff8b3d4c`. The article relies on the root ADR's description of the roof implementation, not on an independent review of that submodule's algorithms.
- Initial status: dirty nomos and tyche submodules; untracked markets foam/money/procedure/system/valuation directories; existing temporary note and news directory. These pending changes are excluded from the article.
- Project documentation, source snippets and captions were read using `git show` at the reviewed root commit. Earlier ADRs describe intermediate stages; the final application README and release notes establish the current feature set.
- No project code was changed. Only this article's three local package files were created; no publication, commit or push was performed.

## Primary project evidence

All paths below refer to `ac0f7c344486b97fa61645c41b3dc4afef8e52cb`.

| Source | Supports |
| --- | --- |
| `development/release-notes/2026-11-12.md`, section 1 | Current Design Studio release scope and its four constituent decisions. Section 2 is already covered by the preceding article. |
| `applications/design-studio/README.md` | Draft status, five views, editing workflow, 44 catalogue kinds, import of GLB models, light/cost/rules panels, geographic setting, street workflow and limitations. |
| `development/decisions/0095-the-design-studio.md` | Rooms derived from wall geometry; brief checked statement by statement; quantities, cost ranges and fabric transmission; reusable document and API; example schemes and their verification limits. |
| `development/decisions/0096-what-stands-in-the-rooms.md` | Rectangular piece representation, occupancy and clearance checks, reachability from room doors, adjustable person width, 5 cm grid, walk-through view and custom models. |
| `development/decisions/0097-the-shell-of-a-drawn-building.md` | Roof forms and geometry, cladding, elevations, sun/sky/daylight calculations, simplified obstruction geometry and unfinished hourly thermal work. |
| `development/decisions/0098-the-street-a-building-stands-on.md` | Building-face street widths, manually arranged strips, sampled footpath sunlight and individual building-height limits; no claim to legal reserves; multiple-height limitation, omissions of trees/awnings/terrain. |
| `docs/gallery.md`, section 29 and credits | Bedroom brief, wardrobe conflict, exterior, Brooklyn daylight, Carroll Street layout and neighbour-height scenario. |
| `visualization/js/plan/catalogue.js` | Catalogue count and explicit statement that clearances are designer defaults. |
| `domains/architecture/environment/include/architecture/environment/panes.hpp` | Average daylight factor formula and its assumptions; direct clear-sky energy excludes diffuse sky and ground-reflected components. |
| `domains/architecture/environment/include/architecture/environment/solar.hpp` | Heights evaluated individually with other heights fixed, protecting receiver points already meeting the requested hours; prism and discrete-time model. |
| `applications/design-studio/schemes/victoria-grz.json`, header and exclusions | Scheme explicitly states it was not checked clause by clause and lists unassessed provisions. No provision values are presented as verified law in the news. |

## External primary context

Read through web tools during this review:

- CIE, International Lighting Vocabulary, daylight factor: https://cie.co.at/eilvterm/17-29-121. Supports the indoor/outdoor ratio interpretation and exclusion of direct sunlight. The article does not imply CIE validation of the implementation.
- Overture Maps, building schema: https://docs.overturemaps.org/schema/reference/buildings/building/. Supports footprint representation and optional height information; the 6 m fallback is specifically Noetarium's choice, established by project documentation.

No claims of industry-first functionality or superiority over commercial products are made. The internal survey's competitor claims were not independently verified and are not repeated. Current Victorian legal provisions were not assessed; the article reports the implementation's own declared verification gap and does not give regulatory guidance or a compliance determination.

## Worked examples and numerical checks

- Counted 44 `piece(...)` entries in the committed `CATALOGUE` array, corroborating the final README; the earlier interior ADR's 36 predates eight outdoor additions.
- Three bedrooms of at least 9 m² is an example brief. Moving a wall leaves two meeting it, per the committed gallery. It is not stated as a statutory threshold.
- The wardrobe/bed conflict is shown in the inspected screenshot. Its clearances and 0.6 m default person width are adjustable assumptions. Article mentions the 5 cm resolution and the rectangular representation.
- Carroll Street's inspected section and gallery show a 240 m study length.
- Committed gallery reports the hypothetical neighbour change from 14.8 m to 30 m and mean footpath sunlight from 1.24 h to 1.11 h. The raised-neighbour screenshot was inspected and shows 30.0 m and mean sunlight rounded to 1.1 h. No fresh simulation or field measurement was performed.
- The article avoids treating a building's individual height limit as permission, a jointly feasible set of heights, a sunlight guarantee over an entire year, or an optimum over all buildings.

## Images

All selected images were visually inspected, decoded with Pillow and compared byte-for-byte with Git blobs at the reviewed commit. Each is 1500 × 950 pixels and matches the working copy.

| Role | Committed path | SHA-256 |
| --- | --- | --- |
| Cover and figure 1 | `assets/gallery/design-studio-16-from-the-street.jpg` | `eb2a9e69f705a93cc6496255358a9778d10021b4b510a1e01610de36e68be8ec` |
| Figure 2 | `assets/gallery/design-studio-04-what-stands-in-the-rooms.jpg` | `cba1a60ddb8f2a0f40f646da4ec29d04bace4a3ce27bb265568d93b23e042db0` |
| Figure 3 | `assets/gallery/design-studio-22-the-street-in-section.jpg` | `4c37a1f3fe6e5cf71dd6d51c51fe028b46671eae1700c89e72f009f6834ece3c` |

Also inspected `design-studio-23-a-neighbour-raised.jpg`, used as corroboration but not embedded. Screenshots are the project's MIT visualizations; mapped buildings and ways retain Overture/OpenStreetMap attribution and ODbL terms. Public raw URLs are pinned to the commit; remote delivery was not tested.

## Evidence limits

- This is news about an implemented draft tool and its worked examples. It is not a measured building-performance study, certification, independent replication or a claim of validated construction costs.
- “Light and air” in plan checks involves glass/openable-area ratios. The article does not call that an airflow simulation. Window sunlight and estimated average daylight factor are distinguished from each other and from the rendered scene.
- Furniture reachability is within a room from its doors, not a verified continuous accessible route from outdoors. Imported detailed meshes retain rectangular footprints for domain analysis.
- The current sky/street geometry uses simplifications. Roof volumes above wall height, trees and awnings do not all participate in the numerical shadow model even when visible.
- Cost rates are unsourced assumptions; fabric heat transmission is not annual energy demand. Hourly thermal analysis, equipment service networks and automated assistants remain planned.
- Project-reported implementation checks were reviewed in the documentation, not rerun. Editorial checks concern the article, metadata, selected assets and source consistency.
- Research, education and public-discussion benefits are framed as potential uses, not demonstrated outcomes or deployments.

## Final package checks

- Publishing JSON parsed; title, 53-word summary, cover URL and visible author/editor/contact agree with the article.
- Article: 1,193 whitespace-delimited words after stripping link destinations, including headline, date, summary, captions and credits; exactly three figures.
- All nine distinct commit-pinned repository/image targets in the article exist in Git. Text is valid UTF-8 without replacement characters.
- Final HEAD remained `ac0f7c344486b97fa61645c41b3dc4afef8e52cb`. The working tree also gained an unrelated `domains/markets/CMakeLists.txt` modification during review; this task did not write that file or any of the pending markets/submodule work.
- This package remains local and unpublished.
