# data: Acquisition, Registry and Provenance

*Status: draft.* An edge of the architecture. Written in Python first, using the standard library, with numpy, Pillow and ecCodes (for GRIB2) in the product builders ([requirements.txt](requirements.txt)), and C++ readers later where performance matters. Running an AI model needs more (onnxruntime and ecCodes), listed in a second file for the same environment ([ADR 0022](../development/decisions/0022-ai-forecast-cyclones-and-disasters.md)):

```
python -m venv .venv
.venv/Scripts/python -m pip install -r data/requirements.txt                    # fetching and building (.venv/bin/python on Unix)
.venv/Scripts/python -m pip install -r data/products/requirements-models.txt    # and the AI model
```

## 1. Purpose

This directory finds, downloads or queries, verifies and records the external data the project uses. It then hands the data to the core and the applications as local files. The core never fetches data itself.

A user chooses **which** data to take and **how much** of it ([ADR 0012](../development/decisions/0012-selectable-parameterised-datasets.md)):

- a dataset is chosen by its manifest;
- the part and the amount are chosen by the manifest's parameters and named profiles.

Data of different kinds are kept apart ([ADR 0014](../development/decisions/0014-earth-atlas-separated-data-and-typed-layers.md)):

- a base map carries geometry, identifiers and names, and no values about the places it draws;
- values come as their own products, and applications join them to places by stated keys.

## 2. Modules

| Module | Scope | Status |
|---|---|---|
| [`registry/`](registry/) | One manifest per dataset: source, licence, checksum or query, parameters, profiles. The schema is in its README. | draft |
| [`acquisition/`](acquisition/) | `fetch.py`: fixed files, catalogue queries, gridded subsets and web requests into `data/cache/`, with `retrieval.json`. `erddap.py`: a client for ERDDAP's griddap. `ncss.py`: a client for THREDDS's NetCDF Subset Service. `opendap.py`: a client for OPeNDAP (DAP2) servers, for strided grids or the column beneath a place. `oai_pmh.py`: harvesting by OAI-PMH, page by page with resumption tokens, politely, each page kept as received. `remotezip.py`: members of zip archives on the web, by range requests. `on_demand.py`: requests made while an application waits (§3.1). `stac.py`: a minimal client of the STAC API (Item Search with geometry, time, query on properties, sort and paging), with Element 84's Earth Search over Sentinel-2 Level-2A; Copernicus Sentinel data are free, full and open, credited "Contains modified Copernicus Sentinel data <year>". `recipe.py`: an application's recipe, the datasets and products it needs, run in order from the command line or by the application's server (§3.2). `schedule.py`: an application's schedule (`schedule.json`), its recipe's steps and other scripts run again every hour, six hours or day, one job at a time (§3.4). | draft |
| [`catalogs/`](catalogs/) | `tap.py`: a minimal client for the IVOA Table Access Protocol, used for ESA Gaia, CDS VizieR and SIMBAD | draft |
| [`formats/`](formats/) | Readers and writers: netCDF classic (`netcdf3.py`), GeoTIFF, PMTiles, shapefiles, opening hours, exports, and DDI-Codebook 2.5 (`ddi.py`), the description of studies and their variables, and FITS (`fits.py`), astronomy's images and tables. netCDF-4/HDF5 and Zarr are planned. | draft |
| [`tiles/`](tiles/) | Terrain tiles of the Earth and the Moon in the globes' geographic pyramid, built on demand from ETOPO 2022, Mapzen's Terrarium, LOLA, EGM96 and Natural Earth's land, the sea at its surface with its floor beneath, every sample's provenance coded, synthetic detail below the data only on request and labelled (ADR 0049) | draft |
| [`products/`](products/) | Derived artefacts, built reproducibly from registered datasets, and their index `index.json` (§4). `ai_forecast.py` runs an AI weather model to make one. `archive.py` keeps each run of each forecast product in `data/cache/archive/`; `verification.py` scores the kept runs against analyses, station reports and best tracks. `observation_set.py` builds observations from station networks, with a rolling window; our own sensors' products come from [`observation/sensors/`](../observation/sensors/). | draft |
| `provenance` | Records of which data and which code produced each result. For now this is `retrieval.json` for each retrieval, and a `source` block in each product. | seed |

## 3. Usage

From the repository root:

```
python data/acquisition/fetch.py --list                          # what can be fetched, with parameters
python data/acquisition/fetch.py                                 # every fixed-file dataset
python data/acquisition/fetch.py gaia-dr3 --profile small        # a catalogue query, by profile
python data/acquisition/fetch.py gaia-dr3 --set g_max=9.5        # ... or with parameters overridden
python data/acquisition/fetch.py gfs                             # the latest weather forecast (ERDDAP)
python data/acquisition/fetch.py worldbank-indicators --profile life-expectancy
python data/products/star_catalog.py                             # build products (§4)
python data/products/field_grid.py --source gfs
python data/acquisition/fetch.py gfs-levels aigfs                # forecast models aloft (THREDDS)
python data/acquisition/fetch.py ecmwf-ifs ecmwf-aifs ecmwf-ens    # ECMWF's open forecasts: GRIB2, by byte ranges
python data/products/ecmwf_fields.py --source ecmwf-ifs           # decoded with ecCodes
python data/products/imagery.py --source gibs-daily             # yesterday's Earth from space
python data/products/body_maps.py                                # maps of the planets and the sky
python data/acquisition/fetch.py koppen-geiger terraclimate-normals   # climate classes and normals
python data/products/class_raster.py --source koppen-geiger
python data/products/field_grid.py --source terraclimate-normals
python data/acquisition/fetch.py gdacs                           # disasters of the last month, and cyclone tracks
python data/products/disaster_catalog.py
python data/products/brain_anatomy.py                            # the brain's surfaces and labels, from the fetched atlases
python data/acquisition/fetch.py metar ndbc --refresh            # the latest weather reports of aerodromes and buoys
python data/products/observation_set.py                          # as observations: a rolling window of 48 hours
python data/acquisition/fetch.py ibtracs --refresh               # best tracks of the storms of the last week
python data/acquisition/fetch.py ibtracs --profile last3years    # ... and of the last three years
python data/products/ibtracs_tracks.py
python data/acquisition/fetch.py ncep-r1-climatology            # the climatology of 500 hPa height, for the scores
python data/products/archive.py --keep scored                   # keep the current run of every forecast
python data/products/verification.py                             # score the runs kept
python data/acquisition/fetch.py pangu-weather gfs-analysis-0p25 # an AI model's weights, and an analysis to start it
.venv/Scripts/python data/products/ai_forecast.py --source gfs-analysis-0p25 --hours 168
python data/acquisition/fetch.py pb2002 ngl-midas gcmt crust1          # the solid Earth
python data/products/plate_model.py
python data/products/light_curves.py 11904151                    # a star's brightness over four years, by its number in Kepler's catalogue
python data/products/station_velocities.py
python data/products/mechanism_catalog.py
python data/products/crust_model.py
python data/products/history_check.py domains/history/canons/europe-1785-1828.jsonl   # a canon's beings against Wikidata
python data/acquisition/fetch.py melbourne-pedestrian-archive melbourne-pedestrian-counts melbourne-clue-establishments     open-meteo-hourly nager-holidays osm-streets osm-city                                # streets: counts, weather, holidays, uses, OpenStreetMap
python data/acquisition/fetch.py valdrada-nyc nyc-brooklyn-bridge-pedestrians                                                 # New York: Valdrada's tiles, the Brooklyn Bridge's counts
python data/acquisition/fetch.py open-meteo-hourly --profile new-york; python data/acquisition/fetch.py nager-holidays --profile united-states
python data/products/street_records.py                           # the street records and the city model (--only sensors|counts|weather|holidays|terrain|holdings|city|new-york)
python data/acquisition/fetch.py melbourne-clue-buildings melbourne-clue-establishments melbourne-development-activity victorian-heritage-register melbourne-event-permits
python data/products/city_events.py                              # a district's record for Event Spacetime (fetches the heritage places' records it lacks; --offline refuses)
python data/products/city_events_new_york.py                     # New York's Financial District for Event Spacetime (fetches from NYC Open Data what the cache lacks; --offline refuses)
python data/acquisition/fetch.py melbourne-clue-dwellings melbourne-clue-blocks homes-victoria-rents abs-census-2021-sa1-vic abs-asgs-2021-sa1
python data/products/housing_records.py                          # households and dwellings of the centre, for urban science's housing (ADR 0075)
python data/acquisition/fetch.py melbourne-clue-floor-space melbourne-building-permits vicmap-planning-zones
python data/products/occupancy_record.py                         # the uses of the Hoddle Grid's buildings, for urban science's occupancy (ADR 0075)
```

The cache, `data/cache/`, is not under version control.

### 3.1 Requests on Demand

Some data cannot be fetched ahead of time, such as the ocean beneath a place a user has just chosen: one column out of millions. A manifest offers itself for such requests with an `on_demand` block (the parameters a request may set, a product builder, a typical duration). `on_demand.py` runs requests as jobs, checks their parameters against the manifest, shares identical requests, runs two at a time, and caches retrievals and products as any others ([ADR 0023](../development/decisions/0023-ocean-column-and-data-on-demand.md)). A local server exposes them to its pages; the Earth Atlas's does at `/request`:

```
http://127.0.0.1:8790/request?dataset=hycom-column&lat=32&lon=135     starts the request, or finds it
http://127.0.0.1:8790/request/<job id>                                its state; when done, the product's path
```

The same column from the command line:

```
python data/acquisition/fetch.py hycom-column --set lat=32 --set lon=135
python data/products/ocean_column.py --profile custom-<hash>
```

### 3.2 Recipes

An application's data are a list of fetches and builds in a fixed order. The list is kept beside the application as `recipe.json` (for example [applications/earth-atlas/recipe.json](../applications/earth-atlas/recipe.json)), and `recipe.py` runs it: the steps not yet done, or chosen steps again, one at a time, since the product builders all rewrite `products/index.json`. The application's server reports the same list to its page at `/setup` and runs it on request, so that a page can fetch what it lacks.

```
python data/acquisition/recipe.py applications/earth-atlas/recipe.json            # the steps not yet done
python data/acquisition/recipe.py applications/earth-atlas/recipe.json --status   # which steps are done
python data/acquisition/recipe.py applications/earth-atlas/recipe.json gfs oisst  # chosen steps, again
```

### 3.3 Our Own Sensors

The user's own sensors (a home weather station, a tide pole, a logger) keep their readings in `data/cache/observations/`, one directory per source, through [observation/sensors](../observation/sensors/). Readings arrive by the API ([api/](../api/)), from files (`ingest.py`, which can follow a growing file), or from a simulated sensor (`simulate.py`). They are checked and converted to SI units on arrival. Each source becomes an observations product named `sensor-<source>`, which carries its stations' positions.

### 3.4 Schedules

A recipe says what an application needs; a schedule says when to fetch it again. `schedule.json`, beside the application, lists jobs: a name, a period (`every`: "1h", "6h", "1d"), an offset in minutes, a timeout, and commands run in order with the scheduler's interpreter, from the repository root. A job falls due at every multiple of its period from 00:00 UTC, plus its offset. Jobs never run together, since the builders share `products/index.json`: a lock file held through the operating system keeps them apart, and a job due while another runs waits; the application's server takes the same lock before it runs its recipe for the page. A failing command is logged and the job goes on. The state (last start, end, status, failed commands) is kept in `data/cache/schedule-state.json`. The Earth Atlas fetches observations hourly and forecasts at 05, 11, 17 and 23 UTC; it keeps each run in the archive and scores the runs kept.

```
python data/acquisition/schedule.py applications/earth-atlas/schedule.json              # run, waiting for each job's time
python data/acquisition/schedule.py applications/earth-atlas/schedule.json --list       # jobs, last runs, next times
python data/acquisition/schedule.py applications/earth-atlas/schedule.json --once forecasts
```

## 4. Products

Products are written to `data/cache/products/` and listed by kind in `index.json`, which applications read.

| Kind | Builder | Content | Format |
|---|---|---|---|
| `stars` | `star_catalog.py` | Stars from HYG or Gaia: position, magnitude, colour, distance | `.bin` (float32 records) and `.json` |
| `galaxies` | `galaxy_catalog.py` | Galaxies of the Local Volume (UNGC) and 2MRS groups, in supergalactic coordinates | `.json`, or `.bin` and `.json` |
| `geography` | `geography.py` | The base map: countries (with several systems of codes and names in 26 languages), land, lakes, glaciers, ice shelves, sea names, coastlines, boundaries, rivers, places. No thematic values. | `.bin` (float32 longitude–latitude pairs) and `.json` (features referring to runs of pairs) |
| `fields` | `field_grid.py`, `ai_forecast.py`, `ecmwf_fields.py`, `population_grid.py` | Variables on a regular longitude–latitude grid, over time: forecasts, analyses, relief, climate normals, our own AI forecasts, or our own netCDF files. A forecast that has been verified records its errors (`verification`). Rows run north to south; global grids start at 180° W; values in their source units. A climatology's times are the months of its period's middle year, and it records the period. | `.bin` (int16, a linear scale per variable) and `.json` (grid, times, CF metadata, statistics) |
| `classes` | `class_raster.py` | A category per cell of a regular grid, such as climate classes, by period and scenario; the legend (code, name, the authors' colour) and the share of land in each class | `.bin` (uint8, 0 for no value) and `.json` |
| `indicators` | `country_indicators.py` | A value per economy and year, keyed by World Bank codes with ISO alpha-2; aggregates kept apart | `.json` |
| `events` | `event_catalog.py`, `disaster_catalog.py`, `mechanism_catalog.py` | Events at a place and an instant. Earthquakes (`earthquake`): time, longitude, latitude, depth, magnitude. Disasters (`disaster`): start and last update, a point, the kind (tropical cyclone, earthquake, flood, volcano, drought, wildfire), GDACS's alert level, severity, countries. Mechanisms (`mechanism`): the centroid, Mw, the six moment-tensor elements over M0, and the catalogue's nodal planes. | `.json` |
| `plates` | `plate_model.py` | Tectonic plates: their outlines (rings of points) and the steps of their boundaries, each with its class, its left and right plate, the polarity of subduction and the source's own relative motion. Geometry only: the rotations are a model, kept with the code. | `.bin` (float32 longitude–latitude pairs) and `.json` |
| `stations` | `station_velocities.py` | GPS stations: place, height, east, north and up velocity with uncertainties (mm/yr), first and last epoch, in a stated frame | `.json` |
| `regions` | `regions.py` | Places named by a raster of ids on a grid of 0.1°: the countries (Natural Earth 1:50m; ISO 3166-1 alpha-3 with Natural Earth's fall-backs) and the first-order divisions (Natural Earth 1:10m; ISO 3166-2 where held by one division, else adm1_code); a cell belongs to the region containing its centre; each region's code, name, country, cells and area; outlines simplified for drawing (Ramer–Douglas–Peucker, 0.02°) | `.bin` (uint16, 0 for none), `.json`, and `-outlines.json` (polylines) |
| `verification` | `verification.py`, from the runs kept by `archive.py`; cyclones found by `track_cyclones.mjs` | Scores of forecasts by model and lead (hours from the run's start). 500 hPa height: RMSE and centred anomaly correlation over 20–80° N and S against analyses (the GFS's first), with persistence. Station quantities: RMSE and bias against observations products (2 m temperature and sea-level pressure from METAR, wave height and sea-level pressure from NDBC). Tropical cyclones: track and central-pressure errors against IBTrACS, extended by GDACS. Each score names its truth, definition, count of cases, runs and window. | `.json` |
| `observations` | `observation_set.py`, `observation/sensors/store.py` | Observations at places: one row per station and time (identifier, name, longitude, latitude, elevation, ISO 8601 time in UTC), with one column per variable in SI units, named by CF standard names and null where missing. Weather at aerodromes (`metar`, 24 hours) and buoys and coastal stations (`ndbc`, 48 hours) are kept as a rolling window, merged at each rebuild, once per station and time. Our own sensors appear as `sensor-<source>`. Values beyond the extremes ever observed are set to null as gross errors, and counted. | `.json` |
| `series` | `station_series.py` | One station's daily positions, east, north and up (mm from the first day) with their sigmas. Made on demand, in `products/series/`, not listed in the index. | `.json` |
| `crust` | `crust_model.py` | The layers of the crust on a grid: each layer's top, P and S speeds and density, as scaled 16-bit integers; with a field product of the Moho's depth and the crust's and sediments' thicknesses | `.bin` (int16) and `.json` |
| `columns` | `ocean_column.py` | The ocean beneath a place: currents and temperature by depth and time, at a model's grid point, with its latest run and deepest level. Made on demand, kept in `products/columns/`, not listed in the index. | `.json` |
| `light-curves` | `light_curves.py` | The brightness of a star over time, from Kepler's long cadence (MAST): time, flux with the instrument's common trends removed, its error and quality bits, by quarter, with the star's catalogued values; about 1 MB a star, the FITS files' checksums verified and their digests kept. Made star by star by number, kept in `products/light-curves/` with an index of its own, not listed in the index ([ADR 0249](../development/decisions/0249-planets-crossing-their-stars.md)). | `.lc` |
| `history` | `history_check.py` | A canon of the history domain checked against Wikidata (CC0): each being's identity and years (agrees, disagrees, identified; or a QID proposed by a search for a person to confirm, or unmatched), and each recorded death's day, compared as Julian day numbers in their own calendars. A report: the record is corrected by a person, never by the check. Made on request, kept in `products/history/<canon>.check.json`, not listed in the index. | `.json` |
| `tracks` | `disaster_catalog.py`, `ibtracs_tracks.py` | Moving things, as positions over time. Tropical cyclones (`cyclone`) from GDACS: positions every 6 or 12 hours, each marked observed or forecast by the responsible warning centre. Best tracks from IBTrACS (`ibtracs-active`, `ibtracs-last3years`): the agencies' own fixes, with central pressure (hPa), maximum sustained wind (m s-1) and the agency each comes from, since the agencies average the wind over different periods. | `.json` |
| `imagery` | `imagery.py`, `body_maps.py` | Equirectangular images with a role. Shaded relief of the land (`relief-shading`), with its grey levels of water and flat land, for detail at close range. The Earth (`day`, `night-lights`): true colour of a day (gaps filled from the day before), the Blue Marble, the Black Marble, with the provider's service for detail. Other bodies (`body`), Saturn's rings (`rings`, a radial strip) and the whole sky in galactic coordinates (`sky`, its orientation checked against bright stars). | `.jpg` or `.png`, and `.json` |
| `anatomy` | `brain_anatomy.py` | The human brain in the MNI 152 ICBM 2009c space: surfaces of the cortex (its vertices labelled by gyrus), the white matter and the cerebellum, and meshes of the nuclei, ventricles and fibre bundles, shaded by baked obscurance and sulcal depth, in three packs; the joined labels of all sources on the template's grid, with each structure's measures and contacts (ADR 0032). Read by the Brain Atlas. | `.json`, `.bin.gz` packs (int16 positions, int8 normals, uint16 or uint32 indices) and `.nii.gz` |
| `trade` | `trade_flows.py` | Exports of goods between economies by year (OECD BIMTS, balanced and adjusted for re-exports, millions of US dollars), each economy with Natural Earth's label point as its place, keyed by ISO alpha-3; flows to aggregates left out and listed | `.json` |
| `currencies` | `currency_record.py` | Currencies month by month: the ECB's average rate against the euro and the BIS's policy rate at the end of the month (the euro's, the ECB's deposit facility rate), null where missing; the record of the economics domain's spacetime of currencies | `.json` |
| `places` | `place_names.py` | Place names for searching a globe: the Earth's populated places and countries at their label points (Natural Earth 1:50m), and the Moon's features the IAU has adopted, with their type, diameter and gazetteer link (USGS Astrogeology), in the frames of each body | `.json` (`places/earth.json`, `places/moon.json`) |
| `geoid` | `geoid_grid.py` | The EGM96 geoid at 15′, taken out of GeographicLib's archive, for heights above mean sea level (the terrain tiles and geodesy's C++). Not listed in the index. | `.pgm` and `.json` |
| `streets` | `street_records.py` | Streets for the Urban Science Workbench: Melbourne's pedestrian sensors (`street-sensors`) and each sensor's hourly counts over every UTC hour, null where unrecorded, with Melbourne's offsets from UTC (`street-counts/<id>.json`, not listed one by one); hourly weather at the CBD (`street-weather-melbourne`); Victoria's public holidays (`street-holidays-victoria`); the CLUE establishments within 200 m of each sensor, by census year, with a use (`street-terrain-melbourne`); the holdings of six streets, five in Melbourne and a residential street in Tokyo, projected onto each street's axis, with their uses and opening hours as weekly intervals (`street-holdings`); a city model of its areas, an index (`city-model`) and a file an area (`city-model-<id>.json`): Melbourne's centre from OpenStreetMap, and Lower Manhattan, its buildings at their surveyed heights, its trees and its water from Valdrada's compiled city (`valdrada_city.py`) and its roads and open spaces from OpenStreetMap, in local east-north metres; and New York's records: the Brooklyn Bridge's counter (`street-sensors-new-york`), New York's weather and holidays, with an index of each area's records (`street-areas`) | `.json` |
| `city-events` | `city_events.py` | A district's record for the workbench's Event Spacetime (ADR 0067): Melbourne's middle of the Hoddle Grid (Landscape Dynamics' district and 60 m about it), 2002–2024, in the city model's local metres. CLUE's base properties, each joined to the city model's building whose footprint holds its point (else the nearest within 15 m); CLUE's building rows at every census; the establishments with their ANZSIC 2006 classes (divisions by the ABS's ranges); and dated events, recorded only: births and refurbishments from CLUE, the Development Activity Monitor's completions, registrations on the Victorian Heritage Register and their last amendment, event permits on the district's streets. Each event typed (birth, alteration, institution, regime), labelled by an interval at its own resolution, matched by identifier (a property, a building, a rule, streets or a point), with its source; a report of counts, joins, drops and unmatched street names (`city-events-melbourne`). Building permits are to follow, once their addresses are geocoded to property boundaries. | `.json` (tables as columns and rows) |
| `city-events` | `city_events_new_york.py` | New York's Financial District for the workbench's Event Spacetime (ADR 0171): the old streets about Wall Street, Stone Street and Hanover Square, 2008–2024, in the form of Melbourne's record, its buildings Valdrada's joined by position. Dated events, recorded only: births from the building footprints' construction years; completions and major alterations from each job's first certificate of occupancy (DOB's and DOB NOW's); landmark designations; the permitted events of Manhattan's community district 1, each block of their location kept when its street and both cross streets are the district's, full closures marked; film permits by the blocks of parking they hold. A report of counts, joins and drops (`city-events-new-york`). | `.json` (tables as columns and rows) |
| `markets` | `market_places.py` | The places of a market in a city, for the markets domain (ADR 0092; made for Agora, which Market Studio replaced), in the city model's frame: Melbourne's centre in the latest CLUE census year, each block with its ring, area, centroid, dwellings and floor space of offices and shops, and every establishment with its trading name, ANZSIC class and place; the classes by their number. The census counts dwellings and floor space, not people, and gives no size of an establishment. A city is a case. | `market-melbourne.json` |
| `urban-forests` | `urban_forest.py` | Urban forests as tables, for the ecology domain and the Urban Studio (ADR 0101): every tree in one form whatever the city recorded (its taxon at three ranks, diameter, planting year and age, the remaining life an arborist stated, area, setting, status), New York's families completed from the GBIF backbone by genus; and, where a measured canopy is held, its cover block by block with the census's dwellings and on a grid of 25 m. Melbourne's placeholder year 1900 is read as unknown, its life classes as intervals; New York's inches as cm. A city is a case. | `urban-forest/melbourne-trees.csv`, `melbourne-areas.csv`, `melbourne-canopy.csv`, `nyc-trees.csv` |
| `time-and-care` | `time_and_care.py` | Time, health, care and work in Europe as tables, for the sociology and social-provision domains and the Urban Studio (ADR 0104, ADR 0105), from seven Eurostat datasets (CC BY 4.0): each country's day in eight parts by sex and age from the harmonised time-use surveys (HETUS's codes gathered by a declared classification, minutes not assigned left out and the day closed by the tools), healthy life years, limitation in usual activities by ten-year bands (EU-SILC), life tables, population and its projection (EUROPOP2023) by single age, and labour market transitions by quarter. | `time-and-care/time-use.csv`, `days.csv`, `healthy-life.csv`, `limitation.csv`, `life-tables.csv`, `population.csv`, `projections.csv`, `labour-flows.csv` |
| `social-studies` | `social_studies.py` | A catalogue of social-science studies, harvested by OAI-PMH from the CESSDA Data Catalogue in DDI-Codebook 2.5 and read into the infrastructure's codebook (ADR 0116): each study's citation, collection dates, countries, universe, sampling, mode, access, keywords and topics, with its OAI identifier, datestamp and the archive it came from; a summary by archive, country, decade and topic. Kept in the cache only: the catalogue states no licence for its descriptions | `catalogue.jsonl`, `summary.json`, the pages as received |
| `transit` | `transit_service.py` | Public transport's stops and their departures for a place on a declared weekday, by mode, from a GTFS Schedule feed read by `formats/gtfs.py`; the first case Melbourne, from the Department of Transport and Planning's GTFS Schedule (CC BY 4.0), its trains, trams and buses read from the archive by range requests. Kept in the cache only (ADR 0151) | `transit/<place>.json` |
| `visitors` | `visitor_stock.py` | Visitors' nights by month and residence of the guest in registered establishments (tour_occ_nin2m) and platform rentals (tour_ce_omn12), annual arrivals, population and area, for a declared case of NUTS codes and a year, from Eurostat (reused with the source acknowledged); `european-cities`: six city-regions, Venice's platform rentals given for Veneto with both regions' registered nights (ADR 0156); nights by class of establishment (tour_occ_nin2, ADR 0162) |
| `platform-rentals` | `platform_rentals.py` | A city's short-term rental listings from Inside Airbnb's quarterly snapshot (CC BY 4.0): area, room type, reviews in the last twelve months, minimum nights, price in the local currency, host and the host's listings, availability, place (ADR 0163) |
| `input-output` | `input_output.py` | A country's symmetric input–output table at basic prices, product by product (naio_10_cp1750, Eurostat, reused with the source acknowledged): domestic flows among 65 products, domestic final use, value added, taxes on products, imported inputs and households' domestic shares, in millions of euro (ADR 0157) |
| `regional-structure` | `regional_structure.py` | Regions' employment by NACE division at two dates (sbs_r_nuts06_r2, persons employed in local units, NUTS 2, Eurostat, reused with the source acknowledged), each region with its country and each division with its section; withheld cells empty and counted ([ADR 0166](../development/decisions/0166-the-structure-of-regional-economies.md)) |
| `regional-employment` | `regional_employment.py` | A region's employment against its country's in ten groups that partition activities (nama_10r_3empers, Eurostat, reused with the source acknowledged), each of the 65 input–output products taking its group's share, for location quotients (ADR 0159) |
| `damage-functions` | `damage_functions.py` | The JRC's global flood depth–damage functions (Huizinga, de Moel and Szewczyk 2017, EUR 28552 EN): the share of an asset damaged at depths of 0 to 6 m for residential, commercial and industrial buildings, transport, roads and agriculture, a curve for each continent where the literature allowed one and a global curve where it did not, each with its standard deviation, a region without a curve left out and never filled; and maximum damage values by country (euros of 2010 a m²). Read from the workbook by the standard library, with its digest; reuse with the source acknowledged (Commission Decision 2011/833/EU). Kept in the cache only (ADR 0149) | `damage-functions.json` |
| `legal-texts` | `legal_texts.py` | The official texts of law that legal schemes cite (ADR 0121), named in a manifest (`legal_texts.json`) by CELEX number and fetched from the Publications Office of the European Union: Regulation (EU) 2016/679, Implementing Decisions (EU) 2021/914 and 2023/1795 as provisions, and five judgments of the Court of Justice and the General Court as numbered paragraphs, each record with its source, the date it was fetched, the digest of what was received and the terms of its reuse. Kept in the cache only | `legal-texts/<id>.json`, `index.json`, the texts as received |
| `multilateral` | `multilateral_cases.py` | Open cases of multilateral practice as the diplomacy domain's records (ADR 0132): the Migration Multi-Partner Trust Fund from its publisher's IATI activities (ODC-PDDL; fetched from d-portal), as an undertaking (contributors, administrative agent, UN organisations, joint programmes and countries, tied by four declared types, with the publisher's file as a design of observation) and a partnership (contributions, each programme a commitment with no indicator, as the publication holds none); and the UN General Assembly's votes for the sessions asked, from the Library's file a person has downloaded (never fetched: the Library's terms), members named by the naming policy. Kept in the cache only | `multilateral/migration-fund/{undertaking,partnership,about}.json`, `multilateral/general-assembly/votes-<sessions>.json`, the IATI activities under `data/cache/iati/` |
| `allocation` | `allocation_cases.py` | Cases of allocation under scarcity (ADR 0136): a participatory budget from Pabulib (its projects, costs and places, the city's selection, every voter's approvals with their neighbourhood; no licence stated, so kept in the cache and only derived results published); England's 296 local authority districts from the IoD 2025's File 7 (OGL v3.0: population, the IMD score, people income- and employment-deprived, each LSOA's people and decile for targeting); the City of Melbourne's SA2 areas from the needs product (CC BY 4.0) | `allocation/{pabulib-<instance>,england-iod2025,melbourne-areas}.json`, the raw files under `allocation/raw/` |
| `or-library` | `or_library.py` | The OR-Library's benchmark files (J. E. Beasley; [ADR 0141](../development/decisions/0141-evolutionary-allocation-on-real-problems-and-records.md)): the multidimensional knapsacks `mknap1` and Chu and Beasley's `mknapcb1`–`9` with the best values of `mkcbres.txt`, and the generalised assignment problems `gap1`–`gap12` with the optima of `gapinfo`, read by `formats/orlib.py` into JSON. No licence is stated: kept in the cache only, never committed | `or-library/{mknap1,mknapcb<k>,gap<k>}.json`, the files under `data/cache/or-library/` with `retrieval.json` |
| `economy-habits` | `economy_habits.py` | The records an economy's habits are calibrated to (ADR 0141): from Eurostat's symmetric input–output table (naio_10_cp1750; the EU27 by default, or a country it covers) households' domestic share of their consumption, and compensation of employees, domestic and imported intermediate use over output; the velocity of households' money, households' final consumption (nama_10_gdp, the euro area) over the ECB's M1 averaged over the year's months, per year and per month. The accounts are the EU27's and the money the euro area's, since no table is published for the euro area; the record says so. Eurostat reused with the source acknowledged, the ECB cited as the source | `economy-habits/<geo>-<year>.json`, the responses under `data/cache/economy-habits/raw/` |
| `local-government-finance` | `local_government_finance.py` | The local government sector (S1313) of European countries from Eurostat ([ADR 0145](../development/decisions/0145-the-finances-of-local-governments.md)): revenue, expenditure, net lending and interest (gov_10a_main), debt at the end of each year (the fourth quarter of gov_10q_ggdebt, since the annual table holds only recent years for many countries) and GDP (nama_10_gdp); derived the debt's share of GDP, the effective interest rate, nominal growth, the primary balance and the stock-flow adjustment the identity of debt dynamics leaves; aggregates marked. Eurostat reused with the source acknowledged | `local-government-finance/eurostat-s1313.json`, the responses under `data/cache/local-government-finance/raw/` |
| `needs` | `needs_tables.py` | Tables of units for the analysis of needs (ADR 0125), written as `noetarium.needs-data/1`, one case at a time. `melbourne-assistance`: the City of Melbourne's people at the 2021 Census by SA1, sex and age band (the ABS GCP DataPack, CC BY 4.0): need for assistance with self-care, mobility or communication (G18), personal income under $500 a week (G17A–C; and under $400, $650 and $800 for interpretation, ADR 0126), unpaid care given (G25), each area's share of people outside private dwellings (G01), with each area's tenure, social housing, flats, household income and moves (G37, G36, G02, G44) as attributes, the SA1s and their points from `housing-melbourne` (CLUE blocks), and CLUE's blocks by their floor space of care as suppliers at a declared one person per 40 m²; a declared causal graph and illustrative rules; points of interpretation (the income line, the reference), an alternative causal graph and two rivals (people in non-private dwellings, an area of renters), all the analyst's. Beside it, a table of its areas in latitude and longitude. Kept in the cache only | `needs/<case>.json`, `needs/<case>-areas.csv`; `needs/index.json` |
| `population-history` | `population_history.py` | A place's people over half a century, for the Urban Studio's plug-in *Population dynamics* (ADR 0124): GHS-POP R2023A (Schiavina et al. 2023, the European Commission's JRC, CC BY 4.0) at every fifth year from 1975 to 2030, 2025 and 2030 its projections. Its 1 km tiles in World Mollweide are fetched for each epoch (a few MB each, kept as received in `data/cache/ghsl-population-tiles/`) and carried onto a square grid of 1 km in the place's UTM zone, with no person lost: each source cell is cut into 8 × 8 parts, each carrying its share to the cell where its centre falls; a cell is land where most of it came from land, and the people resampled into the sea are counted apart. Mollweide's sphere is WGS 84's semi-major axis, held by lining a tile up with GHS-POP's WGS 84 grid. Cases: Melbourne (80 km square) and Lagos (70 km); any place by `--at LAT,LON --half KM --name NAME`. Kept in the cache only | `population-history/<case>/field.json` (`noetarium.population-field/1`), `cells.csv`, `totals.csv`; `population-history/index.json` |
| `urban-evidence` | `urban_evidence.py` | Archives of evidence in space and time, for the Urban Studio's plug-in *Evidence in space and time* (ADR 0123), one case at a time. `nyc-rodents`: New York City's rodent inspections (the Department of Health and Mental Hygiene, p937-wjvj) and 311's rodent complaints (erm2-nwe9) in a box over the East Village and the Lower East Side, January to September 2024, fetched from NYC Open Data by SoQL; the files as received, each a holding with its SHA-256 and its chain of custody; April to June's initial inspections and complaints as items at their places and times, a household's repeated complaints sharing an origin; 399 claims on a grid of 80 m; the resident's channel counted lot by lot from January to March (`calibration.csv`); July to September's findings kept apart (`outcome.csv`); and the place's ways and footprints from Overture Maps by `world_city.within` (ODbL). The inspector's channel, the acts' worths and the budget are the example's, and the archive says so. Kept in the cache only | `urban-evidence/<case>/archive.json`, `calibration.csv`, `outcome.csv`, `basemap.json`, the files as received; `urban-evidence/index.json` |
| `languages-of-place` | `languages_of_place.py` | The languages of a place, for the linguistics domain and Glossotheca (ADR 0215): the City of Melbourne's SA1s with the persons using each language at home at the 2021 Census (the ABS GCP DataPack's G13, CC BY 4.0) and their generalised boundaries (ASGS 2021), each language's share of those who stated one, the series by SA2 at 2011, 2016 and 2021 (the Time Series Profile's T10, CC BY 4.0), and the City's public artworks, fountains and monuments and outdoor artworks with their artists, dates, descriptions and inscriptions (CC BY 4.0). The census counts the language a person uses at home other than English, one per person, not the languages a person knows; the 2021 Census was taken in a lockdown, with many international students abroad. Fetch `abs-census-2021-sa1-vic-languages`, `abs-census-tsp-sa2-vic-languages`, `abs-asgs-2021-sa1` and `melbourne-public-art` first | `.json` |
| `materials-and-flows` | `materials_and_flows.py` | Materials and flows as tables, for the industrial-ecology domain and the Urban Studio (ADR 0106): RASMI's material intensities as a scheme of the domain's buildings module (the 5th, 50th and 95th percentiles by region, function and structure, CC BY 4.0); Melbourne's Hoddle Grid buildings in CLUE's latest census, each joined to the city model's OpenStreetMap footprint for its floor area (footprint × storeys), with its use mapped to RASMI's functions by a declared table; the EU27's domestic input–output table of 2022 (64 industries) and its air emissions accounts by the same industries, with households' own (Eurostat). An Excel workbook is read by the standard library. | `materials-and-flows/rasmi-scheme.json`, `rasmi-intensities.csv`, `melbourne-buildings.csv`, `eu27-io-2022.csv`, `eu27-air-2022.csv` |
| `housing` | `housing_records.py` | The centre's dwellings by building, type and CLUE small area since 2002, Homes Victoria's rents of new lettings by suburb group, the 2021 Census's households by tenure, income and rent at SA1, and the Development Activity Monitor's additions, for urban science's housing (ADR 0075) | `.json` |
| `occupancy` | `occupancy_record.py` | The Hoddle Grid's buildings and their uses at every CLUE census since 2002, with blocks' vacant floor space, geocoded changes of use from building permits and planning zones, for urban science's occupancy (ADR 0075) | `.json` |
| `land-mask` | `land_mask.py` | Land and sea: Natural Earth's land at 1:50m rasterised at 20 pixels per degree and eroded by a pixel, the Caspian kept as land, for telling the sea from land below sea level. Not listed in the index. | `.png` and `.json` |

### 4.1 The Names of Places

Every product that names places follows one policy, kept as data in `products/naming.json` and read by `products/naming.py` ([ADR 0069](../development/decisions/0069-names-of-places-and-a-2d-gis.md)):

- **Names.** Places take Natural Earth's long names, except where a name is in dispute or out of date. Those take the UN's M49 short name, or else the usage of the WTO, the OECD, the World Bank and the IMF (Chinese Taipei; Hong Kong, China; West Bank and Gaza; Kosovo (UNSCR 1244); Türkiye). Former names resolve as aliases.
- **What a map does not draw.** It draws no name for a territory whose status is in dispute, nor for a sea whose name is in dispute.
- **Areas in dispute.** Natural Earth's areas in dispute or breakaway (`ne_50m_admin_0_breakaway_disputed_areas`) are drawn in no claimant's colour and unnamed. A place in one has no country, and no place there, or in a territory not labelled, is listed as a national capital.

The trade flows, the geography, the gazetteer and the regions apply it. Rebuild them after changing it. `tests/check_naming.py` checks it.

## 5. Datasets

### 5.1 Registered

| Dataset | Kind | Provider | Use |
|---|---|---|---|
| `jpl-de440s` | files | NASA JPL / NAIF | Positions of the Sun, Moon and planets, 1849–2150 |
| `hyg-v41` | files | Hipparcos, Yale, Gliese (compiled by D. Nash) | Stars to about magnitude 7.5 |
| `d3-celestial-constellations` | files | O. Frohn | Constellation figures and names |
| `gaia-dr3` | tap | ESA Gaia (DPAC); distances from Bailer-Jones et al. 2021 | Stars with parallaxes, brightest first |
| `ungc` | tap | Karachentsev et al. 2013, via CDS VizieR | Galaxies of the Local Volume, with tidal indices |
| `tully-2mass-groups` | tap | Tully 2015 and Huchra et al. 2012, via CDS VizieR | Galaxy groups of the 2MASS Redshift Survey |
| `natural-earth-50m` | files | Natural Earth, v5.1.2 | The base map of the Earth |
| `natural-earth-10m-admin1` | files | Natural Earth, v5.1.2 | States, provinces and other first-order divisions, as regions |
| `ghsl-population` | files (a member of a remote archive) | European Commission JRC, GHS-POP R2023A (Schiavina et al. 2023), CC BY 4.0 | The residential population of 2025 on a 30″ grid, summed to 0.25° |
| `etopo-2022` | griddap | NOAA NCEI, via CoastWatch ERDDAP | Relief of land and sea floor, 15″ source grid |
| `gfs` | griddap | NOAA NCEP, via PacIOOS ERDDAP | Weather: analyses and forecasts of wind, temperature, pressure, precipitation, humidity, radiation |
| `oisst` | griddap | NOAA NCEI (OISST v2.1), via CoastWatch ERDDAP | Daily sea-surface temperature, anomaly and sea ice |
| `ww3` | griddap | NOAA NCEP (WaveWatch III), via PacIOOS ERDDAP | Ocean waves: height, period, direction |
| `worldbank-indicators` | http | The World Bank | Indicators by country and year: population, economy, health, energy, emissions |
| `usgs-earthquakes` | http | USGS ComCat | Earthquakes by time, place, depth and magnitude |
| `gfs-levels` | ncss | NOAA NCEP, via Unidata THREDDS | GFS aloft (850, 500, 250 hPa) and over the column (cloud, water vapour, CAPE) |
| `aigfs` | ncss | NOAA NCEP and EPIC, via Unidata THREDDS | NOAA's AI global forecast model, near the surface and aloft |
| `aigefs` | ncss | NOAA NCEP and EPIC, via Unidata THREDDS | NOAA's AI ensemble: mean and spread |
| `ecmwf-ifs` | ecmwf | ECMWF open data (CC BY 4.0) | The IFS medium-range forecast at 0.25°, near the surface and aloft, five days ahead |
| `ecmwf-aifs` | ecmwf | ECMWF open data (CC BY 4.0); Lang et al. 2024 | ECMWF's AI model AIFS Single: the same fields, open for commercial use as well |
| `ecmwf-ens` | ecmwf | ECMWF open data (CC BY 4.0) | The IFS ensemble's probabilities: 24 h precipitation of 10, 20, 50 mm; gusts of 10, 15, 25 m/s; 850 hPa temperature beyond one standard deviation from normal |
| `gibs-daily` | http | NASA GIBS | Yesterday's Earth from VIIRS, true colour |
| `gibs-static` | http | NASA GIBS | The Blue Marble by day, the Black Marble by night |
| `gibs-relief` | http | NASA GIBS, from ASTER GDEM (METI and NASA) | Shaded relief of the land from 30 m elevations: a global preview, and detail at close range |
| `solar-system-maps` | files | Solar System Scope (INOVE), from NASA, JPL and ESA data, via Wikimedia Commons | Maps of the Sun, the Moon, the planets, Saturn's rings and the Milky Way |
| `koppen-geiger` | files (members of a remote archive) | Beck et al. 2023, via figshare | Köppen–Geiger climate classes at 0.1°, 1901–2099, past and under four scenarios |
| `terraclimate-normals` | opendap | Abatzoglou et al. 2018 (TerraClimate), via the Northwest Knowledge Network | Monthly normals of 1991–2020: daily maximum and minimum temperature, precipitation |
| `gfs-analysis-0p25` | http | NOAA NCEP, via the NOMADS GRIB filter | The GFS analysis at 0.25° and 13 levels, to start an AI model |
| `pangu-weather` | files | Bi et al. 2023 (Huawei Cloud), via ECMWF | The AI model Pangu-Weather, 24 h and 6 h, as ONNX (CC BY-NC-SA 4.0: never committed, never used commercially) |
| `gdacs` | http (following links) | GDACS (UN and EC JRC) | Disasters of the last month with alert levels; tracks and official forecast tracks of tropical cyclones |
| `hycom-column` | opendap (a column), on demand | US Navy, ESPC-D-V02 (HYCOM), via HYCOM.org | The ocean beneath a place: currents and temperature at 40 levels to 5000 m, two days back and four ahead |
| `pb2002` | files | Bird 2003, via fraxen/tectonicplates (ODC-By) | The outlines of 52 tectonic plates and the 5,819 steps of their boundaries |
| `ngl-midas` | http | Nevada Geodetic Laboratory | GPS velocities of about 22,000 stations (MIDAS), in IGS20 or a plate's frame |
| `ngl-station` | http, on demand | Nevada Geodetic Laboratory | One GPS station's daily positions |
| `gcmt` | http | Global CMT Project (LDEO) | The moment tensors of about 70,000 earthquakes since 1976 |
| `ncep-r1-climatology` | opendap | NOAA PSL, from the NCEP/NCAR Reanalysis 1 (Kalnay et al. 1996) | Long-term monthly means of geopotential height, 1991–2020, 2.5°: the climatology of the anomaly correlation |
| `metar` | http | NOAA Aviation Weather Center | The latest METAR or SPECI of about 5,000 aerodromes worldwide, with station names |
| `ndbc` | http | NOAA National Data Buoy Center | The latest observations of about 850 buoys, coastal stations and platforms |
| `ibtracs` | http | NOAA NCEI, IBTrACS v04r01 (Knapp et al. 2010) | Best tracks of tropical cyclones: the storms of the last week, and the last three years |
| `crust1` | files | Laske et al. 2013 (IGPP, UC San Diego) | CRUST1.0: the crust's layers, speeds and densities on 1° cells |
| `templateflow-mni152` | files | TemplateFlow (McConnell Brain Imaging Centre) | The MNI 152 ICBM 2009c template: T1 image, masks, tissue maps, FreeSurfer's segmentation |
| `massp-2` | files | TemplateFlow (Bazin et al. 2020) | MASSP 2.0, subcortical structures from 7 T MRI |
| `harvard-oxford` | files | TemplateFlow (FSL) | The Harvard–Oxford cortical gyri, lateralised |
| `mial-thalamic-nuclei` | files | TemplateFlow (Najdenovska et al. 2018) | Thalamic nuclei from diffusion MRI |
| `ebrains-deep-white-matter` | files | EBRAINS (Guevara et al. 2012) | The deep white-matter bundles |
| `ebrains-julich-brain` | files | EBRAINS (Amunts et al. 2020) | Julich-Brain 3.1, cytoarchitectonic areas |
| `schaefer-2018` | files | TemplateFlow (CBIG) | Schaefer's parcels of seven resting-state networks |
| `allen-mouse-ccf` | files | Allen Institute | The mouse brain: CCFv3 template, annotation and ontology |
| `physionet-eegmmidb` | files | PhysioNet (Schalk et al. 2004) | EEG: four runs of one person, 64 channels, at rest and moving a fist |
| `neurovault-ibc` | files | NeuroVault (Individual Brain Charting) | fMRI: six z maps of one person, motor, language, faces, memory, social |
| `naif-lunar-frames` | files | NASA JPL and NAIF | The Moon's orientation in DE440 (binary PCK) and the frame kernel of its mean-Earth frame |
| `iers-eop` | http | IERS Rapid Service/Prediction Centre (Bulletin A) | Earth orientation: polar motion, UT1 − UTC, length of day and celestial pole offsets, daily since 1973 with a year of predictions |
| `iana-leap-seconds` | http | IANA (from the IERS's Bulletin C) | The leap seconds, with the list's expiry |
| `egm96-geoid` | files | NGA, through GeographicLib | The EGM96 geoid on a 15′ grid |
| `icgem-egm96` | files | NASA GSFC and NIMA, through ICGEM | EGM96, the Earth's gravity field in spherical harmonics to degree 360 |
| `aws-terrain-tiles` | tiles, on demand | Mapzen's terrain tiles on the AWS Open Data registry | Elevation of the land and the sea floor to zoom 15, each tile naming its sources |
| `lola-gdr` | files, and blocks on demand | NASA GSFC, LOLA's gridded data records (PDS) | The Moon's radius at 4, 16, 64 and 128 pixels per degree, with the count of laser shots per pixel |
| `usgs-moon-nomenclature` | files | IAU WGPSN and USGS Astrogeology (the Gazetteer of Planetary Nomenclature) | The names of the Moon's features at their centres, with type and diameter |
| `celestrak-gp` | http | CelesTrak (T. S. Kelso) | Satellites' general perturbations element sets (two-line elements) by group: stations, GNSS, weather, the brightest |
| `noaa-wmm` | files | NOAA NCEI and the British Geological Survey | The World Magnetic Model 2025: Gauss coefficients to degree 12 with their secular variation, NOAA's test values and the technical report |
| `noaa-swpc` | http | NOAA Space Weather Prediction Center | Space weather in real time: the solar wind and interplanetary field at L1, the planetary K index, GOES's X-rays and energetic protons |
| `moon-magnetic-t2015` | files | Tsunakawa et al. (2015), expanded by Wieczorek; Zenodo, CC BY 4.0 | The Moon's crustal magnetic field, T2015_449: an internal potential to degree 449 from Kaguya's and Lunar Prospector's magnetometers, in tesla on a sphere of 1737.4 km, decompressed on retrieval |
| `melbourne-pedestrian-archive` | files | City of Melbourne (no licence stated; the City's open data CC BY 4.0) | Hourly pedestrian counts of every sensor, May 2009 to October 2022 |
| `melbourne-pedestrian-counts` | http | City of Melbourne (counts: no licence stated; locations CC BY 4.0) | Hourly pedestrian counts since 30 October 2024, with directions, and the sensors' locations |
| `melbourne-clue-establishments` | http | City of Melbourne, CLUE, CC BY 4.0 | Business establishments with address and ANZSIC class, every census year since 2002 |
| `open-meteo-hourly` | http | Open-Meteo (CC BY 4.0), from ERA5 and the IFS | Hourly 2 m temperature, precipitation and 10 m wind at a place, from 2009 |
| `nager-holidays` | http | Nager.Date (API for private and non-profit use) | Public holidays of a country and its states, by year |
| `osm-streets` | http | OpenStreetMap contributors (ODbL), through Overpass | Six streets' ways, the premises along them with their opening_hours, and their buildings |
| `osm-city` | http | OpenStreetMap contributors (ODbL), through Overpass | Buildings, roads and open spaces of Melbourne's centre, and the roads and open spaces of Lower Manhattan, for a city model |
| `valdrada-nyc` | files | Valdrada (M. K. Turkcan), from NYC Open Data; ODbL 1.0, © OpenStreetMap contributors | The compiled city's tiles of Lower Manhattan at a pinned revision: buildings at their surveyed roof heights, trees, the ground |
| `nyc-brooklyn-bridge-pedestrians` | http | NYC Department of Transportation, NYC Open Data | Pedestrians counted each way on the Brooklyn Bridge's promenade, every hour, October 2017 to December 2019 |
| `melbourne-clue-buildings` | http | City of Melbourne, CLUE, CC BY 4.0 | Buildings by base property and property id at every census since 2002: construction and refurbishment years, floors, predominant use, accessibility, bicycle spaces (the Hoddle Grid) |
| `melbourne-development-activity` | http | City of Melbourne, Development Activity Monitor, CC BY 4.0 | Major developments completed since 2002 or in progress, by property id: floors, dwellings, floor space by use (the Hoddle Grid) |
| `victorian-heritage-register` | http (each place's record fetched by `city_events.py`) | Heritage Council of Victoria, the Victorian Heritage Database API, CC BY 4.0 | Places on the Victorian Heritage Register, with the dates of their registration and its last amendment (the Hoddle Grid) |
| `melbourne-event-permits` | http | City of Melbourne, CC BY 4.0 | Event permits 2014–2018 (weddings, promotions, filming, public events) by date, category and place, without the activities' names |
| `nyc-district-events` | http (each source's query run by `city_events_new_york.py`) | City of New York, NYC Open Data (published without restriction on use under the Open Data Law) | Building footprints, DOB's and DOB NOW's certificates of occupancy, individual landmark sites, permitted events and film permits of New York's Financial District, 2008–2024 |
| `melbourne-clue-dwellings` | http | City of Melbourne, CLUE, CC BY 4.0 | Residential dwellings by building and type (house or townhouse, apartments, student apartments) at every census 2002–2024, for urban science's housing (ADR 0075) |
| `melbourne-clue-blocks` | http | City of Melbourne, CLUE, CC BY 4.0 | The boundaries of CLUE's 603 city blocks, the key of every CLUE table |
| `melbourne-clue-floor-space` | http | City of Melbourne, CLUE, CC BY 4.0 | Floor space per use for blocks at every census since 2002, with five columns of vacancy, for urban science's occupancy (ADR 0075) |
| `melbourne-building-permits` | http | City of Melbourne, CC BY 4.0 | Building permits whose works name a change of use (4,129), geocoded by address by `occupancy_record.py` |
| `vicmap-planning-zones` | http (WFS) | State of Victoria (Department of Transport and Planning), Vicmap Planning, CC BY 4.0 | The zones of Victoria's planning schemes in the City of Melbourne, the uses each admits |
| `homes-victoria-rents` | files | Homes Victoria, Rental Report, CC BY 4.0 | Moving annual median rents of new lettings by suburb group and dwelling type, quarterly since 2000 (from the Wayback Machine's copy: the publisher's server refuses the library's requests, a declared gap) |
| `abs-census-2021-sa1-vic` | files | Australian Bureau of Statistics, 2021 Census, CC BY 4.0 | General Community Profile tables of households, dwellings, tenure and rent at Victoria's SA1s, read as members of the DataPack's zip by range requests |
| `abs-asgs-2021-sa1` | http | Australian Bureau of Statistics, ASGS Edition 3, CC BY 4.0 | The 2021 Statistical Areas Level 1's boundaries in a box, generalised |

### 5.2 Planned

| Dataset | Provider | Use |
|---|---|---|
| Tide-gauge records and predictions | NOAA CO-OPS | Tidal analysis and validation |
| Cosmicflows-4 distances and peculiar velocities | Tully et al. 2023, via VizieR | Flows of galaxies |
| ERA5 reanalysis | ECMWF / Copernicus (needs an account) | The atmosphere's past, hourly since 1940 |
| CMIP6 climate projections | ESGF | Simulated climates, by scenario |
| Ocean currents (OSCAR or CMEMS) | NASA / Copernicus | Surface currents, as a flow |
| Landsat, Sentinel-2 | USGS / NASA, ESA | Remote sensing of the land surface |
| OpenStreetMap, WorldPop; GHSL's built-up surfaces and settlement model (GHS-BUILT, GHS-SMOD) | OSM contributors, WorldPop, JRC | Settlement, land use |
| Building permits (`building-permits`), with property boundaries (`property-boundaries`) to geocode their addresses | City of Melbourne (CC BY 4.0) | Works dated to the day (permits, occupancy permits, final inspections) as events of the city's record; known only by address, so they wait for a geocoding of addresses to properties |

## 6. Licences

Each dataset keeps its own licence, which its manifest records. The project's MIT licence does not cover datasets.
