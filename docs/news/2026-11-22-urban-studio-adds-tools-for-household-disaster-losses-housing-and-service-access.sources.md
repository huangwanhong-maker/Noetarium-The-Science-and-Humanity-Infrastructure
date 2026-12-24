# Editorial source record: Urban Studio adds tools for household disaster losses, housing and service access

Prepared 22 November 2026, Asia/Tokyo. One article covers the new committed work since the preceding city-finance, climate and waste package. Numerical results are attributed to committed demonstrations; the application, engines and scientific checks were not run for this article.

## Review boundary and scope

- Previous reviewed root: `7036f702c05f75f26af8a55c1b9f03f93293f996`.
- Reviewed root: `8020d6f0648f187f410ce6721c8df2292cbc8276`.
- Range: five commits, 140 files changed, 9,352 insertions and 102 deletions. The range adds 29 gallery JPEGs; this article selects three.
- `9a2194fa273ab267620027d4ac87adb21d3fa426`, 22 November 2026, 10:42:00 +09:00: vulnerability, household well-being and public transport, ADRs 0149–0151.
- `3f321a7c4f9f02ed997acff84d3f4a81801c0b70`, 11:25:30 +09:00: gallery additions and chart presentation.
- `7091c239d366271c246fc9a53cbd9aa2c16feb75`, 12:45:58 +09:00: project financing and waste emissions, ADRs 0152–0153.
- `4a22a8dc39688b8aa3d6cb9abb7c7939fe3e61a2`, 15:14:51 +09:00: open-space access, ADR 0154.
- `8020d6f0648f187f410ce6721c8df2292cbc8276`, 15:40:58 +09:00: housing surveys, ADR 0155.
- Existing work at initial inspection: untracked `docs/news/`, `docs/reports/` and `docs/[DONT COMMIT]TEMPERARY_NOTE.md`; tracked worktree clean. Existing materials were preserved. Only this package's three new files were written.
- The earlier article correctly described the financing and waste-inventory links as unfinished at its own pin. ADRs 0152 and 0153 implement these links in the newly reviewed range. The new article reports that progression without rewriting the earlier review boundary.

## Committed evidence and interpretation

All repository paths below refer to the reviewed root. The release note and all seven decision records were read. ADRs 0149–0151 were initially read from the clean working tree; subsequent claim checks use pinned source objects and the exact release boundary. Article URLs are pinned throughout.

### Vulnerability and Freetown

- `development/decisions/0149-vulnerability-fragility-and-the-library-as-a-credal-set.md`: alternative damage functions; class-wide model application; model range versus the more permissive asset-specific envelope; declared weights for a mean; fitting, parameter-grid updating and back-testing of fragility.
- `api/tests/check_vulnerability.py`, selected assertions: class-consistent model results, no mean without weights, a declared weighted mean, sensitivity below the first hazard map, asset-file reading, synthetic fragility recovery, no-data posterior and JRC fallback disclosure. Source assertions were inspected, not executed.
- The committed Freetown demonstration has 153,435 buildings and six return periods. Across nine JRC models it reports US$3.48 million–US$11.8 million average annual loss; the original assessment's own method reports US$0.81 million. The article retains this discrepancy and the unresolved contributions of transferred functions and interpreting return-period maps as simultaneous events. It does not claim successful reproduction or local calibration of the original assessment.
- Counting floods below the first available map by a linear extension raises the recorded annual losses approximately eightfold. This additional sensitivity was reviewed but omitted from the article for length; the published range is the default without that extension.
- Fragility survey illustrations are invented. They are distinct from Freetown's source building exposure and flood maps. No new field damage survey is claimed.

### Household well-being

- `development/decisions/0150-household-well-being-losses.md`: income, transfers, consumption-financed reconstruction, savings and support, utility integration and equivalent national-mean consumption. The household formulation follows Walsh and Hallegatte's 2019 working paper; it is distinct from the earlier country model.
- `api/tests/check_wellbeing.py`: log-utility series, small-loss limit, return-period weights and a hand-specified two-household ranking example. Read as software expectations, not empirical welfare evidence.
- The main example is a different, invented 100,000-person city, three districts and five income groups. Every household and parameter is declared. The poorest fifth's 22% asset-loss share and 67% well-being-loss share, and the embankment's first/fifth ranks, come from its committed demonstration and gallery description.
- The selected screenshot shows the same income-group contrast. Its riverside asset-share prose rounds differently from the ADR (45% versus 46%); that district-share statistic is not used in the article. No clinical measure of well-being, observed poverty transition or empirical intervention benefit is asserted.
- The building-loss model is not yet connected to household assets. The article retains the need to locate households among buildings and compare recovery assumptions with observations.

### Public transport

- `development/decisions/0151-public-transport-and-sdg-11-2-1.md`: GTFS calendars and exceptions, basic/extended route types, departures, random-arrival mean waits, network and straight-line distances, declared tram classification and frequency conditions.
- `applications/urban-studio/plugins/transit/templates/melbourne.json` and `tools/access.py`: Town Hall centre, `km: 2.5`, morning window 07:00–09:00, optional 20-minute mean-wait filter and five readings. Real population is modelled from GHS-POP and allocated among Overture buildings by floor area, with 50-metre aggregation in `api/python/science/risk.py`.
- `data/products/transit_service.py`: Victorian Department of Transport and Planning GTFS Schedule, CC BY 4.0; declared service day, calendar handling, 06:00–22:00 departures, and geographic extraction. The recorded day is Wednesday, 2 December 2026, later than this article. It is explicitly described as scheduled service, not an observation already made.
- The demonstration reports 271,453 modelled residents and 1,343 stops, with 92.0% low-capacity-tram access, 98.6% high-capacity-tram access and 100% straight-line access. The optional frequency condition lowers the first to 91.5%; omitted for length.
- The `km` UI label says radius, but `risk.place` gathers map tiles and a population window without a final circular population clip. The article therefore says central-Melbourne study window and does not assert an exact radius or equate its population with the explicitly clipped open-space square.
- `api/tests/check_transit.py`, source read: regular-headway mean wait, tram capacity, a street-corner example, invalid capacity rejection and open-space distance/area fixtures. No check was executed.
- No city-wide Melbourne coverage, actual ridership, punctuality, affordability, disability-specific access or official SDG submission is claimed.

### Open space

- `development/decisions/0154-open-space-and-sdg-11-7-1.md`: Overture base-theme land-use and land-cover mapping, union area on a declared raster, alternative kinds/distances/minimum sizes, sampled polygon boundaries and network joining.
- `applications/urban-studio/plugins/transit/tools/openspace.py`: 5 km square, explicit population clipping to the square and map gathering with a 0.5 km margin. The case reports 220,211 modelled residents; 78.3%, 89.0% and 94.8% within 400 m along the network under progressively wider kinds of land; 11.0%, 13.3% and 17.6% of the square covered.
- The fourth screenshot bar is a different distance/size rule, 300 m straight-line access to parks at least 0.5 ha, giving 62.7%. The caption identifies this difference. It is not presented as a comparable fourth land-only definition or a universal WHO standard. The article does not make an independently verified WHO recommendation claim.
- Union area avoids overlap double-counting. The full official city indicator also requires delineation and street-area accounting. The reported square's land share is not labelled an official SDG 11.7.1 value.
- Potential public access has not been ground-verified; broad green land is not assumed freely accessible. Other recorded limitations include tile-cut polygons affecting minimum-size readings, missing demographic disaggregation and boundary sampling rather than observed entrances.
- The code's reported network-joining improvement, from 22 seconds to about one in a case, was reviewed but not included as a general performance claim.

### Housing

- `development/decisions/0155-shelter-and-sdg-11-1-1.md`: union of water, sanitation, living-space, durability and tenure deprivations; four statuses for each component; population ratios; ultimate-cluster variance; district domains within the whole design; missing-answer bounds and separate housing-cost calculation.
- `applications/urban-studio/plugins/shelter/tools/shelter.py`, selected output/call lines: `shelter.assess`, confidence input, six readings, missing-answer bounds and district output. `api/tests/check_shelter.py`, full source: four hand-specified households, union and bounds, housing cost and rejection of undeclared tenure rules. These checks were not run.
- Entire survey and represented city are invented: 1,200 households in 60 clusters, four districts, weighted to 110,000 households. Values 44.2%–64.2% across definitions, 55.9% central under five components and 49.9%–60.7% bounds for unknown answers come from the committed demonstration.
- The central estimate uses resolved household status and carries a missingness assumption. The source also gives a 95% sampling interval of 52.8%–59.1%. The article does not conflate that interval, the missing-answer bounds and the definition range.
- Deprivation is combined as a union, not the sum of component shares; output is people-weighted, not a raw percentage of survey households. No real-city deprivation finding or official settlement classification is claimed. Housing cost above a threshold is treated separately from the full dimensions of adequate housing.

### Project finance and waste emissions

- `development/decisions/0152-a-projects-financing-plan.md` and `applications/urban-studio/plugins/programmes/tools/project.py`, selected lines: captured receipts dated into fiscal projections, construction financing, reserve/loan choice, receipts pledged to new debt service, and with/without comparisons. Capital receipts do not enter operating surplus.
- Invented Ardel example: largest modelled scale 2.17 with pledged receipts versus 1.85 without; 1.90 with unpledged receipts. The article uses the first comparison and notes timing. The new plan lacks a debt-stock ceiling and uncertain-receipt treatment; earlier fiscal capacity functionality must not be silently attributed to this new plan.
- `api/tests/check_programmes.py`, final selected assertions: a 300-unit project, 100-unit receipt, 200-unit zero-interest loan; 50-unit annual service against 100-unit surplus; largest scale 1 with receipts versus 2/3 without. Read as a hand-worked software fixture, not a new finance run.
- `development/decisions/0153-what-waste-emits-carried-into-the-inventory.md` and `applications/urban-studio/plugins/materials/tools/waste_emissions.py`, selected lines: first-order decay of historic deposits; declared site opening years and back-grown disposal; composting/digestion and burning; versioned parameters; output columns matching inventory entries. This supplies entries for addition to an inventory, not automatic reconciliation of all existing entries.
- Invented waste scenario: BASIC total 63,145 t CO2e under 2006 defaults versus 81,149 with 2019 parameters. Arithmetic gives a 28.51% difference, rounded to 29%. It is a parameter-edition contrast within one scenario, not a measured emissions increase, a mitigation effect or a change in waste behaviour.
- `api/tests/check_waste.py`, lines 91–103 at the pin: worked food-decay formula, zero first-year emissions under the delay convention, composting gases and GPC scope/BASIC treatment. Source read, not executed. Wastewater, technology-specific incineration and decay-parameter uncertainty remain unfinished.

## External primary sources

Browsed on 22 November 2026. These sources establish method and indicator context; browsing is not an independent audit of the implementation.

- UN Statistics Division / UN-Habitat, SDG 11.2.1 metadata, updated 23 April 2025: <https://unstats.un.org/sdgs/metadata/files/Metadata-11-02-01.pdf>. Definition on page 1 gives network distances of 500 m and 1 km. Frequency guidance on page 9 discusses a 20-minute mean wait as an additional/secondary measure. The metadata names trams as public transport, but does not assign them in its example low/high lists. The implementation's tram treatments are declared alternatives, not competing UN-issued classifications.
- UN Statistics Division / UN-Habitat, SDG 11.7.1 metadata, updated 23 April 2025: <https://unstats.un.org/sdgs/metadata/files/Metadata-11-07-01.pdf>. Pages 2–3 distinguish freely accessible spaces from unverified potential spaces; pages 8–10 describe city delineation, street area and 400 m network access. Supports the article's distinction between exploratory access calculations and the complete area indicator.
- UN Statistics Division / UN-Habitat, SDG 11.1.1 metadata, updated 20 December 2021: <https://unstats.un.org/sdgs/metadata/files/Metadata-11-01-01.pdf>. Pages 3–4 give the five-deprivation union; pages 9–10 include living-space and affordability criteria and limitations. No older global population statistics from its introductory discussion were reused.
- Walsh and Hallegatte (2019), *Measuring Natural Risks in the Philippines: Socioeconomic Resilience and Wellbeing Losses*, Policy Research Working Paper 8723: <https://documents1.worldbank.org/curated/en/482401548966120315/pdf/WPS8723.pdf>. Abstract and framework context read for household recovery and differing asset/well-being priorities. The Philippines results in the paper are not the studio's invented-city results and are not quoted numerically in the article.
- Huizinga, de Moel and Szewczyk (2017), *Global flood depth-damage functions: Methodology and the database with guidelines*, European Commission JRC, EUR 28552 EN: <https://publications.jrc.ec.europa.eu/repository/handle/JRC105688>. Publisher record read for the continental/category damage curves, national maximum damage and local-adjustment context. The full report was located in search but not independently audited against all imported curves.
- IPCC Task Force on National Greenhouse Gas Inventories, 2019 Refinement overview: <https://www.ipcc-nggip.iges.or.jp/public/2019rf/index.html>. Explicitly states that the Refinement supplements, and is used with, the 2006 Guidelines. The waste-volume chapter and official presentation were located in search; no claim is made here of a fresh equation-by-equation audit of the complete waste guidance.

## Gallery inspection and attribution

All three selected images were visually inspected locally and compared byte-for-byte with their blobs at the reviewed root. All are 1600 × 960 Urban Studio screenshots. No image was generated or modified in this task.

| Image under `assets/gallery/` | Bytes | SHA-256 |
| --- | ---: | --- |
| `city-wellbeing-01-income-groups.jpg` | 233,438 | `508ff2df42d81b88785637c2bc39be5290aa4ddb3c3fd15c1953e7fb9f1128d2` |
| `city-openspace-01-readings.jpg` | 237,026 | `732d5824e563ced581d24ed126207b9c234bde767486dbb3b05890e8b6f7ac88` |
| `city-shelter-01-readings.jpg` | 216,999 | `b8834bff004f3acf9d2f4de22a70454b936ed20d315977dc3b02c4440d1bb3cf` |

- The well-being image is the cover. Its caption and publishing credit explicitly identify invented households and parameters. The housing image likewise carries a synthetic-data caption.
- `docs/gallery.md`, sections 47.1, 52, 52.1, 53, 54 and 55: demonstration context, descriptions, credits and capture method. The gallery records that these screenshots were taken on 22 November with `applications/urban-studio/tests/drive-city.mjs`, a separate server store, template projects and page-driven tool calls. This editorial review did not rerun the driver.
- Screenshots are Noetarium's under MIT. Their source data retain their own terms. Open-space data credits are preserved visibly and linked to the pinned gallery credits: Overture release 2026-10-21.0, © OpenStreetMap contributors and other sources including Google Open Buildings and Microsoft (ODbL as recorded in the gallery); GHS-POP R2023A and building-height inputs from European Commission JRC (CC BY 4.0). The caption's credit link retains the fuller source list.
- Freetown source data are credited in the gallery to the World Bank, JBA Risk Management and Freetown City Council (CC BY 4.0); damage functions to Huizinga, de Moel and Szewczyk (2017), European Commission JRC; Victorian GTFS to the Department of Transport and Planning (CC BY 4.0). No screenshot of those sources is used as the cover.

## Editorial validation

Passed editorial checks: article title, date and summary agree with the publishing JSON; slug and review pins agree with the package boundary; author, editor and email are visible at the article's end; all three files decode as UTF-8, have final newlines and contain no trailing whitespace. All 12 distinct repository URL targets resolve to blobs at the pinned commit. All three figures match the committed bytes and are 1600 × 960 pixels. The reviewed range's 29 new gallery files were recounted from Git. The article contains 1,526 words including summary, captions and credits after removing link destinations.

Scientific validation is limited to reviewing committed source expectations and demonstration provenance; no scientific suite, engine, simulation, model call, build, acquisition, figure generator, Git commit, push or publication was performed. Final worktree inspection retained the same untracked news, reports and temporary-note categories; no tracked implementation file was changed.
