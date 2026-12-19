# Gallery

*Status: draft, 2026-12-19.*

For numerical experiments, see [planets crossing their stars](#62-planets-crossing-their-stars), [astronomy and spaceflight](#63-astronomy-and-spaceflight), [computational chemistry](#64-computational-chemistry), [from molecules to the microwave sky](#65-from-molecules-to-the-microwave-sky), [tensors, photons and fields](#66-tensors-photons-and-fields), [shape, response and motion](#67-shape-response-and-motion) and [environment, nature and resilience](#68-environment-nature-and-resilience).

These are screenshots of the infrastructure's applications, the three atlases taken on 22 October 2026 from their local servers with the data of that day, the Spiking Simulator and the Complex Atlas on 23 October, the History Complex and the Genome Workbench on 24 October, the Economy Atlas on 24 October and again on 4 November, Cosmopoiesis on 30 October, the Urban Science Workbench on 31 October, and the Body Atlas on 4 November. The search case studies' figures (§13) were drawn on 5 November from their records' results.

- All are web applications without a build step.
- Their science is the provisional JavaScript of the domains they draw on, tested against published references and closed-form answers in 422 checks, and the C++ of the foundations and of the metrology, geodesy, astronomy, geophysics, meteorology, navigation, neuroscience, history, genomics, evolution, economics, robotics, planetary-science, urban-science and anatomy domains, checked the same way.
- Each caption says what is shown, where the data come from, and how the picture is made.

Click an image to see it at full size. To run the applications yourself, see the READMEs of the [Earth Atlas](../applications/earth-atlas/README.md), the [Celestial Atlas](../applications/celestial-atlas/README.md), the [Brain Atlas](../applications/brain-atlas/README.md), the [Spiking Simulator](../applications/spiking-simulator/README.md), the [Complex Atlas](../applications/complex-atlas/README.md), the [History Complex](../applications/history-complex/README.md) and the [Genome Workbench](../applications/genome-workbench/README.md), the [Economy Atlas](../applications/economy-atlas/README.md), [Cosmopoiesis](../applications/cosmopoiesis-lab/README.md), the [Urban Science Workbench](../applications/urban-science-workbench/README.md) and the [Fabrica](../applications/fabrica/README.md).

## 1. The Earth Atlas

The atmosphere, the ocean, the land and its people on one globe, or on equal-area and equirectangular maps, at one instant. Each kind of data comes from its own dataset and is joined to the map only in the application.

### 1.1 Weather and the Ocean

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-01-wind.jpg"><img src="../assets/gallery/earth-01-wind.jpg" alt="Wind at 10 m over the North Atlantic on the globe, with moving particles"></a><br><b>Wind at 10 m</b> from the GFS forecast for 22 October 2026, 12:00 UTC. Colour gives the speed, and moving particles trace the flow. Two cyclones turn in the North Atlantic.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-02-isobars.jpg"><img src="../assets/gallery/earth-02-isobars.jpg" alt="Pressure at sea level and isobars on the Equal Earth projection"></a><br><b>Pressure at sea level</b> and isobars every 4 hPa, with highs and lows, on the equal-area Equal Earth projection. Lows near 950 hPa follow the Southern Ocean's storm track, and a typhoon of 932 hPa lies east of the Philippines.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-04-waves.jpg"><img src="../assets/gallery/earth-04-waves.jpg" alt="Significant wave height over the South Atlantic, with wave energy as particles"></a><br><b>Waves</b> from WaveWatch III. Colour gives the significant wave height. Particles travel along the peak direction at the deep-water group speed, gT/4π. Swell from the Southern Ocean spreads north into the Atlantic.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-07-sst-anomaly.jpg"><img src="../assets/gallery/earth-07-sst-anomaly.jpg" alt="Sea-surface temperature anomaly on the Equal Earth projection"></a><br><b>Sea-surface temperature anomaly</b> from NOAA's OISST v2.1, 20 October 2026. A warm tongue lies along the equator in the eastern Pacific, the pattern of El Niño.</td>
</tr>
</table>

### 1.2 Models Compared, and Our Own

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-05-model-difference.jpg"><img src="../assets/gallery/earth-05-model-difference.jpg" alt="AIGFS minus GFS, air temperature at 2 m"></a><br><b>Two models compared.</b> NOAA's AI model AIGFS minus the GFS, air temperature at 2 m, on a diverging scale fitted to the whole forecast. Any two models of the same quantity can be differenced this way.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-06-our-models.jpg"><img src="../assets/gallery/earth-06-our-models.jpg" alt="The shallow-water model's 500 hPa heights after 48 hours, with its verification table"></a><br><b>A model of our own.</b> Our shallow-water model, 48 hours after starting from the GFS analysis of 19 October 2026: heights at 500 hPa, contours every 60 m, and the wind.</td>
</tr>
</table>

Our two models run in the page by the spectral transform method at T42. The panel compares their errors with persistence, the forecast that nothing changes:

| Lead | Barotropic model (1950) | Shallow-water model | Persistence |
|---|---|---|---|
| +24 h | 58 m | 43 m | 81 m |
| +48 h | 85 m | 74 m | 108 m |
| +72 h | 108 m | 100 m | 127 m |

These are root-mean-square errors of the height of the 500 hPa surface over 20–80° N, against the GFS's own analyses. The theory is in [the barotropic note](../domains/meteorology/theory/barotropic-vorticity-model.md) and [the shallow-water note](../domains/meteorology/theory/shallow-water-model.md).

### 1.3 Prediction: an AI Model Run Here, Tropical Cyclones and Disasters

We run the AI weather model Pangu-Weather (Bi et al. 2023) ourselves, on a laptop's CPU, from NOAA's GFS analysis at 0.25°. A week's forecast takes about half an hour, and becomes a product like NOAA's. Tropical cyclones are found in every forecast's sea-level pressure and drawn beside the observed track and the official forecast ([ADR 0022](../development/decisions/0022-ai-forecast-cyclones-and-disasters.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-15-cyclone-forecasts.jpg"><img src="../assets/gallery/earth-15-cyclone-forecasts.jpg" alt="Forecast tracks of Typhoon Champi from four models beside the official forecast"></a><br><b>One typhoon, five forecasts.</b> Typhoon Champi on 23 October 2026, 12:00 UTC, in Pangu-Weather's sea-level pressure and wind. Its track as found in each model is drawn in that model's colour. Pangu-Weather (green) and NOAA's AIGFS (gold) recurve it toward southern Japan with the official forecast (white, dashed), the AIGEFS ensemble mean (blue) takes it north, and the GFS (pink) west into the Taiwan Strait. The label gives each model's central pressure.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-16-ai-verification.jpg"><img src="../assets/gallery/earth-16-ai-verification.jpg" alt="Pangu-Weather hindcast of Typhoon Champi beside its observed track, with the verification table"></a><br><b>A forecast checked.</b> Pangu-Weather started from the analysis of 19 October 2026, 00:00 UTC, seen 48 hours later. Its track of Champi (red) runs beside the observed one (white), within 49 km at one day and 58 km at two. In the panel, its errors are set beside our own models and persistence.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-17-ai-week-ahead.jpg"><img src="../assets/gallery/earth-17-ai-week-ahead.jpg" alt="Pangu-Weather's wind at 10 m five days ahead on the Equal Earth projection"></a><br><b>Five days ahead.</b> Pangu-Weather's wind at 10 m and pressure at sea level for 27 October 2026, 00:00 UTC, from the analysis of 21 October, 18:00 UTC: the storm tracks of both hemispheres, the trade winds, and two cyclones in the western Pacific.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-18-disaster-alerts.jpg"><img src="../assets/gallery/earth-18-disaster-alerts.jpg" alt="Disaster alerts of the last month from GDACS on the Equal Earth projection"></a><br><b>Disaster alerts</b> of the last month from GDACS: tropical cyclones, earthquakes, floods, volcanoes, droughts and wildfires, coloured by alert level. Champi is Red. GDACS's alerts are automatic and do not replace official warnings.</td>
</tr>
</table>

Errors of the forecast from 19 October, as for our models above:

| Lead | Pangu-Weather | Shallow-water model | Barotropic model | Persistence |
|---|---|---|---|---|
| +24 h | 6.6 m | 43 m | 58 m | 81 m |
| +48 h | 12.7 m | 74 m | 85 m | 108 m |
| +72 h | 18.3 m | 100 m | 108 m | 126 m |

Its cyclones are too weak, as its authors report: Champi's central pressure in it is about 45 hPa above the GFS's on the same grid. The theory is in [the note on learned forecast models](../domains/meteorology/theory/learned-forecast-models.md) and [the note on cyclone tracking](../domains/meteorology/theory/tropical-cyclone-tracking.md).

### 1.4 Climate

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-08-koppen.jpg"><img src="../assets/gallery/earth-08-koppen.jpg" alt="Köppen–Geiger climate classes over Asia, 1991–2020"></a><br><b>Climate classes</b> of 1991–2020 after Köppen and Geiger, from the 1 km maps of Beck et al. (2023) at 0.1°. The conventional colours are kept but softened, over the shaded relief.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-09-koppen-change.jpg"><img src="../assets/gallery/earth-09-koppen-change.jpg" alt="Climate classes of 2071–2099 under SSP5-8.5 where they differ from 1991–2020"></a><br><b>Climate classes in change.</b> The classes of 2071–2099 under the scenario SSP5-8.5, in colour where they differ from those of 1991–2020, and faint where they do not. Much of Siberia passes from Dfc to Dfb and Dfa: its summers warm.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-10-climate-diagram.jpg"><img src="../assets/gallery/earth-10-climate-diagram.jpg" alt="Mumbai's climate class and Walter–Lieth climate diagram"></a><br><b>A climate diagram.</b> Mumbai, class Am (tropical monsoon), and its normal year from TerraClimate, drawn after Walter and Lieth (1960). The dry season, from November to May, is dotted. The monsoon, above 100 mm a month from June to September, is filled.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-11-precipitation-normal.jpg"><img src="../assets/gallery/earth-11-precipitation-normal.jpg" alt="July precipitation normal on the Equal Earth projection"></a><br><b>The normal July.</b> Precipitation in July, the normal of 1991–2020 from TerraClimate. The monsoons of South Asia and the Sahel are wet, and the Mediterranean summer is dry. Normals follow the month of the time shown.</td>
</tr>
</table>

The atlas also classifies the TerraClimate normals itself, by the rules of Beck et al. (2018). Its classes agree with the published map in 89 % of land cells. The classification is invariant under a group of order 2·(6!)⁴: permutations of the months within each half-year, and the exchange of the halves. See [the theory note](../domains/climate/theory/koppen-geiger-classification.md).

### 1.5 The Earth from Space, and Its Relief

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-03-blue-marble.jpg"><img src="../assets/gallery/earth-03-blue-marble.jpg" alt="The Blue Marble by day and city lights by night over Europe and Africa"></a><br><b>Day and night.</b> NASA's Blue Marble by day, and the Black Marble's city lights where the Sun has set, at 17:40 UTC. Sunset and the ends of civil, nautical and astronomical twilight are drawn as steps.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-03b-satellite.jpg"><img src="../assets/gallery/earth-03b-satellite.jpg" alt="VIIRS true-colour mosaic over Africa and Europe"></a><br><b>The Earth from space</b> on 20 October 2026: the VIIRS true-colour mosaic from NASA GIBS. A gap between two orbits crosses the Sahara.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-12-alps.jpg"><img src="../assets/gallery/earth-12-alps.jpg" alt="The Alps at close range with fine shaded relief"></a><br><b>The Alps at close range.</b> Shaded relief from 30 m elevations (ASTER GDEM, through NASA GIBS), fetched for the region in view. It is drawn over hypsometric tints from ETOPO 2022, with Lake Geneva on the left.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-12b-himalaya.jpg"><img src="../assets/gallery/earth-12b-himalaya.jpg" alt="The Himalaya around Everest at close range"></a><br><b>The Himalaya</b> around Everest, at the centre of the view, in the same way. The Tibetan Plateau lies above, and the valleys descend toward the Ganges plain below.</td>
</tr>
</table>

### 1.6 Earthquakes and People

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-13-earthquakes.jpg"><img src="../assets/gallery/earth-13-earthquakes.jpg" alt="A month of earthquakes in the western Pacific"></a><br><b>Earthquakes</b> of magnitude 4.5 and above over a month, from the USGS. Colour gives the depth and size the magnitude. They trace the subduction zones of the western Pacific.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-14-population-density.jpg"><img src="../assets/gallery/earth-14-population-density.jpg" alt="Population density by country on the Equal Earth projection"></a><br><b>People.</b> Population density by country, 2024, from the World Bank. It is joined to Natural Earth's countries by stated codes; the base map itself carries no values.</td>
</tr>
</table>

### 1.7 The Ocean Beneath, and the Solid Earth

Choose a place, and the atlas looks beneath it: into the ocean, fetched on demand from the US Navy's ocean model ([ADR 0023](../development/decisions/0023-ocean-column-and-data-on-demand.md)), and into the solid Earth: its plates, the motion of the ground, its earthquakes and its crust ([ADR 0024](../development/decisions/0024-the-solid-earth.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-19-ocean-column.jpg"><img src="../assets/gallery/earth-19-ocean-column.jpg" alt="Currents and temperature beneath the Kuroshio by depth and time"></a><br><b>The ocean beneath a place.</b> The Kuroshio south of Japan, as a current profiler would record it: eastward and northward current and temperature to 1000 m, two days back and four ahead, from HYCOM (US Navy). The strip above is the Sun's height there; the dashed line, the mixed layer; the pointer reads every value.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-20-plates.jpg"><img src="../assets/gallery/earth-20-plates.jpg" alt="The tectonic plates coloured by speed, with their boundaries and moving particles"></a><br><b>The plates in motion.</b> The 52 plates of PB2002 (Bird 2003), coloured by their speed in NNR-MORVEL56 and carried as particles, about 10¹⁵ times faster than real. The Pacific and the plates around Australia move fastest; boundaries are coloured by kind, with teeth on the overriding plate at trenches.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-21-gps-record.jpg"><img src="../assets/gallery/earth-21-gps-record.jpg" alt="A GPS station's daily positions at Sendai since 1994, with the 2011 earthquake"></a><br><b>Where the ground has moved.</b> GPS station J037 at Sendai since 1994, its plate's motion removed: the Tōhoku earthquake of 2011 threw it 3 m east and 1 m south, and it has crept east since, as the mantle relaxes. Dashed: earthquakes near enough to move it. On the map, GPS velocities relative to their plates (Nevada Geodetic Laboratory).</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-22-mechanisms.jpg"><img src="../assets/gallery/earth-22-mechanisms.jpg" alt="Beach balls of large earthquakes around Japan, with the Tohoku mechanism"></a><br><b>How the ground broke.</b> Every earthquake of magnitude 6.5 and more since 1976 around Japan, as beach balls from Global CMT moment tensors: thrusts (rose) along the trenches, normal faults (blue) on the outer rise. The place card gives Tōhoku's planes and axes on a stereonet.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-23-section.jpg"><img src="../assets/gallery/earth-23-section.jpg" alt="A section across the Japan Trench with earthquakes tracing the sinking Pacific plate"></a><br><b>A section across the Japan Trench,</b> toward the overriding plate: the relief above, the crust to the Moho, and the earthquakes within 100 km of the line, which trace the Pacific plate sinking westward, the Wadati–Benioff zone, down to 450 km beneath the sea between Japan and the mainland.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-24-crust.jpg"><img src="../assets/gallery/earth-24-crust.jpg" alt="The depth of the Moho on the Equal Earth projection, and the crust beneath Lhasa"></a><br><b>The crust.</b> The depth of the Moho from CRUST1.0, from 7 km under the oceans to 70 km under Tibet; beside it, the column beneath Lhasa, 75 km of crust to scale, with each layer's P-wave speed.</td>
</tr>
</table>

Their verification: plate velocities agree with the EarthScope calculator to 0.005 mm/yr; GPS stations in stable plate interiors move by 0.3 to 0.6 mm/yr relative to their plate; the nodal planes of all 70,451 Global CMT earthquakes agree with the catalogue's within 0.76° (99 %). The theory is in [the note on plate kinematics](../domains/geophysics/theory/plate-kinematics.md), [the note on earthquake mechanisms](../domains/geophysics/theory/earthquake-mechanisms.md) and [the note on the ocean column](../domains/oceanography/theory/the-ocean-column.md).

### 1.8 Plug-ins: Algorithms Loaded on Request

A plug-in is a script the atlas loads when asked, runs on the data it holds, and shows on the Earth. It derives from one of four classes, `Diagnostic`, `ForecastModel`, `DataAssimilation` or `Trajectories`, says which fields it needs, and returns products and sketches that the atlas draws like anything else ([ADR 0027](../development/decisions/0027-earth-atlas-plugins.md)). The four built in are shown here, each loaded and run from the panel, which is on the right of every picture: the source of each field, the parameters, Run, and the tables.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-25-plugin-vorticity.jpg"><img src="../assets/gallery/earth-25-plugin-vorticity.jpg" alt="Relative vorticity at 500 hPa over the western Pacific, computed by a plug-in, with the panel's Plug-ins section"></a><br><b>A diagnostic.</b> Relative vorticity at 500 hPa, computed from the GFS wind by centred differences on the sphere, in the unit of synoptic charts. The jet stream shows as paired bands, cyclonic (red) and anticyclonic (blue), and a typhoon near Taiwan as a knot of red; particles trace the wind that was differenced. The source and its level are chosen in the panel.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-26-plugin-parcels.jpg"><img src="../assets/gallery/earth-26-plugin-parcels.jpg" alt="Air parcels from a ring around Tokyo carried across the Pacific by the 500 hPa wind"></a><br><b>Trajectories.</b> Twenty-four parcels started on a ring 300 km around Tokyo and carried through the GFS forecast's 500 hPa wind, hour by hour through the forecast's own times, by a fourth-order Runge–Kutta step on the sphere. The paths are drawn whole; the points on them move with the time shown, here 36 hours on, well out over the Pacific.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-27-plugin-assimilation.jpg"><img src="../assets/gallery/earth-27-plugin-assimilation.jpg" alt="Analysis increment of 2 m temperature from optimal interpolation on the Equal Earth projection, with the observations"></a><br><b>Data assimilation.</b> Optimal interpolation of the GFS temperature at 2 m, the background, toward 300 observations taken from NOAA's AI model AIGFS at a lattice of points: the increment the analysis adds, on a symmetric scale, with the observations drawn warm where they lie above the background and cool below (correlation length 500 km, σ<sub>b</sub> = 2 K, σ<sub>o</sub> = 1 K). The analysis itself joins the models of the quantity, and can be differenced against either.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-28-plugin-barotropic.jpg"><img src="../assets/gallery/earth-28-plugin-barotropic.jpg" alt="The barotropic model's 500 hPa heights 48 hours on, with its verification table in the panel"></a><br><b>A forecast model.</b> The barotropic vorticity equation at T42, run through the <code>ForecastModel</code> class from the GFS wind at 500 hPa, 48 hours on: the height in balance with the flow, contours every 60 m, a low of 5070 m over Iceland. The panel sets its root-mean-square error of height over 20–80° N beside persistence at every recorded lead.</td>
</tr>
</table>

Each plug-in is checked without a page, in [the Earth Atlas's suite](../applications/earth-atlas/tests/run-tests.mjs), against an answer in closed form: the vorticity of a solid-body rotation, a parcel in such a rotation, an analysis that reproduces exact observations and leaves the far field alone, and a rotation the barotropic model keeps steady. How to use and write one is in [plugins/README.md](../applications/earth-atlas/plugins/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-30b-plugin-cpp.jpg"><img src="../assets/gallery/earth-30b-plugin-cpp.jpg" alt="Relative vorticity at 500 hPa computed by a C++ plug-in compiled and run by the server"></a><br><b>The same algorithm in C++,</b> on the project's server: the vorticity plug-in written as a program, compiled by the server with its own compiler, run on files behind one contract, and shown by the page exactly as the JavaScript one ([ADR 0029](../development/decisions/0029-plugins-in-python-and-cpp.md)). The three implementations, JavaScript, Python and C++, agree on a solid-body rotation to the last digit.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-30-plugin-languages.jpg"><img src="../assets/gallery/earth-30-plugin-languages.jpg" alt="The Plug-ins section of the panel with the C++ and Python plug-ins loaded, each named with its language"></a><br><b>Three languages in one panel.</b> The C++ plug-in, run, and the Python one, loaded, each named with its language and where it runs; below them the JavaScript plug-ins still to load, and the field for a script's URL. The panel is the same whatever the language.</td>
</tr>
</table>

### 1.9 Observations, and Our Own Sensors

Weather stations, buoys and the user's own sensors are drawn as dots, each its report nearest the time shown, on the same colour scale as the models' fields, so that a dot and the field beneath it compare by eye ([ADR 0031](../development/decisions/0031-observations-scores-and-hazards.md)). A sensor's reading, posted to the API, appears on the globe within a tenth of a second ([observation/sensors](../observation/sensors/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-31-observations.jpg"><img src="../assets/gallery/earth-31-observations.jpg" alt="Air temperature at about 5,300 aerodromes over Europe, from METAR"></a><br><b>Weather at aerodromes.</b> Air temperature at about 5,300 aerodromes (METAR, NOAA Aviation Weather Center) at 16:19 UTC on 22 October 2026, each station's report nearest the time shown. The place card gives the models' values at a chosen place, and below them the nearest station's report.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-32-buoys.jpg"><img src="../assets/gallery/earth-32-buoys.jpg" alt="Wave heights measured by NDBC buoys over WaveWatch III's forecast"></a><br><b>Waves measured and forecast.</b> NDBC buoys off the eastern United States, coloured by the significant wave height they measured, over WaveWatch III's forecast on the same scale.</td>
</tr>
</table>

### 1.10 ECMWF's Forecasts, the Scores, and Real Observations Assimilated

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-33-ecmwf.jpg"><img src="../assets/gallery/earth-33-ecmwf.jpg" alt="ECMWF AIFS wind at 10 m and isobars over the North Atlantic"></a><br><b>ECMWF's AI model.</b> AIFS's wind at 10 m and isobars over the North Atlantic, with lows of 984–995 hPa. ECMWF's IFS and AIFS are model buttons beside GFS, AIGFS and Pangu-Weather under every quantity (open data, CC BY 4.0: based on data and products of ECMWF).</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-34-ensemble-probability.jpg"><img src="../assets/gallery/earth-34-ensemble-probability.jpg" alt="ECMWF ensemble probability of at least 20 mm of rain in 24 hours"></a><br><b>The ensemble as a probability.</b> The chance, among ECMWF's ensemble members, of at least 20 mm of rain in the 24 hours to 23 October 00 UTC: the intertropical convergence zone, the storm tracks, and a typhoon east of the Philippines.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-35-scores.jpg"><img src="../assets/gallery/earth-35-scores.jpg" alt="The scorecard: anomaly correlation and RMSE of 500 hPa height by lead"></a><br><b>How the forecasts did.</b> Every run is kept and scored once its weather has happened. Pangu-Weather's 500 hPa height errs by 6.6 m at a day and 18.5 m at three; persistence (dashed) by 80 and 127 m. Its anomaly correlation stays above 0.98 at three days, while persistence falls to 0.24. Faint points rest on few cases.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-36-assimilation.jpg"><img src="../assets/gallery/earth-36-assimilation.jpg" alt="Optimal interpolation of GFS 2 m temperature toward METAR reports over Europe"></a><br><b>Real observations assimilated.</b> GFS's 2 m temperature analysed toward 5,104 METAR reports at the time shown, 96 rejected as gross errors: the increment, warm where the stations are warmer than the model. The root-mean-square difference from the stations falls from 2.88 K to 1.70 K.</td>
</tr>
</table>

### 1.11 Hazards

Hazard models in the domains, run as plug-ins on the forecasts and catalogues. None is a warning: warnings come from the national services.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-37-fire-weather.jpg"><img src="../assets/gallery/earth-37-fire-weather.jpg" alt="The Fire Weather Index over Australia"></a><br><b>Fire weather.</b> The Canadian Fire Weather Index over Australia on 24 October 2026, from GFS's weather at local noon (Van Wagner 1987; the standard test data reproduced). The dry west and centre rate highest.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-38-heat.jpg"><img src="../assets/gallery/earth-38-heat.jpg" alt="The daily maximum of the wet-bulb temperature over South Asia and Arabia"></a><br><b>Heat.</b> The day's greatest wet-bulb temperature (Stull 2011), where heat meets humidity: highest over the warm seas and coasts of the Arabian Sea and the Bay of Bengal. The plug-in also gives the NWS heat index and the excess over the month's normal.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-39-heavy-rain.jpg"><img src="../assets/gallery/earth-39-heavy-rain.jpg" alt="Precipitation in 72 hours from GFS on the Equal Earth projection"></a><br><b>Heavy rain.</b> The rain of the 72 hours to 24 October 18:00 UTC from GFS, on a logarithmic scale; the plug-in also gives it as a fraction of the month's normal.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-40-tsunami.jpg"><img src="../assets/gallery/earth-40-tsunami.jpg" alt="Tsunami travel times from an earthquake off Vanuatu, with hourly contours"></a><br><b>Tsunami travel times</b> from the M 6.6 earthquake off Vanuatu on 20 October, over ETOPO's bathymetry, with hourly contours: Port Vila in 44 minutes, Honiara in 1 h 09 min. Chile 1960, computed the same way, reaches Hilo in 14.9 h and Sanriku in 22.4 h, as observed.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-41-aftershocks.jpg"><img src="../assets/gallery/earth-41-aftershocks.jpg" alt="Aftershock probabilities after the M 7.7 earthquake off Panama"></a><br><b>Aftershocks</b> of the M 7.7 earthquake off Panama on 9 October, 12.9 days on (Reasenberg and Jones 1989): a 23 % chance of M ≥ 6 in the next week, 50 % in the month. The circle is the zone of the rupture's length; the dots, the earthquakes since.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-42-volcanic-ash.jpg"><img src="../assets/gallery/earth-42-volcanic-ash.jpg" alt="Ash parcels from Sakurajima carried east by the forecast wind"></a><br><b>Volcanic ash</b> from Sakurajima: parcels of 25 µm ash released 1 to 12 km up the column, carried by the forecast wind at their height and settling at Stokes' speed. The lowest land on Kyushu and Shikoku within hours; the highest are carried thousands of kilometres east.</td>
</tr>
</table>

### 1.12 People, Regions and the Land

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-43-exposure.jpg"><img src="../assets/gallery/earth-43-exposure.jpg" alt="People exposed to temperatures above 35 °C, by country"></a><br><b>People exposed</b> to a forecast maximum above 35 °C, by country, from GHS-POP 2025 and GFS: 88 million in Nigeria, 73 million in Pakistan, 92 % of the people of Sudan. Provinces are offered too.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-44-population.jpg"><img src="../assets/gallery/earth-44-population.jpg" alt="Population density over South and East Asia"></a><br><b>Where people live:</b> GHS-POP 2025 (European Commission JRC, CC BY 4.0), summed to 0.25°, on a logarithmic scale. Its world total, 8 191 988 536, is the release's own.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/earth-45-terrain.jpg"><img src="../assets/gallery/earth-45-terrain.jpg" alt="The area draining through each cell of South America, and the Amazon's watershed at Óbidos"></a><br><b>Terrain and water.</b> The area draining through each cell of South America, from ETOPO's relief by Priority-Flood and D8 (2.3 million cells in 0.7 s in the page), which draws the rivers; with the Amazon's watershed at Óbidos, 5.3 million km², its main stem and its way to the sea.</td>
<td width="50%" valign="top"><a href="../assets/gallery/earth-46-ndvi.jpg"><img src="../assets/gallery/earth-46-ndvi.jpg" alt="Sentinel-2 vegetation index near Tsukuba on the globe"></a><br><b>The Earth at 20 m.</b> The vegetation index (NDVI) of the Sentinel-2 scene of 18 October 2026 in a box of 20 km near Tsukuba, computed by a Python plug-in in the server from Cloud-Optimised GeoTIFF windows (contains modified Copernicus Sentinel data 2026). <a href="../assets/gallery/earth-46b-ndvi-close.jpg">A close-up</a> shows the Kinu and Kokai rivers among the fields.</td>
</tr>
</table>

Every product shown here is also served to programs in Python, C and C++ and JavaScript by the API ([api/README.md](../api/README.md)): fields sampled at places, observations and their stream, the domains' functions, and the plug-ins.

## 2. The Celestial Atlas

The Sun, the Moon, the planets, the stars and the galaxies, at any instant from 1849 to 2150 or live. Positions come from JPL's DE440 ephemeris, read directly from its kernel.

### 2.1 The Solar System

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-01-solar-system.jpg"><img src="../assets/gallery/celestial-01-solar-system.jpg" alt="The Solar System with orbits and the Milky Way"></a><br><b>The Solar System</b> on 21 October 2026, 22:21 UTC, with osculating orbits and the Milky Way behind the stars. Bodies are enlarged 600 times (the Sun 20 times), and the view says so.</td>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-02-saturn.jpg"><img src="../assets/gallery/celestial-02-saturn.jpg" alt="Saturn and its rings"></a><br><b>Saturn</b> and its rings, which lie in its equatorial plane. Each body's map is turned to the instant shown by the IAU rotation models, which agree with JPL Horizons to within 0.011°.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-03-jupiter.jpg"><img src="../assets/gallery/celestial-03-jupiter.jpg" alt="Jupiter"></a><br><b>Jupiter</b>, lit by the Sun from its direction at that instant.</td>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-04-earth-night.jpg"><img src="../assets/gallery/celestial-04-earth-night.jpg" alt="The Earth's night side with city lights"></a><br><b>The Earth at night.</b> The Blue Marble by day, and the Black Marble's lights where the Sun is below the horizon: the same imagery products as the Earth Atlas.</td>
</tr>
</table>

### 2.2 Close to the Moon and Mars, and Beyond the Sun

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-05-moon.jpg"><img src="../assets/gallery/celestial-05-moon.jpg" alt="The Moon at close range"></a><br><b>The Moon</b> at close range. When a body fills the view, the part in view is fetched from NASA's Trek tiles (here the LRO wide-angle camera mosaic) at the screen's resolution.</td>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-06-moon-close.jpg"><img src="../assets/gallery/celestial-06-moon-close.jpg" alt="Lunar craters and a rille at close range"></a><br><b>Closer still:</b> craters and a winding rille, lit by the Sun from its direction at that instant.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-07-mars.jpg"><img src="../assets/gallery/celestial-07-mars.jpg" alt="Mars at close range"></a><br><b>Mars</b> from the Viking MDIM 2.1 colour mosaic, turned by Mars's IAU rotation model, periodic terms included.</td>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-08-neighbourhood.jpg"><img src="../assets/gallery/celestial-08-neighbourhood.jpg" alt="Stars within 20 parsecs"></a><br><b>The stellar neighbourhood:</b> 1,900 stars within 20 parsecs from HYG v4.1, at their measured distances, in galactic coordinates, against the Milky Way.</td>
</tr>
</table>

### 2.3 Galaxies, the Sky and the Orbits

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-09-local-volume.jpg"><img src="../assets/gallery/celestial-09-local-volume.jpg" alt="Galaxies of the Local Volume linked to their main disturbers"></a><br><b>The Local Volume.</b> 869 galaxies of the Updated Nearby Galaxy Catalog (Karachentsev et al. 2013), in supergalactic coordinates. Each is linked to its main disturber, and the tidal groups are named. The atlas recomputes the disturbers; they agree with the published ones for 99.2 % of galaxies.</td>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-10-hubble-flow.jpg"><img src="../assets/gallery/celestial-10-hubble-flow.jpg" alt="Velocity against distance for the Local Volume"></a><br><b>The Hubble flow</b> of the Local Volume: velocity against distance, coloured by tidal index, with v = H₀d for H₀ = 73 km s⁻¹ Mpc⁻¹.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-11-local-universe.jpg"><img src="../assets/gallery/celestial-11-local-universe.jpg" alt="Galaxies of the 2MASS Redshift Survey linked into groups"></a><br><b>The Local Universe.</b> 43,037 galaxies of the 2MASS Redshift Survey in 25,474 groups (Tully 2015), linked to their group centres. Clusters are named through SIMBAD.</td>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-12-sky-chart.jpg"><img src="../assets/gallery/celestial-12-sky-chart.jpg" alt="Sky chart for Tokyo"></a><br><b>The sky</b> over Tokyo on the morning of 22 October 2026, drawn as a star atlas. It shows the constellations, the bright stars and the planets, with refraction applied.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-13-orbits.jpg"><img src="../assets/gallery/celestial-13-orbits.jpg" alt="The inner planets seen from the north ecliptic pole"></a><br><b>The orbits</b> of the inner planets seen from the north ecliptic pole, with the lines of sight from the Earth and each planet's elongation.</td>
<td width="50%" valign="top"><a href="../assets/gallery/celestial-14-sky-from-a-place.jpg"><img src="../assets/gallery/celestial-14-sky-from-a-place.jpg" alt="The sky over San Pedro de Atacama, chosen on a small globe"></a><br><b>The sky from a place</b> chosen by clicking the Earth: here San Pedro de Atacama, at 01:30 local time on 22 October 2026, with Canopus, Achernar and the far southern constellations high in the south. The globe in the panel shows the Earth by day and its lights by night at that instant. "The weather here" opens the Earth Atlas at the same place and time.</td>
</tr>
</table>

## 3. The Brain Atlas

The human brain in the round, every part of it clickable for its anatomy; sections through it; atlases and data mapped onto it; the head and its electrodes around it; and the mouse brain beside it ([ADR 0028](../development/decisions/0028-neuroscience-and-the-brain-atlas.md), [ADR 0032](../development/decisions/0032-the-anatomy-of-the-brain-atlas.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-01-gyri.jpg"><img src="../assets/gallery/brain-01-gyri.jpg" alt="The human brain in the round, its cortex coloured by gyrus and lobe, with names set out beside it as on an engraved plate"></a><br><b>The brain in the round</b>, the unbiased average of 152 adults (MNI 152 ICBM 2009c): the cortex from the template's tissue maps, coloured by the Harvard–Oxford gyri in the hues of their lobes and shaded by its sulcal depth, with the names set out beside it as on an engraved plate.</td>
<td width="50%" valign="top"><a href="../assets/gallery/brain-02-hippocampus.jpg"><img src="../assets/gallery/brain-02-hippocampus.jpg" alt="The deep structures of the brain seen through a glass cortex, with the hippocampus chosen and its anatomy on a card"></a><br><b>Through a glass cortex</b>, the deep structures: the caudate and putamen, the thalamus, the hippocampus and amygdala, the ventricles, the brainstem and the cerebellum. Choosing a structure opens its card: its Latin name, its measures on each side, where it lies, what it does, what it connects, its blood supply and what follows when it fails, with the sources of each statement.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-03-coronal-section.jpg"><img src="../assets/gallery/brain-03-coronal-section.jpg" alt="A coronal cut through the brain near the anterior commissure, its face showing the template's image washed in the colours of the structures"></a><br><b>A coronal cut</b> near the anterior commissure, from the tour <i>Into the deep nuclei</i>: the face of the cut shows the template's image washed in the colour of each structure, from the ventricle outward through the caudate, the internal capsule, the pallidum and the putamen to the insula.</td>
<td width="50%" valign="top"><a href="../assets/gallery/brain-04-arcuate.jpg"><img src="../assets/gallery/brain-04-arcuate.jpg" alt="The arcuate fasciculus and other deep structures through a glass cortex, during the tour The paths of language"></a><br><b>The arcuate fasciculus</b>, from the tour <i>The paths of language</i>: its long segment in red, its anterior and posterior segments in green and yellow, as Catani et al. (2005) colour them, from the EBRAINS atlas of the deep white-matter bundles (Guevara et al. 2012).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-05-sections.jpg"><img src="../assets/gallery/brain-05-sections.jpg" alt="Three sections through the template brain with the putamen chosen"></a><br><b>Sections</b> through the template, every structure washed in its colour and the chosen one, the putamen, outlined; the card beside them is the same as in the round.</td>
<td width="50%" valign="top"><a href="../assets/gallery/brain-06-julich-area-44.jpg"><img src="../assets/gallery/brain-06-julich-area-44.jpg" alt="The cortex coloured by Julich-Brain's cytoarchitectonic areas, with Area 44 chosen"></a><br><b>Julich-Brain 3.1</b>, the cortex divided by its cells (Amunts et al. 2020), each area in a hue of its lobe. Area 44, the posterior half of Broca's region, is chosen: the card says where it lies in the gross anatomy, 64 % of it in the pars opercularis.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-07-networks.jpg"><img src="../assets/gallery/brain-07-networks.jpg" alt="The cortex coloured by Yeo's seven networks in Schaefer's 400 parcels, with a parcel of the default mode network chosen"></a><br><b>Schaefer's 400 parcels</b> coloured by the seven networks of Yeo et al. (2011). A parcel of the default mode network is chosen; its card describes the network and finds the parcel in the precuneus and the posterior cingulate gyrus.</td>
<td width="50%" valign="top"><a href="../assets/gallery/brain-08-scalp-map.jpg"><img src="../assets/gallery/brain-08-scalp-map.jpg" alt="The template's scalp as glass with the electrodes of the 10-20 system, a map of channel values on the cortex, and the electrode C3 chosen"></a><br><b>The head and its electrodes</b>: the scalp cast from the template, the 10–20 system placed on it by the arcs between the nasion, the inion and the ears, and channel values interpolated by spherical splines (Perrin et al. 1989) and carried onto the cortex. The card of C3 names the gyrus beneath it and the depth to the brain.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-09-mouse.jpg"><img src="../assets/gallery/brain-09-mouse.jpg" alt="The Allen mouse brain in the round, its major divisions in the atlas's colours, with the hippocampal formation chosen"></a><br><b>The mouse brain</b> in the Allen Common Coordinate Framework (Wang et al. 2020): its major divisions in the atlas's colours, softened, inside a glass outline, the ontology as a tree, and the hippocampal formation chosen.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 3.1 Signals on the Brain

The Signals mode carries recordings of the living brain onto the template: EEG through a model of the head and an inverse estimate, MEG beside it, and fMRI read through the cortex ([ADR 0034](../development/decisions/0034-biosignals-on-the-brain.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-10-alpha-sources.jpg"><img src="../assets/gallery/brain-10-alpha-sources.jpg" alt="The alpha rhythm of a resting person with closed eyes, estimated on the cortex from 64 EEG channels, strongest at both occipital poles"></a><br><b>The alpha rhythm</b> of one person at rest with the eyes closed (PhysioNet's EEG Motor Movement/Imagery Dataset, Schalk et al. 2004): its power over a minute, carried from 64 electrodes to 4,694 sources on the cortex through three spheres (Rush and Driscoll 1968) and sLORETA (Pascual-Marqui 2002). It lies at both occipital poles, where Berger (1929) found it; the scalp map, the strongest sources and the spectrum, peaking at 10 Hz, are on the card, the 64 traces below.</td>
<td width="50%" valign="top"><a href="../assets/gallery/brain-11-potential.jpg"><img src="../assets/gallery/brain-11-potential.jpg" alt="The EEG at one instant, its potential on the scalp and its signed estimate on the cortex, with the traces paused at 20.36 s"></a><br><b>One instant</b> of the same recording, filtered to the alpha band: the potential on the scalp by spherical splines, and the signed estimate on the cortex, the current flowing out (warm) or in (cool). Playing the recording, at any speed down to a tenth, moves the cursor through the traces and the maps with it.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-12-mu-rhythm.jpg"><img src="../assets/gallery/brain-12-mu-rhythm.jpg" alt="The contrast of alpha-band power between moving a fist and rest, cool over both central sulci"></a><br><b>The mu rhythm</b> subsiding as a fist opens and closes: the power of 8–13 Hz in the spans of movement, against the spans of rest, read from the recording's annotations. The ratio falls most over the postcentral and precentral gyri of both sides, the event-related desynchronisation of Pfurtscheller and Lopes da Silva (1999).</td>
<td width="50%" valign="top"><a href="../assets/gallery/brain-13-eeg-and-meg.jpg"><img src="../assets/gallery/brain-13-eeg-and-meg.jpg" alt="A dipole in the postcentral gyrus inside a glass head and an MEG helmet, with the EEG potential and the MEG field side by side"></a><br><b>EEG and MEG</b> of one current in the postcentral gyrus, placed by a click: the potential through three shells and the field by Sarvas's formula (1987) on a helmet of 248 magnetometers. The potential is broad, the field a tight pair of poles at right angles to it; turn the current to point along the radius and the field vanishes, while the potential stays.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-14-fmri-hand.jpg"><img src="../assets/gallery/brain-14-fmri-hand.jpg" alt="An fMRI map of moving the right hand on the cortex, bright over the left central sulcus"></a><br><b>Moving the right hand</b>, an fMRI map of one person from the Individual Brain Charting project (Pinho et al. 2018), smoothed by 6 mm and read through the cortex onto its surface: the hand knob of the left central sulcus, with the peaks named by the anatomy at them.</td>
<td width="50%" valign="top"><a href="../assets/gallery/brain-15-fmri-language.jpg"><img src="../assets/gallery/brain-15-fmri-language.jpg" alt="An fMRI map of listening to stories against arithmetic, warm on the left temporal lobe and angular gyrus, cool over the parietal lobes"></a><br><b>Listening to stories</b>, against mental arithmetic: warm on the left middle temporal and angular gyri, where language and meaning are; cool over the intraparietal sulci, where the arithmetic is.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/brain-16-fmri-sections.jpg"><img src="../assets/gallery/brain-16-fmri-sections.jpg" alt="Three sections through the template with the story map overlaid at a peak in the left middle temporal gyrus"></a><br><b>In sections</b>, the same map over the template's image, at its peak in the left middle temporal gyrus; a click on a peak in the card goes there.</td>
<td width="50%" valign="top"><a href="../assets/gallery/brain-17-fmri-faces.jpg"><img src="../assets/gallery/brain-17-fmri-faces.jpg" alt="An fMRI map of seeing faces seen from below and behind, warm on the occipital and fusiform face areas"></a><br><b>Seeing faces</b>, against bodies, places and tools: the occipital and fusiform face areas of both sides, on the underside of the occipital and temporal lobes.</td>
</tr>
</table>

## 4. The Spiking Simulator

Networks of spiking neurons composed from the neuroscience domain's twenty-two models, classical and quantum, and run by its C++ engine: exact where the dynamics are linear, the same spikes on any number of threads ([ADR 0038](../development/decisions/0038-the-spiking-simulator.md)). Each picture is one of the simulator's examples, run on 23 October 2026 on the development machine (four cores, WSL) and shown by its visualizer; every number in a caption is the run's own, from the engine's analysis over the window it states. The simulator is not online; to run these examples yourself, see [the Spiking Simulator on your computer](../README.md#the-spiking-simulator-on-your-computer) in the README's Quick Start.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/snn-01-asynchronous-irregular.jpg"><img src="../assets/gallery/snn-01-asynchronous-irregular.jpg" alt="A raster of 500 neurons of Brunel's network over a second, without a rhythm, and the population rates beneath"></a><br><b>Brunel's balanced network</b> (Brunel 2000, Fig. 8C): 10,000 excitatory and 2,500 inhibitory integrate-and-fire neurons, each receiving 1,000 and 250 synapses after 1.5 ms, inhibition five times as strong (g = 5), Poisson drive twice threshold (η = 2); 15.6 million synapses, a second of activity. 400 and 100 of them are drawn over the populations' rates. Each fires at 38 Hz, its intervals varying with a CV of 0.43, the population's rate without a rhythm.</td>
<td width="50%" valign="top"><a href="../assets/gallery/snn-02-fast-oscillation.jpg"><img src="../assets/gallery/snn-02-fast-oscillation.jpg" alt="A sixty-millisecond close-up of the raster in the fast oscillation, the spikes in narrow vertical volleys"></a><br><b>The fast oscillation</b> (g = 6, η = 4; Fig. 8B), dragged out to 300–360 ms: the population fires in volleys 5.3 ms apart, the 187.5 Hz rhythm of its spectrum, while each neuron, at 60 Hz, joins about one volley in three and skips the rest, irregularly (CV 0.78).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/snn-03-fast-oscillation-statistics.jpg"><img src="../assets/gallery/snn-03-fast-oscillation-statistics.jpg" alt="The statistics of the fast oscillation: a table of rates, CV, LV, Fano factors and synchrony, and the spectrum of the population rate peaking near 190 Hz"></a><br><b>Its statistics</b>, the engine's own: rates, the irregularity of intervals (CV, and the local variation LV), Fano factors, Golomb's synchrony χ = 0.23 (independent neurons would give 1/√400 = 0.05), and the spectrum of the population's rate by Welch's method, its peak at 187.5 Hz; the intervals between spikes below.</td>
<td width="50%" valign="top"><a href="../assets/gallery/snn-04-synchronous-regular.jpg"><img src="../assets/gallery/snn-04-synchronous-regular.jpg" alt="A raster of the synchronous regular state, every neuron firing in step in evenly spaced vertical lines"></a><br><b>Excitation dominant</b> (g = 3, η = 2; Fig. 8A), between 150 and 230 ms: every neuron fires at 332 Hz, near the limit set by its 2 ms refractory period, as regularly as a clock (CV below 0.01) and in step with the others (χ = 0.50).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/snn-05-slow-oscillation.jpg"><img src="../assets/gallery/snn-05-slow-oscillation.jpg" alt="Two seconds of the slow oscillation: the raster in loose vertical bands and a population rate that rises and falls"></a><br><b>The slow oscillation</b> (g = 4.5, η = 0.9; Fig. 8D), two seconds: the population's rate rises and falls with a rhythm of 19.5 Hz, while each neuron fires at 6.3 Hz, irregularly (CV 0.66), in some of its waves.</td>
<td width="50%" valign="top"><a href="../assets/gallery/snn-06-classes-of-excitability.jpg"><img src="../assets/gallery/snn-06-classes-of-excitability.jpg" alt="Firing rate against current for three models: a continuous rise for two, a jump for the third"></a><br><b>The classes of excitability, in one run</b>: populations of 120 neurons, each neuron given its own current, so that its rate is a point of the model's f–I curve. Wang and Buzsáki's interneuron (1996) begins to fire at 16 pA, at any low rate, as Morris and Lecar's fibre does with Rinzel and Ermentrout's SNIC parameters, at 4 nA: class 1. Hodgkin and Huxley's axon jumps from silence to about 50 Hz near 0.6 nA: class 2 (Hodgkin 1948).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/snn-07-quantum-emitters.jpg"><img src="../assets/gallery/snn-07-quantum-emitters.jpg" alt="Photons of driven and pulsed quantum emitters as a raster, with a damped oscillation of the driven rate and decays after each pulse"></a><br><b>Quantum emitters</b>, two-level systems followed along exact quantum trajectories, each detected photon a spike. 2,000 driven ones (Ω = 400 rad/s, γ = 100/s), starting together in their ground state, emit with a damped Rabi oscillation that settles near the master equation's 48.5 photons a second; 2,000 undriven ones, given a π pulse every 100 ms, decay at γ after each. No emitter gives two photons at once: the driven ones' Fano factor is 0.88, below Poisson's 1.</td>
<td width="50%" valign="top"><a href="../assets/gallery/snn-08-stdp.jpg"><img src="../assets/gallery/snn-08-stdp.jpg" alt="A neuron's rate over a minute falling from about 34 Hz to about 16 Hz as its thousand inputs' synapses learn"></a><br><b>A neuron learns from its inputs</b> (Song, Miller and Abbott 2000): a thousand Poisson inputs at 10 Hz reach it through synapses with additive STDP, depression 5 % the stronger. Over a minute the weights wear down and spread (mean 20.5 to 17.5 pA, standard deviation 11.5 to 12.8 pA), and the neuron, first driven at 34 Hz, slows to about 16 Hz.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/snn-09-adaptation.jpg"><img src="../assets/gallery/snn-09-adaptation.jpg" alt="The potential and the adaptation current of one AdEx neuron under a step of current"></a><br><b>Adaptation</b> in one adaptive exponential integrate-and-fire neuron (Brette and Gerstner 2005) under 800 pA from 100 to 500 ms: it fires fast at first, then more slowly, as the adaptation current w steps up by 80.5 pA at each spike and decays between them; after the step w ebbs and the potential sinks below rest before returning.</td>
<td width="50%" valign="top"><a href="../assets/gallery/snn-10-network.jpg"><img src="../assets/gallery/snn-10-network.jpg" alt="Brunel's network drawn: two populations, their projections and self-loops, and the Poisson drive of each"></a><br><b>The network drawn</b> from its specification: the two populations, their four projections (inhibitory ones ending in a dot) and the Poisson drive of each. Every network here is the engine's own JSON specification, with its quantities in units, and runs unchanged from the command line.</td>
</tr>
</table>

## 5. The Complex Atlas

Cell complexes, their invariants and the fields on them, and the generation of spacetime by field theories, from the foundations morphe and physis through the atlas's C++ engine ([ADR 0039](../development/decisions/0039-complexes-symmetry-and-fields.md), [ADR 0040](../development/decisions/0040-the-generation-of-spacetime.md)). Every number in the captions is the engine's own, computed on 23 October 2026 on the development machine; the runs are seeded, so each picture comes back the same.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/complex-01-gauge-torus.jpg"><img src="../assets/gallery/complex-01-gauge-torus.jpg" alt="A U(1) gauge field on a 12 × 12 lattice torus, its links coloured by angle, with the mean plaquette against the exact value"></a><br><b>A gauge field on a lattice torus</b>: U(1) on the 12 × 12 periodic lattice at β = 2, by heat bath and overrelaxation, 400 sweeps after 100. The links are coloured by their angle and the plaquettes by Re U. The mean plaquette, 0.6956 ± 0.0019, agrees with the exact value of two-dimensional Yang–Mills on a torus, 0.69777 (Migdal 1975; Witten 1991). The topological charge is an integer, −1, and the two Polyakov loops along the generators of π₁ vanish within their errors, as the centre symmetry requires.</td>
<td width="50%" valign="top"><a href="../assets/gallery/complex-02-genus-two-net.jpg"><img src="../assets/gallery/complex-02-genus-two-net.jpg" alt="The surface of genus 2 as an octagon glued by a1 b1 a1⁻¹ b1⁻¹ a2 b2 a2⁻¹ b2⁻¹, the loop a1 highlighted"></a><br><b>The surface of genus 2</b> as one octagon glued by its word a₁ b₁ a₁⁻¹ b₁⁻¹ a₂ b₂ a₂⁻¹ b₂⁻¹: one vertex, four edges, one face, χ = −2. Its homology ℤ, ℤ⁴, ℤ and its fundamental group come from morphe's exact computation; the generator a₁ is drawn as its loop, the two sides it glues lit together.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/complex-03-torus-seven-generator.jpg"><img src="../assets/gallery/complex-03-torus-seven-generator.jpg" alt="The seven-vertex torus unfolded into a hexagonal net, with a generator of its first homology drawn"></a><br><b>The seven-vertex torus</b>, the minimal triangulation (Möbius 1886; Császár 1949), unfolded into its net: fourteen triangles in a hexagon whose sides are glued in pairs. A generator of H₁ = ℤ² is drawn in gold. The fundamental group simplifies from fifteen generators to ⟨e14, e18 | e14 e18 e14⁻¹ e18⁻¹⟩.</td>
<td width="50%" valign="top"><a href="../assets/gallery/complex-04-feynman-graphs.jpg"><img src="../assets/gallery/complex-04-feynman-graphs.jpg" alt="The Feynman graphs of the complex matrix model at second order, with the series of Z and log Z in N"></a><br><b>A field theory's Feynman graphs</b>: the matrix model S = tr MM† + λ tr (MM†)² at second order, in the Generation mode. Its 24 Wick contractions fall into 8 graphs, 5 of them connected, each a 3-coloured graph (a ribbon graph) weighted N to its faces. The series are exact: Z = 1 − 2N³λ + (2N⁶ + 9N⁴ + N²)λ² + … and log Z = −2N³λ + (9N⁴ + N²)λ² + …. The planar graphs, which dominate, are ringed in gold.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/complex-05-planar-limit.jpg"><img src="../assets/gallery/complex-05-planar-limit.jpg" alt="The eigenvalue density of the quartic matrix model and its planar free energy with the critical coupling"></a><br><b>The planar limit</b>: at large N only planar graphs survive, and the eigenvalues settle into the density of Brézin, Itzykson, Parisi and Zuber (1978), here at g = 0.02 for V = M²/2 + gM⁴. The planar free energy ends at g_c = −1/48. There the planar surfaces grow without bound: the continuum of two-dimensional quantum gravity, with string susceptibility γ = −1/2. The engine reads −0.4999995 from 400 exact coefficients.</td>
<td width="50%" valign="top"><a href="../assets/gallery/complex-06-coloured-graphs.jpg"><img src="../assets/gallery/complex-06-coloured-graphs.jpg" alt="The connected Feynman graphs of the coloured simplicial tensor model at third order, ordered by power of N and Gurau degree"></a><br><b>Tensor models generate pseudomanifolds</b>: the coloured simplicial model in dimension 3 at third order has 41 connected Feynman graphs, each a 4-coloured graph triangulating a 3-dimensional pseudomanifold. The leading term, (22/3)N¹², sums the melonic graphs of Gurau degree ω = 0: 22 is the Fuss–Catalan number, divided by 3!. Graphs of degree 1 and 2 follow at N¹¹ and N¹⁰.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/complex-07-spin-foam.jpg"><img src="../assets/gallery/complex-07-spin-foam.jpg" alt="A spin foam of Boulatov's group field theory with spins on its faces and one vertex opened onto its spin network and quantum tetrahedron"></a><br><b>A spin foam, vertex by vertex</b>: a Feynman graph of Boulatov's group field theory becomes the 2-complex of a triangulated 3-sphere. Its spins are sampled at r = 5 with weight |A|, its faces coloured by spin. Vertex v₀ is opened: its boundary spin network (the tetrahedral graph and its six spins) and its quantum tetrahedron, edges j + ½, volume 0.1136. Its quantum 6j symbol is −0.618 (−1/φ), against the Ponzano–Regge asymptotic −0.479. Summed over all spins, the amplitudes give the Turaev–Viro invariant 0.138197 = w⁻², that of S³.</td>
<td width="50%" valign="top"><a href="../assets/gallery/complex-08-condensate-bounce.jpg"><img src="../assets/gallery/complex-08-condensate-bounce.jpg" alt="The volume of a group-field-theory condensate bouncing in relational time, and its effective Friedmann equation"></a><br><b>A condensate's universe bounces</b>: many quanta of a group field theory in one state, a mean field σ_j(φ) for spin ½ in the relational time of a massless scalar (Oriti, Sindoni and Wilson-Ewing 2016). Far from φ = 0 its volume follows classical FLRW, V ∝ exp(±√(12πG) φ), dashed. Where the classical volume would vanish, it bounces at V = 0.11516, when the matter density reaches ρ_c = 37.699. Right, the effective Friedmann equation: classical 4πG/3 at low density, zero at ρ_c.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/complex-09-random-quadrangulation.jpg"><img src="../assets/gallery/complex-09-random-quadrangulation.jpg" alt="A random planar quadrangulation of 400 faces, with its spectral and Hausdorff dimensions"></a><br><b>The continuum of the planar limit</b>: a uniform random planar quadrangulation of 400 faces, drawn by the Cori–Vauquelin–Schaeffer bijection (Le Gall 2013; Miermont 2013). As the size grows, these converge to the Brownian map, of spectral dimension 2 and Hausdorff dimension 4. At this size the plateaus read d_s ≈ 2.39 and d_H ≈ 2.54: distances grow only as n^{1/4}, so d_H approaches 4 slowly.</td>
<td></td>
</tr>
</table>

## 6. The History Complex

Histories built into 2-complexes, from the history domain's canons through the application's C++ engine ([ADR 0041](../development/decisions/0041-the-history-domain.md), [the theory note](../domains/history/theory/the-history-complex.md)). The canons are seeds, drafted from general knowledge by a language model and not yet checked against their sources; the pictures show the method, not settled history. Every number in the captions is the engine's own, computed on 24 October 2026 on the development machine; the sampling is seeded, so each picture comes back the same.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/history-01-foam-europe.jpg"><img src="../assets/gallery/history-01-foam-europe.jpg" alt="Europe 1785–1828 as a foam of lives and ties rising through time, cut at 15 November 1814"></a><br><b>A history as a foam</b>: Europe, 1785–1828, time rising. Each of its 33 beings is a thread, coloured by discipline. Each of its 92 occasions is a knot where the threads of those present meet. Each tie, between two of its meetings, is a film: a lens, a 2-cell of the history complex, here of 92 vertices, 217 edges and 163 lenses. The cut at 15 November 1814, in the Congress of Vienna, is the network of that moment, the boundary of the history up to then. Fitted to the record, persistence is tanh β = 0.60 and balance tanh β_Δ = 0.83, and the complex holds 66 independent spin foams.</td>
<td width="50%" valign="top"><a href="../assets/gallery/history-02-congress-opened.jpg"><img src="../assets/gallery/history-02-congress-opened.jpg" alt="The Congress of Vienna opened into its presences, with the rungs of the ties and their frustrated triangles, on a guided tour"></a><br><b>The Congress, opened</b>, on step 5 of the canon's tour, the Saxon crisis of November 1814. Opened, each occasion becomes the presences around it, joined by the rungs of its ties (gold positive, violet negative) and their triangles: the refined complex K̂, where the signs live. The triangle of Alexander I, Frederick William III and Metternich is frustrated, its three signs multiplying to −1, and so is that of Frederick William, Metternich and Talleyrand. The secret treaty of 3 January 1815 resolves them, at the tour's next step.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/history-03-vienna-spin.jpg"><img src="../assets/gallery/history-03-vienna-spin.jpg" alt="Vienna 1890–1938 as a foam, its lenses bright where they are likeliest in a spin foam, in the time of events"></a><br><b>Vienna, 1890–1938, by spin</b>: 50 beings, 120 occasions, 88 ties. The lenses glow where they are likeliest to lie in a spin foam of the fitted theory, P(f ∈ S) = t(⟨h_f⟩ − t)/(1 − t²); the spin j_f ∈ {0, 1} of a cell says whether a change there closes up with others into a surface. Time is the time of events, so a crowded decade takes the height it needs. The foams gather round the Vienna Circle in the late 1920s and round Kraus, Loos, Klimt and Kokoschka before the war; 48 are independent.</td>
<td width="50%" valign="top"><a href="../assets/gallery/history-04-italy-loom.jpg"><img src="../assets/gallery/history-04-italy-loom.jpg" alt="The loom of Florence and Rome 1401–1564, focused on the tie of Pope Julius II and Michelangelo"></a><br><b>The loom of Florence and Rome, 1401–1564</b>: each being a lane, grouped by discipline; each tie a band between its two lanes, hatched where negative. Julius II and Michelangelo are in focus: five lenses from March 1505 to the pope's death in February 1513, and two flips. The refused audience of 1506 sends Michelangelo back to Florence, and the bronze commissioned at Bologna that year reconciles them. The sign at Julius's death is not attested; it is carried, with expectation 0.74.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/history-05-moment-vienna.jpg"><img src="../assets/gallery/history-05-moment-vienna.jpg" alt="The network of Vienna at the end of 1934, with its frustrated triangles and the frustration year by year"></a><br><b>The moment</b>, Vienna at the end of 1934: the beings and ties alive at one date, the spin network on the boundary of the history up to then. A link is solid where its tie was last attested positive, dashed where negative, and fades with the meetings since. Of five triangles, two are frustrated as last attested. The reconstruction infers every unattested sign from all the others at once and finds 3.21, between 2 and 4 in nine draws of ten: Schlick, Popper and the Vienna Circle; Carnap, Popper and the Circle. Beneath, the frustration year by year.</td>
<td width="50%" valign="top"><a href="../assets/gallery/history-06-complexes.jpg"><img src="../assets/gallery/history-06-complexes.jpg" alt="The four complexes of the Vienna record with their homology, and the persistent homology of the history in time"></a><br><b>One record, four complexes</b>, for Vienna. The history complex K (H₁ = ℤ²⁰, H₂ = ℤ³⁴). Its refinement K̂, opened at each occasion, which carries the signs: its 48 independent ℤ/2 2-cycles are the spin foams. K³, with 25 closed shells filled by 3-cells (H₃ = ℤ⁴). Dowker's complex of who met whom, with Atkin's Q-vector (1, 25, 18, 13, 7, 2, 1). Beneath, persistent homology in time over ℤ/2, from morphe: 21 circles of encounters close and one is filled, by a meeting of Gödel and Carnap; 34 shells form.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/history-07-readings-foam.jpg"><img src="../assets/gallery/history-07-readings-foam.jpg" alt="The memory of each tie of Europe 1785–1828 across its life as a Wilson loop, beside the cells likeliest in a spin foam"></a><br><b>The memory of a tie</b>: a Wilson loop round the ribbon of each tie, ⟨u_first u_last⟩ in the fitted theory, against tanh^k β, an isolated tie's over the same k lenses (the marks). Alexander I and Frederick William III keep 0.26 of their sign across ten lenses, where an isolated tie would keep 0.003; Metternich and Alexander keep 0.84 across six. The triangles a tie belongs to carry its memory: balance as coherence. Left, the likeliest cell of each occasion. No cell exceeds t/(1 + t) = 0.45, the bound that the triangles of the great congresses reach, their balance all but certain.</td>
<td width="50%" valign="top"><a href="../assets/gallery/history-08-integrated.jpg"><img src="../assets/gallery/history-08-integrated.jpg" alt="Six canons joined into one history, from Athens to Vienna, glued only where they share a being"></a><br><b>All canons, joined</b>: Athens, Florence and Rome, the Scientific Revolution, Europe 1785–1828, the European alliances and Vienna, in the time of events, so that the empty centuries shrink to nothing. 221 beings, 584 occasions and 398 ties make a complex of 584 vertices, 1521 edges and 1089 lenses, in five components: the alliances and Vienna are glued by Franz Joseph and Austria-Hungary, and the others stand apart until a being crosses between them. Canons share a being only where they agree who it is, by Wikidata item or by name. Alexander the Great and Alexander I of Russia, both <code>alexander</code> in their canons, stay two. The fitted theory has 267 independent foams.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/history-09-power-vienna.jpg"><img src="../assets/gallery/history-09-power-vienna.jpg" alt="The power of each being of Vienna 1890–1938 over the reconstruction, beside the SU(2) kinematics of its lives"></a><br><b>Power over the reconstruction</b>, in Vienna: the divergence, in nats, of the reconstruction without a being's ties from the reconstruction with them, over the 52 signs the record does not attest. Balance itself weighs 7.12 nats; the Vienna Circle 2.09, Wittgenstein 1.25, and Carnap, Loos and Schoenberg about 0.5. It is a property of the fitted model, not a claim about what history would have done. Right, SU(2) kinematics: of 245 stretches of lives that carry ties, 83 could hold them together at spin ½, in dim Inv(V_½^⊗n) ways, a Catalan number.</td>
<td width="50%" valign="top"><a href="../assets/gallery/history-10-science-1676.jpg"><img src="../assets/gallery/history-10-science-1676.jpg" alt="The Scientific Revolution as a foam, cut at the end of 1676 with the Epistola posterior opened, on a guided tour"></a><br><b>The Scientific Revolution, 1543–1727</b>, on step 5 of its tour: cut at the end of 1676, the occasion of Newton's Epistola posterior opened. Newton's two letters for Leibniz pass through Oldenburg while Newton is at odds with the Society after Hooke's critique and Huygens's objections. Of the moment's 16 triangles, 5 are frustrated, and the reconstruction finds between 5 and 7: the frustration of the canon peaks here. Its dates are written as their sources wrote them, England's in Old Style.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/history-11-athens-loom.jpg"><img src="../assets/gallery/history-11-athens-loom.jpg" alt="The loom of Athens, 470–322 BC, focused on the tie of Alcibiades and the city, with its three flips"></a><br><b>Athens on the loom</b>, 470–322 BC, its years in the Julian calendar. Alcibiades and the city: elected general in 420, recalled from Sicily in 415, returned in triumph in 407, removed after Notium in 406. Four lenses, three flips. In this canon the ties of the city with its men flip more often than not, 13 times in 25 lenses, so their persistence is negative (tanh β = −0.04): a tie without memory, and a signed foam. A reader's dates are read as historians read them, Julian before 1582, so that the canon's years end where the reader's do.</td>
<td width="50%" valign="top"><a href="../assets/gallery/history-12-record-science.jpg"><img src="../assets/gallery/history-12-record-science.jpg" alt="The record of the Scientific Revolution: each occasion with its date, place, beings present, sources, confidence and provenance"></a><br><b>The record</b> behind every picture: assertions, not facts. Each occasion of the Scientific Revolution has its date as its source writes it, its place, the beings present with their roles, the sources it is to be checked against, a confidence, and who drafted and who checked it. Here every line was drafted by a language model and none is yet checked. The codebook fixes the vocabulary, and the domain's checks read every canon against it. The beings can be checked against Wikidata from this view.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/history-13-field-vienna.jpg"><img src="../assets/gallery/history-13-field-vienna.jpg" alt="Vienna 1890–1938 read as one Feynman graph of a group field theory: its counts, the ranks of its field and its interaction vertices"></a><br><b>The history as a Feynman graph</b>: Vienna, 1890–1938, in the Field view, read as one Feynman graph of a group field theory over ℤ₂ ([ADR 0042](../development/decisions/0042-the-history-as-a-field-theory.md)). Its 120 occasions are the interaction vertices, its 272 segments of lives the propagators, the 568 ties carried along them the strands, and its 167 lenses the faces the strands close. Eliminating the deltas of the Feynman rules leaves one free variable for each lens, so the graph's amplitude is 2^(F + E) times the weight of the spin foam. The field has ranks 0 to 7, one argument for each tie a life carries. Up to isomorphism there are 110 kinds of vertex among the 120 occasions, 101 of them occurring once: read literally, the action has almost as many couplings as the history has occasions.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 7. The Genome Workbench

Genomes drawn and computed with, through the application's C++ engine on the genomics and evolution domains ([ADR 0043](../development/decisions/0043-the-genome-infrastructure.md), [ADR 0045](../development/decisions/0045-the-genome-workbench.md)).

- The genomes are RefSeq's, fetched by the recipe.
- The reads, diploids and genomes marked simulated come from the domain's simulators, which keep their truth, so that every estimate can be read against it.
- Every number in the captions is the engine's own, computed on 24 October 2026 on the development machine.
- The simulations are seeded, so each picture comes back the same.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/genome-01-ecoli-origin.jpg"><img src="../assets/gallery/genome-01-ecoli-origin.jpg" alt="Escherichia coli K-12 on the circle, with the strip opened on 40 kb around its origin of replication and the genes predicted from the sequence alone"></a><br><b>A genome in the round</b>: <i>Escherichia coli</i> K-12 MG1655, 4,641,652 bp. The circle carries its 4,426 genes by strand, GC against its mean, the GC skew, and inside them the cumulative skew. The skew's minimum at 3,925,598 and maximum at 1,552,390 mark the origin and the terminus of replication (Lobry 1996). The strip is opened on 40 kb around the origin, with three tracks: the record's features; the open reading frames of the six frames; and the genes predicted from the sequence alone. The prediction uses periodic Markov chains of coding trained on the genome itself. It gives 3,865 genes: they find 87.9% of the 4,297 annotated CDSs, and 97.5% of them are in the record. Each track is a chip in the colours it is drawn in.</td>
<td width="50%" valign="top"><a href="../assets/gallery/genome-02-wavefronts.jpg"><img src="../assets/gallery/genome-02-wavefronts.jpg" alt="Two reads of one place aligned by the wavefront algorithm, its fronts drawn over the field of the edit graph"></a><br><b>An alignment as a path</b>: two reads of one place, 48 bases each, aligned end to end by the wavefront algorithm (Marco-Sola et al. 2021). Each front joins the furthest cells that paths of one penalty reach on each diagonal, from penalty 0 to the optimum, 28. Under match +2, mismatch −4 and gaps 4 + 2·L, that is a score of 68. The fronts compute 225 offsets where the full matrix, drawn faintly beneath them, has 2,304 cells, and the path they find is Gotoh's optimum. The seven schedules are cards, each one an order of the same sum over the edit graph: the full matrix, linear space, a band, wavefronts from one end or from both, bit vectors, and vector lanes.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/genome-03-backward-search.jpg"><img src="../assets/gallery/genome-03-backward-search.jpg" alt="The rotations of mississippi sorted, its Burrows–Wheeler transform, and the pattern ssi searched backwards step by step"></a><br><b>A word, indexed</b>: <i>mississippi</i>. Its 12 rotations are sorted into the suffix array, with the longest common prefix of neighbours. The Burrows–Wheeler transform, ipssm$pissii, is the last column, in 9 runs. The word's 53 distinct substrings are n(n + 1)/2 − Σ LCP. The pattern <i>ssi</i> is searched backwards a letter at a time (Ferragina and Manzini 2000). Each step narrows the interval of rows by C(c) + occ(c, i), ending at rows [10, 12): 2 occurrences. Beneath, the word's Lyndon factors m · iss · iss · ipp · i, and the text read back from the transform. For a genome, the same view counts and places patterns in its FMD-index, and finds the super-maximal exact matches of a read.</td>
<td width="50%" valign="top"><a href="../assets/gallery/genome-04-diploid-called.jpg"><img src="../assets/gallery/genome-04-diploid-called.jpg" alt="A diploid made from phage lambda, read at 30 times, mapped and called, its calls against the truth"></a><br><b>A diploid, read and called</b>. An individual is made from phage lambda, with an SNV every kilobase and an indel every ten. It is read as 9,701 short reads of 150 bases at 30×, and every read is mapped to where it came from. Its variants are called by genotype likelihoods. All 41 variants made are called, none falsely, each with the right genotype: 39 SNVs, an insertion and a deletion, judged in their canonical form (Tan, Abecasis and Kang 2015). The time went to simulating the reads (246 ms), the index, mapping (107 ms) and calling (61 ms). Below the picture, two further panels: the stretch around each call, read by read; and the accuracy of mapping by mapping quality, computed as a job across the workers.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/genome-05-assembly.jpg"><img src="../assets/gallery/genome-05-assembly.jpg" alt="The k-mer spectrum of simulated reads with its error cut and peak, and the contigs of the assembly"></a><br><b>A genome rebuilt from its reads</b>. A simulated genome of 30.0 kb with two repeats is read at 30× with 0.5% errors, and the reads are counted in 31-mers. The spectrum separates the errors' k-mers, cut at 5, from the genome's, which peak at 20, the coverage in k-mers. The genome's size read from the spectrum is 29.9 kb. The de Bruijn graph of the solid k-mers is cleaned step by step of tips, bubbles and weak links. It leaves 14 contigs, N50 3,471 bp, the largest 13.5 kb, covering 90.1% of the genome; contigs end where a repeat longer than k makes the graph branch. Below the picture, the Eulerian trails of a text, counted by the BEST theorem.</td>
<td width="50%" valign="top"><a href="../assets/gallery/genome-06-primate-tree.jpg"><img src="../assets/gallery/genome-06-primate-tree.jpg" alt="The tree of cytochrome b of ten primates by maximum likelihood with bootstrap support, beside its distance matrix"></a><br><b>Ten primates on their tree</b>. The cytochrome b gene of each of ten mitochondrial genomes is read from its record and aligned progressively: 1,141 columns, 465 variable, 312 parsimony-informative. The genes are placed on a tree by maximum likelihood under HKY85 with four Γ rates: κ 14.7, α 0.291, log-likelihood −4,964.485. The tree's branches are supported by 100 bootstrap replicates, run on eight threads. The great apes, the gibbon and the Old World monkeys fall apart as they should. Beside the tree are the corrected distances, in its order. The genomes are chosen as chips, and a GenBank file of one's own joins them.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/genome-07-toolbox-alignment.jpg"><img src="../assets/gallery/genome-07-toolbox-alignment.jpg" alt="The Toolbox's multiple alignment of the cytochrome b proteins of five primates, with its consensus and conservation"></a><br><b>The Toolbox</b>: every instrument for one's own sequences and files, grouped by subject, each a form built from the tool's declared inputs. Here is its multiple alignment, run on its example: the cytochrome b proteins of human, chimpanzee, gorilla, orangutan and gibbon, read from RefSeq. They are aligned progressively along a guide tree (Edgar 2004), into 380 columns, 80.3% of them alike in all five, with the consensus and Clustal's marks of conservation. Each result can be saved, or kept in Your data for the next tool. The tools used lately stand at the top of the list.</td>
<td width="50%" valign="top"><a href="../assets/gallery/genome-08-toolbox-tree.jpg"><img src="../assets/gallery/genome-08-toolbox-tree.jpg" alt="The Toolbox's tree of five primates' cytochrome b genes by maximum likelihood with the bootstrap"></a><br><b>A tree from sequences of one's own</b>. The five cytochrome b genes (5,705 bases) are pasted, or given as a FASTA file. They are aligned and placed on a tree by maximum likelihood under HKY85 + Γ, with 100 bootstrap replicates: 1,141 columns, 341 variable, log-likelihood −3,334.75, κ 20.5, α 0.208. Human and chimpanzee join first, with support 99, then the gorilla, with 97. The form is the tool's schema: a choice of tree, a model, a switch for the rates and a number of replicates.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/genome-09-palette.jpg"><img src="../assets/gallery/genome-09-palette.jpg" alt="The command palette over Your data, finding the views and tools of alignment"></a><br><b>Finding anything</b>: the command palette (Ctrl K), open over Your data. One box finds the views, the tools, the genomes, one's files and the commands. It also reads what is typed where it can: a range as a stretch of the genome, a word of DNA as a motif to find on both strands, and a name as a gene. Behind it are the files dropped on the page: FASTA, FASTQ, GenBank, VCF, Newick or SAM, plain or gzipped. Each is recognised by its content and summarised, then opened as a genome or handed to the tools that take its kind. The files here are simulated reads, transcripts and a population's variants, made by the domain's simulators to test the tools.</td>
<td width="50%" valign="top"><a href="../assets/gallery/genome-10-engine.jpg"><img src="../assets/gallery/genome-10-engine.jpg" alt="The Engine view: the engine's build, the processor and its vector lanes, the workers, and the operations by part"></a><br><b>The engine</b>. Its build is current, compiled with g++ for this processor (AVX-512, 64-byte vector lanes). Two workers are kept alive by the server, each with a pool of eight threads, beside the recipe. The engine's 60 operations are grouped by the part of the work they serve, the Toolbox's among them. Below the picture are three measurements: a job cut into shards across the workers, on a timeline; the speed-up by threads; and the browser's GPU scoring alignments against the CPU's three schedules. Workers on other machines join by a command written once.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/genome-11-night.jpg"><img src="../assets/gallery/genome-11-night.jpg" alt="Phage lambda on the circle and the strip, by night"></a><br><b>By night</b>: phage lambda, 48,502 bp, linear, its two ends meeting at the top of the circle, with 192 features, 73 of them CDSs. The workbench's colours are tokens: mulberry on blush paper by day, and on plum by night, with the bases in softened conventional colours. Outside bacterial chromosomes, the extremes of the cumulative skew need not mark replication, and the card says so.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 8. The Economy Atlas

Value carried between places and through time, through the application's C++ engine on the economics domain ([ADR 0044](../development/decisions/0044-value-in-space-and-time.md), [ADR 0046](../development/decisions/0046-the-economy-atlas-data-and-plugins.md), [the theory note](../domains/economics/theory/value-in-space-and-time.md)), and its toolbox of quantitative economics on the foundations tyche and nomos ([ADR 0056](../development/decisions/0056-nomos-and-a-toolbox-of-quantitative-economics.md)), in porcelain and gold ([ADR 0068](../development/decisions/0068-the-economy-atlas-as-a-scholarly-instrument.md)), by day and by night.

- The trade is the OECD's Balanced International Merchandise Trade Statistics, adjusted for re-exports; the exchange rates and the euro's deposit facility rate are the ECB's, and the other policy rates the BIS's. The towns of the tenth picture, and their flows, are invented. The indicators of the last are the World Bank's World Development Indicators.
- Every number in the captions is the engine's own, or a plug-in's, computed on 24 October 2026 on the development machine; the toolbox's, on 4 November 2026, when the pictures were taken again in the instrument's palette.
- Nothing is sampled: each picture comes back the same from its link.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-01-world-2024.jpg"><img src="../assets/gallery/economy-01-world-2024.jpg" alt="The world's trade in goods in 2024 on an Equal Earth map, countries coloured by their attraction, the largest net flows as arcs, the strip of years beneath"></a><br><b>The world's trade, 2024</b>: 199 economies and 22.78 tn $ of exports of goods (the OECD's balanced statistics, adjusted for re-exports). 67.7% is reciprocal exchange, what two economies send each other both ways. The rest, one net flow for each of 15,754 pairs, is decomposed on the 394 spherical Delaunay triangles of the economies' places, each link conducting its gross trade. Countries are coloured by their attraction α, a share of gross trade, from sky blue (value sent out) to rose (value drawn in): the exporters of oil, gas and ores send most (Angola −0.75, Qatar −0.67, Russia −0.55). The arcs are the 150 largest net flows, each in the colour of its largest part, indigo where the balances drive it and gold where it circulates through distant links. The balances drive 42.3% of the net flows' energy; 56.4% circulates through distant links and 1.3% round the triangles. The strip beneath gives the same shares for every year from 2010.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-02-circulation-2024.jpg"><img src="../assets/gallery/economy-02-circulation-2024.jpg" alt="The circulating part of the largest net flows of 2024, as arcs on the map"></a><br><b>What circulates</b>: the same year, the arcs now the circulating part of each net flow, what no balance explains, value that comes back round a loop. Most of it runs between the industrial centres of the three continents and through the long links to South America and Australia. Round the triangles of neighbours, the largest eddy runs Korea → Chinese Taipei → China → Korea, 26.2 bn $, and Belgium, Germany and the Netherlands turn 11.8 bn $.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-03-united-states.jpg"><img src="../assets/gallery/economy-03-united-states.jpg" alt="The United States in 2024, its net flows drawn and its card open"></a><br><b>The United States, 2024</b>: 1.92 tn $ of exports, 3.18 tn $ of imports, a net inflow of 1.26 tn $. Its attraction is +0.04, near the world's middle: value is driven to it less by its own pull than by its partners' push. From China come 306.7 bn $ net, of which 279.2 bn $ is driven, the two economies' gross trade times their difference in attraction, 0.465, and 27.5 bn $ circulates. Of the parts of the flow from Mexico, 215 bn $, half circulate.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-04-china.jpg"><img src="../assets/gallery/economy-04-china.jpg" alt="China in 2024 by night, its net flows drawn and its card open with the driven and circulating share of each"></a><br><b>China, 2024, by night</b>: 3.42 tn $ of exports, 2.24 tn $ of imports, 1.19 tn $ sent out net. Its attraction, −0.43, is the lowest of the large economies (Germany's is −0.26). Its net flows run out to the United States, Hong Kong, India and Mexico. Beside each, its card draws the share of it driven (indigo) and circulating (gold). Of what comes to it from Chinese Taipei (101 bn $) and Australia (55 bn $), 84% and 89% of the parts circulate: China's balance does not explain them. The night is the reader's choice.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-05-driven-2010.jpg"><img src="../assets/gallery/economy-05-driven-2010.jpg" alt="The driven part of the largest net flows of 2010, as arcs on the map"></a><br><b>The driven part, 2010</b>: 14.50 tn $ of exports, 68.4% of them reciprocal. The arcs show only what the balances drive, 39.3% of the net flows' energy that year, against 42.3% in 2024. Panama, Lebanon, the Dominican Republic and Greece drew most among the economies trading over 20 bn $; Qatar (−0.80), Kuwait, Angola and Saudi Arabia sent most. Panama leads in most years, and Liberia lately: ships built abroad for owners registered under their flags are recorded as goods exported to them.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-06-currencies.jpg"><img src="../assets/gallery/economy-06-currencies.jpg" alt="Twenty currencies against the euro, 2015 to 2026: the curvature of every monthly lens, and its sum in time, the Mexican peso drawn out"></a><br><b>Twenty currencies in spacetime</b>, January 2015 to June 2026. Each is held month by month at its central bank's policy rate, the euro at the ECB's deposit facility rate, and exchanged with the euro at the month's average rate: 2,760 presences, 5,362 holdings and exchanges, 2,603 lenses. Each cell is a lens's curvature, the euro's excess return over a currency in a month, the departure from uncovered interest parity, from sky blue to rose. The policy rates remove only 2.4% of the curvature the exchange rates alone would make (2.15% against 2.17% a month). The lines sum it in time. The Mexican peso is drawn out: its rate averaged 7.0% against the euro's 0.7%, and though it fell from 17.08 to 20.01 per euro, holding it beat holding euros by 4.7% a year, a factor of 1.72 over the span.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-07-production-cycle.jpg"><img src="../assets/gallery/economy-07-production-cycle.jpg" alt="Three sectors delivering round a cycle, with their Leontief model and the circulation of their deliveries"></a><br><b>Production as a circular flow</b>: three sectors, agriculture feeding industry, industry equipping services, services serving agriculture, and agriculture also feeding services directly. The Leontief model solves the table: it is productive, and a unit of final demand for industry calls for 1.81 units of output in all. Of the deliveries, 62.4% are exchanged both ways. Of the net deliveries' energy, 78.3% circulates round the cycle and 21.7% is driven: production runs round its own loop.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-08-five-positions.jpg"><img src="../assets/gallery/economy-08-five-positions.jpg" alt="The paper's network of five positions and six legs, its two chords' holonomies and the potential of its tree"></a><br><b>The invariants of a network</b>: the five positions and six legs of the user's paper on loop deficits. A spanning tree from r leaves two chords, whose cycles carry the holonomies λ = 0.975 and 1.0725: value carried round the first loses 2.5% (a deficit δ = 0.0253), round the second gains 7.25% (δ = −0.0700). Every re-description of value at the positions changes the transports, but not these two numbers; beside them, the potential of the tree.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-09-gravity.jpg"><img src="../assets/gallery/economy-09-gravity.jpg" alt="The gravity plug-in's layers by night: economies coloured by how far their exports lie above the gravity line, the flows furthest above it as rose arcs"></a><br><b>A plug-in: the gravity equation</b>, a Python script in the atlas's plugins/, run from its card on the map of 2024. Tinbergen's equation, ln F = c + a ln X + b ln M − d ln D, is fitted by least squares over 16,866 flows: a = 0.802 ± 0.006, b = 0.802 ± 0.006 and a distance elasticity d = 0.988 ± 0.014, near the literature's usual 1, with R² = 0.63. Its results became layers. The economies are coloured by how far their exports lie above or below the line, China +1.70 and the United States +1.04, Mexico −0.78. The rose arcs are the flows furthest above it: Mexico → United States (495 bn $, 16 times the prediction), China → United States (454 bn $, 24 times), Canada → United States (413 bn $). Its table and notes are in the panel. The same contract runs C++, which may use the economics domain itself.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-10-your-towns.jpg"><img src="../assets/gallery/economy-10-your-towns.jpg" alt="Eight invented towns on the North Sea and the Baltic, given as CSV, decomposed on their own triangles with their eddies"></a><br><b>Data of one's own</b>: eight towns on the North Sea and the Baltic, and their flows in 2024 and 2025, given as two CSV files through + your data. Every number is invented, to try the formats (the atlas's examples/). The map fits their region, draws them as circles by their flows, and decomposes their flows as it does the world's. Of 3,215 (units of the data) in 2025, 72.5% is exchanged both ways. Of the net flows' energy, 78.5% turns round their 10 triangles, the rose eddies, and 21.5% is driven, from Eldsund (−0.17) to Marrowby (+0.33). With no long link across a hole, nothing circulates globally.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-11-gravity-ppml.jpg"><img src="../assets/gallery/economy-11-gravity-ppml.jpg" alt="The toolbox's gravity of trade for 2024 by PPML with exporter and importer effects: the distance elasticity, the flows against the model, and the effects ready for the map"></a><br><b>The toolbox: the gravity of trade</b>, 2024, by Poisson pseudo-maximum likelihood with exporter and importer effects (nomos), over all 39,402 ordered pairs of economies, the 11,164 that do not trade among them. The distance elasticity is −0.943 ± 0.030 (errors clustered by pair), near the literature's −0.9; least squares on the logarithms of the 26,573 positive flows, with sizes, gives −1.463 ± 0.018, the overstatement Santos Silva and Tenreyro (2006) found when the zeros are dropped and the errors are heteroskedastic. The flows lie along the model's diagonal (the squared correlation of flows and fit is 0.865). The effects, what each economy sends and draws beyond its distances, go to the map as layers.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-12-convergence.jpg"><img src="../assets/gallery/economy-12-convergence.jpg" alt="The toolbox's convergence of incomes, 2000 to 2019: growth against the initial level with its line, and the spread of log incomes year by year"></a><br><b>The toolbox: the convergence of incomes</b>, 2000–2019, on the World Bank's GDP per head (current US dollars) of 202 economies. Growth a year falls with the initial level: β = −0.0079 ± 0.0010 (HC1, p ≈ 8 × 10⁻¹⁴), an implied speed of 0.85% a year and a half-life of 81 years: unconditional convergence, slow. The spread of log incomes across the same economies (σ-convergence) rose to 1.65 in 2004 and fell to 1.46 by 2015. China grew fastest, 12.5% a year in dollars, then Moldova, Mongolia, Ghana and Vietnam; Venezuela shrank by 3.4% a year. The growth of each economy goes to the map as a layer.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-13-life-expectancy.jpg"><img src="../assets/gallery/economy-13-life-expectancy.jpg" alt="The map of 2022 coloured by life expectancy at birth, India's card open with its trade and its life expectancy over the years"></a><br><b>The map coloured by an indicator</b>: the economies of 2022 by the World Bank's life expectancy at birth, from light gold to amber between its 2nd and 98th percentiles, 57.2 and 83.6 years. The Central African Republic's 18.8 years in the World Bank's file, an outlier, is clamped rather than allowed to wash the rest into one end. India is found by its name: its card gives its trade over the years, imports of 684 bn $ against exports of 455 bn $ in 2022, and beneath, its life expectancy, rising from 62.7 years in 2000 to 70.7 in 2019, falling to 67.3 in 2021 in the pandemic, and back to 71.7.</td>
</tr>
</table>

### 8.1 Perception and Decision

The Decisions view ([ADR 0074](../development/decisions/0074-perception-and-decision-in-the-economy-atlas.md)) reads the regime of every economy from its growth and draws the decisions taken on that belief, by tyche's hidden Markov models and POMDPs and nomos's agents.

- The growth is the World Bank's growth of real GDP (NY.GDP.MKTP.KD.ZG, CC BY 4.0), 1961–2024.
- What support and restraint do, and what a year is worth, are the view's declared assumptions, at their defaults here.
- Every number in the captions is the engine's own, computed on 5 November 2026 on the development machine. POMCP and the agents draw by keyed streams, so each picture comes back the same from its link.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-14-regimes.jpg"><img src="../assets/gallery/economy-14-regimes.jpg" alt="The United States' growth of real GDP, 1961 to 2024, its regimes and its chance of contraction, filtered and smoothed; the regimes fitted to every economy at once, and the world's contractions year by year"></a><br><b>The regimes of growth</b>: the United States' growth of real GDP, 1961–2024 (the World Bank), each year coloured by its regime, and its chance of contraction, filtered from the years so far (solid) and smoothed from the whole record (dashed). The chance rises to 0.52 in 1982, 0.88 in 2009 and 0.67 in 2020. One hidden Markov model (tyche) is fitted to 212 economies and 11,208 years at once, each economy in its own deviations σ from its median growth, with one σ for the three regimes. Contraction lies at −3.86σ, normal growth at 0.01σ and a boom at 3.39σ; they last 1.5, 22.2 and 1.8 years on average. Beneath, the world's contractions: 18 % of the economies were more likely than not in contraction in 2009, and 41 % in 2020.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-15-contraction-2009.jpg"><img src="../assets/gallery/economy-15-contraction-2009.jpg" alt="The map of the world coloured by each economy's chance of contraction in 2009"></a><br><b>The chance of contraction in 2009, on the map</b>: each economy's filtered chance, from light gold to amber, the arcs of trade switched off. North America, Europe, the Russian Federation, Japan and southern Africa were among the likeliest to be in contraction. The places are named by the data library's policy, and the areas in dispute are hatched in no country's colour.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-16-policy-over-beliefs.jpg"><img src="../assets/gallery/economy-16-policy-over-beliefs.jpg" alt="The simplex of beliefs coloured by the action of the solved POMDP, the United States' beliefs year by year over it, HSVI's bounds closing, the action on each year's belief, the value along an edge against the bounds from the states, and the declared assumptions"></a><br><b>A policymaker's policy over beliefs</b>: each point of the triangle is a belief about the regime, coloured by the action of the POMDP solved by HSVI. Near certainty of contraction it supports (blue), near certainty of a boom it restrains (amber), and between it waits. The dots are the United States' beliefs after each year; in 1982, 2009 and 2020 they lie near the corner of contraction, and the stripe beneath shows support in those years. HSVI closes its interval on the value at an even belief to 4.731…4.751 in 12 trials, its lower bound five plans. Along the edge from contraction to normal growth, the bounds from the states (QMDP, the fast informed bound) lie just above HSVI's, and the blind policies' below. What support and restraint do, and what a year is worth, are declared and editable.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-17-pomcp.jpg"><img src="../assets/gallery/economy-17-pomcp.jpg" alt="POMCP's action values at the United States' belief after 2009 against the number of simulations, beside HSVI's intervals"></a><br><b>Planning online</b>: POMCP, Monte Carlo tree search from particles, at the United States' belief after 2009 (29 % contraction, 58 % normal growth, 13 % boom). Its action values are drawn against the number of simulations, from 30 to 30,000. By the end it chooses support, as HSVI does. Its values, 4.98, 5.13 and 4.72, approach HSVI's intervals (5.48–5.51, 5.57–5.59, 5.16–5.18) from below, since its leaf is the value of the best blind policy.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-18-fund-2020.jpg"><img src="../assets/gallery/economy-18-fund-2020.jpg" alt="A fund's support among 209 economies after 2020 under a budget of 20: the economies chosen with their falls, and the Lagrangian bound against its multiplier"></a><br><b>A fund under a budget, 2020</b>: every economy with a record in 2020 (209) is one POMDP of the same model, from its own belief, and the budget joins them. The Lagrangian bound relaxes the budget into a price λ and is least at λ = 0.1197: 1,376.4, against 1,321.9 for waiting everywhere. 42 economies were as sure of contraction as the model can be, and it cannot tell them apart. Among equal gains the budget of 20 therefore goes to the deepest falls in each economy's own deviations, a declared rule: Curaçao (−18.4 %, −11.2σ) first, then Mauritius, Montenegro and Kosovo (UNSCR 1244).</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-19-fund-on-the-map.jpg"><img src="../assets/gallery/economy-19-fund-on-the-map.jpg" alt="The map coloured by the fund's support after 2020: the twenty economies chosen"></a><br><b>The fund's choice on the map</b>: the 20 economies supported after 2020, in amber, among them Spain, the United Kingdom, Bolivia, Venezuela, Panama, the Philippines and Sri Lanka. The choice is a layer of the map like a tool's.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-20-budget.jpg"><img src="../assets/gallery/economy-20-budget.jpg" alt="The plans for each price of support, the budget's two plans and their mixture on the dual bound, for the United States after 2009"></a><br><b>A budget on support itself</b>: the United States after 2009, with at most one expected discounted year of support. Each point is the best plan when a year of support is priced at λ, a finite-state controller whose welfare and support are computed exactly. The budget binds at λ = 0.0878, between two plans spending 0.965 and 1.92 years. Drawing the more generous with chance 3.7 % at the start spends the budget exactly, and its welfare, 5.481, equals the dual bound. Without the budget the value is 5.517–5.562.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-21-two-policymakers.jpg"><img src="../assets/gallery/economy-21-two-policymakers.jpg" alt="Two policymakers' policy trees over three years, as a Dec-POMDP, beside the values of the joint optimum, JESP, one acting alone and neither"></a><br><b>Two policymakers, each seeing only its own growth</b>: a Dec-POMDP of two neighbouring economies after a shared shock, each in contraction with chance 60 %, sharing one welfare. Support by both shortens both contractions by a further 25 %, a declared spillover. The best joint policy over three years, found by searching every tree of the one against the other's exact best response, supports at once and then waits (−0.979), and JESP reaches the same. Alone, neither finds support worth its cost: the best of one with the other waiting is −1.221, the same as never supporting.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/economy-22-herding.jpg"><img src="../assets/gallery/economy-22-herding.jpg" alt="Kirman's market of 40 agents switching between two views, and the law of the number holding one, over a long run against the exact law"></a><br><b>Herding without a preference</b>: Kirman's market of 40 agents (nomos). Each changes its view alone at rate ε = 0.004, or is recruited at δ = 0.3 per agent of the other view, over N − 1. ε lies below δ/(N − 1) = 0.0077, so the market spends most of its time near one view or the other and switches suddenly (its first 4,000 units of time). The law of the number holding view 1, over a run of 200,000 units, lies within total variation 0.01 of the exact law of the birth–death chain.</td>
<td width="50%" valign="top"><a href="../assets/gallery/economy-23-sorting.jpg"><img src="../assets/gallery/economy-23-sorting.jpg" alt="Schelling's lattice of 40 by 40 at ticks 0, 1, 2, 4, 8 and 30, and the shares of like neighbours and of agents content"></a><br><b>Sorting from mild preferences</b>: Schelling's lattice of 40 × 40 (nomos), 1,280 agents of two kinds, each moving when fewer than a third of its neighbours are like it. At the random start 49 % of an agent's neighbours are alike and 81 % of the agents are content. Four ticks bring 73 % alike, and by tick 30 everyone is content.</td>
</tr>
</table>

## 9. Cosmopoiesis

The Solar System as one world, with its addresses, its instruments, its fields, what lies beneath its ground and its seas, and the robots that move on them. It runs through the work's C++ engine on the domains of time, the Earth and the sky, planetary science, robotics and the solid Earth, and on physis, tyche and calx ([ADR 0049](../development/decisions/0049-the-spacetime-of-the-earth-and-the-moon.md), [ADR 0050](../development/decisions/0050-instruments-and-their-acquisition.md), [ADR 0052](../development/decisions/0052-fields-known-in-part.md) to [ADR 0055](../development/decisions/0055-the-earth-beneath.md); the work's [decisions 0002–0010](../applications/cosmopoiesis-lab/development/decisions/) and [formalism](../applications/cosmopoiesis-lab/docs/formalism.md)). Its console is in pink and purple, drawn as a precision instrument (its decision 0009), by night and by day.

- The bodies are placed and turned by JPL's DE440, the IAU's rotation models, IAU 2006/2000A and the IERS's Earth orientation; the satellites by SGP4 on CelesTrak's elements.
- The instant is the present, 30 October 2026, between 00:32 and 04:42 UTC. The readings of space weather are SWPC's of that hour, observed, and the others are the engine's models; each is marked by its provenance.
- Every number in the captions is the engine's own, or a feed's.

### 9.1 One World, Its Addresses and Its Instruments

The world at the present from Greenwich to Saturn, any point written in one line and answered in every frame, and the machinery beneath: the catalogue of frames, and the schedule of the instruments.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-01-earth-console.jpg"><img src="../assets/gallery/cosmo-01-earth-console.jpg" alt="The console over the Earth by night, dawn reaching Arabia: clocks and lamps across the top, the context bar beneath, the point chosen on the left and the observer's air on the right"></a><br><b>The console over the Earth, by night</b>. Across the top run the clocks and the engine's lamps. NTP's lamp is amber: this computer's clock is 0.8 s behind UTC, and the console says so. Beneath them, the context bar keeps five things apart: what is looked at, the Earth from 20,000 km; the point chosen; the observer, which follows it; the frame; and where the instruments are mounted, 12 on the observer and 9 elsewhere, with 9 feeds. The point is Greenwich, 92 m above WGS 84, 8.5 km from London. The observer stands there on the ground, which is 45.3 m above mean sea level by the UK's 2 m LIDAR (an archive's reading, the hollow mark). Its air is the 1976 standard atmosphere's at 46 m above the geoid: 1,007.71 hPa, 287.85 K, 1.2196 kg/m³, and sound at 340.1 m/s. The profiles of temperature and pressure run to 86 km, the observer's height marked. Dawn is reaching Arabia.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-02-time-and-environment.jpg"><img src="../assets/gallery/cosmo-02-time-and-environment.jpg" alt="The instant in eight time scales on the left; the Sun below the horizon at Greenwich, the sky with the Moon, Mars, Saturn and the navigation satellites, and space weather, on the right"></a><br><b>The instant and the sky</b>. The instant is 03:47:03.890 UTC, in eight scales. UT1 is 53.3 ms behind (the IERS's Bulletin A, predicted). TAI is 37 s ahead, TT a further 32.184 s, and TDB 1.490 ms behind TT. The coordinate times TCG and TCB have run ahead of TT since 1977, by 1.1 s and 24.4 s. At Greenwich the Sun is 28.74° below the horizon, at azimuth 75.33°, and 0.993175 au away. Above the horizon are the Moon, Mars, Saturn and the GPS and Galileo satellites. Beneath is space weather as observed: the solar wind at L1 at 316 km/s with 2.1 cm⁻³.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-03-solar-system.jpg"><img src="../assets/gallery/cosmo-03-solar-system.jpg" alt="The Solar System 110 au across with the orbits of the planets and Pluto, the catalogue of frames on the left and the bus of readings on the right, on the engineering deck"></a><br><b>The Solar System, 110 au across</b>, on the engineering deck. Each orbit is one period of the body's own path in DE440. On the left is the catalogue of frames as one tree from the ICRS: the Earth's chain to the ITRS and TEME, the Moon's frames, each planet's centre and IAU frame. On the right is the bus, every stream of readings with its provenance and its age. The planetary K index is 0.67, quiet, three and a half hours old. The solar wind at L1 blows at 323 km/s with 1.3 cm⁻³, eight minutes old. GOES's X-rays are of class B2.5. Beneath them is an event that did not wait for a tick: an earthquake of magnitude 4.4 near Tambolaka, Indonesia, from the USGS.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-04-saturn.jpg"><img src="../assets/gallery/cosmo-04-saturn.jpg" alt="Saturn and its rings 420,000 km out, the planet's shadow across the rings, with the layers on the left and the instruments' readings on the right"></a><br><b>Saturn, 420,000 km out</b>, reached by a flight from the system's view. The planet and its rings carry Solar System Scope's maps, and the dark band across the rings is the planet's shadow. On the left are the layers. On the right are the instruments, readings first; here are the feeds of the present, each with its source, period, provenance and age. By NTP, the host's clock is 47.2 ms from UTC (stratum 3, a round trip of 20.4 ms). The solar wind blows at 322 km/s, and the interplanetary field's B<sub>z</sub> is +1.33 nT of |B| 1.99 nT. The K index is 0.67. The Sun's X-rays are of class B2.5, and the protons above 10 MeV are at 0.26 pfu, with no radiation storm.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-05-mars.jpg"><img src="../assets/gallery/cosmo-05-mars.jpg" alt="Mars in daylight 7,500 km above 0.76° S, 175.60° E, the console on lilac paper"></a><br><b>Mars by day</b>, 7,500 km above 0.76° S, 175.60° E. The viewpoint is taken on the Sun's side of the planet, from its own state. Its map is Solar System Scope's, with NASA Trek's Viking colour mosaic in finer detail as one comes near, lit by the Sun's direction at the instant. The console is on lilac paper. The observer and its air stay at Greenwich: a body in focus is where the camera is, not where the instruments are, and the context bar keeps the two apart.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-06-tycho.jpg"><img src="../assets/gallery/cosmo-06-tycho.jpg" alt="The crater Tycho by day from 60 km, its address answered in every frame on the left, the observer's environment on the Moon on the right"></a><br><b>Tycho, by day</b>. The address <code>moon(43.31 S, 11.36 W)</code> was typed, and the camera stands 60 km from the crater's central peak, on LOLA's heights and LRO's mosaic. On the left, the point is answered in every frame of the catalogue. In MOON_ICRS it lies at 244.63°, −64.04°, 1,737.4 km. In the ITRS it is 27.55° N, 40.16° E, 357,677 km above WGS 84: the crater stood over Arabia. It is 364,051 km from the geocentre in the GCRS, and 0.99081 au from the barycentre in the ICRS. The observer follows the point chosen, so its environment, on the right, is the Moon's. Its ground lies 1,562.9 m below the Moon's sphere of 1,737.4 km (LOLA at 237 m, an archive's reading, the hollow mark), and gravity there is 1.62421 m/s². Beneath, the section along a geodesic draws LOLA's surface across 1,500 km and says what is missing: the seismic column reads only on the Earth, and no model of the Moon's interior is in the world yet.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-07-address-from-fuji.jpg"><img src="../assets/gallery/cosmo-07-address-from-fuji.jpg" alt="An address stepped from the summit of Fuji, answered in geodetic, UTM, MGRS and celestial frames, the camera looking back at the mountain"></a><br><b>An address with a step</b>: <code>earth(35.3606 N, 138.7274 E, 3776 m)/aer(30°, 2°, 30 km)</code>, a point 30 km from the summit of Fuji at azimuth 30°, 2° up. The engine resolves it to 35.59433° N, 138.89269° E, 4,893.6 m above WGS 84. In UTM it is zone 54 N, 309,091.53 m east and 3,940,999.53 m north, and in MGRS 54SUE0909140999. It is answered in the GCRS, TEME and the ICRS too. The camera stands 48 km away and looks back south-west at the mountain, on Sentinel-2 cloudless and Terrarium's heights. The observer follows the point. Its air is the standard atmosphere's at 4,852 m above mean sea level: 551.22 hPa and 256.63 K. The ground beneath it lies 530.8 m above mean sea level.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-08-loops-and-schedule.jpg"><img src="../assets/gallery/cosmo-08-loops-and-schedule.jpg" alt="The catalogue's loops and their holonomies on the left; a simulation of each scheduling policy with a burst of events on the right"></a><br><b>The catalogue's loops, and the schedule</b>. A loop is two routes between two frames, and its holonomy is the motion once round it. It is the same whatever realisation of each frame is chosen. The CIO and equinox routes to the ITRS agree to 0.3235 mas. GMST 1982 departs from IAU 2006 by 59.7556 mas in TEME. The IAU's model of the Moon and DE440's frame differ by 10,972.3 mas (11.0″). On the right, the declared set is simulated with a burst of 200 events of 2 ms, released together and due within 50 ms. Its periodic load is 8.83% of one worker, feasible by EDF. With the burst, EDF leaves 130 of 238 jobs late, fixed priority 103, and fixed priority with aging, or plain order, 200. Four workers can do only 200 ms of work in 50 ms, so at least 100 of the burst's jobs are late under any policy. This is what a storm of events does without the server that holds it to 2 s in every 10.</td>
</tr>
</table>

### 9.2 Fields, Drawn in the World and Read about a Point

Every model of the world is a field by name, with its base and its provenance ([ADR 0053](../development/decisions/0053-fields-and-their-visual-expression.md)): drawn in the world as lines or maps, and read by any instrument over a cube about a point.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-10-field-lines.jpg"><img src="../assets/gallery/cosmo-10-field-lines.jpg" alt="The Earth's magnetic field lines 110,000 km out, coloured by the field's strength, with the world's catalogue of fields on the left and the observer's magnetometer on the right"></a><br><b>The Earth's field lines</b> (decision 0007). There are 48 lines of the core's field, WMM2025 continued outward. Each is traced by RK4 from 100 km above the model's sphere, at ±30°, ±50° and ±65° of latitude, to the ground or to six Earth radii, and coloured by |B| on a logarithmic scale from 0.2 to 50 μT. The field is one of the world's fields, each with its base and provenance; on the left is their catalogue, each with its fibre, its representation and its base. On the right, the observer's magnetometer reads the same model where the observer stands, 4,894 m up near Fuji. |B| is 46,950 nT, changing by 31.1 nT a year: 30,134 nT north, −4,244 nT east and 35,752 nT down. The declination is −8.02° (± 0.32°, the model's error), and the inclination 49.6°. A compass there is reliable.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-11-moon-field.jpg"><img src="../assets/gallery/cosmo-11-moon-field.jpg" alt="The Moon's near side 6,500 km out with its crustal magnetic field in amber, the legend on the left and the magnetometer at Reiner Gamma on the right"></a><br><b>The Moon's crustal field</b> (decision 0005, <a href="../development/decisions/0052-fields-known-in-part.md">ADR 0052</a>). T2015_449's |B| at the surface is laid over the near side, from 1 to 100 nT on a logarithmic scale and clear below 1 nT, its magnetised crust in amber. The legend gives the law of the crust's spectrum, R<sub>n</sub> ∝ n<sup>2.04</sup> ρ<sup>2n</sup>, an effective depth of its sources of 6.6 km. The scales the model leaves unresolved are drawn from that law. The observer stands at Reiner Gamma, the brightest of the swirls. Its magnetometer reads 64.08 nT there: the crust's 65.43 nT and the solar wind's 2.59 nT, added as vectors. The solar wind's field was measured at L1 92 minutes before and carried to the Moon. The components are −47.3 nT north, −18.5 nT east and −39 nT down.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-15-moon-radial.jpg"><img src="../assets/gallery/cosmo-15-moon-radial.jpg" alt="The radial part of the Moon's crustal field around Reiner Gamma from 1,600 km, outward in amber and inward in violet, with the magnetometer's reading on the right"></a><br><b>The Moon's field, outward and inward</b> (decision 0005). The radial part B<sub>r</sub> of T2015_449 at the surface around Reiner Gamma, seen from 1,600 km, on a half-degree grid. The scale diverges about zero: amber where the field points outward, violet where it points inward. It is logarithmic in its size from 1 nT each way, to 100 nT. The crust's sources are patches of both signs, the remanence of fields long gone. At Reiner Gamma the magnetometer reads 69.24 nT. The crust gives 65.43 nT of it, and the solar wind's field, measured at L1 92 minutes before and carried to the Moon, gives 4.55 nT. Its down component is −40.8 nT: there the field points up, out of the ground.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-12-field-cube.jpg"><img src="../assets/gallery/cosmo-12-field-cube.jpg" alt="A cube of 100 km above Reiner Gamma filled with the magnetic field's strength, placed in the world and drawn in the FIELD page"></a><br><b>The field about a point</b> (decision 0006). The same magnetometer is read over a cube of 100 km above Reiner Gamma, in 13³ = 2,197 cells, and the cube is placed in the world. Each cell is a reading of T2015_449, with its unresolved part drawn from its law and the solar wind's field added. Colour is |B| on a logarithmic scale up to 232 nT, strongest near the ground. At the cube's centre, 50 km up, |B| is 3.59 nT. The linear fit over the cube gives a gradient of 0.42 nT/km, nearly all of it upward (−0.39 nT/km): the field falls off with height. The engine reads the cube in 2.8 s, in a process of its own, so the acquisition never waits for it.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-14-air-over-fuji.jpg"><img src="../assets/gallery/cosmo-14-air-over-fuji.jpg" alt="A cube of air 10 km on a side standing on the summit of Fuji, filled with the standard atmosphere's density, in the world and in the FIELD page"></a><br><b>The air over Fuji</b>, a field about a point. The barometer is read over a cube 10 km on a side, standing on Fuji's summit (3,776 m) and reaching to 13,776 m above WGS 84, in 13³ cells. Each cell's colour is the density of the 1976 standard atmosphere, which falls with height, from cream near the summit to plum above. At the cube's centre, 8,776 m up, the density is 0.4821 kg/m³. The cube is drawn twice: in the FIELD page, where it can be turned and read cell by cell, and in the world, standing on the mountain, the camera 62 km away.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-16-interior-cube.jpg"><img src="../assets/gallery/cosmo-16-interior-cube.jpg" alt="A cube 100 km on a side beneath the sea east of Sendai, filled with the speed of P waves: the slow crust above, the fast mantle below"></a><br><b>The Earth's interior as a field</b> (decision 0010, <a href="../development/decisions/0055-the-earth-beneath.md">ADR 0055</a>). The speed of P waves, <code>earth.interior.vp</code> (CRUST1.0 over PREM), is read over a cube 100 km on a side, centred 45 km beneath the sea east of Sendai. The address is <code>earth(38.3 N, 142.0 E, -45 km)</code>, and the observer stands there, in the mantle. The crust is slow (violet, from 5,800 m/s), and the mantle beneath its Moho is fast (cream, to 8,112 m/s). At the centre the speed is 8,097.9 m/s. Of 2,197 cells, 2,028 are read. The top layer, 169 cells, lies above the sea and is refused, for the field's base is the Earth beneath its ground and its seas. The surface, where it crosses the cube, is drawn in amber.</td>
</tr>
</table>

### 9.3 The Ground, the Sea and What Lies Beneath

The terrain says where each of its heights comes from; the sea can be taken away to show its floor, or coloured by its temperature; and ENV looks beneath the observer to the centre of the Earth ([ADR 0055](../development/decisions/0055-the-earth-beneath.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-18-terrain-provenance.jpg"><img src="../assets/gallery/cosmo-18-terrain-provenance.jpg" alt="The Moon's ground near Hadley Rille coloured by where its heights come from: synthetic detail near, interpolated heights beyond, and LOLA's tracks with the gaps between them filled by its makers in the distance"></a><br><b>Where the heights come from</b>, near Hadley Rille on the Moon, seen from 55 km toward the Montes Apenninus. LOLA's grid there is 237 m, and every sample of the terrain says what it is. In the distance the heights are LOLA's own, in stripes: the laser's ground tracks, measured and left untinted, and between them the samples its makers filled (amber). Nearer, the tiles are finer than the data and interpolated here (blue). Nearest, they carry synthetic detail below the data's resolution (violet), labelled so and never taken for measurement. On the right, the observer's ground lies 1,923.5 m below the Moon's sphere of 1,737.4 km.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-17-sea-floor.jpg"><img src="../assets/gallery/cosmo-17-sea-floor.jpg" alt="The floor of the Pacific off Japan with the water taken away, heights five times exaggerated, Honshu above; on the right the section's surface view across the Japan Trench"></a><br><b>The sea floor, the water taken away</b>. Off Japan, seen obliquely from 600 km, with heights five times exaggerated. The terrain tiles' second layer is the solid surface beneath the sea, and LAYERS can draw it instead of the sea's surface. Honshu stands above, and the Pacific floor runs down to the Japan Trench, with seamounts on the plate as it comes toward it. The orchid line is the trace of the section through the observer, who is 50 m above the sea at 38.3° N, 143.6° E. On the right is that section's surface view: the land, the sea and its floor, from the sea west of Honshu across the island to the trench and the Pacific.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-22-sea-temperature.jpg"><img src="../assets/gallery/cosmo-22-sea-temperature.jpg" alt="The temperature of the sea around Japan from GHRSST, the warm Kuroshio along the south coast and cold water to the north-east"></a><br><b>The sea's temperature</b> around Japan, from 4,500 km, in GHRSST's MUR analysis at 1 km: the latest day NASA's GIBS serves, in its own colours, from blue (cold) to red (warm). The Kuroshio carries warm water north-east along Japan's south coast and turns out into the Pacific. Cold water of the Oyashio lies off Hokkaido and Tohoku, and the Sea of Japan grades from warm in the south to cold in the north. On the right, beneath the observer east of the Bōsō peninsula: oceanic crust 10.9 km thick under 6.11 km of water, its Moho 17 km below sea level.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-19-beneath-japan.jpg"><img src="../assets/gallery/cosmo-19-beneath-japan.jpg" alt="Japan by night from 2,600 km with the section's trace; on the right the seismic column beneath the observer and a section of the crust with the earthquakes of the sinking plate"></a><br><b>Beneath the Japan Trench</b> (decision 0010). The observer is 50 m above the sea at 38.3° N, 143.0° E, and the section runs west to east through it for 1,500 km, its trace on the world. The seismic column beneath it is CRUST1.0's cell of 1°. There are 3.68 km of water, 0.4 km of sediments, and 18.8 km of crust, of mean density 2.93 g/cm³, to a Moho 22.5 km below sea level. Beneath the Moho, P waves run at 7.7 km/s and S waves at 4.29 km/s. A P wave rises through the crust in 2.99 s. The section's crust view shows the layers, constant in their cells and cut by the sea floor. Global CMT's centroids since 1976 lie within 75 km of the line: 377 of them, 112 below this view. They fall steeply beneath the trench, where the Pacific plate sinks.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-20-beneath-mantle.jpg"><img src="../assets/gallery/cosmo-20-beneath-mantle.jpg" alt="The section through Japan to 800 km at true scale in a window of its own, the earthquakes tracing the sinking plate; on the right the speeds and density to the centre of the Earth"></a><br><b>The mantle at true scale</b>, the same section taken out into a window of its own (decision 0009), to 800 km, the Earth's curvature drawn. Rock is coloured by its density, and PREM's discontinuities at 220, 400 and 670 km are dashed. The earthquakes trace the Pacific plate. It sinks from the trench westward beneath Japan, and its deepest events here lie nearly 400 km down, some 500 km west of the trench. On the right is the column beneath the observer to the centre: the speeds of P and S waves and the density against depth, the Earth's regions banded. S waves stop at the liquid outer core.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-21-beneath-andes.jpg"><img src="../assets/gallery/cosmo-21-beneath-andes.jpg" alt="A section across the Andes at 22° S by day, from the trench beneath the sea to the Altiplano, the crust thickening toward the east and the earthquakes of the Nazca plate dipping beneath the continent"></a><br><b>Beneath the Andes, by day</b>. The observer stands on the Atacama's ground at 22.0° S, 69.6° W, 1,700 m above WGS 84. The section runs west to east for 1,500 km, depths nine times exaggerated, and is taken out into its own window. From the west it crosses the sea and the Peru–Chile trench, then the coast. The crust thickens eastward under the Altiplano, its Moho nearly 70 km down, then thins again toward the plains. The earthquakes of the Nazca plate dip eastward beneath the continent. In the observer's own cell the crust is 35 km thick, the Moho 33.3 km below sea level. P waves run at 8.24 km/s beneath it and take 5.63 s to rise through it.</td>
</tr>
</table>

### 9.4 Bodies That Move: Satellites, and a Rover That Learns

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-09-satellites.jpg"><img src="../assets/gallery/cosmo-09-satellites.jpg" alt="The space stations, GPS and Galileo around the Earth 62,000 km out, with the readings of instruments mounted on the ISS"></a><br><b>Satellites</b>: the space stations, GPS and Galileo by SGP4, seen from 62,000 km over the day side of Asia and Australia. The stations are named beside their points. GPS's satellites, in orange, and Galileo's, in green, circle at some 20,000 and 23,000 km. On the left are the groups: 32 for Galileo, 32 for GPS and 16 for the stations, their elements fetched 45 hours before. On the right are the instruments mounted on the ISS itself, a family placed on a satellite by its NORAD number. The ISS is over 35.63° N, 86.04° E, 426.5 km up, in full sunlight (1,379.7 W/m²). Its magnetometer on WMM2025 reads 42,971 nT: 24,694 nT north, 414 nT east and 35,164 nT down.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-13-rover.jpg"><img src="../assets/gallery/cosmo-13-rover.jpg" alt="The rover's survey of Reiner Gamma complete: the mission's map of its uncertainty in a window, and the readings along the track beside T2015_449"></a><br><b>A rover that learns</b> (decision 0008, <a href="../development/decisions/0054-bodies-dynamics-and-knowledge.md">ADR 0054</a>). A rover, a body of its own apart from the observer, surveys Reiner Gamma. It is kinematic and drives in lines, 4,486 m in 6 h 14 min of mission time, through 12 waypoints and 449 readings. Its magnetometer, on a 1.5 m mast, reads a hidden truth: T2015_449, plus a realisation (seed 1) of the part the model leaves unresolved, to degree 1440. Its readings run some 3 to 5 nT above T2015_449 (on the right). The mission's map, taken out into a window, shows its uncertainty after the survey: 0.02 nT along the track, 0.21 nT where it did not drive. Before any reading it was 9.5 nT. Its 1,347 observations' innovations have a mean square of 1.054, inside the band of 0.924 to 1.076 for knowledge that is calibrated.</td>
</tr>
</table>

### 9.5 Bodies with Joints: a Rabbit, a Fish and a Dog

Three robots of the robotics domain, each a body with joints moved by three methods of one motion, each in the environment it was built for. Where nothing has measured that environment the world presumes its properties, a law with its spread, and stands the robot on a realisation of it, which its sensors read and its belief learns ([ADR 0058](../development/decisions/0058-a-body-with-joints.md), [ADR 0059](../development/decisions/0059-robots-in-their-environments.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-23-rabbit-world.jpg"><img src="../assets/gallery/cosmo-23-rabbit-world.jpg" alt="The rabbit robot hopping forward at Reiner Gamma, seen at true scale 1.6 m away in the world, beside its side view with its motors' torques and its centre's path"></a><br><b>A rabbit on the Moon</b> ([ADR 0058](../development/decisions/0058-a-body-with-joints.md)): the robotics domain's hopping robot of 1.69 kg, six links and five geared motors in its plane, hopping forward at the 0.3 m/s asked at Reiner Gamma, 25.3 s into its run, in flight. In the world it is drawn at true scale 1.6 m from the camera, lit by the Sun, its shadow on the level strip its simulation stands on. On the right, its plane from its right side: each motor's torque as an arc against its peak, its centre's path dotted, the apex asked dashed. The method is semi-implicit Euler; the variational integrator of the discrete action and Runge–Kutta move the same body.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-24-rabbit-ground.jpg"><img src="../assets/gallery/cosmo-24-rabbit-ground.jpg" alt="Every field of the world at Reiner Gamma on the left; on the right the rabbit's ground: what it was told, what its feet read, what it believes and the truth along its line"></a><br><b>The ground it learns, and every field at a point</b> ([ADR 0059](../development/decisions/0059-robots-in-their-environments.md)). On the left, POINT's fields at Reiner Gamma, each component with its provenance: the crust's field from T2015_449, 65.43 nT (assimilated); the scales it leaves unresolved, 15.99 nT (synthetic); their sum, 71.33 nT. On the right, the rabbit's ground. It was told the regolith's presumption, μ 0.83, 95 % within 0.58–1.19, from the angle of internal friction. Its sliding feet read the friction (rose), its belief follows (amber, one deviation's band), and the truth is dotted, revealed. At its toe it believes 0.869 ± 2.7 % where the truth is 0.842; its readings fit what it was told (1.3, within 0.2–1.8).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-25-fish.jpg"><img src="../assets/gallery/cosmo-25-fish.jpg" alt="The fish robot swimming 1 m below the surface of the equatorial Pacific, seen from above in the world, beside its top view with its wake and the current"></a><br><b>A fish in the ocean</b>: the robotics domain's swimming robot of 1.85 kg, a head and four driven links, 1 m down in the equatorial Pacific over 4,490 m of sea (CRUST1.0's). The water acts on each strip of its body: its added mass in the Lagrangian, its drag a force (physis's strip theory). In the world it is seen from 1.6 m above, through the sea's surface, which is drawn here by the day's sea temperature (GHRSST). On the right, from above: its links and servos' torques, its head's path, its wake (rose, where its tail pushed the water, fading over two seconds), and the current (blue, revealed) that carries it. It swims by drag, at a Strouhal number near 2.5 where a real fish swims at 0.2–0.4: strip theory leaves out the momentum a tail sheds into its wake.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-26-dog-ice.jpg"><img src="../assets/gallery/cosmo-26-dog-ice.jpg" alt="The dog robot trotting on the Greenland ice sheet, seen at true scale in the world with its feet's readings marked on the strip, beside its side view of four legs"></a><br><b>A dog on the Greenland ice sheet</b>: the robotics domain's four-legged robot of 10.2 kg, its legs separate in its plane so that it trots on diagonal pairs, at 72.6° N, 38.5° W, 3,160 m up, 15.4 s into a trot at the 0.3 m/s asked. CRUST1.0 has ice there, so its ground is ice. In the world it stands at true scale, its feet's readings of the ground rose on the strip. On the right, from its right side: its left legs paler behind, each motor's torque, the ground's force at each foot.</td>
<td width="50%" valign="top"><a href="../assets/gallery/cosmo-27-dog-ground.jpg"><img src="../assets/gallery/cosmo-27-dog-ground.jpg" alt="The dog's ground on the Greenland ice: told μ 0.15, believed 0.296 from 400 readings, the truth 0.317; the height of its centre as it trots"></a><br><b>What the dog learns of the ice</b>. It was told the presumption of ice, μ 0.15 (95 % within 0.06–0.36), and its feet read the truth as they slide. After 400 readings it believes 0.296 ± 17 % at its fore feet, where the ice is 0.317; the load that presses a foot 1 mm in, 17.98 N against 17.95 N. Its readings fit what it was told, a whitened mean square of 1.09 within 0.86–1.14. Below, the height of its centre as it trots, a ripple of each stride's pair.</td>
</tr>
</table>

## 10. The Urban Science Workbench

A three-dimensional GIS of Melbourne's centre, its streets read as a sea, after the user's *Street Oceanography* ([ADR 0060](../development/decisions/0060-streets-as-open-systems.md)). OpenStreetMap's 15,038 buildings stand lowered to a fifth of their height, so that the streets show between them, lit by the Sun of the clock's instant in Melbourne's time. The pedestrian counts are the City of Melbourne's, each way at 92 of its sensors since October 2024. The urban-science domain's C++ computes every number, in the workbench's engine.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-01-tide.jpg"><img src="../assets/gallery/urban-01-tide.jpg" alt="Melbourne's centre on a Thursday at 17:30, each sensor's street a channel of sea-glass water standing to its tide"></a><br><b>The tide on the streets</b>, Thursday 13 March 2025 at 17:30. Each sensor's block of street is a channel of water standing to the level of its walkers, one metre for every hundred an hour. The level is the street's tide: its counts fitted at the calendars' constituents (the week with its days, and the year) in civil time, here predicted for the hour; the deepest, at the station approaches, stand some 30 m. The legend says the day: 94 streets recorded, 16.4 mm of rain. As the clock runs the water rises and falls.</td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-02-high-water.jpg"><img src="../assets/gallery/urban-02-high-water.jpg" alt="The time of high water on every street, by night: amber where the evening commute is highest, rose and plum where midday is"></a><br><b>When the water is high</b>, in the workbench's deep-sea night. The water stands at each street's weekday high water and is coloured by its hour on a cyclic map: amber where it comes at the evening commute, 16:30 to 18:30 (50 streets), rose and plum at midday, 11:30 to 14:30 (41 streets), as a port's establishment is the hour of its high water. By Courtier's form number, 72 of the 100 streets have a diurnal tide, one crest a day, 26 a mixed tide mainly diurnal, and 2 a mixed tide mainly semidiurnal.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-03-currents.jpg"><img src="../assets/gallery/urban-03-currents.jpg" alt="Walkers each way in two lanes on a street at 08:30, coral toward the centre and sea blue away, with arrows of the net current"></a><br><b>Currents</b>, Wednesday 12 March 2025 at 08:30. A sensor that counts each way carries two lanes of walkers, those walking forward on the left. Each lane holds as many as walk there on average at that hour (N = λL/v, at 1.34 m/s), moving in real time. Coral walk toward the centre of the city's counts and sea blue away; the arrows are the net current, the morning flood running in. On 29 of 41 footpaths the residual current runs as left-hand traffic would (a sign test, p = 0.006).</td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-04-surge.jpg"><img src="../assets/gallery/urban-04-surge.jpg" alt="Christmas Day 2025 at 13:00: the water far below the dark tide marks floating at each street's prediction"></a><br><b>A surge</b>: Christmas Day 2025 at 13:00. The water stands at the count observed that hour, coloured by how far it lies from the tide (sea glass below, brick rose above), and a dark tide mark floats at the prediction. Most shops are shut and the centre is quiet: the water lies far below its marks. The calendars cannot predict a holiday, so it is the surge, as a storm surge is the sea's departure from its astronomical tide. 99 streets were recorded that day.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-05-waves.jpg"><img src="../assets/gallery/urban-05-waves.jpg" alt="Swanston Street at 17:30 as a kinematic wave: walkers walking north queue before the crossings, the lamps at the crossings"></a><br><b>Waves on Swanston Street</b> (a model), 17:30. The crowd walking north from Flinders Street is a kinematic wave (Lighthill–Whitham–Richards by Godunov's scheme, physis), its blocks and nine crossings taken from the map, a signal at each of seven streets and none at the lanes. Walkers enter at the rate counted northward there, 1,681 an hour, 449 on the street. The engine keeps four minutes second by second; the page plays them, each walker moving at the model's speed, queuing before a red crossing and released at green.</td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-06-tides-and-currents.jpg"><img src="../assets/gallery/urban-06-tides-and-currents.jpg" alt="The analysis of the city's tides and currents: the commuters' flood and ebb through the mean weekday, and the arrow of time on the streets"></a><br><b>The tides and currents of the city</b>, an analysis beside the map. The commuters' flood and ebb: the net current toward the centre summed over the counting lines through the mean weekday, and what the lines have taken in since 05:00, about 5,200 people by 17:00. Below it, the arrow of time on the streets: the walkers' entropy production, bounded below by the measured edges (Schnakenberg's edge terms, each non-negative), highest at 08:30 on weekdays when the commute runs one way.</td>
</tr>
</table>

## 11. The Body Atlas

*The Body Atlas is now Fabrica, with a second body, a woman's from the Human Reference Atlas ([ADR 0072](../development/decisions/0072-a-womans-body.md)) ([ADR 0070](../development/decisions/0070-structures-reconstructed-from-images.md)); these are its Body, Sections and Tours modes. Its reconstructions are in §12. In these pictures the genital system is hidden, at the user's wish for the gallery; Fabrica shows the whole body when asked.*

The whole body of BodyParts3D's adult man, 2,234 parts named by the Foundational Model of Anatomy, through the anatomy domain ([ADR 0066](../development/decisions/0066-the-anatomy-domain-and-the-body-atlas.md)). Every measure on a card is the domain's: the topology of the part's mesh by morphe, the solid it bounds by physis. Every cut is the domain's section of the meshes, drawn in the conventions of imaging. Silver white by day, silver on graphite by night, at the user's choice; rose gold marks what is chosen.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/body-01-the-body.jpg"><img src="../assets/gallery/body-01-the-body.jpg" alt="The whole body from the front, the skin as glass over the skeleton, the vessels and the organs"></a><br><b>The body as it opens</b>: BodyParts3D's adult man from the front, his left on the right, the skin drawn as glass over the skeleton, the heart and vessels, the brain, the nerves and the organs; the muscles and fascia are hidden at first so that the interior is seen. Each of the seventeen systems on the left is shown, drawn as glass or hidden.</td>
<td width="50%" valign="top"><a href="../assets/gallery/body-02-kidneys.jpg"><img src="../assets/gallery/body-02-kidneys.jpg" alt="The kidneys between the aorta and the inferior vena cava, the left kidney chosen and its card beside"></a><br><b>The kidneys and their vessels</b>: The gut hidden, the left kidney chosen: lit in rose gold, its renal artery and vein running to the aorta and the inferior vena cava between the kidneys, the spleen and the adrenal glands beside them. Its card says what is known of the kidney (inherited, since the left kidney has no entry of its own), that its centre lies at L1, 63 mm left of the midline, and that the mesh bounds 103.7 cm³ against the database's 103.2.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/body-03-coronal-cut.jpg"><img src="../assets/gallery/body-03-coronal-cut.jpg" alt="A coronal cut through the body's middle, its face drawn from the engine's section: the kidneys, the liver, the heart and the colon cut open"></a><br><b>A coronal cut</b>: The body cut through its middle by a coronal plane, the front half removed: the faces of the cut kidneys, liver, heart, colon and vertebrae are the anatomy domain's section of each mesh, drawn exactly where the meshes are clipped.</td>
<td width="50%" valign="top"><a href="../assets/gallery/body-04-section-t10.jpg"><img src="../assets/gallery/body-04-section-t10.jpg" alt="A transverse section at the tenth thoracic vertebra as a plate, seen from below as in CT, its parts named on leader lines"></a><br><b>A section at T10</b>: The Sections mode: the body cut at the tenth thoracic vertebra (read from the model's own vertebrae) and drawn as a plate, seen from the feet as a CT scan is, the subject's left on the right. The liver's segments, the inferior vena cava (chosen, on the left of the image) and the aorta beside the vertebra; the larger pieces named in the margins.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/body-05-section-l1.jpg"><img src="../assets/gallery/body-05-section-l1.jpg" alt="A transverse section at the first lumbar vertebra as a plate, the kidneys, pancreas, duodenum, aorta and inferior vena cava named"></a><br><b>A section at L1</b>: The body cut at the first lumbar vertebra and drawn as a plate, seen from the feet as in imaging: both kidneys, the pancreas and duodenum, the aorta and the inferior vena cava before the vertebra, the colon and the abdominal wall's muscles; 172 parts are cut. The trunk beside it is seen from below.</td>
<td width="50%" valign="top"><a href="../assets/gallery/body-06-saphenous-calibre.jpg"><img src="../assets/gallery/body-06-saphenous-calibre.jpg" alt="The veins alone, the right great saphenous vein chosen, its card with its calibre along its length"></a><br><b>The great saphenous vein</b>: The veins alone, the right great saphenous vein chosen: 822 mm long, one closed surface of genus 0, 9.46 cm³ as the database gives it. Its calibre along its length, the diameter of a circle of each cross-section's area, widens from about 3 mm at the ankle to about 5 mm at the groin; it touches the dorsal venous arch of the foot and the femoral vein at the saphenofemoral junction.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/body-07-heart-night.jpg"><img src="../assets/gallery/body-07-heart-night.jpg" alt="By night: the heart isolated, the rest of the body a faint ghost, its card beside"></a><br><b>The heart, by night</b>: Silver on graphite: the heart's 83 parts isolated, the rest of the body drawn as a faint ghost. Its card gives its Latin name, what it does, its supply and drainage, its level (T7) and its measures.</td>
<td width="50%"></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/body-08-woman.jpg"><img src="../assets/gallery/body-08-woman.jpg" alt="A woman's body by her organs from the front: the brain, lungs and heart, the digestive organs, the pelvis and the bones and muscles of the thighs"></a><br><b>A woman's body</b>: The Human Reference Atlas's woman, modelled from the Visible Human Female, chosen at the key beside the modes: her brain, lungs, heart, liver, stomach and intestines, kidneys, her pelvis, femora and knees with the rectus femoris. The Atlas has not modelled her skull, ribs, arms or feet. As in all these pictures, the genital system (for her, with the breasts) and here the skin are hidden; Fabrica shows them when asked.</td>
<td width="50%" valign="top"><a href="../assets/gallery/body-09-woman-section-l2.jpg"><img src="../assets/gallery/body-09-woman-section-l2.jpg" alt="A transverse section of the woman's body at the second lumbar vertebra as a plate: the liver, pancreas, kidneys and splenic vessels named"></a><br><b>Her section at L2</b>: Her levels are read from her own vertebrae; she has six lumbar vertebrae, as the Visible Human Female's column was modelled. The plate names the liver and gallbladder, the pancreas's head, body and tail, the kidneys' capsules, cortices and pyramids, the splenic artery and vein and the hepatic portal vein, by the Atlas's UBERON labels.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/body-10-woman-heart-night.jpg"><img src="../assets/gallery/body-10-woman-heart-night.jpg" alt="By night, the woman's heart isolated, the rest of her body a faint ghost, its card with level, side, measures and the vessels it touches"></a><br><b>Her heart, by night</b>: Her heart isolated, the rest of her a ghost. The card gives what the domain measures of it as of any part: at T8, 52 mm left of the midline, its fourteen parts' surface of 1,358 cm², and the vessels and lung segments it touches.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 12. Fabrica: Vessels Reconstructed from Images

The Body Atlas, renamed Fabrica, reconstructs the body's structures from images, vessels first ([ADR 0070](../development/decisions/0070-structures-reconstructed-from-images.md)). The work is the medical-imaging domain's, on the new image foundation eikon. A vessel is detected by its shape across scales, delineated at its local half-maximum, thinned to its centrelines and radii, and bounded by a closed surface. Several images of one body are registered by mutual information and fused, and arteries are told from veins by what each modality shows. Every result is held to a reference: the truth of a simulated body, or the experts' labels of a real CT.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/fabrica-01-integrated.jpg"><img src="../assets/gallery/fabrica-01-integrated.jpg" alt="Arteries in red and veins in blue reconstructed from a simulated contrast CT and TOF-MRA, a slice of the CT beside them, the agreement on the card"></a><br><b>Two images, one set of vessels</b>: A simulated body imaged twice by the domain's forward models. A portal-venous contrast CT shows arteries and veins alike; a TOF-MRA, the patient moved by 6° between scans, shows the arteries only, the veins saturated. Registered within 0.25 mm and fused, the vessels are told apart: arteries in red at Dice 0.87, veins in blue at 0.94, against the truth drawn as rose glass. The slice shows the CT with each class tinted.</td>
<td width="50%" valign="top"><a href="../assets/gallery/fabrica-02-hepatic-ct.jpg"><img src="../assets/gallery/fabrica-02-hepatic-ct.jpg" alt="The hepatic and portal veins reconstructed from a real portal-venous CT, the experts' labels as rose glass, a slice of the CT beside"></a><br><b>A liver's veins from a real CT</b>: Case 324 of the Medical Segmentation Decathlon's hepatic vessels, a portal-venous CT at 0.64 × 0.64 × 1.5 mm. The vessels found are silver; the experts' labels are rose glass. Within the territory they annotated, the classical chain reaches Dice 0.52 and clDice 0.49. The slice is drawn as in imaging, the liver on the image's left, the vessels found and those labelled tinted.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/fabrica-03-centrelines.jpg"><img src="../assets/gallery/fabrica-03-centrelines.jpg" alt="The centrelines of a real liver's vessels, coloured by radius from silver to rose gold"></a><br><b>Centrelines by radius</b>: Case 172's vessels thinned to their centrelines, coloured from silver (thin) to rose gold (wide): 550 branches and 3.9 m of vessel. The card gives the tree's junctions, ends, components and loops. The 225 loops are where adjacent vessels merge in the image, which a vascular tree should not have, and so Murray's exponent comes out at 1.09, far from the 3 it would take; correcting such topology is the next work.</td>
<td width="50%" valign="top"><a href="../assets/gallery/fabrica-04-night.jpg"><img src="../assets/gallery/fabrica-04-night.jpg" alt="By night, the vessels of a real liver reconstructed as a surface, a slice of the CT beside them"></a><br><b>By night</b>: The same liver's vessels as a closed surface, smoothed without shrinking, silver on graphite. Beside them a lower slice through the liver and a tumour, which was left out of the search.</td>
</tr>
</table>

<!-- search case studies: begin -->
## 13. Search: Case Studies

Case studies of the search foundation heuresis ([ADR 0073](../development/decisions/0073-the-search-foundation-heuresis.md)) on problems of the domains and on the algorithms themselves. Each is a record in [research/experiments](../research/experiments/README.md), with its question, code version, parameters, data, results and caveats. Its figures are drawn from its results by its own `figures.py` in one house style, and every number in a caption comes from its runs. The first record also builds a page that replays its six searches step by step (its `viewer/`).

### 13.1 Six Searches on One Landscape

Six algorithms of heuresis on three two-dimensional landscapes, drawn from the record [Search on a Landscape](../research/experiments/2026-11-05-search-on-a-landscape/README.md): their states on the landscape at three moments, their best values over 31 seeds, and how widely each searches.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-01-rosenbrock.jpg"><img src="../assets/gallery/search-01-rosenbrock.jpg" alt="Six searches on Rosenbrock's function after about 50, 300 and 1500 evaluations, drawn on its contours"></a><br><b>Six searches in Rosenbrock's valley.</b> Seed 0 of the (1+1)-ES, CMA-ES, differential evolution, the Standard PSO 2011, the cross-entropy method and Bayesian optimisation, after about 50, 300 and 1500 evaluations (Bayesian optimisation: 6, 30 and 100). CMA-ES's ellipse turns along the valley and reaches (1, 1) in 756 evaluations; the cross-entropy method's law shrinks on the valley floor near (0, 0) and stalls there. Bayesian optimisation's column shows its surrogate's mean in place of the function. Computed by heuresis 6b3cc88, every state read through the ask–tell protocol.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-02-rastrigin.jpg"><img src="../assets/gallery/search-02-rastrigin.jpg" alt="Six searches on Rastrigin's function after about 50, 300 and 1500 evaluations"></a><br><b>Six searches on Rastrigin's egg crate.</b> The same six on a lattice of local minima. Differential evolution's population of 20 finds the global minimum (in all 31 seeds); CMA-ES with its default population of 6 and the (1+1)-ES settle in a local minimum near their start (27 and 29 of 31 seeds), and the swarm still flies across the box after 1500 evaluations. Seed 0 of each; the starts of the (1+1)-ES, CMA-ES and the cross-entropy method are marked ×.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-03-branin.jpg"><img src="../assets/gallery/search-03-branin.jpg" alt="Six searches on Branin's function, which has three global minima"></a><br><b>Six searches on Branin's three minima.</b> Each search settles in one of the three equal minima, which one depending on its start and its draws. Bayesian optimisation's surrogate after 100 evaluations has found all three; it reaches f − f* ≤ 10⁻⁴ after a median of 32 evaluations over 31 seeds, the (1+1)-ES after 116.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-04-anytime.jpg"><img src="../assets/gallery/search-04-anytime.jpg" alt="Best value against evaluations for seven algorithms on three landscapes, medians and quartiles"></a><br><b>The best value found, against evaluations.</b> Medians and quartiles over 31 seeds, from heuresis's <code>analysis::anytime_quantile</code>. CMA-ES and differential evolution reach 10⁻¹² on Rosenbrock's function; on Rastrigin's only differential evolution does, and CMA-ES's median after 2000 evaluations (1.23) is no better than random search's (1.22). Bayesian optimisation, given 100 evaluations, leads at low precision everywhere.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-05-spread.jpg"><img src="../assets/gallery/search-05-spread.jpg" alt="Distance to the optimum and spread of each search against evaluations"></a><br><b>How far from the optimum, and how widely each searches.</b> Above, the distance of the best point to the nearest minimiser; below, the spread of the search (σ√n, σ√tr C, the population's r.m.s. radius). Where a search fails its spread falls while its distance stays near 1: CMA-ES and the (1+1)-ES on Rastrigin's function, the cross-entropy method on Rosenbrock's. The Standard PSO 2011's spread barely falls at all in 2000 evaluations. Medians over 31 seeds.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 13.2 Benchmarking Continuous Search

Ten continuous searches of heuresis compared in the manner of COCO, on eight shifted and rotated functions in 2, 5, 10 and 20 dimensions, from the record [Benchmarking Continuous Search](../research/experiments/2026-11-05-benchmarking-continuous-search/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-06-ecdf-by-dimension.jpg"><img src="../assets/gallery/search-06-ecdf-by-dimension.jpg" alt="Empirical runtime distributions of ten algorithms, one panel per dimension"></a><br><b>Runtime distributions, by dimension.</b> For each budget, the fraction of 1320 (run, target) pairs solved: 8 functions, 15 instances each, 11 targets from f − f* = 10² to 10⁻⁸. The (1+1)-ES leads up to 100·n evaluations, the CMA-ES family from about 300·n, and at the budget of 10⁴·n IPOP-CMA-ES (n = 5, 10) or SHADE (n = 2, 20). SPSO 2011 falls to 0.06 at n = 20, random search to 0.04. Computed by heuresis 6b3cc88's <code>analysis::runtime_distribution</code> over 4800 runs.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-07-ecdf-by-function.jpg"><img src="../assets/gallery/search-07-ecdf-by-function.jpg" alt="Runtime distributions on each of eight functions at n = 10"></a><br><b>Runtime distributions on each function, n = 10.</b> The same measure, function by function. CMA-ES reaches every target of the separable and the rotated ellipsoid at the same cost, as its rotation invariance requires, while the (1+1)-ES barely starts on either; on Schwefel's separable function only DE and SHADE, which cross coordinates over, reach the optimum; on rotated Rastrigin only the restarts with growing populations do (IPOP in 14 of 15 instances, BIPOP in 3).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-08-ert.jpg"><img src="../assets/gallery/search-08-ert.jpg" alt="Expected running time per dimension against dimension for eight functions"></a><br><b>Expected running time against dimension.</b> ERT/n to f − f* ≤ 10⁻⁸, from <code>analysis::expected_running_time</code>: the evaluations independent restarts would need, failures counted at their full budget. Filled points: all 15 instances solved; open: some failed; none: none solved. DE's cost on the sphere grows from 351·n to 6345·n with its population of 10n; the CMA-ES family's stays between 131·n and 152·n.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-09-solved.jpg"><img src="../assets/gallery/search-09-solved.jpg" alt="Table of instances solved per algorithm, function and dimension"></a><br><b>Which algorithm solves which function.</b> In each cell, how many of 15 instances reached f − f* ≤ 10⁻⁸ within 10⁴·n evaluations; where none did, the median gap the runs reached instead. The failures are as informative as the successes: the inertia PSO and DE lose the ellipsoid when it is rotated, SPSO 2011 solves not even the sphere from n = 10, and the cross-entropy method, converging sublinearly, solves one instance beyond n = 2.</td>
</tr>
</table>

### 13.3 Kepler's Third Law Rediscovered

Genetic programming of heuresis (`programs`), typed by physical dimension and untyped, searches for the period of an orbit from ten orbits that JPL's DE440s gives: the nine planets about the Sun and the Moon about the Earth. Typed, it finds 2π√(a³/GM) on every seed. Untyped, in Kepler's own units, it finds T = a^{3/2}, which fails by a factor of 10⁹ once the units change. The record is [README.md](../research/experiments/2026-11-05-keplers-third-law/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-10-kepler-law.jpg"><img src="../assets/gallery/search-10-kepler-law.jpg" alt="Kepler's third law on log-log axes for the planets and the Moon, with residuals body by body"></a><br><b>Kepler's third law in the ephemeris.</b> Ten orbits measured from JPL's DE440s over 1849–2150, read by the astronomy domain's SPK reader: the period from the ecliptic longitude, the axis as the time mean of the osculating one. Against a, the Moon lies far off the planets' line; against √(a³/GM), both centres lie on T = 2π x. Below, what the two-body law leaves: a few parts in 10⁶ for the inner planets, 10⁻⁴ for the outer ones in Jacobi coordinates (2.5 × 10⁻³ heliocentric), 5.3 × 10⁻³ for the Moon, which the Sun's tide slows.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-11-kepler-front.jpg"><img src="../assets/gallery/search-11-kepler-front.jpg" alt="The front of formulas, error against size, typed and untyped, with the formulas listed"></a><br><b>The front of formulas.</b> The most accurate formula of each size met in 30 runs of 30 000 evaluations, and their non-dominated set, by heuresis's dominance. Typed by dimension, the front drops to the data's own error at 10 nodes, with the law written as (a + a)π√(a/GM). Untyped, in au and years, it climbs down through a^{3/2} and additive patches for the Moon. Each of these is wrong by 10⁹ in SI, as the last column shows.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-12-kepler-success.jpg"><img src="../assets/gallery/search-12-kepler-success.jpg" alt="The share of seeds that have met the law over evaluations, and the median best error"></a><br><b>Typing finds the law; the untyped search finds the units.</b> The share of 30 seeds that have met the law, counted only if its form is right, it fits within 1 % and it still fits after a change of units; below, the median best error. Typed, every seed meets it (median 541 evaluations for two centres) in either system of units. Untyped, no seed meets it in au and years, and 2 do in SI. In au and years the untyped one-centre search reaches the law's error at once with a^{3/2}, a coincidence of the units.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-13-kepler-units.jpg"><img src="../assets/gallery/search-13-kepler-units.jpg" alt="Each formula's error before and after a change of units, and the GM implied by the one-centre front"></a><br><b>A law, or a coincidence of the units.</b> Every formula of the fronts, its error in the units searched against its error after converting the inputs and its declared-dimension constants: typed formulas lie on the diagonal, untyped ones 10⁶ to 10¹⁹ above it. Right: with the planets alone, typing forces a constant of the sort L³T⁻²; the front's laws read it as 39.51–39.53 au³ yr⁻² (one, of 7 nodes, as 39.29), within the planets' Jacobi μ, against the Sun's 39.4769.</td>
</tr>
</table>

### 13.4 A Body Learns to Move

The robotics domain's rabbit, 1.69 kg hopping on the Moon, has its controller's ten gains tuned by five searches of heuresis, and then its gains and its speed searched against the power it draws by NSGA-II and SMS-EMOA. A fall or a tip-over is a failure with its reason, and the body's physics is the domain's. The record is [README.md](../research/experiments/2026-11-05-a-body-learns-to-move/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-14-rabbit-convergence.jpg"><img src="../assets/gallery/search-14-rabbit-convergence.jpg" alt="The best feasible cost of transport over trials for five searches tuning the rabbit's gains"></a><br><b>Five searches teach the rabbit to hop at 0.6 m/s.</b> The best feasible cost of transport (median and quartiles of 8 seeds) over 800 trials of 8.5 s each, the speed within 3 cm/s, the apex within 2 cm of 12 cm and the pitch within 20°. The default gains pitch to 55° there. CMA-ES ends best (median 1.441), the (1+1)-ES gets there first, DE and PSO follow, and random search stalls at 1.655. Below, the share of seeds with a feasible gait: one CMA-ES seed never found one.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-15-rabbit-budget.jpg"><img src="../assets/gallery/search-15-rabbit-budget.jpg" alt="Each search's trials by what became of them, and each seed's final cost"></a><br><b>Where the trials go.</b> Of random search's trials 69 % fell or tipped over and 3.6 % hopped as asked. The (1+1)-ES keeps 79 % of its trials feasible by staying near what works; CMA-ES spends 23 % on falls while it spreads. Right, each seed's best feasible cost of transport at the end, against the median.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-16-rabbit-gains.jpg"><img src="../assets/gallery/search-16-rabbit-gains.jpg" alt="The best gains of every run on the unit box, with the build's defaults ringed"></a><br><b>The gains the searches settled on.</b> Each run's best feasible gains, coloured by search, on the ranges searched; the build's defaults ringed, the best of all runs in a diamond. The searches agree on a longer virtual leg (0.211 m against 0.20), the ankle stretched further in a hop (about 80° against 70°) and a smaller placement gain (about 0.067 s against 0.09); the other gains spread.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-17-rabbit-front.jpg"><img src="../assets/gallery/search-17-rabbit-front.jpg" alt="Speed against mean electrical power: the front of NSGA-II and SMS-EMOA, with lines of equal cost of transport"></a><br><b>Faster costs power.</b> The speed reached against the mean electrical power, the gains and the speed asked searched together by three runs each of NSGA-II and SMS-EMOA (2 000 trials, μ = 40). The front runs from 0.12 m/s at 1.42 W to 0.99 m/s at 3.80 W, about a third below the default gains (hollow) at the speeds they manage; grey rays are lines of equal cost of transport. Right, each run's hypervolume.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-18-rabbit-strobes.jpg"><img src="../assets/gallery/search-18-rabbit-strobes.jpg" alt="Strobes of four gaits of the front, side view"></a><br><b>Four gaits of the front.</b> The slowest, the fastest and two between, each drawn every 0.2 s over 2.5 s of its measured window, from the side: the torso, the hind leg of thigh, shank and long foot, the foreleg, and the centre of mass dashed. The fastest hops highest (13 cm) and pitches to the 20° bound.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-19-rabbit-before-after.jpg"><img src="../assets/gallery/search-19-rabbit-before-after.jpg" alt="The default and the tuned gains at 0.6 m/s: strobes and the pitch over time"></a><br><b>Before and after.</b> Asked to hop at 0.6 m/s, the default gains pitch nose-down to 55° in their first hops as they gather speed. The tuned gains (CMA-ES's best) hold the pitch within 7° and reach 0.61 m/s at 2.29 W, a cost of transport of 1.36 against 1.89.</td>
</tr>
</table>

### 13.5 Fronts in Three Objectives

NSGA-II, NSGA-III, MOEA/D (Tchebycheff and PBI) and SMS-EMOA, all of heuresis's `multiobjective` module, on DTLZ1, DTLZ2 and DTLZ7 in three objectives and ZDT1 and ZDT3 in two, with 15 seeds each ([the record](../research/experiments/2026-11-05-fronts-in-three-objectives/README.md)). The pictures are drawn by `figures.py` from `results/`.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-20-fronts-dtlz1-dtlz2.jpg"><img src="../assets/gallery/search-20-fronts-dtlz1-dtlz2.jpg" alt="Final populations of five multi-objective searches on the fronts of DTLZ1 and DTLZ2 in three dimensions"></a><br><b>Five searches on DTLZ1 and DTLZ2.</b> The final population of each algorithm's median run (by hypervolume) after 40 000 evaluations, against the true front drawn as a surface: DTLZ1's simplex, behind 11⁵ − 1 local fronts, and DTLZ2's octant of the sphere. NSGA-III and MOEA/D with PBI sit on the 91 Das–Dennis directions. MOEA/D with Tchebycheff gathers its points in rings, and SMS-EMOA crowds DTLZ2's edges. NSGA-II spreads them unevenly. The note above each panel gives the median, over 15 seeds, of the hypervolume as a share of the front's (exact, by heuresis's sweeps).</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-21-disconnected-fronts.jpg"><img src="../assets/gallery/search-21-disconnected-fronts.jpg" alt="Final populations on the four patches of DTLZ7 and the five segments of ZDT3"></a><br><b>Disconnected fronts.</b> DTLZ7's front is four patches, the product of the running records of t(1 + sin 3πt) with themselves, and ZDT3's is five segments. Both fronts and their hypervolumes were derived for this study. Every search covers all four patches in at least 14 of 15 runs. SMS-EMOA reaches the highest hypervolume (0.968 of the front's) with the evenest share of points among the patches. MOEA/D with PBI puts 2, 7, 7 and 32 points on them. On ZDT3 SMS-EMOA is again first (0.9976) and MOEA/D with PBI last (0.9723).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-22-convergence.jpg"><img src="../assets/gallery/search-22-convergence.jpg" alt="Hypervolume ratio and IGD against evaluations for five algorithms on five problems"></a><br><b>How fast each search approaches the front.</b> The hypervolume as a share of the front's (top) and IGD to a dense sample of the front (bottom), against evaluations: the median over 15 seeds, with the interquartile range as a band. The dashed line marks the same measures of μ points lying evenly on the front. On DTLZ2, NSGA-III and MOEA/D with PBI converge exactly onto it (0.869), and SMS-EMOA passes it (0.892) at the price of a worse IGD. On DTLZ1, NSGA-II is the slowest and fails in one run of 15.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-23-spread-on-the-simplex.jpg"><img src="../assets/gallery/search-23-spread-on-the-simplex.jpg" alt="Final points of five searches projected onto the simplex among 91 reference directions"></a><br><b>Where the points go among the 91 directions.</b> The final populations of the median runs on DTLZ1 and DTLZ2, each point projected along its ray from the origin onto the simplex. Rings mark the Das–Dennis directions (p = 12). NSGA-III and MOEA/D with PBI occupy all 91. MOEA/D with Tchebycheff occupies 49, since its optimum for a weight w lies on the ray through (1/w₁, 1/w₂, 1/w₃), not through w. SMS-EMOA occupies 84 on DTLZ1 and 56 on DTLZ2, where it favours the edges. A direction counts when heuresis's NSGA-III association assigns it a point within 0.01 of the front.</td>
</tr>
</table>

### 13.6 Repertoires of an Arm

Quality-diversity on heuresis's planar arm of twelve joints ([the record](../research/experiments/2026-11-05-repertoires-of-an-arm/README.md)). Six searches look for the evenest arm for every place its tip can reach; every evaluation of every search is offered to one grid of 50 × 50 cells, so that all are measured alike. The pictures are drawn by `figures.py` from `results/`.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-24-repertoire-maps.jpg"><img src="../assets/gallery/search-24-repertoire-maps.jpg" alt="Six maps of the arm's reachable disc, coloured by the spread of the best arm's joint angles in each cell"></a><br><b>Six searches illuminating an arm's reach.</b> The disc is where the tip of heuresis's planar arm of twelve joints can be put. Each cell holds the evenest arm a search evaluated there, coloured by the standard deviation of its joint angles (dark is even). MAP-Elites with iso+line variation covers 96.9% of the 2 040 reachable cells, and CVT-MAP-Elites 98.6% of its own 1 000 Voronoi cells. Novelty search also covers 96.9% but keeps poorer arms, and random search and CMA-ES each reach about half the disc. The dark curve is the family of arms whose angles are all equal: CMA-ES, which minimises the spread alone, finds it and little else. The median run of 15 is shown, after 100 000 evaluations each.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-25-arms.jpg"><img src="../assets/gallery/search-25-arms.jpg" alt="Arms of the MAP-Elites repertoire drawn joint by joint for places on rings about the base"></a><br><b>A repertoire of arms.</b> Elites of the median MAP-Elites run (iso+line, 100 000 evaluations), drawn joint by joint for 32 places on two rings about the base. Beside them, on one scale, are three arms for each of five rings. Arms that reach near the base coil into nearly closed polygons, and those that reach the rim are nearly straight. Each arm is labelled with the standard deviation of its angles. The angles come from the run's archive (<code>results/arms.csv</code>).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-26-coverage-and-qd.jpg"><img src="../assets/gallery/search-26-coverage-and-qd.jpg" alt="Coverage, QD-score and the elites' spread of angles against evaluations for eight searches"></a><br><b>How fast each search fills the map.</b> Coverage, the normalised QD-score and the root of the elites' mean variance against evaluations: the median over 15 seeds, with the interquartile range as a band. Iso+line variation reaches 90% coverage after 18 000 evaluations. The best Gaussian mutation (σ = 0.1 rad) needs 43 000, and iso+line keeps evener arms (mean variance 0.039 against 0.048). CVT-MAP-Elites is the fastest to 90% (15 000).</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 13.7 Rugged Landscapes

Kauffman's NK landscapes of twenty bits, from smooth (k = 0) to uncorrelated (k = 19), each counted whole, all 2²⁰ points, by heuresis's `landscapes` module, and seven of heuresis's searches against them ([the record](../research/experiments/2026-11-05-rugged-landscapes/README.md)). The pictures are drawn by `figures.py` from `results/`.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-27-ruggedness.jpg"><img src="../assets/gallery/search-27-ruggedness.jpg" alt="Six panels of ruggedness against k for NK landscapes of twenty bits"></a><br><b>From smooth to rugged, counted whole.</b> The figure shows, against k, five measures of sixty NK landscapes (five per k): the local optima under one-bit flips, the one-step correlation ρ(1), the correlation length, the fitness–distance correlation and the share of the space in the global optimum's basin. A sixth panel gives the autocorrelation along a random walk. At k = 19 the landscape is uncorrelated, and its 49 830–50 119 local optima match 2²⁰/21 = 49 932. Weinberger's ρ(1) = 1 − (k+1)/n, corrected for tables of only 2^(k+1) entries, meets the exact values within 0.004.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-28-performance-against-k.jpg"><img src="../assets/gallery/search-28-performance-against-k.jpg" alt="Gap, rank and success of seven searches against k at two budgets"></a><br><b>Seven searches against ruggedness.</b> Random search, the (1+1) EA, a GA, simulated annealing, tabu search, the compact GA and UMDA each had 5 000 or 50 000 evaluations. Each panel is over fifty runs per k: the gap to the enumerated optimum, the rank of the best point among the 2²⁰, and the share of runs that found the optimum. Tabu search leads at 5 000 evaluations from k = 4 to 10. Annealing on the Lam schedule finds the optimum in every run up to k = 4 at 50 000. At k = 19 nothing does clearly better than random search.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-29-local-optima-and-basins.jpg"><img src="../assets/gallery/search-29-local-optima-and-basins.jpg" alt="Scatter plots of local optima by fitness and basin size for k = 2, 6 and 10"></a><br><b>Local optima and their basins.</b> Every local optimum of three landscapes (instance 0 at k = 2, 6 and 10: 56, 1 577 and 7 351 optima) is placed by its fitness and the size of its basin under steepest descent, and coloured by its Hamming distance to the global optimum (the star). Fitter optima have larger basins (correlation of F with the logarithm of the basin size 0.86–0.89), but from k = 4 on the optima lie at random distances from the best.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 13.8 A Walk past Melbourne's Sensors

The shortest closed walk through the City of Melbourne's 134 pedestrian counters, on geodesics of the WGS 84 ellipsoid, searched by every permutation search of heuresis at a budget of a million evaluations ([the record](../research/experiments/2026-11-05-a-walk-past-melbournes-sensors/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-30-melbourne-best-tour.jpg"><img src="../assets/gallery/search-30-melbourne-best-tour.jpg" alt="The best known closed tour through 134 pedestrian sensors drawn over Melbourne's streets, with the results of 32 restarts"></a><br><b>The best known walk.</b> 26.31 km through all 134 counters of the City of Melbourne's Pedestrian Counting System (positions CC BY 4.0), by iterated local search with white-box 2-opt and double-bridge kicks; 27 of 32 restarts end on it. Distances are Karney's geodesics from the geodesy domain; streets © OpenStreetMap contributors (ODbL), from the data library's city model.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-31-melbourne-tours-by-algorithm.jpg"><img src="../assets/gallery/search-31-melbourne-tours-by-algorithm.jpg" alt="Eight small maps, each the best tour of one search algorithm after a million evaluations"></a><br><b>Each search's best walk.</b> The shortest tour among each algorithm's runs at 10⁶ evaluations: random tours, the Plackett–Luce EDA, the GA with cycle, partially mapped and order crossover, the MAX–MIN ant system, simulated annealing and iterated local search, each a black box on heuresis's ask–tell protocol.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-32-melbourne-convergence.jpg"><img src="../assets/gallery/search-32-melbourne-convergence.jpg" alt="Excess tour length over the best known against evaluations for eight algorithms, log–log"></a><br><b>How fast each search closes in.</b> Median excess over the best known walk, with quartiles, against evaluations (10 seeds; the ant system 5). The ant system, given the distances as its heuristic, leads early and stagnates at 1.7 %; annealing ends best of the black boxes at 2.3 %; the positional Plackett–Luce law barely beats random tours.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 13.9 Search across Machines

How a good individual crosses a structured population, what keeping a generational search in step costs on workers of uneven speed, and how an archipelago's topology and migration interval decide a deceptive search, all on heuresis's own core, with simulated workers in place of a cluster ([the record](../research/experiments/2026-11-05-search-across-machines/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-33-takeover-waves.jpg"><img src="../assets/gallery/search-33-takeover-waves.jpg" alt="Eight heat maps of cells against generations showing the best individual spreading on a ring, a torus, a hypercube and a complete graph"></a><br><b>Takeover waves.</b> Selection alone on graphs of 256 cells (heuresis's cellular populations), each cell ordered by its distance from the first best. When every cell keeps the best of its neighbourhood the wave arrives exactly at each cell's distance; under binary tournaments it lags, by 230 generations against 128 on the ring.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-34-takeover-times.jpg"><img src="../assets/gallery/search-34-takeover-times.jpg" alt="Takeover time against eccentricity and against the number of cells for 25 graphs, with exact expectations"></a><br><b>Takeover time and eccentricity.</b> On all 25 graphs the deterministic takeover equals the eccentricity, found by morphe's breadth-first search. Tournaments, over 20 seeds, follow the exact expectations of two simple chains: two fronts at 5/9 of a cell a generation on rings, the logistic q ← q³ on complete graphs.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-35-synchronisation.jpg"><img src="../assets/gallery/search-35-synchronisation.jpg" alt="Makespan, quality and times to targets against the spread of evaluation durations for three schemes, and six identical runs"></a><br><b>What waiting costs.</b> A GA on Rastrigin's function on 32 simulated workers with lognormal durations. The generational GA's makespan follows the expected maximum of 32 durations, 15 times the ideal at σ = 2; the steady state keeps every worker busy. Right: the generational GA's states identical bit for bit on six placements, the steady state's not.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-36-island-topologies.jpg"><img src="../assets/gallery/search-36-island-topologies.jpg" alt="Success rates of 16 GA islands on deceptive traps by topology and migration interval"></a><br><b>Islands against deceptive traps.</b> 16 GA islands on eight traps of order 5, 40 runs for each topology and interval, with Clopper–Pearson intervals. Isolated islands never succeed and migrating every generation rarely does; at ten generations the hypercube succeeds 17 times and the ring 16, against 10 for one panmictic GA of the same size.</td>
</tr>
</table>

### 13.10 Quantum Search

Quantum search as heuresis states it: a device is a sampler of a law, emulated exactly, never simulated as a quantum computer, and its speed-up is counted in oracle calls; a quantum-inspired algorithm is a product law ([the record](../research/experiments/2026-11-05-quantum-search/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-37-grover-law.jpg"><img src="../assets/gallery/search-37-grover-law.jpg" alt="The probability of measuring a marked point after r Grover iterations, against r and against the rotation angle, with emulated frequencies"></a><br><b>Grover's law and its emulator.</b> sin²((2r + 1)θ), sin²θ = t/N, on N = 4096 points, against the iterations and against the rotation angle, where every t/N falls on one curve. Rings are the frequencies of heuresis's emulator, 4000 measurements each: Σz² = 157.9 on 176 cells, p = 0.83.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-38-grover-adaptive-search.jpg"><img src="../assets/gallery/search-38-grover-adaptive-search.jpg" alt="Oracle calls of Grover adaptive search against the size of the space, beside Dürr and Høyer's bound and random search; threshold descents on a QUBO"></a><br><b>Grover adaptive search in oracle calls.</b> Mean oracle calls to the unique minimum over 200 runs at each size, from 7 at 2⁶ points to 2685 at 2²⁰, below Dürr and Høyer's bound and with a slope tending to ½, against random search's N. Right: the threshold's rank falling on a QUBO of 20 bits, the minimum in a median of 2758 oracle calls.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-39-quantum-inspired.jpg"><img src="../assets/gallery/search-39-quantum-inspired.jpg" alt="Heat maps of the probability of reading each bit as the optimum's for the quantum-inspired EA and PBIL, with convergence curves"></a><br><b>A quantum-inspired search is a product law.</b> Han and Kim's QIEA beside PBIL on the same QUBO: each bit's probability of reading as the optimum's, generation by generation. Its 1 600 000 observed bits equal the product-Bernoulli family's reference draws at sin²φ on the same keyed streams, without one exception.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 13.11 Fitting Neurons

An adaptive exponential integrate-and-fire neuron of the neuroscience domain fitted to its own behaviour by four searches of heuresis, and the repertoire of its firing illuminated by MAP-Elites, from the record [Fitting Neurons, and the Repertoire of Their Firing](../research/experiments/2026-11-05-fitting-neurons/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-40-fitting-neurons.jpg"><img src="../assets/gallery/search-40-fitting-neurons.jpg" alt="Best error so far of CMA-ES, DE, PSO and random search fitting an AdEx neuron, on its rates and on its spike times"></a><br><b>Fitting a neuron to its own behaviour.</b> Four hidden parameters of AdEx (a, τw, b, Vr) fitted to its trains under six currents, five runs of 1000 evaluations each. On the rates (left), CMA-ES matches all twelve exactly in 3 runs by evaluation 490 and DE in all 5 by 867; random search stays above 6 × 10⁻³. On the spike times (right), every CMA-ES run settles in another basin near 0.41 and only DE's seed 3 comes near the truth (0.037); refining CMA-ES's fits of the rates on the spike times reaches 3 × 10⁻³ to 8 × 10⁻³ in 4 of 5 runs. The domain's engine, Dormand–Prince on a 0.1 ms grid.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-41-identifiability.jpg"><img src="../assets/gallery/search-41-identifiability.jpg" alt="Error maps on the a–b and τw–b planes for the rate and spike-time errors, and the relative errors of recovered parameters"></a><br><b>What the rates leave open and the spike times pin down.</b> Both errors on 41 × 41 points of two planes through the truth (star). The rates leave a valley in which a and b trade off: the eight exact fits span a = 1.22–1.91 nS with b ≈ 67.9 − 3.96a pA (correlation −0.9986), while Vr is recovered to 0.26%. The spike-time error is a needle narrower than the grid. The two-stage fits recover every parameter to 0.14% (diamonds; seed 1 drifted to another basin).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-42-firing-repertoire.jpg"><img src="../assets/gallery/search-42-firing-repertoire.jpg" alt="MAP-Elites map of firing rate against interval CV coloured by firing class, coverage curves and class counts"></a><br><b>The repertoire of one model neuron.</b> MAP-Elites over six parameters of AdEx under 500 pA, on a 44 × 30 grid of (rate, CV of the intervals), each cell holding the cell nearest Naud et al.'s tonic neuron that fires so, coloured by its firing class. In 20,000 evaluations it fills 74.5% of the cells against random search's 60.5%; bursting takes 494 cells, adapting 370, tonic 54, initial burst 50 (only between 5 and 12 Hz) and fast 15. Hairline squares: cells only random search found.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-43-firing-classes.jpg"><img src="../assets/gallery/search-43-firing-classes.jpg" alt="Membrane potential traces of five AdEx cells, one per firing class"></a><br><b>Five ways one model neuron fires under the same current.</b> For each class, the elite nearest the class's median behaviour, simulated again for 600 ms under 500 pA, with its parameters: tonic at 11 Hz, fast at 174 Hz, adapting at 23 Hz (its intervals lengthening from 7 to 52 ms), an initial burst (intervals of 17 and 38 ms, then 133 to 166 ms), and, after an opening burst of six, bursts of three spikes every 79 ms with a reset above threshold (Vr −46.7 mV). Recorded every 0.3 ms; spikes drawn to 0 mV.</td>
</tr>
</table>

### 13.12 The Genetic Algorithm as a Population

A genetic algorithm with roulette selection and no crossover is the Wright–Fisher model with selection: heuresis's operators held to the exact Markov chain and to the evolution domain's population genetics, and followed to where the bridge ends, from the record [The Genetic Algorithm as a Population](../research/experiments/2026-11-05-the-genetic-algorithm-as-a-population/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-44-ga-as-wright-fisher.jpg"><img src="../assets/gallery/search-44-ga-as-wright-fisher.jpg" alt="One generation's law of carriers under three selection schemes, and fixation probability of one copy against the scaled selection coefficient"></a><br><b>A genetic algorithm with roulette selection is a Wright–Fisher population.</b> Left: from 10 carriers of fitness 1.5 among 40, roulette gives Binomial(40, 1/3) children (total variation 0.0047 over 200,000 generations), a tournament of two Binomial(40, 7/16), universal sampling only 13 or 14. Right: the fixation probability of one copy, M·u against S = 2Ms, for M = 20 to 200; the GA's runs (20,000 a point) agree with the exact chain within two standard errors at 30 of 32 points, while Kimura's diffusion overestimates by 8.7% where s = 0.4.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-45-drift-and-takeover.jpg"><img src="../assets/gallery/search-45-drift-and-takeover.jpg" alt="Heterozygosity decay under five selection schemes, and takeover curves of the best individual"></a><br><b>Drift without fitness, takeover with it.</b> Left: the mean heterozygosity of a neutral label among 50, 4000 runs a scheme, against (1 − c)^t with c the probability that two children share a parent. Roulette and the evolution domain's Wright–Fisher drift at 1 − 1/M; universal sampling not at all; a tournament of two with the library's ties to the earlier index at c = 0.0267 (measured 0.0274), a third faster, and with fresh ties at 1/M again. Right: takeover from one copy among 500, from 5.1 generations (truncation to a quarter) to 18.8 (roulette at s = 1); tournaments and truncation identical at s = 1 and 4.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-46-mutation-selection-balance.jpg"><img src="../assets/gallery/search-46-mutation-selection-balance.jpg" alt="Equilibrium share of ones on OneMax against mutation rate for roulette and tournament selection"></a><br><b>Mutation against selection on OneMax.</b> The equilibrium share of ones in 100 bits under standard bit mutation at rate χ/n, without elites or crossover, against the infinite population iterated exactly on OneMax's classes. Roulette settles at 0.655 at χ = 1 even in an infinite population (independent loci give 2/3), and finite populations fall further short (at χ = ¼: 0.618, 0.709 and 0.755 for M = 20, 100 and 500, against 0.825). The library's GA with tournaments of two holds 0.912 at χ = 1 for M = 100, against 0.930.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 13.13 Tuning an Image Pipeline

eikon's chain for vessels (Frangi's vesselness over a range of scales, hysteresis, growth) tuned by heuresis on synthetic phantoms of exact geometry, a tree of tubes among balls, and the tuned chains held to phantoms not seen in tuning, from the record [Tuning an Image Pipeline on Phantoms](../research/experiments/2026-11-05-tuning-an-image-pipeline/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-47-vessel-chain-front.jpg"><img src="../assets/gallery/search-47-vessel-chain-front.jpg" alt="Dice against clDice of every evaluated chain with the non-dominated sets, and training Dice against worst held-out Dice"></a><br><b>Tuning for overlap and for centrelines, and what does not carry.</b> Left: 800 evaluations each of NSGA-II and random search on two phantoms, with eight parameters of the chain; every tuned chain rejects the balls (Dice 0.93) where the hand-set chain grows into them (0.61). The hypervolumes are nearly equal, 0.9262 and 0.9246. Right: each non-dominated chain held to three phantoms not seen. 60 of NSGA-II's 89 keep nothing at all on phantom 4; all 5 of random search's carry, their worst held-out Dice 0.86 to 0.93.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-48-vessel-reconstructions.jpg"><img src="../assets/gallery/search-48-vessel-reconstructions.jpg" alt="A held-out phantom's slice, projection and truth, and four chains' reconstructions coloured by agreement with the truth"></a><br><b>Four chains on a phantom none was tuned on.</b> Held-out phantom 4: a tree of 15 tubes (radii 0.68 to 2 mm, Murray's law) among four balls at noise σ 0.5, its middle slice, its maximum along y, the truth, and what four chains keep, projected along y. The hand-set chain keeps the tree and grows into the balls, 89% of their voxels (Dice 0.681); NSGA-II's best Dice and CMA-ES's seed 2 keep the tree alone (0.935, 0.934); NSGA-II's best mean, as good as they on the training phantoms, keeps nothing.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-49-vessel-chain-score.jpg"><img src="../assets/gallery/search-49-vessel-chain-score.jpg" alt="Convergence of CMA-ES, random search and NSGA-II on one score, and histograms of the scores of their evaluations"></a><br><b>One score, on a landscape of plateaus.</b> Left: 1 − (Dice + clDice)/2 on the training phantoms; CMA-ES reaches 0.0388–0.0398 in 320 evaluations, random search 0.0398–0.0441. Right: where the evaluations fell. Of random search's 1760, 46% keep nothing and 19% lie on the plateau of the tree with the balls, and only 0.5% score below 0.05; CMA-ES's runs straddle the plateaus (1.8% below 0.05). The searches gain little over random search because the score is three plateaus and a cliff.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 13.14 Designing a District

The blocks between Swanston and Russell Streets, Flinders Lane and Bourke Street, in Melbourne's Hoddle Grid, are redesigned as one search. Its decisions are of three kinds: each of 61 parcels' storeys and use, and eleven links of the walking network. Its five measures each come from the model that owns them:
- floor area, from architecture's massing;
- winter sun on the public ground, with the astronomy domain's Sun and the study's own shadows;
- heating, from architecture's environment;
- walks from homes to shops and open space, on urban science's district;
- the mix of uses, by urban science's Definition 2.6.

NSGA-III, MOEA/D, random search, NSGA-II and MAP-Elites search it, all on heuresis. This is a study of methods on a real place, not a planning proposal ([the record](../research/experiments/2026-11-05-designing-a-district/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-50-district-as-built.jpg"><img src="../assets/gallery/search-50-district-as-built.jpg" alt="The blocks between Swanston and Russell Streets in three dimensions, coloured by use, with their shadows at noon on 21 June"></a><br><b>The district as built.</b> Sixty-one buildings, coloured by their predominant use in the City of Melbourne's latest CLUE census and raised to its floors above ground × 3.2 m. Around them the context stands pale, cut away in front, and the shadows are those of noon on 21 June. Beside them are the five measures as built: 440,046 m² of floor (plot ratio 8.2), 50,512 m²·h of winter sun on the public ground, 72.7 Wh per m² of heating, a 234 m walk from home to shop and open space, and a mix of 0.45 nats. Buildings and streets come from OpenStreetMap through the data library's city model, the Sun from the astronomy domain; drawn by the painter's algorithm in matplotlib.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-51-decisions-and-sun.jpg"><img src="../assets/gallery/search-51-decisions-and-sun.jpg" alt="A plan of the parcels' storey bounds, the walking network and the candidate links, beside a map of winter sun hours on the ground"></a><br><b>The decisions, and the winter sun as built.</b> On the left, each parcel's bound on its storeys and the walking network as the urban-science domain builds it, with its blocks that are 2-cells and those it leaves as holes. Over them run the eleven candidate links: eight blind lanes carried through to the street beyond, and three passages through blocks. On the right, the hours of sun between 10:00 and 14:00 on 21 June on 5,831 samples of unbuilt ground. Swanston Street keeps its sun, while Bourke Street and Flinders Lane lie in the shadow of the buildings to their north.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-52-front-parallel.jpg"><img src="../assets/gallery/search-52-front-parallel.jpg" alt="Parallel coordinates of the five-objective front with six chosen designs highlighted"></a><br><b>The five-objective front.</b> NSGA-III's 209 feasible non-dominated designs after 210 generations of 210 (seed 1), each a line across five axes with the better end up. Six designs are drawn in colour: the best in each measure, and the balanced design whose largest normalised objective is least. The district as built is dashed. 192 of the 209 designs are better than it in all five measures, and all meet the study's assumed constraints, which it does not (open space ≥ 15% of the land, homes ≥ 20% and shops 5–20% of the floor).</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-53-front-pairs.jpg"><img src="../assets/gallery/search-53-front-pairs.jpg" alt="A lower-triangular scatter matrix of the five measures for two fronts"></a><br><b>Trade-offs, two measures at a time.</b> The ten pairs of the five measures for the fronts of NSGA-III (teal) and MOEA/D (amber), seed 1, with the six chosen designs ringed and the district as built a star. Floor area trades most plainly against winter sun. MOEA/D's designs gather at the extremes, where its Tchebycheff directions point, and NSGA-III's spread through the middle.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-54-six-designs.jpg"><img src="../assets/gallery/search-54-six-designs.jpg" alt="Six designs of the district in three dimensions, in one view and scale"></a><br><b>Six designs from the front.</b> The most floor holds 1.57 million m² with almost exactly the winter sun of the district as built (50,400 against 50,512 m²·h). The most winter sun has 196,400 m²·h, and the least heating 41.5 Wh/m². The shortest walks average 23 m, and the most mixed reaches 1.03 nats. The balanced design has 1.07 million m², 164,856 m²·h of sun and a 157 m walk. All six are drawn in one view and scale, with their shadows at noon on 21 June; a link made is dashed. Most of them give the northern half-block to open space and build towers to its south.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-55-two-objectives.jpg"><img src="../assets/gallery/search-55-two-objectives.jpg" alt="NSGA-II's floor-against-sun fronts for three seeds beside NSGA-III's projected front, with three designs"></a><br><b>Two objectives: floor against winter sun.</b> Asked only these two, NSGA-II's three seeds draw nearly one curve, from 652k m² of floor with 228k m²·h of sun to 2,063k m² with 49.5k m²·h, the sun the district has as built. The five-objective front, seen in the same plane, lies well inside it: hypervolume 0.725 ± 0.021 against 0.509 ± 0.019. What NSGA-II gains here it pays for in the walks and the mix, which it does not see. Three of its designs are drawn alongside.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-56-hypervolume.jpg"><img src="../assets/gallery/search-56-hypervolume.jpg" alt="Hypervolume against evaluations for NSGA-III, MOEA/D and random search"></a><br><b>How far each search got.</b> The exact five-objective hypervolume (WFG), normalised by the union of the final fronts with the reference point 1.1, every 5 generations for three seeds each. MOEA/D ends highest at 0.691 (mean), NSGA-III at 0.575 and still rising, and random search at 0.139, its whole archive counted. Each run had 44,100 evaluations, on four threads with keyed draws, so a run is the same on any number of threads.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-57-repertoire-atlas.jpg"><img src="../assets/gallery/search-57-repertoire-atlas.jpg" alt="An atlas of small district drawings arranged by plot ratio and open share"></a><br><b>A repertoire of districts.</b> MAP-Elites over plot ratio (0–32) and the share of the land open to the public (0.05–0.65), in 16 × 12 cells. In each cell is drawn the design that keeps the most winter sun on the public ground, with homes ≥ 20% and shops 5–20% of the floor. After 84,000 evaluations it filled 156 cells (81%). Read along a row, the atlas shows where floor can be added at a given share of open ground, and what each addition costs in sun.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-58-repertoire-map.jpg"><img src="../assets/gallery/search-58-repertoire-map.jpg" alt="A map of the best winter sun over plot ratio and open share, with coverage and QD-score curves"></a><br><b>What the repertoire says.</b> The best winter sun found in each cell, relative to the district as built, on a scale diverging at 1. It ranges from 0.81 in the densest cell with the least open space to 5.1. At the density and the open share as built, the best design keeps 1.47 times the sun; with 15% open space at the same density, 1.88 times. NSGA-III's front is overlaid. Coverage and QD-score (426.8) are shown against evaluations.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-59-where-height-goes.jpg"><img src="../assets/gallery/search-59-where-height-goes.jpg" alt="Plans of the parcels' median storeys and most frequent use over the front"></a><br><b>Where the front puts height, and what it gives to the public.</b> Over NSGA-III's 209 designs, each parcel's median storeys when built (left), and its most frequent use with how often it is given to open space (right). The front gives a median 94% of the northern half-block, Little Collins to Bourke Street, to the public, and builds a median 42 storeys between Collins and Little Collins Streets. In the Southern Hemisphere's winter the Sun stands low in the north, 28.5° at noon on 21 June, so a low northern edge lets it reach the ground.</td>
</tr>
</table>

### 13.15 A District's Economy: the Problem

The ground floors of the blocks between Swanston and Russell Streets, Flinders Lane and Bourke Street, in Melbourne's Hoddle Grid, are set as one problem for three studies. Their models of the people differ: none, a fluid with its circulation, and a field theory with an action. Each of the 61 frontages takes a kind and its weekday and weekend hours, and eleven links may be made. The value is the week's gross operating surplus: the margin on what passers spend at open frontages, with catalysis between neighbouring kinds from CLUE's co-location quotients and competition along a street. The people come from the City's counters, read as tides by the urban-science domain. A study supplies only the passers at each frontage and hour; the rest is shared ([the record](../research/experiments/2026-11-05-a-district-economy-the-problem/README.md)). This is a study of methods on a real place, not a planning proposal.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-60-district-economy-the-problem.jpg"><img src="../assets/gallery/search-60-district-economy-the-problem.jpg" alt="A plan of the district's 61 frontages coloured by kind, with party walls, catalysis reach, candidate links and counters, beside the kinds' co-location quotients and their hours as built"></a><br><b>The problem the three studies share.</b> The district is turned so that Flinders Lane is on the left and Bourke Street on the right. Its 61 ground floors are coloured by their kind as built, read from CLUE's 2024 establishments: 18 food and drink, 14 retail, 13 services, 4 office lobbies and 12 vacant. Each frontage sits at the middle of its main facade, sized by its length, as the urban-science domain's city network reads it from architecture's massing. Dark lines join the 54 pairs of parcels that share a wall, and faint ones the frontages within 60 m of one another along the network. The eleven candidate links are in sand, and the City's counters are blue squares. On the right are the co-location quotients of the kinds among 10,534 establishments: retail beside retail 2.67, food beside food 1.54, culture beside culture 7.7, retail beside food 1.22. Their logarithms are the catalysis. Below them are the kinds' hours as built, OpenStreetMap's medians on five Melbourne streets.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-61-the-people-of-the-district.jpg"><img src="../assets/gallery/search-61-the-people-of-the-district.jpg" alt="The mean weeks of the area's counters, the week's lines of the Town Hall counter, multitaper spectra with their red-noise levels, and each counter's response to rain and holidays"></a><br><b>The people of the district.</b> 55 counters over the 52 weeks from 27 October 2025 are read as tides by the urban-science domain: 46 constituents each, fitted to the counts with the public holidays left out, explaining a median 88% of the variance. The mean week (top left) has one crest a day. On Swanston Street at the Town Hall it reaches 3,400 people an hour at 13:15 on a weekday and 3,841 at the weekend. By Courtier's form 44 of the 55 counters are diurnal. The week's lines (top right) give the mean 60% of the Town Hall's power and the day's first harmonic most of the rest. The multitaper spectra (bottom left) rise above their red-noise levels at the day's harmonics. Every counter loses people in the rain (median −17% a mm, significant at 54). A holiday empties Collins Place's offices by 56% and fills Hamer Hall by 55%.</td>
</tr>
</table>

### 13.16 A District's Economy without a Model

The first of three studies of [the shared problem](../research/experiments/2026-11-05-a-district-economy-the-problem/README.md): the people come from the data alone. Their passers at each frontage are kriged from the City's counters on tyche's Gaussian conditioning. A plan changes them only by a stated, cross-sectional correlation with the open establishments nearby, with no conservation and no network. The value is then searched as a black box by heuresis's GA, separable CMA-ES on a relaxation, Bayesian optimisation on a random embedding, MAP-Elites, NSGA-II and random search, at equal budgets over five seeds, with a GA started from the plan as built beside them ([the record](../research/experiments/2026-11-05-a-district-economy-without-a-model/README.md)). This is a study of methods on a real place, not a planning proposal.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-62-people-without-a-model.jpg"><img src="../assets/gallery/search-62-people-without-a-model.jpg" alt="Four maps of the district with kriged footfall on its segments at Monday 08:00, 13:00, 19:00 and Saturday 14:00, beside a leave-one-out scatter and a profile likelihood"></a><br><b>The people without a model.</b> ln(1 + count) is kriged in the plane at each hour of the mean week from 55 counters. The likelihood chooses an exponential covariance of 300 m, half of it a nugget. Drawn at the segments' middles, the field is smooth: at 300 m the area is one neighbourhood, and a lane gets the numbers of the streets beside it. Leaving each counter out in turn gives an error of 0.94 in ln(1 + count) and R² 0.73, with the predictions drawn towards the mean; the median ratio of predicted to observed weeks is 0.99. The squares are the counters' measured values at the same hour.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-63-searches-compared.jpg"><img src="../assets/gallery/search-63-searches-compared.jpg" alt="The best value found against evaluations for seven searches at 20,000 and at 400 evaluations, medians and ranges over five seeds"></a><br><b>Six searches of one black box, and a GA that starts from the plan as built.</b> The plan as built earns A$ 9,400 a week under these flows. Random search never reaches it in 20,000 evaluations: its best plan loses A$ 99,000. CMA-ES on the 621-dimensional relaxation leads the cold searches at a median of A$ 160,000, the GA follows at 143,000, and MAP-Elites and NSGA-II, which spend their evaluations on other things, reach 64,000 and 53,000. At 400 evaluations every cold search is below the plan as built, and Bayesian optimisation is the least bad. The GA started from the plan as built (dashed) passes it in its first generation and ends at 188,000.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-64-best-plan-map.jpg"><img src="../assets/gallery/search-64-best-plan-map.jpg" alt="Two maps of the district's frontages by kind, as built and in the best plan, sized by spending, with the value's parts and the frontages by kind"></a><br><b>The best plan: a retail monoculture.</b> The best plan found earns A$ 192,000 a week by turning the district to retail: 39 frontages against 14, food and drink 18 to 2, services 13 to 1. Its spending, A$ 1.21 million a week, gathers where Swanston Street meets Bourke Street, where the kriged people are most numerous. The shared value makes this so. Retail pays from fewer passers on fewer staff, and retail beside retail has the strongest catalysis of the kinds (CLQ 2.67). The mix falls from 0.88 to 0.30 nats, and the walk to food and drink rises from 101 m to 300 m.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-65-week-of-the-best-plan.jpg"><img src="../assets/gallery/search-65-week-of-the-best-plan.jpg" alt="Rasters of each frontage's open hours across the week, as built and in the best plan, above the district's hourly spending and people"></a><br><b>The week of the best plan.</b> Each row is a frontage, south to north. It is coloured while open and pale while its kind is held but shut. The best plan's retail opens through the day, mostly from 7–9 until 17–20, and from the late morning at the weekend. It shuts the evenings, whose thinner crowds do not pay for two staff. Below, the district's spending doubles at every hour and follows the people's tide. The people themselves move by 1.5% under the plan, drawn from nowhere by the empirical rule.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-66-spending-lines.jpg"><img src="../assets/gallery/search-66-spending-lines.jpg" alt="The week's Fourier lines of the spending for three plans on a log scale, their shares of the power, and the mean weekday and weekend day"></a><br><b>The spending in the frequency domain.</b> By Parseval the power of the spending's 168 hours is the sum of its lines on the week's circle. The mean line's share is the spread, 1/(1 + CV²); then come the day's harmonics (shaded), and the week's other lines, the weekday against the weekend. The best plan keeps the week's shape as built: spread 0.41 against 0.42, about 69 effective hours of 168. The most spread of NSGA-II's plans that still earn as much as built reaches 0.56, 95 hours, by taking a quarter of its spending in the evening. In every plan the week's other lines hold 1–2.5% of the power. A plan without a model cannot bring people at the weekend who are not counted there.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-67-repertoire-evenings-weekends.jpg"><img src="../assets/gallery/search-67-repertoire-evenings-weekends.jpg" alt="MAP-Elites' map of the best value over the evening share and weekend share of the spending, beside each search's QD-score and coverage"></a><br><b>A repertoire of evenings and weekends.</b> MAP-Elites keeps the best plan for each share of the spending taken in the evening and at the weekend. In 20,000 evaluations it fills 112 of 144 cells, 101 of them with a plan worth more than nothing. The district earns most when a quarter to two fifths of its spending is in the evening and a fifth to a third at the weekend. Fifty cells with at least 30% in the evening keep a positive value. Binned in the same grid, every evaluation of the other searches illuminates two to eight times less (QD-score 3,245 against 389–1,393). The GA from the plan as built never leaves the plan's own balance of the week.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-68-value-spread-mix.jpg"><img src="../assets/gallery/search-68-value-spread-mix.jpg" alt="The non-dominated plans in value against spread, coloured by mix, for five searches, beside their hypervolumes"></a><br><b>Value against spread and mix.</b> These are the non-dominated plans among every evaluation of each run, coloured by their mix. The high values (CMA-ES's triangles, the GAs' squares and diamonds) are retail and pale, with little mix. NSGA-II's dark circles reach spreads of 0.67 and mixes of 1.4 at a loss. The most mixed of its plans that earns as much as built has 1.26 nats and A$ 22,000 a week, a ninth of the best. The GA from the plan as built climbs while keeping the plan's week. By hypervolume CMA-ES's fronts lead (0.50), then the GA (0.31) and NSGA-II (0.23): in 20,000 evaluations NSGA-II has not climbed far enough in value for its spread and mix to count.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-69-where-it-is-blind.jpg"><img src="../assets/gallery/search-69-where-it-is-blind.jpg" alt="A map of the district with the candidate links sized by the share of shortest walks they would carry and the frontages coloured by how their walks change, beside bars of each link's share of walks and its change in value"></a><br><b>Where a plan without a model is blind.</b> Without a model a link changes nobody's way. The value sees only the link's cost, A$ 300–2,300 a week, and the catalysis of the frontages it brings nearer. On the network it is otherwise. Athenaeum Place carried through to Collins Street would carry 14.0% of the people's shortest walks between frontages, and Baptist Place 11.6%; the first would move the walks past 34 of the 61 frontages by a tenth or more (the map). Nor is anybody conserved, and the kriging gives the area's one lane as many people as Bourke Street. These are what the fluid and field models of the next two studies are for.</td>
</tr>
</table>

### 13.17 A District's Economy as a Flow

The same district as [the shared problem](../research/experiments/2026-11-05-a-district-economy-the-problem/README.md): the ground floors of the blocks between Swanston and Russell Streets, Flinders Lane and Bourke Street, in Melbourne's Hoddle Grid. Its people are modelled as a conserved flow on the streets: many streams of trips, each choosing its way by a logit over every walk, wider streets preferred as a fluid's flux prefers a wider channel. The flow is calibrated hour by hour to the City's counters, each way, and its net flow is split by the economics domain's circulation into a driven part and eddies round the blocks. The flow is linear in its sources and the value is a sum over the week's hours, so a frontage's best response is exact. A sweep of such best responses, 367 evaluations, finds more than study (1)'s black-box searches find in 20,000. This is a study of methods on a real place, not a planning proposal ([the record](../research/experiments/2026-11-05-a-district-economy-as-a-flow/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-70-the-district-as-a-network.jpg"><img src="../assets/gallery/search-70-the-district-as-a-network.jpg" alt="The walking network of the blocks between Swanston and Russell Streets drawn by walkable width, with floor, establishments, counters, entrances and candidate links, beside the calibration over the route choice's parameter"></a><br><b>The district as a network.</b> The 412 segments as built are drawn by walkable width, after Hoddle's 99 ft streets and 33 ft little streets (assumptions): Swanston Street 12 m, the main streets 9 m, the little streets 4 m, the lanes 3.5 m. On their junctions stand 2.68 million m² of work floor and 0.23 million m² of homes, and CLUE's 1,581 trading establishments outside the 61 parcels. The City's 16 counters inside the box are marked, with the 24 entrances where the streets leave it and the eleven candidate links. Right: the leave-one-counter-out R² of the counters' mean weeks against the route choice's θ. It is 0.51 at 0.02 per metre, and below 0.01 the sums over walks diverge.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-71-counters-and-flow.jpg"><img src="../assets/gallery/search-71-counters-and-flow.jpg" alt="Sixteen small panels of counters' mean weeks, observed against the fitted flow"></a><br><b>The counters and the flow fitted to them.</b> The 16 counters' mean weeks over the reference year, from 27 October 2025, public holidays left out. Beside them, the model fitted hour by hour by non-negative least squares to each way, and the model fitted with each counter left out. The gross R² is 0.72 fitted and 0.53 left out, and 0.83 and 0.73 in ln(1 + count). Elizabeth Street at 197 (0.98) and the Town Hall on Swanston Street (0.95) are fitted best. Royal Lane and Flinders Street at ACMI are fitted worst, where the model's patterns of trips do not reach. The model keeps the midday crest but smooths the commuters' shoulders.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-72-people-on-the-streets.jpg"><img src="../assets/gallery/search-72-people-on-the-streets.jpg" alt="Four maps of the walkers' gross flow on every segment at four hours of the week, and a bar chart of the streams of trips"></a><br><b>People on the streets, as built.</b> The walkers' gross flow on every segment at Wednesday 08:00, noon and 17:00 and Saturday 14:00: 268k, 739k, 677k and 807k walker-segments an hour. Elizabeth, Collins and Little Collins Streets carry the most, near 0.6 million a week a segment. Right: what the fitted streams are. Trips through the box from one entrance to another are 46% of the week's walking, trips between its buildings 40%, visits to the open shops and back 9% (a share set as an assumption, since the counters cannot tell it) and arrivals at work 5%.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-73-circulation.jpg"><img src="../assets/gallery/search-73-circulation.jpg" alt="Three maps of the morning's net flow split into its driven part, its circulation round blocks and round holes, above the shares of its energy through the week"></a><br><b>Driven, and eddies.</b> The morning's net flow (Wednesday 08:00, 29% of the gross), split by the economics domain's circulation with conductance width/length. Its driven part, the flow a Darcy fluid with the same sources would carry, holds 96.5% of the energy and runs inward to the offices, at most 1,991 people an hour on a segment. The circulation round the blocks (1.6%; blocks shaded by their sense) and round the blocks the domain leaves as holes (2.0%) is where walkers keep to Swanston and Russell Streets more than a fluid would, at most 261 and 163 people an hour. Below, each part's energy through the week. Weighted by energy it is 96.6% driven. In the quiet hours the trips are symmetric and only a small loop flow is left.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-74-the-tide-of-the-district.jpg"><img src="../assets/gallery/search-74-the-tide-of-the-district.jpg" alt="A co-tidal chart of the district: the daily line's amplitude as width and the hour of its crest as colour on every segment, with the counters compared"></a><br><b>The tide of the district.</b> A co-tidal chart: on every segment, the amplitude of the gross flow's daily line D1 as width, and the hour of its crest as colour. The crest falls between 14:50 and 16:05 on 90% of the segments, earliest on Flinders Lane and the southern streets. The lines are solved as phasors: the flow is linear in its sources, so each line is the sum of the sources' lines times their responses. Right: at the 16 counters the model's amplitudes follow the observed ones (correlation 0.74). Its crests do not: they lie at 15:11 to 15:56 against the counters' 14:02 to 17:59, since the model has one tide for the whole district.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-75-what-the-structure-bought.jpg"><img src="../assets/gallery/search-75-what-the-structure-bought.jpg" alt="Anytime curves of six searches against evaluations, and each seed's best value at two budgets"></a><br><b>What the structure bought.</b> The best value found against evaluations of the value (168 margins of an hour each), median and range of seeds 1–5, for study (1)'s black-box searches and three that use the model's structure. One sweep of exact best responses from the plan as built (BR, 367 evaluations) reaches 448,443 A$ a week on average. That is more than separable CMA-ES (393,140), the GA (363,283) or the GA from the plan as built (350,567) reach in 20,000. BR stops by itself at 480,589 ± 13,741, after 11,744 to 13,579 evaluations. Kernels biased by each frontage's marginal value lift the GA to 448,738 ± 3,663. The plan as built is worth 93,372.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-76-the-plans-and-their-spending.jpg"><img src="../assets/gallery/search-76-the-plans-and-their-spending.jpg" alt="Three plans of the frontages coloured by kind, with arrows of spending entering them from the street"></a><br><b>The plans and their spending.</b> The plan as built (93,372 A$ a week), the best black-box plan (CMA-ES, 419,898) and the best plan (BR, 490,616), each frontage coloured by kind. Arrows show the week's spending entering each frontage from its street. The best plan puts retail in 31 frontages, open 08:00 to 21:00 or later, and makes three links (dashed). It takes in 857k a week on Swanston Street and 634k on Collins Street, and leaves the lanes vacant. Value alone makes a monoculture: the mix falls from 0.88 to 0.08 nats, because the shared problem's catalysis of retail by retail outweighs competition.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-77-the-week-of-the-plans.jpg"><img src="../assets/gallery/search-77-the-week-of-the-plans.jpg" alt="The week's passers, spending and open frontages for three plans, and the spending's lines of the week"></a><br><b>The week.</b> The people passing the 61 frontages, the spending they leave and the trading frontages open, hour by hour, for the three plans. The passers barely change (−1.5% under the best plan), while the spending more than doubles. The best plan's spending fills 82.1 effective hours of the week against 70.3 as built (spread 0.489 against 0.419) and moves into the evening (19.9% against 15.2%). Right: the spending's lines of the week (Parseval, log scale). The daily lines' share falls from 0.57 to 0.49 and the week's other lines rise.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-78-what-a-link-does.jpg"><img src="../assets/gallery/search-78-what-a-link-does.jpg" alt="Bars for each of eleven candidate links: walkers on it, passings it moves at the frontages, and its change in value"></a><br><b>What a link does.</b> Each candidate link made alone with the plan as built: the walkers it carries (8,400 to 88,300 a week) and the passings it moves at the frontages. Ten of the eleven draw more walkers off the frontages' streets than they bring past them. Right: its change in value. As built only the lane to Regent Place pays its way (+263 A$ a week). From the best plan, flipping any link and re-optimising the frontages lowers the value by 431 to 9,186 a week, so the best plan's three links are worth their cost once retail clusters along Collins Street.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-79-the-arrangement-used.jpg"><img src="../assets/gallery/search-79-the-arrangement-used.jpg" alt="The best plan's frontages with their catalysing pairs and party walls, and bars of catalysis's part in the value"></a><br><b>The arrangement used.</b> The best plan's frontages, with the pairs within 127.6 m that catalyse each other, mostly retail with retail, and its party walls. Catalysis is 72% of its value: 352,664 of 490,616 A$ a week, against 70% as built. It puts 74 pairs of one kind on one segment (18 as built), accepting competition where catalysis outweighs it. Party walls join frontages of one kind in 25 of its 26 trading pairs. Relations are the shared problem's: party walls from architecture's massing, affinities ln CLQ of CLUE 2024.</td>
</tr>
</table>

### 13.18 A District's Economy as a Field Theory

The third study of one shared problem, the ground floors of the blocks between Swanston and Russell Streets, Flinders Lane and Bourke Street, in Melbourne's Hoddle Grid. The people are a field on the district's space–time complex: the domain's district, subdivided to 15 m, crossed with the cycle of the week's 168 hours.
- **The action.** Benamou and Brenier's transport with its Fisher information (macroscopic fluctuation theory), continuity by a Lagrange multiplier, the open frontages' attraction as a potential, and sources calibrated to the City's counters.
- **Its exact solution.** The stationary path and the Gaussian measure are solved exactly in Hodge's modes times the week's lines, and conditioned on the 17 counters line by line.
- **The plan.** It is a field coupled to the people, and a heat bath on its exact local conditionals is compared at equal budgets with study (1)'s black-box searches on heuresis.

This is a study of methods on a real place, not a planning proposal ([the record](../research/experiments/2026-11-05-a-district-economy-as-a-field-theory/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-80-the-people-as-a-field.jpg"><img src="../assets/gallery/search-80-the-people-as-a-field.jpg" alt="The district's walking network coloured by the people field's weekly mean, with the counters and the frontages, beside a scatter of left-out predictions"></a><br><b>The people of the district as a field.</b> Passers an hour on a footpath: the stationary path of the action, calibrated to the 17 counters on the network by universal kriging, one line of the week at a time. Leave-one-site-out chose a screening length of 65 m. A counter's week, its site left out, is predicted with a normalised error of 0.449, against 3.38 for the nearest other counter's week, and its weekly total to a factor 1.6. Swanston Street, the grid's spine, is under-predicted by half. The plan as built is worth A$ 159,412 a week on these passers.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-81-the-districts-modes.jpg"><img src="../assets/gallery/search-81-the-districts-modes.jpg" alt="Six eigenmodes of the Hodge Laplacian drawn on the network, beside the spectrum of the degree-one Hodge Laplacian split into gradients, curls and harmonic currents"></a><br><b>The district's modes.</b> Δ₀'s first six modes above its six zero modes, one per component of the network: the numbers of people, conserved by Noether's theorem. Its slowest mode has a wavelength of 2.8 km; 38 modes are slower than the rate μ = 6 an hour at which people leave the street. Beside them, Δ₁'s 1,072 eigenvalues split exactly as Hodge's theorem says: 1,023 gradients (Δ₀'s), 37 curls round the blocks (Δ₂'s) and 12 harmonic currents round the holes. physis's Hodge Laplacians on the urban-science domain's district.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-82-space-time-and-frequency.jpg"><img src="../assets/gallery/search-82-space-time-and-frequency.jpg" alt="A heat map of the field's power by spatial mode and line of the week, the action's filter, four frontages' weeks and the field's lines"></a><br><b>Space, time and frequency.</b> The field's power by spatial mode and line of the week. In time, 57.9% of it is in the mean, 36.5% in the daily line and 3.0% in the modulation of the days. In space, 71.7% is in the kernel and the rest in wavelengths from 2.0 km down to 180 m. The action's filter 1/(iω + Dλ + μ) lags by at most ten minutes, so the week's rhythm is the sources' and the action shapes space, not time.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-83-people-flow.jpg"><img src="../assets/gallery/search-83-people-flow.jpg" alt="The people on the district's streets over the week, a map of Fick's current at Saturday noon, and the counters' measured net flows against it"></a><br><b>People flow.</b> Noether's charge, the people on the district's streets, runs from 14 at night to 6,253 at the Saturday crest, and obeys dN/dt = Σs − μN at every line to 1.5 × 10⁻¹³. Fick's current runs down the density. The counters' directions over the reference year show the commuters' tides instead, up to 880 walkers an hour one way on Swanston Street at 08:00. Fick's current correlates with them at 0.01: the diffusive action knows where people are, not where they are going.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-84-calibration.jpg"><img src="../assets/gallery/search-84-calibration.jpg" alt="Seventeen small panels of counters' mean weeks with left-out predictions, and the calibration grid"></a><br><b>Calibration, line by line.</b> Each counter's mean week, the field's prediction with its site left out, and the nearest other counter's week. Seven of the seventeen are predicted at R² above 0.6, among them 124 Elizabeth Street at 0.95. The failures are the city's own structure: Swanston Street at 0.41–0.42 of its level, and a crossing counter at 2.4 times. The grid of 768 points chose ξ, the ways' conductances, a relative nugget and the source groups (edges, buildings, ways, tram streets).</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-85-the-euclidean-measure.jpg"><img src="../assets/gallery/search-85-the-euclidean-measure.jpg" alt="The standard deviation of the district's common deviation by hour, residual correlations against distance, and a map of the posterior uncertainty at the frontages"></a><br><b>The Euclidean measure.</b> A real week departs from the mean week by a common deviation of 12–15% of the daytime level over 52 weeks, and by a local field with 13% standard deviation. The action's spatial correlation predicts the residuals' pairwise correlations at r = 0.38, carried by co-located counters. What the counters leave unknown at each frontage is a posterior s.d. of a median 27% of its weekly passers. The plans are compared under that uncertainty.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-86-searches-at-equal-budgets.jpg"><img src="../assets/gallery/search-86-searches-at-equal-budgets.jpg" alt="Anytime curves of the heat bath and six black-box searches over five seeds, and their final values"></a><br><b>What the action's structure buys.</b> Five seeds each at 20,000 evaluations. The black boxes, as study (1) runs them: UMDA reaches A$ 578,153 ± 39,658 a week, SA 522,332, CMA-ES 441,839, the GAs about 370,000. The heat bath on the plan field values each frontage's 1.8 million states exactly from the action's locality in space and time. It passes the best of all 30 black-box runs after 761–1,243 evaluations' worth of work, and ends at A$ 691,866 ± 104 in 3,461, from the plan as built or from a random plan alike.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-87-the-plan-and-its-relations.jpg"><img src="../assets/gallery/search-87-the-plan-and-its-relations.jpg" alt="Maps of the frontages' kinds as built and in the best plan, and the catalysis, competition and party walls in the best plan"></a><br><b>The plan, and the relations it uses.</b> The heat bath's best plan is 48 retail frontages, 9 of food and drink and 4 vacant, with two links made, open 08:00–22:00 on weekdays. Under the shared problem's value, retail's catalysis of retail outweighs everything. The plan uses 297 positive catalysis pairs and none negative, and accepts 89 pairs of competitors. Its mix falls from 0.88 to 0.09 nats and access worsens from 151 m to 209 m: a monoculture, the problem's economics searched alone.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/search-88-the-week-of-the-plan.jpg"><img src="../assets/gallery/search-88-the-week-of-the-plan.jpg" alt="Spending, frontages open and passers drawn by hour for three plans, and the week's lines of their spending"></a><br><b>The week of the plan.</b> Spending by hour rises from A$ 869,000 a week as built to A$ 2.79 million. The spread rises from 0.413 to 0.510 (86 effective hours) as longer hours fill the evening. The attraction of the open frontages draws 3.3% more passers past them, worth A$ 47,700 a week to the plan at the study's assumed strength.</td>
<td width="50%" valign="top"><a href="../assets/gallery/search-89-links-and-free-energies.jpg"><img src="../assets/gallery/search-89-links-and-free-energies.jpg" alt="Bars of each link's effect on the passers by linear response, exactly and on the rebuilt complex, beside free-energy curves of the plans against temperature"></a><br><b>Links by linear response, plans by free energy.</b> Each link's effect on the frontages' passers comes from the propagator alone, the connected correlation of the fluctuation–dissipation theorem. It is proportional to the exact effect (Woodbury) frontage by frontage and ranks the links at Spearman 0.95. The domain's rebuilt complex, whose link is a street with its own leaving, drains more. The plans' free energies F_T = E V − Var V/2T, under the week's fluctuations and the posterior: below a risk tolerance of A$ 18,556 a week, the surer plan as built is preferred.</td>
</tr>
</table>

<!-- search case studies: end -->

<!-- agents in the city: begin -->
## 14. Agents in the City

Agent-based models of the urban-science domain ([ADR 0075](../development/decisions/0075-agents-in-the-city.md)), on nomos's agents and tyche's decisions: walkers on the Hoddle Grid's streets, calibrated to the City's counters; households among the centre's dwellings, calibrated to its rents and the Census; and the owners and occupiers of its buildings, calibrated to CLUE's censuses. Each is a record in [research/experiments](../research/experiments/README.md) with its tasks, results and caveats, and the walkers are drawn in the Urban Science Workbench's *Human flow* plug-in. A simulated history is always marked as simulated, never drawn as observed.

### 14.1 Walkers of the Hoddle Grid

The district of [the shared problem](../research/experiments/2026-11-05-a-district-economy-the-problem/README.md), between Elizabeth and Russell Streets and between Flinders Street and Lonsdale Street, walked by agents: urban science's new module `movement` ([ADR 0075](../development/decisions/0075-agents-in-the-city.md)). Each walker has an origin and a target and chooses its way junction by junction by the flow study's logit over walks, read as a Markov chain, so that the walkers' mean is that flow exactly. It walks at its own speed, slowed by the crowd ahead of it, waits at red signals and for room at full streets, and may dwell and walk back. The walkers are driven by the flow study's trips, calibrated to the City's counters each way. Four tasks follow: the mean week; Little Bourke Street closed, as the City's permit closed it for the Lunar New Year of 2017; the festival's crowd that day, fitted to the counters; and the street's regime decided every half hour by POMCP planning on the walkers themselves. This is a study of a model on a real place, not a planning proposal ([the record](../research/experiments/2026-11-05-walkers-of-the-hoddle-grid/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-01-the-walkers-of-a-week.jpg"><img src="../assets/gallery/agents-01-the-walkers-of-a-week.jpg" alt="Two maps of the district's walking network, segments shaded by the walkers entering them over the week, with every walker on the streets at Wednesday 08:30 and Saturday 13:30 as a dot"></a><br><b>Walkers of a mean week.</b> 3,160,120 trips in one simulated week, each an agent of nomos's engine on a synchronous schedule at 2 s steps, its draws keyed by its identity, so that one thread and four give the same run. The segments are shaded by the walkers entering them over the week. The dots are every walker on the streets at Wednesday 08:30 (2,450) and Saturday 13:30 (7,085): walking in deep sea blue, waiting at a signal or for room in plum. Squares mark the 16 counters the trips were calibrated to. The week ran in 203 s on two threads.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-02-the-walkers-and-the-flow.jpg"><img src="../assets/gallery/agents-02-the-walkers-and-the-flow.jpg" alt="A scatter of each segment's weekly walkers against the logit flow on the diagonal, a histogram of standardised deviations against the normal curve, and the hourly lag of walking against the quasi-static flow"></a><br><b>The walkers' mean is the logit flow.</b> Counted by the hour they set out, the walkers' entries have the flow's mean exactly, as the walkers' chain is the logit over walks as a Markov chain. Each segment's week lies on the diagonal: 53,610,965 entries against 53,580,571. Over 118,722 segment-hours the standardised deviations have mean 0.005 and variance 1.027; a walker can enter a segment twice, which makes the counts compound Poisson. Counted by the hour they enter a segment, the walkers lag the quasi-static flow by up to 28,000 an hour at the morning's rise, the time the walking takes. The module's expected flow equals the flow study's own to 9.3 × 10⁻¹⁴.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-03-the-counters-week.jpg"><img src="../assets/gallery/agents-03-the-counters-week.jpg" alt="Six counters' weeks: counted, the logit flow and the walkers, hour by hour"></a><br><b>The counters' week, counted and walked.</b> Six of the 16 counters through the mean week: counted over the reference year from October 2025 (graphite on a shaded ground), the logit flow (sand) and one simulated week of walkers (sea blue). Over all 16 × 168 hours the walkers' R² against the counts is 0.720, the flow's own fit (0.721) less one week's noise; against the flow it is 0.998. Elizabeth Street and the Town Hall are walked as counted. Russell Street and Flinders Street at ACMI are not, where the flow study's patterns of trips do not reach: the walkers inherit the flow's misfits along with its fits.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-04-the-lines-of-the-week.jpg"><img src="../assets/gallery/agents-04-the-lines-of-the-week.jpg" alt="The spectrum of the walkers on the streets minute by minute over the week, with the day's harmonics and the week's lines marked, above the daily line's amplitude and crest at the 16 counters"></a><br><b>The week's lines.</b> The spectrum of the walkers on the district's streets, minute by minute over the week. The day D1 is strongest, then its harmonics to D6 (dark stems), the week W1, and the day's sidebands D1 ± W1, the weekend's difference from the weekdays (light). Below: the daily line at the 16 counters, counted against walked. The amplitudes follow where the flow's do. The crests do not: the walkers' fall between 14:50 and 15:34 everywhere, where the counted ones range from 13:32 to 17:29. Walking keeps the flow's single tide for the whole district.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-05-a-street-closed.jpg"><img src="../assets/gallery/agents-05-a-street-closed.jpg" alt="A map of the change in walkers on every segment when Little Bourke Street is closed to walkers passing through, the walkers' change against the exact flow's, and the person-hours closed minus open hour by hour"></a><br><b>A street closed to walkers passing through.</b> Little Bourke Street from Swanston Street to the district's edge, closed as the City's permit closed it for the Lunar New Year of 2017, on the mean Sunday. Walkers who start or end on it, enter the district at its east end, or can reach their lanes only through it are its own and keep it. Of the 123,009 passes the street carries in the exact flow, only 1,752 move to other streets. The walkers' change, segment by segment, lies on the flow's (top right). The day costs 189 person-hours fewer, hour after hour (below): closing the street removes the walks that wandered through its lanes, which the logit over walks admits. It is a property of the law, not a saving.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-06-the-festival-crowd.jpg"><img src="../assets/gallery/agents-06-the-festival-crowd.jpg" alt="Three counters on the festival's Sunday against the ordinary Sundays about it and the walkers' excess, the fitted arrivals of visitors by hour from the entrances and the buildings, and the fit's R² against the dwell"></a><br><b>The Lunar New Year's crowd, fitted to the counters.</b> On Sunday 29 January 2017 the counters about Chinatown counted far more than on the six Sundays about it (graphite on a shaded ground). The festival's visitors, from the district's entrances and from its buildings, each bound for a segment of Little Bourke Street, dwelling and walking back, have their arrivals by hour fitted by NNLS to that excess at the five counters whose counts are whole: 16,341 visitors, the most arriving between 11:00 and 12:00. The fit's R² is 0.30 and hardly depends on the dwell (right). The walkers overshoot at Swanston Street and fall short on Russell Street: the real crowd came from the east, beyond the district, where the model's visitors cannot come from.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-07-densities-and-queues.jpg"><img src="../assets/gallery/agents-07-densities-and-queues.jpg" alt="A space–time map of the crowd's density along Little Bourke Street minute by minute, the walkers on the street through the day, and the longest queues at the signals and at the street's mouths"></a><br><b>Densities and queues of the festival's crowd.</b> The mean Sunday's walkers and the fitted visitors together, the street given to walkers at 8 m. Left: the density along the street, minute by minute, at most 0.63 m⁻² over a segment, Fruin's level C; the crowd fills it from 11:00 and thins after 17:00. Top right: at most 799 walkers on it at 13:32. Below: the longest queues of the day are at the signals of the main streets (99 waiting at Bourke Street), not at the festival street's mouths (31). At its fitted size the festival is a busy street, not a crush. Across the district, 85 person-hours are spent at Fruin's level E or worse, mostly on Little Collins Street, 4 m wide.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-08-the-regime-decided.jpg"><img src="../assets/gallery/agents-08-the-regime-decided.jpg" alt="For three sizes of the crowd, each policy's value against holding the street open, and the regimes POMCP chose half hour by half hour"></a><br><b>The street's regime decided online.</b> Little Bourke Street on the festival's Sunday. Every half hour from 09:00 to 17:00 it is held open, one-way or closed to walkers passing through. The choice is made by POMCP planning on the walkers themselves, or one regime is held all day. The crowd's size is hidden (0.6, 1 or 1.6 times the fitted) and seen only through two counters. Closed is best at every size, by 87 to 113 person-hours a day: the saving of figure 5, not relief of a crush. One-way is worst, and worse as the crowd grows (−1,160 at 1.6×). Since closed is best whatever is hidden, no reading of the counters can change the decision. POMCP, with 12 simulations a decision, cannot tell the regimes apart through the walkers' noise, and its choices are near uniform (below). It loses 132 to 762 against holding the street open, and at the largest crowd its belief was lost 8 times in a day.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-09-the-simulated-record.jpg"><img src="../assets/gallery/agents-09-the-simulated-record.jpg" alt="A timeline of the festival day's simulated events: crowds on street spaces and queues at junctions, each row a coupling of the record"></a><br><b>The festival day as a record of simulated events.</b> The walkers' day written in urban science's record (`events/record.hpp`, ADR 0067): the street and junction spaces as couplings, and as events the crowds (ten walkers or more at Fruin's level E, minute after minute) and the queues (twenty or more waiting at a street's mouth in an hour), with each counter's hourly reading. That makes 1,658 events, every one with provenance *simulated*, and the record is sound by the events module's own checks. The crowds stand on Little Collins Street, the queues at the corners of the main streets, where the signals hold the walkers. The workbench draws a simulated record apart from an observed one, by its provenance.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 14.2 The Walkers in the Workbench: Human Flow

The Urban Science Workbench's *Human flow* plug-in ([its README](../applications/urban-science-workbench/plugins/human-flow/README.md)) draws the walkers of the urban-science domain's movement model on its 3D map of Melbourne, moving with the workbench's clock. The district is Landscape Dynamics' middle of the Hoddle Grid: Elizabeth Street to Russell Street, Flinders Street to Lonsdale Street, 356 junctions and 399 segments of the city model. Each walker is an agent with an origin and a target. It chooses each next segment by the logit over every walk to its target, walks at its own speed, slows in a crowd, waits at red where two main streets cross and waits at a full street's mouth. The walkers depart in the district-economy flow study's patterns: through trips, arrivals at work, departures, trips between buildings and visits to shops. These are calibrated hour by hour of the week to what the City's 15 counters in the district count each way (R² 0.74 each way, 0.74 both ways together). The engine runs a day in under a minute on six threads, the same on any number, and the page moves each walker between its places every ten seconds. Everything drawn is a model; the counts it stands beside are records. This is a study of methods on a real place, not a planning proposal.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-30-walkers-at-a-busy-hour.jpg"><img src="../assets/gallery/agents-30-walkers-at-a-busy-hour.jpg" alt="The Hoddle Grid in three dimensions, its buildings lowered, with thousands of small coloured walkers along every street and the streets tinted by their density"></a><br><b>Walkers at a busy hour.</b> The district on a Wednesday at 13:15, with 5,621 walkers on its streets. Each is one person of the model, drawn at about one and a half times a person's size and coloured by its pattern. Deep sea walkers pass through from one edge of the district to another; lavender ones walk between its buildings; gold ones go to its shops and back; sand ones arrive at work. The streets beneath are tinted by their density, from sea foam to deep sea at 0.6 walkers per m². Elizabeth, Swanston and Collins Streets carry the most. The buildings stand at a fifth of their height so that the streets show.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-31-walkers-keep-left-at-swanston-and-collins.jpg"><img src="../assets/gallery/agents-31-walkers-keep-left-at-swanston-and-collins.jpg" alt="A close view of the crossing of Swanston and Collins Streets, walkers as small coloured columns in two lanes along each footpath and gathered at the corners"></a><br><b>At Swanston and Collins Streets.</b> The same quarter hour, close: walkers in two lanes along each street, keeping to the left of their way as Melbourne's walkers do (29 of 41 footpaths keep left, Street Oceanography's sign test). They gather at the corners, where the crossing is held at red: two phases of a 120 s cycle at every junction where two of Hoddle's main streets cross. The signals' places and timings are assumptions, since the City's are not in the data. Between quarter hours the clock stands, and the walkers walk on through their minute.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-32-what-the-walkers-do-at-five.jpg"><img src="../assets/gallery/agents-32-what-the-walkers-do-at-five.jpg" alt="The crossing of Swanston and Collins Streets at five, walkers coloured blue while walking and gold while waiting at red, gold clusters at the corners"></a><br><b>What the walkers do at five.</b> The same crossing at 17:15, the walkers coloured by what they are doing rather than by pattern. Sea blue ones walk, gold ones wait at a red signal, and brick ones would wait at the mouth of a street too full to enter. Of 5,186 walkers in the district, 371 are held at red and none is queued: the district's footpaths are wide enough for its evening, even where Swanston Street carries 3,000 an hour. Clusters of gold stand at the corners, each a platoon about to cross when its phase turns green.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-33-the-counters-counted-and-simulated.jpg"><img src="../assets/gallery/agents-33-the-counters-counted-and-simulated.jpg" alt="The district with pairs of sand and blue columns at the counters, beside a drawer of charts of each counter's day, counted against the walkers' reading"></a><br><b>The counters, counted and simulated.</b> At each of the City's counters in the district, two columns at the clock's hour. The sand column is what the counter counts on average at that hour of the week (the 52 weeks from 27 October 2025, public holidays left out). The sea-blue column is what the walkers passing its line make it read: its footpath's share of the street and its side's share of each way, as calibrated. The drawer gives each counter's Wednesday: counted, expected by the calibrated flow (dashed) and read by the walkers. The walkers' reading lies on the expectation, since the model's mean is that flow. Where the expectation leaves the count, the calibration left it there: the Bourke Street Mall's crest is too high (R² 0.34 over the week), and Little Bourke Street's evening too low.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-34-swanston-street-closed-and-the-walkers-redistributed.jpg"><img src="../assets/gallery/agents-34-swanston-street-closed-and-the-walkers-redistributed.jpg" alt="The district with Swanston Street drawn in sea blue where fewer walk and the parallel streets in brick where more walk, beside a drawer of figures and lists of streets"></a><br><b>Swanston Street closed, and the walkers redistributed.</b> Swanston Street closed to walkers passing through from 12:00 to 15:00 on a Wednesday, beside the same hours as built, with the same walkers' draws. Walkers who begin or end on the street, or on a lane reached only through it, still use it, and nobody is left without a way. Each street is coloured by how many more (brick) or fewer (sea) walk it at once. Swanston Street loses 377 of its 740. Elizabeth Street gains 299, Little Bourke Street 126, Lonsdale Street 101 and Russell Street 68. The detours cost 681 person-hours on the streets over the three hours (4.4%) and 5.9 s more waiting a trip, and crowds at Fruin's level E grow from 0.3 to 4 person-hours.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-35-three-regimes-of-swanston-street.jpg"><img src="../assets/gallery/agents-35-three-regimes-of-swanston-street.jpg" alt="A table of three regimes of Swanston Street, open, one-way and closed, with person-hours, crowded person-hours, waiting a trip and walkers left with no way"></a><br><b>Three regimes of Swanston Street.</b> The same three hours under each regime, side by side: open (15,352 person-hours on the district's streets, 0.3 in crowds at level E, 57 s waiting a trip), closed to walkers passing through (16,033; 4; 62.9 s) and one-way from its southern end, phased as crowds are run at events (14,791; 1.6; 59.8 s). One-way leaves 5,682 walkers with no way to their targets, so its fewer person-hours are walkers lost, not saved. The plug-in shows the count rather than hiding it; why the one-way regime strands them is left to the movement module (its one-way applies to the street's own walkers too).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-36-an-events-crowd-in-the-bourke-street-mall.jpg"><img src="../assets/gallery/agents-36-an-events-crowd-in-the-bourke-street-mall.jpg" alt="The Bourke Street Mall filled with rose-coloured walkers standing at an event, the streets about it busy, beside a drawer of the event's figures"></a><br><b>An event's crowd in the Bourke Street Mall.</b> One of the City's event permits on the district's streets (2014–2018, the data library's record of the Hoddle Grid's events), on a Friday in August 2015, with a crowd brought to the Mall: 3,500 walkers an hour from noon for three hours, each staying 45 minutes on average. The permit gives the date and the place, not the hours or the crowd, so those are declared. The crowd's walkers, in rose, come from the district's entrances and buildings as visitors do, stand on the Mall while they stay and walk back where they came from. 10,405 came, of the 10,500 declared (the difference in departures with the crowd and without it, since every other stream draws alike in both runs). The streets about the Mall carry them in and out: 8,278 more person-hours on the district's streets than without the event. Crowds at Fruin's level E (above 1.08 walkers per m²) rise from 0.1 to 3,134 person-hours, nearly all on the Mall itself.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-37-the-crowds-record-every-event-simulated.jpg"><img src="../assets/gallery/agents-37-the-crowds-record-every-event-simulated.jpg" alt="The Mall's crowd from above with pale violet translucent columns where the simulated record places its crowds and queues, beside a drawer listing them, each marked simulated"></a><br><b>The crowd's record, every event simulated.</b> The run written as a record of events by the movement module (urban-science's events record, as Event Spacetime reads an observed one): a crowd wherever ten walkers or more stood at level E minute after minute, and a queue wherever twenty or more waited at a street's mouth for a minute. The Mall holds a crowd from 12:56 until the event ends at 15:00, and 223 queues form at the streets' mouths in the event's hours, the longest 71 walkers at Bourke and Elizabeth Streets. Every event carries the provenance "simulated", and the record is sound. On the map they stand as pale violet glass, a colour no observed event takes, and the drawer marks each as simulated.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-38-the-malls-regime-decided-online.jpg"><img src="../assets/gallery/agents-38-the-malls-regime-decided-online.jpg" alt="The Mall's crowd beside a drawer giving the regimes chosen every ten minutes, a table of the counts seen and the belief about the crowd's size, and the regimes held throughout"></a><br><b>The Mall's regime decided online.</b> The street's regime (open, one-way or closed to walkers passing through) decided every ten minutes as the crowd arrives, by tyche's POMCP on the walkers themselves (the movement module's RegimeModel). The planner does not know how large the crowd will be: half, once or twice what was declared, equally likely. Truly it is one and a half times. It sees the counter on the Mall each epoch, low, as expected or high, and its belief moves toward the larger crowd. It chose one-way, then open, then closed. Held throughout, the regimes would have cost 2,986 (open), 2,999 (one-way) and 3,000 (closed): person-hours, with those in crush counted ten times. Its sequence cost 2,993. With 12 simulations a decision it planned each ten-minute epoch in at most 90 s on a machine shared with other work (9 to 17 s when it was free), 6.7 times faster than the street's own time. That is fast enough to advise as an event runs, but its choice is an estimate: the regimes differ by half a percent here.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-39-walkers-on-a-friday-night.jpg"><img src="../assets/gallery/agents-39-walkers-on-a-friday-night.jpg" alt="The district by night, its streets quiet teal and the walkers drawn as small lights along them"></a><br><b>Walkers on a Friday night.</b> The district at 20:45 on a Friday, in the workbench's night theme. By night the walkers are drawn unlit, small lights on the dark streets, coloured by pattern: 4,157 are out, 267 waiting at red. Visits (gold) go on while food and drink stay open, until 22:00 by their typical hours, and the through trips (deep sea) follow the counters' evening. The Sun is 9° below the horizon.</td>
</tr>
</table>

### 14.3 Households of the Centre

The City of Melbourne's households as agents among its 11,036 residential buildings, 2002–2025, on urban-science's `housing` ([ADR 0075](../development/decisions/0075-agents-in-the-city.md)). Each quarter, residents leave or consider a move, and newcomers arrive as the demand that the rents reveal. Searchers choose among the dwellings on offer by a logit in rent against the metropolis's, type, distance and neighbours. Each segment's rent moves with its excess demand. The model is calibrated to Homes Victoria's rents of new lettings, CLUE's stock and the 2021 Census, and four tasks are run on it: the history, a supply shock, Schelling's limit and a planner's permits under hidden demand. This is a study of methods on a real place, not a housing policy proposal ([the record](../research/experiments/2026-11-05-households-of-the-centre/README.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-10-the-centres-dwellings.jpg"><img src="../assets/gallery/agents-10-the-centres-dwellings.jpg" alt="A map of the City of Melbourne's blocks with its residential buildings sized by dwellings and marked by type, beside the stock by type 2002-2024 and by small area"></a><br><b>The centre's dwellings.</b> CLUE's 114,150 dwellings of 2024 in 11,036 buildings on 603 blocks, against 30,526 in 2002. Apartments grew from 21,725 to 95,625, student apartments from 2,050 to 8,379, houses and townhouses from 6,751 to 10,146. Docklands grew twelvefold, the CBD and Southbank more than fivefold, while East Melbourne (×1.5), Parkville (×1.8) and South Yarra (×1.0) barely changed.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-11-what-rents-reveal.jpg"><img src="../assets/gallery/agents-11-what-rents-reveal.jpg" alt="A scatter of within-segment log rent against log stock with a fitted slope, beside the revealed demand index and the metropolis's rent through time"></a><br><b>What rents reveal.</b> In eight segments of the six suburb groups inside the municipality, a segment whose stock grows 1 % against the others' lets for 0.140 % less (clustered s.e. 0.029). So a choice's semi-elasticity in rent is α = 7.14 ± 1.49. The quarters' effects, the metropolis's rent taken out, are the households who consider the centre. They were nearly flat while the stock tripled (1.45 in 2019Q3), fell to 0.32 in 2021Q3 when the borders were closed to students, and stood at 0.68 in 2025Q3.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-12-rents-reported-and-simulated.jpg"><img src="../assets/gallery/agents-12-rents-reported-and-simulated.jpg" alt="Six small panels of suburb groups' median rents of new lettings, reported against four simulated seeds, 2002 to 2025"></a><br><b>Rents of new lettings, reported and simulated.</b> The agents, calibrated only at 2002's rents and driven by CLUE's stock and the revealed demand, follow the groups' flats to 2025: the centre's log error is 0.105, the groups' 0.139. They overshoot the CBD, Southbank and Docklands in 2013–2019 and undershoot North and West Melbourne. They fall a year late and too far in the closure (A$329–343 in 2022Q3 against 447), and let at A$625–657 in 2025Q3 against 655.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-13-the-census-and-the-model.jpg"><img src="../assets/gallery/agents-13-the-census-and-the-model.jpg" alt="Two maps of SA1s shaded by the share of low-income households, Census and model, with scatters of small areas' income classes and renters"></a><br><b>The 2021 Census and the model.</b> Where the low incomes live, by SA1. The dissimilarity of low from high incomes is 0.401 in the Census and 0.395 ± 0.018 in the model, whose income power π = 0.35 was fitted to it. Renters are 73.7 % against 69.4 %. The model keeps too few low incomes (10.9 % against 18.7 %): the Census's low incomes in the centre are largely students, whose rents its incomes do not pay. The Census was taken in a lockdown, with 27 % of private dwellings empty.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-14-a-supply-shock-in-time.jpg"><img src="../assets/gallery/agents-14-a-supply-shock-in-time.jpg" alt="Three panels of 2025 to 2030: the centre's rents, student apartments' rents and low-income households under four supply scenarios"></a><br><b>A supply shock, in time.</b> The Development Activity Monitor's pipeline completed in the model in 2026–2030, with common seeds. Over 2027–2030, every approved tower (+29,533 apartments) lowers the centre's rents by A$50 ± 12 a week (−7 %), the towers under construction (+8,196) by A$12 ± 13, the student apartments (+8,932) theirs by A$58 ± 4. Rents fall while the new dwellings fill, then return as newcomers fill them. What lasts is who lives there: 5,920 more low-income households (+40 %) with every approved tower.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-15-a-supply-shock-in-space.jpg"><img src="../assets/gallery/agents-15-a-supply-shock-in-space.jpg" alt="Two maps of blocks shaded by the change of low-income households against the baseline, with the pipeline's buildings circled, and bars of who moves into the new buildings"></a><br><b>A supply shock, in space.</b> The low incomes gained by 2030Q4, block by block, against the baseline: around Southbank's and North Melbourne's towers when every approved tower is built, around the CBD's north when the student apartments are. The new towers' 25,774 households are 14 % low, 36 % middle and 50 % high incomes. The student apartments take 1,996 low-income households of 8,014.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-16-schellings-limit-exactly.jpg"><img src="../assets/gallery/agents-16-schellings-limit-exactly.jpg" alt="The mean share of like neighbours against ticks for two thresholds, lines from nomos and circles from the housing model coinciding, above four lattices"></a><br><b>Schelling's limit, exactly.</b> With no rent, no type and no distance, a step utility at the threshold f and the best dwelling taken, the households' model on a 40 × 40 torus is nomos's Schelling, draw for draw. None of 40 ticks differs at f = 1/3 or 1/2. The like-neighbour share rises from 0.497 to 0.720 and to 0.867 in both programs.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-17-how-far-from-schellings-limit.jpg"><img src="../assets/gallery/agents-17-how-far-from-schellings-limit.jpg" alt="Three maps of blocks shaded by low-income share, the calibrated model and Schelling's limit at two thresholds, with the dissimilarity against a taste for like neighbours"></a><br><b>How far the city is from Schelling's limit.</b> Sorting by price alone gives the Census's sorting: D = 0.406 in the calibrated model against 0.401. A taste for like neighbours over-sorts quickly (D 0.457, 0.752, 0.918 at η = 2, 4, 8) and fits the rents worse. Sorting by neighbours alone, from 2021's households by block, settles in three ticks at D = 0.578 (f = 1/3) and 0.751 (f = 1/2). The city's D is 69 % and 53 % of these.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-18-the-planners-permits.jpg"><img src="../assets/gallery/agents-18-the-planners-permits.jpg" alt="A grid of supply against demand shaded by clearing rent with the units permitted, beside bars of six policies' values and a closer view of the best four with HSVI's interval"></a><br><b>The planner's permits under uncertain demand.</b> A MOMDP of tyche's: the stock is seen, demand is hidden and read through the band of the rent, and a unit (9,562 apartments, A$3.92 billion at an assumed A$410,000 each) is completed the next year. The plan permits only where demand runs ahead of the stock. HSVI's interval for the optimum is [52,734.7, 52,739.6] A$ million. HSVI's, QMDP's and the certainty equivalent's policies earn it (52,746 ± 63), A$312 million more than never permitting. Following the rents loses A$5.7 billion.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-19-rents-and-their-cycles.jpg"><img src="../assets/gallery/agents-19-rents-and-their-cycles.jpg" alt="Multitaper spectra of reported and simulated rent growth, beside periodograms of the clearing rent under six planner policies"></a><br><b>Rents and their cycles.</b> The centre's quarterly rent growth peaks at 0.225 cycles a year (4.4 years) in the report and in every seed, the closure and its rebound dominating. The model's growth carries 2.6–3.0 times the report's variance, spread to higher frequencies by the steps of its rents. Under the planner's policies the clearing rent's spectrum is red, with no cobweb cycle. Planning lowers its variance from 0.00144 to 0.00122.</td>
</tr>
</table>

### 14.4 Owners and Occupiers

The 1,535 buildings of Melbourne's Hoddle Grid, 2002–2024, as agents: each building's owner and occupier, whose baseline is the record's own memory, physis's nested chain of uses (exactly, when the modulation is off). Added to it: occupiers leaving with no successor, vacancies let (half of them back into the family they held), and the owner's choice of a use pulled by the neighbours' uses. The model is calibrated to the City's censuses (CLUE) by indirect inference. A planner then spends a yearly budget on vacant space, as a weakly coupled POMDP over the buildings under tyche's Lagrangian bound. This is a study of methods on a real place, not a planning proposal ([the record](../research/experiments/2026-11-05-owners-and-occupiers/README.md); [the module's theory](../domains/urban-science/theory/occupancy.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-20-the-uses-of-the-grid.jpg"><img src="../assets/gallery/agents-20-the-uses-of-the-grid.jpg" alt="Two maps of the Hoddle Grid's building footprints coloured by use group, 2002 and 2024"></a><br><b>The uses of the grid, 2002 and 2024.</b> Each building's predominant use at CLUE's census, in four validated hues: office, retail and hospitality, residential, unused, with works hatched. Office fell from 371 of 1,427 buildings to 260 of 1,419; unused rose from 136 to 209. The nested chain fitted to the record's 31,548 transitions half keeps a building's family for 7.7 ± 0.2 years and its use for 2.9 ± 0.1, as on Event Spacetime's district (7.3 and 2.9).</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-21-the-record-and-a-simulated-history.jpg"><img src="../assets/gallery/agents-21-the-record-and-a-simulated-history.jpg" alt="Two raster panels, buildings by years, coloured by use: CLUE's censuses and one simulated history"></a><br><b>The record and a simulated history.</b> Event Spacetime's district, 573 buildings as rows and 23 censuses as columns: CLUE (left) and one history the calibrated model simulated from the same first censuses (right, framed as simulated). They show 998 changes against 970, and 33% against 30% of buildings never changing. The record concentrates its changes in fewer buildings and in certain census years; the model, with one set of rates for every building, scatters them. The history is written in the city-events record's tables, every event of provenance <i>simulated</i>.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-22-calibration-by-indirect-inference.jpg"><img src="../assets/gallery/agents-22-calibration-by-indirect-inference.jpg" alt="A dot plot of ten auxiliary statistics, observed against simulated, for three specifications, with the full model's estimates"></a><br><b>Calibration by indirect inference.</b> Ten statistics of the record (the nested chain's rates and the record's event rates) against their means over simulated panels, in simulated standard deviations. The chain alone misses vacancy by up to 37 (J 11,809): the record's buildings fall vacant and are let about three times as often as its family memory implies. Without the neighbours J is 126, failing on the new uses' pull towards their neighbours. The full model has J 8.3: ν 0.033 and η 0.230 a year, ρ 0.51 ± 0.03, βn 2.08 ± 0.18. Hansen's statistic, 62 on 3, still rejects it, mainly on falling into works.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-23-the-uses-in-time.jpg"><img src="../assets/gallery/agents-23-the-uses-in-time.jpg" alt="Shares of use groups by year, observed and modelled, and the vacant share with three models' bands"></a><br><b>The uses in time.</b> Left: each group's share of the standing buildings, CLUE (points) and the full model's mean of 200 histories. Office's decline and residential's rise are followed but flattened. Right: the vacant share. It held near 10% from 2006 to 2019, then jumped to 17% in 2020 and 21% in 2022–2023. Every model drifts between the two levels: the demand index (establishments outside the box) carries none of the jump (βd = −0.06 ± 0.03).</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-24-where-vacancy-persists.jpg"><img src="../assets/gallery/agents-24-where-vacancy-persists.jpg" alt="Two maps of years vacant per building, observed and expected under the model"></a><br><b>Where vacancy persists.</b> Censuses vacant, 2002–2024, building by building: observed (left) and the full model's expectation from each building's first census (right). 56% of the buildings were vacant at some census and 329 at five or more. Observed and expected correlate at 0.44: the record's long vacancies sit in particular buildings, which the model's expectation spreads thin.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-25-vacancy-in-time-and-how-long.jpg"><img src="../assets/gallery/agents-25-vacancy-in-time-and-how-long.jpg" alt="Vacant floor space and vacant buildings by year with the demand index, and the chance of being let by a vacancy's age"></a><br><b>Vacancy in time, and how long it lasts.</b> Left: vacant buildings and the vacant floor space of the grid's blocks (CLUE's floor space by use, a lower bound: 5.0% in 2019, 9.0% in 2024), above the demand index. Right: the chance a vacancy is let within a year by its age. It is 0.06 after one year and 0.48 after two, a saw-tooth no model has: CLUE surveys a property at least every two years and carries its use forward between surveys.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-26-why-vacancy-persists.jpg"><img src="../assets/gallery/agents-26-why-vacancy-persists.jpg" alt="Chances of being let and of falling vacant by the share of neighbours vacant, and vacancy's clustering by year, observed against three models"></a><br><b>Why vacancy persists: the neighbours.</b> Falling vacant rises with the share of the six nearest buildings vacant: 0.029, 0.035, 0.040 and 0.059. Every model is flat near 0.032. Being let does not depend on the neighbours. The record's vacancies stay clustered (right, points), while the models' clustering dissolves within four years. Vacancy spreads through falling vacant near vacancy, which a neighbours' term in the owner's choice of use cannot reproduce.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-27-vacancy-in-frequency.jpg"><img src="../assets/gallery/agents-27-vacancy-in-frequency.jpg" alt="Pooled periodograms of buildings' vacancy indicators, observed against three models and the chain's closed-form spectrum"></a><br><b>Vacancy in frequency.</b> The pooled periodogram of each building's vacancy over 23 censuses (1,308 buildings seen every year), against 200 simulated records of each model and the nested chain's closed-form spectrum. The family's indicator lies in one mode (memory 0.090 a year), the unused use's in two (0.090 and 0.236). The record falls more steeply than the models: less power at the two-year period (0.012 against 0.018), as carried-forward censuses would smooth it.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agents-28-interventions-under-a-budget.jpg"><img src="../assets/gallery/agents-28-interventions-under-a-budget.jpg" alt="Building-years averted against budget for four policies, under the Lagrangian bound, and in the agent-based model"></a><br><b>Interventions under a budget.</b> Left: discounted unused building-years averted in the planner's model, under the Lagrangian bound on any plan within the budget. The POMDP's ranked policy reaches 97–98% of the bound (96.2 ± 1.5 of 98.8 at ten incentive-years a year), every vacancy 76–81%, by neighbours 74–79%, the longest vacant 60–62%. Right: in the agent-based model, 2025–2034, the ranked policy averts 25 to 145 building-years. That is 11.5 to 29.1 more than every vacancy, paired across 160 episodes.</td>
<td width="50%" valign="top"><a href="../assets/gallery/agents-29-what-the-neighbours-add.jpg"><img src="../assets/gallery/agents-29-what-the-neighbours-add.jpg" alt="A map of the buildings each policy enrols over the planner's belief, the three models' J, and building-years averted under two models"></a><br><b>What the neighbours add.</b> Left: the ten buildings the ranked policy and every vacancy enrol in 2025, over the planner's belief that each is unused. All were seen unused in 2024, and the ranked policy's margin grows as the census skips buildings. Right: the neighbours' term lowers J from 126 to 8.3 (distance metric 129 on one degree of freedom). Under both models, targeting neighbourhoods gains nothing over every vacancy, as befits models in which vacancy does not spread.</td>
</tr>
</table>

<!-- agents in the city: end -->

## 15. Physical Computing: the First Substrates

Matter that computes by its own dynamics: the first simulators of the physical-computing domain ([ADR 0076](../development/decisions/0076-physical-computing.md)), for its fluids, chemical and molecular families. Each simulator is a backend of the domain's pipeline, and its general laws are physis's (its decision 0022). Each figure is one example, run by [the record](../research/experiments/2026-11-06-first-physical-substrates/README.md), and each claim in its caption is a check of the domain or of physis. These are simulations, not measurements of devices.

### 15.1 Water and Interfaces

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-01-a-layer-heated-from-below.jpg"><img src="../assets/gallery/physcomp-01-a-layer-heated-from-below.jpg" alt="Marginal Rayleigh numbers against wavenumber for three pairs of plates, and the Nusselt number's range against heating with the Lorenz attractor inset"></a><br><b>A layer heated from below.</b> Left: the marginal Rayleigh number of each horizontal wavenumber, by shooting with the exact propagator of the sixth-order stability problem. Its minima are Chandrasekhar's: 1707.76 at a = 3.116 between rigid plates, 1100.65 at 2.682 for a rigid floor and a free top, and 27π⁴/4 = 657.51 at π/√2 between free plates. Right: 1 cm of water convects above ΔT = 0.1208 K. Lorenz's truncation, scaled to the cell's onset, carries heat 1 + 2(r − 1)/r times conduction's in steady rolls, then turns chaotic past the Hopf point r_H = 26.56 (σ = Pr = 7.02). The spikes before it are Lorenz's transient chaos.</td>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-02-the-general-circulation-in-a-tank.jpg"><img src="../assets/gallery/physcomp-02-the-general-circulation-in-a-tank.jpg" alt="An annulus of water with four baroclinic waves in its upper layer's streamfunction, growth rates by azimuthal wavenumber, and energy growing then saturating"></a><br><b>The general circulation in a tank.</b> A rotating annulus, cooled inside and warmed outside (Θ = 0.65, Ta = 3.1 × 10⁶), as two-layer quasi-geostrophic flow in a channel by images. From noise of 10⁻⁹, the most unstable wavenumber, m = 4, grows at 0.042/s and takes over: four baroclinic waves, the regular-wave regime of Fultz's and Hide's tanks. The model's upper symmetric transition for m is at Θ_m = 16/(π² + (mL/R)²), 1.56 for m = 1 here. Ekman friction lowers the growth, and weakly destabilises the short waves beyond the inviscid cut-off.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-03-a-layer-of-water-on-a-shaker.jpg"><img src="../assets/gallery/physcomp-03-a-layer-of-water-on-a-shaker.jpg" alt="The Faraday instability's first tongue in wavenumber at 40 Hz, and the onset acceleration and wavelength against the drive's frequency"></a><br><b>A layer of water on a shaker.</b> Each surface mode of 1 cm of water is a damped Mathieu oscillator. Its Floquet multipliers give the first tongue, whose tip sits at the resonance ω₀ = Ω/2 and agrees with the small-damping threshold 4γω₀/(k tanh kh) within 2%; the growing multiplier is negative, a response at half the drive's frequency. At 40 Hz the onset is 0.054 g at a wavelength of 11.9 mm. Only bulk viscous damping is counted, so a real dish's thresholds are higher.</td>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-04-a-droplet-walking-on-its-waves.jpg"><img src="../assets/gallery/physcomp-04-a-droplet-walking-on-its-waves.jpg" alt="Walking speed against memory, simulated and in closed form, and a walker's orbits in a harmonic well"></a><br><b>A droplet walking on its own waves.</b> The stroboscopic pilot-wave model of Oza, Rosales and Bush. Walking begins at β = 2 at the closed-form speed √(2β − 1 − √(1 + 4β))/√2; at β = 4 the simulated droplet walks at 1.19927 against 1.19937. Right: in a harmonic well the walker circles. The quantum-like statistics claimed for walkers are not shown here: they are claims to be held to reproducible checks.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-05-a-tank-of-water-as-a-reservoir.jpg"><img src="../assets/gallery/physcomp-05-a-tank-of-water-as-a-reservoir.jpg" alt="A tank's surface driven by two motors, the camera's thresholded image, and the gap between two runs decaying as e to the minus gamma t"></a><br><b>A tank of water as a reservoir.</b> Fernando and Sojakka's bucket. Two motors at 2.0 and 2.6 Hz drive the damped long-wave equation; a camera of 16 × 12 thresholded pixels is the reservoir's state, read by a linear readout. Below: two runs from different surfaces under the same inputs approach each other as e^(−γt), the echo state property. The mean level is the one thing a tank never forgets, being its volume, so the motors' forcing conserves it.</td>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-06-a-maze-solved-by-flow.jpg"><img src="../assets/gallery/physcomp-06-a-maze-solved-by-flow.jpg" alt="A perfect maze of twenty by twenty cells whose flowing capillaries form the path from the entrance to the exit"></a><br><b>A maze solved by flow.</b> A perfect maze of 20 × 20 cells built of Hagen–Poiseuille capillaries, driven from the entrance to the exit by one Kirchhoff solve. The tubes that carry flow are exactly the solution: a dead end cannot conserve a non-zero flow, so it carries none, below 10⁻⁹ of the peak. Fuerstman et al. dyed real microfluidic mazes the same way.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-07-a-foam-coarsening.jpg"><img src="../assets/gallery/physcomp-07-a-foam-coarsening.jpg" alt="Three snapshots of a coarsening two-dimensional foam and its cells' rates of change of area against their number of sides"></a><br><b>A foam coarsening.</b> The large-q Potts model of a two-dimensional foam, from a Voronoi tessellation of 500 cells to 97 after 240 sweeps. A cell's rate of change of area, against its number of sides, crosses zero at 6.11: von Neumann's law, read statistically from a lattice whose anisotropy is reduced, not removed. Cells of four sides or fewer all vanished between the snapshots, and are counted with area zero.</td>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-08-water-as-logic-and-as-an-economy.jpg"><img src="../assets/gallery/physcomp-08-water-as-logic-and-as-an-economy.jpg" alt="The truth table of a bubble gate, and the income of Phillips's hydraulic machine settling at the multiplier"></a><br><b>Water as logic and as an economy.</b> Left: one microfluidic junction is both OR and AND. A lone bubble takes the outlet of lower resistance; two together take both, the first raising its channel's resistance and diverting the second (a provisional model after Prakash and Gershenfeld). Right: Phillips's hydraulic machine reduced to its income core. A tank whose outflow is income, conjugate to the income–expenditure model, settles at the multiplier's I/(1 − c) with the time constant AR/(1 − c).</td>
</tr>
</table>

### 15.2 Chemical Media and Programs

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-09-the-bz-medium-stirred.jpg"><img src="../assets/gallery/physcomp-09-the-bz-medium-stirred.jpg" alt="The Oregonator's steady state and oscillation range against the stoichiometric factor, with its two Hopf points, and a relaxation oscillation in time"></a><br><b>The BZ medium, stirred.</b> The two-variable Oregonator (ε = 0.04, q = 0.002). Its steady state loses stability at two Hopf points, f = 0.5266 and 2.3257, found both where the Jacobian's trace vanishes and by pseudo-arclength continuation, agreeing to 10⁻⁶. Between them it makes a relaxation oscillation, the cycle appearing abruptly near the upper point; beyond them the medium is excitable.</td>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-10-a-broken-wave-curls-into-a-spiral.jpg"><img src="../assets/gallery/physcomp-10-a-broken-wave-curls-into-a-spiral.jpg" alt="Four frames of the BZ medium's activator in a dish as a broken wave curls about its free end and keeps turning"></a><br><b>A broken wave curls and keeps turning.</b> The excitable Oregonator (ε = 0.12) in a dish of 160 × 160 cells with no-flux walls, the catalyst immobile as in a gel. A wave cut at the middle cannot advance into the refractory region behind its free end, and turns about it. A plane wave would leave through the walls; this one keeps turning to t = 40. The dish is about one wavelength across and holds one turn. A spiral's wavelength spans some T/ε front widths, so at ε = 0.04 the dish would have to be several times wider; on a torus, a plane wave can instead circulate for ever and mimic one. The kinetics are stiff in the refractory tail and have a pole at u = −q, so the medium is stepped implicitly with Newton kept to non-negative concentrations. A pulse propagates only where the lattice resolves its front; on a coarser one it is pinned.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-11-two-cells-lock.jpg"><img src="../assets/gallery/physcomp-11-two-cells-lock.jpg" alt="Two BZ cells' catalyst traces drifting when uncoupled and locked when coupled"></a><br><b>Two cells lock.</b> Two stirred cells whose recipes differ by 5%. Uncoupled, each keeps its own period and their peaks drift apart; exchanging the activator through their wall, they lock at one period with a fixed lag. These are the coupled cells of Parrilla-Gutierrez et al.'s programmable chemical computer, whose real droplets couple through an inhibitor as well.</td>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-12-reaction-networks-as-programs.jpg"><img src="../assets/gallery/physcomp-12-reaction-networks-as-programs.jpg" alt="Lorenz's x carried by the difference of two rails of a reaction network, and the exact law of a max program's output"></a><br><b>Reaction networks as programs.</b> Left: Lorenz's system compiled to 21 reactions of mass action on dual rails. The difference of the rails x⁺ − x⁻ follows Lorenz's x, integrated directly, to 5.5 × 10⁻¹¹ to t = 4, while the rails themselves wander. Right: the network computing max(x₁, x₂) (Chen, Doty and Soloveichik), run by its Markov chain's exact law of absorption in rationals: the output is the maximum with probability exactly one, from every start.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-13-dissolving-electrodes-synchronise.jpg"><img src="../assets/gallery/physcomp-13-dissolving-electrodes-synchronise.jpg" alt="The order parameter of six hundred electrochemical oscillators against coupling, simulated and in closed form"></a><br><b>Dissolving electrodes synchronise.</b> Six hundred nickel electrodes in acid, as their phase reduction: Kuramoto's network with Lorentzian natural frequencies, coupled through a common resistance. The order parameter rises from incoherence at K_c = 2γ along √(1 − 2γ/K); at 2K_c the simulation gives 0.7068 against 0.7071. Kiss, Zhai and Hudson saw this transition on 64 electrodes. The model is provisional: phases only.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 15.3 DNA

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-14-any-network-in-dna.jpg"><img src="../assets/gallery/physcomp-14-any-network-in-dna.jpg" alt="The error of a strand-displacement realisation falling as one over the fuel, and formal species against their DNA realisation"></a><br><b>Any reaction network in DNA.</b> X → Y and X + Y → Z compiled to gates, fuels and cascades of strand displacement (Soloveichik, Seelig and Winfree). As the fuel C_max and the cascades' rate grow together, the realisation's error falls exactly as 1/C_max, from 3.9 × 10⁻³ to 3.8 × 10⁻⁵ over two decades. The cascades are up to 10⁷ times faster than the formal reactions, so they are integrated implicitly.</td>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-15-seesaw-gates.jpg"><img src="../assets/gallery/physcomp-15-seesaw-gates.jpg" alt="Output strand over time for each pair of inputs, for seesaw gates of threshold 0.6 and 1.2"></a><br><b>Seesaw gates.</b> Qian and Winfree's design. An integrating gate sums the inputs; a threshold absorbs the sum up to its level; an amplifying gate with fuel releases the output above it. With inputs of one unit, a threshold of 0.6 makes OR (0.71 with one input, 0 with none) and 1.2 makes AND (0.74 with both, 0.018 with one). A provisional model, with rates declared, not derived from toeholds.</td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/physcomp-16-a-molecular-ecosystem.jpg"><img src="../assets/gallery/physcomp-16-a-molecular-ecosystem.jpg" alt="Phase portraits of DNA prey and predator below and above the Hopf point, and the prey's invading front at successive times"></a><br><b>A molecular ecosystem.</b> The PEN toolbox's predator and prey (Fujii and Rondelez) in Rosenzweig and MacArthur's form. Below a prey template of K_H = 2.333 the ecosystem spirals to rest; above it, it cycles: the paradox of enrichment, its Hopf point found by continuation and in closed form. Right: the prey alone invades as a pulled front, at 2√(Dr) less Bramson's logarithmic correction, as Padirac et al. saw such fronts in DNA.</td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 16. The Whole Earth in the Urban Science Workbench

One view from the globe to a doorstep, in pink and purple, with the world's development data on it ([ADR 0078](../development/decisions/0078-the-whole-earth-in-the-urban-workbench.md)). Any place opens as one comes down to it. Three plug-ins join the workbench: *The territory*, *Flood risk* and *Reach and use*.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-world-01-kathmandu.jpg"><img src="../assets/gallery/urban-world-01-kathmandu.jpg" alt="Kathmandu in three dimensions, in plum, with buildings on its terrain and the place's name in serif italic."></a><br><sub>Kathmandu, prepared for nothing: asked for as the camera arrives, about 154,000 buildings from Overture Maps stand on the terrain. Those with a recorded height stand out; the rest stand at GHS-BUILT-H's estimate, drawn fainter, and say so when picked.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-world-02-reach.jpg"><img src="../assets/gallery/urban-world-02-reach.jpg" alt="A wave of minutes along Kathmandu's streets, in rose, from a place picked."></a><br><sub>A wave of minutes down the streets, on foot, from a place picked: an hour's walk over the ways in view, at a declared speed. It is a lower bound: no signals, no gradients.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-world-03-freetown.jpg"><img src="../assets/gallery/urban-world-03-freetown.jpg" alt="Freetown between the sea and the hills, its river floods in pale green and the Council's records as rose columns."></a><br><sub>Freetown: the assessment's depth at a 1-in-100-year river flood on the ground, the Council's recorded floods as rose columns, on buildings from the world's tiles.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-world-04-freetown-reached.jpg"><img src="../assets/gallery/urban-world-04-freetown-reached.jpg" alt="Columns over Freetown by the value of the buildings in the water, beside the panel of curves."></a><br><sub>What it reaches: 7,293 of 153,435 buildings, $384 million, in over 15 cm. Beside it, the assessment's annual loss recomputed from its 1,943 events: $808,904.91, its own figure to the cent.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-world-05-poverty.jpg"><img src="../assets/gallery/urban-world-05-poverty.jpg" alt="The globe with hexagonal columns over each economy, coloured by the share of people below $3 a day."></a><br><sub>Poverty at $3 a day, each economy's latest survey, on the H3 cells its people live in (physis's H3, held to h3-py). Where no survey stands, and on a cell holding any part of an area in dispute, no economy's colour.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-world-06-composite.jpg"><img src="../assets/gallery/urban-world-06-composite.jpg" alt="Columns over Victoria of a composite index, with its sliders of weights."></a><br><sub>One's own index of a region, from Space2Stats' cells: the columns follow the weights (nomos). A description by those weights, as the panel says, and not a measure.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-world-07-usage.jpg"><img src="../assets/gallery/urban-world-07-usage.jpg" alt="Hexagonal columns over Melbourne's centre, coloured by departure from habit."></a><br><sub>Where the walkers go: the Urban Space Usage Index on H3 cells at Melbourne's counters, each cell's share of the day and its departure from the same weekday over twelve weeks. It follows the clock's date.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-world-08-dusk.jpg"><img src="../assets/gallery/urban-world-08-dusk.jpg" alt="Melbourne's centre at dusk from the ground, windows lit, the world's tiles trailing off in a stipple."></a><br><sub>Melbourne at dusk, the model's streets and the world's tiles as one city, its edge dissolving as an engraving trails off. The light is the real Sun's on that date.</sub></td>
</tr>
</table>

## 17. Data in Space and Time

Anything with a place and a time, drawn through time on the Urban Science Workbench's map, and custom code over it, in JavaScript, Python or C++, under one contract ([ADR 0079](../development/decisions/0079-data-in-space-and-time.md)). The older works are named again beside the questions, each still as it was.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/spacetime-01-earthquakes.jpg"><img src="../assets/gallery/spacetime-01-earthquakes.jpg" alt="The Pacific's rim traced in pale rose blooms on the night globe, with a line of time above the clock."></a><br><sub>Global CMT's 70,451 earthquakes since 1976, a record of the library. Each opens as a ring and fades; the line of time above the clock shows how much happens along it, and how long a mark stays. Moving the moment costs the page nothing, since time is a single value on the graphics card.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/spacetime-02-studio-cpp.jpg"><img src="../assets/gallery/spacetime-02-studio-cpp.jpg" alt="The globe beside the studio's panel, showing a C++ program and the parameters drawn from it."></a><br><sub>The studio. A script in C++ is given what is shown and answers what to draw; the form is built from the parameters it declares. This one counts the events on physis's H3 cells, and was compiled on first use against the foundations and the domains.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/spacetime-03-hexagons.jpg"><img src="../assets/gallery/spacetime-03-hexagons.jpg" alt="Hexagonal columns in plum rising along the arcs of Indonesia and the western Pacific."></a><br><sub>What that program answered: the earthquakes on 5,415 cells of H3's resolution 3, in 60 steps of 309 days, shown here around 2001. A cell with nothing in that step raises nothing; heights follow the square root of the count, since a few cells hold most.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/spacetime-04-density.jpg"><img src="../assets/gallery/spacetime-04-density.jpg" alt="A soft band of pale gold over the Pacific's rim on the globe, in a Gaussian density."></a><br><sub>A script in Python, on numpy: a Gaussian kernel density of the same catalogue, 250 km across and over a window of 1,856 days, laid on the ground as a raster that changes with the moment.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/spacetime-05-cyclones.jpg"><img src="../assets/gallery/spacetime-05-cyclones.jpg" alt="Fine lines of tropical cyclone tracks over the western Pacific, a few bright at their fronts."></a><br><sub>IBTrACS's 400 tropical cyclones of the last three years, in September 2025: threads drawn up to the moment, brightest at the front, what has passed staying faint. Their colour is the wind, from 5.1 to 84.9 m/s.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/spacetime-06-walkers-week.jpg"><img src="../assets/gallery/spacetime-06-walkers-week.jpg" alt="Columns of plum and gold among Melbourne's towers, tallest in the centre of the city."></a><br><sub>Melbourne's 93 pedestrian counters through a mean week, here a Wednesday at 12:30. Its moments are read in the city's own zone and by the days of the week, since its Monday is nominal. Any plug-in draws a record in this way, by `ctx.st.show(record)`.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/spacetime-07-table-dropped.jpg"><img src="../assets/gallery/spacetime-07-table-dropped.jpg" alt="Fine pale lines of three journeys across Melbourne's centre, with low buildings and the record's card."></a><br><sub>A table dropped on the page, which opens the studio. Here it holds three journeys across the centre, invented for this picture; its columns are told by their names and contents, and a repeating id makes its rows tracks. A row that cannot be placed is left out and counted on the card. Among a city's buildings a thread stays faintly seen where one stands in front of it.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/works-01-tide.jpg"><img src="../assets/gallery/works-01-tide.jpg" alt="Teal water standing in Melbourne's streets between low buildings, with Street Oceanography open in the list of works."></a><br><sub>The older works, named again. *By work* lists them, with what each is, and this place's stand under its name. Street Oceanography's tide at 17:30: water one metre deep for every hundred people an hour, over buildings drawn low. This date lies beyond the record, so it is the tide the calendars alone predict.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/works-02-walkers.jpg"><img src="../assets/gallery/works-02-walkers.jpg" alt="Melbourne's towers at midday with fine coloured walkers along the streets at their feet."></a><br><sub>Human flow's agents: on a model Saturday from 12:30 to 12:45, 5,110 walkers in the district and 384 waiting at red, coloured by what they are doing (ADR 0075). Nothing here had broken in the new shell; it could no longer be found by name.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/works-03-foam-record.jpg"><img src="../assets/gallery/works-03-foam-record.jpg" alt="Event Spacetime's worldlines rising through a half-seen Melbourne beside the panel of the record and its complex."></a><br><sub>Event Spacetime: the district's record as a 2-complex rising above the city, from 2002 to 2025, with 1,195 volumes as its edges, 2,299 interfaces as its faces and 1,313 events as its vertices. The foam dims the city for itself, and gives it back when it is turned off.</sub></td>
</tr>
</table>

## 18. Quantitative Economics in the Urban Science Workbench

The toolbox of quantitative economics, moved down so that any application answers it, on the place open: its blocks, counters, wards and cells, the world's economies, or a table of one's own ([ADR 0080](../development/decisions/0080-quantitative-economics-in-the-urban-workbench.md)). Every tool can run for each place, and what it finds of places stands on the map.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/econ-01-questions.jpg"><img src="../assets/gallery/econ-01-questions.jpg" alt="Melbourne's centre beside a panel listing questions in serif italic, grouped under Melbourne, the point looked at, and the world."></a><br><sub>Questions in plain words, put to the place open. Melbourne's come first, then those about the point looked at, then the world's. Each is a tool's form filled in, and can be taken further in the form.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/econ-02-residuals.jpg"><img src="../assets/gallery/econ-02-residuals.jpg" alt="Melbourne's blocks coloured rose and lavender beneath the towers, beside a regression's results."></a><br><sub>Which blocks hold more businesses than their floor space explains? Logarithms of each across 519 blocks in the census of 2024: an elasticity of 0.78, R² 0.43. The residuals lie as a carpet beneath the towers, rose where a block holds many small premises. Neighbours' residuals resemble each other (Moran's I 0.44, p 0.002), so the reported standard errors are too small, and the answer says so.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/econ-03-uses.jpg"><img src="../assets/gallery/econ-03-uses.jpg" alt="Blocks of Melbourne's centre in pale gold and plum by their share of office floor space, beside a table of the uses."></a><br><sub>Where offices gather: each block's share of office floor space over the municipality's, in the census of 2024 (location quotients, nomos). 123 of 501 blocks stand above 1, the highest at 4.1. The table gives each use's dissimilarity from the rest.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/econ-04-recovery.jpg"><img src="../assets/gallery/econ-04-recovery.jpg" alt="Slender rose and lavender pillars among Melbourne's towers at the pedestrian counters, beside a ranked list."></a><br><sub>Where did the walkers come back after the lockdowns? A regression for each of 45 counters, its months of 2025 against those of 2019. The log ratio runs from −1.28 at Flinders Underpass to +1.03 at RMIT's Building 80. Four counters lacked the months and are left out, counted.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/econ-05-food.jpg"><img src="../assets/gallery/econ-05-food.jpg" alt="Rose blocks of a hot spot across Melbourne's centre, beside Moran's figures and scatter."></a><br><sub>Where food and drink cluster: Moran's I 0.54 over 603 blocks, each against its six nearest. At 5%, uncorrected for testing each block, 67 blocks are hot spots (rose, in the centre) and 118 cold.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/econ-06-rain.jpg"><img src="../assets/gallery/econ-06-rain.jpg" alt="Pillars at Melbourne's counters coloured by each counter's own effect, beside a panel regression."></a><br><sub>Does rain keep walkers away? Each counter against itself over 54,869 counter-days since October 2024: a millimetre of rain takes 1.4% of a day's walkers (s.e. 0.07%). Each counter's own effect stands at its place, drawn once since it does not change in time.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/econ-07-gini.jpg"><img src="../assets/gallery/econ-07-gini.jpg" alt="A line rising from 0.70 to 0.74 in the panel, beside Melbourne with nothing drawn on it."></a><br><sub>Has the spread of businesses over the blocks changed? The tool run for each census year: the Gini coefficient of the blocks' counts rose from 0.70 in 2002 to 0.74 in 2024. There is no place to draw, so the answer is a line and the map is cleared.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/econ-08-lights.jpg"><img src="../assets/gallery/econ-08-lights.jpg" alt="Hexagonal cells over Victoria, dark where small and amber about Melbourne, beside a regression."></a><br><sub>What here is brighter than its people explain? The lights of 2024 on the people of 2024, in logarithms, over 2,143 of Space2Stats's cells about Melbourne (R² 0.33). By night, a residual near zero sinks into the dark instead of glaring.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/econ-09-convergence.jpg"><img src="../assets/gallery/econ-09-convergence.jpg" alt="The globe's hexagonal mosaic of economies in plum and rose, beside the convergence of incomes."></a><br><sub>Do poorer economies grow faster? Growth from 2000 to 2019 against the income of 2000, over 202 economies: β −0.0079 a year (p 8 × 10⁻¹⁴). Each economy's growth stands on its cells of the world's mosaic, in which an area in dispute has no economy.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/econ-10-tools-moran.jpg"><img src="../assets/gallery/econ-10-tools-moran.jpg" alt="The globe with Europe in rose and much of Africa in lavender, beside the form of Moran's I."></a><br><sub>Any tool on any table here: Moran's I of life expectancy in 2019, each economy against its six nearest on the sphere. Its clusters stand on the mosaic: Europe high among high, much of Africa low among low.</sub></td>
</tr>
</table>

## 19. The Studio

Rendering projects of their own beside Explore, for figures, analysis and live code ([ADR 0081](../development/decisions/0081-the-studio.md); its full design, [2026-11-07-a-3d-gis-editor-for-figures](../development/ideas/2026-11-07-a-3d-gis-editor-for-figures.md)). A project is a canvas of frames. Its scripts, in JavaScript, Python and C++, run in a schedule ordered by what they read and write. A script made or saved while the project plays joins the next tick.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/studio-01-canvas.jpg"><img src="../assets/gallery/studio-01-canvas.jpg" alt="The Studio: a canvas over Melbourne with gold hexagonal columns, a title, an inset map, two charts and a north arrow, beside a tree of frames, layers and scripts, an inspector and a code editor."></a><br><sub>A project is a canvas of frames: the 3D world, a title, a map following it, two charts and the north and scale. Four scripts in three languages run in one schedule. A crowd that wanders (JavaScript) writes the shared crowd. Where it gathers (Python) stands columns on the world and draws a line chart. Its spread (C++) draws a histogram, and the north and scale (JavaScript) is drawn from the view.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/studio-02-arrange.jpg"><img src="../assets/gallery/studio-02-arrange.jpg" alt="The canvas in arrange mode: every frame outlined with its name and a handle at its corner, one of them chosen, its place and size in the inspector."></a><br><sub>Arranging: each frame is moved and resized on the canvas, in its pixels, while the world is held still. The inspector gives the chosen frame's place, size, ground and order, and what draws into it.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/studio-03-compile.jpg"><img src="../assets/gallery/studio-03-compile.jpg" alt="The editor with line 44 of a C++ script marked, the inspector saying it did not compile and that the version before goes on running."></a><br><sub>A C++ script saved while the project plays is compiled alone and swapped in. This version does not compile: its line is marked, and the version before goes on running, its histogram still drawn. Saved again, it is swapped in at the next tick with its state kept.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/studio-04-day.jpg"><img src="../assets/gallery/studio-04-day.jpg" alt="The canvas by day on paper: the globe over the Pacific with the month's earthquakes, an inset world map with the view's footprint in rose, charts in rose on white."></a><br><sub>By day, on paper. The month's earthquakes from the data library are a layer of the world, and a resource that scripts may read. The map follows the world, the footprint of its view drawn in rose, and draws no names.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/studio-05-export.jpg"><img src="../assets/gallery/studio-05-export.jpg" alt="The exported figure: Melbourne's region with gold columns, an inset map, a line chart and a histogram, and a north arrow with a scale bar of 10 km."></a><br><sub>The export: the whole canvas as one image, every frame drawn again at its size (here 2,400 × 1,500). The charts are vector, drawn at that size with their fonts. The scale bar is the north and scale's own: a round length from the view's metres to a pixel.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 20. Geometric Syntax

Grammars whose words are geometric, on the Urban Science Workbench's map ([ADR 0083](../development/decisions/0083-syntaxis-grammars-whose-words-are-geometric.md); the foundation [syntaxis](https://github.com/huangwanhong-maker/syntaxis)). What repeats in a place's streets, up to rotation, scale and position, becomes a rule. Weighted by use, the rules form a probabilistic grammar; conditioned on their context, a context-sensitive one. Blocks and buildings are read as words whose letters are triangles. The syntax analyser parses structures by a grammar and saves every grammar, derivation and parse.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/syntax-01-derivation.jpg"><img src="../assets/gallery/syntax-01-derivation.jpg" alt="Melbourne's centre in glass, its streets as dark ribbons with columns standing at junctions, from orchid to gold, and a card with 24 small rule drawings and a folded derivation tree."></a><br><sub>The grammar of the streets within 500 m of Melbourne's centre: 1,329 junctions and 1,193 segments, learned in under four seconds as 24 rules, the description 74% of the input's. A column stands where each rule's instance was made, from orchid (the first steps) to gold (the last). Replayed, the derivation gives back every segment exactly.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/syntax-02-step.jpg"><img src="../assets/gallery/syntax-02-step.jpg" alt="The same streets at step 7 of 24, fewer columns, the step's segments lit in rose."></a><br><sub>The derivation played step by step: step 7 of 24, rule 7, six occurrences replaced. What the step replaces is lit; what earlier steps replaced keeps their colours. The tree beneath the rules is drawn by its nonterminals alone, its 1,329 leaves folded beneath them.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/syntax-03-sample.jpg"><img src="../assets/gallery/syntax-03-sample.jpg" alt="Gold ribbons of sampled streets laid over the map, and a readout of the sample beside the rules."></a><br><sub>Streets that were never drawn, sampled from the context-sensitive grammar: the 24 rules merged by shape into 18 categories, each production's probability conditioned on its parent's category, and refused if it crosses what is drawn (about two hundred were). Its degrees are 7% from the streets' own.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/syntax-04-blocks.jpg"><img src="../assets/gallery/syntax-04-blocks.jpg" alt="The Hoddle Grid's blocks cut into coloured triangles, gold rectangles' halves, rose and violet slivers, beside an alphabet of letters with their shares."></a><br><sub>Blocks as words of triangles. The faces of the street graph are cut by their constrained Delaunay triangulation, each triangle a letter by its angles to 15° (90·75·15, 90·45·45 and their kin). The letters carry 3.14 bits each, 1.59 given the neighbour glued to them. A patch grown from the grammar of their gluing stands to the east.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/syntax-05-buildings.jpg"><img src="../assets/gallery/syntax-05-buildings.jpg" alt="Building footprints under glass towers, each cut into pale coloured triangles, and a grown patch of triangles to the east."></a><br><sub>The buildings' footprints within 350 m, 1,708 triangles in 21 letters. A neighbour tells less here than in the blocks: 0.77 bits. The grammar's growth is subcritical (0.958 children a triangle), so the patch shown is the largest of 400 draws, and the readout says so.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/syntax-06-analyser.jpg"><img src="../assets/gallery/syntax-06-analyser.jpg" alt="The syntax analyser: a triangle of triangles in orchid, rose and gold rings, three copies of the whole joined by edges at every depth."></a><br><sub>The syntax analyser on a self-similar structure: three copies of the whole, shrunk to its corners and joined by edges, at depth four. Patterns of three nodes find one rule for each depth, used 81, 27, 9 and 3 times, and the axiom is three nodes. Replayed, the positions come back within 5 × 10⁻¹⁶.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/syntax-07-parse.jpg"><img src="../assets/gallery/syntax-07-parse.jpg" alt="The same structure turned, enlarged and moved, coloured by the steps of its parse."></a><br><sub>A copy turned by 37°, scaled by 2.3 and moved, parsed by the grammar learned from the original. It is covered wholly and derived, each rule used as often as in learning, since every comparison is made by keys invariant under similarity.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/syntax-08-triangles.jpg"><img src="../assets/gallery/syntax-08-triangles.jpg" alt="A large triangle rewritten into 82 smaller ones, gold Sierpinski corners with holes, violet Pachner fans and rose midpoint subdivisions."></a><br><sub>Triangles as words of a probabilistic grammar. One triangle was rewritten by Pachner's 1–3 move, the midpoint and Sierpinski's corners into 82 triangles. From those alone, the analyser recovers the derivation bottom up: 14, 7 and 16 moves, and the one triangle it started from.</sub></td>
</tr>
</table>

## 21. Street Configuration

How each street stands in the whole, after Space Syntax, and what it explains of where Melbourne's walkers are counted ([ADR 0084](../development/decisions/0084-the-configuration-of-streets.md); the study `research/experiments/2026-11-08-street-configuration`). Integration and choice are measured on the segment map at angular, metric and topological costs and radii, and set against the mean daily counts of the City's 87 counters (2024–2026), the floor space about them and the walkers' model. The answer is that configuration ranks those counts no better than a constant.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/config-01-choice-n.jpg"><img src="../assets/gallery/config-01-choice-n.jpg" alt="Melbourne's centre drawn as street segments in orchid, darker and thicker where angular choice is high, with circles at the counters sized by their counts."></a><br><sub>How each street of Melbourne's centre stands in the whole: angular choice at radius n on the 11,304 segments of its street centre lines. The through routes of the Hoddle Grid and the roads crossing the river carry the most of the least paths between all others. The circles are the 87 counters, by their mean daily walkers: choice does not rank them (Spearman's ρ 0.07).</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/config-02-choice-800.jpg"><img src="../assets/gallery/config-02-choice-800.jpg" alt="The same map at a radius of 800 m, the local structure picked out."></a><br><sub>At a radius of 800 m, the local structure: each district's own through streets. Against the counters, ρ is −0.05. The study declared four primary tests before seeing any result (angular choice and integration at 800 m and at n). None survives Holm's correction; the best, integration at 800 m, gives ρ 0.22 and R² 0.02.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/config-03-by-radius.jpg"><img src="../assets/gallery/config-03-by-radius.jpg" alt="Two panels of R squared with each counter left out, by radius, for angular, metric and topological costs and two other networks: every line near or below zero."></a><br><sub>Every cost and radius, on the streets, with the footways and without the laneways: the R² of the log count with each counter left out stays at or below zero, apart from 0.02 among the counters far from the network's edge. Local integration at 800–1,200 m is weakly positive (ρ up to 0.32), choice relates to nothing. The counters' configuration varies as widely as the network's, so this is not a restricted range.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/config-04-against-walkers.jpg"><img src="../assets/gallery/config-04-against-walkers.jpg" alt="Left: counts against integration with a nearly flat line; right: observed against predicted daily counts for 16 counters, the walkers' model scattered more widely than configuration."></a><br><sub>Against the walkers' model of the district-economy flow study, on its own 16 counters and their daily totals, each predicted with itself left out. The walkers' model has R² −0.80 (ρ 0.54), configuration 0.00 (ρ 0.49). The model's R² of 0.72 measures how it follows the hours, not the differences between places.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/config-05-configuration-and-attraction.jpg"><img src="../assets/gallery/config-05-configuration-and-attraction.jpg" alt="Bars of R squared for configuration, floor space and both, all small; a scatter of counts against floor space."></a><br><sub>Configuration and attraction, after Hillier et al. (1993). The non-residential floor space within 250 m of each counter (the City's land-use census, 2024) explains a little more than configuration, R² 0.08 (0.04 left out), and both together 0.08. What stands at a counter (a station, a mall, the river) matters most: Southbank Promenade, QV, Flinders Lane at Swanston Street and Town Hall stand far above the line.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/config-06-layer-choice.jpg"><img src="../assets/gallery/config-06-layer-choice.jpg" alt="The workbench over Melbourne in glass, streets coloured from dark plum to cream by the rank of their choice, rose discs at the counters, and the layer's card."></a><br><sub>The layer in the workbench, anywhere: a place's streets within 1.5 km read as a whole, 10,319 segments at 800 m in 0.3 s. Each street is coloured by the rank of its choice, with Melbourne's counters in rose at their mean daily walkers. The card gives the counters' agreement with the measures shown: 75 here, choice ρ 0.19.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/config-07-layer-integration.jpg"><img src="../assets/gallery/config-07-layer-integration.jpg" alt="The same view coloured by integration: the broad boulevards bright, the lanes dark."></a><br><sub>Integration at 800 m: the boulevards bright and the laneways dark, as integration measures how near a street lies to all the others within the radius. The costs are angular (a right angle costs 1), metric or topological (a turn of more than 30° costs 1), and the radii 400 m, 800 m, 1.2 km and the whole.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/config-08-layer-choice-n.jpg"><img src="../assets/gallery/config-08-layer-choice-n.jpg" alt="The view coloured by choice at radius n, computed in 3.2 seconds."></a><br><sub>Choice over the whole of what was read (radius n), in 3.2 s on eight threads. Choice is computed by Brandes's algorithm on paths least in angle and then in length, the same on one thread or eight, on morphe's centralities.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/config-09-grammar-and-whole.jpg"><img src="../assets/gallery/config-09-grammar-and-whole.jpg" alt="The streets layer with the rules of the through streets outlined in rose, gold sampled streets on the map, and the sample's integration and choice against the streets'."></a><br><sub>The grammars answer for the whole. Each rule of the streets' grammar carries the choice of the streets it joins, and 9 of 24 rules, those of the through streets, are outlined. A context-sensitive sample keeps the city's choice (its distribution 10% from the streets') but not its integration (47% apart, median 0.50 against 0.82): the grammar reproduces local shapes and builds a less connected whole.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 22. Access to Services

Who can reach what they need, and who is left without, anywhere the workbench opens ([ADR 0086](../development/decisions/0086-access-to-services-and-unmet-need.md); nomos's decision 0008). People are GHS-POP's cells of about 1 km. Services are the buildings that Overture and OpenStreetMap call care, schools or shops, each offering its floor space. The ways are those loaded about the view, at a mode's declared speeds. Each cell is coloured by the two-step floating catchment: a service's floor space is shared among everyone who can reach it, and each cell receives its share per person, against the region's mean. The cells with nothing within reach are hatched. The figures are of what is mapped: a clinic mapped as a plain building is not counted.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/access-01-melbourne-care-foot.jpg"><img src="../assets/gallery/access-01-melbourne-care-foot.jpg" alt="Melbourne's centre with 1 km cells draped on the ground: cream around the hospital precincts of Parkville, the centre, East Melbourne and Fitzroy, plum farther out, and rose hatching where nothing is within reach; the layer's card."></a><br><sub>Care within 15 minutes on foot in Melbourne's centre: 651,000 people in the tiles loaded, and 168 buildings mapped as hospitals, clinics or doctors. 55% reach one; 45% have nothing within reach (hatched), and the Gini coefficient of access across people is 0.87. The cream cells are the hospital precincts of Parkville, the centre, East Melbourne and Fitzroy. A general practice in a shopfront is not mapped as a clinic, so these figures understate access.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/access-02-melbourne-shops-foot.jpg"><img src="../assets/gallery/access-02-melbourne-shops-foot.jpg" alt="The same view for shops: more of the map coloured, the hatching confined to the edges."></a><br><sub>Shops within 15 minutes on foot: 854 buildings mapped as retail or supermarkets. 83% of people reach some, with a Gini coefficient of 0.74; the share is greatest in the centre and along the old shopping streets.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/access-03-melbourne-care-road.jpg"><img src="../assets/gallery/access-03-melbourne-care-road.jpg" alt="The view for care by road: every cell coloured, nearly uniform."></a><br><sub>Care within 15 minutes by road, at free-flow speeds by class of road (a lower bound on a journey). Everyone reaches care, and access is nearly even: Gini 0.13, 1% of people below half the mean. By road, the hospitals' floor space is shared across the whole centre, and the measure equals the region's floor space per person.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/access-04-freetown-care-foot.jpg"><img src="../assets/gallery/access-04-freetown-care-foot.jpg" alt="Freetown with cells cream in the centre and west and most of the east hatched."></a><br><sub>Freetown, care within 15 minutes on foot: 1.72 million people in the tiles loaded, and 49 buildings mapped as care. 37% reach one; the east of the city is hatched. Access is 0.04 m² of mapped floor space a person, a thirty-fifth of Melbourne's on foot, and the Gini coefficient 0.88. The people across the estuary are hatched too: the ferry is not among the ways.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/access-05-freetown-close.jpg"><img src="../assets/gallery/access-05-freetown-close.jpg" alt="A close view of Freetown's hills with the hatching following the ground."></a><br><sub>Close to the ground in the east of Freetown. The cells are draped on the terrain as GHS-POP's own grid, so they follow the hills. The hatching is drawn by the Earth's shader in stripes fixed to the screen, so it stays crisp at every distance.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/access-06-dhulikhel-care-road.jpg"><img src="../assets/gallery/access-06-dhulikhel-care-road.jpg" alt="The hills about Dhulikhel, east of Kathmandu, with cells coloured and a few hatched at the edges; the card with the Rural Access Index."></a><br><sub>The hills about Dhulikhel, east of the Kathmandu valley, care within 30 minutes by road. Of 83,000 people in the tiles loaded, 99% reach one of the 16 buildings mapped as care. The Rural Access Index, the share of rural people within 2 km of a main road (SDG 9.1.1), is 99% of 19,018, along the Araniko Highway and its branches.</sub></td>
</tr>
</table>

## 23. Street Changes

What a change to the streets did where it was made and around it, for any city whose record of changes and counts the data library holds ([ADR 0087](../development/decisions/0087-what-a-change-did-and-around-it.md); peira's decision 0006; the study `research/experiments/2026-11-09-street-changes`). Each sensor's ring of distance along the ways from the changes as they come sets its exposure. The effects are read by ring, direct and spilled over: in a two-way regression, and against the sensors not yet reached. The same code serves Melbourne's major buildings and its walkers, and New York's protected lanes and its riders. Each record also shows what it cannot tell.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/changes-01-identification.jpg"><img src="../assets/gallery/changes-01-identification.jpg" alt="Two bar charts of sensors by the ring in which a change first reached them, the part counting before it shaded."></a><br><sub>What each record can tell, under the rings declared before the results were seen. In Melbourne, a building 200–600 m away reaches 27 of 35 counters first, and one alone enters the direct ring. In New York, all but one of 56 sensors are reached within 1.5 km, and of those within 100 m of a new protected lane, most began counting after it. Only sensors counting before their change can say what it did.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/changes-02-event-studies.jpg"><img src="../assets/gallery/changes-02-event-studies.jpg" alt="Event-time curves by ring with bands: Melbourne's near zero; New York's flat before entry and rising after about a year."></a><br><sub>The change at entering a ring, period by period, against the sensors not yet reached, with bands of two bootstrap standard errors. Melbourne's curves stay near zero. New York's, under rings of 100 and 400 m, are flat before entry (placebos of −0.1 to −0.2) and rise about a year after the recorded installation. But they rest on about seven sensors against one or two comparisons, and the bands say so.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/changes-03-estimates.jpg"><img src="../assets/gallery/changes-03-estimates.jpg" alt="Two forest plots of estimates with 95% intervals under several sets of rings, by two estimators."></a><br><sub>Every estimate under every set of rings that was run, by both estimators, with 95% intervals. Melbourne's straddle zero and change sign with the ring's bound. In New York the regression's direct effect holds near +0.69, a doubling, under every narrow set, with intervals from about zero to fourfold. The estimates against those not yet reached swing from −18% to an elevenfold rise.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/changes-04-melbourne.jpg"><img src="../assets/gallery/changes-04-melbourne.jpg" alt="Melbourne's centre in 2014 with counters coloured by their own change and developments marked, and the card with the estimates by ring."></a><br><sub>The plug-in in Melbourne, the clock in June 2014: 21 of the 47 major developments near a counter stand, the rest to come. The counters are coloured by their own change across their entry. The card gives the effects by ring, both estimators, the event study, and that 10 of the 28 counters reached have a change of their own: counting before it came, with counters not yet reached to compare with.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/changes-05-melbourne-sensor.jpg"><img src="../assets/gallery/changes-05-melbourne-sensor.jpg" alt="The Melbourne Central counter picked: its walkers a day from 2009 to 2019, reached in 2012, its own change +9%."></a><br><sub>A counter picked: Melbourne Central's walkers a day, 2009–2019. It was reached in 2012 by a development within 600 m along the ways. Its own change across that entry is +9% against those not yet reached, one sensor's difference in differences, drawn and not tested.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/changes-06-newyork.jpg"><img src="../assets/gallery/changes-06-newyork.jpg" alt="Manhattan and Brooklyn in June 2018 with protected lanes in gold, the card with the effects by ring, several not estimable."></a><br><sub>The plug-in in New York, the clock in June 2018: 581 of the 1,770 protected lane segments near a sensor stand, in gold. Under the declared rings, the inner rings are not estimable against those not yet reached: no sensor is left to compare with. The regression gives +100% (−5% to +320%) within 100 m.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/changes-07-newyork-sensor.jpg"><img src="../assets/gallery/changes-07-newyork-sensor.jpg" alt="The Manhattan Bridge path counter picked: riders a day by month, 2013–2026, with its seasons, reached in April 2014."></a><br><sub>The Manhattan Bridge path's riders a day, month by month from 2013, each summer's crest and winter's trough. It was reached in April 2014 by a lane within 1.5 km. Its own change across that entry, −25%, is set against the few sensors not yet reached: the record's limits in one sensor.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 24. What People Pay For

Preferences revealed and stated ([ADR 0088](../development/decisions/0088-what-people-pay-for.md); tyche's decision 0015, nomos's 0009, peira's 0007; the study `research/experiments/2026-11-09-what-homes-pay-for`). Revealed: a hedonic model of Brooklyn's home prices with the spatial dependence they carry, the model chosen by Lagrange multiplier tests. Stated: a survey about a street, its choice sets designed at priors, and the respondents each willingness to pay needs.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/demand-01-amenities.jpg"><img src="../assets/gallery/demand-01-amenities.jpg" alt="Estimates with intervals of what the subway, a park, a protected lane and the centre add to a home's price, under four models."></a><br><sub>What the subway, a park, a protected lane and the centre add to a Brooklyn home's price, on 2,000 homes sold in 2025 at their 8 nearest neighbours. Least squares credits a lane within 300 m with +21%. The lag model, which the tests choose, gives +7% directly, or +21% with the spillover through neighbouring prices. The error model gives +5%, with an interval reaching zero. The subway's effect falls from −0.9% for 10% farther to −0.1%.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/demand-02-robustness.jpg"><img src="../assets/gallery/demand-02-robustness.jpg" alt="The lane's premium and the subway's effect across five runs, least squares far from the spatial models."></a><br><sub>Across three samples and three numbers of neighbours, the rule chooses the lag model every time (ρ 0.52–0.70). Least squares credits the lane with +21% to +25%, the spatial models with +4% to +11%. Part of what least squares calls the lane's premium belongs to the neighbourhood it was built in.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/demand-03-survey.jpg"><img src="../assets/gallery/demand-03-survey.jpg" alt="Respondents needed against the half-width of the interval for four willingnesses to pay, falling as the square of the half-width."></a><br><sub>How many must answer a survey about a street. Twelve sets of three (a protected lane, trees, minutes more on the way, a levy) are designed at priors by coordinate exchange. For each willingness to pay, the respondents needed fall as the square of the precision asked: 7 for a lane's worth within ±$5 a month, 13 for trees'.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/demand-04-brooklyn.jpg"><img src="../assets/gallery/demand-04-brooklyn.jpg" alt="Brooklyn with homes as small columns coloured rose or sea glass by their residuals, and the card with the amenities' premiums by model."></a><br><sub>The plug-in in Brooklyn. Each home sold is coloured by what it sold for against what its rooms, land, age and place predict in the chosen model: rose dearer, sea glass cheaper. The card gives the amenities' premiums under least squares, the lag model with its spillover, and the error model, the tests that chose the lag, and the lane's premium at the median price: $85,000 against least squares' $241,000.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/demand-05-survey.jpg"><img src="../assets/gallery/demand-05-survey.jpg" alt="The survey card with priors, the design's settings and the respondents needed for each attribute."></a><br><sub>A survey about a street, designed in the page: priors for what a lane, trees and a minute are worth against a levy; 12 sets of three; the respondents each willingness to pay needs for ±$5 a month. The cards download as a table for a survey to field, and its answers are estimated by nomos's conditional logit.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 25. What Could Be Built

The generative design loop ([ADR 0089](../development/decisions/0089-what-could-be-built.md); physis's decision 0025; the study `research/experiments/2026-11-09-what-could-be-built`). Pick a block anywhere: its buildings become lots, and designs of podiums, upper parts and a passage under rules one declares are searched by heuresis's NSGA-III. Each design is judged by six measures from the architecture domain and urban science: floor, winter sun on the streets, winter sun on the neighbours' faces, the heat a winter day needs, the streets' integration, and the floor within a five-minute walk. The workbench's plug-in *Architecture* draws the front on its card; the design chosen stands on the map in place of the block's buildings, over the hours of sun on the ground about it.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-01-balanced.jpg"><img src="../assets/gallery/design-01-balanced.jpg" alt="Melbourne's centre with a block redesigned as ivory podiums and rose towers, a passage across it, and the card with six measures against the block as built and a scatter of the front."></a><br><sub>Collins Street's block under a street wall to 24 m with towers set back 10 m above it, to 100 m, at a plot ratio of 12. The balanced design, whose worst measure on the front is least: 135,000 m² of floor against the 181,000 m² standing now, 18% more winter sun on the streets, a passage across the block. The block's own buildings are hollowed from the city so that the design stands alone; the card's table puts each measure beside the block as built, the better in rose.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-02-street-sun.jpg"><img src="../assets/gallery/design-02-street-sun.jpg" alt="The same block with lower podiums and slimmer towers, the ground about it in cells from plum to gold by hours of winter sun."></a><br><sub>The design with the most winter sun on the streets: 35,300 m²·h against 25,100, at half the floor (93,900 m²). The cells on the ground are the hours of sun at 10:00–14:00 on the winter solstice, plum for none and gold for all five: the sun falls through the passage and the setbacks onto the lane behind.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-03-floor.jpg"><img src="../assets/gallery/design-03-floor.jpg" alt="The same block filled with podiums and towers to 70 m, the card showing 180k of floor against 181k as built."></a><br><sub>The design with the most floor: 180,000 m², 99% of what stands, with no passage and 99% of the street line walled. It needs 118 Wh per m² of floor on a winter day against the block's 97: no design under these rules is warmer per m² than what stands, whose buildings fill their footprints and share their walls.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-04-studio.jpg"><img src="../assets/gallery/design-04-studio.jpg" alt="The Studio with a captured view of the redesigned block and five scatter charts of floor against each other measure as frames on its canvas."></a><br><sub>The view captured in Explore and laid in the Studio. The plug-in gives the capture its figures, and the Studio lays them as charts of their own: floor against each of the other five measures, one dot a design of the front, each frame movable and exported with the canvas.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-05-front.jpg"><img src="../assets/gallery/design-05-front.jpg" alt="Parallel coordinates of 128 designs over six measures, each relative to the block as built, coloured by passage."></a><br><sub>The front of Collins Street's block in the study, run on the data library's city model without the page: every design's six measures against the block as it stands. No design reaches its floor (the best, 96–98% over three seeds); winter sun on the streets rises by up to 38–54%, and by 10–16% while four fifths of the floor are kept; every design needs more heat per m². A passage moves the streets' integration by at most 0.2%, and most designs open the one across the block.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-06-blocks.jpg"><img src="../assets/gallery/design-06-blocks.jpg" alt="Six panels: three blocks, floor against winter sun on the streets above and against heat per square metre below, dots by rules and a square for the block as built."></a><br><sub>Three blocks under three rules, keeping a tenth of the floor. In the Hoddle Grid the rules hold less than stands (at most 85% in Collins Street, 77% in Bourke Street); mid-rise's plot ratio of 4.5 cannot keep half of it. In Carlton a street wall and towers can double the floor of its row houses, or bring up to 16% more winter sun to its streets; towers apart find nothing, their 6 m setbacks swallowing its lots.</sub></td>
</tr>
</table>

## 26. A Board for Thought

Tabula ([ADR 0090](../development/decisions/0090-a-board-for-thought.md)): a board on which thought is set out and tied to evidence, to which subjects come as plug-ins. The numbers on its notes are placeholders; the data its modules read are the data library's.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/board-01-market-size.jpg"><img src="../assets/gallery/board-01-market-size.jpg" alt="A board with six notes in a region, three figures of 8.64 M, 4.32 M and 346 k a year beside them, and a loop drawn by hand about the first."></a><br><sub>The size of a market from assumptions written on notes, each with its range; the figures follow, and say what they rest on. The loop is the pen's.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/board-02-where-the-buyers-are.jpg"><img src="../assets/gallery/board-02-where-the-buyers-are.jpg" alt="Three module cards, a world map of economies in shades of orchid, a bar chart of fifteen economies and a map of economies in four colours."></a><br><sub>Where the buyers are: three modules run from the left on the data library's economies, and their tables drawn as maps and a chart. Areas in dispute are hatched.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/board-03-where-the-offers-are.jpg"><img src="../assets/gallery/board-03-where-the-offers-are.jpg" alt="A module card beside a map of the blocks of the City of Melbourne with some 1,700 points clustered in the centre."></a><br><sub>Where the offers are: the 1,677 cafés and restaurants of the City of Melbourne in 2024 (CLUE), on its blocks.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/board-04-the-offers-in-the-round.jpg"><img src="../assets/gallery/board-04-the-offers-in-the-round.jpg" alt="Melbourne's centre in three dimensions, pale towers with small dark columns on their roofs and along the streets."></a><br><sub>The same in the round, by the plug-in <i>gis-3d</i>: each place a column on the roof it lies under, on the data library's city model.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/board-05-how-fast-it-would-spread.jpg"><img src="../assets/gallery/board-05-how-fast-it-would-spread.jpg" alt="Two assumption notes, a module card, a lattice of small squares partly filled with a clock beneath, and a chart of four S-curves."></a><br><sub>How fast it would spread, by the plug-in <i>agents</i>: buyers on a lattice at step 8, and the mean of the runs beside Bass's curve and its low and high.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/board-06-the-events-of-a-history.jpg"><img src="../assets/gallery/board-06-the-events-of-a-history.jpg" alt="A module card and a wide card of forty events on a line of time from 1543, in coloured dots with their names."></a><br><sub>The events of a history, by the plug-in <i>history</i>: the first forty occasions of the canon of the Scientific Revolution, each kind in a colour of its own.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/board-07-hypotheses-and-evidence.jpg"><img src="../assets/gallery/board-07-hypotheses-and-evidence.jpg" alt="Three green fact notes joined to two lilac hypothesis notes by links marked supports and contradicts, and a blue method note."></a><br><sub>The plug-in <i>research</i>: hypotheses with what supports and what contradicts them. The board is of no subject.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/board-08-by-night-with-a-layer-of-sketches.jpg"><img src="../assets/gallery/board-08-by-night-with-a-layer-of-sketches.jpg" alt="By night, a SWOT of four regions with seven notes, a rose loop drawn about one, and the panel listing a layer named Sketches above the ground."></a><br><sub>By night, with a layer of sketches over the notes: a layer is hidden, held or made faint with all that lies on it.</sub></td>
</tr>
</table>

An agent on the board ([ADR 0091](../development/decisions/0091-an-agent-on-the-board.md)): one says what one wants, and a language model (Claude Opus 5.5 here) sets it out by the board's own operations and the plug-ins one allows. What it wrote is as it wrote it; its numbers are its own placeholders, and it says so.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/board-09-an-agent-sizes-a-market.jpg"><img src="../assets/gallery/board-09-an-agent-sizes-a-market.jpg" alt="A board with six lilac assumption notes in a region, a figure of 225 k, 394 M and 788 k beneath them, a module card and a map of points; at the right a panel with a request on rose paper, nine ticked lines of what was done, and an answer in words."></a><br><sub>A market sized from an empty board. The agent laid six assumptions with their ranges and a figure computing from them, ran the module of Melbourne's cafés and restaurants and drew its 1,677 places on a map. Each line with a tick is a step of the board's history.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/board-10-what-the-agent-may-use.jpg"><img src="../assets/gallery/board-10-what-the-agent-may-use.jpg" alt="The agent's settings beside a board: a provider, an empty field for a key, a model and an effort; then six plug-ins with ticks, each with what it brings, and a tick for running modules."></a><br><sub>Its settings: who answers, and what it may use. The plug-ins are listed with what each brings; those ticked are the agent's to draw on. A key is kept in one's own settings folder, outside the repository, and is never given back to the page.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/board-11-a-plan-drawn-by-the-agent.jpg"><img src="../assets/gallery/board-11-a-plan-drawn-by-the-agent.jpg" alt="By night, a brainstorm of notes about a question, and beside it a Gantt chart of eleven entries in three groups with a rose line under its title and a clay risk note joined to it; at the right the panel with the request, six ticked lines and the answer."></a><br><sub>By night, on a board that had a brainstorm on it: a six-week plan from the next Monday, written in the board's lines and read without an error, its title underlined with the pen, and a risk joined to it.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 27. A Market on the Map

Agora ([ADR 0092](../development/decisions/0092-the-markets-domain-and-agora.md)), the first work on the markets domain, replaced the same day by Market Studio (§28) and kept here as the record: the market of a city as buyers, offers and the kernel between them, on the markets domain. Melbourne's centre in the census year 2024 (City of Melbourne, CLUE, CC BY 4.0; streets © OpenStreetMap contributors). The kernel is presumed: Huff's model on minutes walked, with what each buyer brings assumed. No figure here is a measurement of sales.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agora-01-the-market.jpg"><img src="../assets/gallery/agora-01-the-market.jpg" alt="A map of Melbourne's centre: blocks in shades of sea green, darker at the edges, some 1,570 violet dots clustered in the grid; at the left a panel of assumptions, at the right figures and a list of twelve sellers with bars."></a><br><sub>The market of cafés and restaurants: 1,571 outlets of 1,477 sellers. The blocks are coloured by the part of their spend that buys nothing; at the right, how much buys, who sells, and how concentrated they are.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/agora-02-whose-custom.jpg"><img src="../assets/gallery/agora-02-whose-custom.jpg" alt="The map nearer, blocks in shades of violet fading with distance from one outlet marked in coral, several blocks outlined, lines from it to twelve rivals; at the right its sales, the minutes holding half and four fifths of its custom, and a list of rivals with percentages."></a><br><sub>Whose custom one outlet's is: its trade area as a density on the blocks, the blocks outlined holding three fifths of it in the fewest buyers, and where its custom would go if it closed.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agora-03-where-to-open.jpg"><img src="../assets/gallery/agora-03-where-to-open.jpg" alt="The map with three coral rings numbered 1 to 3 in the south and west; at the right, three sites with gains of 1.33 M, 1.28 M and 1.12 M, and a note on how they were chosen."></a><br><sub>Where to open: three of the census's vacant spaces for a newcomer, each the site of greatest gain. Chosen so, they gain at least 63% of what the best three would, since a seller's demand is submodular in its sites.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/agora-04-how-large.jpg"><img src="../assets/gallery/agora-04-how-large.jpg" alt="The map in shades of gold; at the right a size of 542 M with bounds of 280 M and 1.09 B, seven quantities with their ranges, a tornado of five bars, and a seller's total, serviceable and obtained market."></a><br><sub>How large: the census's dwellings and offices times five assumptions, each with its range. The bounds are exact; the tornado shows which assumption could change the size most.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/agora-05-sent-to-the-board.jpg"><img src="../assets/gallery/agora-05-sent-to-the-board.jpg" alt="A board over the right of the map: a green fact note and a lilac assumption note with quantities, a figure showing 266 M, 276 M and 542 M, a rose insight note, a table and a map card of points."></a><br><sub>A finding sent to the board, where it is written about: the size as quantities on notes and a figure that the board reckons again by itself, and one outlet's custom as a table and a map.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/agora-06-supermarkets-by-night.jpg"><img src="../assets/gallery/agora-06-supermarkets-by-night.jpg" alt="By night, the same map for supermarkets and grocers: 94 pale dots, blocks in sea green with many dark ones away from the grid."></a><br><sub>By night, another kind of business: supermarkets and grocers, 94 outlets. More of the spend has nothing within reach, and the four largest sellers hold 16%.</sub></td>
</tr>
</table>

## 28. A Studio for Market Analysis

Market Studio ([ADR 0093](../development/decisions/0093-market-studio.md)), which replaced Agora (§27): projects of market analysis on one's own data, with slices of space and time, tools with declared parameters and scripts of one's own, layers that move with a clock, charts and boards. The example is the City of Melbourne's census of land use and employment, 2002–2024 (CLUE, CC BY 4.0; streets © OpenStreetMap contributors). The figures of a market rest on a presumed kernel and on assumed spends; the counts are the census's.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-01-the-project.jpg"><img src="../assets/gallery/market-studio-01-the-project.jpg" alt="A page in three columns: at the left a project's slices, data, quantities and tools; in the middle a map of Melbourne's streets with some 1,700 violet dots and a clock set at 2024; at the right the project in a sentence."></a><br><sub>A project: five slices, four sources, seven quantities, the tools. The cafés and restaurants of 2024 on the streets; the clock runs over the 23 years of the slice.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-02-data-as-it-is.jpg"><img src="../assets/gallery/market-studio-02-data-as-it-is.jpg" alt="A table of cafés with the role of each column written beneath its name; at the right a panel binding nine roles to columns, and a filter of one line."></a><br><sub>Data left as they are: the census's file of every business in every year, of which a filter keeps the cafés. The person says which column is the latitude, the time, the name.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-03-the-market-of-a-slice.jpg"><img src="../assets/gallery/market-studio-03-the-market-of-a-slice.jpg" alt="The map near: the blocks of the Hoddle Grid in shades of violet within a dashed box, a thousand dots of several sizes, and a legend of two layers."></a><br><sub>The market of one slice, the Hoddle Grid in 2024: 1,036 outlets of 975 sellers. Blocks by the part of their spend that buys nothing, outlets by what they would sell. The kernel is presumed, and the edge of a slice reads as less served than it is.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-04-openings-and-closings.jpg"><img src="../assets/gallery/market-studio-04-openings-and-closings.jpg" alt="A line rising from 900 in 2002 to 1,800 in 2019, falling to 1,600 in 2022 and rising again; at the right the chart's form."></a><br><sub>Openings and closings: the census read as 5,902 lives. How many were there, year by year.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-05-how-long-they-last.jpg"><img src="../assets/gallery/market-studio-05-how-long-they-last.jpg" alt="Five curves falling from 100 in steps, close to one another, crossing 50 near five years; a legend of five cohorts."></a><br><sub>How long they last, by the years they opened in: half of every cohort are gone after five years. The steps at even durations are the record's: part of it is revised every second year.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-06-a-predefined-chart.jpg"><img src="../assets/gallery/market-studio-06-a-predefined-chart.jpg" alt="Stacked bars for 23 years in a dozen colours, the lowest and largest band violet; a legend of thirteen small areas."></a><br><sub>A predefined chart: the cafés counted by year and split by small area, with no code. The panel offers six kinds of chart and five ways of gathering.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-07-on-the-board.jpg"><img src="../assets/gallery/market-studio-07-on-the-board.jpg" alt="A board with a rose note and a lilac note at the left, three tables in the middle, and beside them a map of points, a chart of bars and a second map."></a><br><sub>A result sent to the board: what was found and what was presumed as two notes, each table with the card that draws it.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-08-a-tool-of-ones-own.jpg"><img src="../assets/gallery/market-studio-08-a-tool-of-ones-own.jpg" alt="A sheet over the page holding a script in Python of some thirty lines, with keys to keep and to close."></a><br><sub>A tool of one's own: a script that declares its parameters and answers a table, a note or a figure. The contract is the board's, so it runs in Tabula too.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/market-studio-09-whose-custom-by-night.jpg"><img src="../assets/gallery/market-studio-09-whose-custom-by-night.jpg" alt="By night: the grid's streets in pale lines, a thousand lilac dots, and at the west a few blocks from pale to deep violet."></a><br><sub>By night: whose custom the Grid's largest outlet is, block by block. The scale is turned, so that the pale end stands for the most.</sub></td>
</tr>
</table>

## 29. A Building Drawn by Hand

The Design Studio ([ADR 0095](../development/decisions/0095-the-design-studio.md), [ADR 0096](../development/decisions/0096-what-stands-in-the-rooms.md)): a building drawn by hand on any lot of any street, furnished, and walked through at a person's height. The person designs; the studio tells what the drawing does, after every change. What follows from a drawing is the architecture domain's (`plan`, `programme`, `interior`, the siting rules of `rules`), read by a C++ engine; the document, its operations and the view are the visualization layer's. Nothing in these pictures was generated or borrowed: each building was drawn by the operations the tools use, and each piece of furniture is built here to its size.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-01-the-plan.jpg"><img src="../assets/gallery/design-studio-01-the-plan.jpg" alt="A page with tools at the left, a plan of a house of seven rooms in the middle with walls filled in plum, doors with their swings, windows in the walls and furniture by its symbols, and at the right a table of the rooms with their areas, widths and shares of glass."></a><br><sub>The plan of the example house, drawn and furnished by the studio's own operations. Each room is a face of the walls: its area inside them, its width, its glass and openable area as shares of its floor, the doors passed from the outside. The living room is in hand.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-02-rules-one-by-one.jpg"><img src="../assets/gallery/design-studio-02-rules-one-by-one.jpg" alt="The same plan, two rooms marked in rose with the words light and air; at the right a list of rules, each with a tick, what was asked and what was found, and a clause number in small capitals."></a><br><sub>The rules of a scheme, one by one: Victoria's standards for one dwelling on a lot, each with its clause, what was asked and what was found. The house meets every rule of siting; the third bedroom and the kitchen have too little glass and too little that opens, and say so on the plan. The values are a survey's reading of the scheme at amendment VC322.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-03-the-brief.jpg"><img src="../assets/gallery/design-studio-03-the-brief.jpg" alt="The plan with one bedroom narrower than the others and outlined in rose; at the right a list of statements, one of them crossed: three bedrooms of at least 9 square metres, two found."></a><br><sub>The brief, statement by statement. A wall moved by hand has left the third bedroom under 9 m², and the brief of a household of four says which statement fails and why. Undo takes it back.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-04-what-stands-in-the-rooms.jpg"><img src="../assets/gallery/design-studio-04-what-stands-in-the-rooms.jpg" alt="The plan near, over three bedrooms: a wardrobe in rose at the foot of a double bed, each with a dashed rectangle of the floor it needs, the two overlapping; at the right the wardrobe's size and a sentence saying the bed stands in the floor it needs."></a><br><sub>What stands in the rooms. A wardrobe moved to the foot of the bed: each then stands in the clear floor the other needs, and both are drawn in rose with that floor. A piece is found within its room, apart from the others, usable, and reached by a person 0.6 m wide from the room's door. The floors are the catalogue's defaults, not a standard's.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-05-in-the-round.jpg"><img src="../assets/gallery/design-studio-05-in-the-round.jpg" alt="The house without its roof seen from above and to one side: the tops of its walls in plum where they are cut, floors of boards and tiles, beds, a sofa, a table with chairs, a kitchen with its island."></a><br><sub>The building in the round: walls standing to their storey's height and cut at their openings, their cut tops inked as on the plan, floors laid by the use of their rooms, the 29 pieces of the example in their places.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-06-coming-in.jpg"><img src="../assets/gallery/design-studio-06-coming-in.jpg" alt="A hall seen at eye height from its door: boards running away, a console with a vase, door frames on both sides, small lights in the ceiling; in the corner a small plan with a rose dot and a fan at the hall's west end."></a><br><sub>Walking through: one comes in at the door from the outside, the eye at 1.6 m. The small plan shows the storey, where one stands and the field one sees; a click on it puts the eye there.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-07-the-living-room.jpg"><img src="../assets/gallery/design-studio-07-the-living-room.jpg" alt="A living room at eye height: a table with four sage chairs, an island and a kitchen behind, pendant lamps, a picture on the wall, a tall window with sunlight falling on the boards, the arm of a rose armchair."></a><br><sub>The living room toward the kitchen, by an afternoon's light from the south-west. The pieces are the catalogue's examples, each built from a few eased solids to the size its piece has; the boards, the tiles and the picture are drawn from seeded sequences. Nothing is a photograph or a borrowed model.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-08-the-kitchen.jpg"><img src="../assets/gallery/design-studio-08-the-kitchen.jpg" alt="A kitchen at eye height: an island with a pale top and an oak front, a run of cabinets with brass handles, a black hob under a hood, a sink with its tap, two pendant lamps, a door open to the hall."></a><br><sub>The kitchen from its south-west corner. A counter is as long as its piece: its doors are counted from its width.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-09-a-bedroom.jpg"><img src="../assets/gallery/design-studio-09-a-bedroom.jpg" alt="A bedroom at eye height from its far corner: a double bed with a rose headboard and cover and two pillows, a lilac chair at a desk, the door ajar on its hinge with a brass handle."></a><br><sub>A bedroom from its far corner. Doors hang on their hinges, open into the side they are drawn to swing to; skirtings run between them.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-10-a-piece-in-hand.jpg"><img src="../assets/gallery/design-studio-10-a-piece-in-hand.jpg" alt="The living room's sofa in sage green under a window, a rose line about its foot on the floor, a plant and a floor lamp beside it, a low table on a rug before it; at the right its size, the floor it needs, eight cloths to choose from, and a sentence that it stands well."></a><br><sub>A piece in hand, from within: a click takes it, a drag moves it over the floor, against a wall it turns its back to it. Here the sofa is given another cloth. Its size and the floor it needs are its own to change; a model of one's own, a glTF file, can take the catalogue's place.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-11-by-night.jpg"><img src="../assets/gallery/design-studio-11-by-night.jpg" alt="By night: the house in the round on dark ground, lit from within by its lamps, the rooms glowing warm; at the right a table of elements with quantities and two columns of rates, and a range of cost above it."></a><br><sub>By night the rooms are lit by their own lamps. Beside it, what the house is made of and what that would cost between each quantity at its low rate and at its high. The rates are presumed, and the page says so: no open source of building rates was found.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-12-any-street.jpg"><img src="../assets/gallery/design-studio-12-any-street.jpg" alt="A map of a district of small buildings in pale lilac with a wide street running north; in the middle a lot outlined, a house of three rooms with its furniture drawn within it; at the right the place's coordinates and the lot's four edges."></a><br><sub>Any street: a place given by name, its 1,848 buildings and 94 ways within 320 m read from the world's map with no preparation, a lot traced on one of them and a house drawn and furnished on it. The edge beside the way is taken to face the street. Kyoto; buildings and ways © OpenStreetMap contributors, Overture Maps Foundation.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-13-among-its-neighbours.jpg"><img src="../assets/gallery/design-studio-13-among-its-neighbours.jpg" alt="That house in three dimensions among pale blocks that cast shadows, its walls cut low so that a sofa, a table, a bed and a kitchen are seen within; a bar below gives a day, a solar hour and the Sun's height and bearing."></a><br><sub>The same house among its neighbours, under that place's Sun at ten in the morning on 20 March (44° high, bearing 133°), its walls cut at 1.2 m as a model's. A neighbour with no height in the data stands 6 m, which is presumed.</sub></td>
</tr>
</table>

**The outside** ([ADR 0097](../development/decisions/0097-the-shell-of-a-drawn-building.md)): the roof, the walls' cladding, the garden, the elevations, and the light at the glass. The roof's faces, the walls carried up to it, the sun, the sky and the daylight are the architecture domain's (`shell`, `environment`), on physis's roof of equal slope.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-14-elevations.jpg"><img src="../assets/gallery/design-studio-14-elevations.jpg" alt="Four drawings of a house on one sheet: from the south a long wall under a tiled roof with two windows, from the east and the west a gable with a door or a window, each with dotted levels at the left marked plus 3.00 and plus 5.67, a small figure of a person, and pale round trees behind."></a><br><sub>The four elevations of the example house, drawn from its plan at one scale: the walls that face the eye with their windows and doors, the roof's faces with their courses, the gables carried up to the ridge, the levels, a person of 1.7 m. Trees behind are filled, those before the house are dashed. Beside it, the shell: the roof's form, pitch, eaves, cover and gables, the cladding and its tone.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-15-the-roof-on-the-plan.jpg"><img src="../assets/gallery/design-studio-15-the-roof-on-the-plan.jpg" alt="The plan of the house with a dashed lilac rectangle about it a little beyond the walls and a heavier lilac line running east and west through its middle; round trees in the garden north and south of it."></a><br><sub>The roof over the plan while the shell is looked at: its edge 0.45 m beyond the walls, and its ridge. The roof is the footprint's straight skeleton read as a height (physis), its area the plan's over the cosine of the pitch, exactly: 152.7 m² over 135.5 m².</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-16-from-the-street.jpg"><img src="../assets/gallery/design-studio-16-from-the-street.jpg" alt="The house in three dimensions from above its south-west corner: white weatherboards, a roof of terracotta tiles with a white fascia, a brown door in the gabled west wall, tall windows through which a table and chairs are seen, two shrubs, a tree and a hedge."></a><br><sub>From the street: weatherboards mapped in metres so that the courses run on round the corner, a gabled roof of clay tiles with its soffit and fascia, the gable wall carried up to it, the furnished rooms seen through the glass. Every texture is drawn from a seeded sequence.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-17-from-the-garden.jpg"><img src="../assets/gallery/design-studio-17-from-the-garden.jpg" alt="The same house from the north-east, over a garden with a large tree, a smaller one and a bench, a hedge along the lot's edge."></a><br><sub>From the garden, north-east: the lot bounded by a hedge on the edges that face no street, a bench under the trees. What stands outdoors is in the catalogue, and is judged by no room.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-18-walking-up-to-it.jpg"><img src="../assets/gallery/design-studio-18-walking-up-to-it.jpg" alt="At eye height outside the house, close to a tall window: inside, a pink armchair, a television, a table with green chairs and a pendant lamp; weatherboards and the tiled eave above; a small plan in the corner says Outside."></a><br><sub>Walking up to it: one goes out by the door and round the house, the eye at 1.6 m. The small plan says where one stands.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-19-under-the-tree.jpg"><img src="../assets/gallery/design-studio-19-under-the-tree.jpg" alt="At eye height in the garden under a tree's crown, a bench of timber slats before one, looking toward the north wall of the house with three windows under the tiled eave."></a><br><sub>Under the tree in the garden, looking back at the bedrooms' windows. A person passes beneath a tree; a hedge and a bench stop them.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-20-a-hip-of-slate-over-brick.jpg"><img src="../assets/gallery/design-studio-20-a-hip-of-slate-over-brick.jpg" alt="The same house with a hipped roof of grey slate and walls of red-brown brick."></a><br><sub>The same plan under a hip of slate, over brick of a clay tone: two changes in the Shell panel, each undone like any other. The roof's area is the same 152.7 m², since every face has the same pitch.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-21-light-among-the-neighbours.jpg"><img src="../assets/gallery/design-studio-21-light-among-the-neighbours.jpg" alt="The plan of a long narrow house turned with its lot among large pale neighbours; at the right a table of rooms with glass, sky, daylight and sun, two bars for the Sun in and the heat lost, and three declared values."></a><br><sub>The light at the glass, among the neighbours: a house drawn on a lot traced in Brooklyn, read against the 299 buildings within 150 m on 21 December. Each room's angle of visible sky, its average daylight factor (BRE's estimate) and the hours its best window is in the Sun; beneath, a clear day's direct gain through the glass beside the fabric's loss at two declared temperatures. Buildings and ways © OpenStreetMap contributors, Overture Maps Foundation.</sub></td>
</tr>
</table>

**The street** ([ADR 0098](../development/decisions/0098-the-street-a-building-stands-on.md)): the street a building stands on, measured between the faces that stand on it (urban science's `section`), divided by hand into strips, with the sun on its footpaths and how high each building beside it may rise.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-22-the-street-in-section.jpg"><img src="../assets/gallery/design-studio-22-the-street-in-section.jpg" alt="A section across a street: a tall building at the left cut off at the top and marked 44 m, a lower pink building at the right marked 6 m, between them footpaths with small figures, two trees, three cars, each strip's width beneath, a dimension of 22 m between the faces, a golden ray from the right roof and dashed lines to the sky; beneath, a long strip with pale blocks on either side of a centreline; at the right the street's measures and its strips as a list."></a><br><sub>The street in section: Carroll Street, taken in hand by its name and read along 240 m. At a station, the faces on either side at their heights (the building drawn in rose), the width between them, the sky the centreline sees, and the Sun at the hour chosen: the ray that grazes the roof and the ground it lights. The strips were set out by hand: footpaths, verges with trees, two lanes, parking. Beneath, the whole street unrolled: the faces by their distance, darker the higher, each footpath's hours of sun, the station in hand.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-23-a-neighbour-raised.jpg"><img src="../assets/gallery/design-studio-23-a-neighbour-raised.jpg" alt="The same view at another station between two tall buildings both cut off at the top; at the right a table of buildings along the street with columns now, takes, may rise to and set, one row marked set here at 30 m and one row the building drawn."></a><br><sub>How high each may rise: of every building that stands on the street, its height, the sun it takes from the footpaths as it stands, and the greatest height at which every footpath point that has its hours keeps them (Knowles's solar envelope for one building, exact). A neighbour given 30 m in place of the map's 14.8, 15 m past its limit: it now takes 0.26 h, and the left footpath's mean falls from 1.24 to 1.11 h. The height is the design's, not the map's.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-24-the-street-in-the-round.jpg"><img src="../assets/gallery/design-studio-24-the-street-in-the-round.jpg" alt="A street in three dimensions between pale lilac blocks: grey lanes, light footpaths, two rows of small round trees on green verges running into the distance."></a><br><sub>The street in the round: its strips lie along the way as ribbons at their levels, the trees on its verges every nine metres, the neighbours at the heights the map gives or the design sets.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/design-studio-25-walking-the-street.jpg"><img src="../assets/gallery/design-studio-25-walking-the-street.jpg" alt="At eye height on a footpath of pale pavers beside a green verge with a row of trees, a grey carriageway, blocks of buildings on both sides and a blue sky."></a><br><sub>Walking the street one has drawn, the eye at 1.6 m on its footpath, under the place's Sun at one in the afternoon on 21 December.</sub></td>
</tr>
</table>


## 30. Land Use and Transport

Land use and transport fed back year by year ([ADR 0094](../development/decisions/0094-land-use-and-transport-interacting.md); nomos's decision 0010; the study `research/experiments/2026-11-12-land-use-and-transport`). In the Urban Science Workbench, pick a place anywhere and put a change on the map: a road widened or closed, more dwellings allowed, jobs added. The years run as things stand and with the change. Dwellings follow rents, households choose places by their access to jobs, and the journeys to work settle on the congested roads. The cells take the colour of what the change does to their households, the roads of their load in the peak hour. Beside it, the model's parts are tested on twenty-two years of New York's journeys to work.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/luti-01-fishermans-bend.jpg"><img src="../assets/gallery/luti-01-fishermans-bend.jpg" alt="Melbourne's centre in rose under the layer's cells, its main roads as pale gold ribbons, and the card with the changes, the households and a chart of ten years."></a><br><sub>Melbourne's centre, ten years after 40,000 jobs come to Fishermans Bend and a road is widened. The place holds 211,708 households against 208,905 as things stand (+1.34%). Every cell gains, by up to 2.2%, since the jobs raise everyone's access, and the drape is rose throughout. The cell gaining most has 110 more households, its rent back to 100.19 as dwellings were built. Ten years run in 13.8 s on 8,724 chains of road between 5,582 junctions.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/luti-02-the-third-year.jpg"><img src="../assets/gallery/luti-02-the-third-year.jpg" alt="The same view in the third year, the card showing 0.43% more households and a rent of 102.06 in the cell gaining most."></a><br><sub>The third year of the same run. Households follow access with a year's lag and dwellings follow rents with another, so by year 3 the place holds 0.43% more households. The cell gaining most then pays 102.06 against 100, a rent that building brings down to 100.19 by year 10.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/luti-03-brooklyn.jpg"><img src="../assets/gallery/luti-03-brooklyn.jpg" alt="Brooklyn and Lower Manhattan in three dimensions, roads in gold by their load, and the card for 40,000 jobs added at Red Hook."></a><br><sub>Brooklyn, ten years after 40,000 jobs come to Red Hook: 725,743 households against 721,995 (+0.52%), and a mean journey to work of 18.0 minutes against 16.8, as the roads about it fill. The same layer, with no preparation for the place. Its 725,000 households on a congested network took twelve minutes for ten years.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/luti-04-decay.jpg"><img src="../assets/gallery/luti-04-decay.jpg" alt="Two panels: β per km falling from 0.147 in 2008 to 0.127 in 2023, and the mean straight journey near 9.4 km with jobs as bars."></a><br><sub>New York's journeys to work, 2002–2023, between 2,327 census tracts (LODES 8). The decay of the doubly constrained model, fitted each year as the Poisson estimate, has weakened from 0.146 per km to 0.127. It places 0.56–0.60 of the flows where they are, against 0.50–0.54 for a model that ignores distance.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/luti-05-forecast.jpg"><img src="../assets/gallery/luti-05-forecast.jpg" alt="Bars for four forecasts in three intervals: gravity, the carried table, the later year's own β and the table unchanged."></a><br><sub>Forecasting a later year's flows from an earlier one's. 2010's β at 2019's margins places 0.598 of the flows where they are, as well as 2019's own β (0.597), better than 2010's table carried forward (0.595) or unchanged (0.515). Across the four years of the pandemic the carried table does better (0.602 against 0.583).</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/luti-06-access.jpg"><img src="../assets/gallery/luti-06-access.jpg" alt="Two maps of New York's tracts: the change of access to jobs, high in eastern Queens and the Bronx, and the change of resident workers, high in Harlem and central Brooklyn."></a><br><sub>Where access to jobs rose from 2010 to 2019, and where resident workers came. Within a borough, a kilometre more access went with 17.1% fewer resident workers (± 3.5, the spatial error model): the opposite of what the model's building would give.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/luti-07-model.jpg"><img src="../assets/gallery/luti-07-model.jpg" alt="A scatter of the model's change of resident workers against the record's, the model's narrow band against the record's wide spread."></a><br><sub>The composed model revealed in 2010 and run to 2019 with the record's jobs, its speed of building set so that the total is right (+23.9%). Where the growth went correlates −0.04 with the record across 2,215 tracts, and uniform growth does better. In New York's decade, building did not follow access.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 31. A Record as a Foam

The plug-in *A record as a foam* of Market Studio ([ADR 0099](../development/decisions/0099-the-market-foam.md)), on the markets domain's implementation of the user's generative–relational formalism. The record is synthetic, made by rules whose truth is known, as every check of the formalism is.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/market-foam-01-the-record-as-a-complex.jpg"><img src="../assets/gallery/market-foam-01-the-record-as-a-complex.jpg" alt="Twenty-four vertical lines, one a subject, crossed by fifty horizontal joints in coral, each between two subjects; beside each line three pale bands in lilac, gold and green whose widths change where a joint meets them."></a><br><sub>A record as a complex: the first fifty events of a market made by rules. Each subject is a line, each event a joint between the two it touches, each holding a band cut where an event changes it. Time rises.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/market-foam-02-who-has-the-better.jpg"><img src="../assets/gallery/market-foam-02-who-has-the-better.jpg" alt="Twenty-four bars, about half rising above a line and half falling below, the tallest near 21 and the lowest near minus 20; at the right a note of the exchanges and the valuation."></a><br><sub>Who has the better of whom: each subject's advantage against the valuation that fits the record's 2,195 exchanges best. They add up to nothing, and follow the bargaining strength the rules gave each subject (correlation 0.99).</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/market-foam-03-moneys-round.jpg"><img src="../assets/gallery/market-foam-03-moneys-round.jpg" alt="A line of ten points wavering about 2.5; at the right a note giving the velocity over the whole record."></a><br><sub>Money's round: the velocity period by period, about the 2.5 the rules gave. All the money stands in every period; what passes is counted on the exchanges.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/market-foam-04-dividing-what-is-short.jpg"><img src="../assets/gallery/market-foam-04-dividing-what-is-short.jpg" alt="A table of three creditors with claims of 100, 200 and 300 and nine columns of awards, among them 50, 75 and 75."></a><br><sub>Dividing what is short: an estate of 200 against claims of 100, 200 and 300 by every rule. The order of payment alone moves the second creditor between nothing and 200; drawn by lot, paid together and by the Talmud's rule the awards differ.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/market-foam-05-on-the-board.jpg"><img src="../assets/gallery/market-foam-05-on-the-board.jpg" alt="A board with a rose note at the left, two small tables in the middle and beside each a chart of bars."></a><br><sub>On the project's board: two procedures that award alike differ by 1.76 nats, and a record of awards hides all of it. The finding lies there as a note, with its tables and the cards that draw them.</sub></td>
</tr>
</table>

## 32. Experiments in Category Theory

The [Category Studio](../applications/category-studio/README.md) ([ADR 0100](../development/decisions/0100-kategoria-and-the-category-studio.md)): a script of declarations and claims at the left, and at the right what each statement is answered with. Its mathematics is the foundation kategoria's, which answers every claim with its evidence: what makes it hold, the place where it fails, or why it is not decided. Its drawings are the visualization layer's. Nothing here is data: every picture is of a mathematical structure the script states.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-01-a-commutative-square.jpg"><img src="../assets/gallery/category-studio-01-a-commutative-square.jpg" alt="At the left a script of twenty-six lines with a tick or a cross beside each statement; at the right a square of four objects A, B, C, D joined by arrows f, g, h, k, and beneath it a second card with the path g after f rewritten to k after h in one step."></a><br><sub>A category by generators and one equation. The script is at the left, each statement marked; each answer stands at the right in order, with its verdict, its reason and its drawing. The square is built whole from its presentation (9 arrows), and its equation comes with a derivation of one step.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-02-a-group-and-its-table.jpg"><img src="../assets/gallery/category-studio-02-a-group-and-its-table.jpg" alt="One object o with two looping arrows s and t; under it three equations and a six by six table of composition; below, a chain of five paths, each with a part shaded and the equation that replaces it at the right."></a><br><sub>S₃ by two generators and three equations: one object, two petals, and on request its table of composition. Beneath, (st)³ = 1 proved in four steps, each naming the equation used and marking the part it replaces; a checker that knows only the three equations replays them.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-03-an-answer-and-its-line.jpg"><img src="../assets/gallery/category-studio-03-an-answer-and-its-line.jpg" alt="The same script with line 12 shaded in the margin; at the right the derivation's card outlined, then a card with a cross saying the normal forms of two paths differ, then a table of three rewriting rules."></a><br><sub>An answer chosen marks its statement in the script. Below it, a claim that fails: s ∘ t ≠ t ∘ s, answered with two different normal forms, which the three rules, verified to be confluent, tell apart.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-04-limits-in-a-lattice.jpg"><img src="../assets/gallery/category-studio-04-limits-in-a-lattice.jpg" alt="Six numbers, 1, 2, 3, 4, 6 and 12, joined by arrows where one divides the next; in a second drawing 2 is circled in violet with violet arrows to 4 and 6, which are ringed in rose; in a third, 12 is circled with arrows into it from 4 and 6."></a><br><sub>The divisors of 12 as a category. A product is a greatest common divisor and a coproduct a least common multiple: the limit found is marked with its legs, the diagram it stands on in rose, and the answer says how many cones were tried against it.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-05-an-adjoint-found-and-one-refused.jpg"><img src="../assets/gallery/category-studio-05-an-adjoint-found-and-one-refused.jpg" alt="Two chains of dots and arrows side by side, of two and of four objects, with small coloured discs under the objects that correspond; beneath, a card with a cross saying that 3 has no universal arrow; then a card with a tick and both triangle identities."></a><br><sub>Adjoints from universal arrows. The inclusion of {0, 2} in the ordinal 4 has a right adjoint, drawn with each object's hue beneath its image and its unit and counit listed; it has no left adjoint, and the object that has no universal arrow, 3, is named.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-06-data-on-a-schema.jpg"><img src="../assets/gallery/category-studio-06-data-on-a-schema.jpg" alt="Two slips of paper headed Employee and Department, the first holding four names and the second two, joined by rose lines from each employee to a department and olive lines from each department back to an employee; beneath, two classes of elements and two sections in small tables."></a><br><sub>A category as a schema and a set-valued functor as its data: each object a slip of its elements, each generator a hue, a line from every element to where it is sent. Beneath, its colimit (two classes) and its limit (two sections).</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-07-kan-extensions.jpg"><img src="../assets/gallery/category-studio-07-kan-extensions.jpg" alt="Two pairs of slips. In the upper the Employee slip holds six entries, four names and two written as a department with its manager; in the lower it holds eight triples and the Department slip four pairs. At the foot a card with a cross: data that break the schema's equation."></a><br><sub>Data moved along a functor. Forgetting the managers and adding them back freely (the left Kan extension) gives each department a new manager; adding them in every way (the right) gives eight employees. Each is computed pointwise and found universal against the functors tried. Data that break the schema's equation are refused, at the composite named.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-08-truth-values-by-night.jpg"><img src="../assets/gallery/category-studio-08-truth-values-by-night.jpg" alt="By night, on aubergine: three slips headed 0, 1 and 2 holding four, three and two truth values, joined by lines; above them a smaller figure of three slips with one element each."></a><br><sub>By night. The classifier of subobjects over the ordinal 3: four truth values at 0, three at 1, two at 2, each a set of arrows closed under composition, carried along the arrows. Above it the functor Hom(0, −), and the Yoneda lemma decided by listing.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-09-string-diagrams.jpg"><img src="../assets/gallery/category-studio-09-string-diagrams.jpg" alt="A theory's card: two small boxes m and e with their wires; then three laws, each two diagrams of wires and boxes with an equals sign between: two boxes m joined one way and the other, a box e feeding a box m beside a bare wire."></a><br><sub>A theory of monoids: its generators as boxes with wires in and out, and its three laws as pairs of string diagrams. A box with no wire in stands beside the wire its output meets.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-10-what-the-axioms-give-alone.jpg"><img src="../assets/gallery/category-studio-10-what-the-axioms-give-alone.jpg" alt="A theory with four boxes f, g, h and k; then four cards with ticks, each two like diagrams with an equals sign between: two rows of two boxes, a box above a box with their wires crossing after, two straight wires, three wires crossing; and a card with a cross for f beside g against g beside f."></a><br><sub>What holds in every symmetric monoidal category, decided by comparing diagrams: the interchange law, the naturality and involution of the symmetry, the Yang–Baxter equation. Each side is drawn from its diagram and not from the way it was written, so two sides that are equal are drawn alike. That f ⊗ g = g ⊗ f fails: the two diagrams differ.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-11-laws-in-a-model.jpg"><img src="../assets/gallery/category-studio-11-laws-in-a-model.jpg" alt="A card with a cross for a model named Sets; within it six laws, five with ticks and one, Frobenius, with a cross, an unequal sign between its two diagrams and a line naming an output and an input where the sides differ."></a><br><sub>The laws of a theory decided in a model. Among finite sets, "and" with copying satisfies the laws of a bialgebra and fails the Frobenius law, at an entry that is named; among relations, copying with its converse satisfies it.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-12-what-is-refused.jpg"><img src="../assets/gallery/category-studio-12-what-is-refused.jpg" alt="A script whose margin holds ticks, crosses, question marks and exclamation marks; at the right cards edged in rose, brick and ochre: two groups found not isomorphic, a group with no terminal object, a statement that ends too soon with its line and column, and a category said not to be finite."></a><br><sub>What is refused, and why. Two groups of four elements are not isomorphic, every bijection having been tried; a group has no terminal object; a statement that ends too soon is answered with its line, its column and what could come there; and, in ochre, what is not decided is said to be so: the natural numbers under addition are not built whole, though equalities of paths in them are still decided.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/category-studio-13-what-one-may-write.jpg"><img src="../assets/gallery/category-studio-13-what-one-may-write.jpg" alt="A sheet over the page headed What one may write, with short paragraphs and boxes of example statements under the headings Categories, Functors and natural transformations, Set-valued functors."></a><br><sub>The guide: the language of scripts, statement by statement. Its grammar is written in BNF and read by morphe's reader, so that a statement that is not understood is answered with how far it is right and what could come next.</sub></td>
</tr>
</table>

## 33. The Urban Studio and the Living City

The [Urban Studio](../applications/urban-studio/README.md) ([ADR 0102](../development/decisions/0102-the-urban-studio.md)): a work of project-based, programmable analysis of cities and the life in them, its subjects brought by plug-ins. Its first plug-in, *Ecology and life*, stands on the ecology domain, founded with code for it ([ADR 0101](../development/decisions/0101-ecology-founded-the-urban-forest.md)). These pictures are of its example, Melbourne's urban forest, its plan run from the page on the City's record of 82,064 trees and its measured canopy. What is counted, estimated and presumed is said apart in every answer.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-01-the-forest.jpg"><img src="../assets/gallery/urban-studio-01-the-forest.jpg" alt="A map of Melbourne drawn in small dots of soft colours, one for each tree, coloured by genus, with a legend of genera; at the left the project's slices, data, quantities, tools and results; at the right the project's panel with its plug-in and the methods used."></a><br><sub>Melbourne's urban forest as a project: 82,064 trees coloured by genus, the census's blocks beneath. At the right, the plug-in *Ecology and life* says what it brings, and the register lists the methods the project used, with their parameters.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-02-what-it-is-made-of.jpg"><img src="../assets/gallery/urban-studio-02-what-it-is-made-of.jpg" alt="The same map with the right-hand panel showing a result: its parameters in italics, then two shaded paragraphs of findings, and a list of its tables."></a><br><sub>What the forest is made of. Every rank fails Santamour's limits: *Eucalyptus camaldulensis* 10.3% of the trees named at the species, *Eucalyptus* 21.6%, Myrtaceae 36.0%. The carbon held follows, said to be presumed: by which scheme, matched at which rank, how many beyond its source, how many unmeasured, how many set aside as errors of the record.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-03-what-a-fuller-count-would-find.jpg"><img src="../assets/gallery/urban-studio-03-what-a-fuller-count-would-find.jpg" alt="A chart of three curves against trees counted: one rising steeply then levelling near seven hundred, labelled 0; two flat lines near one hundred and forty, labelled 1 and 2."></a><br><sub>What counting more would find: species richness (order 0) still rising at twice the count, towards about 707, while the effective numbers of orders 1 and 2 (about 100 and 39) stand still. Diversity of the common is known; of the rare it is not.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-04-how-far-apart.jpg"><img src="../assets/gallery/urban-studio-04-how-far-apart.jpg" alt="A scatter of points, one per precinct, the number of species across and taxonomic distinctness up."></a><br><sub>How far apart its kinds are: each precinct's average taxonomic distinctness against the number of its species. Five precincts lie below the funnel of random draws from the whole forest: their trees are more closely related than chance.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-05-the-future.jpg"><img src="../assets/gallery/urban-studio-05-the-future.jpg" alt="A line rising from about twenty thousand to sixty-five thousand over twenty years, then turning down to fifty-six thousand at thirty years."></a><br><sub>The forest's future with 3,000 trees planted a year: carbon rises while growth and planting outrun removals, and turns at year 20, when the arborists' class of 11 to 20 years is spent and the next begins. The moments are exact for the declared presumptions.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-06-by-size.jpg"><img src="../assets/gallery/urban-studio-06-by-size.jpg" alt="A bar chart of six classes of diameter, the first bar tallest."></a><br><sub>The forest by size as a stage model. With no recruitment λ is only the survival of the longest-lived class; what a planting sustains is what matters, and it answers most to the survival of the youngest trees.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-07-the-canopy-homes-stand-under.jpg"><img src="../assets/gallery/urban-studio-07-the-canopy-homes-stand-under.jpg" alt="Dots in shades of teal, one per census block, sized by its dwellings and coloured by its canopy cover."></a><br><sub>The canopy homes stand under: the census's blocks by their measured canopy of 2021, sized by dwellings. Homes stand under 15.8% canopy where the mean block has 20.1%; three quarters of homes lie in blocks under 20%.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-08-how-the-canopy-holds-together.jpg"><img src="../assets/gallery/urban-studio-08-how-the-canopy-holds-together.jpg" alt="A haze of pale violet across the city's east with dense dark violet clusters where the canopy is thick and threads of violet between them."></a><br><sub>How the canopy holds together: the current of circuit theory between the eight densest patches, summed over every pair, on 120,000 cells of 25 m. Where it is dark, movement is funnelled. The resistance surface and the dispersal are presumptions standing for no species in particular.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-09-on-the-board.jpg"><img src="../assets/gallery/urban-studio-09-on-the-board.jpg" alt="A dotted board with a pink note of findings, a small table and a bar chart beside it, and at its left a toolbar of note kinds and cards."></a><br><sub>Findings sent to the project's board, the whiteboard of the infrastructure: the note, the table and the chart that draws it, to be written about beside the analysis.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-10-carbon-by-night.jpg"><img src="../assets/gallery/urban-studio-10-carbon-by-night.jpg" alt="By night, on dark aubergine: the trees as teal circles sized and shaded by the carbon each holds, the parks' large trees the palest."></a><br><sub>By night: the carbon each tree holds, sized and shaded by it. The large trees of the parks and the elm avenues hold most of it.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-11-in-the-workbench.jpg"><img src="../assets/gallery/urban-studio-11-in-the-workbench.jpg" alt="The Urban Science Workbench in pink and purple: Melbourne's centre in three dimensions with pale glowing points over its east where the current runs, and a legend naming it."></a><br><sub>In the Workbench. The current computed in the Studio, written as a record in space and time and opened by the Workbench with `?record=`, stands over Melbourne's centre in three dimensions. The two works share no code: a document passes between them.</sub></td>
</tr>
</table>

## 34. Dynamical Systems Declared, Run and Recovered

The [Dynamics Lab](../applications/dynamics-lab/README.md) ([ADR 0103](../development/decisions/0103-kinesis-and-the-dynamics-lab.md)): a script that declares dynamical systems at the left, the system selected and its tools at the right, and in the middle each tool that was run, kept as a study with what it was asked and what it rests on. One notation declares a flow, a map, a system with events, a stochastic differential, a system given by its action, an open quantum system, a grammar and a system made of systems. Its mathematics is the foundation kinesis's, with morphe's braid groups and physis's open quantum systems beneath it; its drawings are the visualization layer's. Nothing here is data: every picture is of a system the script declares, or of a record made from one. The last seven are the case studies of [turbulence and of systems of different kinds evolving together](../research/experiments/2026-11-13-turbulence-and-co-evolution/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-01-a-flow-that-is-chaotic.jpg"><img src="../assets/gallery/dynamics-lab-01-a-flow-that-is-chaotic.jpg" alt="At the left a script of fifteen lines declaring Lorenz's system; in the middle its attractor drawn in the round as two lobes in a box, its three components against time, and below them three running estimates settling to level lines with a table of three exponents, each with an error; at the right the three equations set as mathematics and a row of tools."></a><br><sub>A flow that is chaotic. The script is at the left with what it declares beneath it; the system selected and its tools are at the right; each tool that was run stands in the middle as a study. Lorenz's attractor in the round, and its three exponents after a time of 500, each with the error of that finite time: 0.882 ± 0.013 where the limit is 0.9056.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-02-equilibria-and-a-diagram.jpg"><img src="../assets/gallery/dynamics-lab-02-equilibria-and-a-diagram.jpg" alt="The end of the exponents' table with their sum, minus 13.6667; a table of three equilibria of Lorenz's system, each named a saddle with its three eigenvalues, and a line saying that one no seed reached is not listed; beneath it a diagram of points rising to the right: the maxima of z on the attractor as the parameter rho runs from 20 to 220, in bands that widen and at places narrow to a few lines."></a><br><sub>The same system's equilibria, found by Newton's method from seeds in a box and named by the eigenvalues of the exact Jacobian (all three are saddles at ρ = 28), and its attractor as ρ moves: the maxima of z, with windows of periodic motion among the chaotic bands. Above, the exponents' sum, −13.6667, which is the divergence of the field exactly. The answer says that an equilibrium no seed reached is not listed.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-03-a-map-on-its-way-to-chaos.jpg"><img src="../assets/gallery/dynamics-lab-03-a-map-on-its-way-to-chaos.jpg" alt="A diagram of the logistic map: one line that splits in two, then four, then into a dark band of points with pale windows, as r runs from 2.8 to 4; beneath it a level line at 0.693 with a table of one exponent and its error."></a><br><sub>A map. Time is in the naturals, and the prime is the next value. The logistic map doubles its period on the way to chaos; at r = 4 its exponent is ln 2, found as 0.69313 ± 0.00008.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-04-the-lift-to-an-operator.jpg"><img src="../assets/gallery/dynamics-lab-04-the-lift-to-an-operator.jpg" alt="At the left a curve that rises steeply at both ends of the interval from 0 to 1, the invariant density of the logistic map; at the right some sixty points inside a dashed unit circle with one point on it at 1; beneath them the folded curve of Hénon's attractor drawn in points."></a><br><sub>The lift to an operator, computed. Ulam's matrix of the logistic map at r = 4 on 200 cells: its stationary vector is the invariant density 1/(π√(x(1 − x))), and its eigenvalues lie in the unit disc with one at 1. The sheet says what the matrix adds of its own. Below, Hénon's attractor from 6,000 iterates.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-05-events.jpg"><img src="../assets/gallery/dynamics-lab-05-events.jpg" alt="Two charts against time: a neuron's potential rising to a threshold and falling back eight times, each fall marked by a dashed line, with its recovery variable stepping up; and a ball's height in arches that shrink, its speed a sawtooth beneath; at the right the ball's one equation, h double-dot equals minus g."></a><br><sub>Events. A flow between events; at an event the state jumps. Izhikevich's neuron is reset when its potential reaches 30, and a ball loses a fifth of its speed at each impact: `when h <= 0 : h' -> -e * h'`. An event is a crossing, found by bisection, and each is marked on the run.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-06-a-law-given-by-its-action.jpg"><img src="../assets/gallery/dynamics-lab-06-a-law-given-by-its-action.jpg" alt="A card of text: the pendulum's declaration written out with one equation, q double-prime equals minus g sine q over l, the energy it conserves, and a line with a tick saying it was derived from the terms exactly; beneath it a closed oval in the plane of angle and speed beside the two against time; then the double pendulum's two equations as text; at the right its Lagrangian, its two accelerations as fractions and the quantity declared conserved, set as mathematics."></a><br><sub>A law that is not written as an equation. The pendulum is declared by its action; the equation of its stationary paths is derived from it as terms, `q'' = -g * sin(q) / l`, with the energy it keeps, and the derived system is a declaration again, which runs. At the right the double pendulum: its Lagrangian as written, the accelerations derived from it, and its energy; its four exponents sum to zero.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-07-landscapes.jpg"><img src="../assets/gallery/dynamics-lab-07-landscapes.jpg" alt="Two curves with two wells each: the first, for a particle with noise, drawn exactly as a line and again as dots from long paths, which lie on it in the left well and a little above it in the right, with the wells at minus one and one and the barrier at zero marked by dashed lines; the second the potential of the same well without noise."></a><br><sub>Landscapes, each said to be what it is. For a particle in two wells with noise, the stationary landscape, minus the logarithm of the stationary density: exact in one dimension, and on it the same from 400,000 samples of long paths, which visited one well more than the other. Below, the potential of the flow without noise, minus the integral of its field.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-08-basins-and-slowing-down.jpg"><img src="../assets/gallery/dynamics-lab-08-basins-and-slowing-down.jpg" alt="A square coloured in two halves along a diagonal, rose above and green below, with a thin line of other cells on the diagonal itself and four numbered points; a table naming two ends as stable nodes with nearly half the grid each and two as still moving; beneath, a noisy series that drifts upward and a curve of its variance rising at the end."></a><br><sub>Basins, and signs of slowing down. Each state of a grid is run and coloured by where it ends. The two wells take nearly half the grid each and are named stable nodes; the cells on the boundary between them creep toward the saddle and are said to be still moving, not counted as attractors. Below, a system carried toward a fold: its variance and autocorrelation rise, each beyond what red noise gives.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-09-grammars-as-dynamical-systems.jpg"><img src="../assets/gallery/dynamics-lab-09-grammars-as-dynamical-systems.jpg" alt="A tree of words growing downward from S: a S b and a b, then a a S b b and a a b b, and so on to five words of a's followed by b's, with a table giving each word's letters, its one history and its probability; beneath it a wider graph for sums, in which x plus x plus x is marked as reached twice."></a><br><sub>A grammar as a dynamical system: the state is a word, a change is a rule applied at a place, a history is a derivation. The words of aⁿbⁿ with the probability of each, and the note that forms longer than ten letters were not followed, so this is not the whole language. Below, an ambiguous grammar: `x plus x plus x` has two histories, which the word does not tell apart.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-10-read-and-not-yet-run.jpg"><img src="../assets/gallery/dynamics-lab-10-read-and-not-yet-run.jpg" alt="A script declaring a field phi of three group elements with an invariance and an action of a quadratic and a quartic term, a second system derived from it by the word expand, and a field on a lattice; the middle of the page is empty; at the right the action set as mathematics with the note: declared and read, and not computed yet."></a><br><sub>What is read and not yet run. A group field theory, Boulatov's, declared with no background and no time, its expansion into rules, and for contrast a field on a lattice. The language reads all three and names their forms; the library does not run them, and says so on the card: nothing is answered with a made-up value.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-11-a-random-model.jpg"><img src="../assets/gallery/dynamics-lab-11-a-random-model.jpg" alt="Two noisy curves that start apart at 2 and minus 1.5, wander more and more widely over a time of one and end having changed sides; beneath them the same path in the plane, a tangle that leaves its start and spreads about the origin; at the right the two stochastic differentials set as mathematics."></a><br><sub>A random model: the forward process of a diffusion model. Noise is a declared source, here a Wiener process of two components, and the calculus is stated. The path is stepped by Euler–Maruyama from draws that depend on the seed and the path alone; as the noise grows the path forgets where it began, and ends as a draw of a law near the unit normal. Its reversal, which generates, is declared in the script and not carried out.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-12-open-quantum-systems.jpg"><img src="../assets/gallery/dynamics-lab-12-open-quantum-systems.jpg" alt="A curve of the excited population of a driven atom: it rises to 0.7, rings down and settles at 0.47; beneath it four points in the complex plane, one on the axis at zero, with a table giving the stationary population 0.473684 and a line with a tick saying the stationary state is the only one."></a><br><sub>An open quantum system: a Hamiltonian and a jump. A driven atom that decays rings and settles at Ω²/(γ² + 2Ω²) = 9/19, by the exact propagator of its generator. Below, the generator's spectrum: one eigenvalue at zero, so the stationary state is the only one; its purity and its gap are given.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-13-braids-of-trajectories.jpg"><img src="../assets/gallery/dynamics-lab-13-braids-of-trajectories.jpg" alt="Three coloured strands, rose, blue and olive, crossing six times in a diagram with the letters minus 2 and 1 alternating beneath; beside it the same three paths rising through time in a box, winding about one another; a table giving the word, its entropy 2.88727 and a polynomial, and a line with a tick: certified, with the least margin 1.702."></a><br><sub>The braid of trajectories. Three stirrers follow one another along a figure of eight; their paths, rising through time, are the strands. The word is read from the run, (σ₂⁻¹σ₁)³, and its entropy is 3 log((3 + √5)/2) = 2.887, which Burau's bound meets. Under the bound on speed stated, the record certifies it: every motion the assumptions admit has this braid.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-14-what-a-record-certifies.jpg"><img src="../assets/gallery/dynamics-lab-14-what-a-record-certifies.jpg" alt="Two studies of one point turning once about another. In the first the turning path is a smooth spiral of sixteen pieces and two lines carry ticks: certified with the margin 0.4292, and the windings the record admits are 1 alone. The second begins below with the same braid drawn from four straight pieces."></a><br><sub>What a record certifies. One point turns once round another. Sampled sixteen times, under a speed of 4π, the record admits one winding only, and the braid is certified with its margin. Sampled four times (below, out of view) the same reading is not certified, and fifty-seven windings are admitted: the answer is the set, with the assumptions it was drawn under.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-15-systems-of-systems.jpg"><img src="../assets/gallery/dynamics-lab-15-systems-of-systems.jpg" alt="Two curves against time, one of a driving system and one of a follower, that begin apart and after a time of two lie on each other; beneath them five running estimates of exponents, one positive, one near zero and three negative."></a><br><sub>Systems of systems. A response is driven by Lorenz's x (Pecora and Carroll): two flows joined are merged into one declaration, exactly, and the follower comes to its drive. The merged system's five exponents hold the drive's three and the response's two, which are negative: that is why it follows. Parts of different forms are co-simulated instead, and say so.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-16-from-a-record-to-a-model.jpg"><img src="../assets/gallery/dynamics-lab-16-from-a-record-to-a-model.jpg" alt="Three studies on a record of a run: a card of text with three equations whose coefficients are near minus 10, 10, 28, minus 1, minus 8/3 and 1, said to be seven terms by thresholded least squares; a table of three unknowns found as 2.666677, 28.00028 and 9.999116; and a ranking of three models with the template first."></a><br><sub>From a record to a model. A record of a system whose law is known is asked for its law back. With no law proposed, seven terms are found, and they are Lorenz's. With a template whose three numbers are unknown, the numbers are found. Among three candidates, each fitted to the first part and run on the rest, the right form is first. What is found is a declaration, which can be added to the script.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-17-matched-against-the-catalogue.jpg"><img src="../assets/gallery/dynamics-lab-17-matched-against-the-catalogue.jpg" alt="A table ranking six models, lorenz first with an error of one step of 0.0000372 and staying near the record for 3000 of 3000 samples, then hindmarsh_rose, chen, sir, thomas and rossler with errors near one; beneath it a line saying 36 declarations were tried; and three small charts of a forecast lying on a record and then leaving it."></a><br><sub>Matched against the catalogue, with nothing proposed. The catalogue's six plain flows of three components are each tried in all six orders of the record's components, and the best order of each is kept: Lorenz's is first, with its numbers. Below, a forecaster with no law in it follows the part of the record kept aside for a while, and the sheet says for how long.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-18-by-night.jpg"><img src="../assets/gallery/dynamics-lab-18-by-night.jpg" alt="The same page by night, on indigo: three strands in rose, sky blue and olive crossing seven times, and beside them three paths spiralling about one another through time; the table beneath gives an entropy of zero and a line in green saying the braid is certified."></a><br><sub>By night. Three point vortices carried by one another: their braid has seven letters and no entropy (its loops grow as a power, not exponentially), and the record certifies it. The three inks are apart in every colour vision and legible on paper and on the night's ground.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-19-a-cascade-seen-shell-by-shell.jpg"><img src="../assets/gallery/dynamics-lab-19-a-cascade-seen-shell-by-shell.jpg" alt="A script of long equations, two for each of fourteen shells; three curves against time: one large and slow, one smaller and quicker, one small and bristling with sudden spikes; beneath them points falling along a straight line."></a><br><sub>Turbulence, as a cascade. A shell model of a turbulent fluid (Sabra): fourteen shells of wavenumbers 1 to 8192, each one complex amplitude coupled to its neighbours as the nonlinear term of a fluid's equations couples scales. The first shell moves slowly and widely; the fifth faster; the ninth is quiet and then bursts. It is a model of the cascade, not a discretisation of a fluid.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-20-the-spectrum-of-turbulence.jpg"><img src="../assets/gallery/dynamics-lab-20-the-spectrum-of-turbulence.jpg" alt="Nine points on a falling straight line in logarithms, with the line fitted through them and the sentence: the power law has the exponent minus 0.7797 plus or minus 0.019; beneath it a table of twenty observations with their means, errors and second moments, the last column rising from 1.4 to 81 down the shells, and four rows near 4.9: input, dissipation, flux3 and flux6."></a><br><sub>What is measured, and what is exact. The energy of the shells falls as the wavenumber to the power −0.78 ± 0.02 over eight octaves, steeper than Kolmogorov's 2/3. The last column is the flatness of each shell: about 2, the Gaussian value, at the large scales and rising down the cascade, which is intermittency. And the exact balance: the power put in, the power dissipated and the flux of energy through two shells of the cascade are the same, 4.95, 4.91, 4.93 and 4.91.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-21-joined-by-an-action.jpg"><img src="../assets/gallery/dynamics-lab-21-joined-by-an-action.jpg" alt="A card of text with two equations, each pendulum pulled by the other with opposite signs, and a line declaring a conserved quantity; a chart of two swings whose sizes wax and wane in turn, one large while the other is small; a table of three means: 0.404, 0.395 and 0.023; at the right the Lagrangian of the whole."></a><br><sub>A coupling that is a force, written as a term of the action. Two pendulums, each given by its action, are joined by −k/2 (a.q − b.q)²: the whole is one system, each pulled by the other, with its energy kept. The swing passes from the one that was moved to the other and back, and on average each holds half of the energy, with a little in the spring. A wire one way, below in the example, keeps nothing.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-22-a-sea-with-life-in-it.jpg"><img src="../assets/gallery/dynamics-lab-22-a-sea-with-life-in-it.jpg" alt="Three curves that settle after a short start: nutrient near 2.5 and ragged, fish near 0.9, plankton near 0.4; beneath them a diagram in which a single rising line of points runs to a warming of about 7 and then opens abruptly into a wide band of scattered points; at the right six equations of a fluid, a nutrient, plankton and fish."></a><br><sub>A fluid, its chemistry and a species, evolving together. Convection stirs nutrient up; plankton takes it and warms the water it lives in; fish graze the plankton. Each has a law of its own and they are joined at their inputs into one flow of six components. Below, as the plankton warms the water more, the fluid passes from steady overturning to chaos. A conceptual model, with numbers chosen to show the mechanism.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-23-with-fish-and-without.jpg"><img src="../assets/gallery/dynamics-lab-23-with-fish-and-without.jpg" alt="Two tables of means. With fish: plankton 0.41666, heating 25.333, overturning 55.9. Without: plankton 1.8321, heating 36.657, overturning 85.5. Beneath them two curves of a run in which the fish live by generations."></a><br><sub>With fish, and without. With fish the plankton stands at exactly the level at which the fish neither grow nor decline, 0.1/0.24: it is set from above. Without them there is 4.4 times the plankton, the heating it adds rises from 25.3 to 36.7, and the fluid overturns half as strongly again. In this model the fish calm the convection: an effect that runs from a species through chemistry to a fluid. Below, the same sea with the fish as a map of generations, advanced side by side with the flows.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-24-who-listens-who-leads.jpg"><img src="../assets/gallery/dynamics-lab-24-who-listens-who-leads.jpg" alt="Three tables of means for two callers. In the first both paces are 1.25 with no error; in the second both are 1.15; in the third they differ, 1.0383 and 1.2617, with errors."></a><br><sub>Behaviours coupled unequally. Two animals call at paces of 1 and 1.3, and each is pulled by what it hears. Locked, they call at one pace, a mean of their own weighted by how much the other listens: 1.25 when the first listens five times as much as the second, so the one that listens less leads; 1.15, the plain mean, when they listen equally, which is the one case where the pull is that of a potential. Listening too little, they do not lock.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-25-a-third-that-answers.jpg"><img src="../assets/gallery/dynamics-lab-25-a-third-that-answers.jpg" alt="A curve of slow tall pulses, each a sharp rise and a long ragged fall, seven in a time of 300; two tables of means: in the first both paces are 1.2758 and the answering 0.516; in the second the paces differ and the answering is 0.433 with a larger second moment."></a><br><sub>A third animal, of another kind of dynamics: excitable, at rest until stirred. It hears how loud the two callers are together and answers; its answer hurries them both. In step, the pace they keep is exactly theirs and its, 1.25 + 0.05 × 0.516 = 1.2758. When the callers drift it answers less, and in bursts.</sub></td>
</tr>
</table>

### 34.1 Critical Transitions

The Lab's tool *Critical transitions* ([ADR 0135](../development/decisions/0135-detectors-of-critical-transitions.md)) reads a run as a record and asks every detector its record admits (kinesis's `transitions`). Each indicator says what it estimates and what it is blind to. Its change from the first window to the last is tested against the stationary process fitted to the record, with the test's detection rate against a declared slowing, its false-alarm rate and its ROC area at the run's length. Each verdict is a glyph and a word: signal, no signal, or undecidable with its reasons. The example *Critical transitions: what slowing down can see, and what it cannot* has six systems: one that slows, three that must not be called slowing, an oscillator and a ring.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-26-a-fold-approached-slowly.jpg"><img src="../assets/gallery/dynamics-lab-26-a-fold-approached-slowly.jpg" alt="A study card headed by a filled disc and the word signal. Four small charts, each with a dashed line from its first window to its last: variance and lag-1 autocorrelation rising, two restoring rates falling, each marked signal. Beneath them a unit circle with a trail of points running along the real axis to a filled mark at +1, and a landscape with one deep well. At the foot a table of six indicators, each with its verdict, a bar for how often its test detects a slowing, a tick for its false alarms, its ROC area and p."></a><br><sub>A fold approached slowly: x' = x − x³ + a(t), with a raised towards 0.385. Variance and autocorrelation rise; the restoring rate falls, estimated under white noise and under red. The dominant eigenvalue runs along the real axis to +1, a stationary loss of stability. Every test's detection rate is shown beside its verdict: the variance's test would have caught the declared slowing 98% of the time at this length.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-27-noise-that-reddens-is-not-slowing.jpg"><img src="../assets/gallery/dynamics-lab-27-noise-that-reddens-is-not-slowing.jpg" alt="A study card headed by a half-filled disc and the word undecidable. Variance and autocorrelation rise steadily, and the restoring rate under white noise falls in a straight line, yet every chart is marked undecidable; the restoring rate under red noise wanders, with a spike. The eigenvalue's trail sits near +1 and the table shows every indicator undecidable."></a><br><sub>Noise that reddens, with the restoring rate held at 0.5 throughout. Variance, autocorrelation and the white-noise rate all move as before a fold, the classical false alarm. The assessment finds the noise red in the last window, and the rate under red noise does not confirm the slowing. So every finding is undecidable, its reasons said: a reddening of the noise is not excluded.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-28-an-oscillator-points-to-the-circle.jpg"><img src="../assets/gallery/dynamics-lab-28-an-oscillator-points-to-the-circle.jpg" alt="A study card marked signal for two coordinates. Charts of the largest covariance eigenvalue and the leading propagator modulus rising. A unit circle with a trail of points that climbs from the inside towards the circle above the real axis, with its faint mirror below, the place named the circle: Hopf filled. A bar chart of where the leading mode shows, shared between the two coordinates."></a><br><sub>An oscillator losing its stability: the Hopf normal form, its damping falling from −1 to −0.05. Its covariance and its propagator's leading modulus grow, and the dominant eigenvalue climbs towards the unit circle off the real axis at the frequency 2: an oscillatory loss of stability. Lag-1 autocorrelation alone would not have said so.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/dynamics-lab-29-a-ring-slowing-together.jpg"><img src="../assets/gallery/dynamics-lab-29-a-ring-slowing-together.jpg" alt="The Lab by night. A study card marked signal for four units on a ring: the largest covariance eigenvalue, the relative variance growth, the mean absolute correlation and the first principal share all rising. A bar chart of four nearly equal bars, the leading mode shared by all four units, outlined bars beside them for what excites it."></a><br><sub>Four units on a ring, each restored at a rate falling from 1 to 0.05, coupled to their neighbours, by night. The slowing is shared, so it shows in the covariance: its largest eigenvalue and its growth against the first window, invariant under any change of units. The leading mode is spread evenly over the four, where they slow together.</sub></td>
</tr>
</table>

## 35. Time, Care and Relational Life

The Urban Studio's second plug-in, [*Time, care and provision*](../applications/urban-studio/plugins/provision/README.md), on the sociology domain, founded with code for it ([ADR 0104](../development/decisions/0104-sociology-founded-time-and-relations.md)), and the bridge of social provision ([ADR 0105](../development/decisions/0105-social-provision.md)), with demography's health expectancies and economics' labour flows. These pictures are of its example, *Time and care in Europe*, its plan run from the page on seven Eurostat datasets. A day is read as a whole of 1440 minutes, compared by its ratios; what is counted, estimated and presumed is said apart in every answer.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-provision-01-the-days.jpg"><img src="../assets/gallery/urban-studio-provision-01-the-days.jpg" alt="A scatter of thirty-six points in two colours, violet for women and rose for men, set apart along the horizontal axis: the rose points to the left, the violet to the right; at the right a panel of three shaded paragraphs of findings."></a><br><sub>How a day is divided. Each country's day of women (violet) and of men (rose) in 2010, a composition of 1440 minutes in eight parts, set out by the principal coordinates of Aitchison's distances. The first axis holds half the differences and follows household and family care; in all eighteen countries women's and men's days lie on opposite sides of it.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-provision-02-women-and-men-apart.jpg"><img src="../assets/gallery/urban-studio-provision-02-women-and-men-apart.jpg" alt="A bar chart of eighteen countries in descending order, the first, Türkiye, more than twice the last, Norway; the country names turned at an angle beneath."></a><br><sub>How far apart women's and men's days are, country by country: furthest in Türkiye (2.19), nearest in Norway (0.56). Household and family care is what separates them most in sixteen of the eighteen.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-provision-03-unpaid-work.jpg"><img src="../assets/gallery/urban-studio-provision-03-unpaid-work.jpg" alt="A bar chart of women's share of household and family care in eighteen countries, every bar above one half."></a><br><sub>Unpaid work and who carries it: in every country women carry most of the household's and family's care, from 58% in Norway to 84% in Türkiye. At a declared 12 euros an hour, a Turkish woman's unpaid work would cost about 20,000 euros a year to replace; the wage is said to be presumed.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-provision-04-years-in-health.jpg"><img src="../assets/gallery/urban-studio-provision-04-years-in-health.jpg" alt="Paired bars, violet for women and rose for men, of healthy years at birth for many countries, all between about 58 and 72 years."></a><br><sub>Years lived in health in 2023 by Sullivan's method, women and men side by side, from Eurostat's life tables and the limitation EU-SILC records. Held against Eurostat's own healthy life years at 65, the method agrees to a median of 0.10 years over 630 country-sex-years.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-provision-05-care-ahead.jpg"><img src="../assets/gallery/urban-studio-provision-05-care-ahead.jpg" alt="Stacked bars for twenty-four countries: large rose segments rising above zero, smaller violet segments above or below it, France and Germany the tallest."></a><br><sub>What makes the need for care change from 2024 to 2050: each country's change split exactly among the size of its population (violet), its ageing (rose) and its prevalence (held fixed here). Ageing is almost all of it: the EU27's people needing care rise from 28.0 to 34.3 million. The EU and the euro area are reported apart, never added to their members.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-provision-06-a-labour-market.jpg"><img src="../assets/gallery/urban-studio-provision-06-a-labour-market.jpg" alt="A jagged line falling from about 10% to under 7% over forty-five quarters, with spikes, and rising again at the end."></a><br><sub>France's labour market since 2015: the unemployment each quarter's flows between employment, unemployment and inactivity would hold if they lasted. In 2020's lockdown the steady rate rose from 7.1% to 9.5%, and the flow out of unemployment into work accounts for more than all of it.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-provision-07-on-the-board.jpg"><img src="../assets/gallery/urban-studio-provision-07-on-the-board.jpg" alt="A dotted board with a rose note of findings, a lilac note of assumptions, three small tables and three charts laid beside them."></a><br><sub>Findings sent to the project's board: the note and its assumptions, the tables and the charts that draw them, to be written about beside the analysis.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-provision-08-by-night.jpg"><img src="../assets/gallery/urban-studio-provision-08-by-night.jpg" alt="The same scatter of women's and men's days by night, on dark aubergine, the points violet and rose."></a><br><sub>By night: the days of women and men, the same figure on the night's ground.</sub></td>
</tr>
</table>

## 36. Materials, Emissions and a Water Network

The Urban Studio's plug-in [*Materials and flows*](../applications/urban-studio/plugins/materials/README.md), on two domains founded for it: industrial ecology, a society's material and energy stocks and flows ([ADR 0106](../development/decisions/0106-industrial-ecology-founded.md)), and civil engineering, its first module water distribution networks ([ADR 0107](../development/decisions/0107-civil-engineering-founded-water-networks.md)). These pictures are of its three examples, each plan run from the page: what the buildings of Melbourne's centre hold and what their renewal would move, what the EU's final demand emits along its supply chains, and EPANET's third example network. What is presumed (an intensity, a lifetime, a required pressure) is declared, and its bounds carried to the answer.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-01-what-the-buildings-hold.jpg"><img src="../assets/gallery/urban-studio-materials-01-what-the-buildings-hold.jpg" alt="A map of many gold dots of different sizes laid out in the rectangular blocks of a city's grid, the largest dots pale gold; at the right two shaded paragraphs of findings."></a><br><sub>What each building of the Hoddle Grid holds: 1,524 buildings of CLUE's census of 2024, each joined to its footprint for its floor area (11.92 million m²) and weighed by RASMI's intensities for Australia and New Zealand. About 11.2 million tonnes of eight materials, 942 kg per m². No building's structure is recorded, so each building's bounds widen over every structure the scheme admits: the total lies between 0.79 and 50 million tonnes, and says so.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-02-by-block.jpg"><img src="../assets/gallery/urban-studio-materials-02-by-block.jpg" alt="A bar chart of twenty-four city blocks in descending order, the first about 450,000 tonnes, the last about 170,000."></a><br><sub>The stock by block: block 94, fourteen buildings of 0.51 million m², holds the most, about 448,000 tonnes. The blocks differ by their floor area more than by their intensity, which RASMI's ranges cannot tell apart within a structure that is not known.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-03-by-material.jpg"><img src="../assets/gallery/urban-studio-materials-03-by-material.jpg" alt="A bar chart of eight materials: concrete tallest, brick half of it, steel and wood small, glass, plastics, aluminium and copper barely visible."></a><br><sub>The stock by material: concrete 6.8 million tonnes (61%), brick 3.4 million, steel 0.63 million, wood 0.34 million; glass, plastics, aluminium and copper together about 46,000 tonnes. Each with its 5th and 95th percentiles in the table beside the chart.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-04-renewal.jpg"><img src="../assets/gallery/urban-studio-materials-04-renewal.jpg" alt="Two falling curves from 2025 to 2050 that level off, the rose one, demolished out, above the violet one, built in."></a><br><sub>What renewal would move to 2050, the floor area kept as it stands. Under a declared Weibull law of buildings' lives (mean 80 years, shape 3) on their years of construction, 3.42 million m² would be demolished and rebuilt; the buildings retired would release about 3.3 million tonnes of materials, and those built in their place take about 3.1 million, at the intensity of the last ten years' buildings. Both fall as the oldest go first.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-05-what-final-demand-emits.jpg"><img src="../assets/gallery/urban-studio-materials-05-what-final-demand-emits.jpg" alt="A bar chart of products coded by their classification, D and C10-12 tallest and nearly equal, F, A01 and H50 next, falling away; at the right shaded paragraphs of findings and of what the model assumes."></a><br><sub>What each product bought for final use in the EU27 causes along its supply chains, by the Leontief model on Eurostat's domestic input–output table for 2022 and its air emissions accounts: 3.60 billion tonnes of greenhouse gases, CO₂-equivalent, households' own heating and travel included. Electricity and gas (D) and food (C10-12) cause the most, about 9% each. What imports embody abroad is not counted here, and the page says so.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-06-by-final-use.jpg"><img src="../assets/gallery/urban-studio-materials-06-by-final-use.jpg" alt="A bar chart of seven kinds of final use: households tallest, then exports, investment and government; non-profit institutions, inventories and valuables barely visible."></a><br><sub>The same emissions by who buys: households 57% (their own emissions among it), exports 23%, then investment and government. The sum by use and what was left out for having no output equal the accounts' total exactly; this is checked in the plug-in's suite. The model is held to pymrio's accounts to 10⁻¹⁰.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-07-a-water-network.jpg"><img src="../assets/gallery/urban-studio-materials-07-a-water-network.jpg" alt="A bar chart of node pressures for twenty-four nodes, two near 90 metres, one near 63, the rest about 45; at the right findings about the network."></a><br><sub>EPANET's Net3, 92 junctions, two reservoirs, three tanks and two pumps, solved at its first instant by Todini and Pilati's global gradient algorithm as EPANET solves it (on Net1 the domain agrees with EPANET 2.2 to a millimetre of head). Under pressure-driven demand at a required 20 m, every junction draws all it asks; its water is up to 4,541 hours old at the dead ends, and Todini's resilience index is 0.21.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-08-its-day.jpg"><img src="../assets/gallery/urban-studio-materials-08-its-day.jpg" alt="Ninety-two lines of pressure over twenty-four hours, most between 30 and 50 metres; one gold line high above that drops twice for some hours, as a pump stops; a few lines near zero."></a><br><sub>Its day, hour by hour: each node's pressure as the demands follow their patterns, the tanks fill and empty, and the controls start and stop the pumps. The gold line is node 61, just beyond pump 335: it falls whenever tank 1 fills and its control stops the pump and opens the bypass. The simulation waits for the hour's end where EPANET stops at the instant a tank fills or a control acts, and says so.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-09-pipes-lost.jpg"><img src="../assets/gallery/urban-studio-materials-09-pipes-lost.jpg" alt="A bar chart of pipes by the share of demand lost when each is closed: the first, 233, about 0.41, the second about 0.15, then a few near 0.06, falling to nothing."></a><br><sub>Each of its 117 pipes closed in turn, under pressure-driven demand: 19 cannot be lost without some junction drawing less than it asks. Closing pipe 233 leaves 58.8% of the demand delivered, pipe 193 85%. A network that keeps a single path to a junction cannot lose any pipe on it.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-studio-materials-10-by-night.jpg"><img src="../assets/gallery/urban-studio-materials-10-by-night.jpg" alt="The map of the buildings' gold dots by night, on a dark ground, the grid's blocks traced by the dots."></a><br><sub>By night: what the Hoddle Grid's buildings hold, the same map on the night's ground.</sub></td>
</tr>
</table>

### 36.1 A Town's Inventory and a City's Waste

*Materials and flows* gained three tools on 22 November 2026 ([ADR 0147](../development/decisions/0147-community-emissions-and-their-mitigation.md), [ADR 0148](../development/decisions/0148-municipal-solid-waste-and-sdg-11-6-1.md)):
- **An inventory as cities report it.** A community's greenhouse gas inventory is read by the sectors and scopes of the Global Protocol for Community-Scale Greenhouse Gas Emission Inventories, each line an activity times its factor, a stated amount or a key saying why there is no figure.
- **Measures credited without counting their overlap twice.** Each measure is credited alone, in the order of the abatement cost curve and by its Shapley value.
- **A city's solid waste.** It is followed from a household survey to the facilities that manage it in control, for SDG 11.6.1.

The town of 320,000 and the city of 100,000 households are invented, and every figure is a declaration.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-emissions-01-inventory.jpg"><img src="../assets/gallery/city-emissions-01-inventory.jpg" alt="The table view of a project, A town's inventory and its measures: ten rows of sector and scope with tonnes of CO2e, the entries estimated and keyed, and a status; the last row, agriculture, forestry and other land use, not estimated (NE). At the right the step's note: BASIC 2,104,290 t CO2e, BASIC+ 2,325,286 t, 7.27 t a resident, BASIC complete and BASIC+ incomplete." width="100%"></a><br><sub><b>The inventory by sector and scope.</b> BASIC is complete; BASIC+ is held back by livestock not estimated, and the note says which cell holds it.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-emissions-02-credits.jpg"><img src="../assets/gallery/city-emissions-02-credits.jpg" alt="Grouped bars for seven measures, three bars each in violet, rose and gold: credited alone, in the curve's order and by the Shapley value. A cleaner grid tallest at about 440,000 t; biomethane, homes retrofitted and smaller cars each with a lower rose or gold bar than violet where they share a source." width="100%"></a><br><sub><b>Three credits for each measure.</b> Where two measures act on one source, their credits in an order and by Shapley value fall below their credit alone; credited alone, the seven would claim 28,105 t twice.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-emissions-03-pathway.jpg"><img src="../assets/gallery/city-emissions-03-pathway.jpg" alt="Three lines over 2025 to 2035: without measures rising from 2.3 to 2.6 million t, with measures falling to about 1.65 million and rising a little after 2033, and a flat gold line for the target of 2030 near 1.4 million t." width="100%"></a><br><sub><b>The years ahead.</b> With activities growing as declared and the measures ramping in, the 40% target for 2030 is missed by 461,742 t.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-waste-01-facilities.jpg"><img src="../assets/gallery/city-waste-01-facilities.jpg" alt="A table of four facilities: a materials recovery facility at basic control, a composting site at limited control, a landfill at improved control receiving 25 t of residues, and a dumpsite at very limited control; the tonnes received, recovered and managed in control. At the right the step's note with SDG 11.6.1 at 54.1% (50.2% to 58.7%)." width="100%"></a><br><sub><b>Facilities on a ladder of control.</b> The composting site and the dumpsite fall below the declared level, and the landfill weighs recovery's residues at its gate, so that they are counted once.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-waste-02-account.jpg"><img src="../assets/gallery/city-waste-02-account.jpg" alt="A table of the account in tonnes a day: generated by households 217.5, by other sources 82, generated 299.5, collected 236, delivered 228, recovered 23, disposed 205, managed in controlled facilities 162, uncollected 63.5." width="100%"></a><br><sub><b>From generation to controlled facilities.</b> 300 t a day are generated and 162 managed in control: SDG 11.6.1 is 54.1%, with an interval carried from the household survey alone.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 37. A Loom of History

[Histos Harmonia](../applications/histos-harmonia/README.md), an archive of historical objects and a place to learn from it ([ADR 0110](../development/decisions/0110-historical-objects-and-histos-harmonia.md)), on the history domain's objects and their dependence, and on two domains founded for it, musicology and philosophy ([ADR 0111](../development/decisions/0111-musicology-and-philosophy-founded.md)). The record is drawn edge to edge; an object chosen opens where it stands, with a ring of actions, and each action enters a page of its own. Its first record, *Tuning and temperament*, is a language model's draft: every statement in these pictures is a proposal, and is shown as one.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-01-nothing-established.jpg"><img src="../assets/gallery/histos-harmonia-01-nothing-established.jpg" alt="A pale map of the world filling the page, with a card at its centre headed Nothing here is established yet and a rose button reading Read the proposed too."></a><br><sub>The page as it first opens. The default reading of the first record is empty, and the page says why: its 245 statements are a language model's proposals, not yet held against a source. One key reads them as proposals.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-02-the-map.jpg"><img src="../assets/gallery/histos-harmonia-02-the-map.jpg" alt="A map of Eurasia by night with white double threads arching from a rose dot in China to dots in Europe, a ring of small labelled buttons round the rose dot, and a card at the right with a title in English and Chinese and a column of actions."></a><br><sub>An object chosen on the map: Zhu Zaiyu's equal temperament of 1584. Its ties are drawn between places; the double threads go to those who answered the same problem with no path of dependence between them, Stevin at Leiden among them. A ring of actions opens on the object itself, and the card repeats them in words.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-03-the-loom.jpg"><img src="../assets/gallery/histos-harmonia-03-the-loom.jpg" alt="A wide chart of names placed by year in four horizontal bands, most of them faint, a few bright and joined by dotted coloured threads, with the card of the chosen object at the right."></a><br><sub>The loom: time as the warp, ruled part by date and part by rank so that the crowded centuries open; strands by discipline; each premise a thread, coloured by its role. What the chosen object rested on stays bright.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-04-the-cone.jpg"><img src="../assets/gallery/histos-harmonia-04-the-cone.jpg" alt="Slips of paper in columns joined by dotted lines to one slip framed in rose, under small headings: the problem it answers, what made it possible, what it drew on, what it argued against."></a><br><sub>The cone of the same object: its premises by steps and by role, with what it inherits from equal temperament in general drawn fainter and named as inherited.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-05-a-tuning.jpg"><img src="../assets/gallery/histos-harmonia-05-a-tuning.jpg" alt="A page headed Quarter-comma meantone in very large light type, with a circle of twelve lettered notes whose connecting arcs are rose except one thick violet arc marked the wolf, an inner ring of green and violet arcs, and beside it twelve horizontal bars of decreasing length."></a><br><sub>A room of its own design, brought by the music plug-in: a tuning heard and measured. The outer ring is its fifths and the inner its major thirds, each coloured by how far it lies from pure; every arc and note sounds when touched, and what sounds is shown beating. The wolf fifth stands on G♯, 35.68 cents wide. At the right, the lengths of a string that give each degree.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-06-an-inquiry.jpg"><img src="../assets/gallery/histos-harmonia-06-an-inquiry.jpg" alt="A page with a rail of five questions at the left, each ticked, and at the centre one question in very large light type with two cards beneath it, one with a dashed outline marked inherited."></a><br><sub>The inquiry, one question at a time. The reader writes what they think, then sees what the record says: each answer a card that says how its statement stands, and leads on to that object's own inquiry.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-07-a-dispute.jpg"><img src="../assets/gallery/histos-harmonia-07-a-dispute.jpg" alt="A page showing a question, two boxed positions and indented arguments marked For and Against, each followed by small words saying stands or falls."></a><br><sub>A dispute followed: the question between Zarlino and Galilei as an argument map, evaluated by the philosophy domain. The verdict is of the map, and the page says whose draft the map is.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-08-presented.jpg"><img src="../assets/gallery/histos-harmonia-08-presented.jpg" alt="A dark page with The Well-Tempered Clavier, Book I in very large light type, its German title in violet beneath, and three columns of cards headed It answers, It rested on and It stands under."></a><br><sub>An object presented, as on a museum's wall, by night: what it is, in large type, and where it stands among others.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-09-the-desk.jpg"><img src="../assets/gallery/histos-harmonia-09-the-desk.jpg" alt="A table of statements about one work, each with a small chip reading proposed, under tabs named What is said, Holdings, Sources, Log and Verified."></a><br><sub>The desk of an archive's keeper: every statement about the object chosen, how it stands and who says it. A keeper adds what a source says, with its passage, which the server looks for in the holding named.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/histos-harmonia-10-a-path.jpg"><img src="../assets/gallery/histos-harmonia-10-a-path.jpg" alt="The loom with one object framed and its card, and along the bottom of the page a bar with a sentence in large light type between two arrow keys, a rose key reading Enter and the words 1 of 9."></a><br><sub>An exhibit: a path of nine stops through the record, *The circle that would not close*, a sentence at each and a key to enter the room of that stop.</sub></td>
</tr>
</table>

The schema of historical objects, as kategoria verified it, is drawn in [`domains/history/schema/figures/`](../domains/history/schema/figures/README.md): the order of kinds, the record, and what the desk, the study and a discipline add.

## 38. Facts, Precedent and the Archive

The schema of facts in law ([ADR 0113](../development/decisions/0113-archeion-and-the-law-domain.md), [ADR 0115](../development/decisions/0115-precedent-proceedings-and-the-archives-continued.md)), stated as categories in kategoria's language and drawn from kategoria's own answers: each picture's subtitle is the verdict on the statement it draws. The work that will show the law domain is still to be discussed. Its precedent, proceedings and timelines, and the policy domain beside it ([ADR 0114](../development/decisions/0114-evidence-based-policy-and-interpretation-by-models.md)), have only their checks so far, and no pictures.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-01-kinds.jpg"><img src="../assets/gallery/law-01-kinds.jpg" alt="A diagram of names joined by labelled arrows flowing right to the word Fact: Custom and Convention into Normative, then Institutional, Social and Relational; Object, Recording, Document, Testimony and Data into Trace; Occurrence and Mental beside them."></a><br><sub>The kinds of fact, ordered by "is a kind of": an occurrence, the relational facts (states of mind as attributed, social, institutional, normative, custom and convention), and the traces an archive keeps. kategoria finds it an order with one end.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-02-standing.jpg"><img src="../assets/gallery/law-02-standing.jpg" alt="A diagram from Alleged at the left through Presumed, NotProved, Admitted, Noticed, Deemed and Proved to Found and Final at the right, with Rebutted above, every arrow labelled with its step."></a><br><sub>How a fact comes to stand: the thirteen steps by which an allegation is admitted, noticed, presumed, deemed or proved, and found, and becomes final. It is not an order, since a fact found on admission and one found on proof came to be found differently. A docket's steps move facts by these arrows and no others.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-03-sample.jpg"><img src="../assets/gallery/law-03-sample.jpg" alt="Boxes headed Inference, Presumption, Trace, Fact, Manifest, Holding, Standing, Proceeding, Kind and Register, each listing its elements, with soft coloured threads joining elements of one box to elements of another."></a><br><sub>A small record as a set-valued functor on the schema: each table a box of its elements, each reference a thread. One printed form is the trace of two sales, and nothing in the schema lets the holding say which sale it is.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-04-record-steps.jpg"><img src="../assets/gallery/law-04-record-steps.jpg" alt="The record's diagram of tables and their references, with two more at the foot: Finding, joined by taken to Step and by finds to Fact, and Step joined by during to Proceeding."></a><br><sub>A later version of the record, with the steps of its proceeding and their findings. The earlier schema sits within it fully and faithfully. Records move between the versions by kategoria's left Kan extension (an earlier record arrives with no findings, since nothing in it says there were any) and its pullback.</sub></td>
</tr>
</table>

## 39. The Archive Studio

The Archive Studio ([ADR 0119](../development/decisions/0119-the-archive-studio.md)) works on an archive as a project:
- its holdings of every kind, kept with their digests, described and annotated as linked data;
- the linked data drawn, queried, checked by shapes and reasoned over, by the new foundation symploke ([ADR 0118](../development/decisions/0118-symploke-linked-data.md));
- a catalogue of studies from Europe's social-science data archives.

The example, *Papers of the reading room*, is invented throughout, and says so.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-01-wall.jpg"><img src="../assets/gallery/archive-studio-01-wall.jpg" alt="The archive as a wall of four holdings: a sound drawn as three rose waves that swell and fade, the first lines of typed minutes, a plan of a reading room, and a table of readers by month, each captioned with its title, date, maker and size; chips above count everything, images, sound, texts and tables."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-02-plan.jpg"><img src="../assets/gallery/archive-studio-02-plan.jpg" alt="The plan of the reading room open in its reading room, its map cases outlined in rose where an annotation marks them; beside it the record: title, the maker L. Brandt as a chip, the date, the SHA-256 with a green line saying the bytes are the same as when kept, one annotation and two links."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-03-minutes.jpg"><img src="../assets/gallery/archive-studio-03-minutes.jpg" alt="The minutes open in their reading room, a passage about the parish registers highlighted in rose where it is annotated; the record is open for describing, with its subjects and description as editable fields and the committee as its maker."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-04-sound.jpg"><img src="../assets/gallery/archive-studio-04-sound.jpg" alt="A synthesised sound open in its reading room: its three tones drawn as waves, a play key and a timeline beneath with the annotated span from 1.3 to 2.5 seconds shaded rose; its date written in words, spring 1931."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-05-graph.jpg"><img src="../assets/gallery/archive-studio-05-graph.jpg" alt="The project's linked data drawn as a graph: holdings, people, the record set and the annotations in one cluster, a small vocabulary of classes in another; the record set chosen, its card open in place with its statements, a ring of actions and a line to say something more of it."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-06-query.jpg"><img src="../assets/gallery/archive-studio-06-query.jpg" alt="A SPARQL query of the holdings' titles and makers written in the desk beneath the graph, coloured by token, and its answer as a table by names; the holdings it binds are ringed in rose on the graph above."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-07-shapes.jpg"><img src="../assets/gallery/archive-studio-07-shapes.jpg" alt="The shapes of a SHACL file checked against the archive: two failures listed with their nodes, paths, values, constraints and messages (a sound whose date is written in words, a table that names no maker), the two holdings ringed in rose on the graph."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-08-text.jpg"><img src="../assets/gallery/archive-studio-08-text.jpg" alt="The text of a file of linked data in the desk, coloured; a line added at its end with an undeclared prefix, and the file refused above it: line 21, column 10, the prefix "ex:" is not declared."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-09-catalogue.jpg"><img src="../assets/gallery/archive-studio-09-catalogue.jpg" alt="The catalogue of studies harvested from the CESSDA Data Catalogue as slips: Austrian surveys of party preference and national identity, each with its makers, period, country and archive, its universe, its keywords, and keys to see it at its archive or take it into the project."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-10-night.jpg"><img src="../assets/gallery/archive-studio-10-night.jpg" alt="The wall of holdings by night: the same four holdings on an inkwell ground, the waves in a lighter rose."></a></td>
</tr>
</table>

## 40. The Archive Studio Continued

The Archive Studio's second stage ([ADR 0120](../development/decisions/0120-the-archive-studio-continued.md)) builds what its first left undone:
- images in deep zoom from its own IIIF service;
- descriptions in Dublin Core, Records in Contexts or CIDOC CRM, as forms read from SHACL shapes;
- the finding aid arranged and checked by archeion, written as EAD and packed as BagIt;
- chains of custody followed;
- codebooks of the archive's tables;
- analyses of cases, coded texts, scales and models as tools;
- JSON-LD among its linked data;
- several people on one archive, each change in a sealed journal.

The example is invented throughout, and a fault is planted in each part for the checks to find.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-11-deep-zoom.jpg"><img src="../assets/gallery/archive-studio-11-deep-zoom.jpg" alt="The register's facsimile read in deep zoom, close on the reading room's stamp, its tiles coming at the finest scale from the studio's own IIIF service; keys at the corner to come closer, go farther and see the whole."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-12-crm-form.jpg"><img src="../assets/gallery/archive-studio-12-crm-form.jpg" alt="The plan described as CIDOC CRM sees it: its maker filled in once and kept along the path through its production, which the form made and typed; a note beside it; the form's fields each with its path as its title."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-13-custody.jpg"><img src="../assets/gallery/archive-studio-13-custody.jpg" alt="The table's chain of custody, taken in by the committee's secretary in 1934 and handed on in 1962 and 2026: the handover by the parish clerk, who never held it, marked in rose; beneath, archeion's verdicts that the chain breaks there and the table is not shown authentic."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-14-coding.jpg"><img src="../assets/gallery/archive-studio-14-coding.jpg" alt="The minutes in their reading room with passages coded, each marked with its code and coder; the record lists twelve coded passages by L. Brandt and J. Okafor, and offers them as tables for the tools."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-15-arrangement.jpg"><img src="../assets/gallery/archive-studio-15-arrangement.jpg" alt="The finding aid as a tree from the fonds to its files, each unit with its level, reference code, title, dates and holdings; the file that ends after its series marked as archeion finds it; the register's unit open at the right for a keeper to arrange."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-16-journal.jpg"><img src="../assets/gallery/archive-studio-16-journal.jpg" alt="The project's journal beneath the finding aid, every change with who made it and when and the first figures of its seal, and archeion's verdict that every entry seals to the one before."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-17-jsonld.jpg"><img src="../assets/gallery/archive-studio-17-jsonld.jpg" alt="A visit written in JSON-LD open in the desk beneath the graph, its context of terms and types; the file among the archive's linked data, drawn with the rest above."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-18-codebook.jpg"><img src="../assets/gallery/archive-studio-18-codebook.jpg" alt="The 1932 survey's codebook, its variables with their measures and codes; the survey held to it, the answer 7 that no code declares found, and the frequencies of satisfaction drawn with the declared no answer apart."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-19-harmonise.jpg"><img src="../assets/gallery/archive-studio-19-harmonise.jpg" alt="Purpose of 1932 and reason of 1934 harmonised on a grid of correspondences, study ticked against both study and teaching; the finest common target beneath, four codes, the first gathering study and teaching."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-20-qca.jpg"><img src="../assets/gallery/archive-studio-20-qca.jpg" alt="Qualitative comparative analysis of the reading rooms compared, run as a tool of the studio: the two paths to a well-used room, a catalogue with staff or evenings with heating, each with its consistency, its coverage and its rooms."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-21-people.jpg"><img src="../assets/gallery/archive-studio-21-people.jpg" alt="The people of the archive in the keeper's dialog: the keeper at this computer and J. Okafor, a contributor who came in by the link given, here now and reading; a form to invite someone else with a role."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/archive-studio-22-night.jpg"><img src="../assets/gallery/archive-studio-22-night.jpg" alt="The finding aid by night, on an inkwell ground."></a></td>
</tr>
</table>

## 41. The Law Studio

The Law Studio ([ADR 0121](../development/decisions/0121-the-law-studio.md)) is a studio for legal practice. A project is a matter:
- its documents kept with their digests, and its exhibits with their chains of custody;
- the passages that bear on its facts marked in the documents, by hand or proposed by a language model, each found in its text;
- the law it is read under, stated clause by clause in the words of its official text;
- its open terms read with the courts' holdings, weighed for the forum;
- each question answered clear, arguable or untenable, with what it rests on;
- the plan of proof.

Two matters are shown. The first is invented throughout, under an invented bylaw. The second has invented facts and real law: Chapter V of the GDPR, with the Court of Justice's readings. Neither is legal advice.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-01-matter.jpg"><img src="../assets/gallery/law-studio-01-matter.jpg" alt="An invented matter under an invented bylaw, drawn as its argument: the question whether an offence was committed, arguable, above the rules that give it, each naming its section; beneath them the facts as they stand, the exception drawn dashed, and the links by which a bicycle counts as a vehicle under one reading."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-02-fact.jpg"><img src="../assets/gallery/law-studio-02-fact.jpg" alt="A fact opened beside itself in the drawing: whether the bicycle had a motor, alleged, its evidence overruled by the rider's denial, open in the plan of proof, with keys to its evidence and to take it out of the record."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-03-evidence.jpg"><img src="../assets/gallery/law-studio-03-evidence.jpg" alt="The evidence as a reading room: the warden's log in the middle with its passages marked where they stand, one accepted and one proposed and waiting; at the left the documents with their digests and whether each exhibit is authentic; at the right the facts with the passages for and against each."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-04-custody.jpg"><img src="../assets/gallery/law-studio-04-custody.jpg" alt="The note of the gate camera's still, an exhibit whose chain of custody breaks: taken in by the contractor, handed on by an office that never held it. archeion's finding is beneath, and says that what the exhibit shows is undercut until the break is explained."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-05-mark.jpg"><img src="../assets/gallery/law-studio-05-mark.jpg" alt="Words selected in the rider's letter and about to be marked by hand as evidence that denies the motor, with who says it."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-06-readings.jpg"><img src="../assets/gallery/law-studio-06-readings.jpg" alt="The readings of the bylaw's open term side by side: a foreign court's holding for the broad reading, persuasive and not binding, with its passage; each party's argument by its canon; the home court's later holding left out, the question being asked as of an earlier date; beneath, the ranking of the canons, which the matter states."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-07-plan.jpg"><img src="../assets/gallery/law-studio-07-plan.jpg" alt="The plan of proof for the offence: two ways to establish it and two to resist it, each a short list of facts to make out, facts to show do not hold and a reading to argue for; the emergency to be excluded whatever way is taken; beneath, the facts with their standings."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-08-outline.jpg"><img src="../assets/gallery/law-studio-08-outline.jpg" alt="A larger matter as an outline: whether a nightly transfer of coded health records from Ireland to the United States is forbidden by Article 44 of the GDPR, arguable. The rule, what it asks for and its exceptions unfold beneath, each naming its clause, each saying whether it stands or is still in play."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-09-clause.jpg"><img src="../assets/gallery/law-studio-09-clause.jpg" alt="An exception opened where it stands: the transfer may rest on appropriate safeguards, with the words of Article 46(1) from the Official Journal; beneath it, the link that holds only under the reading the Court of Justice fixed, essentially equivalent protection."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-10-law.jpg"><img src="../assets/gallery/law-studio-10-law.jpg" alt="The law clause by clause: Chapter V of the GDPR in the Official Journal's words, each clause with the rules of the scheme that state it and the quotation each rests on, those that apply in the matter marked."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-11-readings.jpg"><img src="../assets/gallery/law-studio-11-readings.jpg" alt="The Court of Justice's readings of 'identifiable': Breyer and EDPS v SRB, each binding on the Irish authority, each with its passage found in the judgment and a note of the instrument it was given on; the relative reading fixed, the absolute one set aside."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-13-plan.jpg"><img src="../assets/gallery/law-studio-13-plan.jpg" alt="The plan of proof for the transfer: four ways to establish that it is forbidden, three to resist it (effective supplementary measures; no access in practice, if practice counts; data not personal for the recipient, if the recipient's side is the test)."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-14-untenable.jpg"><img src="../assets/gallery/law-studio-14-untenable.jpg" alt="The same matter once the supplementary measures are found effective: the safeguards hold, the exception applies and the rule gives way; the prohibition is untenable."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-15-model.jpg"><img src="../assets/gallery/law-studio-15-model.jpg" alt="A language model has read the complaint against the matter's facts: each passage it proposed is marked dashed in the text where it was found, and waits at the right with its Accept and Reject keys, counting for nothing until a person reads it."></a></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-16-proposals.jpg"><img src="../assets/gallery/law-studio-16-proposals.jpg" alt="A language model's proposal for a reading, beside the Court's binding holdings: marked as a proposal with its reasons, with a key by which counsel may adopt it as an argument of their own."></a></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-studio-17-night.jpg"><img src="../assets/gallery/law-studio-17-night.jpg" alt="The outline by night, on a damson ground."></a></td>
</tr>
</table>

### 41.1 Theories of the Case in Space and Time

[ADR 0127](../development/decisions/0127-theories-of-the-case-in-space-and-time.md) adds two views to the Law Studio, and the methods beneath them:
- **The evidence as a cube.** The place lies on the floor and time rises above it. Each item is a bar over its span with a ring for its error. Each person's possible whereabouts between the items that place them rise as prisms (kinesis's `prisms`).
- **Theories of the case.** Accounts of who did what, where and when, are found by an evolutionary search (tekmerion's `scenarios` on heuresis). Each is coherent only if every person could travel between the places it puts them at. Each is weighed by what it must doubt, kept as the best account of its kind, and read under the law.
- **A test on what was held back.** Each theory is tested once on evidence the search never saw, the test sealed in a journal before it is read.

The matter is invented throughout: a boathouse set alight, an ordinance that leaves open whether intention may be inferred from preparation, and three people who might have done it. Corrie Vane could have been at the door under every reading of "at the scene" and "at the time". Tom Ashby only arguably: not at the door while a witness saw a light, though within the grounds. The prosecution's theory and the defence's tie: where people were does not say whose hand it was. The till roll disclosed late could not be admitted by the theory that Vane lit the fire, which must doubt it; the defence's admitted it. Damage by fire is clear under none of the theories found, and the alternatives are not excluded. None of it is any court's finding.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-01-cube.jpg"><img src="../assets/gallery/law-theories-01-cube.jpg" alt="The evidence of an invented fire drawn as a cube: the riverside on the floor with the boathouse, the inn, a footbridge and the river; time rising from 21:20 to 22:05; each person's prisms rising as rings in their ink between the items that place them; a plane at 21:45 with where each could then have been. Beside it, whether each could have been at the scene: Corrie Vane clearly, Tom Ashby arguably, each reading with the instants at which the door could be reached."></a><br><i>The evidence where and when it speaks, and whether each person could have been at the scene.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-02-turned.jpg"><img src="../assets/gallery/law-theories-02-turned.jpg" alt="The same cube turned by hand to another azimuth and elevation, the prisms and the items seen from another side."></a><br><i>The cube turns under the hand.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-03-plane.jpg"><img src="../assets/gallery/law-theories-03-plane.jpg" alt="The plane at 21:44:30 across the cube, and on it, in each person's ink, the region where they could then have been, cut at the cube's faces."></a><br><i>At 21:44:30: where each person could then have been.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-04-above.jpg"><img src="../assets/gallery/law-theories-04-above.jpg" alt="The same instant from above, as a plan: the river, the buildings and the ways, each person's region at 21:44:30, and the items speaking within four minutes of it."></a><br><i>From above, the plan at the instant.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-05-field.jpg"><img src="../assets/gallery/law-theories-05-field.jpg" alt="The theories of the case after twenty generations: damage by fire arguable over the theories found, clear under none, and for the prosecution the alternatives not excluded at the matter's threshold; beneath, the field of accounts as a band, each theory as wide as its relative plausibility and toned by the question under it: Vane's hand, the grey coat's, the caretaker's, someone not named, a fault of the heater."></a><br><i>The field of accounts, and the question over them.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-06-story.jpg"><img src="../assets/gallery/law-theories-06-story.jpg" alt="The theory that Corrie Vane lit the fire opened as its story, minute by minute, from the receipt for paraffin at 19:12 to the landline at 21:51; what the law makes of it, damage by fire arguable, turning on how intention is read; and its test on what was held back: it must doubt the late till roll, at a cost of 3.5 nats."></a><br><i>A theory as its story, and its test on the till roll held back.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-07-vane-drawn.jpg"><img src="../assets/gallery/law-theories-07-vane-drawn.jpg" alt="The same theory drawn in the cube: Vane's path from the inn to the door at 21:45:10 and on toward home, the caretaker's and the grey coat's paths beside it, the ignition marked where and when the theory puts it."></a><br><i>The theory drawn through its events.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-08-held-back.jpg"><img src="../assets/gallery/law-theories-08-held-back.jpg" alt="An item opened where it stands in the cube: the till roll putting Vane at the inn at 21:44:20, disclosed late, held back from the search, with the theory's stance on it and a key to read the document."></a><br><i>The till roll held back, opened where it stands.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-09-alternative.jpg"><img src="../assets/gallery/law-theories-09-alternative.jpg" alt="The defence's theory drawn instead: the man in the grey coat lights the fire and walks to the footbridge, Vane rides from the inn straight home; its chip marked as admitting the till roll."></a><br><i>The best alternative, which admitted the till roll.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-10-own.jpg"><img src="../assets/gallery/law-theories-10-own.jpg" alt="A theory written by a person in the theory's small language, the caretaker's hand at 21:43:30 with the witness doubted, assessed as coherent, damage by fire untenable under it; beside it the search's generations and operators."></a><br><i>A theory of one's own, written and assessed.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-11-ledger.jpg"><img src="../assets/gallery/law-theories-11-ledger.jpg" alt="The ledger of tests on what was held back: each theory kept, admitted or obliged to doubt the till roll, each test registered in a hash-chained journal before it was written."></a><br><i>The ledger of tests, sealed.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-theories-13-night.jpg"><img src="../assets/gallery/law-theories-13-night.jpg" alt="The cube by night: a damson ground, the prisms and paths in their inks."></a><br><i>By night.</i></td>
</tr>
</table>

### 41.2 Theories of the Law, Judged by Fit and Justification

[ADR 0133](../development/decisions/0133-theories-of-the-law.md) adds a view, *Doctrine*, and the law domain's `doctrine` beneath it. A doctrine is a reading of every open term of the rules and a ratio for every precedent whose court left its reason unstated.
- **Judged twice, after Dworkin.** By fit: the decided cases it gets wrong, each weighted by its court's force for the forum, the binding readings, and the precedents its ratios make inconsistent. And by justification: the purposes the matter declares. Every weight is the matter's own.
- **Kept by kind.** An evolutionary search keeps the best doctrine of each kind (what follows under it, and which side its precedents force). When the doctrines are few every one is visited, and the field rings the best of each kind there is.
- **Tested once on what came after.** The decisions given after the matter are never read by the search; each doctrine kept is tested on them once, the test sealed in a journal before it is read.

The matter is invented throughout: Mr Dashwood rode across a park to his injured son, under the bylaw of Hart's vehicle in the park with an invented case law. Of 162 doctrines, the best fit reads "vehicle" narrowly, with the binding Lindqvist and against only the persuasive Tandem, and the offence is untenable over the acceptable doctrines. Whether he rode in an emergency turns on the reasons the precedents are read as decided on: held under some acceptable doctrines, denied under others. Moreau, given after the matter, upholds every narrow doctrine and contradicts every broad one; the jogger tells apart narrow doctrines that fit equally well. None of it is any court's reading.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-01-field.jpg"><img src="../assets/gallery/law-doctrine-01-field.jpg" alt="The Doctrine view of the Law Studio for an invented matter, Council of Avalon v Dashwood: at the top the offence untenable over the acceptable doctrines and whether the rider was in an emergency turning on the reasons the precedents are read as decided on; beneath, the field of doctrines, misfit to the right and worth upward, six narrow doctrines clustered in the shaded acceptable half-plane on the line of the best score, four broad ones to the right, each kind's best ringed; beside it the best doctrine opened with its reading, its ratios and its score term by term."></a><br><i>The field of doctrines: what each does not fit against what it is worth, and the best opened beside it.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-02-card.jpg"><img src="../assets/gallery/law-doctrine-02-card.jpg" alt="A doctrine opened: its reading of 'vehicle' with the gloss, the ratio chosen for each of four precedents, its score as a sum (a binding reading not gone against, the persuasive Tandem disagreed with at 0.3, no inconsistent pair, the declared purposes' worth 0.70), and its test on the decisions held back: upheld, Moreau predicted and the jogger left open."></a><br><i>A doctrine with its readings, its ratios, its score term by term and its test.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-03-caselaw.jpg"><img src="../assets/gallery/law-doctrine-03-caselaw.jpg" alt="The case law along time from 2014 to 2028: Okafor and Lindqvist as filled stones (binding) with a tick, Tandem Club as a ring (persuasive) with a cross, the matter's date as a dashed rule, and beyond it, veiled, Moreau held back with a tick for its verdict; beneath, Lindqvist opened with its court, its force and its passage."></a><br><i>The case law as a doctrine reads it: each case by its force, agreeing or not, the later decision veiled.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-04-held-back.jpg"><img src="../assets/gallery/law-doctrine-04-held-back.jpg" alt="Moreau opened from beyond the matter's date: given after the matter, the search never read it, and this doctrine predicted it."></a><br><i>A decision given after the matter, never read by the search, and what the doctrine said of it.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-05-board.jpg"><img src="../assets/gallery/law-doctrine-05-board.jpg" alt="The precedents on the emergency as a board: factors for an emergency (a child injured, a life at risk, rushing to care) and against (alternatives available, a crowded path, no injury) as columns; doctor, commuter, parent and cyclist as rows with their factors as pips and every factor they had for their outcome ringed; the jogger held back veiled; the matter's three factors beneath, left open."></a><br><i>The precedents read on their widest reasons: the matter is left open.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-06-other.jpg"><img src="../assets/gallery/law-doctrine-06-other.jpg" alt="Another doctrine chosen on the field, of another kind: the precedents read on single factors, under which they hold the emergency; its card says so."></a><br><i>Another kind of doctrine chosen on the field.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-07-other-board.jpg"><img src="../assets/gallery/law-doctrine-07-other-board.jpg" alt="The board under that doctrine: the parent's case read as decided on the child's injury forces an emergency for the matter, the cyclist's on no injury does not reach it; the jogger, held back, predicted."></a><br><i>The same precedents read on single reasons: the parent's case forces an emergency.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-08-own.jpg"><img src="../assets/gallery/law-doctrine-08-own.jpg" alt="A doctrine written by a person in two lines, the broad reading and a ratio for the parent's case, assessed: the offence does not follow because the precedents hold the emergency, score 0.50, misfit 1."></a><br><i>A doctrine of one's own, read and assessed.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-09-ledger.jpg"><img src="../assets/gallery/law-doctrine-09-ledger.jpg" alt="The search's archive and best score by generation with each operator's share, and the ledger of tests on the decisions held back: each doctrine kept upheld or contradicted, Moreau and the jogger each predicted, contradicted or left open, with the seals of the two entries of each test."></a><br><i>The search, and the ledger of tests, sealed.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-10-model.jpg"><img src="../assets/gallery/law-doctrine-10-model.jpg" alt="After a language model (Claude) was asked from the page: six doctrines proposed in the search's four roles, each read by the engine and entered as grade C, none refused; the console says so."></a><br><i>A model asked for doctrines: each read by the engine, entered as a proposal.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/law-doctrine-11-night.jpg"><img src="../assets/gallery/law-doctrine-11-night.jpg" alt="The Doctrine view by night: a damson ground, the field's marks in claret, periwinkle and amber, the chosen doctrine's card beside it."></a><br><i>By night.</i></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 42. The Policy Studio

The Policy Studio ([ADR 0122](../development/decisions/0122-the-policy-studio.md)) is a studio for evidence-based policy making. A project is a question, whether an outcome follows from an intervention:
- its theory of change drawn from the intervention to the outcome, each causal claim as far as it is shown;
- the studies for each claim pooled, and graded step by step by a scheme the question declares;
- the argument that what worked there will work here, premise by premise;
- the options appraised with the uncertainty of the effect;
- the decision to adopt, reject or study first, by expected worth.

Two questions are shown. The first has real trials, the thirteen of the BCG vaccine gathered by Colditz et al. (1994), read for a district that is invented, with invented costs and worths. The second is invented throughout. The grading scheme is an example written after GRADE and is not GRADE's own text. Neither is advice on any policy.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-01-theory.jpg"><img src="../assets/gallery/policy-studio-01-theory.jpg" alt="The theory of change for BCG vaccination in an invented district, drawn from the programme to fewer cases: the claim from vaccination to cases a full line graded low on thirteen trials, the claim before it dashed with no evidence and named the weakest link; the question above it as a sentence, answered not yet shown; the claims listed beneath."></a><br><i>The question is asked of the programme, and the trials are of vaccination: the claim between has no evidence, and the page says so.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-02-claim.jpg"><img src="../assets/gallery/policy-studio-02-claim.jpg" alt="A claim opened where it stands on the drawing: shown at low, the assumption it rests on, the two support factors it needs in the place, and its thirteen studies pooled to a risk ratio of 0.489."></a><br><i>A claim opens where it stands: what it rests on, what it needs in the place, and its evidence.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-03-evidence.jpg"><img src="../assets/gallery/policy-studio-03-evidence.jpg" alt="The thirteen BCG trials as a forest plot of risk ratios with the pooled effect and the interval predicted for a new setting, beside the ladder of the grade: it starts high, inconsistency lowers it two steps, the large effect raises it one, and the reader's judgment of allocation lowers it one, to low."></a><br><i>The thirteen trials as a forest, pooled to 0.489 [0.344, 0.696], and the grade step by step under the example scheme.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-04-study.jpg"><img src="../assets/gallery/policy-studio-04-study.jpg" alt="One trial chosen in the forest, the Madras trial of 1980, opened beneath it with its counts and its stratum, and what the other twelve pool to without it."></a><br><i>A trial opened beneath the forest, with the pool without it.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-05-here.jpg"><img src="../assets/gallery/policy-studio-05-here.jpg" alt="The crossing from there to here: the pooled ratio of 0.489 on one bank, the premises between as planks (it worked there; the same principle holds; four support factors, two of them not stated for the district), and on the other bank the ratio of 0.688 to expect at low latitude, carried through the trials' strata."></a><br><i>From there to here: two premises about the district are missing, and at its latitude the ratio to expect is 0.688, not 0.489.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-06-options.jpg"><img src="../assets/gallery/policy-studio-06-options.jpg" alt="Two options as ledgers, doing nothing and vaccinating every newborn: the effect, the worth of a case averted, whom it reaches, the costs year by year, the net present value with its standard deviation and how often each would be best."></a><br><i>The options as ledgers. Every cost, worth and rate is the example's assumption, and can be changed.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-07-decision.jpg"><img src="../assets/gallery/policy-studio-07-decision.jpg" alt="The decision on vaccination: adopt, reject and study first side by side with their expected worths, adopt marked; the worth of a study over its size falling away from deciding now; the sentence that no study of the sizes considered is worth running."></a><br><i>Adopt, though the evidence is graded low: no study considered is worth its cost and its delay.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-08-two-paths.jpg"><img src="../assets/gallery/policy-studio-08-two-paths.jpg" alt="An invented theory of free school meals with two paths to learning, through attendance and through nourishment, the path through attendance heavier; the question answered as shown at moderate, and the effect the two paths imply by Wright's rule."></a><br><i>A theory of two paths (every study invented): the strongest is the one whose weakest claim is best shown.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-09-study-first.jpg"><img src="../assets/gallery/policy-studio-09-study-first.jpg" alt="The decision on free school meals: adopting now is worth less than nothing, rejecting nothing, and studying 18,504 pupils first is worth most; the curve of the study's worth over its size rises to that size and falls."></a><br><i>Study first: the curve of a study's worth over its size has its top at 18,504 pupils.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-10-bodies.jpg"><img src="../assets/gallery/policy-studio-10-bodies.jpg" alt="Six bodies of evidence for the invented question, one for each claim and one for trials of the whole intervention, each a slip with its grade in pips; the first opened as a forest of five trials."></a><br><i>A body of evidence for each claim, and one for the whole intervention.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-11-written.jpg"><img src="../assets/gallery/policy-studio-11-written.jpg" alt="The theory in its written form, a line each, with a line that does not read named beneath it by its number."></a><br><i>The written form. The page writes it and the domain reads it; a line that does not read is named.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-12-begin.jpg"><img src="../assets/gallery/policy-studio-12-begin.jpg" alt="A project with no question yet: two examples laid out as slips, a question of one's own begun from two sentences and a grading scheme, and a box in which a draft may be asked of a language model."></a><br><i>Beginning: an example, two sentences of one's own, or a draft asked of a model.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-13-pasted.jpg"><img src="../assets/gallery/policy-studio-13-pasted.jpg" alt="Three studies pasted as a table on a claim of one's own, pooled and drawn as a forest with their grade."></a><br><i>Studies pasted as a table are pooled and graded on their claim.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-14-draft.jpg"><img src="../assets/gallery/policy-studio-14-draft.jpg" alt="A language model's draft of a theory for home visits to newborns, drawn in a dashed frame as a proposal: six states, every claim without evidence, with a key to take it as the theory."></a><br><i>A model's draft is a proposal: read by the domain's reader, with no evidence, and kept only if taken.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-15-draft-taken.jpg"><img src="../assets/gallery/policy-studio-15-draft-taken.jpg" alt="The draft taken as the theory: five claims in a chain, none with evidence, the question not yet shown, and the sentence that each claim is a gap."></a><br><i>Taken, the draft is a theory with nothing shown: the model is not a source.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/policy-studio-16-night.jpg"><img src="../assets/gallery/policy-studio-16-night.jpg" alt="The invented theory of two paths by night, on a mulled ground."></a><br><i>By night.</i></td>
</tr>
</table>

## 43. Evidence in Space and Time

*Evidence in space and time* ([ADR 0123](../development/decisions/0123-evidence-in-space-and-time.md)) is the Urban Studio's fifth plug-in: an archive of evidence about places and times, kept, weighed and acted on.
- **Kept.** Each file is taken in with the SHA-256 of its bytes and a chain of custody, and both are checked again whenever the archive is used (archeion).
- **Weighed.** An item is a report at a place, within a radius, and a time, within a span. It bears on a claim only as far as it may be about the claim's place and time, and reports that repeat one registration count once (tekmerion).
- **Acted on.** Each claim's act follows from declared worths, and the places worth looking at first are chosen together within one budget (tyche, on calx's knapsack).

The example is two of New York City's public records for the East Village and the Lower East Side: the health department's rodent inspections and 311's rodent complaints, April to June 2024. The inspector's channel, the acts' worths and the budget are the example's assumptions, and the page says so. None of it is advice to anyone.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-01-place.jpg"><img src="../assets/gallery/urban-evidence-01-place.jpg" alt="The East Village and the Lower East Side drawn as the page, its streets and building footprints in pale ink: 399 claims as discs, toned lavender where their evidence weighs against rats and rust where it weighs for them, outlined where nothing bears on them; inspections and complaints as small glyphs; beneath, a legend and a strip of the items along time; above, the sentence that every holding is what it was when taken, with 80 claims established, 3 refuted and 189 open."></a><br><i>The place is the page: 399 claims toned by the weight of their evidence, 1,566 reports at their places.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-02-claim.jpg"><img src="../assets/gallery/urban-evidence-02-claim.jpg" alt="A claim opened where it stands: established, from 50% to 100%, 33.7 decibans; seventeen items in thirteen independent groups, and the sentence that counted as seventeen independent reports they would have given 15.8 times as much; the ten items that weigh most, each with how far it is about the claim."></a><br><i>A claim opened: one household's repeated complaints count once, and the page says what counting them apart would have given.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-03-item.jpg"><img src="../assets/gallery/urban-evidence-03-item.jpg" alt="An inspection opened: failed for rat activity at 25 East 7 Street, good to 15 m, on 26 June 2024; who says it, with the inspector's channel declared and not counted; the file it rests on, intact with its custody unbroken; its standing, accepted, with a key to reject it; the one claim it bears on."></a><br><i>An item opened: who says it, what it rests on, and the claims it bears on.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-04-decide.jpg"><img src="../assets/gallery/urban-evidence-04-decide.jpg" alt="What to do: two acts with their worths if rats are there and if not, a survey of an area with what it finds and costs, a budget of ten; the 37 places worth surveying first ringed on the map, expected to improve what is done by 7.46, more than any other set within the budget."></a><br><i>What to do: 37 places worth looking at first, chosen together within one budget.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-05-close.jpg"><img src="../assets/gallery/urban-evidence-05-close.jpg" alt="Near at hand, the footprints of buildings and the rings of places worth surveying; an open claim opened, 26.8% after seven items that passed lots near it, each with its share of being about the claim."></a><br><i>Near at hand: an open claim, lowered by lots inspectors passed, each counted as far as it is about the claim.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-06-holdings.jpg"><img src="../assets/gallery/urban-evidence-06-holdings.jpg" alt="What is kept: two files, the inspections and the complaints, each with its SHA-256 and its chain of custody drawn handover by handover from NYC Open Data to the data library's cache to the analyst; intact; a place to drop a file and to hand one over."></a><br><i>The holdings: each file with its digest and its chain of custody, handover by handover.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-07-altered.jpg"><img src="../assets/gallery/urban-evidence-07-altered.jpg" alt="The complaints' file altered on disk and found: marked altered in rose, its digest no longer the one of its last handover, changed in the cache's custody; the sentence above that not all of it can be relied on, 1,461 of 1,566 items resting on what is sound."></a><br><i>A file altered on disk is found the next time it is used.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-08-weighed-again.jpg"><img src="../assets/gallery/urban-evidence-08-weighed-again.jpg" alt="The evidence weighed again without the altered file: 69 claims established where there were 80, and 40 places now worth surveying first, expected to improve what is done by 8.67."></a><br><i>Weighed again without it: fewer claims established, more places worth looking at.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-09-place-a-claim.jpg"><img src="../assets/gallery/urban-evidence-09-place-a-claim.jpg" alt="A claim of one's own placed by a click on a block: its words, a radius of 90 m, its month, its prior and the kinds of report that bear on it, with the archive's own terms filled in."></a><br><i>A claim of one's own, placed by a click with the archive's own terms.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-10-placed.jpg"><img src="../assets/gallery/urban-evidence-10-placed.jpg" alt="The claim placed and weighed: open, from 50% to 22.3%, nineteen items in nineteen groups, one failed inspection for it and many passed lots against it."></a><br><i>Placed, it is weighed at once.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-11-studio-map.jpg"><img src="../assets/gallery/urban-evidence-11-studio-map.jpg" alt="The Urban Studio's map with the claims weighed and decided as a layer of points coloured by their decibans; at the right the result of How the conclusions fared: on 227 claims looked at afterwards the archive's predictions score 0.234 by Brier's rule against the prior's 0.249, well calibrated in the middle and overconfident at the ends."></a><br><i>Held against the quarter after: better than the prior, calibrated in the middle and overconfident at the ends.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-evidence-12-night.jpg"><img src="../assets/gallery/urban-evidence-12-night.jpg" alt="The evidence by night, on an aubergine ground."></a><br><i>By night.</i></td>
</tr>
</table>

## 44. Population Dynamics

*Population dynamics* ([ADR 0124](../development/decisions/0124-population-dynamics.md)) is the Urban Studio's sixth plug-in: a place's people over half a century, cell by cell, read as a field that moves and grows.
- **The field.** GHS-POP R2023A's estimate at every fifth year from 1975, carried onto a 1 km grid in the place's UTM zone with nobody lost.
- **Its laws, a fluid's.** Growth, spread down the gradient, crowding and drift, learned by kinesis's balance laws from the years before those kept aside.
- **Judged twice** on the years kept aside: how many people there were, and where they went.
- **Run ahead,** with currents of people, and a new source placed by a click.

The examples are Melbourne and Lagos. Neither city's record holds a spread like heat's: a city's density is pinned by its buildings. The runs are what a law does if nothing else changes, not forecasts of the places.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-01-recorded.jpg"><img src="../assets/gallery/urban-population-01-recorded.jpg" alt="Melbourne's residential population in 2020 painted cell by cell on a 1 km grid, orchid from pale for few to deep violet for many on a logarithmic scale, the bay in a pale sea tone; beneath, a ribbon of twelve years from 1975 to 2030, the last two hollow as projections; beside it, everyone in the square over the years."></a><br><i>The field as the page: Melbourne's people in 2020, each km² by its tone, with a ribbon of years to play through.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-02-change.jpg"><img src="../assets/gallery/urban-population-02-change.jpg" alt="Melbourne's change from 2015 to 2020 on a diverging map, rust where people were gained, at the growing edges to the west, north and south-east, and lavender where they were lost."></a><br><i>The change since the year before: growth at the edges.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-03-a-cell.jpg"><img src="../assets/gallery/urban-population-03-a-cell.jpg" alt="A km² of Melbourne opened where it stands, 10 km east and 4 km north of the middle, with its people from 1975 to 2020 and the JRC's projection to 2030 as a small chart."></a><br><i>A km² opened where it stands, with its years.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-04-laws-error.jpg"><img src="../assets/gallery/urban-population-04-laws-error.jpg" alt="The laws learned of Melbourne on 1975–2010, ranked by where they place the change of 2015 and 2020: the record's modes first (+0.87), a rate per cell next, every law of a fluid near zero; the map shows the best forecast for 2020 less the record, lavender where it put too few and rust too many."></a><br><i>Laws judged on the years kept aside: where they place the people, and how many. The record's modes come first; the fluid laws barely beat uniform growth.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-05-law-currents.jpg"><img src="../assets/gallery/urban-population-05-law-currents.jpg" alt="The law of growth, spread and drift toward the centre, its currents as arrows over Melbourne's 2010 field, converging on the centre; its card says what it found, a drift of 2.1 m a year inward and a diffusion found negative and set aside, with its coefficients and their errors."></a><br><i>A law's currents of people, and what it found: no spread, a drift of 2 m a year inward.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-06-modes.jpg"><img src="../assets/gallery/urban-population-06-modes.jpg" alt="Melbourne's dynamic modes: their eigenvalues about the unit circle, and the second mode's map on a diverging scale, where the place changed apart from its first mode."></a><br><i>The record's modes, as fluid dynamics finds the structures of a flow.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-07-ahead.jpg"><img src="../assets/gallery/urban-population-07-ahead.jpg" alt="Melbourne run to 2050 under the law of spread and drift, its currents drawn, a new source of 2,000 people a year placed by a click in the north-east; the total under the law beside the recorded and the JRC's projection."></a><br><i>The years ahead under a law, with a new source placed by a click.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-08-lagos-ahead.jpg"><img src="../assets/gallery/urban-population-08-lagos-ahead.jpg" alt="Lagos run to 2050 under spread and drift: growth at 2.8% a year with no ceiling, the total running to 42.6 million, against the JRC's 15.4 million for 2030; the sea and lagoons left as ground."></a><br><i>Lagos under the same law: growth with no ceiling runs far past the JRC's projection, and the page says so.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-09-lagos-change.jpg"><img src="../assets/gallery/urban-population-09-lagos-change.jpg" alt="Lagos's change from 2015 to 2020, rust across the mainland and out along the coast and the lagoon's shores."></a><br><i>Lagos's change: 3.06 million people in 1975, 12.85 million in 2020.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-10-lagos-laws.jpg"><img src="../assets/gallery/urban-population-10-lagos-laws.jpg" alt="The laws learned of Lagos: only growth, spread and a drift along the settled landscape places the change better than uniform growth (+0.09), its drift outward from where people were in 1975; every law overshoots the total, Lagos's growth having slowed."></a><br><i>In Lagos only a drift outward along the settled landscape places the change better than uniform growth.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-11-studio-map.jpg"><img src="../assets/gallery/urban-population-11-studio-map.jpg" alt="The Urban Studio's map with the years ahead as a layer of points coloured by their people in 2050, and the run's words in the panel."></a><br><i>The years ahead as a table placed on the studio's map, for a board or the Workbench.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-population-12-night.jpg"><img src="../assets/gallery/urban-population-12-night.jpg" alt="The years ahead in Melbourne by night, the field reversed so that the most is the pale end, the arrows light."></a><br><i>By night.</i></td>
</tr>
</table>

## 45. Needs, Explored by Evolution

*Needs* ([ADR 0125](../development/decisions/0125-the-evolutionary-exploration-and-validation-of-needs.md)) is the Urban Studio's seventh plug-in: statements of need searched for by evolution and tested without the search deceiving itself.
- **A need is a gap judged by a standard**, stated in a small language: *need care for age >= 75 and tenure = renting by comparative need_assist higher*.
- **A population of statements evolves.** Generators make them without a language model (the language walked, subgroup discovery, a regression tree, the declared rules, where seeking is left unmet). Mutations and crossovers vary them. A person or a language model may propose them. Every stage's strategy is chosen on the loop.
- **Three parts of the areas.** Statements are judged on half of the areas; admitted when a quarter, consulted through a reusable holdout, agrees; and confirmed once each on the last quarter by an online procedure, each test sealed before it runs.

The example is the City of Melbourne at the 2021 Census: need for assistance, low income and unpaid care, by area, sex and age. What the search found, among others: those over 65 in areas of low household income need help at 53% against 1% (likely homes for the aged), young people around the universities mostly have incomes under $500 a week, and older people in settled areas give the most unpaid care.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-01-before.jpg"><img src="../assets/gallery/urban-needs-01-before.jpg" alt="The Needs view before a search: an empty field explained in words; beside it the loop of the search as a ring of seven stages, each with its strategy; beneath, the City of Melbourne's 353 areas in three tones, the half seen by the search, the quarter consulted through the holdout and the quarter kept aside, and the blocks with care floor space as small squares."></a><br><i>Before a search: the loop of seven stages, and the areas by the part of the data each lies in, decided by a keyed hash of its code.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-02-loop.jpg"><img src="../assets/gallery/urban-needs-02-loop.jpg" alt="The loop of the search with the stage Survive opened in place: chips for every strategy of survival (plus, generational, comma, replace-worst, aging, deterministic crowding, restricted tournament, clearing, NSGA-II, ALPS, niches), aging chosen and written under the stage on the ring."></a><br><i>A stage of the loop opened where it stands: every strategy of survival, aging chosen.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-03-field.jpg"><img src="../assets/gallery/urban-needs-03-field.jpg" alt="The field of statements after ten generations: every statement made as a faint dot, set by the people it concerns (logarithmic) and its gap in standard errors; the 37 needs kept drawn by domain (care rose, income blue, carer support olive), standard (circle comparative, square normative) and standing (double ring confirmed); the line from which statements are admitted; beneath, the needs kept by domain."></a><br><i>The field of statements: 537 judged in ten generations, 37 kept, the confirmed with double rings.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-04-opened.jpg"><img src="../assets/gallery/urban-needs-04-opened.jpg" alt="A need opened where it stands: need care for age over 45 in areas where at most 54% moved in a year, 11.6% needing help with self-care, mobility or communication against 0.4%; its tests in words (held on the areas seen, agreed by the holdout, stable in every resample, confirmed on the areas kept aside at p 1.7e-6 against a level of 1.4e-3; provision's effect not shown, the seeking model and the rules holding); its standing from the argument of its tests; the line of operators that made it drawn back through the field."></a><br><i>A need opened in place: its tests in words, its standing from their argument, and the line of operators that made it.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-05-map.jpg"><img src="../assets/gallery/urban-needs-05-map.jpg" alt="Where a need lies: the City of Melbourne's areas toned by the share of the opened statement's group that needs help, deep rose in a few areas in the north and the south, likely homes for the aged whose residents the census counts where the home is."></a><br><i>Where the need lies, area by area: a few areas carry most of it.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-06-ledger.jpg"><img src="../assets/gallery/urban-needs-06-ledger.jpg" alt="The ledger of confirmations under e-LOND at α = 0.05: each of the 55 statements admitted as a dot in the order admitted, the strength of its evidence on the areas kept aside against the step line of the level the rule spent on it, 28 above the line and confirmed; the journal's last seal; beneath, the generations, each with the archive's size, the best gap and who made its children (generators, mutations, crossovers)."></a><br><i>The ledger of confirmations against the online rule's levels, each test sealed before it ran; and the generations.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-07-own.jpg"><img src="../assets/gallery/urban-needs-07-own.jpg" alt="Statements of one's own: three lines read against the data, two read and one refused because income is not an attribute groups may be stated in; the two tested on the areas the search sees (75% of women aged 85 and over need help against 1.3% of others); added to the next generations as a person's proposals."></a><br><i>One's own statements read, refused with the reason or tested, and added to the next generations.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-08-model.jpg"><img src="../assets/gallery/urban-needs-08-model.jpg" alt="A language model's proposals: Claude Opus 5.5 asked for statements about older people, carers and young people on low incomes, shown the language, the vocabulary and the population's best scored on the areas the search sees, never a validation or a confirmation; each statement read by the engine and marked, with the model's reason beside it; each a proposal of grade C."></a><br><i>A language model proposes, the engine reads: each statement a proposal of grade C, never repaired.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-09-night.jpg"><img src="../assets/gallery/urban-needs-09-night.jpg" alt="The Needs view by night: the head with the search's state and the proposals waiting, the panel of statements, the field and the loop on a dark ground."></a><br><i>By night.</i></td>
</tr>
</table>

### 45.1 Needs Read Under Their Terms, and a Model in Every Part

[ADR 0126](../development/decisions/0126-needs-read-under-their-terms-and-a-model-in-every-part.md) reads every statement under the readings of its open terms that the data declare, on tekmerion's new `construal`.
- **The terms.** An income line ($400, $500, $650, $800 a week) and a reference group (the rest of the frame, or everyone), each reading with its source.
- **Classes and pivots.** A statement is clear, arguable or untenable under them, with what it turns on.
- **Graphs and rivals.** Causal support is read under each declared graph. Rival explanations are assessed within their strata: people outside private dwellings, areas of renters.
- **A model in every part.** It seeds, varies, joins and refines statements as the search asks, interprets a statement in words, and proposes graphs and rivals. Every contribution is of grade C, shown as proposed, apart from the record's.

On the City of Melbourne: the search keeps 36 needs and confirms 27, sixteen variants of one need under another income line superseded. The care needs of those 85 and over are clear under every reading, and the share of people outside private dwellings does not explain them away. With Claude in four roles, 33 of its statements entered the search, 21 with the members they came from.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-10-readings.jpg"><img src="../assets/gallery/urban-needs-10-readings.jpg" alt="A need opened with its readings: need income for women by comparative low income, read under four income lines ($400, $500, $650, $800 a week) and two references (the rest, everyone) as a grid of eight cells, each a tick, the stated cell ringed; clear under all eight; no single reading changed overturns it; its rivals (people in non-private dwellings, an area of renters) do not explain it, 99% and 101% of the gap left within their strata."></a><br><i>A need read under every reading of its open terms: the grid of its interpretations, the stated one ringed, and its rivals.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-11-interpreted.jpg"><img src="../assets/gallery/urban-needs-11-interpreted.jpg" alt="The same need interpreted by a language model: below its rivals, among them the model's own (age, area, household income, social housing, renting) in italic violet, each marked proposed by a model, a dashed box with the model's words, grade C: women have greater income need than others, and with no comparison group named the comparison is with everyone in the frame; five other readings and five rivals proposed, none refused, shown as proposed above."></a><br><i>A model interprets: its words, its readings and rivals, each checked, of grade C and shown as proposed.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-12-terms.jpg"><img src="../assets/gallery/urban-needs-12-terms.jpg" alt="How statements are read: the open terms the data declare (the income line with its four readings, the reference with two), each reading with its source, the analyst's; the causal graphs (the declared one, and social housing confounds); the rivals with their strata (people in non-private dwellings under a tenth, to three tenths, more; an area of renters)."></a><br><i>How statements are read: the open terms the data declare, each reading with its source, the graphs and the rivals.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-13-roles.jpg"><img src="../assets/gallery/urban-needs-13-roles.jpg" alt="The loop's first stage, Generate, opened: the seven generators, and a language model asked between steps, in four roles each on (seed, mutate, cross, reflect), each given its share of the budget by how its proposals have fared, eight statements asked for each step; on the ring, Generate reads all seven and a model."></a><br><i>A language model in four roles, its share of each step's budget following how its proposals fared.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-14-structure.jpg"><img src="../assets/gallery/urban-needs-14-structure.jpg" alt="What a model proposed: three causal graphs over the data's columns (age confounds provision, need drives provision, area and institutional living), one refused because its arrows made a cycle, and rivals (age, social housing, area, household income, renting), each marked proposed beside the record's declarations; each proposal with who made it and when, to be set aside."></a><br><i>A model proposes causal structure: graphs over the data's columns, one refused for a cycle, and rivals, all shown as proposed.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-15-model-run.jpg"><img src="../assets/gallery/urban-needs-15-model-run.jpg" alt="A need the model made by reflecting on a kept one, after twenty generations with the model in four roles: carer support for women over 45 in settled areas, 16.9% giving unpaid care against 5.1%, confirmed on the areas kept aside; clear under its readings; its line drawn back through the field to the member it refined, the operator labelled model:reflect."></a><br><i>A need a model made by refining a kept one, confirmed, its line drawn back to the member it came from.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-needs-16-care-readings.jpg"><img src="../assets/gallery/urban-needs-16-care-readings.jpg" alt="A care need read under the record's readings and a model's: clear under the two admissible references, the model's comparison with men dashed; provision under five causal graphs, failing under the record's two and two of the model's, holding only under the model's area and institutional living, so untenable over the record's; its rivals, the model's in italic, one of which would explain it away as proposed, while its standing, from the record's argument alone, stands."></a><br><i>The record's readings and a model's side by side: a model's rival that would explain the gap away qualifies the need, and never defeats it.</i></td>
</tr>
</table>

## 46. Cities Across Scales

*Cities across scales* ([ADR 0128](../development/decisions/0128-indexes-and-cities-across-scales.md)) is the Urban Studio's eighth plug-in: a city's indexes at every scale at once, and models of them.
- **The indexes of cities.** The urban-science domain's catalogue names 1,536 indexes, quantitative and qualitative, drawn from a keyword atlas of urban science and urban economics, each with how it is carried from one scale to the next. It was drafted by a language model and is unchecked.
- **At every level by the model's own operators.** A ratio is the ratio of the sums at every level, never a mean of the blocks' ratios; an index among the blocks beneath (a dissimilarity, a Gini coefficient) is recomputed from them.
- **What a record does not hold** is estimated where an estimator has shown it can, and declared where it cannot. The census withheld 30% of Melbourne's floor space; each withheld cell is bounded by the census and estimated by a dasymetric carriage.

The example is Melbourne's 603 CLUE blocks within 13 small areas, 2002–2024. Growth comes in buildings: the 5% of blocks that gained most took 70% of the homes added in 2016–2024, which a model of shares cannot place among blocks, though it places part of it among areas.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-scales-01-blocks.jpg"><img src="../assets/gallery/urban-scales-01-blocks.jpg" alt="Melbourne's 603 CLUE blocks drawn as they lie, toned by their floor vacancy rate in 2024 on a lilac scale, blocks with no value hatched; beside them the twelve indexes the records give, the chosen one's place in the catalogue and how it is carried up the levels, the city's rate of 6.3%, and a chart of the city and its thirteen areas over the census years."></a><br><i>The blocks toned by their floor vacancy rate in 2024, read at each block: the city's 6.3% is the ratio of its sums.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-scales-02-areas.jpg"><img src="../assets/gallery/urban-scales-02-areas.jpg" alt="The same blocks toned by their area's land-use mix in 2024, each of the thirteen small areas named at its middle: the CBD, Docklands and Southbank deepest, the industrial west palest; the index is the entropy of the occupied floor's uses over its largest value, recomputed at each level, the city's 0.71."></a><br><i>Read at the area: each block carries its area's land-use mix, the areas named.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/urban-scales-03-model.jpg"><img src="../assets/gallery/urban-scales-03-model.jpg" alt="The vacancy cycle drawn as three bands, the city at the top, the areas, the blocks: the city's occupied floor a triangle (a driver), the areas' stock and rents discs (states), derived quantities diamonds with their operators; arrows up for sums, dashed arrows down for a parent's value; the rents ringed in red as what the records do not hold, to be declared at each of the thirteen areas; its two laws listed beneath, and its four unknowns with their bounds."></a><br><i>A model across scales as its levels: sums up, a parent's value down, and the rents no record holds ringed, to be declared.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/urban-scales-04-catalogue.jpg"><img src="../assets/gallery/urban-scales-04-catalogue.jpg" alt="The catalogue of 1,536 indexes with its counts by class, by how each is carried up the levels, by how estimable it is and by its role in a model; searched for trust, the indexes of trust listed, one opened in place with its definition, source, where the atlas names it, how it may be estimated where it is not observed, and the law that moves it in a model."></a><br><i>The catalogue searched and an index opened in place: its definition, source, estimation and law.</i></td>
</tr>
</table>

## 47. Lifelines and Evacuation

*Lifelines and evacuation* ([ADR 0129](../development/decisions/0129-risk-management-urban-risk-and-disaster-risk.md)) reads a place's risks through its roads, its people and its money, on three new domains: risk management, urban risk management and disaster risk. It is a plug-in of the Urban Science Workbench (lens Risk) and of the Urban Studio.
- **Which roads matter.** A city's road links are the components of a system whose service is reaching care. A flood map closes or slows each by its deepest water (cars stop in 30 cm), and the maps at return periods are the scenarios. Each link's risk is what the floods cost through it; its criticality, what losing it would add.
- **Walking out.** The people of a hazard's zone walk to the refuges and the dry ground. A bound by flows over time says the most any routing could bring to safety by every minute, and the crowd is simulated as kinematic waves on the ways. The tall buildings that would serve best as refuges are chosen with a bound on the best.
- **Who pays.** A city's modelled flood losses are met by layers of a budget, a credit and insurance, each costed a year and in the year of a rare flood.

The examples are Freetown, with its Flood Risk Assessment's river floods and modelled events, and Miyako, Iwate, with the assumed tsunami and flood and the designated evacuation sites that Japan's authorities publish. Every speed, departure and cost is a declaration, and what is shown is an illustration, not an official plan.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/risk-lifelines-01-freetown-roads.jpg"><img src="../assets/gallery/risk-lifelines-01-freetown-roads.jpg" alt="Freetown seen from above the hills at dusk tones of plum, its road links drawn on the ground; the card ranks the links by what the river floods cost through each and lists the seven scenarios, from the undisturbed year to the 1-in-1,500-year flood, with the weight each stands for, the links it closes and the people it cuts off from care."></a><br><i>Freetown's road links ranked under its six river floods: what each flood closes and whom it cuts off from care.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/risk-lifelines-05-freetown-risk-close.jpg"><img src="../assets/gallery/risk-lifelines-05-freetown-risk-close.jpg" alt="A close view of Freetown's centre with the river flood's water in pale green among the buildings; the road link of greatest risk drawn in light gold where it crosses the flood, and the card with the expected loss of access over the year's largest flood."></a><br><i>The link of greatest risk, where the floods cost most: protecting it alone would remove 15% of the expected loss of access.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/risk-lifelines-06-freetown-criticality-close.jpg"><img src="../assets/gallery/risk-lifelines-06-freetown-criticality-close.jpg" alt="Freetown's dense hillside streets, the links coloured by what losing each would add: a long road in pale gold across the picture, far from any flood water, the city's single point of failure."></a><br><i>Coloured by what losing each would add: the most critical links lie where no flood reaches, with no other way to care beyond them.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/risk-lifelines-02-financing.jpg"><img src="../assets/gallery/risk-lifelines-02-financing.jpg" alt="Freetown from above with the roads' card at the left and, at the right, the tool's answer: four strategies of financing, from nothing arranged to a contingency budget, a contingent credit and insurance, each costed a year and in the year of the 1-in-100-year flood, with a chart of their expected cost, the cheapest tower and a parametric cover refused."></a><br><i>How the city might meet its flood losses: layers of a budget, a credit and insurance, on the assessment's 1,943 modelled events; every cost declared.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/risk-lifelines-03-miyako-evacuation.jpg"><img src="../assets/gallery/risk-lifelines-03-miyako-evacuation.jpg" alt="Miyako, Iwate, on its bay, with the assumed tsunami's zone pale on the ground along the river and the harbour; the card gives the people within the zone, who can walk to safety within 30 minutes, the bounds with everyone leaving at once and leaving as people did in 2011, the simulated crowd, and a chart of the four curves over an hour."></a><br><i>Miyako's people walking out of the assumed tsunami's reach: of the 18,566 in the zone, every one could be out leaving at once; leaving as in 2011, at most 15,907 (86%) by 30 minutes however they are routed, and the simulated crowd 15,043.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/risk-lifelines-04-miyako-ten-minutes.jpg"><img src="../assets/gallery/risk-lifelines-04-miyako-ten-minutes.jpg" alt="Miyako's centre by the bay nine minutes after the warning, the bridge over the river in the middle: the crowd's density on the ways, brightest where people gather towards the refuges and the ground outside the zone, those who cannot walk out in time in red."></a><br><i>Nine minutes after the warning, closer on the centre by the bay: the crowd on the ways, played with the clock.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/risk-studio-01-miyako-map.jpg"><img src="../assets/gallery/risk-studio-01-miyako-map.jpg" alt="The Urban Studio's project Miyako: walking out of the tsunami: the designated refuges as green points and the places where people cannot walk to safety within 30 minutes as violet discs sized by people; at the right the step's note, its numbers and its credits."></a><br><i>The same question as a project's step in the Urban Studio: the designated refuges, and where people cannot walk out in time at 0.62 m/s.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/risk-studio-02-miyako-curves.jpg"><img src="../assets/gallery/risk-studio-02-miyako-curves.jpg" alt="A chart of the people safe by each minute after the warning in Miyako, rising from none at three minutes to about 17,000 at an hour, with the step's note at the right."></a><br><i>People safe by each minute, the simulated crowd, leaving as in 2011.</i></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/risk-studio-03-freetown-roads.jpg"><img src="../assets/gallery/risk-studio-03-freetown-roads.jpg" alt="The Urban Studio's project Freetown: roads, floods and losses: the road links placed at their middles as discs, toned by their risk and sized by their criticality; at the right the note with the people about the place, the links the worst flood closes, the expected loss and the links of greatest risk and criticality."></a><br><i>Freetown's road links placed on the studio's map, toned by risk and sized by criticality.</i></td>
<td width="50%" valign="top"><a href="../assets/gallery/risk-studio-04-freetown-financing.jpg"><img src="../assets/gallery/risk-studio-04-freetown-financing.jpg" alt="The road links as a table with their length, risk, criticality and deepest water, and at the right the financing step's note: the modelled events' average cost a year, the cheapest tower and the parametric cover refused."></a><br><i>The road links as a table, and the financing step's answer beside it.</i></td>
</tr>
</table>

### 47.1 What Floods Cost Buildings and Households

Three tools were added on 22 November 2026 ([ADR 0149](../development/decisions/0149-vulnerability-fragility-and-the-library-as-a-credal-set.md), [ADR 0150](../development/decisions/0150-household-well-being-losses.md)):
- **Damage under every function.** Freetown's 153,435 buildings, valued as its flood assessment valued them, meet its river floods. Which damage function holds is not known, so every model of the JRC's global depth–damage curves for three regions is applied, and the loss is a range.
- **A fragility learnt from an event.** An invented survey after an earthquake fits each damage state's fragility, and updates one held before.
- **Households' well-being.** After *Unbreakable*, an invented city's households lose assets, income and transfers and rebuild from what they would have consumed. Each measure is judged twice: by the asset losses and by the well-being losses it avoids.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-fragility-01-curves.jpg"><img src="../assets/gallery/city-fragility-01-curves.jpg" alt="Four rising curves of the probability of reaching or exceeding each damage state against peak ground acceleration from 0 to 1.8 g: slight steepest, then moderate, extensive and complete. At the right the note: the fragility held before predicted 229 houses at or beyond slight, the survey found 307 (z = 8.6)." width="100%"></a><br><sub><b>Each state's fragility, updated.</b> The posterior mean of each curve after 500 houses were surveyed; the earlier curve, declared as if from analysis, predicted too little damage at every state.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-fragility-02-back-test.jpg"><img src="../assets/gallery/city-fragility-02-back-test.jpg" alt="A table of four damage states with the houses observed at or beyond each, the number the earlier fragility expected, and z: slight 307 against 228.8, moderate 169 against 102.6, extensive 66 against 35.1, complete 18 against 9.0." width="100%"></a><br><sub><b>What was held before, against what was found.</b> z from 3.1 to 8.6: the houses were weaker than the curve held before said.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-damage-01-freetown-map.jpg"><img src="../assets/gallery/city-damage-01-freetown-map.jpg" alt="Dots on a pale ground within a dashed square, the cells of 0.0025 degrees where Freetown's buildings are reached by a river flood, toned by the greatest average annual loss over the nine models (5 to 205 thousand dollars) and sized by the value of their buildings." width="100%"></a><br><sub><b>Where the losses fall.</b> Each cell's average annual loss under the model that gives it most, along the valleys that flood.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-damage-02-models.jpg"><img src="../assets/gallery/city-damage-02-models.jpg" alt="Bars for nine models in descending order: C&S America +σ about 11.8 million dollars a year, Asia +σ 10.2, C&S America 9.7, C&S America −σ 7.5, Asia 6.9, Africa +σ 6.7, Africa 5.5, Africa −σ 4.2, Asia −σ 3.5. At the right the note with the range, the envelope, the 1-in-100-year flood between 76.8 and 258.9 million, and the assessment's own 0.81 million beside it." width="100%"></a><br><sub><b>Nine models, one range.</b> $3.5 m to $11.8 m a year; the assessment's own $0.81 m comes from its event set and functions, and the maps read every place at its T-year depth at once.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-wellbeing-01-income-groups.jpg"><img src="../assets/gallery/city-wellbeing-01-income-groups.jpg" alt="Grouped bars for five income groups, violet for their share of asset losses and rose for their share of well-being losses: the poorest fifth 0.22 and 0.67, the second 0.26 and 0.29, the richest 0.34 and 0.01, the fourth 0.14 and 0.02, the middle 0.04 and 0.01." width="100%"></a><br><sub><b>Who bears the losses.</b> The poorest fifth bear 22% of the asset losses and 67% of the well-being losses; the richest, 34% and 1%.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-wellbeing-02-measures.jpg"><img src="../assets/gallery/city-wellbeing-02-measures.jpg" alt="Grouped bars for six measures, violet for assets saved and rose for well-being saved a year: stronger homes with a small violet bar and a rose one near 7.9 million, early warning 6.3 million, support scaled up 5.6 million with no assets saved, savings groups 1.9 million, the embankment with the tallest violet bar and a small rose one, rebuilding in two years almost nothing." width="100%"></a><br><sub><b>Each measure judged twice.</b> The embankment for the waterfront saves the most assets and ranks fifth of six by well-being; strengthening the riverside's homes ranks first.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-wellbeing-03-districts.jpg"><img src="../assets/gallery/city-wellbeing-03-districts.jpg" alt="A table of three districts: the informal riverside, 21,000 people, 45.5% of asset losses and 91.4% of well-being losses, resilience 0.041, 236 people a year pushed below the poverty line; the uplands, 67,000 people, 12.7% and 6.5%, resilience 0.163; the waterfront, 12,000 people, 41.8% and 2.1%, resilience 1.684." width="100%"></a><br><sub><b>Districts read both ways.</b> The waterfront loses almost as many assets as the riverside; the riverside loses forty-four times as much well-being.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 48. From Evidence to Action

*From evidence to action* ([ADR 0131](../development/decisions/0131-an-engagement-with-a-city.md)) keeps an engagement with a city as a trajectory, on kybernesis's record. The engagement's turns run across, the blocks of the loop down, and each entry says how it came to be: computed by a method, observed, entered by a person, amended, accepted, held, proposed or stale. The world is never in the record. A block opens where it stands.

The example is Freetown learning from Miyako how to leave a hazard's reach in time. The evidence is the walking tool's, from public data. The standard, the laws and the readings are declared for the example, and nothing is an official plan of either city.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/engagement-01-evaluation.jpg"><img src="../assets/gallery/engagement-01-evaluation.jpg" alt="The Urban Studio's view Evidence to action: the trajectory as a lattice, turn 0 filled from Constitution to Decision, each cell a mark and a word (entered, observed, computed, the world), and the Evaluation block opened beside it: Freetown's need that too few could be safe by the warning is arguable, holding when leaving is read as in 2011 (88.7% to 92.1% against a standard of 95% declared for the example) and failing when people leave at once; it turns on leaving. Beneath it, the asset that most could reach a refuge or dry ground stands clear." width="100%"></a><br><sub><b>A need read under every reading.</b> Freetown's need to bring more people out in time holds if people leave as observed in 2011, and fails if they leave at once. So it stands arguable, and turns on how leaving is read.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/engagement-02-estimation.jpg"><img src="../assets/gallery/engagement-02-estimation.jpg" alt="The Estimation block opened: what the evidence allows for each quantity of each place, kept apart by place: the share of Miyako's people safe by the warning, between the simulated crowd and the bound, 79.7% to 85.3% leaving as in 2011 and 100% leaving at once, each from one item of the evacuation tool, drawn as intervals on a small scale; Freetown's beneath." width="100%"></a><br><sub><b>What the evidence allows.</b> Each quantity of each place is kept apart, never mixed, under each combination of readings. Miyako, leaving as in 2011: between 79.7%, the simulated crowd, and 85.3%, the bound no routing can pass.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/engagement-03-branch.jpg"><img src="../assets/gallery/engagement-03-branch.jpg" alt="A branch named standard-85 drawn parting from the main line at turn 1; turn 0's cells marked inherited, turn 1's computed on the branch; its Evaluation opened: under an analyst's standard of 85% for comparison, Freetown's need is untenable, failing under both readings of leaving, and it turns on no term." width="100%"></a><br><sub><b>A branch.</b> Under another standard (85%, an analyst's, for comparison) the need is untenable under every reading. The branch inherits turn 0 as the main line stood, and leaves the main line untouched.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/engagement-04-transfer.jpg"><img src="../assets/gallery/engagement-04-transfer.jpg" alt="The view Transfer: Miyako at the left, Freetown at the right, three support factors as planks between them: refuges within reach laid (clear, computed), a warning longer than the walk half laid (arguable, 0.4 to 1), people leave when warned half laid (arguable, 0.5 to 0.5) and marked sufficient; above, it will work here stands arguable, probability 0.5 to 0.8; beneath, each reading open." width="100%"></a><br><sub><b>A practice carried by a lens.</b> Leaving at once, carried from Miyako to Freetown, stands arguable: probability 0.5 to 0.8 that the mechanisms agree where Freetown is believed to be. Whether people leave when warned is the factor on which it turns, and so what a deep dive should study first.</sub></td>
</tr>
</table>

## 49. Multilateral Phronimos

Multilateral Phronimos ([ADR 0132](../development/decisions/0132-diplomacy-and-multilateral-phronimos.md)) keeps an undertaking among parties of every kind, and its partnership, as a record read on a date, on the diplomacy domain. The undertaking is drawn as a round with no head. A partnership's benefit is read party by party, under each party's own criteria. A decision is a record with its authority, evidence, those affected and venues. What the record does not observe is marked as such, never drawn as nothing.

Two records: the Arda Basin Partnership, every party, figure, decision and vote invented and said to be; and the Migration Multi-Partner Trust Fund, as its publisher records it in IATI (ODC-PDDL).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-01-round.jpg"><img src="../assets/gallery/multilateral-01-round.jpg" alt="Multilateral Phronimos's round: the twelve participants of an invented basin partnership on a ring with no head, grouped by kind, each a glyph and its name along the radius; threads of five layers across the ring, each an ink and a dash; the Basin Commission and the partnership's secretariat each ringed twice; the key beneath giving each layer's pairs present, absent and not observed." width="100%"></a><br><sub><b>The undertaking as a round with no head.</b> Twelve invented participants, their relations as threads in five layers. The commission and the secretariat are ringed twice: without either, the relations of authority fall apart. The key says, for each layer, how many pairs the record knows present, absent or not at all.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-02-seat.jpg"><img src="../assets/gallery/multilateral-02-seat.jpg" alt="The round read from the delta fishers' seat: beside every other seat, for each layer, a dot, a cross or a broken ring; the fishers' card at the right: a community holding no authority, affected by two decisions, with no route of challenge to the first's venue, and its benefit untenable." width="100%"></a><br><sub><b>Read from a seat.</b> From the fishers', every other pair is marked for each layer: absent where the record or a design of observation says so, a broken ring where it is not observed, never nothing. Their card: no authority, affected by two decisions, no route to contest the first.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-03-knot.jpg"><img src="../assets/gallery/multilateral-03-knot.jpg" alt="The round of the invented basin partnership read on 2024-09-02, with a card at the right: 2024-09-02, decision d2, the delta's dredging deferred; the round is read on that date, what held then drawn and what had ended or had not begun left out." width="100%"></a><br><sub><b>A knot opened.</b> A change on the strands opens where it stands and moves the date to it. On 2024-09-02 the dredging of the delta was deferred, and the round is read as it stood that day.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-04-partnership.jpg"><img src="../assets/gallery/multilateral-04-partnership.jpg" alt="The partnership view: the question whether the partnership benefits every party, judged by a standing and a probability, answered It does not, at Porthaven, probability 0.1587; the commitments with their SMART screens, progress bars and states; beneath, each party's benefit as a card with its criteria." width="100%"></a><br><sub><b>Mutual benefit, party by party.</b> By the declared standard the partnership does not benefit every party: Porthaven asks 75 bathing days, and the evidence leaves it open (P = 0.16). The four commitments each carry their screen, their progress and their state in a glyph and a word.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-05-commitment.jpg"><img src="../assets/gallery/multilateral-05-commitment.jpg" alt="A commitment opened: the delta's channels dredged for the fishers' boats, unreported; its screen criterion by criterion, specific held, measurable failed (no indicator), achievable undecided (no one has judged it), resource-based failed, time-bound held; nothing reported, so unreported and not failed." width="100%"></a><br><sub><b>A commitment opened.</b> The dredging names no indicator and no secured resource, and no one has judged whether it is achievable. Nothing is reported, so it stands unreported, not failed.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-06-benefits.jpg"><img src="../assets/gallery/multilateral-06-benefits.jpg" alt="Each party's benefit as a card: the delta fishers' association opened, untenable with probability 0, its criterion a catch of 500 read as a catch to live on, against 410 [360, 450] at the delta's market; the Midriver State's cost not observed; two parties with no criterion declared; beneath, what was given by party, kind and unit, and the sign resource fragility with its reasons." width="100%"></a><br><sub><b>Each party by its own criteria.</b> The fishers ask a catch of 500, "a catch to live on"; the market's book allows 410 [360, 450], so their benefit is untenable. Where a value is not observed, or no criterion is declared, the benefit stays undecided. Beneath, the sign of resource fragility: one party gives the whole of a kind of support.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-08-governance.jpg"><img src="../assets/gallery/multilateral-08-governance.jpg" alt="The governance view: three decisions as records with who decided, what they rest on, whom they affect and where they may be contested, each with the diagnostics that name it; at the right the arrangement's other diagnostics grouped as succession, concentration and what is not observed." width="100%"></a><br><sub><b>Decisions as records.</b> The model's run was entered as a decision: no authority recorded, no venue, and its own output counted twice. At the right, the arrangement's other diagnostics, grouped as the monograph names its failures.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-09-council.jpg"><img src="../assets/gallery/multilateral-09-council.jpg" alt="The Security Council's rule by Article 27(3), quoted with its reading, and its a priori power: the five permanent members as one row of five alike, a veto each, Penrose 0.052, Banzhaf 0.17, Shapley–Shubik 0.2; the ten elected members as one row, 0.0051, 0.017, 0.0019; the body can act on 2.59% of coalitions." width="100%"></a><br><sub><b>A rule's power, the rule's alone.</b> The Security Council by Article 27(3): a permanent member is pivotal in a fifth of all orders, an elected one in 0.19%. Members alike are drawn once. The page says what practice reads otherwise (an abstention is no veto).</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-10-negotiation.jpg"><img src="../assets/gallery/multilateral-10-negotiation.jpg" alt="The negotiation view: fourteen members of an invented assembly on one line from their votes, names above and below without meeting, the anchor marked; beneath, a bargaining problem between the upstream states and the delta, its frontier with the Nash, Kalai–Smorodinsky and egalitarian solutions and the ideal point." width="100%"></a><br><sub><b>Where members stand, and a bargain.</b> Fourteen invented members placed on a line from 36 votes, the line classifying 94% of them. Beneath, Nash's and the egalitarian solution coincide at (6, 6), while Kalai and Smorodinsky's lies on the line to the ideal point.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-12-migration.jpg"><img src="../assets/gallery/multilateral-12-migration.jpg" alt="The Migration Multi-Partner Trust Fund as IATI records it: 56 participants on the round (the fund, 13 organisations, 27 states and 15 joint programmes), the fund at the top ringed twice; the card at the right with the counts by kind, each layer's pairs, the diagnostics, the source with its licence, and what the publication leaves out." width="100%"></a><br><sub><b>The Migration MPTF, from open data.</b> Fourteen contributors, the administrative agent, twelve UN organisations, fifteen joint programmes and the countries they serve. Its authority runs through the fund alone. The card says what the publication leaves out: governance and results.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-13-migration-commitments.jpg"><img src="../assets/gallery/multilateral-13-migration-commitments.jpg" alt="The Migration MPTF's partnership view: the question whether it benefits every party answered not decided, the administrative agent having declared no criterion of its benefit; fifteen joint programmes as commitments due 2026-12-31, each screened with measurable failed and achievable undecided, each with no indicator and unreported." width="100%"></a><br><sub><b>Fifteen programmes, no indicator.</b> Each of the fund's joint programmes is screened as a commitment due at the end of 2026. None names an indicator, so no one can tell its progress, and each stands unreported. Whether the fund benefits every party is not decided: no party has declared a criterion.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-14-night.jpg"><img src="../assets/gallery/multilateral-14-night.jpg" alt="The Migration MPTF's round by night: 56 participants on a plum ground, 87 ties of five kinds drawn whenever they held, the fund ringed at the top; the card at the right with who takes part, what the record knows of each layer, what it shows, where it comes from and what it leaves out." width="100%"></a><br><sub><b>By night.</b> The same round on its plum night: 87 ties of five kinds among 56 participants, every tie whenever it held. The card says where the record comes from and what it leaves out.</sub></td>
</tr>
</table>

### 49.1 The Affairs of an Undertaking

The affairs by which an undertaking changes ([ADR 0134](../development/decisions/0134-the-affairs-of-an-undertaking.md)), each on the diplomacy domain's module of its name and drawn where its subject is: a question decided under a rule as its instrument states it, the talks' zone of agreement draft by draft, events as the reports they rest on, mandates in time, review cycles, and the institutions the parties belong to. Every party, rule, vote, report and figure is the invented Arda Basin Partnership's.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-16-question.jpg"><img src="../assets/gallery/multilateral-16-question.jpg" alt="A question decided under the Steering Committee's rule: five seats on a half circle, each named and marked by its act (three yes, the Delta Union no, the bank abstaining and ringed as decisive); beside it the verdict 'turns on the readings', the clauses (three members reached, sixty per cent of the votes cast reached, the Bank not concurring under the stated reading), the two readings of 'concurrence of the Bank' with what each gives, and the body's record recorded as adopted, which only some readings carry." width="100%"></a><br><sub><b>A question under a rule.</b> The first tranche had three votes and 75% of the votes cast, and the Bank abstained. Whether an abstention is "the concurrence of the Bank" is open: under the words alone the decision fails, under the secretariat's practice it passes. The body recorded it adopted, which only one reading carries.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-19-talks.jpg"><img src="../assets/gallery/multilateral-19-talks.jpg" alt="The dry-season talks: a field of 25 packages, the Delta Union's share of the dry-season flow across and the Upland Republic's payment down; one cell, 40% and US$5 m, toned and marked arguable; four drafts as frames closing on the field, the last solid; beneath, the drafts in order, the second chair's draft emptying the zone, the final text reopening the payment of US$5 m." width="100%"></a><br><sub><b>The zone of agreement, draft by draft.</b> Of 25 packages only one can be agreed, and only arguably: the Delta parliament asks a share of 38% to 42%, and 40% falls inside. The second chair's draft brackets it out and the zone empties. The final text reopens it.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-15-events.jpg"><img src="../assets/gallery/multilateral-15-events.jpg" alt="What passed between the Delta Union and the Upland Republic, month by month: cooperation rising and conflict falling from an axis, each class by its ink; dashed ghosts where the reports would count more, one around May 2024 reaching 13 reports where the events are two; beneath, the overstatement of 2.91 million, the two coincident records kept apart, and the signs." width="100%"></a><br><sub><b>Events, each origin counted once.</b> In May 2024 twelve outlets carried one wire. Counted as reports there would be thirteen events; there are two records, possibly one event, kept apart. Counting the reports as independent would overstate the wire 2.9 million times.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-17-mandates.jpg"><img src="../assets/gallery/multilateral-17-mandates.jpg" alt="Mandates as lanes in time: the monitoring of water quality, resourced, renewed by the monitoring with the sediment (dashed, unresourced, its next review a diamond), and a flood warning open-ended with an arrow; a line at the date read; beneath, the signs: unresourced, creep, never reviewed, open-ended, authority (the fishers hold none) and an overlap on water quality." width="100%"></a><br><sub><b>Mandates in time.</b> The monitoring was renewed with the sediment added and no resources: creep. The flood warning was asked by the fishers, who hold no authority recorded, and overlaps the monitoring on water quality.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-18-reviews.jpg"><img src="../assets/gallery/multilateral-18-reviews.jpg" alt="Two review cycles as columns, each recommendation a row with its theme, who recommended it to whom, and its state in a glyph and a word: releases implemented but only claimed, threaded to its repetition in 2025; abstraction contested; tariffs implemented and evidenced; dialogue and data between two cities; beneath, the measures and the signs." width="100%"></a><br><sub><b>Review cycles.</b> The Upland Republic says it publishes the releases; only it says so, and the Delta recommends it again. The fishers contest the Delta's account of its abstraction. Two cities recommend each other only mildly.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/multilateral-20-institutions.jpg"><img src="../assets/gallery/multilateral-20-institutions.jpg" alt="The institutions view: the lattice of memberships, each node a group of parties with every institution they share, institutions named where they first apply and parties where they first belong; the regularities in words beneath; each issue's complex (nested, overlapping) with the parties that can choose a forum; reciprocity over 91, 365 and 730 days, the pairs' imbalance above the group's." width="100%"></a><br><sub><b>Institutions and reciprocity.</b> The lattice of memberships, and its regularities stated once. The accord and the economic community overlap on water since the Delta left. What the parties gave balances for the group over two years (0.18) but seldom pair by pair (0.64): diffuse reciprocity.</sub></td>
</tr>
</table>

## 50. Allocation and Justice

*Allocation and justice* ([ADR 0136](../development/decisions/0136-allocation-under-scarcity.md)), a plug-in of the Urban Studio on the allocation domain, says who is served first, what each receives and how much, and by what procedure, when there is not enough. A round is drawn as a channel: each declared stage is a sluice letting water off to the plots it serves, and the plots stand in the order the round reached them. Beneath it, the rounds it could have been, ordered by dominance under the case's principles and never summed; its sealed record; and, for a participatory budget, the voters left with nothing in each neighbourhood under each rule. Every amount, claim and band in the examples is declared and illustrative; the data are real.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/allocation-01-channel.jpg"><img src="../assets/gallery/allocation-01-channel.jpg" alt="The view Allocation on England's districts: the case chosen among three, the sum of £1,000 m, a declared £80 for each income-deprived person, claims rationed proportionally, and the two stages listed with their principles and who declared them. Beneath, the channel narrows at two sluices, claims (gave £850 m) and points (gave £150 m), and the plots stand in the order reached: Birmingham (£31.8 m), Manchester, Leeds, Bradford, Liverpool and on, each filled by stage, the 275 others gathered last with a break. Beneath that, the rounds it could have been: one option undominated, the declared one, best under every principle." width="100%"></a><br><sub><b>A fund for England's districts, who first.</b> £1 bn, 85% answering claims of £80 for every income-deprived person (claims of £1.06 bn, so rationed), the rest by banded points; Birmingham is reached first.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/allocation-02-district.jpg"><img src="../assets/gallery/allocation-02-district.jpg" alt="A district opened in place beneath the channel: its rank in the order reached, what it receives, each stage's gift with its principle and who declared it, what it would receive among the undominated options, its attributes, and a form to file an appeal on a datum." width="100%"></a><br><sub><b>A plot opened where it stands.</b> What each stage gave and why, with an appeal on any datum the round read.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/allocation-03-order.jpg"><img src="../assets/gallery/allocation-03-order.jpg" alt="The options ordered by dominance under the least per income-deprived person, prioritarian (ε = 1) and the least for a kind of authority: the declared round alone at the top; the Talmud rule, Piniles, equal losses, equal awards and points before claims below it, each slip naming how it was made, lines only between covering pairs." width="100%"></a><br><sub><b>The rounds it could have been.</b> Proportional rationing is undominated; equal awards to districts is dominated (its least £12.74 a person against £66.05).</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/allocation-04-record.jpg"><img src="../assets/gallery/allocation-04-record.jpg" alt="The record of the round as a chain of sealed entries: declare, four consultations, allocate, an appeal on a district's claim, its review upheld, the revised round declared and applied, each with its glyph, who, a note and its seal. Beneath, the rules of procedural justice as seals: record sealed, consistency, publicity, reasons given, accuracy, representativeness and correctability held; relevance and ethicality left to people; bias suppression, lottery and enforcement undecided." width="100%"></a><br><sub><b>The record, sealed.</b> An invented appeal, upheld, is heard for everyone: the correction changes what all 296 districts receive.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/allocation-05-melbourne.jpg"><img src="../assets/gallery/allocation-05-melbourne.jpg" alt="Melbourne's care fund: three sluices, eligibility, priority and proportional; Kensington, Parkville and South Yarra West served first in full by the priority stage, the others by low income, Flemington Racecourse and Port Melbourne Industrial behind closed gates as excluded. Beneath, two undominated options, the declared round best under areas short of A$1,000 each and the other order best under the least per person needing assistance and prioritarian, with what is at stake for each area." width="100%"></a><br><sub><b>Melbourne's care fund.</b> Serving the neediest areas first, or giving by low income first: the choice turns on which principle is given precedence.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/allocation-06-warsaw.jpg"><img src="../assets/gallery/allocation-06-warsaw.jpg" alt="Warsaw's participatory budget of 2023 counted again: a table of the rules (greedy 22 projects, 7.9% of voters with nothing; equal shares 60, 4.7%; Phragmén 84, 4.4%; the city's selection identical to greedy) and, for each of eighteen neighbourhoods, the share of voters left with nothing under each rule, Białołęka the highest." width="100%"></a><br><sub><b>Warsaw's ballots, counted again.</b> Utilitarian greedy reproduces the city's 22 projects; the Method of Equal Shares leaves fewer voters with nothing in every neighbourhood.</sub></td>
</tr>
</table>

*Allocation and justice*'s pictures were taken on 2026-11-20 by `node applications/urban-studio/tests/drive-allocation.mjs`, against a server on a store of its own, at 1600 × 1100 pixels, on projects begun from the plug-in's three templates. Warsaw's ballots are Pabulib's, whose licence is not stated: only results derived from them are shown.

### 50.1 Resources of Many Kinds, by Evolution

The plug-in's fourth case ([ADR 0137](../development/decisions/0137-evolutionary-allocation-of-heterogeneous-resources.md), [ADR 0138](../development/decisions/0138-evolutionary-allocation-at-the-edges.md)) allocates resources of different kinds at once to the City of Melbourne's thirteen areas: a care fund the areas claim, met in part when what remains cannot meet a claim; outreach crews; maintenance duties that may not be thrown away; and three sites with the direction of a shade canopy. Each resource type is verified by kategoria before the search begins, and every allocation the search proposes is checked against the types as a constraint. The search is heuresis's evolution over the order of grants, so that granting one area before another can change what both receive. The allocations it keeps differ in what some area receives, and they are compared under declared principles, never summed. A person compares two of them at a time; a model may also be asked, and its answers are kept apart as proposals. Every amount, claim, price and direction is declared and illustrative.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/evolution-01-field-and-allocation.jpg"><img src="../assets/gallery/evolution-01-field-and-allocation.jpg" alt="The view Allocation on the case Melbourne: resources of many kinds, by evolution. A note says 12,360 allocations were evaluated, 839 repeats given a remembered evaluation and 1,305 found unlawful by kategoria and refused, and that order mattered. Left, the field of the eight allocations kept, total value along against the least any recipient receives up, the first ringed at the right. Right, the first allocation on the thirteen areas: Carlton, Kensington, North Melbourne and Parkville with large circles for the care fund, small squares for crews and duties, flags for the sites, numbers giving the order of grants along a dashed thread, Southbank - East not granted. Beneath, the comparison: allocations 1, 4, 5, 6 and 8 undominated under the total, the least served area and the areas below a thousand residents; nothing summed." width="100%"></a><br><sub><b>The allocations kept, and one of them.</b> Eight allocations, each a stone; the first, best in total value, opened on the areas with the order in which it granted them. Five are undominated under the three principles.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/evolution-02-commutation-and-seals.jpg"><img src="../assets/gallery/evolution-02-commutation-and-seals.jpg" alt="Left, a matrix of the thirteen areas against each other, tried at 678 states: almost every cell crossed, meaning the two grants do not commute. Right, the resource types verified: care fund, outreach crews, maintenance duties and sites each lawful, seven laws holding, none undecided or failing, four by construction and three exhaustively on a finite model, each law a green seal. Beneath, two kept allocations side by side and unnamed, with keys for the left serves better, I cannot say, the right serves better, and a purpose for a model to compare against." width="100%"></a><br><sub><b>Which grants commute, and the laws of what is allocated.</b> Almost no two areas' grants commute: they draw on one fund and its claims are met in part, so the order decides. Each type's seven laws hold.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/evolution-03-judgements.jpg"><img src="../assets/gallery/evolution-03-judgements.jpg" alt="Two kept allocations side by side, unnamed, the keys to judge between them, and beneath, pairwise judgements read as Bradley–Terry strengths, never summed into the search: the project's people, six judgements of these allocations, allocation 3 at 3.30 and the others between 0.59 and 0.74. Beneath, the search's record, sealed and verified: 15 entries, from declaring the problem and verifying four types to the search, eight allocations kept and the comparison." width="100%"></a><br><sub><b>A person's judgements, beside the search.</b> Six judgements of two allocations at a time, read as strengths; they never enter the search.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/evolution-04-a-model-beside.jpg"><img src="../assets/gallery/evolution-04-a-model-beside.jpg" alt="The same strengths, and beneath them a model's: Anthropic (Claude), claude-opus-5-5, ten judgements, consistent on none of the one repeated pair, grade C, drawn as dashed outlines, allocation 3 strongest at 6.37 as in the people's, the others between 0.33 and 1.07. The purpose given to the model: serve the people who need assistance with core activities, and the areas with the least, fairly." width="100%"></a><br><sub><b>A model's judgements, apart.</b> Each pair shown both ways and one asked again: the model agreed with itself on none of the one repeated pair, and its strengths are drawn as proposals.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/evolution-05-record.jpg"><img src="../assets/gallery/evolution-05-record.jpg" alt="The search's record as a chain of fifteen sealed entries: declare the problem, verify the care fund, crews, duties and sites, search with seed 1 and 300 generations, keep allocations 1 to 8 each with its value to the people in need, and compare: undominated under three principles; each entry with its seal." width="100%"></a><br><sub><b>The search's record, sealed.</b> The problem, each type's verification, the search with its seed, every allocation kept and the comparison, in archeion's journal.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

The pictures were taken on 2026-11-20 by `node applications/urban-studio/tests/drive-evolution.mjs` with `--model`, at 1600 × 1150 pixels, on a project begun from the template *Melbourne: resources of many kinds, by evolution*; the record was taken again after its empty heading was removed. The areas' figures are the 2021 Census's (ABS, CC BY 4.0).

### 50.2 A Care Fund in an Economy of Places

The plug-in's fifth case ([ADR 0141](../development/decisions/0141-evolutionary-allocation-on-real-problems-and-records.md)) gives the same thirteen areas an illustrative care fund of A$2 m, each area claiming A$2,000 for every person needing assistance, A$4.47 m in all. The fund is granted a month apart in an order while it lasts, so the order decides who is served. Each allocation is judged twice, and the two judgements are kept apart. The first is the money re-spent in each area after its grant arrives, in an economy of places whose every payment is posted, one household of the model for every thousand residents. The second is a declared value to the people in need. The economy's habits are calibrated to the only records the data library holds, the EU27's input–output accounts of 2022 and the euro area's velocity of households' money that year. The page says what that leaves unidentified.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/allocation-economy-01-field-and-allocation.jpg"><img src="../assets/gallery/allocation-economy-01-field-and-allocation.jpg" alt="The view Allocation on the case Melbourne: a care fund in an economy of places. A note says 776 allocations were evaluated and that order mattered, Carlton's and Kensington's grants failing to commute. A second note gives the habits: households buy 93.6% of what they buy at home, firms pay 23.3% of what they receive in wages and 46.1% to other places' firms, read from the accounts; a household spends 7.0% of what it holds a month, matched in 42 runs to a velocity of 0.0513; then what the records do not identify. Left, the field of the eight allocations kept by the money re-spent in their areas, from 1,904 to 2,152 thousand dollars. Right, the first allocation on the areas: Carlton, Kensington and Docklands met in full in that order, Southbank (West) in part, the other nine given nothing. Beneath, its reading: 2,134.6 thousand re-spent, value to the people in need 1,106.7, LM3 1.94, 70% of the granted money leaving its area; and the comparison: allocations 1, 5, 6 and 7 undominated under the total re-spent and the areas re-spending less than A$100,000; nothing summed." width="100%"></a><br><sub><b>Who first, judged by where the money goes.</b> The allocation that re-spends most in the areas serves Carlton first and meets three areas in full; the one that reaches nine areas re-spends 10% less and serves the people in need best. Four of the eight are undominated.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/allocation-economy-02-commutation.jpg"><img src="../assets/gallery/allocation-economy-02-commutation.jpg" alt="A matrix of the thirteen areas against each other, tried at 678 states, almost every cell crossed: in the economy, the order in which two areas are granted changes what follows. Beside it the care fund's type verified, every law holding. Beneath, two kept allocations side by side for a person to judge, and the search's record, twelve sealed entries, verified." width="100%"></a><br><sub><b>In an economy, almost no two grants commute.</b> Granting one area before another changes what the economy does with both, so the order is a real choice; the record of the search is sealed and verified.</sub></td>
</tr>
</table>

The pictures were taken on 2026-11-21 by `node applications/urban-studio/tests/drive-economy.mjs`, at 1600 × 1150 pixels, on a project begun from the template *Melbourne: a care fund in an economy of places*, against a server on a store of its own. The areas' figures are the 2021 Census's (ABS, CC BY 4.0); the accounts are Eurostat's (reused with the source acknowledged) and the money the ECB's (the ECB cited as the source).

## 51. Programmes and Public Finance

The Urban Studio's plug-in [*Programmes and public finance*](../applications/urban-studio/plugins/programmes/README.md) ([ADR 0144](../development/decisions/0144-knowledge-programmes-and-scorecards.md), [ADR 0145](../development/decisions/0145-the-finances-of-local-governments.md), [ADR 0146](../development/decisions/0146-land-value-capture-and-readjustment.md)) brings four things, on an invented cohort of three cities:
- **Scorecards.** A scorecard is scored as its ordinal scale allows.
- **A learning programme.** It is read from needs to results, a contribution claim substantiated only when every rival explanation is addressed.
- **Finance.** A city's accounts are read into ratios and the years ahead, with the largest loan it could service; and France's local government debt, from Eurostat, is drawn with a fan ahead.
- **Land value.** What a tram line could take back from the land it raises, instrument by instrument, with land readjustment and replotting.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-programmes-01-scorecard.jpg"><img src="../assets/gallery/city-programmes-01-scorecard.jpg" alt="A bar chart, How many parts stand at each level (no single score): one part at each of levels 0 to 3, none at 4 or 5. At the right the note: no score without evidence, three weaknesses at level 1 or below, two assessors agreeing with Krippendorff's ordinal alpha 0.88." width="100%"></a><br><sub><b>A scorecard as its scale allows.</b> A profile of how many parts stand at each level, never a mean; its weaknesses become a programme's needs.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-programmes-02-claims.jpg"><img src="../assets/gallery/city-programmes-02-claims.jpg" alt="A table of three contribution claims, each with its result, weakest step (corroborated), rivals not addressed and whether substantiated: c1 and c3 yes, c2 no, a heatwave in July not addressed." width="100%"></a><br><sub><b>Contribution claims.</b> Two of three substantiated; the third is held back by a rival explanation that no one addressed.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-programmes-03-coverage.jpg"><img src="../assets/gallery/city-programmes-03-coverage.jpg" alt="A line of the coverage of debt service from 2.47 in 2026 to 1.94 in 2033, and none after, where no debt is serviced. At the right the note: a new loan of about 6,878 thousand at 5% over 10 years from 2027 keeps coverage at 1.5 or above; what binds it is coverage in 2033." width="100%"></a><br><sub><b>The years ahead.</b> The coverage of the city's debt service year by year, and the largest new loan that keeps it at the declared floor.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-programmes-04-france-debt.jpg"><img src="../assets/gallery/city-programmes-04-france-debt.jpg" alt="A line chart: France's local government debt as a share of GDP from 2000 (about 0.072) to 2024 (0.090), peaking near 0.098 in 2020, then three lines ahead to 2034: the upper 90% near 0.094, the median falling to 0.081, the lower 10% to 0.070." width="100%"></a><br><sub><b>France's local debt, and a fan of 4,000 paths.</b> From Eurostat's accounts; the baseline repeats recent averages and the fan the record's own variation, neither a forecast.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-programmes-05-capture.jpg"><img src="../assets/gallery/city-programmes-05-capture.jpg" alt="A table of four instruments with their present value, the share of cost recovered, the share of uplift taken, the statutory share and who pays: a levy 744.8, rights 720.1, tax increment 1,501.5 paid by three jurisdictions, an obligation 1,493.5 taking none of the uplift. At the right the note: together 76.5% of the cost and 81.6% of the uplift; q1 charged 900 on an uplift of 700." width="100%"></a><br><sub><b>What a tram line could take back.</b> Cost recovered and uplift taken kept apart, and a parcel charged more than its rise named.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-programmes-06-replotting.jpg"><img src="../assets/gallery/city-programmes-06-replotting.jpg" alt="A table of five owners with the plot each receives, what each is due, what the plot is worth and the settlement: owner C pays 167.7, owner D receives 145.8, the others a few units." width="100%"></a><br><sub><b>Land readjustment, replotted.</b> Each owner receives the plot nearest what they are due, and the settlements sum to nothing.</sub></td>
</tr>
</table>

## 52. Public Transport and Who Can Reach It

The Urban Studio's plug-in [*Public transport and who can reach it*](../applications/urban-studio/plugins/transit/README.md) ([ADR 0151](../development/decisions/0151-public-transport-and-sdg-11-2-1.md)) computes SDG 11.2.1 under every reading of the terms the indicator leaves open:
- whether a tram is of low or high capacity;
- whether a stop counts only where its mean wait at the peak is at most 20 minutes;
- distances along the streets or in a straight line.

The case is Melbourne's centre within 2.5 km of the Town Hall: the Department of Transport and Planning's GTFS Schedule (CC BY 4.0) read for Wednesday 2 December 2026, people from GHS-POP shared among Overture's buildings, and its walking ways.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-transit-01-readings.jpg"><img src="../assets/gallery/city-transit-01-readings.jpg" alt="Bars of the share within reach under five readings: low · all · line 1.00, high · all 0.986, high · frequent 0.986, low · all 0.920, low · frequent 0.915. At the right the note: of 271,453 people, between 91.5% and 98.6%, and 100% in a straight line." width="100%"></a><br><sub><b>SDG 11.2.1, five ways.</b> 92% with trams of low capacity, 98.6% with trams of high; in a straight line instead of along the streets, everyone.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-transit-02-people.jpg"><img src="../assets/gallery/city-transit-02-people.jpg" alt="A map of Melbourne's centre in thousands of small discs, rose where people live within reach and green where they do not, the green scattered at the edges, in parks and along the river and railway lands." width="100%"></a><br><sub><b>Where people live, and whether they are within reach.</b> Under the first reading: trams of low capacity, every stop counting.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-transit-03-stops.jpg"><img src="../assets/gallery/city-transit-03-stops.jpg" alt="A map of 1,343 stops toned by departures an hour at the morning peak, from pale (none) to deep violet (62.5), and sized by departures in the day; the deepest along the centre's spine of trams." width="100%"></a><br><sub><b>Every stop's service at the peak.</b> The median stop's mean wait is 4.7 minutes, so the test of frequency removes little in a centre.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

### 52.1 Open Space and Who Can Reach It

The same plug-in, now *Public transport, open space and who can reach them* ([ADR 0154](../development/decisions/0154-open-space-and-sdg-11-7-1.md)), computes SDG 11.7.1 from the land use and land cover that Overture's base theme maps, read as kinds by a declared table, under four readings of which land counts and how far. The case is a square of 5 km about Melbourne's Town Hall, its 220,211 people from GHS-POP.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-openspace-01-readings.jpg"><img src="../assets/gallery/city-openspace-01-readings.jpg" alt="Bars of the share of people within reach under four readings: + green, gardens 0.948; + squares, sports 0.890; parks, plazas 0.783; WHO: parks of at least 0.5 ha 0.627. At the right the note with the shares of the square covered, 11.0% to 17.6%." width="100%"></a><br><sub><b>SDG 11.7.1, four ways.</b> 78% of people live within 400 m of a park or a plaza along the streets, 95% of any green or open land; 63% within 300 m of a park of half a hectare in a straight line.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-openspace-02-kinds.jpg"><img src="../assets/gallery/city-openspace-02-kinds.jpg" alt="Bars of each kind of open land's share of the square: park about 0.11, green 0.05, garden, sports and pedestrian area near 0.02, cemetery and plaza under 0.004." width="100%"></a><br><sub><b>Each kind alone.</b> Parks cover 10.8% of the square; plazas 0.2%, so that plazas alone reach 3.6% of people.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-openspace-03-land.jpg"><img src="../assets/gallery/city-openspace-03-land.jpg" alt="A map of the centre's open land coloured by kind: large parks to the north and around the river and the gardens to the south-east, green land beside them, sports grounds, gardens, pedestrian areas threading through the grid, a cemetery at the top." width="100%"></a><br><sub><b>The open land, by the kind it was read as.</b> 1,461 polygons in the square; the union counts land use over land cover once.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-openspace-04-people.jpg"><img src="../assets/gallery/city-openspace-04-people.jpg" alt="A map of thousands of discs where people live, rose where a park or a plaza lies within 400 m along the streets and green where none does, the green gathered in the grid's middle, the docklands and the far corners." width="100%"></a><br><sub><b>Where people live, and whether a park or a plaza is within 400 m.</b> Those beyond are gathered in the grid's middle and at the square's corners.</sub></td>
</tr>
</table>

## 53. Homes and Who Lacks Them

The Urban Studio's plug-in [*Homes and who lacks them*](../applications/urban-studio/plugins/shelter/README.md) ([ADR 0155](../development/decisions/0155-shelter-and-sdg-11-1-1.md)) computes SDG 11.1.1 from a household survey: the people in households lacking one or more of improved water, improved sanitation, enough room, a durable dwelling and secure tenure, under six readings of those terms, with the survey's intervals and bounds over missing answers. The case is an invented city of 110,000 households in four districts, 1,200 of them surveyed in sixty areas; every household and number is invented to show the tool.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-shelter-01-readings.jpg"><img src="../assets/gallery/city-shelter-01-readings.jpg" alt="Bars of the share of people in slum or informal households under six readings, from about 0.44 with four components to about 0.64 with two people to a room as the most." width="100%"></a><br><sub><b>SDG 11.1.1, six ways.</b> 44% of people with tenure left out, 56% under the metadata's five components, 64% when two to a room is the most.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-shelter-02-components.jpg"><img src="../assets/gallery/city-shelter-02-components.jpg" alt="Paired bars for each component: tenure, durability, living area, sanitation and water, the people deprived of each in violet and of it alone in rose; tenure highest at about 0.32 and 0.09." width="100%"></a><br><sub><b>What households lack, and what alone puts them in the count.</b> Insecure tenure is lacked most, and alone puts 8.9% of people in the count.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-shelter-03-districts.jpg"><img src="../assets/gallery/city-shelter-03-districts.jpg" alt="Bars by district: Riverside near 0.98, Hillside 0.86, Old Town 0.31, New Estates 0.13." width="100%"></a><br><sub><b>By district, each a domain of the whole survey.</b> The new estates' 13% lies between 10% and 31% once missing answers on tenure are bounded.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-shelter-04-deprivations.jpg"><img src="../assets/gallery/city-shelter-04-deprivations.jpg" alt="Bars of people by the number of things their household lacks: 0 about 0.47, 1 about 0.22, 2 about 0.16, 3 about 0.12, 4 about 0.03, 5 near zero." width="100%"></a><br><sub><b>People by the number of things their household lacks.</b> Among households whose every answer is known; the union rule counts everyone from one upward.</sub></td>
</tr>
</table>

## 54. Visitors, How Many and When

The Urban Studio's plug-in [*Visitors, how many and when*](../applications/urban-studio/plugins/visitors/README.md) ([ADR 0156](../development/decisions/0156-the-visitor-stock.md)) reads how many visitors are present on an average day of each month from the nights they spend, under five readings of "visitor". The case is six European city-regions in 2024, from Eurostat's monthly nights in registered establishments and platform rentals (reused with the source acknowledged); the rates of unregistered stays and same-day visits are declarations. Platform nights are counted less as many as could be registered already, so that none is counted twice, and the pictures show that lower bound ([ADR 0164](../development/decisions/0164-platform-and-registered-nights-overlap.md)).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-visitors-01-months.jpg"><img src="../assets/gallery/city-visitors-01-months.jpg" alt="Lines of visitors present per thousand residents by month for six city-regions: Venice rising to about 330 in August and falling back; the other five between about 15 and 60 all year, Vienna highest in December." width="100%"></a><br><sub><b>Visitors present per thousand residents, month by month.</b> The Metropolitan City of Venice, with its beaches, rises to 328 in August; the cities stay flat, Vienna peaking in December.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-visitors-02-readings.jpg"><img src="../assets/gallery/city-visitors-02-readings.jpg" alt="Grouped bars for each city-region under five readings: registered, with platforms less those that could be registered already, with platforms added whole, with unregistered stays, with same-day visitors; Venice from about 127 to 200 per thousand, the others from about 16 to 63." width="100%"></a><br><sub><b>Five readings of "visitor".</b> Platform rentals add most in Lisbon, read at a lower bound (less those that could be registered already) and an upper (added whole); in Berlin and Venice every platform night could be a registered one, and the lower bound adds nothing. The last two readings add only what their declared rates say.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-visitors-03-origin.jpg"><img src="../assets/gallery/city-visitors-03-origin.jpg" alt="Paired bars of visitors present on an average day, domestic and foreign: foreign guests the larger part everywhere but Berlin, where domestic visitors are about 51,000 and foreign about 41,000." width="100%"></a><br><sub><b>By origin.</b> Foreign guests are most of the visitors everywhere but Berlin.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-rentals-01-areas.jpg"><img src="../assets/gallery/city-rentals-01-areas.jpg" alt="Bars of entire homes withdrawn from residents by district of Prague: Praha 1 about 1,990, Praha 2 about 950, Praha 3 about 520, Praha 5 about 460, then Praha 8, 7, 10, 4, 6, 9 and a long tail." width="100%"></a><br><sub><b>Short-term rentals: homes withdrawn by district</b> (<a href="../development/decisions/0163-short-term-rentals-and-housing-pressure.md">ADR 0163</a>). Entire homes booked more than 90 nights a year, read from Inside Airbnb's listings (CC BY 4.0): 4,882 in all, 41% in Praha 1.</sub></td>
</tr>
</table>

### 54.1 What Visitors Spend, and What a Levy Does

The same plug-in, now *Visitors: how many, what they spend, what a levy does* ([ADR 0157](../development/decisions/0157-tourism-accounts-and-levies.md)), carries Prague's visitor nights of 2024 through Czechia's input–output table of 2022 (Eurostat) and weighs a levy on its paid nights. The spending a night, its basket, the price of a night, the elasticities and the displaced share are declarations; no real city's levy is claimed.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-tourism-01-where.jpg"><img src="../assets/gallery/city-tourism-01-where.jpg" alt="Bars of where 2,522 million euro of spending at basic prices goes: direct value added about 1,063, chain value added about 766, imported inputs about 605, product taxes about 72, imported purchases about 16." width="100%"></a><br><sub><b>Where the spending goes.</b> Direct and chain value added, imported inputs and taxes sum to domestic demand; a quarter leaks abroad.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-tourism-02-products.jpg"><img src="../assets/gallery/city-tourism-02-products.jpg" alt="Bars of value added induced by product: lodging and food about 610 million euro, wholesale about 367, real estate about 120, culture, land transport, recreation and a long tail." width="100%"></a><br><sub><b>The products whose value added it induces most.</b> Retail is recorded with wholesale in Czechia's table, and real estate enters only along the chains.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-tourism-03-levy.jpg"><img src="../assets/gallery/city-tourism-03-levy.jpg" alt="Lines over a levy from 0 to 10 euro a night: revenue rising to about 220 million euro, borne by visitors to about 170, value added lost to about 90, borne by operators to about 50." width="100%"></a><br><sub><b>A levy a night: revenue, who bears it, what is lost.</b> At the declared elasticities visitors bear 77%; the value added lost with the nights not displaced grows beside the revenue.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-tourism-04-design.jpg"><img src="../assets/gallery/city-tourism-04-design.jpg" alt="Paired bars for four classes of accommodation of each levy over its price: a flat 2 euro about 8% of a camping night, 4% of holiday lodging, 3.3% of a platform rental and 2.2% of a hotel night; a rate of 3% the same 3% on each." width="100%"></a><br><sub><b>Designing a levy: a flat levy against a rate, by class</b> (<a href="../development/decisions/0162-the-design-of-levies.md">ADR 0162</a>). The flat levy weighs most on the cheapest nights; holding nights at 90% would take 19.83 euro a night.</sub></td>
</tr>
</table>

### 54.2 When Visitors Stay Away

The plug-in's tool *When visitors stay away* ([ADR 0158](../development/decisions/0158-recovery-and-inoperability.md)) runs a declared fall of half Prague's visitors' spending for 90 days, with 30% of lodging and food capacity closed at first, through Czechia's interdependencies by the dynamic inoperability input–output model, each sector alone recovering to 1% in a declared 60 days.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-recovery-01-sectors.jpg"><img src="../assets/gallery/city-recovery-01-sectors.jpg" alt="Bars of output lost over 365 days by sector: lodging and food about 285 million euro, wholesale about 100, then real estate, land transport, food industry, travel agencies, culture, agriculture and others between about 10 and 36." width="100%"></a><br><sub><b>Output lost over a year, by sector.</b> 700 million euro in all, 301 million of it through the interdependencies; real estate, which no visitor's spending reaches directly, is third.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-recovery-02-paths.jpg"><img src="../assets/gallery/city-recovery-02-paths.jpg" alt="Lines of inoperability day by day for six sectors: lodging and food starting at 0.3, falling to a plateau near 0.07 until day 90, then to nothing by about day 150; wholesale rising to about 0.03 and falling after day 90; the others small." width="100%"></a><br><sub><b>Inoperability day by day.</b> The closed capacity recovers first; the lost demand holds lodging and wholesale down until it returns, and the recovery follows.</sub></td>
</tr>
</table>

### 54.3 A City's Own Table, and Two Regions

The same spending read through Prague's own table ([ADR 0159](../development/decisions/0159-a-regions-own-table.md)), regionalised from Czechia's by Flegg's location quotient on Prague's employment by industry in 2022 (Eurostat; δ declared at 0.3).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-regional-01-where.jpg"><img src="../assets/gallery/city-regional-01-where.jpg" alt="Bars of where 2,522 million euro of spending goes through Prague's own table: direct value added about 1,063, inputs from elsewhere in the country about 558, imported inputs about 416, chain value added about 407, product taxes about 62, imported purchases about 16, purchases elsewhere nothing." width="100%"></a><br><sub><b>Where the spending goes in Prague itself.</b> The chain value added halves against Czechia's table, and 22% goes to the rest of the country, the fourth leak.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-regional-02-two.jpg"><img src="../assets/gallery/city-regional-02-two.jpg" alt="Bars of output lost over a year by sector in two regions: city lodging and food about 174 million euro, city wholesale about 76, then city land transport, travel agencies, culture, real estate, recreation, and the rest of the country's food industry, agriculture, wholesale and energy." width="100%"></a><br><sub><b>Two regions: where the losses fall</b> (<a href="../development/decisions/0160-two-regions.md">ADR 0160</a>). Half the visitors' spending lost for 90 days costs Czechia its national 513 million euro, 406 million in Prague and 108 million in the rest of the country.</sub></td>
</tr>
</table>

## 55. A Region's Economy

The Urban Studio's plug-in [*A region's economy*](../applications/urban-studio/plugins/economy/README.md) ([ADR 0166](../development/decisions/0166-the-structure-of-regional-economies.md)) reads how regions' economies are built and how they changed between 2011 and 2019, on 188 NUTS 2 regions of Europe and 67 NACE divisions of the business economy from Eurostat's regional business statistics (reused with the source acknowledged). The pictures show Czechia's regions.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-economy-01-shift-share.jpg"><img src="../assets/gallery/city-economy-01-shift-share.jpg" alt="Grouped bars of employment change 2011 to 2019 for Czechia's eight regions, split into national share, industry mix and competitive: Praha's competitive term the largest, about 67,000; Severozápad's the most negative, about −31,000." width="100%"></a><br><sub><b>Shift-share against the country.</b> Praha grew by 133,600, half of it beyond what its industries did across Czechia; Severozápad lost employment its country's growth alone would have added.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/city-economy-02-industries.jpg"><img src="../assets/gallery/city-economy-02-industries.jpg" alt="Bars of 24 industries by their place on the strongest division of the industries: coal mining highest, then textiles, apparel and other manufacturing." width="100%"></a><br><sub><b>The strongest division of the industries.</b> The complexity index, signed by convention to rise with diversity, puts coal mining, textiles and apparel at one end and head offices, film and advertising at the other: a position on that division, not sophistication.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/city-economy-03-regions.jpg"><img src="../assets/gallery/city-economy-03-regions.jpg" alt="A table of Czechia's regions with employment in 2011 and 2019, change, national share, industry mix and competitive terms, and the test of relatedness in the note beside." width="100%"></a><br><sub><b>The regions in figures, and the test.</b> Across all 188 regions, nearness to what a region already did told which industries it took up by 2019 at an area under the curve of 0.659.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 56. The Grammar of a City's Events

The Urban Science Workbench's *Event Spacetime* reads its district's record as generated ([ADR 0168](../development/decisions/0168-the-grammar-of-event-spacetime.md)): each event a production, its grammar learned from the record and priced on what it had not yet seen, on syntaxis's `foams` ([the experiment](../research/experiments/2026-11-26-event-grammar/README.md)). The district is the middle of Melbourne's Hoddle Grid, 2002–2024: 440 buildings, 399 street spaces and 356 junction spaces, and 9,036 events. Since [ADR 0171](../development/decisions/0171-patterns-grown-histories-and-new-york.md) the record is also read for the patterns that bind several volumes and grown again from its grammar, and New York's Financial District, 2008–2024, is read the same way.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/event-grammar-01-foresaw.jpg"><img src="../assets/gallery/event-grammar-01-foresaw.jpg" alt="The tab Its grammar beside the district's complex drawn above the city: figures of 9,036 events, 236 rules, 196 contexts, chi of minus 26,671; a chart of bits an event by year, flat below half a bit until 2013, a peak near 2.7 in 2014, falling below 0.2 from 2018, the line with the states carried in lower in 2015 to 2017; a table of five grammars, all undominated." width="100%"></a><br><sub><b>What the grammar foresaw.</b> Each event priced by the grammar of the events before it. The street permits arrive in 2014 with 105 rules never seen; from 2018 nearly everything is foreseen. Whether a regime is in force saves 7% of the code; what surrounds an event saves almost nothing.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/event-grammar-02-chi-and-births.jpg"><img src="../assets/gallery/event-grammar-02-chi-and-births.jpg" alt="The tab scrolled to How chi is generated and How a new building is attached: chi of minus 26,671, the window's two ends giving 1,080.5; the largest shares from permits holding 20, 11 and 21 street and mall spaces at their starts and ends; nine births, each opening one interface to every standing neighbour, kappa from minus 1 to minus 6." width="100%"></a><br><sub><b>How χ is generated, and how a building is attached.</b> The censuses, alterations and registrations change nothing of the topology. The permits, each holding many street spaces at once, write χ. Every new building gives each neighbour exactly one interface, so its κ is (1 − m)/2.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/event-grammar-03-lives.jpg"><img src="../assets/gallery/event-grammar-03-lives.jpg" alt="The tab scrolled to The lives of the volumes, the street spaces and laneways opened: runs of permits spent by every segment of one street, Bourke Street, Elizabeth Street, Little Collins Street, Collins Street, Swanston Street, Little Bourke Street; Hosier Lane's segments sharing runs of 40 events." width="100%"></a><br><sub><b>The lives of the volumes.</b> Each street space's changes read as a word and compressed by Re-Pair. The segments of each named street share its permits, so the street, which the record never declares, appears as a rule of their lives.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/event-grammar-04-cost.jpg"><img src="../assets/gallery/event-grammar-04-cost.jpg" alt="The district's events in spacetime above Melbourne's centre, worldlines rising over 2002 to 2024, the events as beads coloured from pale gold to umber by the bits each cost the grammar when it came; the legend's key from 0 to 12 or more." width="100%"></a><br><sub><b>Each event by what it cost when it came.</b> The layer coloured by the grammar: pale where the events before an event foresaw it, umber where they did not.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/event-grammar-05-patterns.jpg"><img src="../assets/gallery/event-grammar-05-patterns.jpg" alt="The tab scrolled to Patterns across the worldlines: 94 patterns, the record's description from 29,961 to 22,697 boxes and wires, 29% of the wires inside patterns that bind several volumes; a list of the commonest, a permit and its end on one mall space 89 times, most often Bourke Street Mall, on Swanston Street's 11 segments 49 times, on Bourke Street's 20 spaces 48 times, on Collins Street's 25 segments 24 times." width="100%"></a><br><sub><b>Patterns across the worldlines.</b> The record's changes read as a process and compressed by digrams. Each named street is one pattern, its every instance taking the same street spaces together, though the record never declares the street.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/event-grammar-06-grown.jpg"><img src="../assets/gallery/event-grammar-06-grown.jpg" alt="The tab scrolled to Histories grown from the grammar: a table of the record against 20 grown histories, events 1,313 against 1,229, chi minus 26,671 against minus 25,862.9, steps of the trace 400 against 363, bits an event 1.818 against 2.053 with none of the grown at or below the record, the lives and the net compressed; a chart of events a year, the record's solid line and the grown histories' dashed line both peaking in 2014." width="100%"></a><br><sub><b>Histories grown from the grammar.</b> Each place remembers its last event and fires at its rate in its era; the grammar chooses what happens there. The grown histories hold the record's χ, depth and compression; the record is more predictable than every one of them.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/event-grammar-07-new-york.jpg"><img src="../assets/gallery/event-grammar-07-new-york.jpg" alt="Lower Manhattan's Financial District with its events in spacetime rising above it, and the tab Its grammar: 2,441 events, 141 rules, 177 contexts, chi of minus 2,210, 0.965 bits left by what an event consumes; a chart of bits an event by year from 2009 to 2024, peaking in 2013, the line with the states carried in far below the others from 2014; a table of the grammars compared." width="100%"></a><br><sub><b>New York's record.</b> The Financial District from NYC Open Data, its permits' blocks found on the street network. Whether a regime is in force halves the code here, against 7% in Melbourne, since New York's permits mostly hold one or two spaces.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 57. Communities That Agents Join and Act In

Koinonia ([ADR 0169](../development/decisions/0169-koinonia.md), [ADR 0170](../development/decisions/0170-koinonia-recorded-behaviour-and-a-duty-read-from-the-record.md)) runs a society of communities founded on constitutions held as data, with agents by rule and by Claude lent to them under mandates and persons taking part through the same rules. The society here is the fourth case of [the case record](../research/experiments/2026-11-26-koinonia-cases/README.md), stopped at round 35: a polity of persons with no checkers of its own, admitted to a league whose arrangement is provision with a duty read from the record, beside a cooperative whose checkers free-ride. Every person, organisation and community in it is invented.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-01-society.jpg"><img src="../assets/gallery/koinonia-01-society.jpg" alt="The polity drawn as a plate: its two citizens and four lending organisations as seats on a ring, the agents beside those who lent them, commitments as dots spiralling inward; beneath, the commons, the guild, the cooperative and the league as small rounds, threads of services rising to the polity. Below, the work as rows of entries, held, at fault, in doubt or not yet checked. At the right, the annals: what happened in each round, told in sentences." width="100%"></a><br><sub><b>A community and the annals.</b> The community in focus as a ring of seats, the agents beside those who lent them; the others beneath, with the services between them. The annals tell each round in sentences: work offered, taken and accepted, the guild settling a disagreement, the notary attesting that the cooperative declined work it could do, an act refused with its reason.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-06-journal.jpg"><img src="../assets/gallery/koinonia-06-journal.jpg" alt="The ledger of behaviour beside the plate: 1,921 entries, each sealed to the one before by archeion's rule, with a key to verify them; each row an entry of round 35, its kind (act, refused, decide, wake) and what it says, the acts with the first characters of their seals." width="100%"></a><br><sub><b>The ledger of behaviour.</b> Every wake, decision, act, refusal, withholding and call to a model of every participant, person or agent, sealed entry by entry and verified on the page against the head the society keeps.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-02-agent.jpg"><img src="../assets/gallery/koinonia-02-agent.jpg" alt="An agent's card opened in place over the plate: Orchard's model checker, an agent by model lent by Orchard Lab; where it may act (the cooperative, the guild and the polity, each with its position and a key to revoke); what it has done (offered 12, accepted 11), its agreement with other checks, its model's calls, and what it last chose and why." width="100%"></a><br><sub><b>An agent opened in place.</b> Who lent it, the mandates under which it may act in each community, what it has done and what it last chose, with the reason it gave.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-07-take-part.jpg"><img src="../assets/gallery/koinonia-07-take-part.jpg" alt="The sheet Take part, as Aster, a person: for each community the positions Aster holds and the kinds of act they permit, read from its constitution; a field to say something, a key to revoke the mandate of the agent Aster lent, and a key to bring a claim." width="100%"></a><br><sub><b>Taking part.</b> A person chosen on the page sees the powers each constitution gives them and acts through the same rules as the agents; what they do is recorded in the journal as done from the page.</sub></td>
</tr>
</table>

### 57.1 Community Observatory

Koinonia’s Observatory brings the energy and climate trials, the Sustainable Development Goals (SDG) book and the society workspace into one site. These pictures were taken from the local site on 29 November 2026. The book views show the work recorded at the time of capture. [Observatory guide](../applications/koinonia/README.md#3-use) · [ADR 0180](../development/decisions/0180-unified-koinonia-observatory.md)

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-08-community-observatory.jpg"><img src="../assets/gallery/koinonia-08-community-observatory.jpg" alt="Five communities in the first humanist energy trial. The selected coastal delta polity has 37 verified acts and three participants with acts. Its recent entries appear alongside the map." width="100%"></a><br><sub><b>Community Atlas.</b> Each ring counts the verified participant acts in one community. Each dot represents an assigned participant. A filled dot means that person has made a recorded act somewhere in the trial.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-09-energy-conveners.jpg"><img src="../assets/gallery/koinonia-09-energy-conveners.jpg" alt="The energy book shows each community in the selected trial and a participant directory filtered to the four Astra Ultra conveners, with their trials, latest turns and act counts." width="100%"></a><br><sub><b>Energy Book Conveners.</b> The trial table places participation alongside the five community records. The directory below shows the four conveners, one in each experimental arm’s first replication.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-10-sdg-completion.jpg"><img src="../assets/gallery/koinonia-10-sdg-completion.jpg" alt="The SDG book shows participation above its completion board. Of the 72 sections on this board, 54 are delivered and 18 are open. The overview is waiting." width="100%"></a><br><sub><b>SDG Completion Board.</b> The community’s board records sections, review items and the overview. A delivered section remains visible while it awaits the steward’s check.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-11-society-workspace.jpg"><img src="../assets/gallery/koinonia-11-society-workspace.jpg" alt="Round 45 of the two-claude society. The commons draws its seats and lent agents around a spiral of commitments, with the guild below and the annals on the right." width="100%"></a><br><sub><b>Society Workspace.</b> The commons and guild check entries for an urban-science catalogue. The map shows who holds a seat and who lends an agent. The annals record offers, adjudications and findings by round.</sub></td>
</tr>
</table>

### 57.2 Groups At Every Scale

Since [ADR 0199](../development/decisions/0199-groups-at-every-scale.md) Koinonia is a general framework for societies of groups, and its front page is designed again in deep pink. Persons and agents form groups, groups form groups within themselves by one procedure at every depth, and each group makes its own law. The society here is a small invented one seeded for the page's own walk: a place, four persons and an agent, with a cooperative, a guild, two communities and a working group. Every party is invented. [The work](../applications/koinonia/README.md#1-groups-at-every-scale) · [the design](../development/ideas/2026-12-02-groups-at-every-scale/design.md) · [a small story from an empty node](../research/experiments/2026-12-02-groups-at-every-scale/README.md)

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-12-groups-within-groups.jpg"><img src="../assets/gallery/koinonia-12-groups-within-groups.jpg" alt="The society drawn as rounds within rounds: the place agora as the outermost round; within it a cooperative, a guild and two communities, and within one community a working group; whoever holds a position sits as a mark on a rim, persons as discs and an agent as a diamond; a household beside the place in a dotted round. At the right, the counts of groups, persons and agents, and the derivation, one line for each group formed." width="100%"></a><br><sub><b>Groups within groups.</b> Every group at the node as a round within the round it was formed within, down to the individual on a rim. The panel reads the records as a derivation: one step for each group formed, with its first holders and how it was admitted.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-13-hall.jpg"><img src="../assets/gallery/koinonia-13-hall.jpg" alt="The hall of readers circle: its lineage from the society through agora, its kind and standing, the reader's place in it; the parts of the hall listed at the left; its positions as cards: visitor, member (Ben), deputy (vacant, hatched) and steward (Ana), each with who may hold it, how it is entered and left, its term and who acts in it while it is vacant." width="100%"></a><br><sub><b>A hall.</b> One group as a page: who sits in which office and by what rule, with a vacancy said and who acts in it meanwhile. Its parts are the chamber, the charter, what it holds, the groups within, continuity and the record.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-14-chamber.jpg"><img src="../assets/gallery/koinonia-14-chamber.jpg" alt="The chamber of readers circle: an open bill, A longer term for petitions, at the collective-choice level, decided by amend rules, passing and ripe at round 1, with its count against the quorum and the patch it is (was /formation/term 3, replace 4); beneath, the statute book with one enactment, A smaller receiving capacity, operational, 2 of 2; then the charter's three levels and its first parts told in words." width="100%"></a><br><sub><b>The chamber and the statute book.</b> A group makes its own law by bills. Each bill bears its level, the decision that may adopt it, its count against the quorum and the exact change it is; what is adopted enters the statute book.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-15-bill-editor.jpg"><img src="../assets/gallery/koinonia-15-bill-editor.jpg" alt="The dialog A Bill For readers circle: a title, the part edited (purpose, constitutional) and the part as the charter writes it; beneath, As judged now: may be proposed, constitutional, changes purpose, adopted by amend constitutional (two thirds, quorum 1/2, after 2 rounds), and the patch: was /purpose, replace /purpose." width="100%"></a><br><sub><b>A bill judged as one writes.</b> A bill is the difference between the charter in force and the charter as edited. The page says which parts it changes, the level they ask, the decision that may adopt it, and whether the group's own law or the law it was formed under refuses it.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-16-founding-studio.jpg"><img src="../assets/gallery/koinonia-16-founding-studio.jpg" alt="The founding studio, Found a group: step one, where it is formed, with readers circle chosen among the six groups that form groups; step two, what kind, with working group chosen, formed as of right. At the right, the rule of readers circle for a working group in sentences, its examination (passes, the consent of Ben awaited) and the key Make the petition." width="100%"></a><br><sub><b>The founding studio.</b> A group is formed within a group already there, by one procedure at every depth. The draft is examined as one writes, against the rule the upstream group keeps for its kind, before any petition is made.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-17-registrar-decides.jpg"><img src="../assets/gallery/koinonia-17-registrar-decides.jpg" alt="The petition to form the lettered, a society within agora, opened by Mira, the registrar: the rule it is examined against, its first holders Chidi and Ana, both consenting, its examination (passes), a field to say why it is returned or declined, and the keys Decline, Return and Admit." width="100%"></a><br><sub><b>A person decides at the root.</b> A petition by a person or by an agent comes to the registrar of the place with its examination. The registrar admits it, returns it with what is to be mended, or declines it with a reason, and no party to a petition decides it. The node founds what is admitted.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-18-holdings.jpg"><img src="../assets/gallery/koinonia-18-holdings.jpg" alt="The hall's part What It Holds: two holdings as cards, the library (knowledge, shown to members, kept by the steward) with the key Consult, and the notice board (a document, shown to anyone, one earlier version, its SHA-256) with the keys Consult and Write a new version; beneath, Lately reached: Ana consulted the notice board and wrote a new version of it, each with its round and the norm that admitted it." width="100%"></a><br><sub><b>What a group holds.</b> Each holding with its custodian, who may see it and what the reader may do with it. Reading and writing are acts put to the group's norms of access, and every one is in the record with the norm that admitted it.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-19-posted-work.jpg"><img src="../assets/gallery/koinonia-19-posted-work.jpg" alt="The hall's part Posted Work in a working group: the life of its one kind of work in a sentence (a task, posted by the convener, taken by a commitment, held by 1 at a time for 8 rounds, delivered as a document within the workbook, reviewed by another origin, accepted by the convener), the key Post an item, and one item, index shelf A, accepted: posted by Ana, taken by Ben, delivered, and Ana says agree." width="100%"></a><br><sub><b>Posted work.</b> A charter declares the life of each kind of work. An item is posted, taken, delivered, checked, reviewed and accepted, each step an act of the record taken from the desk or the hall.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-20-desk.jpg"><img src="../assets/gallery/koinonia-20-desk.jpg" alt="The desk of Ana: 1 matter awaits you. In agora, the petition to form the lettered awaits her consent, with the keys Consent and Read the petition; at the right, where she sits (agora as resident, her household as principal, readers circle as steward, the indexers as convener) and her agent ana/scribe." width="100%"></a><br><sub><b>The desk.</b> What awaits the person who sits here across every group: a consent, a vote, a petition to decide, work to take or deliver. Each matter is read from the record of the group that asks and answered by an act put to its rules.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-21-night.jpg"><img src="../assets/gallery/koinonia-21-night.jpg" alt="The society by night: the same rounds within rounds on aubergine, the deep pink lightened, the derivation at the right." width="100%"></a><br><sub><b>By night.</b> Deep pink is the page's major colour, at the user's word, on paper with a breath of pink by day and on aubergine by night.</sub></td>
</tr>
</table>

### 57.3 The Record of Events and Value Made Together

Since [ADR 0207](../development/decisions/0207-the-record-of-events-and-its-spin-spacetime.md) every group's acts, the requests its rules refused and the conduct that constituted no act stand in one sealed record of the society, read as a 2-complex. Each participant (a person, an agent or a group) is a worldline. Each event is a vertex. Each pair who meet at an event has a face, which runs to their next meeting and carries a spin in ℤ₂^N ([morphe's decision 0023](https://github.com/huangwanhong-maker/morphe/blob/main/development/decisions/0023-spins-on-a-worldline-complex.md)). The spin encodes what the meeting was and the relation it left, and is read back in words exactly. Since [ADR 0206](../development/decisions/0206-value-made-together.md) a value several parties made together is divided at the venture and then down the groups, each by its own charter, to the persons who answer for it. Since [ADR 0209](../development/decisions/0209-ventures-paid-as-acts.md) the value is real: it is realised into a group's fund, and each part is paid and recorded as acts of the groups' own records. The society is the invented one of §57.2, given a bakery and the ovens within it. Every party is invented. [The work](../applications/koinonia/README.md) · [the domain's `events` and `ventures`](../domains/communities/README.md)

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-22-record.jpg"><img src="../assets/gallery/koinonia-22-record.jpg" alt="The view Record: 73 events, 14 participants, 171 faces, χ = 55, a code of 57 atoms, the head verified. At the left the spacetime: a column for each group, person and agent with its name slanted above, time running down, each event a row whose marks join those who took part, a square for the author, a ring for a refusal, a dotted row for an observed reading; the chosen event shaded. At the right, event 54 of 73, Mira admitted the petition to form the bakery, with who took part (Mira author, agora group, the bakery formed), its seal, episode and digest; beneath, What its faces encode: for Mira and agora, a strip of 57 ticks and the atoms Mira: author, declarative, in agora, answer, admitted, agora: group, and Mira holds registrar in agora." width="100%"></a><br><sub><b>The record and its spacetime.</b> Every event at the place in one order across the groups, each on its own clock. A face for each pair who meet runs to their next meeting. The chosen event's faces are read back from their spins: what the meeting was and, in pink, the relation it left.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-23-record-faces.jpg"><img src="../assets/gallery/koinonia-23-record-faces.jpg" alt="The bakery founded within agora, event 57 of 73: agora the author, the bakery the group, Ana and Ben holders, Ana left holding steward and Ben member. The six faces it opens are shaded across the drawing up to each pair's next meeting. At the right their spins one by one: Ana and agora (Ana holds resident in agora), Ben and agora, Ana and Ben (no relation stands between them after it), Ana and the bakery." width="100%"></a><br><sub><b>What a founding encodes.</b> A group's founding is one event that opens a face for each pair of those present, shaded until each pair meets again. The spin of the face between a person and the new group says which position the person holds there.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-24-record-refused.jpg"><img src="../assets/gallery/koinonia-24-record-refused.jpg" alt="A refusal chosen, event 53 of 73: Chidi asked to answer and was refused, because the petition is decided by the office registrar; its row dashed with a ring at Chidi. Its one face, Chidi and agora, carries the atoms Chidi: author, in agora, answer, refused, agora: group, and Chidi holds resident in agora. Beneath, Just after it: 13 participants alive across the cut, 34 faces crossing it, 21 carrying a relation, drawn as a ring with chords, pink where a chord carries a relation, each participant with a defect ringed in amber." width="100%"></a><br><sub><b>A refusal, and the network just after it.</b> A request the rules refused is an event of the record. It is drawn dashed and seals nothing, with the fold's reason beside it. Cut just after an event, the complex is a network: the participants alive, the faces crossing the cut as chords, and the sum (⊕) of the spins about each participant its defect.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-25-value-made-together.jpg"><img src="../assets/gallery/koinonia-25-value-made-together.jpg" alt="The hall of the bakery, part Value Made Together: its charter keeps 1/10 in its common fund and divides the rest by shares (Ana 1, Ben 1, the ovens 2). A reading of 100 loaves made with the bakery 3 and Chidi 1, in proportion: all 100 loaves accounted for; Ana 33.75, Ben 33.75, Chidi 25, the bakery's common fund 7.5 (15/2). How it flows, in eight steps: the venture to Chidi 25 and to the bakery 75; the bakery to its common fund 15/2, to Ana and Ben 135/8 each and to the ovens 135/4 by shares; the ovens to Ana and Ben 135/8 each, equally." width="100%"></a><br><sub><b>Value made together.</b> A value made by a group and a person is divided at the venture, then down the groups by each charter's own division, here the bakery's shares and the ovens' equal parts, to the persons who answer for it. Every amount is an exact rational, and the whole is accounted for. It is a reading: nothing is paid.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-26-record-reader.jpg"><img src="../assets/gallery/koinonia-26-record-reader.jpg" alt="The record as Chidi reads it, with a key of Chidi's own: You read the admitted acts, and the refused requests and readings of chidi; no positions in ana-household, which shows its holders to its members alone. 69 events (4 withheld from this view), 14 participants, 167 faces, a code of 55 atoms, the same head as the keeper's. The last event chosen, event 69 of 69: Ana recorded 45 paid by the bakery into the fund, a share of a value made together, in the ovens, with the bakery named as from." width="100%"></a><br><sub><b>Each reader their own view.</b> The keeper reads every event. A person with a key reads the admitted acts with their own refusals and readings. No one sees positions where a group shows its holders to its members alone. The head is always the whole record's, and what is withheld is counted.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-27-record-night.jpg"><img src="../assets/gallery/koinonia-27-record-night.jpg" alt="The record by night: the same spacetime and the bakery's admission on aubergine, the worldlines and relations in a lightened pink, the meetings in a pale green." width="100%"></a><br><sub><b>By night.</b> The record keeps the page's deep pink for groups and relations, by day and by night.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/koinonia-28-value-paid.jpg"><img src="../assets/gallery/koinonia-28-value-paid.jpg" alt="The bakery's hall, part Realised And Paid: It keeps a fund, now holding 70 loaves; shares are carried into whole loaves by Hamilton's method; it hosts the venture bread (by shares, keeping 1/10). A form to realise a value. Each tranche's standing: bread 100, kept 10, with persons 45, in transit 0, owed 45; bread 60, kept 6, owed 54. It owes: Ana 14 loaves, Ben 13, the ovens 27, with a key Pay the division. Beneath, the bakery's record: ana realised 100 of the venture bread into the fund; ana paid ana 23, ben 22 and the ovens 45 from the fund, the division of a value made together; ana realised 60." width="100%"></a><br><sub><b>Value realised and paid.</b> A value realised is a deposit into the group's fund. Its division is apportioned into whole loaves and paid, part by part, by whoever the norms of access empower: here the steward, Ana. Ben's attempts were refused. The ovens record what reached them, and the ledger read from the records shows what each tranche became and what is still owed.</sub></td>
<td width="50%" valign="top"></td>
</tr>
</table>

## 58. Formal Semantic Verification and International Legislation

Space-agnostic semantic reasoning (`hermeneia`, [ADR 0185](../development/decisions/0185-lean-categorical-verification-and-hermeneia.md)), categorical and Lean 4 + Mathlib4 verification (`kategoria`, `apodeixis`, `formal/lean/`), offline local neural and small-LLM Grade C adapters (`api/python/science/neural_reasoner.py`), and the activated `domains/legislation` height-1 bridge over `law` and `policy` ([ADR 0187](../development/decisions/0187-multi-space-reasoners-and-legislation-activation.md)). Every diagram, Lean 4 `#print axioms` audit, GPU Lipschitz enclosure, verbatim small-LLM output, SHA-256 digest, and drafting impact verdict below is drawn directly from live prototype runs on 29 November 2026 anchored on UNCLOS 1982 Article 121(3) and VCLT 1969 Articles 31–33.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/legislation-01-categorical-proofs.jpg"><img src="../assets/gallery/legislation-01-categorical-proofs.jpg" alt="Four categorical proof diagrams on warm paper: rival interpreters I1 and I2 breaking on artisanal islet, a four-forum multilingual Čech H1 obstruction ring with holonomy -1, a non-factoring coarse registry update square, and noncommutative survey and reclamation procedural paths." width="100%"></a><br><sub><b>Algebraic and categorical verification (Steps 1–2).</b> Four live SVG proof diagrams rendered from pure C++20 verdicts via <code>visualization/js/categories/proofs.js</code> and audited in Lean 4 v4.36.0 + Mathlib4 (52/52 <code>Noetarium.*</code> and 12/12 <code>CaseStudies.UNCLOS121</code> theorems, zero <code>sorry</code>, standard axioms only).</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/legislation-02-multi-space-neural.jpg"><img src="../assets/gallery/legislation-02-multi-space-neural.jpg" alt="Left: horizontal Lipschitz enclosure intervals for all-MiniLM-L6-v2 and thenlper/gte-small across four maritime features with Lean 4 above- and below-threshold real-number certificates. Right: verbatim t5-small output omitting economic life routed to needs_review without silent repair, above a table of four non-metric C++20 hermeneia adapters." width="100%"></a><br><sub><b>Multi-space reasoners and offline neural / small-LLM Grade C audit (Step 4).</b> Real offline local weights on CUDA (<code>all-MiniLM-L6-v2</code> with L = 0.7735, <code>thenlper/gte-small</code> with L = 0.3828, and <code>t5-small</code>) clamped unconditionally to Grade C: Lean 4 certifies real-number Lipschitz threshold bounds while anti-silent-repair catches <code>t5-small</code> dropping <code>economic life</code> from UNCLOS Article 121(3), beside four strictly non-metric C++20 <code>hermeneia</code> adapters (61/61 checks).</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/legislation-03-unclos-juridical.jpg"><img src="../assets/gallery/legislation-03-unclos-juridical.jpg" alt="Top: normative subsumption table across barren reef, artisanal islet, reclaimed outpost and inhabited island beside three rival SHA-256-sealed interpretation packages with separate adoption records. Bottom: two VCLT Article 31–33 reasoning trajectories both ending in rock_no_eez, one blocking voice_artisanal_fishers and one consulting it." width="100%"></a><br><sub><b>International law juridical reasoning and epistemic procedural justice (Step 5A).</b> Pure C++20 <code>domains/legislation/treaties</code> subsumption (<code>law::norms</code> + <code>law::sources</code>), 4-valued <code>SupportStatus</code>, 3-of-4 joint realisable archive, rival packages keeping institutional <code>AdoptionRecord</code> separate, and SHA-256-sealed <code>ReasoningTrajectory</code> comparison exposing stakeholder voice silencing even when two proceedings reach the same terminal ruling (<code>rock_no_eez</code>).</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/legislation-04-drafting-impact.jpg"><img src="../assets/gallery/legislation-04-drafting-impact.jpg" alt="Three side-by-side protocol impact cards for UNCLOS Article 121(3) amendments P1 DisjunctiveClarity, P2 NaturalCapacity and P3 JointStewardship comparing feature standings, multilingual gluing, legacy registry sufficiency, policy theory-of-change gaps, disturbed packages and stakeholder voices." width="100%"></a><br><sub><b>Legislative and treaty protocol drafting impact analysis (Step 5B).</b> Multi-dimensional comparison of three UNCLOS amending protocols (<code>domains/legislation/drafting</code> + <code>policy::change</code>, 30/30 C++20 checks): <b>P1</b> resolves ambiguity yet breaks legacy coarse-registry sufficiency (requiring a 3-class <code>H/~</code> upgrade, proved in Lean 4); <b>P2</b> keeps legacy records sufficient yet fails <code>policy::change</code> on excluded community compliance while blocking two local voices; <b>P3</b> establishes a tripartite <code>joint_stewardship_zone</code>, unblocks both community voices, and closes the policy gap.</sub></td>
</tr>
</table>

## 59. Norms Read from a Record

A norm is taken as a constraint on conduct, kept by that conduct, and a charter as one family of carriers that state constraints ([ADR 0210](../development/decisions/0210-norms-read-from-the-record.md), proposed; nomos's [decision 0021](../foundations/nomos/development/decisions/0021-norms-as-constraints.md); the theory note [norms-as-constraints.md](../domains/communities/theory/norms-as-constraints.md)). The regimes of the author's three-register formalism are produced in nomos's model of formation, and each is named by the profile from its run's record alone. Made by `research/experiments/2026-12-04-norms-as-constraints/run.sh`.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/norms-01-regimes.jpg"><img src="../assets/gallery/norms-01-regimes.jpg" alt="Ten small panels, each the share of the first act in the agents' memory over a run, with a coloured strip for the carrier in force and a wash where it is enforced. Custom and tacit norm look identical near 0.97; written and followed holds after the carrier is written; the dead letter stays near zero beneath its carrier; the capture holds at one under enforcement; the zombie falls once enforcement ends; internalised holds; interpretive capture falls after the ground changes under the old carrier; attuned rewriting holds under a second carrier; the contested run swings between zero and one as the carrier alternates." width="100%"></a><br><sub><b>Ten regimes, named by the record alone.</b> Each panel is a run of twenty agents reading three of the last ten acts. The curve is what they do, the strip the carrier in force, the wash enforcement. Beneath each, the regime of the formalism it stands for; above it, the marks nomos's profile gave its record. The custom and the tacit norm do the same; only the answers to their breaches tell them apart.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/norms-02-stochastic-stability.jpg"><img src="../assets/gallery/norms-02-stochastic-stability.jpg" alt="Two lines of the log ratio of the stationary probabilities of all stag to all hare against a falling error rate: without a carrier the ratio falls with slope two, so hare is kept; with a carrier of stag valued at two it rises with slope two, so stag is kept; dotted lines show the slopes the resistances predict." width="100%"></a><br><sub><b>Which convention a population keeps.</b> The stag hunt's exact stationary law (GTH elimination on 2⁸ memories) as the error falls. Hare is left by one mistake and stag by three, so hare is kept; a carrier of stag that agents value at 2 reverses the resistances, and stag is kept. A carrier no one values changes nothing.</sub></td>
</tr>
</table>

## 60. Scrutiny of a Law

A law and its variants are read under every admissible reading of their open terms and every regime their subjects' conduct settles to. Each is judged by criteria in the spaces their declarers chose, and compared only as those spaces license: never summed ([ADR 0211](../development/decisions/0211-scrutiny-of-laws.md), proposed; hermeneia's [decision 0002](../foundations/hermeneia/development/decisions/0002-evaluation-in-declared-spaces.md); nomos's [decision 0022](../foundations/nomos/development/decisions/0022-several-populations.md); the theory note [scrutiny.md](../domains/legislation/theory/scrutiny.md)). **The act scrutinised is invented**, stylised after public debate, no jurisdiction's statute. Made by `research/experiments/2026-12-04-scrutiny-of-a-law/run.sh`.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/scrutiny-01-standings.jpg"><img src="../assets/gallery/scrutiny-01-standings.jpg" alt="A grid of seven variants of an invented act in columns and seven criteria in rows. Each cell shows the values the variant reaches, in its criterion's notation (amounts as intervals, subsets and partitions of three kinds written with braces, levels of breach), a coloured bar and a word for its standing (clear in sage, arguable in amber, untenable in rose, or no threshold in grey) and what it turns on (open terms, history). Four variants are marked on the frontier." width="100%"></a><br><sub><b>Seven variants under seven criteria, each in its own space.</b> Amounts as intervals, kinds reached as subsets, like treatment as partitions, breach as a ladder, welfare in Pareto's order. The bar and the word give the standing against the declarer's threshold, and beneath it the open terms and the history it turns on.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/scrutiny-02-orders.jpg"><img src="../assets/gallery/scrutiny-02-orders.jpg" alt="Two Hasse diagrams of the seven variants. On the left, under the declared set orders, four variants are on the frontier and arrows run from enacted to no service charges and to listed, from taper to closed and from closed to closed, heavier. On the right, with like treatment judged by its worst, only closed, heavier and credit remain on the frontier and six covers form a longer chain." width="100%"></a><br><sub><b>A preorder, not a ranking.</b> Which variant improves on which, under the declared set orders (left) and with like treatment judged by its worst outcome (right): the frontier halves. "Closed, heavier" and "credit" stay incomparable, each better by different criteria.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/scrutiny-03-spaces.jpg"><img src="../assets/gallery/scrutiny-03-spaces.jpg" alt="Three lattices drawn as node-and-line diagrams with small coloured dots for the variants that reach each value: the five partitions of three kinds, with the coarsest ringed as the threshold and only the credit reaching it; the four subsets of the kinds not intended, the empty set ringed and reached by every variant but the credit; and a ladder of three levels of breach, some ringed." width="100%"></a><br><sub><b>Results in spaces without distance.</b> The partition lattice of like treatment (a lattice, not distributive), the Boolean algebra of kinds reached but not intended, the ladder of breach. Each dot is a value some variant reaches under some reading and regime; nothing is projected into the reals.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/scrutiny-04-enforcement.jpg"><img src="../assets/gallery/scrutiny-04-enforcement.jpg" alt="A grid of capacity of enforcement against penalty, cells amber where breach is arguable with two regimes and sage where it is clear with one. The amber region lies below a curve like a hyperbola; a solid and a dashed line from an independent integration trace its boundary, and a dotted hyperbola above it marks the noiseless bound. The example's closed variant lies in the amber, its heavier variant in the sage." width="100%"></a><br><sub><b>Where a closed text still leaves breach to history.</b> With both open terms fixed, breach turns on whether a first year was careful or lax wherever penalty × capacity is small: widespread relabelling dilutes detection. An independent integration of the two unlawful conducts agrees with the engine in all 60 cells.</sub></td>
</tr>
</table>

## 61. Language in Place and Relation

A corpus whose items are located in space and time and attest relations, whose materials are of any medium and whose languages may be made, with the relations' dynamics read on a map ([ADR 0215](../development/decisions/0215-language-in-place-and-relation.md), proposed; nomos's [decision 0023](../foundations/nomos/development/decisions/0023-relational-events.md)). The figures are drawn by `research/experiments/2026-12-05-language-in-place-and-relation/figures.py` from the experiment's results; the page is Glossotheca (`applications/glossotheca`, port 9250) on its Melbourne template, whose people, sayings and language Telari are invented and say so.

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-01-readings.jpg"><img src="../assets/gallery/glossotheca-01-readings.jpg" alt="Two horizontal timelines. Ana's love of the Flinders statue is a rose bar from 2025 with a sand band for March to May 2026 and rose after it to the end of 2026; Ben's love is a rose bar from 2023 to June 2026. Triangles mark instants read, each labelled with its date and state, some marked inertia." width="100%"></a><br><sub><b>A relation read, not stored.</b> Nothing in the corpus says Ana loves the statue: items attest it, and Chen reports that she did not in the spring of 2026. Read at an instant under a layer, the love holds, is contested where two attestations meet, ends where its holder says it ended, and holds by inertia from the end of the latest evidence. The people and sayings are invented.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-02-who-acts-first.jpg"><img src="../assets/gallery/glossotheca-02-who-acts-first.jpg" alt="Four columns of dots, the nearness coefficient in thirty records each. Three columns gather about the dashed line at 1.5; the third, the dyadic model on records drawn sender first, gathers near 0.1 with no interval covering 1.5. Beneath each, its mean, spread and coverage." width="100%"></a><br><sub><b>Who acts first decides what a fit means.</b> Thirty records of 640 invented visits to the City's works, drawn by a process that picks the pair at once or the resident first. The dyadic model loses nearness on the second (0.12 for 1.5); the model that conditions on the sender keeps it under both, at three times the spread. The theory note proves why (its Proposition 5.6).</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-03-shift.jpg"><img src="../assets/gallery/glossotheca-03-shift.jpg" alt="Three declining curves of a language's share from 2011 to 2062 under declared parameters, a dotted line of least squares through three squares, and three rose points at the censuses of 2011, 2016 and 2021 that rise and then fall." width="100%"></a><br><sub><b>Three censuses, one model, no estimate.</b> Mandarin's share against English only across the City's SA2s rose from 0.053 to 0.098 and fell to 0.076. Every path of Abrams and Strogatz's model is monotone, so no parameters fit it, and Glossotheca says so beside the curves its declared parameters draw.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-04-landscape.jpg"><img src="../assets/gallery/glossotheca-04-landscape.jpg" alt="Two panels of horizontal intervals by language with a rose diamond for each language's share at home. On the left every interval is short near zero with a long dashed bound to one, each read undetermined; on the right the intervals of invented sayings, each read within." width="100%"></a><br><sub><b>What a record does not say, a reading cannot.</b> The City's catalogue transcribes 93 inscriptions and names the language of none. Read as English or as nothing, they would show every language under-visible; read as what they are, they bound each language's share between nought and one, and every reading is undetermined (Manski's partial identification).</sub></td>
</tr>
</table>

### 61.1 Glossotheca

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-01-corpus.jpg"><img src="../assets/gallery/glossotheca-page-01-corpus.jpg" alt="The Corpus view: a list of items from the City's public art and the template's sayings at the left, a bar of reading above, and the project's description at the right." width="100%"></a><br><sub><b>The corpus.</b> 1,229 items in a list read under the bar above every view (grades, origins, holders, an instant, a horizon); each opens where it stands.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-02-item-utterance.jpg"><img src="../assets/gallery/glossotheca-page-02-item-utterance.jpg" alt="An utterance opened in place: its text, who said it and when, the relations it attests, and its recording drawn as a waveform with an anchored region." width="100%"></a><br><sub><b>An item and what it attests.</b> Ana's "I love this art." keeps the relation between the speaker and the work, its holder, basis, grade and valid time; its recording is anchored by a Media Fragment verified against the bytes. The sound is a formant sketch, said to be.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-03-item-sign.jpg"><img src="../assets/gallery/glossotheca-page-03-item-sign.jpg" alt="A sign of the invented language Telari opened in place, with its interlinear gloss, its photograph and its RDF, each a material held by its digest." width="100%"></a><br><sub><b>A made language on a wall.</b> A sign in Telari, invented, glossed by the Leipzig rules from the language's own grammar, its picture, its Turtle and its anchors kept as materials by their SHA-256.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-04-item-motto.jpg"><img src="../assets/gallery/glossotheca-page-04-item-motto.jpg" alt="A motto opened in place, its gloss, a waveform, and the RDF it was exported as." width="100%"></a><br><sub><b>A sentence drawn from a grammar.</b> The motto was drawn from Telari's weighted grammar with a seed and the grammar's digest, so that anyone can draw it again; its origin is told by ◇ and a word.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-05-atlas.jpg"><img src="../assets/gallery/glossotheca-page-05-atlas.jpg" alt="The Atlas: a map of the City of Melbourne's SA1s toned by a language's share at home, with the works of public art and the template's items as marks." width="100%"></a><br><sub><b>The atlas.</b> Each SA1 toned by its share of Mandarin at home (ABS 2021, G13), the City's works and the corpus's items placed, a place's precision coarsened where a protocol asks.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-06-relations.jpg"><img src="../assets/gallery/glossotheca-page-06-relations.jpg" alt="The Relations view: a ring of people, works and languages joined by lines, full where a relation holds and dashed where it holds by inertia; beneath, Ana's love of the statue as two bars on a line of time with a dotted span between them, and its three attestations listed: holds, denied, holds." width="100%"></a><br><sub><b>Relations at an instant.</b> Every relation of the kinds chosen read under the layer at the bar's instant, its state told by its line and in words. Beneath, Ana's love of the statue: <i>proposed</i> over all time, since its testimony is invented; held from March 2025, contested in the spring of 2026, where Chen's report that she no longer loved it meets her own word for the whole year, and held after it; each attestation with its grade and words.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-07-languages.jpg"><img src="../assets/gallery/glossotheca-page-07-languages.jpg" alt="The Languages view: Telari's phoneme inventory charted as the IPA charts it, its lexicon, a parse tree, and sentences drawn from its grammar." width="100%"></a><br><sub><b>A declared language.</b> Telari's phonemes, orthography, lexicon and grammar; a sentence parsed to its tree and gloss, and sentences drawn from a seed.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-08-analyses-landscape.jpg"><img src="../assets/gallery/glossotheca-page-08-analyses-landscape.jpg" alt="The Analyses view's landscape: Hill numbers for the two signs whose language is stated, then a table of languages on the City's walls against the census at home, each with its share of signs, its Wilson interval, its bound up to 99.8% with the 93 signs that name no language, and the reading undetermined." width="100%"></a><br><sub><b>The languages of a place.</b> Of 95 signs, 93 name no language: they are left out of the classes, since a language not said is no language, and Hill's numbers count the other two. Against the census, each language's share of signs is bounded up to its own signs with every undetermined one, so every census share falls inside its bound and is read undetermined.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-09-analyses-shift.jpg"><img src="../assets/gallery/glossotheca-page-09-analyses-shift.jpg" alt="The Analyses view's shift: the observed shares, a fit that says it is not identified and that the shares turn, and paths from declared parameters." width="100%"></a><br><sub><b>Shift between two languages.</b> Three censuses cannot identify three parameters, and Mandarin's share rises and falls, which no path of Abrams and Strogatz's model does: the page says both, and draws the path of declared parameters as a reading, not a forecast, with its fixed points and basins.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-10-analyses-relational.jpg"><img src="../assets/gallery/glossotheca-page-10-analyses-relational.jpg" alt="The Analyses view's relational events: coefficients with intervals, the held-out rank, and lives of relations by Kaplan and Meier." width="100%"></a><br><sub><b>Relational dynamics.</b> The relational event model fitted on nomos's <code>relational</code>: nearness 1.64 ± 0.19 where the invented visits were drawn at 1.5, a check of the method; the 128 held-out events ranked against a uniform guess; how long relations last, by Kaplan and Meier; where they stand by H3 cell.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-11-language-editor.jpg"><img src="../assets/gallery/glossotheca-page-11-language-editor.jpg" alt="The language editor: fields for a new language's phonemes, syllables, lexicon, affixes and grammar rules." width="100%"></a><br><sub><b>Making a language.</b> A new language declared on the page, read by the domain and refused, with its faults named, until it parses.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-12-atlas-night.jpg"><img src="../assets/gallery/glossotheca-page-12-atlas-night.jpg" alt="The Atlas by night: the City's SA1s in plum tones with items and works marked, and a relation's path drawn across the map." width="100%"></a><br><sub><b>The atlas by night,</b> relations drawn across the map between their holders' places and their objects.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/glossotheca-page-13-film-night.jpg"><img src="../assets/gallery/glossotheca-page-13-film-night.jpg" alt="The Corpus by night: a sign's photograph, its RDF, and a short video of the sign with its anchored interval." width="100%"></a><br><sub><b>Materials of any medium.</b> A photograph, a video with a temporal fragment anchored and verified, and the item's RDF, by night.</sub></td>
</tr>
</table>

## 62. Planets Crossing Their Stars

Planets looked for in the light of stars, by the astronomy domain's `transits` on tyche's periodic boxes ([ADR 0249](../development/decisions/0249-planets-crossing-their-stars.md), proposed; tyche's [decision 0039](../foundations/tyche/development/decisions/0039-periodic-boxes-and-trends-that-leave-them.md), proposed; the theory note [transits.md](../domains/astronomy/theory/transits.md)). Each light curve is Kepler's, four years of a star's brightness; every dip found is put to nine tests of what a planet would not do, and a dip that passes them is a candidate, no more. The figures are drawn by `research/experiments/2026-12-15-planets-crossing-their-stars/figures.py` from the [experiment's results](../research/experiments/2026-12-15-planets-crossing-their-stars/README.md).

<table>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/planets-01-kepler-10.jpg"><img src="../assets/gallery/planets-01-kepler-10.jpg" alt="Three rows. At the top, a star's measured brightness over four years in separate flat bands, one for each quarter, at levels from 500 to 575 thousand electrons a second. In the middle, the same light with its slow course taken away, a band about zero with dips to minus 500 parts in a million every 45 days. At the bottom, two folded dips with a box drawn through each: 173 parts in a million lasting about an hour and a half every 0.8375 days, and 440 parts in a million lasting about seven hours every 45.294 days." width="100%"></a><br><sub><b>Two planets in the light of Kepler-10.</b> The telescope turned every quarter, putting the star on another detector at another level (top). Its slow course taken away by a running trend that leaves short dips standing, the larger planet's transits can be seen by eye (middle). The search, told nothing, finds both planets among 160,000 periods: Kepler-10 b every 0.837491 days at 1.5 Earth radii and c every 45.2942 days at 2.4, where the published values are 0.8374907 days and 1.47, and 45.294301 days and 2.35 (bottom).</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/planets-02-far.jpg"><img src="../assets/gallery/planets-02-far.jpg" alt="Six panels of folded dips with boxes drawn through them, each on its own scale: Kepler-62 b at 5.71 days, 379 parts in a million from 198 transits; c at 12.44 days, 72 parts in a million from 97, the noisiest; d at 18.16 days, 846 from 62; e at 122.39 days, 646 from 10; f at 267.29 days, 412 from 4; and Kepler-452 b at 384.84 days, 175 parts in a million from 4 transits." width="100%"></a><br><sub><b>Six planets found blind, out to a year and more.</b> All five of Kepler-62's planets, searched to 300 days, and Kepler-452 b, searched to 400, found among some 236,000 to 261,000 periods with nothing else passed. Kepler-452 b crossed its star four times in the record, Kepler-62 c is shallower than a tenth of a part in ten thousand. These stars were used while the method was made, so they show only that it works where it was made.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="../assets/gallery/planets-03-trial.jpg"><img src="../assets/gallery/planets-03-trial.jpg" alt="Thirty-five rows of stars in four groups on a logarithmic axis of strength from 5 to 30,000. Stars with planets have filled plum dots, one for each planet, all to the right of each star's threshold tick near 7. Pairs of stars eclipsing each other have hollow grey rings, refused, some at strengths in the thousands, with two marked 0.72 d missed and 9.87 d missed, and one filled dot on KIC 2711114 marked wrongly: the star swings. Of the five pairs eclipsing beside a star four have filled dots. Stars with nothing known have thresholds and a few hollow rings only." width="100%"></a><br><sub><b>Thirty-five stars the search had not seen.</b> Chosen by a rule written before any was looked at, and searched once the method was fixed: every dip found, filled where it passed as a planet's. All fifteen objects on the planets' stars pass. Every pair eclipsing found is refused, for a second eclipse, its size or odd and even eclipses; two pairs whose light swings were missed. Four of the five eclipses of a fainter star beside the one looked at pass, which one light curve cannot refuse. Nothing passes on the stars where nothing is known. One dip passed wrongly, on a pair whose light swings, because two tests could not be asked: what that changed, and two later trials, are in the record.</sub></td>
<td width="50%" valign="top"><a href="../assets/gallery/planets-04-missed.jpg"><img src="../assets/gallery/planets-04-missed.jpg" alt="A grid of 24 cells, period from 0.5 to 50 days across and the planet's radius from 0.5 to 4 Earth radii up, coloured from pale to dark plum by the share found. The top rows read 100% throughout. Shares fall toward the bottom right: 88% and 70% at 15 to 50 days for 1 to 1.4 and 0.7 to 1 Earth radii, 58% at 5 to 15 days and 14% at 15 to 50 days for 0.5 to 0.7. Each cell gives its Wilson interval beneath." width="100%"></a><br><sub><b>What the search would miss on Kepler-10.</b> Fifty artificial planets in each cell, put into the star's own light at any phase and any height across the disc, and looked for by the same search, its threshold and its tests. Planets of 1.4 Earth radii or more are found almost always; below the Earth's size, and for planets that only graze the disc, the share falls with the period, to 14% at 0.5 to 0.7 Earth radii and 15 to 50 days. Kepler-10 is bright and quiet; on fainter stars, or stars whose light swings, the same planets are harder to find.</sub></td>
</tr>
</table>

## 63. Astronomy and Spaceflight

These figures come from the numerical models in the [astronomy and navigation survey](../domains/astronomy/theory/methods-survey.md). Each links to its model and assumptions. The [original six examples](../domains/astronomy/figures/) and the [next six experiments](gallery-experiments/) have C++ generators and Python renderers.

### 63.1 Three ways to share an orbit

[![Tadpole, horseshoe and quasi-satellite paths in a frame that turns with the planet](../assets/gallery/astronomy-resonance.png)](../assets/gallery/astronomy-resonance.png)

Three simulated bodies share the planet’s average orbital period. The star is gold and the planet is black. Each path spans 96 revolutions in the [circular restricted problem](../domains/astronomy/celestial_dynamics/). The apparent loop around the planet is a quasi-satellite orbit about the star.

### 63.2 Finding stars in an unlabelled field

[![Simulated detector image with twelve recovered stars and their measured position errors](../assets/gallery/astronomy-imaging.png)](../assets/gallery/astronomy-imaging.png)

An [image-reduction experiment](../domains/astronomy/astrometry/imaging.md) recovers twelve stars without their labels. Eleven reference stars set the coordinate transformation. The diamond marks an independent check. The axes on the right show differences in pixels.

### 63.3 One missed correction near the Moon

[![Position error and total velocity change through one Earth–Moon L1 orbit with and without a missed correction](../assets/gallery/astronomy-constrained.png)](../assets/gallery/astronomy-constrained.png)

The [controller](../domains/navigation/cislunar/constrained.md) recomputes a four-burn plan at each opportunity. Missing the first correction increases the simulated total from 6.94 to 10.44 mm/s. The model assumes perfect state knowledge and a 12 mm/s budget.

### 63.4 Stellar populations in one potential

[![Three distributions of stars give different radial density and velocity anisotropy curves](../assets/gallery/astronomy-populations.png)](../assets/gallery/astronomy-populations.png)

The [distribution function](../domains/astronomy/stellar_dynamics/) weights angular momentum by η. Higher weights suppress high-angular-momentum orbits. The populations have equal total number and move in the same spherical isochrone field.

### 63.5 Intrinsic alignments and cosmic shear

[![A comparison of shear power with and without intrinsic alignments, showing a few percent suppression](../assets/gallery/astronomy-lensing.png)](../assets/gallery/astronomy-lensing.png)

The [model](../domains/astronomy/large_scale_structure/survey.md) uses the same matter spectrum in both calculations. With the illustrated choice of source distributions and alignment strength, intrinsic alignments reduce the shear auto-spectrum more than the galaxy–shear cross-spectrum.

### 63.6 Listening to two detectors together

[![Timing and coherent likelihood for the two detectors during GW150914](../assets/gallery/astronomy-coherent.png)](../assets/gallery/astronomy-coherent.png)

The [network comparison](../domains/astronomy/gravitational_waves/coherent.md) uses GWOSC strain from Hanford and Livingston. The fixed waveform gives a peak coherent signal-to-noise ratio of 23.90 when Hanford trails Livingston by 7.01 ms. Each point uses the best fit over a grid of directions, orientations and arrival times.

### 63.7 Mixed modes in a red giant

[![Period spacing and rotational splitting across several acoustic resonances](../assets/gallery/matter-mixed-modes.png)](../assets/gallery/matter-mixed-modes.png)

The [synthetic star](../domains/astronomy/stars/asteroseismology.md) has 62 dipole modes. Their ordinary period gaps fall as low as 54.57 seconds. Stretching by the modeled trapping fraction recovers 79.32 seconds. The two rotation profiles have the same core rate, yet their splittings change in opposite directions near each pressure resonance.

### 63.8 Three sightings, two possible orbits

[![Two Kepler trajectories intersect three lines of sight before separating on the sky](../assets/gallery/matter-orbit-branches.png)](../assets/gallery/matter-orbit-branches.png)

Both [light-time corrected orbits](../domains/astronomy/astrometry/orbit_determination.md) explain all three synthetic positions. They put the body at distances of 0.444 and 1.119 au from the observer on day zero. Their predicted sky positions differ by 5.36° on day 67.

### 63.9 Recovering the acoustic pattern in matter

[![Acoustic power oscillations and correlations with the initial density before and after reconstruction](../assets/gallery/matter-reconstruction.png)](../assets/gallery/matter-reconstruction.png)

Two periodic simulations share the same initial phases. [Reconstruction](../domains/astronomy/large_scale_structure/reconstruction.md) raises the mean correlation with the initial density from 0.778 to 0.982 across the 26 plotted bands. The RMS error in the oscillatory to smooth power ratio falls from 3.31 to 0.37 percentage points. This figure uses narrower bands than the seven-shell regression test.

### 63.10 Reversing a radio pulse’s delay

[![Noisy dispersed pulse crossing a masked frequency band and the peak of its matched search](../assets/gallery/matter-burst.png)](../assets/gallery/matter-burst.png)

An [eight-millisecond pulse](../domains/astronomy/cosmology/dispersion.md#measure-the-delay) crosses 64 frequency channels. The fit recovers the injected start at 35 ms in the highest band and a dispersion measure of 75 pc cm⁻³. The peak signal-to-noise ratio describes the winning template. Estimating the false alarm rate requires repeated noise experiments.

### 63.11 Which radio bursts enter the sample?

[![Dispersion and optical depth along the line of sight beside an illustrative selection window](../assets/gallery/matter-electron-column.png)](../assets/gallery/matter-electron-column.png)

The [electron column](../domains/astronomy/cosmology/dispersion.md#integrate-and-fit-the-cosmic-contribution) reaches half its redshift-12 dispersion near redshift 3. Optical depth reaches its halfway point later along the same path, near redshift 4.6. In the separate population example, a cut between 500 and 850 pc cm⁻³ retains 71.7% of the bursts at redshift 0.65.

### 63.12 How smooth is the distance curve?

[![Posterior uncertainty bands for the difference between transverse distance slope and radial distance under two kernels](../assets/gallery/matter-expansion.png)](../assets/gallery/matter-expansion.png)

The [consistency test](../domains/astronomy/cosmology/expansion.md) uses twelve anisotropic [DESI DR2 measurements](../data/registry/desi-dr2-bao.json). At redshift one, changing the covariance kernel increases the inferred standard deviation from 0.63 to 1.65. Each band shows pointwise uncertainty at fixed prior parameters. Measurements at the six marked redshifts contribute to both curves.

### 63.13 An RR Lyrae star and its daily alias

A [five-filter period search](../domains/astronomy/variability/) uses 269 Stripe 82 observations of star 1019544. The preferred period of 0.62244675 days is close to the published 0.62244683 days. A second peak differs by about one cycle per day. For that period, points in the same phase scatter more widely. Holding out entire nights at fixed candidate frequencies also favors the longer period.

[![Folded u, g, r, i and z magnitudes at the preferred period and a competing daily alias, with fitted periodic curves](../assets/gallery/matter-stellar-alias.png)](../assets/gallery/matter-stellar-alias.png)

### 63.14 Transit depth from fitted pixels

The [Kepler-8 experiment](../domains/astronomy/photometry/#4-kepler-8-quarter-4) compares a fitted stellar profile on held-out images with the archive’s aperture sum. The median central dips across 24 events differ by 0.0032 percentage points. The agreement is conditional on the chosen timing and baseline windows. Neither curve corrects for every possible source of contaminating light.

[![Folded flux of Kepler-8 during transit and central depths for the fitted profile and aperture sum by event number](../assets/gallery/matter-kepler-pixels.png)](../assets/gallery/matter-kepler-pixels.png)

### 63.15 One redshift for several emission lines

The [blind search](../domains/astronomy/emission_lines/#two-sdss-observations) fits line groups and local continua together. The oxygen and nitrogen doublets help test the identification. The fitted shift differs from the catalog by −0.54 km/s for this object. Local fluxes can differ more strongly because the continuum models differ.

[![Oxygen, hydrogen and nitrogen peaks in an SDSS spectrum with the convolved joint fit and local continuum](../assets/gallery/matter-redshift.png)](../assets/gallery/matter-redshift.png)

### 63.16 How a transit changes over a long exposure

A [Kepler fit to four short-cadence events](../domains/astronomy/transit_inference/kepler.md) predicts fourteen later transits of TrES-2b. Holding the orbital parameters fixed, integrating over each long exposure reduces the residual χ² from 7,702.95 to 335.07. Both calculations fit a baseline in each later window.

[![TrES-2b flux with the exposure-averaged and instantaneous predictions and residuals for each model](../assets/gallery/matter-transit-exposure.png)](../assets/gallery/matter-transit-exposure.png)

### 63.17 Upper limits for a stochastic background

The [analysis of released O1–O4a cross spectra](../domains/astronomy/stochastic_gw/) uses a shared frequency mask and one uncertain calibration gain. Its 95% upper limits differ from the collaboration’s by as much as 10.7%. The calculation checks a simplified model and cannot isolate the source of that discrepancy.

[![Published and calculated gravitational-wave background limits at 25 Hz and their fractional differences across 27 power-law slopes](../assets/gallery/matter-gw-slope.png)](../assets/gallery/matter-gw-slope.png)

### 63.18 Velocities across the Pleiades

A [moving-cluster fit](../domains/astronomy/moving_groups/) uses astrometry to infer a common translation. The predicted radial component varies across the cluster. A subset of large discrepancies among 424 withheld spectra raises the RMS residual to 39.17 km/s even though the median absolute residual is 1.95 km/s.

[![Model radial velocities across 1,127 candidate stars and cumulative residual distributions for all available spectra and a precision subset](../assets/gallery/matter-cluster-radial.png)](../assets/gallery/matter-cluster-radial.png)

### 63.19 Testing the orbit after the telescope upgrade

For [HD 3651](../domains/astronomy/radial_velocity/), five visits set the new velocity offset. The eccentric fit cuts the root mean square error on the next 49 visits from 10.39 to 4.42 m/s. The gap around the predicted trough is visible in the phase coverage.

[![The later Keck visits miss the narrow velocity minimum. A cumulative error curve favors the eccentric fit.](../assets/gallery/matter-eccentric-test.png)](../assets/gallery/matter-eccentric-test.png)

### 63.20 Where the search would have pointed

Two [GW170817 localization maps](../domains/astronomy/localization/gw170817.md) put 90% probability in roughly 31 and 28 square degrees. Reusing the initial plan with the later map gives a modeled recovery probability of 21%. Reoptimizing raises it to 34%. The second map was unavailable at the time of the alert. Both schedules are hypothetical.

[![Sky maps, numbered discrete telescope footprints and the counterpart star, covered only in the later calculation](../assets/gallery/matter-host-fields.png)](../assets/gallery/matter-host-fields.png)

### 63.21 A common Crab spectrum across five instruments

In the [joint Crab Nebula analysis](../domains/astronomy/high_energy/crab.md), adding curvature improves prediction for each instrument held out in turn. With nominal energy scales, FACT needs a source multiplier near 0.75 and H.E.S.S. needs 1.32. Each range fixes the spectral shape learned on four other instruments. These differences have several possible explanations.

[![Log score gains from curvature and multipliers for source counts predicted for five instruments](../assets/gallery/matter-crab-counts.png)](../assets/gallery/matter-crab-counts.png)

### 63.22 Ten observations change a lag estimate

The [NGC 5548 study](../domains/astronomy/reverberation/ngc5548.md) retains the continuum and withholds the final quarter of the Hβ measurements. In season 12 restoring ten measurements moves the mean delay from 39 days to 11. Both estimates assume a six-day response width and the same finite grid.

[![Seasonal Hβ delay estimates before and after restoring the final line measurements, with a large shift in season 12.](../assets/gallery/matter-line-echoes.png)](../assets/gallery/matter-line-echoes.png)

## 64. Computational Chemistry

These experiments connect [molecular calculations](../domains/molecular-science/) to [bulk chemistry](../domains/chemistry/). The [reproduction guide](../domains/chemistry/figures/) explains how to generate the numerical data and figures.

### 64.1 Pulling the hydrogen molecule apart

[![Hydrogen molecule potential energy curves and their differences from full configuration interaction](../assets/gallery/chemistry-bond.png)](../assets/gallery/chemistry-bond.png)

The [two-electron calculation](../domains/molecular-science/electronic/) solves the singlet problem in a minimal Gaussian basis. Restricted Hartree–Fock misses the dissociation limit. The second-order correction eventually puts the energy below the exact value for that basis.

### 64.2 Energy and structure in a model liquid

[![Energy fluctuations over 12 ps and a peak at 0.371 nm in the pair distribution](../assets/gallery/chemistry-fluid.png)](../assets/gallery/chemistry-fluid.png)

The [periodic simulation](../domains/molecular-science/dynamics/) starts from a close-packed lattice. After thermal equilibration the bath is removed. The first peak in the pair distribution marks the preferred separation of neighbouring atoms.

### 64.3 Reconstructing a barrier from local samples

[![Overlapping restrained distributions and a reconstructed double-well potential](../assets/gallery/chemistry-umbrella.png)](../assets/gallery/chemistry-umbrella.png)

Each window favours one region of a known double well. The [multistate estimator](../domains/molecular-science/sampling/) combines the 13,200 independent samples. Agreement can be judged against the analytical curve.

### 64.4 Two ways to probe a solution

[![Ideal and activity-corrected acid titration next to a reversible cyclic voltammogram](../assets/gallery/chemistry-cells.png)](../assets/gallery/chemistry-cells.png)

On the left, [ionic interactions](../domains/chemistry/solutions/) change the pH during neutralization. On the right, an independent [electrode simulation](../domains/chemistry/electrochemistry/) reverses the voltage sweep and follows diffusion of the redox pair.

### 64.5 Pressure, temperature and composition

[![Vapour fraction and phase compositions of methane and ethane, and carbon monoxide conversion versus temperature](../assets/gallery/chemistry-phases.png)](../assets/gallery/chemistry-phases.png)

The [first calculation](../domains/chemistry/phases/) holds temperature fixed and finds which phases coexist. The [second](../domains/molecular-science/thermochemistry/) minimizes Gibbs energy for four specified gases. Other allowed species can change the conversion.

### 64.6 The liquid compositions after separation

A [liquid equilibrium fit](../domains/chemistry/phases/liquids.md) uses spectroscopy to estimate the two compositions that coexist when water and 2-methyltetrahydrofuran separate. The solvent-rich phase has a mean absolute error of 0.0049 in the fit with α = 0.30 and 0.0232 on the reserved chromatography measurements. The latter include higher temperatures and pressures. The model omits liquid pressure dependence.

[![Two phase composition curves against spectroscopy and chromatography data with the extrapolation range shaded](../assets/gallery/matter-liquid-branches.png)](../assets/gallery/matter-liquid-branches.png)

### 64.7 The last exit and the first arrival

[Alanine dipeptide simulations](../domains/molecular-science/kinetics/) give an example of two very different time scales. The first-passage mean includes returns to the starting state. A successful path begins at the last departure. Longer intervals between observations hide some of those returns.

[![Mean first-passage time with jackknife error bars in nanoseconds and successful path duration in picoseconds as the model lag changes](../assets/gallery/matter-passage.png)](../assets/gallery/matter-passage.png)

### 64.8 The speed correction in a molecular collision

A [nuclear wavepacket](../domains/molecular-science/quantum_dynamics/wavepackets.md) splits at an avoided crossing. Channel 0 has a higher potential on the right and a lower outgoing speed. Using the squared wave height alone overstates the transmitted fraction.

[![Nuclear density in two channels over time and the effect of the speed correction on transmission](../assets/gallery/matter-packet-speed.png)](../assets/gallery/matter-packet-speed.png)

### 64.9 Cloud condensation nuclei over the Southern Ocean

In the [ACE-SPACE comparison](../domains/chemistry/aerosol/ace.md), fitting two particle classes lowers the training error but raises the error on later observations. Fixed hygroscopicity 0.60 performs better at some setpoints. Returning 12 unusually concentrated spectra to the sample changes the results substantially.

[![Measured versus predicted concentrations and errors by supersaturation for three particle models](../assets/gallery/matter-aerosol.png)](../assets/gallery/matter-aerosol.png)

### 64.10 Two routes to the same simulation result

In the [benzene hydration calculation](../domains/molecular-science/reweighting/#benzene-hydration-example), the free energies for removing charges and turning off van der Waals interactions largely cancel. Reweighting and thermodynamic integration differ by less than their paired sampling error. The comparison with experiment exposes a much larger discrepancy.

[![Free energies in two decoupling stages and the discrepancy between two computational estimates and the experimental hydration energy](../assets/gallery/matter-hydration.png)](../assets/gallery/matter-hydration.png)

### 64.11 Nitrate isotope pairs from two instruments

The [errors-in-variables calibration](../domains/chemistry/isotopes/) allows both measurements to move within their uncertainty scales. Oxygen-18 measurements show greater residual dispersion than those scales explain, even after fitting a linear relationship.

[![Paired nitrogen-15 and oxygen-18 measurements of aerosol nitrate with uncertainty bars and calibration lines](../assets/gallery/matter-nitrate.png)](../assets/gallery/matter-nitrate.png)

### 64.12 What the heating curve reveals about solubility

The [binary alloy model](../domains/chemistry/alloys/) misses a measured first peak at 10 mole percent bismuth. Assuming lower solubility recovers that peak while increasing the average error for six liquidus measurements.

[![Liquidus temperatures beside the heat absorbed at the eutectic, with two alternatives for solid solubility.](../assets/gallery/matter-alloy-heat.png)](../assets/gallery/matter-alloy-heat.png)

### 64.13 A melting temperature from two pressure curves

Fit sublimation and vaporization together, withholding two fusion measurements in the [vanillin example](../domains/chemistry/thermonet/). Adding quadratic temperature dependence to heat capacity moves the melting point from 356.57 to 355.62 K. The quoted experimental value is 355.7 K. The estimated standard error for the enthalpy of fusion rises from 1.03 to 7.28 kJ/mol.

[![Temperature and enthalpy estimates with one standard error under five heat capacity and uncertainty assumptions](../assets/gallery/matter-melting-fit.png)](../assets/gallery/matter-melting-fit.png)

### 64.14 Can a decay model predict a weaker pulse?

Fit ten wavelength bands in a [perovskite film](../domains/chemistry/transients/film.md) with four shared decay modes. At one tenth the excitation fluence, changing just the amplitudes gives a late prediction error of 1.025. Fitting the shared dynamics again lowers it to 0.300 in the same signal units. Neither fit identifies the microscopic cause.

[![Late measurements near 775 nanometres and errors for ten spectral bands under two fits](../assets/gallery/matter-film-transfer.png)](../assets/gallery/matter-film-transfer.png)

## 65. From Molecules to the Microwave Sky

[Reproduce these nine figures](gallery-experiments/) or read the [method survey](chemistry-and-astronomy.md). Panels 4 and 6 use public telescope, survey and gravitational-wave observations. The other panels show calculated examples.

### 65.1 When a lower energy changes the spin

The unrestricted solution becomes favourable near 1.15 Å in STO-3G. Its increasing spin contamination explains why the lower curve still needs checking against the singlet calculation.

[![H₂ restricted and unrestricted energies, full configuration interaction and the spin expectation](../assets/gallery/matter-spin.png)](../assets/gallery/matter-spin.png)

### 65.2 Electrode kinetics in two experiments

Slower charge transfer separates the voltammetric peaks. The second panel probes the same rates with a small alternating drive at equilibrium. The source gives the distinct solution compositions.

[![Cyclic voltammograms and impedance spectra for three charge transfer rates](../assets/gallery/matter-electrode.png)](../assets/gallery/matter-electrode.png)

### 65.3 When a cloud vanishes against the sky

For a fixed 20 K cloud, the background reaches the gas temperature at z ≈ 6.34. The line loses contrast even though CO is present. Collision rates come from the Leiden Atomic and Molecular Database.

[![Carbon monoxide excitation and the transition from emission to absorption at three gas densities](../assets/gallery/matter-co.png)](../assets/gallery/matter-co.png)

### 65.4 A triangle of radio telescopes

The Event Horizon Telescope's high band on 11 April 2017 supplies 8,058 measurements. The circular mean over 395 selected triangles is 52.7°. The projected triangle changes through the night.

[![Measured M87 visibility amplitudes and simultaneous ALMA, SMT and LMT closure phases](../assets/gallery/matter-m87.png)](../assets/gallery/matter-m87.png)

### 65.5 A controlled imaging experiment

Here the phases are known. Subtracting responses to individual point sources removes the surrounding sidelobes. This synthetic field uses a separate set of 78 baselines.

[![A simulated point response, dirty image and Gaussian restoration of three point sources](../assets/gallery/matter-clean.png)](../assets/gallery/matter-clean.png)

### 65.6 The shape and scale of cosmic expansion

The left panel fits flat ΛCDM with free absolute scales. The right uses the low-spin GW170817 distance samples and the historical host velocity. These are separate analyses with different observables.

[![DESI and Pantheon+ matter-fraction profiles alongside a gravitational-wave Hubble posterior](../assets/gallery/matter-distances.png)](../assets/gallery/matter-distances.png)

### 65.7 Neutral hydrogen before the first stars

The pre-stellar model predicts an absorption minimum near 16.3 MHz. The calculation follows collisions, cosmological cooling and line opacity. It excludes later astrophysical heating.

[![Gas, spin and radiation temperatures with the predicted 21 centimetre global absorption spectrum](../assets/gallery/matter-hydrogen.png)](../assets/gallery/matter-hydrogen.png)

### 65.8 Motion across a temperature ladder

The same walker samples both wells. The second panel compares reweighted equilibrium probabilities with numerical integration. Uncertainties use synchronized blocks across all replicas.

[![A replica visits five temperatures and estimates the population of a metastable well](../assets/gallery/matter-exchange.png)](../assets/gallery/matter-exchange.png)

### 65.9 A molecular spectrum from motion

The two observables weight the modes differently. The peaks agree with a separate calculation of this force field. Its bend is about 747 cm⁻¹ higher than the [NIST gas-phase value](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=800).

[![Velocity and charge-current peaks near the bending and stretching frequencies of flexible water](../assets/gallery/matter-water.png)](../assets/gallery/matter-water.png)

## 66. Tensors, Photons and Fields

These [reproducible C++ experiments](gallery-experiments/README.md) use synthetic inputs. Each panel isolates an effect that can change how a calculation is interpreted.

### 66.1 Equal cut ranks, different geometric costs

Place three sites on a 3–4–5 triangle. At dimension 1,024 the diagonal costs 60 and the upper bound for a sum of three restricted wires falls below 59.51. The resulting separation depends on Theorem 1.1 of the [December 2026 preprint](https://github.com/openai/math/blob/main/preprints/Arithmetic-tensor-geometry-December-11-2026/README.md). [The derivation](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/arithmetic_tensor.md) explains the direction of the bound.

[![A positive gap first appears at ten bits among the sampled powers of two](../assets/gallery/matter-labels.png)](../assets/gallery/matter-labels.png)

### 66.2 Photon antibunching

After a photon leaves the two-level emitter, the pump must excite it again. The [counting calculation](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/quantum/open_algebra.md) gives a vanishing zero-delay correlation. Lowering the detector efficiency moves long-window count variance closer to the mean.

[![Recovery of the intensity correlation and count variance for two detection efficiencies](../assets/gallery/matter-counts.png)](../assets/gallery/matter-counts.png)

### 66.3 Mutual induction in a charged pair

[Induced dipoles](../domains/molecular-science/polarization/polarization.md) change the pair's energy and its response to a uniform field. The energy curve includes only induction. A minimum here gives no equilibrium bond length.

[![Direct and mutual polarization energies and the response parallel and transverse to the separation](../assets/gallery/matter-dipoles.png)](../assets/gallery/matter-dipoles.png)

### 66.4 What a partial sky does to polarization

A mask with two weighted caps mixes E into B even when the input B power vanishes. [Correcting the band coupling](../domains/astronomy/cosmology/spin_spectra.md) recovers the input powers in the ensemble mean. An individual realization still fluctuates.

[![Masked spin spectra and the recovered zero-mean B bands after coupling correction](../assets/gallery/matter-mask.png)](../assets/gallery/matter-mask.png)

## 67. Shape, Response and Motion

These [numerical experiments](gallery-experiments/README.md) use small models with known constraints. The [first](gallery-experiments/forms.cpp), [second](gallery-experiments/patterns.cpp) and [third](gallery-experiments/resonance.cpp) C++ programs check those constraints before plotting.

### 67.1 Circles and parabolas

A parabola touches the unit circle at two points when $p=-5/4$. Moving it slightly upwards produces four distinct real points. The [trace pairing](https://github.com/huangwanhong-maker/morphe/blob/2dc5b0eef3efa083a612c5e7dca3c163e9c2f660/algebra/finite_schemes.md) separates multiplicity from the number of distinct solutions. The two diagrams use the same rational polynomial system.

[![Two parabolas on a unit circle and the distinct real root count as the vertical shift changes](../assets/gallery/matter-intersections.png)](../assets/gallery/matter-intersections.png)

### 67.2 Heating a reacting gas

At each temperature the five gas amounts minimize Gibbs energy subject to atom balance. [Differentiating the equilibrium conditions](../domains/molecular-science/thermochemistry/sensitivity.md) gives the heat required as composition changes. At 880 K the sample needs about 361 J/K in equilibrium and about 78 J/K if its composition is held fixed.

[![Equilibrium composition and the difference between equilibrating and frozen heat capacities](../assets/gallery/matter-capacity.png)](../assets/gallery/matter-capacity.png)

### 67.3 Four cells exchange neighbours

A [T1 transition](../domains/developmental-biology/tissues/) changes which cells share the short edge in the middle. Its length and the outer boundary are fixed here. The total area stays at four while individual cell areas change by 0.48. Timing and direction of a biological rearrangement would require additional assumptions.

[![Two diagrams of an explicit T1 move with four labelled cells and their areas](../assets/gallery/matter-cells.png)](../assets/gallery/matter-cells.png)

### 67.4 Entanglement from a moving spin excitation

The [matrix product state](https://github.com/huangwanhong-maker/physis/blob/d610f9ed1f629179bdc09bf4fb2433fc2f381d9e/quantum/matrix_product.md) starts with the centre spin flipped. As the excitation spreads, a cut near the centre becomes entangled earlier than one near an end. In this sector the entropy equals the binary entropy of the probability on either side of the cut.

[![A probability map for an open spin chain and the entanglement entropies of three left blocks](../assets/gallery/matter-transport.png)](../assets/gallery/matter-transport.png)

### 67.5 Measuring curvature from angles

In the [hyperbolic plane](https://github.com/huangwanhong-maker/physis/blob/2564cf459f81704c30ab29fb1604417b478b9d90/geometry/hyperbolic.md) of curvature −1, the angular deficit of a geodesic triangle equals its area. The program calculates area from two side lengths and their included angle, measures the angle sum from tangent vectors, then checks the identity for 198 triangles.

[![Three hyperbolic triangles and the complementary curves of area and angle sum](../assets/gallery/matter-triangles.png)](../assets/gallery/matter-triangles.png)

### 67.6 Inferring the past from three tips

The [trait model](../domains/evolution/phylogeny/comparative.md) conditions on the same three synthetic measurements twice. The right panel adds a tendency to return to zero. The curves show conditional means along each branch, and the bands include uncertainty at both endpoints. They describe a distribution of possible histories.

[![Conditional mean and uncertainty along a tree under Brownian and Ornstein–Uhlenbeck models](../assets/gallery/matter-branches.png)](../assets/gallery/matter-branches.png)

### 67.7 Spiral packing on a flower head

On a spherical cap, repeated turns of $5/13$ of a revolution give exactly thirteen spokes. Changing the step by less than a degree to the golden angle gives a different [packing](../domains/developmental-biology/botany/). The minimum three-dimensional distance increases almost fourfold for these 377 points. The experiment fixes the radial placement and compares two angles.

[![Sites on a spherical cap form thirteen spokes or a close-packed spiral pattern](../assets/gallery/matter-spirals.png)](../assets/gallery/matter-spirals.png)

### 67.8 Two periods on a torus

[Harmonic forms](https://github.com/huangwanhong-maker/physis/blob/62961d8cdbb2122d9d275776cf36b92110efb561/geometry/periods.md) integrate to one around one loop and zero around the other. The resulting chart wraps at both seams. Warm colours identify triangles that take up a larger share of area in the chart than on the surface.

[![A triangulated torus and its periodic coordinates shaded by area change](../assets/gallery/matter-periods.png)](../assets/gallery/matter-periods.png)

### 67.9 Changing the potential of one wall

Two walls bound a [narrow slit](../domains/chemistry/solutions/confinement.md). The left wall stays at 40 mV. Equal potentials give a positive disjoining pressure, and opposite potentials give a negative one in this symmetric electrolyte. The curves on the right show the magnitudes.

[![Potential profiles and magnitudes of attractive and repulsive pressure in an electrolyte](../assets/gallery/matter-walls.png)](../assets/gallery/matter-walls.png)

### 67.10 Supporting a stellar density

[Inverting a Plummer model](../domains/astronomy/stellar_dynamics/distribution.md) gives a negative distribution at high binding energy when the anisotropy radius drops below three quarters of the scale length. The moderate model on the right predicts a different velocity distribution along each of the three observing directions.

[![Negative high-binding population in a radially biased model and three observable velocity profiles in a viable model](../assets/gallery/matter-orbits.png)](../assets/gallery/matter-orbits.png)

### 67.11 Coupled quantum oscillators

[Gaussian evolution](https://github.com/huangwanhong-maker/physis/blob/62961d8cdbb2122d9d275776cf36b92110efb561/quantum/gaussian.md) predicts the largest photon population for the largest reservoir squeezing. That same setting gives the largest transient peak in entanglement and the smallest late-time value among the three shown.

[![Photon number increases monotonically while logarithmic negativity oscillates and approaches different limits](../assets/gallery/matter-oscillators.png)](../assets/gallery/matter-oscillators.png)

### 67.12 Growth in two finitely presented groups

Four possible first moves and three non-cancelling choices at every later step give $4\cdot3^{n-1}$ distinct words of length $n>0$ in the free group on two generators. Once the generators commute, the corresponding shell of the square lattice contains $4n$ points. The [word automaton](https://github.com/huangwanhong-maker/morphe/blob/63eaa64080cb2806a72a87f793cb63b1c56cf6e5/algebra/rewriting.md) obtains these counts by excluding all reducible factors.

[![Distance shells of the square lattice and exact counts compared with a free group](../assets/gallery/matter-growth.png)](../assets/gallery/matter-growth.png)

### 67.13 Two vibrations shape a water spectrum

Ionization of water in its vibrational ground state can leave the ion with many different combinations of stretch and bend. In this [two-mode harmonic calculation](../domains/molecular-science/spectra/vibronic.md), one stretch quantum and eight bend quanta carry 5.92% of the total Franck–Condon weight. The circles show individual contributions. The band sums all 1,225 states with an illustrative Gaussian width of 260 cm⁻¹. Frequencies, displacement and mixing follow [Wang et al.](https://doi.org/10.1103/PhysRevX.10.021060).

[![Water ionization model showing probabilities of combinations of stretch and bend and the resulting broadened band](../assets/gallery/matter-vibronic.png)](../assets/gallery/matter-vibronic.png)

### 67.14 A second minimum on the hexagonal lattice

Identify opposite edges of each cell. Both have unit area and one source. Changing the lattice changes the critical points of the [periodic Green potential](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/geometry/flat_torus.md). The square has one minimum and two saddles. The hexagonal lattice has two minima and three saddles. The two colour scales agree and saturate at 0.9 so the divergence at the source leaves the valleys visible.

[![Contours of the Green potential on square and hexagonal flat tori with sources, saddles and minima marked](../assets/gallery/matter-green.png)](../assets/gallery/matter-green.png)

### 67.15 Where finite lattices agree

A [joint count of energies and magnetizations](../foundations/klimax/criticality/) gives the Binder ratio at every plotted temperature. The intersection shifts from inverse temperature 0.4916 for sides 2 and 3 toward 0.4454 for sides 6 and 7. Even exact counts have finite-size effects.

[![Binder ratios of five periodic square lattices and intersections approaching the infinite-lattice value](../assets/gallery/matter-binder.png)](../assets/gallery/matter-binder.png)

### 67.16 A threshold for independent windings

A [site percolation experiment](../foundations/klimax/criticality/percolation.md) follows cycles on a periodic grid. A single diagonal loop can wind along both axes. Here the positive contribution to the score requires two independent directions. The point where the score vanishes depends on grid size.

[![Differences in winding probabilities as occupancy increases and five estimated roots with Monte Carlo uncertainty](../assets/gallery/matter-winding.png)](../assets/gallery/matter-winding.png)

### 67.17 A shared input and an apparent slowdown

A [branching process with partial observation](../foundations/klimax/criticality/relaxation.md) generates 32 trials at a constant multiplier of 0.91. With a common periodic input the lag slopes suggest 0.975 after removing one overall mean. Removing the mean at each time across independent trials gives 0.902. This correction needs a reliable way to identify the shared input.

[![Repeated count series with a common oscillation and two estimates of persistence from twelve positive lags](../assets/gallery/matter-relaxation.png)](../assets/gallery/matter-relaxation.png)

### 67.18 A pulse and a bath with memory

Two simulations start with the same qubit and apply the same pulse at time 2. The [hierarchy of auxiliary states](https://github.com/huangwanhong-maker/physis/blob/fa65ee2e256e53021b111a3766f2deeb1d7a63e1/quantum/heom.md) retains correlations with the environment. Resetting those states after the pulse removes the return of coherence. At time 4 the two spin contrasts are 0.202 and 0.044.

[![Spin contrast after a pulse with and without retained bath memory and error against an analytic dephasing solution](../assets/gallery/matter-echo.png)](../assets/gallery/matter-echo.png)

### 67.19 Biasing a finite measurement record

The [detector model](https://github.com/huangwanhong-maker/physis/blob/4c386528500caccc9a6d2a35b87f55c695fa91a8/quantum/records.md) includes feedback and saturation. Scores of five and above occur with probability 0.00289 under the original dynamics and 0.05728 under the biased dynamics. A change of probability measure recovers the original likelihood of every record.

[![Distributions of a capped count total and the original, biased and reweighted probabilities of individual records](../assets/gallery/matter-photon-records.png)](../assets/gallery/matter-photon-records.png)

### 67.20 Snapshots and surviving paths

Activity on a [finite ring](../foundations/klimax/criticality/activity.md) eventually ceases. A late snapshot of surviving runs has more mass near extinction than a sample from the interior of a much longer surviving trajectory. The second comparison conditions on survival past the observation.

[![Survival and active fractions over time alongside two limiting distributions of the active count](../assets/gallery/matter-survival.png)](../assets/gallery/matter-survival.png)

### 67.21 An interaction between two periods

The [Riemann theta calculation](https://github.com/huangwanhong-maker/physis/blob/99642e725436b726beb5508ac420c346e9cf6f31/geometry/jacobian.md) uses the same characteristic and two diagonal entries in both panels. With a diagonal period matrix the sum separates into two odd functions. Their intersecting lines of zeros disappear when the off-diagonal coupling is introduced.

[![Equal-scale magnitude contours of a genus-two theta function for diagonal and coupled period matrices](../assets/gallery/matter-theta.png)](../assets/gallery/matter-theta.png)

### 67.22 A directional current hidden in binary data

A [two-level detector](../foundations/klimax/criticality/reversal.md) observes a biased walk. Its first three frames cannot distinguish forward from reversed trajectories in the stationary ensemble. Four frames carry information. Label errors and slower sampling suppress it.

[![A clockwise-biased six-state ring and the relative entropy of binary words of length two through eight](../assets/gallery/matter-camera.png)](../assets/gallery/matter-camera.png)

### 67.23 What a missed count changes

The [ordered correlations](https://github.com/huangwanhong-maker/physis/blob/b6b1f6439318cba6a3af72a96685acc31e2bd998/quantum/currents.md) of entries and exits decay at the same rate with different amplitudes. In a perfect record their count difference stays bounded. Independent missed events can make its variance grow with time.

[![Two ordered contact correlations and net current noise for three detection efficiencies](../assets/gallery/matter-contacts.png)](../assets/gallery/matter-contacts.png)

### 67.24 The slow difference between sites

A [two-site model](../foundations/klimax/fluctuations/indicators.md) approaches a spatial instability. Only the difference between sites slows. Its variance rises as the variance of the mean stays constant. An unknown constant at each sensor makes this slowly changing signal harder to distinguish.

[![Variance of a site contrast and mean, with expected evidence under known and unknown sensor offsets](../assets/gallery/matter-contrast-mode.png)](../assets/gallery/matter-contrast-mode.png)

### 67.25 A change of diagonals on a torus

The [refinement experiment](https://github.com/huangwanhong-maker/physis/blob/a4fc315b532ab17918f1a92e4015caa58d93a669/geometry/bending.md#mesh-refinement-and-limits) holds the sampled vertex positions fixed. Alternating diagonals change how barycentric areas weight the local curvature. With 8,192 vertices the integrated energy still differs by 12.5% between triangulations.

[![Curvature estimates in two rows of a mesh and three bending energy sequences as the torus is refined](../assets/gallery/matter-torus-bending.png)](../assets/gallery/matter-torus-bending.png)

### 67.26 Field zeros and a nonzero edge

The [first Lee–Yang zero](../foundations/klimax/zeros/) moves towards the real field axis on a square torus at its critical temperature. The one-dimensional comparison behaves similarly at first, yet converges to a nonzero distance. The right panel follows crossings of the first two zeros’ ratio at adjacent square sizes.

[![First imaginary field zero against number of spins and crossing temperatures for adjacent sizes of square lattices](../assets/gallery/matter-partition-edge.png)](../assets/gallery/matter-partition-edge.png)

### 67.27 What shuffling hides about a complex zero

Permuting each [simulated record](../foundations/klimax/zeros/#quantify-sampling-uncertainty) keeps its full histogram. The scatter of the fitted root between records is unchanged. Randomly mixing the observations across blocks lowers the estimated variance of the real part by a factor of about 15.

[![Scatter and covariance ellipses for partition zeros, and distributions of estimated variance using contiguous or mixed blocks](../assets/gallery/matter-block-variance.png)](../assets/gallery/matter-block-variance.png)

### 67.28 Predicting a spin echo with more pulses

The [noise model](https://github.com/huangwanhong-maker/physis/blob/7854d30e9370f161f6d7984673bcae75cacfe82a/quantum/noise.md) uses 250 measurements on a single spin in diamond. Eight frequency bands and a white floor allow a much closer prediction of the two dips on longer sequences. The approximate shape is more reliable here than the inferred height of any one frequency band.

[![Spin measurements at 48 pulses in two delay windows with predictions from a white floor and a banded noise spectrum](../assets/gallery/matter-diamond-delay.png)](../assets/gallery/matter-diamond-delay.png)

### 67.29 Do correlations help predict new pulses?

Fit a [two-interval quantum process](https://github.com/huangwanhong-maker/physis/blob/0e5d4a9b5a201ada4319c8d06bc5c472eb204f86/quantum/tomography.md) on 258 settings per device. Allowing correlations reduces deviance for 47 of 66 remaining settings in Queensland and 41 of 66 on IBM Perth. The comparison cannot separate physical memory from control and readout errors.

[![Paired multinomial deviances with the same pulse settings held out under each model.](../assets/gallery/matter-pulse-test.png)](../assets/gallery/matter-pulse-test.png)

### 67.30 An alert with almost a minute of lead

In a [heated tube](../foundations/klimax/warnings/experiments.md), issuing an alert 51.9 seconds before the pressure onset earns no credit under a two-second horizon. The faster ramp earns credit for a lead of 0.35 seconds only if a response that fast is feasible.

[![Log pressure amplitudes and change alerts for two rates of driving voltage increase.](../assets/gallery/matter-pressure-onset.png)](../assets/gallery/matter-pressure-onset.png)

### 67.31 Two nearby lines in a thermal environment

The [three-level calculation](https://github.com/huangwanhong-maker/physis/blob/92e2f69e5166886eb9eef11f94169f866762e2dd/quantum/thermal.md) lets the reservoirs respond to two distinct transitions or to a single cluster. At a splitting of 0.003 the resulting currents differ by almost a factor of nine. Resolving both transitions introduces a discontinuity at zero splitting. The larger splitting tests the limits of assigning a common energy.

[![Heat current and variance rate at four energy splittings under clustered and resolved descriptions](../assets/gallery/matter-heat-contact.png)](../assets/gallery/matter-heat-contact.png)

### 67.32 A steady or declining earthquake background

In the [Ridgecrest catalog](../foundations/klimax/triggering/), the fitted branching ratio is 0.838 with a constant background and 0.331 with Omori decay. For the declining background the later confidence set ends just below one. Omitting one event from a pair recorded a millisecond apart moves that endpoint above one. Neither calculation establishes criticality.

[![Training estimates with profile support and later confidence sets for two backgrounds and five selections](../assets/gallery/matter-aftershock-ratio.png)](../assets/gallery/matter-aftershock-ratio.png)

### 67.33 Consistency at two observed sites

A [filtered sensor network](https://github.com/huangwanhong-maker/morphe/blob/4e4ede1e930aed37e062dfcd9f7540fee079d47e/topology/persistent_sheaf.md) assigns a cost to disagreements between readings. Minimize over unobserved sites. At stage one the reduced form is 6(a − b)²/5. At stage two the equal pair (1,1) costs 20/29 even though the observations are unchanged. A hidden value is still free.

[![Contours of minimum weighted energy with a diagonal zero set on the left and a single zero on the right](../assets/gallery/matter-sensor-lifts.png)](../assets/gallery/matter-sensor-lifts.png)

### 67.34 A later quantum channel can recover information

The [driven qubit example](https://github.com/huangwanhong-maker/physis/blob/fb42249f9c2a6a71a4ce5766ffa0f91ea2a2a381/quantum/divisibility.md) tests whether physical processing of the earlier reduced output can reproduce the later one for all inputs. Between 1.5 and 3.08 the best approximation has half-diamond distance 0.533. An independently simulated measurement gives a lower bound of 0.484. This comparison concerns pairs of channels.

[![Minimum channel distances between five simulated times and a comparison of model, sample estimate and independent lower bound](../assets/gallery/matter-channel-relay.png)](../assets/gallery/matter-channel-relay.png)

### 67.35 One long road changes the hierarchy

The historical [five-city table](https://github.com/huangwanhong-maker/morphe/blob/34842e5a6aa9d77667e6a2a9e4e976e5419143e3/algebra/matroid_geometry.md#historical-road-distance-example) lists Cologne to Geneva as 1,662 km. A route through Paris totals 978 km. Keeping every entry, the best hierarchy needs a change of at least 574.5 km in one pair. Measuring errors as a percentage changes the set of optimal trees.

[![Ten pairs of cities with circles at tabulated distances and squares at the fitted ultrametric under two error criteria](../assets/gallery/matter-road-hierarchies.png)](../assets/gallery/matter-road-hierarchies.png)

### 67.36 What numerical refinement cannot fix

On the [unit three-sphere](https://github.com/huangwanhong-maker/physis/blob/1c4597b6f8c2b7e113f38372ef050f485e7e9d0d/geometry/cartan.md), the differences between successive transport calculations fall by roughly a factor of 16 as steps double. For a gyroscope in Earth orbit the numerical drift agrees with the circular formula to 0.001 milliarcseconds per year. The mission model differs by about 15 in the same units.

[![Convergence of the transported frame and displacement, then two circular calculations compared with Gravity Probe B](../assets/gallery/matter-frame-drift.png)](../assets/gallery/matter-frame-drift.png)

## 68. Environment, nature and resilience

The [methods survey](environment-and-resilience.md) relates the experiments to observation, infrastructure and adaptation decisions. Melbourne examples use gridded reanalysis, satellite imagery, municipal air sensors and a tree inventory. Freetown uses a public catastrophe model. Further comparisons draw on radar images of Mozambique, Melbourne train schedules and trade between 30 economies. The other examples use synthetic inputs.

### 68.1 Hot days and heavy rain in Melbourne

The [daily extremes calculation](../domains/climate/extremes/) counts 56 days in 2025 when the highest sampled hourly temperature exceeded its seasonal 90th percentile. The largest one-day rainfall in the 2009–2025 record was 60.6 mm in 2022. The largest five-day total was 93.7 mm in 2011. These are UTC days from a reanalysis grid near Melbourne. The ten-year reference through 2018 is a teaching example, too short for a standard climate normal.

[![Daily temperatures against seasonal thresholds in 2025 and paired rainfall maxima for 17 years](../assets/gallery/matter-weather.png)](../assets/gallery/matter-weather.png)

### 68.2 The same rain, a larger water deficit

Both synthetic years receive 1,110 mm of rain. A uniform 4 °C rise leaves the three-month standardized precipitation index unchanged. With fixed wind, relative humidity and sunlight, the annual balance of rain minus [reference evapotranspiration](../domains/climate/drought/) drops from −182 to −340 mm. Reference demand describes short grass under the FAO assumptions.

[![Precipitation index and cumulative water balance for two temperatures at the same rainfall](../assets/gallery/matter-drought.png)](../assets/gallery/matter-drought.png)

### 68.3 Where does the stormwater go?

A synthetic storm drops 63.25 mm on one hectare. A 500 m² [retention cell](../domains/hydrology/stormwater.md) cuts the volume above a drain capacity of 75 L/s from 126.6 to 61.2 m³. Of 1,298 g mobilized, 923 g leave the site, 258 enter soil and 117 are treated. The cell delays some discharge until after the four hours shown.

[![Outlet flows during a storm and a stacked mass balance for a tracer with and without retention](../assets/gallery/matter-stormwater.png)](../assets/gallery/matter-stormwater.png)

### 68.4 Smaller shortages over a longer period

Early rationing in this [reservoir experiment](../domains/hydrology/water_security.md) reduces the worst monthly shortfall from 13,200 to about 8,900 m³. Cumulative demand left unmet increases from 25,250 to about 31,840 m³. Both strategies meet the downstream flow target. Shortages span three and five observed months and are still underway in December.

[![Water stored each month and shortages for full requests versus early rationing](../assets/gallery/matter-water-security.png)](../assets/gallery/matter-water-security.png)

### 68.5 When fewer sightings reflect fewer visits

In season seven only 19.4% of 320 simulated sites record a sighting during their single visit. [Dynamic occupancy](../domains/ecology/occupancy/) uses repeat visits in other seasons to estimate imperfect detection. Smoothing across all 14 seasons gives 59.3% occupancy that season, near the simulated 59.4%. The interval holds the fitted parameters fixed.

[![Changes in sightings as survey effort changes, alongside estimated and simulated occupancy](../assets/gallery/matter-occupancy.png)](../assets/gallery/matter-occupancy.png)

### 68.6 Protecting habitat across futures

Eight possible sites contribute to three targets. With a budget of eight cost units, [maximizing the minimum](../domains/ecology/conservation/) raises the worst scenario's score from 29.3% to 54.7%. The weighted mean drops from 62.3% to 59.6%. Each budget allows a new portfolio, so increasing the budget can hurt a scenario when optimizing the mean.

[![Mean and worst-case conservation plans evaluated under three scenarios and at varying budgets](../assets/gallery/matter-conservation.png)](../assets/gallery/matter-conservation.png)

### 68.7 Where would one more monitor help?

The [air-quality surface](../domains/air-quality/monitoring.md) combines nine noisy readings with distance from a synthetic arterial road. On a 100 m candidate grid, adding one station near a cluster of residents cuts the variance of the population mean by 51% under the model. The peak concentration and the largest local uncertainty lie elsewhere.

[![Maps of fine particles, point uncertainty and expected variance reduction from an added station](../assets/gallery/matter-monitoring.png)](../assets/gallery/matter-monitoring.png)

### 68.8 How much damage comes from the worst years?

The [Freetown flood simulation](../domains/climate-risk/pathways.md#freetown-example) assigns losses to 1,715 of 10,000 years. Averaging across all years yields US$808,905. The worst hundred years account for 50.9% of losses. Annual total and largest-event return levels come from separately ranked series. The catalogue measures modelled risk.

[![Annual aggregate return levels and cumulative fractions of simulated losses for Freetown](../assets/gallery/matter-freetown.png)](../assets/gallery/matter-freetown.png)

### 68.9 Build now or wait for a signal?

In this [adaptation stress test](../domains/climate-risk/pathways.md#decisions-and-lead-times), a staged plan costs least under the two weaker forcings. Under the strongest forcing it commits to more protection in year five and delivers in year eight, then matches the full build's service. Building in full at the outset saves about $815,000 in that future. All three futures, local responses and costs are illustrative.

[![Group service interruptions over 30 years and total discounted costs under three forcing scenarios](../assets/gallery/matter-pathways.png)](../assets/gallery/matter-pathways.png)

### 68.10 Which observations survive the satellite mask?

The [Sentinel-2 comparison](../domains/geography/remote_sensing/) uses 20 m cells near Melbourne on 16 March 2020. Of 16,384 cells, 13,331 pass both the scene classification and reflectance screens. Their mean normalized difference vegetation index is 0.439. The display stretch affects only the visible image. Gray cells in the index map have unknown values.

[![Visible-band composite of Melbourne beside a vegetation index map with excluded cells in gray](../assets/gallery/matter-sentinel.png)](../assets/gallery/matter-sentinel.png)

### 68.11 A cluster sensitive to the reporting grid

The [conditional spatial scan](../domains/geography/scan/) compares short life assessments among 64,654 labelled city-managed trees, conditioning separately on street and park totals. Another 17,410 trees lack a written class. Shifting the 250 m grid by 125 m in both directions moves the strongest cluster. The 500 m grid also favours a different region from the original. All maps use the same set of search radii.

[![Three maps of Melbourne colour the fraction of trees in the shortest life class and outline a different winning region on each grid](../assets/gallery/matter-tree-grid.png)](../assets/gallery/matter-tree-grid.png)

### 68.12 Canopy structure and field plots

A [lidar calibration](../domains/ecology/forest/analysis/) trained on 16 synthetic plots gives a root mean square error of 19.51 Mg/ha when whole blocks are withheld. The four external plots span one hectare. Direct stock estimates for the six possible samples of two plots range from 14 to 110.5 Mg. Correcting a fixed map with sampled residuals narrows that range to 54.8–69.7 Mg here. Both procedures recover 62.25 Mg on average.

[![Predicted against measured aboveground biomass and six paired comparisons of direct and map-assisted inventory estimates](../assets/gallery/matter-forest-stock.png)](../assets/gallery/matter-forest-stock.png)

### 68.13 Which residents are inside both boundaries?

A western district occupies 50% of a square kilometre. On a separate depth raster, 48% of that square is flooded to at least half a metre. Multiplying the shares suggests that 240 of 1,000 residents are in the flooded part of the district. The [three-way intersection](../domains/geography/overlay/) gives 88. Both estimates assume a uniform population within the square.

[![A synthetic flood overlapping part of a district and exposure estimates as the district boundary moves east](../assets/gallery/matter-overlay.png)](../assets/gallery/matter-overlay.png)

### 68.14 Two warm days in Melbourne

[Four sensors](../domains/urban-science/thermal/) measured air temperature on 20–21 January 2025. Over the two 07:00–19:00 periods, Birrarung Marr recorded 24.8 degree-hours above 30 °C and Batman Park 10.8. Both cover all 24 hours. Siting, height and gaps complicate comparisons across devices. The four urban sites cannot establish an urban–rural contrast.

[![Two park temperature traces with daytime windows and a comparison of four sensors with coverage hours](../assets/gallery/matter-urban-air.png)](../assets/gallery/matter-urban-air.png)

### 68.15 Which water main should be repaired first?

[One crew](../domains/urban-risk-management/water/) can open the higher-flow branch first and leave 3.6 m³ unmet, or open the branch serving more people first and leave 4.5 m³ unmet. The latter reduces lost service from 225 to 150 equivalent person-hours. Each order restores full delivery after half an hour.

[![Unmet litres per second and residents without service over an hour under two repair orders](../assets/gallery/matter-water-repairs.png)](../assets/gallery/matter-water-repairs.png)

### 68.16 When does the reservoir fall short?

A [scenario search](../domains/policy/discovery/) on 1,681 [reservoir simulations](../domains/hydrology/water_security.md) flags demand of at least 15,000 m³ per month combined with June–December inflow at most 122.5% of baseline. On a shifted grid of 1,600 cases the rule finds 85.9% of failures. Of the cases it flags, 81.4% fail. The curved trade-off between supply and demand leaves errors near two opposite corners.

[![Training and held-out grids show missed failures on both sides of a rectangular rule and a region of false alarms](../assets/gallery/matter-failure-rule.png)](../assets/gallery/matter-failure-rule.png)

### 68.17 Cost and regret under uncertain probabilities

The [policy comparison](../domains/policy/robustness/) varies the probability mass that can move among four scenarios. At radius 0.20, plan A breaches the service requirement. Plan B has the smallest worst expected cost, 6.38 units. Plan C limits worst expected regret to 2.70 units compared with the best plan in each scenario. Increasing the radius further also rules out C.

[![Maximum expected loss and regret for three plans as the uncertainty radius grows, with infeasible choices dashed](../assets/gallery/matter-policy-regret.png)](../assets/gallery/matter-policy-regret.png)

### 68.18 Poverty in different futures

Eight households in a [synthetic survey](../domains/economics/distribution/) represent 26 people. At a line of six units, 26.9% of people have mean future welfare below the line. Applying the line in each future and averaging the resulting shares gives 30.8%. A household with current welfare of 20 still has a one-in-four chance of falling below six in this example.

[![Household poverty probabilities and two different ways to aggregate poverty rates under a range of thresholds](../assets/gallery/matter-household-risk.png)](../assets/gallery/matter-household-risk.png)

### 68.19 A radar change over Búzi

The [radar comparison](../domains/geography/remote_sensing/sar.md) uses 16,384 blocks of Sentinel-1 observations over Mozambique on 13 and 19 March 2019. Increasing the assumed number of independent looks narrows the model distribution for a given mean return. The same scene then produces more detections. These are candidates for further investigation. Several processes besides flooding can darken a radar return.

[![Three views of the same area with zero, 252 and 1,190 blocks flagged under three assumptions about speckle](../assets/gallery/matter-radar-looks.png)](../assets/gallery/matter-radar-looks.png)

### 68.20 One more change of train

Starting at Box Hill at 07:45, a passenger can reach 42 stations, including the origin, in an hour without changing trains. [Scheduled transfers](../domains/urban-science/journeys/) increase the count to 139 with one change and 158 with two. This calculation merges platforms and requires three minutes per change. It uses the published timetable for 2 December 2026, without actual delays or journeys to and from stations.

[![Stations around Box Hill shaded by minimum boardings and cumulative reachable stations by time allowed](../assets/gallery/matter-rail-access.png)](../assets/gallery/matter-rail-access.png)

### 68.21 Trade costs and consumption

In a [30-economy simulation](../domains/economics/equilibrium/), all international trade cost factors rise by 10%. Modelled real consumption per worker falls by 0.8% to 6.5%. A first-order approximation generally overstates the loss here. Only purchases inside the sample enter the calculations. This is a hypothetical shock to a one-sector model with fixed transfers.

[![Consumption losses against domestic purchase shares and comparison of local responses with the full nonlinear equilibrium](../assets/gallery/matter-trade-cost.png)](../assets/gallery/matter-trade-cost.png)

### 68.22 An unstable sequence of stable seasons

A [two-component community model](../domains/ecology/foodweb/#3-dynamics-and-perturbations) switches between two stable interaction matrices. When each season lasts one time unit, the full cycle has a dominant multiplier of 1.885. Averaging the two matrices first predicts decay instead. The coefficients are illustrative.

[![Growth across one cycle as the duration of a season varies and divergent predictions for a single perturbation](../assets/gallery/matter-seasonal.png)](../assets/gallery/matter-seasonal.png)

### 68.23 Missing pixels and connected patches

A [landscape analysis](../domains/geography/landscape/) follows connected patches in a 2.56 km square of Melbourne as the vegetation index cutoff changes. At 0.50 with four neighbors, the largest patch can range from 3,019 to 5,979 cells across completions of the missing data. The red ring marks the cell whose removal disconnects the most other pairs at that cutoff with unknowns inactive.

[![Map of cells meeting an NDVI threshold and lower and upper bounds on largest patch area for two definitions of adjacency](../assets/gallery/matter-landscape.png)](../assets/gallery/matter-landscape.png)

### 68.24 Which size distribution predicts later storms?

The [Melbourne rainfall comparison](../foundations/klimax/criticality/bursts.md) groups consecutive wet hours into events. Adding an exponential taper improves the conditional fit during training. Its log score on later events falls below that of the simpler power law in four of seven years.

[![Cumulative distribution errors for two rain event models and the difference in their predictive scores by year](../assets/gallery/matter-rain-events.png)](../assets/gallery/matter-rain-events.png)

### 68.25 Vegetation recovery between satellite visits

[Wallaby Creek satellite observations](../domains/geography/trajectories/) show a sharp decrease near the documented fire in 2009. The later growth pattern admits several plausible break dates. Forecasts from the model with breaks have larger squared errors over 2021–2025, even though their average log probability is higher.

[![Observed vegetation and a smoothed level before and after the fire, followed by two forecasts on a closer scale](../assets/gallery/matter-wallaby.png)](../assets/gallery/matter-wallaby.png)

### 68.26 How a coverage flag affects a service constraint

A [hypothetical adaptation rule](../domains/policy/pathways/) uses a reading to decide whether to expand again. One historical period contains a flagged annual mean. With that period included, the estimated chance of a breach rises above the illustrative limit under stressed probabilities. Omitting the period reverses the choice.

[![Five relative sea level histories and a 6.5 percent decision threshold compared with four modeled breach probabilities](../assets/gallery/matter-baltimore.png)](../assets/gallery/matter-baltimore.png)

### 68.27 How tightly does the past constrain the comparison?

A [California policy evaluation](../domains/economics/synthetic/) holds the date weights fixed and looks for other state weights that reproduce the fitted history. Even at zero tolerance, the mean difference can range from −17.28 to −11.69 packs per person per year. These bounds measure one source of sensitivity and leave the causal assumptions open.

[![California and a weighted comparison before and after 1989 with the feasible range of annual differences as donor constraints are relaxed](../assets/gallery/matter-donor-history.png)](../assets/gallery/matter-donor-history.png)

### 68.28 Where a connected patch is guaranteed

The [nested-mask calculation](../domains/geography/landscape/persistence.md) holds the threshold anywhere between 0.45 and 0.55. The dark core stays connected under every allowed perturbation. The orange area may join it. The curves count guaranteed patches at individual thresholds.

[![A side-connected 110.8 hectare core in Melbourne with possible extensions and counts across vegetation thresholds](../assets/gallery/matter-patch-core.png)](../assets/gallery/matter-patch-core.png)

### 68.29 The uncertainty of a small-area estimate

Two [count allocation models](../domains/geography/disaggregation/melbourne.md) preserve identical regional totals. Additional information on splits at a finer scale narrows intervals much more than it changes the error in the mean prediction.

[![Cumulative distributions of census interval widths and absolute errors in 1,967 areas in Melbourne West](../assets/gallery/matter-census-width.png)](../assets/gallery/matter-census-width.png)

### 68.30 Commuting, location and housing supply

In a [five-borough model](../domains/economics/commuting/#new-york-city-example), a hypothetical disruption changes the relative attractiveness of Manhattan as a workplace and residence. Additional housing reverses the sign of its rent response. The experiment excludes workers crossing the city boundary.

[![Modeled changes in employment and rents in each New York City borough under three transport and housing scenarios](../assets/gallery/matter-boroughs.png)](../assets/gallery/matter-boroughs.png)

### 68.31 When an oxygen interval misses the observation

A [stream metabolism model](../domains/hydrology/stream_metabolism.md#connecticut-field-comparison) receives the opening reading and environmental conditions for the rest of the day. Its nominal 90% bands cover just 38% to 61% of later readings across the five site-years.

[![One day of dissolved oxygen in a Connecticut river and observed versus nominal interval coverage in five tests](../assets/gallery/matter-stream-coverage.png)](../assets/gallery/matter-stream-coverage.png)

### 68.32 Can water reach the low terrain?

In the [Melbourne terrain tile](../domains/geography/terrain/#melbourne-tile-experiment), 5.62 km² lies at or below a test level of 2 m. Paths across cell sides connect 5.02 km² of it to the selected edge cells. The experiment assumes a fixed water level with unlimited supply and time.

[![Map of connected and isolated terrain on the Melbourne tile and cumulative area under two connection assumptions](../assets/gallery/matter-terrain-stage.png)](../assets/gallery/matter-terrain-stage.png)

### 68.33 Five ways to divide a catchment

Two [Freetown drainage calculations](../domains/geography/terrain/routing.md#freetown-comparison) route about 68–69% of the input to low cells. The sets of sites receiving at least 25 hectares of contributing area overlap by just 44% of their union. The five-way comparison varies the slope exponent and rule for flat areas.

[![Freetown contributing area under steepest flow and multiple flow with equal splitting over flat exits](../assets/gallery/matter-split-drainage.png)](../assets/gallery/matter-split-drainage.png)

### 68.34 What happens after a climate pattern changes?

The [Southwest decision example](../domains/policy/commitment/) pairs early dryness with hot summers in Colorado and New Mexico. The observed distribution in the later decade lies outside the design limits. The fixed plan then does better than the monitored one under the assumed loss model.

[![Joint summer temperature patterns and loss for fixed and monitored plans under design, adverse and later frequencies](../assets/gallery/matter-monitored-plan.png)](../assets/gallery/matter-monitored-plan.png)

### 68.35 A satellite column with two profile assumptions

In the [Athens comparison](../domains/air-quality/retrieval/#what-the-orbit-shows), the air mass factor changes while the observed scene stays fixed. The maps show tropospheric NO₂ columns. Estimating what people breathe at ground level requires a vertical profile and additional evidence.

[![Operational and CAMS-adjusted nitrogen dioxide maps for one TROPOMI orbit with common color limits](../assets/gallery/matter-athens-column.png)](../assets/gallery/matter-athens-column.png)

### 68.36 Predicting tree biomass at an unseen site

A [comparison at 58 harvest sites](../domains/ecology/forest/allometry/harvest.md) holds out one site at a time. The composite equation combines diameter with height and wood density. The right panel shows how much uncertainty is missed if trees sharing a site are treated independently. These are totals over the harvested sample.

[![Cumulative site prediction errors for two biomass equations and the ratio of uncertainty estimates with and without covariances](../assets/gallery/matter-harvest-errors.png)](../assets/gallery/matter-harvest-errors.png)

### 68.37 Warm water inside a larger grid cell

The [NOAA ocean comparison](../domains/geography/remap/) aggregates 0.25° analysed temperatures on 4 July 2024. Applying a 28 °C cutoff after averaging changes the area by −376,490 km². Transferring an indicator instead preserves the area of warm native cells.

[![Global maps of coarse sea-surface temperature and the fraction of ocean within each cell at or above 28 degrees Celsius](../assets/gallery/matter-warm-support.png)](../assets/gallery/matter-warm-support.png)

### 68.38 A common footprint for two overpasses

The [Athens comparison](../domains/geography/remap/swaths.md) gives each observed location equal weight per unit area after averaging any repeated observations there. Only 8,588 of 9,746 km² have measurements on both days. Tropospheric column changes can reflect atmospheric conditions and retrieval differences as well as emissions.

[![Footprint coverage on 20 and 21 June 2023 and local differences of tropospheric nitrogen dioxide where both visits have accepted measurements](../assets/gallery/matter-swath-change.png)](../assets/gallery/matter-swath-change.png)

### 68.39 A delayed outlet in a laboratory street

The [travel-time model](../domains/hydrology/response.md) routes simulated surface export to an outlet through the same fitted delay distribution in both experiments. This improves timing on two withheld rainfall rates. A conservative delay model cannot remove the remaining discrepancy in total volume.

[![Measured hydrographs and two predictions with and without delay in laboratory storms of 30 and 80 millimetres per hour](../assets/gallery/matter-outlet-time.png)](../assets/gallery/matter-outlet-time.png)

### 68.40 Earnings groups at home and at work

With [Rhode Island job pairs](../domains/urban-science/segregation/) the tract-scale estimate suggests greater separation at work. County estimates reverse this ordering. For overlapping neighborhoods the reversal falls between the tested 2 km and 5 km radii. Nominal earnings bands and the population of jobs can also change over time.

[![Home and workplace earnings divergence in Rhode Island at six spatial scales in 2019 and 2023](../assets/gallery/matter-jobs-scale.png)](../assets/gallery/matter-jobs-scale.png)

### 68.41 A funding comparison over later seasons

In a [Florida rainfall replay](../domains/policy/liquidity/rainfall.md), a single limit has the lowest modeled adverse upper-quarter cost. The contract allowing reinstatement has lower upper-quarter cost over 15 later seasons. Weather supplies the historical record. Bills, coverage and payment delays are scenarios.

[![Costs for four illustrative index contracts in adverse fitting conditions and later seasons with unchanged fitted resources](../assets/gallery/matter-funding-seasons.png)](../assets/gallery/matter-funding-seasons.png)

### 68.42 Forest change under alternate labels

The [2011–2016 forest assessment](../domains/geography/map_audit/nlcd.md) uses the same 4,629 reference locations for three different interpretations. The 75% comparison mixes primary and alternate responses. The lower line at right varies recorded interpretations adversarially. It does not describe sampling probability.

[![Estimated forest gains and losses, uncertainty of net change, and a sensitivity range that crosses zero](../assets/gallery/matter-forest-labels.png)](../assets/gallery/matter-forest-labels.png)

### 68.43 Forest exchange through long observation gaps

The [Harvard Forest reconstruction](../domains/ecology/flux/harvard.md) separately counts accepted observations, fills informed by similar weather and estimates relying on a seasonal model. The 120-day tests have higher prediction errors than the short omissions at all three turbulence thresholds.

[![Hours of observed and filled carbon exchange and root mean square errors after seven-day and 120-day omissions](../assets/gallery/matter-carbon-outages.png)](../assets/gallery/matter-carbon-outages.png)

### 68.44 Scholarship receipt and immediate enrollment

At a [Colombian eligibility cutoff](../domains/economics/cutoffs/evaluation.md), receipt rises more than enrollment. A test of a 35 percentage point local effect changes its conclusion as the curvature allowed in the two response curves increases.

[![Enrollment and subsidy rates versus score, and adjusted jump intervals at three curvature limits.](../assets/gallery/matter-cutoff-width.png)](../assets/gallery/matter-cutoff-width.png)

### 68.45 Eight bicycles and two service objectives

A [Dublin morning simulation](../domains/urban-science/bikeshare/dublin.md) compares 27,470 inventories. Improving the least reliable pickup or return service from 50.6% to 72.1% costs 1.49 extra expected denials. Station counts do not identify actual denied requests.

[![Station transfers before rush hour and the minimum service level under four policies.](../assets/gallery/matter-bikes-peak.png)](../assets/gallery/matter-bikes-peak.png)

### 68.46 Four sites to observe the equatorial Pacific

A [temperature reconstruction](../domains/climate/reconstruction/pacific.md) moves one southern sensor 60 degrees east. The largest expected error across outages and calendar months falls, while the average loss rises slightly. The instrument errors are simulated.

[![Shared and distinct sites of two designs, with three expected squared error comparisons.](../assets/gallery/matter-station-loss.png)](../assets/gallery/matter-station-loss.png)

### 68.47 A radar pair that closes no loop

A single pair ties one date to the rest of this [Envisat record near Etna](../domains/geography/deformation/). Adding or subtracting 28 mm on that pair moves one point in the recovered history without changing any loop residual.

[![Arcs connect 61 acquisitions. The same graph permits three different ranges on the highlighted date.](../assets/gallery/matter-radar-bridge.png)](../assets/gallery/matter-radar-bridge.png)

### 68.48 A satellite offset for each pass

Across 97 lakes, a [SWOT height calibration](../domains/geography/altimetry/swot.md) that accounts for repeat passes lowers average prediction error by less than half a millimetre on later dates. Storage at Calamus Reservoir is a separate test. Errors propagated from satellite height and area alone cover only one of 19 observed changes within 1.96 standard deviations.

[![Ranked changes in lake height error and observed residuals for storage change at Calamus Reservoir](../assets/gallery/matter-lake-passes.png)](../assets/gallery/matter-lake-passes.png)

### 68.49 When did the trees recover?

Compare [twelve ponderosa pines in Arizona](../domains/ecology/tree_rings/arizona.md) with their own average growth in the three years before 2002. Eleven return to that baseline at least once by 2007. Two reach it in consecutive years. Restricting the analysis to this cohort leaves out trees with incomplete baseline records.

[![Individual ring widths and their average alongside cumulative counts under two recovery definitions](../assets/gallery/matter-pine-recovery.png)](../assets/gallery/matter-pine-recovery.png)

### 68.50 Peaks between hourly observations

The [Charleston water level study](../domains/tides/charleston.md) uses the same tidal windows for two samples. Among 694 paired peaks the largest increase is 63 mm. Finer sampling raises the number of peaks strictly above 570 mm from seven to eight. Timing accounts for only part of the gap between a modeled exceedance count and the gauge record.

[![A histogram of increases in tidal peaks and the number exceeding each threshold under two sampling schedules](../assets/gallery/matter-tide-sampling.png)](../assets/gallery/matter-tide-sampling.png)

### 68.51 A lottery and a fitted rule for the same 71 places

The [National Supported Work calculation](../domains/economics/targeting/#national-supported-work) searches 259 feasible tree descriptions. Nominal and minimax regret criteria give identical offer probabilities under the assumed constraints. On held-out records the estimated gain over equal chances is 600 dollars per person. All three uncertainty ranges include zero.

[![Scenario gains relative to the best available rule and three intervals for a paired earnings difference](../assets/gallery/matter-training-rule.png)](../assets/gallery/matter-training-rule.png)

### 68.52 How far can a tree density map travel?

In the [Barro Colorado Island plot](../domains/ecology/distributions/forest.md), a flexible surface predicts interleaved cells well. Excluding nearby training sites reverses the ranking. On the buffered strips this model predicts 7,235 stems in total. The simpler area model predicts 3,680 against 3,604 observed. The left map uses all observations for illustration.

[![Tree locations and fitted intensity across a 50-hectare plot with prediction error under three spatial validation designs](../assets/gallery/matter-terrain-transfer.png)](../assets/gallery/matter-terrain-transfer.png)

### 68.53 A transfer held for up to a minute

The [Utrecht Centraal study](../domains/urban-science/reliability/utrecht.md) uses observed schedules with simulated passengers. The 60-second limit selected in January 2025 saves an average of 137 passenger-minutes per day in February under one load assumption. Leaving out 14 February reduces the average to just over two. The result depends on capacity, walking time and the clocks.

[![January maximum regret at five hold limits and changes in daily passenger time during February](../assets/gallery/matter-holding-cost.png)](../assets/gallery/matter-holding-cost.png)

### 68.54 Would equal allocation leave less unmet need?

In a [Burkina Faso maize example](../domains/climate-risk/harvest.md), the combined index delivers almost 11% of a unit limit on five later harvests. Spreading that spending uniformly each year reduces the remaining shortfall by 0.19 to 0.25 percentage points. Using weather alone reverses the comparison. Payments and the need proxy are hypothetical.

[![Payments relative to the design budget and changes in unmet need relative to an equal distribution of annual spending](../assets/gallery/matter-maize-support.png)](../assets/gallery/matter-maize-support.png)

### 68.55 Which particle measurements carry information?

Three [Baltimore aerosol fits](../domains/air-quality/receptor/) predict total mass from measured components. Removing sulfate raises the four-factor prediction error from 2.83 to 3.32 µg/m³. With sulfate, direct nonnegative regression reaches 2.54. The factor model offers additional structure at a cost in prediction accuracy here.

[![Measured and predicted particulate mass and errors when sulfate is observed, downweighted or missing](../assets/gallery/matter-sulfate-test.png)](../assets/gallery/matter-sulfate-test.png)

### 68.56 Where the fire comparison ends

A [satellite disturbance rule](../domains/geography/burn_scar/fires.md) trained near Las Conchas marks cells with persistent changes in reflectance. In the California window, restricting the comparison to cells at least half covered by non-background MTBS classes lowers specificity from 85% to 30%. A disturbance can occur below the chosen severity threshold.

[![A California grid of hits, misses and false alarms next to specificity inside and outside the mapped fire](../assets/gallery/matter-severity-window.png)](../assets/gallery/matter-severity-window.png)

### 68.57 Whose earnings can we compare?

In the [Job Corps extract](../domains/economics/principal/#job-corps-example), the equal-weight estimate bounds the average gain among those who would work either way between $1.85 and $19.74 per week. Allowing up to 1% in each stratum to work only without the offer admits a negative mean. These bounds depend on the sampling and earnings assumptions.

[![Intervals for average weekly earnings and the fraction gaining under seven selection and outcome definitions](../assets/gallery/matter-earnings-bounds.png)](../assets/gallery/matter-earnings-bounds.png)

### 68.58 What six indicators leave unknown

Withhold the aggregate poverty headcount in [67 complete World Bank records](../domains/social-provision/overlap/mpm.md). The range of feasible headcounts at fixed indicator rates spans almost 70 percentage points in Benin. An independence assumption misses eight reported rates by more than five points.

[![Intervals for 67 published headcounts and independence errors plotted against the interval width](../assets/gallery/matter-service-overlap.png)](../assets/gallery/matter-service-overlap.png)

### 68.59 One storm can dominate a control comparison

Replay [22 Berlin overflow events](../domains/civil-engineering/overflow/berlin.md) through a hypothetical storage tank. The fitted gate admits 40.1 kg more chemical oxygen demand than passive storage in training. The entire training gain comes from the eighth storm. Across the later ten events it admits 13.2 kg less.

[![Changes in admitted load by event and sensitivity to delayed readings, concentration errors and initial storage](../assets/gallery/matter-capture-gates.png)](../assets/gallery/matter-capture-gates.png)

### 68.60 Missing satellite readings and heat at depth

In the [Palau record](../domains/oceanography/reef_heat/palau.md), daily exposure reports recover the threshold status of all 154 hidden pixel-days. Weekly reports resolve none. In a separate calculation, the underwater record peaks at 7.49 °C-weeks against 4.52 at the surface for the same regional weights.

[![Cumulative distributions of temperature interval widths and heat exposure at the surface and at reef depth](../assets/gallery/matter-reef-records.png)](../assets/gallery/matter-reef-records.png)

### 68.61 Withholding a flight segment raises the error

On [16 March 2022](../domains/climate/moisture/arctic.md), the 22 usable HALO soundings give a transport RMS error of 42.8 kg m⁻¹ s⁻¹ when withheld individually and 181.6 when withheld in four consecutive groups. The largest miss comes 13.3 km from a site sampled five and a half hours earlier. Group omission changes both time and spatial coverage.

[![Arctic launch locations paired with prediction errors for individual and block omissions in time order](../assets/gallery/matter-arctic-flux.png)](../assets/gallery/matter-arctic-flux.png)

### 68.62 A rare plant can be missed even on a return visit

In the [Dutch meadow survey](../domains/ecology/survey/dune.md), one plan with a budget of 40 maximizes the smaller expected species count under two detection scenarios. It cannot observe all three rare taxa. Adding minimum detection requirements for each taxon raises the joint chance to 4% under cover-dependent detection.

[![Expected richness by plot count and joint detection of three rare taxa under two budget policies](../assets/gallery/matter-meadow-design.png)](../assets/gallery/matter-meadow-design.png)

### 68.63 Who crossed the poverty threshold?

Across [eight EHCVM comparisons](../domains/social-provision/overlap/mobility.md), hypothetical turnover of 10% can explain each change in the poverty headcount without anyone crossing below the threshold. For five economies the six indicator rates still require changes among continuing residents. The published tables contain no individual links.

[![Bounds on exits and the smallest fraction with a changed indicator profile at two assumed levels of retention](../assets/gallery/matter-survey-turnover.png)](../assets/gallery/matter-survey-turnover.png)

### 68.64 When humidity moves with the day

The [paired Ghent stations](../domains/climate/humid_heat/ghent.md) record different daytime wet-bulb temperatures. Permuting intact humidity profiles gives a wider spread of exposure counts than permuting each clock time separately. Derived from [Hellebosch et al.](https://doi.org/10.5281/zenodo.13785282), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

[![Wet-bulb temperatures over pavement and under canopy alongside two distributions of exposure counts.](../assets/gallery/matter-ghent-days.png)](../assets/gallery/matter-ghent-days.png)

### 68.65 How many crossings survive annual sampling?

In the [Niño 3.4 study](../foundations/klimax/passages/pacific.md), annual snapshots retain fewer than half the six crossings visible monthly, on average across starting phases. A seasonal reconstruction still falls short. The thresholds describe excursions in this index.

[![Observed and reconstructed counts by sampling interval with the distributions under quarterly and annual observation.](../assets/gallery/matter-pacific-crossings.png)](../assets/gallery/matter-pacific-crossings.png)

## 69. Credits

Section 63.19 uses [NASA Exoplanet Archive velocities](../domains/astronomy/radial_velocity/#hd-3651-and-the-keck-upgrade) from Fischer et al. and Howard and Fulton. Section 64.12 draws on [Božinović et al. (2021)](https://doi.org/10.2298/HEMIND210119021B) and the [NIST Bi–Sn assessment](https://www.metallurgy.nist.gov/phase/solder/bisn.html).

Section 67.29 uses the [UQ and Perth counts from Giarmatzi et al.](https://github.com/Christina-Giar/NMN-tomo/tree/154235f8bbf5e70eb71c325370a67b1894490452). Section 67.30 uses [Pavithran and Sujith](https://pubmed.ncbi.nlm.nih.gov/33754769/) pressure records distributed by [Bury and colleagues](https://github.com/ThomasMBury/deep-early-warnings-pnas/tree/d56b5df879efbd557dad38aca1281cd00dc404c9/test_empirical/thermoacoustic/data/thermo_experiments).

Section 68.44 uses the [Cattaneo, Idrobo and Titiunik replication release](https://github.com/rdpackages-replication/CIT_2024_CUP) of scholarship data from [Londoño-Vélez, Rodríguez and Sánchez](https://doi.org/10.1257/pol.20180131). Section 68.45 summarizes station reports from [Dublin City Council, Smart Dublin](https://data.smartdublin.ie/dataset/dublinbikes-api), [Creative Commons Attribution](https://opendefinition.org/licenses/cc-by/), with hypothetical transfers.

Section 68.46 uses a subset of [NOAA ERSSTv5](https://downloads.psl.noaa.gov/Datasets/noaa.ersst.v5/). Section 68.47 uses an Envisat sample from [KFTS-InSAR by Dalaison and Jolivet](https://github.com/ManonDls/KFTS-InSAR/tree/e18fa84cd16992db5e157d4312cca3295223f1f5/testdata).

Section 63.18 uses ESA Gaia DR3 through the Gaia Data Processing and Analysis Consortium and the [Pleiades candidate catalogue by Li, Pang and Tang](https://zenodo.org/records/6336049), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See the [selection and acknowledgements](../domains/astronomy/moving_groups/).

Section 68.37 uses [NOAA OISST v2.1](https://doi.org/10.25921/RE9P-PT57). Section 68.38 contains modified Copernicus Sentinel-5P TROPOMI data (2023), processed by KNMI. See [credits for the two passes](../domains/geography/remap/swaths.md). Section 68.39 uses resampled records from [WASHTREET by Naves, Anta, Suárez and Puertas](https://zenodo.org/records/3935914), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), with model predictions.

Sections 68.40–43 draw respectively on [US Census Bureau LODES](https://lehd.ces.census.gov/data/lodes/LODES8/ri/od/), [NOAA GHCN-Daily](https://doi.org/10.7289/V5D21VHZ), [USGS NLCD reference data](https://doi.org/10.5066/P96HHBIE) and [Munger and Wofsy (2024), Harvard Forest HF004 version 36](https://doi.org/10.6073/pasta/56c6fe02a07e8a8aaff44a43a9d9a6a5).

Section 63.17 uses [LVK release G2502630-v1](https://dcc.ligo.org/LIGO-G2502630/public) from the LIGO Scientific Collaboration, Virgo Collaboration and KAGRA Collaboration. See the [O1–O3](https://arxiv.org/abs/2101.12130) and [O1–O4a analyses](https://arxiv.org/abs/2508.20721).

Section 64.10 uses Ian Kenney’s [benzene trajectories and the experimental comparison](https://alchemtest.readthedocs.io/en/latest/gmx.html) distributed with alchemtest. Section 64.11 plots pairs from [W. W. Walters’ aerosol nitrate data](https://zenodo.org/records/17386838) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), with fitted calibrations.

Sections 67.26–27 use exact histograms and simulations. Section 67.28 uses [Martina et al. (2023)](https://doi.org/10.1088/2632-2153/acd2a6), with the [diamond spin traces](https://github.com/trianam/noiseSpectroscopyNV/tree/8fd086ca9b08ca7142ac441cb7c95999e58b3bee/experimentalData/experimental_data_2021/) and new fitted models.

Section 63.16 uses NASA Kepler observations of KIC 11446443 from [MAST](https://doi.org/10.17909/T9488N). Sections 67.24–25 are numerical examples with synthetic inputs.

Sections 68.32–33 use [Mapzen Terrain Tiles](https://registry.opendata.aws/terrain-tiles/) with SRTM and GMTED sources. See the [tile credits](https://github.com/tilezen/joerd/blob/master/docs/attribution.md) and [local source inventory](../data/registry/aws-terrain-tiles.json). Section 68.34 uses [NOAA nClimDiv](https://doi.org/10.7289/V5M32STR) with hypothetical service and cost assumptions.

Section 68.35 contains modified Copernicus Sentinel-5P data (2023) processed by KNMI, with CAMS regional information, supplied through [TEMIS](https://temis.pmc.knmi.cloud/airpollution/no2_cams.php). See the [retrieval credits and data description](../domains/air-quality/retrieval/). Section 68.36 uses the [harvest data](https://jeromechave.github.io/pantropical_allometry.htm) accompanying [Chave et al. (2014)](https://doi.org/10.1111/gcb.12629).

Section 63.15 uses an optical spectrum from the Sloan Digital Sky Survey, [DR17](https://www.sdss.org/science/publications/data-release-publications/), obtained through the [Science Archive Server](https://dr17.sdss.org/). See [survey acknowledgments](https://www.sdss4.org/collaboration/citing-sdss/).

Section 64.9 pairs [Schmale et al. particle spectra](https://zenodo.org/records/2636700) with [Tatzelt et al. cloud condensation nuclei](https://zenodo.org/records/4415495), ACE-SPACE, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The figure uses synchronized, screened observations and model predictions.

Section 68.28 contains modified Copernicus Sentinel data (2020) from [Earth Search](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_55HCU_20200316_0_L2A). Section 68.29 derives interval widths and errors from [2021 Census Mesh Block counts](https://www.abs.gov.au/census/guide-census-data/mesh-block-counts/2021), Australian Bureau of Statistics, © Commonwealth of Australia, [CC BY 4.0](https://www.abs.gov.au/website-privacy-copyright-and-disclaimer).

Section 68.30 uses the US Census Bureau’s [2016–2020 ACS commuting flows](https://www2.census.gov/programs-surveys/demo/tables/metro-micro/2020/commuting-flows-2020/). Section 68.31 uses [USGS Connecticut stream measurements](https://doi.org/10.5066/P9HW6IP1) from Izbicki and Morrison. The scenarios, model outputs and comparisons are independent analyses.

Section 64.7 derives kinetics from the [alanine dipeptide backbone dihedrals](https://markovmodel.github.io/mdshare/ALA2/) distributed by Freie Universität Berlin through mdshare. Section 68.24 aggregates [Open-Meteo historical weather](https://open-meteo.com/en/docs/historical-weather-api) from Copernicus ERA5 and related analyses, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Section 68.25 uses [Didan, MOD13Q1 V061](https://doi.org/10.5067/MODIS/MOD13Q1.061) through [ORNL DAAC site subsets](https://doi.org/10.3334/ORNLDAAC/1567) and [TESViS](https://doi.org/10.3334/ORNLDAAC/1600).

Section 68.26 uses annual relative sea levels from the Permanent Service for Mean Sea Level, 2026, [Baltimore station 148](https://psmsl.org/data/obtaining/stations/148.php). Section 68.27 uses the [synthdid Proposition 99 panel](https://synth-inference.github.io/synthdid/reference/california_prop99.html).

Section 63.14 uses NASA Kepler DR25 target pixels and aperture photometry from the [Mikulski Archive for Space Telescopes at STScI](https://archive.stsci.edu/missions/kepler/). NASA's Science Mission Directorate funded Kepler. Section 68.23 contains modified Copernicus Sentinel data (2020) from [Earth Search](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_55HCU_20200316_0_L2A).

Section 63.13 uses the [Stripe 82 RR Lyrae photometry of Sesar and colleagues](https://doi.org/10.1088/0004-637X/708/1/717) via astroML. Section 64.6 compares two measurement series from [Glass and colleagues, NIST ThermoML](https://trc.nist.gov/ThermoML/10.1016/j.fluid.2016.11.004.html).

Section 68.19 contains modified Copernicus Sentinel data (2019), processed by [Digital Earth Africa](https://docs.digitalearthafrica.org/en/latest/data_specs/Sentinel-1_specs.html). Section 68.20 aggregates train services from the Victorian Department of Transport and Planning's [GTFS Schedule](https://opendata.transport.vic.gov.au/dataset/gtfs-schedule), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Section 68.21 uses the 2006 cross-section of [Peter Herman's trade sample](https://gist.github.com/peter-herman/13b056e52105008c53faa482db67ed4a).

Section 68.14 uses a subset of [Microclimate sensors data](https://data.melbourne.vic.gov.au/explore/dataset/microclimate-sensors-data/) by the City of Melbourne, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The comparison masks gaps and conflicting values, interpolates and integrates by local clock window.

Section 68.10 contains modified Copernicus Sentinel data (2020) from [Earth Search](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_55HCU_20200316_0_L2A). Section 68.11 aggregates the [City of Melbourne Urban Forest inventory](../data/registry/melbourne-urban-forest.json), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

For section 68.1, weather data by [Open-Meteo.com](https://open-meteo.com/), from Copernicus ERA5, aggregated into daily and annual summaries as described in the [registry](../data/registry/open-meteo-hourly.json) and [method](../domains/climate/extremes/). For section 68.8, annual losses recalculated from the [Freetown Flood Risk Assessment](https://datacatalog.worldbank.org/search/dataset/0066934/freetown-sierra-leone-flood-risk-assessment), World Bank and JBA Risk Management with Freetown City Council. Both data sources are licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

Section 63.12 uses [DESI DR2 acoustic distances and covariance](../data/registry/desi-dr2-bao.json) from the [DESI Collaboration](https://arxiv.org/abs/2503.14738). Sections 63.7–63.11 use synthetic examples.

Section 65 uses data from the [Leiden Atomic and Molecular Database](https://home.strw.leidenuniv.nl/~moldata/CO.html), [Event Horizon Telescope Collaboration](https://github.com/eventhorizontelescope/2019-D01-01), [DESI](https://arxiv.org/abs/2503.14738), [Pantheon+](https://github.com/PantheonPlusSH0ES/DataRelease) and [LIGO and Virgo](../data/registry/gw170817-low-spin.json). The [experiment guide](gallery-experiments/) lists the inputs and numerical assumptions for each figure.

The screenshots are the infrastructure's, under its MIT licence, except the three that show Pangu-Weather's forecasts (§1.3: earth-15, earth-16 and earth-17). Those are shared under CC BY-NC-SA 4.0, the licence of the model's parameters: for learning and research, not for commercial use. The data in all of them keep their own licences.

| Data | Source | Licence |
|---|---|---|
| Base map | Natural Earth | Public domain |
| Relief | ETOPO 2022 (NOAA NCEI); ASTER GDEM (METI and NASA), shaded by NASA GIBS | Public domain; NASA, acknowledge |
| Forecasts and analyses | GFS and WaveWatch III (NOAA NCEP, via PacIOOS ERDDAP); AIGFS and AIGEFS (NOAA NCEP and EPIC, via Unidata THREDDS); OISST v2.1 (NOAA NCEI) | Public domain |
| Our AI forecasts | Pangu-Weather (Bi et al. 2023, *Nature* 619, 533–538), run from the GFS analysis at 0.25° (NOAA NCEP, NOMADS) | Model parameters CC BY-NC-SA 4.0; analysis public domain |
| Cyclone tracks and disaster alerts | GDACS (United Nations and European Commission JRC), relaying the warning centres | No reuse licence stated; provided "as is"; credited, and not a warning |
| Climate classes | Beck et al. (2023), *Scientific Data* 10, 724 | CC BY 4.0 |
| Climate normals | TerraClimate (Abatzoglou et al. 2018) | CC0 |
| Imagery of the Earth | VIIRS true colour, Blue Marble and Black Marble (NASA, via GIBS) | NASA, acknowledge |
| Country indicators | World Bank, World Development Indicators | CC BY 4.0 |
| Earthquakes | USGS ComCat | Public domain |
| Buildings, ways, water and land of any place | Overture Maps release 2026-10-21.0, from OpenStreetMap, Google Open Buildings, Microsoft and others | ODbL 1.0 |
| Estimated heights of buildings | GHS-BUILT-H R2023A (European Commission JRC) | CC BY 4.0 |
| Regions, cell by cell | Space2Stats (World Bank), with its sources' credits | CC BY 4.0 |
| Poverty and inequality | Poverty and Inequality Platform (World Bank) | CC BY 4.0 |
| Damage functions (§47.1) | Huizinga, de Moel and Szewczyk (2017), Global flood depth-damage functions, European Commission JRC, EUR 28552 EN | Reuse with the source acknowledged (Commission Decision 2011/833/EU) |
| Public transport in Melbourne (§52) | Department of Transport and Planning, Victoria, GTFS Schedule | CC BY 4.0 |
| Visitors in six European city-regions (§54) | Eurostat, tour_occ_nin2m, tour_ce_omn12, tour_occ_arn2, demo_r_pjanaggr3 and reg_area3 | Reuse with the source acknowledged |
| Regions' employment by NACE division (§55) | Eurostat, sbs_r_nuts06_r2 | Reuse with the source acknowledged |
| Prague's short-term rental listings (§54) | Inside Airbnb, snapshot of 20 September 2026 | CC BY 4.0 |
| Czechia's input–output table (§54.1) | Eurostat, naio_10_cp1750 | Reuse with the source acknowledged |
| Prague's employment by industry (§54.3) | Eurostat, nama_10r_3empers | Reuse with the source acknowledged |
| Local government finance (§51) | Eurostat, gov_10a_main, gov_10q_ggdebt and nama_10_gdp | Reuse with the source acknowledged |
| Freetown's flood risk | Freetown Flood Risk Assessment (World Bank, JBA Risk Management, Freetown City Council) | CC BY 4.0 |
| Miyako's hazards and refuges (§47) | The assumed tsunami and the largest assumed river flood, from the Hazard Map Portal (MLIT): 「ハザードマップポータルサイト」を加工して作成; the designated emergency evacuation sites: 出典：国土地理院ウェブサイト | The portal's terms, use credited; the GSI's terms, compatible with CC BY 4.0 |
| The ocean beneath a place | HYCOM ESPC-D-V02 (US Navy, via HYCOM.org) | Public release, distribution unlimited |
| Tectonic plates | PB2002 (Bird 2003), as converted by H. Ahlenius (Nordpil); motion NNR-MORVEL56 (Argus et al. 2011) | ODC Attribution 1.0 |
| GPS velocities and positions | Nevada Geodetic Laboratory (Blewitt, Hammond and Kreemer 2018) | None stated; supplied as is; cited |
| Earthquake mechanisms | Global CMT Project (Dziewonski et al. 1981; Ekström et al. 2012) | None stated; cited |
| The crust | CRUST1.0 (Laske et al. 2013) | None stated; cited |
| Ephemeris | JPL DE440 (Park et al. 2021) | Freely distributed |
| Maps of the bodies and the sky | Solar System Scope (INOVE), from NASA, JPL and ESA data | CC BY 4.0 |
| Detail of the Moon and Mars | LRO WAC (NASA/GSFC/ASU), Viking MDIM 2.1 (NASA/USGS), via NASA Trek | NASA, acknowledge |
| Stars | HYG v4.1 | CC BY-SA 4.0 |
| Galaxies | Karachentsev et al. (2013); Tully (2015); names from SIMBAD (CDS) | Published catalogues; cite |
| Station observations | METAR (NOAA Aviation Weather Center); NDBC buoys (NOAA) | Public domain |
| Best tracks of cyclones | IBTrACS v04r01 (NOAA NCEI; Knapp et al. 2010) | Public domain |
| ECMWF forecasts | IFS, AIFS and ENS open data (ECMWF) | CC BY 4.0; based on data and products of ECMWF |
| Need for assistance, income and unpaid care (§45) | ABS, 2021 Census of Population and Housing, General Community Profile, tables G17, G18, G25 and others, by SA1; ABS data used with permission from the Australian Bureau of Statistics | CC BY 4.0 |
| Participatory budgets (§50) | Pabulib (Faliszewski et al. 2023), Poland_Warszawa_2023 | No licence stated; results derived, the file kept in the cache |
| Deprivation of England's districts (§50) | Ministry of Housing, Communities and Local Government, English Indices of Deprivation 2025, File 7 | Open Government Licence v3.0 |
| Population | GHS-POP R2023A (European Commission JRC); for §44 its 1 km tiles of every epoch from 1975 to 2030 (Schiavina, Freire, Carioli and MacManus 2023), carried onto UTM grids | CC BY 4.0 |
| Degree of urbanisation | GHS-SMOD R2023A (European Commission JRC) | CC BY 4.0 |
| Major developments | City of Melbourne, Development Activity Monitor | CC BY 4.0 |
| Bicycle counts and bike routes | NYC Department of Transportation, Bicycle and Pedestrian Counts, Count Sensors and Bike Routes (NYC Open Data) | NYC Open Data's Terms of Use; no restrictions stated |
| Home sales, subway stations and parks | NYC Department of Finance, Annualized Sales; MTA, Subway Stations (data.ny.gov); NYC Parks, Parks Properties | NYC Open Data's and data.ny.gov's Terms of Use; no restrictions stated |
| Rodent inspections and complaints | NYC Department of Health and Mental Hygiene, Rodent Inspection (p937-wjvj); NYC 311, 311 Service Requests (erm2-nwe9) (NYC Open Data) | NYC Open Data's Terms of Use; no restrictions stated |
| Journeys to work between census tracts | LEHD Origin-Destination Employment Statistics (LODES) 8, US Census Bureau | Public domain (a work of the US Government) |
| Provinces | Natural Earth 1:10m admin-1 | Public domain |
| Climatology of the scores | NCEP/NCAR Reanalysis 1 (NOAA PSL) | Public domain |
| Sentinel-2 | Copernicus Sentinel-2 Level-2A, via Earth Search | Free and open; contains modified Copernicus Sentinel data 2026 |
| The human brain | MNI 152 ICBM 2009c nonlinear asymmetric (Fonov et al. 2011) and its FreeSurfer segmentation, via TemplateFlow | MNI: permission to use, copy, modify and distribute |
| Deep nuclei | MASSP 2.0 (Bazin et al. 2020); thalamic nuclei (Najdenovska et al. 2018), via TemplateFlow | CC BY 4.0 |
| Gyri | Harvard–Oxford cortical atlas (Makris et al. 2006), FSL | FSL licence, non-commercial |
| Cytoarchitectonic areas, fibre bundles | Julich-Brain 3.1 (Amunts et al. 2020); deep white matter (Guevara et al. 2012), EBRAINS | CC BY-NC-SA 4.0 |
| Networks | Schaefer et al. (2018), via TemplateFlow | MIT |
| The mouse brain | Allen Mouse Brain CCFv3 (Wang et al. 2020), Allen Institute | Allen Institute terms of use |
| EEG | EEG Motor Movement/Imagery Dataset (Schalk et al. 2004), PhysioNet | ODC Attribution 1.0 |
| fMRI maps | Individual Brain Charting (Pinho et al. 2018), via NeuroVault | CC0 |
| Genomes | NCBI RefSeq (O'Leary et al. 2016), via the E-utilities | Public domain under NCBI's policy; some sequences may carry their submitters' rights |
| Trade between economies | OECD, Balanced International Merchandise Trade Statistics (BIMTS), adjusted for re-exports | CC BY 4.0 |
| Exchange rates and the euro's deposit facility rate | European Central Bank, ECB Data Portal (EXR; FM) | Reuse with the source acknowledged |
| Policy rates | Bank for International Settlements, central bank policy rates (WS_CBPOL) | Use with the BIS cited as the source |
| Places of the economies | Natural Earth 1:50m admin-0, label points | Public domain |
| Satellites' elements | CelesTrak (T. S. Kelso), from the 18th and 19th Space Defense Squadrons' public catalogue | Distributed freely; CelesTrak credited |
| Earth orientation and leap seconds | IERS Rapid Service/Prediction Centre (Bulletin A), via the IERS Data Centre; Bulletin C, via IANA | Free of charge, the IERS cited; public domain |
| The Moon's orientation | DE440's lunar librations (JPL), via NAIF | Freely distributed |
| The geoid | EGM96 (NGA and NASA), via GeographicLib | Public domain |
| Terrain of the Earth | Mapzen's terrain tiles (Terrarium) on the AWS Open Data registry, from SRTM, 3DEP, ETOPO1, GMTED, EU-DEM, the UK Environment Agency's LIDAR and others | Each source's terms, attributed as Mapzen's list gives them |
| Terrain of the Moon | LRO LOLA gridded data records (NASA GSFC, PDS Geosciences Node) | NASA data, freely available |
| Imagery of the Earth, cloudless | Sentinel-2 cloudless 2016 (EOX IT Services GmbH) | CC BY 4.0; contains modified Copernicus Sentinel data 2016 |
| Names of the Moon's features | IAU WGPSN and USGS Astrogeology (the Gazetteer of Planetary Nomenclature) | Public domain |
| The geomagnetic field | WMM2025 (NOAA NCEI and the British Geological Survey) | Public domain (US Government material, 17 U.S.C. 403) |
| The sea's temperature | GHRSST Level 4 MUR (NASA JPL, PO.DAAC), via NASA GIBS | NASA, acknowledge |
| The Earth's interior | PREM (Dziewonski and Anderson 1981), beneath CRUST1.0 | Published model; cited |
| The ground's classes | CRUST1.0 (Laske, Masters, Ma and Pasyanos 2013): where it has water, ice and sediments | Published model; cited |
| The Moon's crustal field | T2015_449 (Wieczorek 2018, Zenodo 10.5281/zenodo.3873648), from the surface vector mapping of Tsunakawa et al. (2015) | CC BY 4.0 |
| Space weather | NOAA SWPC: the real-time solar wind (DSCOVR, ACE), the planetary K index, GOES's X-rays and protons | Public domain; SWPC credited |
| A city's record of events | City of Melbourne: the Census of Land Use and Employment (CLUE), the development activity monitor and event permits; the Victorian Heritage Database (Heritage Council of Victoria) | CC BY 4.0 |
| Pedestrian counts | City of Melbourne, Pedestrian Counting System (the archive of 2009–2022 and the live record since October 2024) | Counts: none stated, the City's open data CC BY 4.0; locations CC BY 4.0 |
| Buildings, streets and spaces of a city | OpenStreetMap contributors, through Overpass | ODbL 1.0 |
| Hourly weather | Open-Meteo, from ERA5 and the IFS | CC BY 4.0 |
| Public holidays | Nager.Date | Free for private and non-profit use; cited |
| The human body | BodyParts3D 4.0 (Mitsuhashi et al. 2009), © The Database Center for Life Science; names from the Foundational Model of Anatomy | CC BY 4.0 |
| A woman's body | The Human Reference Atlas (HuBMAP), 3D Reference Organ Set for United, Female v1.8, modelled from the Visible Human Female | CC BY 4.0 |
| Abdominal CT and its vessels' labels | The Medical Segmentation Decathlon, Task 08 (Antonelli et al. 2022; Memorial Sloan Kettering Cancer Center), cases 172 and 324 | CC BY-SA 4.0 |
| Time use, health, care and work in Europe | Eurostat: HETUS (tus_00age), healthy life years (hlth_hlye), EU-SILC (hlth_silc_06), life tables (demo_mlifetable), population (demo_pjan), EUROPOP2023 (proj_23np), labour market transitions (lfsi_long_q) | CC BY 4.0 (Commission Decision 2011/833/EU) |
| Buildings' material intensities | RASMI 20230905 (Fishman, Mastrucci, Peled, Saxe and van Ruijven 2024, *Scientific Data* 11, 418), Zenodo 10.5281/zenodo.10782341 | CC BY 4.0 |
| The EU's input–output table and air emissions | Eurostat: symmetric input–output tables (naio_10_cp1750), air emissions accounts (env_ac_ainah_r2) | CC BY 4.0 (Commission Decision 2011/833/EU) |
| Example water networks | EPANET's Net1 and Net3 (US EPA), from OpenWaterAnalytics' repository | Public domain (a work of the US Government); the repository MIT |
| The words of European Union law and of the Court of Justice's judgments | © European Union, EUR-Lex, from the Publications Office (Regulation (EU) 2016/679; Implementing Decisions (EU) 2021/914 and 2023/1795; judgments C-582/14, C-311/18 and C-413/23 P) | Reuse authorised with the source acknowledged (Commission Decision 2011/833/EU; EUR-Lex's legal notice; the Court's notice for its case law). Only the Official Journal as published is authentic |

| UNCLOS 1982 Article 121(3), VCLT 1969 Articles 31–33, and offline local neural encoders / small LLM (§58) | United Nations Treaty Series (UNCLOS 1982, VCLT 1969); locally cached HuggingFace weights (`sentence-transformers/all-MiniLM-L6-v2`, `thenlper/gte-small`, `t5-small`) | Public treaty texts; Apache 2.0 / MIT model weights |
| Languages used at home, and the City's works of public art (§61) | ABS Census of Population and Housing 2021, General Community Profile G13 by SA1 and the Time Series Profile T10 by SA2 (2011–2021), with ASGS SA1 boundaries; the City of Melbourne's Public Artworks, Fountains and Monuments | CC BY 4.0; CC BY 4.0 |
| The light of stars (§62) | NASA Kepler mission, long cadence, Data Release 25, from the Mikulski Archive for Space Telescopes (MAST) at STScI, doi:10.17909/T9488N; what is known of each star from the NASA Exoplanet Archive (`cumulative`, `q1_q17_dr25_stellar`), operated by the California Institute of Technology under contract with NASA | NASA science data, free of use; the mission, the archive and the data's DOI acknowledged |
| Hanford and Livingston strain for GW150914 (§63.6) | [Gravitational Wave Open Science Center](https://gwosc.org/eventapi/html/GWTC-1-confident/GW150914/v3/) (LIGO, Virgo and KAGRA), [data and references](../data/registry/gwosc-gw150914.json) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Filtered and combined into a delay scan. |

## 70. Making the Screenshots and Figures

The screenshots were taken with headless Chrome at 1600 × 1000 pixels, driven over the DevTools protocol, and saved as JPEG. The pictures of §41.1 were taken by the Law Studio's drive of its theories (`applications/law-studio/tests/drive-theories.mjs`, at 1500 × 940). Those of §41.2 were taken by its drive of doctrines (`applications/law-studio/tests/drive-doctrine.mjs --model`, at 1500 × 940), on a server with a store of its own, the model asked once from the page with the key kept in the settings folder. The pictures of §43 were taken by the plug-in's drive (`applications/urban-studio/tests/drive-evidence.mjs`), which lays out the example in a scratch store, alters a file on disk and places a claim. Those of §44 were taken by `applications/urban-studio/tests/drive-population.mjs`, which begins a project from the Melbourne template, steps through the four readings, places a source and runs the plan. Those of §45 were taken by `applications/urban-studio/tests/drive-needs.mjs`, which begins a project from the Melbourne template, chooses a strategy on the loop, runs ten generations from the page, opens a need, places it on the map, reads and tests statements of its own, and, with NEEDS_MODEL set, asks a language model once with the key kept in the settings folder. The four earlier pictures at the start of §57 were taken by Koinonia's drive (`applications/koinonia/tests/drive.mjs`, at 1560 × 980) on a society made by `run_case.py four --size 96 --rounds 35 --regime "provision with duty" --free-rider "reads standing"`, with the stand-in for the models. The figures of §38 are SVG drawings of the schema, rendered by headless Chrome on warm paper at 1500 × 950 pixels and saved as JPEG.

The ten views in §57.2 were taken on 2 December 2026 by the walk of Koinonia's civic page in headless Chrome (`applications/koinonia/tests/drive_civic.mjs`) at 1600 × 1000 pixels, over the society that `tests/seed_civic.py` seeds.

The seven views in §57.3 were taken on 3 December 2026 by `applications/koinonia/tests/shoot_record.py` at 1600 × 1000 pixels, from a fresh profile. The society is the one `tests/seed_civic.py` seeds, with the acts of `tests/seed_record.py` added: the bakery, the ovens within it, two refused requests and a reading, then the bakery's fund and the ovens' declared, a tranche of 100 loaves of the venture bread realised, Ben's payments refused, Ana's made, the ovens' receipt recorded and a second tranche of 60 left owed. The record is chosen by its address (`#/record?at=53`, the event's place in the record from nought). Chidi's view is read with a key of Chidi's own, asked of the node from the keeper's computer.

The four views in §57.1 were captured in headless Chrome from the live Koinonia site at a width of 1600 pixels. Each JPEG frames the relevant page panels. The trial records and roster come from the energy book, the work board from the SDG completion, and the commons and its annals from the recorded society `two-claude`.

The Earth Atlas keeps its view in the address, so each picture can be reproduced from its URL on the local server. For example:

```
http://127.0.0.1:8790/#p=globe&c=-32,36,3.25&s=wind.10m@gfs-forecast:speed&f=wind.10m@gfs-forecast&t=2026-10-22T12:00Z
```

- `p`: the projection.
- `c`: the longitude, latitude and distance of the view.
- `s`, `f`, `l` and `m`: the surface, the flow, the lines, and the model compared.
- `t`: the instant, in UTC.

The Body Atlas's pictures, at 1680 × 1000 pixels scaled to 1500 wide, were taken from its local server in the same way, each from a link that keeps the mode, the part chosen, the systems, the cut and the view, for example `http://127.0.0.1:8990/#m=sections&sec=sagittal:0:r` or `#m=body&p=FMA7205&v=430,330,1150,40,250,40`, and a key pressed by a script where a picture needed it (the coronal cut, the calibre, the isolation).

The Urban Science Workbench's pictures, at 1500 × 950 pixels, were taken from its local server in the same way, the clock's date and hour, the layers and the view set by a script in the page.

The Spiking Simulator's pictures, at 1500 × 950 pixels, were taken in the same way, each from a link that opens an example, runs it and opens a view, for example `http://127.0.0.1:8830/#preset=brunel-si-fast&run=1&from=300&to=360`: `preset` names the example, `run=1` runs it, `tab` opens a view, `from` and `to` (in ms) the span of the activity shown, and `threads` the threads used. The runs are deterministic, so each picture comes back the same.

The Complex Atlas's pictures, at 1500 × 950 pixels, were taken the same way from links that open a complex, a theory or a passage, for example `http://127.0.0.1:8850/#family=lattice-torus&n=12&m=12` (then **Run** in Fields), `#family=surface&genus=2` (the Net view), `#mode=generation&theory=matrix&order=2&stage=graphs`, `#mode=generation&theory=coloured-simplicial&order=3&stage=graphs` and `#mode=generation&theory=gft-boulatov&order=2&stage=graphs` (then a graph's **Its spin foam** and a vertex), and the passages of the Generation mode for the condensate and the quadrangulation. The engine's runs are seeded, so each picture comes back the same.

The History Complex's pictures, at 1500 × 950 pixels, were taken the same way from links that open a canon, a view and a date, for example `http://127.0.0.1:8870/#canon=europe-1785-1828&date=1814-11-15`, `#canon=vienna-1890-1938&mode=spin&time=events`, `#view=loom&canon=italy-1401-1564&focus=tie:julius2~michelangelo`, `#view=moment&canon=vienna-1890-1938&date=1934-12-31` and `#canon=integrated&time=events`, `#view=loom&canon=athens-470-322bc&focus=tie:alcibiades~athens` and `#view=record&canon=science-1543-1727`; a tour's step is `tour=4` with `open=1`, and the power is computed by its button in Readings. The engine's sampling is seeded, so each picture comes back the same.

The Genome Workbench's pictures, at 1500 × 950 pixels, were taken the same way, from links that open a view, a genome and a window. For example, `http://127.0.0.1:8890/#genome=ncbi:NC_000913.3&begin=3905000&end=3945000` (then the chip **predicted genes**), and `#align` (the example **Two reads of one place**, the schedule **WFA**). Also `#index`, `#reads`, `#assembly` and `#trees`; `#toolbox&tool=align-msa` and `#toolbox&tool=tree-build` (then **Example**); `#data` (then Ctrl K); and `#run`. The night theme is the moon at the foot of the rail. The simulations are seeded, so each picture comes back the same.

The Economy Atlas's pictures, at 1500 × 950 pixels, were taken the same way from links that open a view and what it shows, for example `http://127.0.0.1:8910/#map&year=2024&economy=USA`, `#map&year=2010&arcs=driven`, `#spacetime&from=2015-01&to=2026-06&currency=MXN`, `#production&table=three` and `#circuits&network=five`: `year`, `arcs` (`all`, `driven`, `circulating` or `none`), `shown`, `faces`, `labels`, `flowing`, `economy` (a place's id, ISO alpha-3 for the library's), `colour` (`wb:life_expectancy`, an indicator of the World Bank) and `dataset` for the map; `tool` for the toolbox (`#toolbox&tool=trade-gravity`, `#toolbox&tool=convergence`), each tool running its example, the picture taken once its answer is drawn and scrolled into view; `from`, `to`, `currency` and `dataset` for spacetime; `table` and `network` for the examples. The two pictures by night were taken after the day-and-night button; the gravity equation's after its run from its card, and the towns' after adding `examples/towns-places.csv` and `examples/towns-flows.csv` with the title "Towns of the North Sea (invented)", whose content gives the dataset its id, `#map&dataset=8587152f0c26514c`.

Cosmopoiesis's pictures, at 1500 × 950 pixels, were taken the same way, from a fresh profile, by driving the console from scripts of steps: its focus keys, its decks and pages, the theme, the layers, the figures' keys and their windows, and addresses typed into its address unit (`earth(51.4779 N, 0.0015 W, 92 m)`, `moon(43.31 S, 11.36 W)`, the step from Fuji above, `moon(7.5 N, 59.0 W)` for Reiner Gamma, `moon(26.13 N, 3.63 E)` for Hadley Rille, and points beneath the sea and the Andes). They were taken from a server of their own (`serve.py --port 8932`), whose acquisition is apart from that of a session in use. The page keeps the view of its body in focus in the address, `http://127.0.0.1:8930/#earth/30.00000/12.00000/20000000/0.0/0.0` (the body, the latitude and longitude in degrees, the range in metres, the heading and the tilt). The rover surveyed by lines, kinematic, with the truth's seed 1. Its instant is the present, so the sky, the readings and the counters differ each time the pictures are taken.

Tabula's pictures, at 1500 × 950 pixels, were taken the same way from links that begin a board with a template and keep nothing, for example `http://127.0.0.1:9010/?dry&template=market-analysis/where`, its modules then run from the left by a script in the page.

The Design Studio's pictures, at 1500 × 950 pixels, were taken the same way from a fresh profile, by a script in the page that uses the studio's own operations (`window.studio`): the example house, a scheme of rules chosen, a wall moved, a wardrobe moved; the eye set at places in its rooms; a place given by name (Kyoto, 35.00560° N, 135.76420° E), a lot traced on a building there and a house drawn and furnished on it. Headless Chrome draws them without a graphics card, so the pictures are as any machine would make them. Its driver by mouse and keys is `applications/design-studio/tests/drive.mjs`. The pictures of the outside and of the street were taken the same way: the example house's elevations, its roof made a hip of slate over brick and back; then a place given by name (Brooklyn, 40.67310° N, 73.97790° W), a lot traced on a building there, a house of two storeys drawn on it, the way nearest it taken in hand, its strips set out, and one neighbour raised.

The Category Studio's pictures, at 1600 × 1000 pixels, were taken the same way from links that open an example by day or by night, for example `http://127.0.0.1:9070/?theme=day&example=04-limits-in-a-lattice`, the sheet then moved to an answer and a card's keys pressed by a script in the page (`window.studio`).

The Urban Studio's pictures, at 1600 × 960 pixels, were taken the same way from a fresh profile: a project begun from the template *Melbourne's urban forest* through the server's API, its plan run from the page by `window.studio.runPlan()`, then each view selected and the map's layers set by a script in the page (`window.studio`), and two steps sent to the board by its own keys; the night picture from the same project with `?theme=night`. The Workbench's picture was taken from its local server with `?record=/data/urban-studio/exports/<project>-connectivity_current.json`, the record the Studio's key *In the Workbench* writes. The pictures of materials and water (§36) were taken the same way, each of the plug-in's three templates begun through the API and its plan run from the page.

The Dynamics Lab's pictures, at 1560 × 1000 pixels, were taken on 13 November 2026 by its driver, `node applications/dynamics-lab/tests/drive.mjs --gallery <a directory>`, which starts the Lab's server on a port of its own, opens each example in headless Chrome, waits for its studies, selects a system, brings one study to the head of the sheet and takes the picture; the eighteenth by night. They need no data.

Histos Harmonia's pictures, at 1600 × 1000 pixels, were taken on 14 November 2026 in headless Chrome from links that open the page as wanted, for example `http://127.0.0.1:9130/?theme=night&layer=proposed&object=equal-zhu&view=map` and, for a room, `…&object=meantone&room=practise`, with the server running on the domain's own record.

The Archive Studio's pictures, at 1500 × 940 pixels, were taken on 15 November 2026 by its driver, `node applications/archive-studio/tests/drive.mjs <the server> <a directory>`. The driver begins a project with the example archive through the server's API and walks the page in headless Chrome from a fresh profile: the wall, three reading rooms, the graph and a node's card, a query, the shapes, a refused text, the catalogue, and the wall by night.

The second stage's pictures were taken the same day by the same driver, against a server started with `--people`. It drives two pages: the keeper's at this computer, at 1500 × 940 pixels, and a contributor's, who came in by the link the keeper gave. It walks the deep zoom, a CIDOC CRM form, custody, coding, the arrangement and its journal, JSON-LD, a codebook and a harmonisation, a QCA run, the people of the archive, and the finding aid by night.

The Law Studio's pictures were taken on 2026-11-15 by `node applications/law-studio/tests/drive.mjs`, against a server started with `--people` on a store of its own, at 1500 × 940 pixels. The two pictures of a language model's proposals were taken with `--model`, which asks the provider once for each.

The Policy Studio's pictures were taken on 2026-11-16 by `node applications/policy-studio/tests/drive.mjs`, against a server on a store of its own, at 1560 × 980 pixels. The model's draft was asked once with `--model`; its two pictures were taken afterwards from the project it was kept in.

*From evidence to action*'s pictures were taken on 2026-11-19 by `node applications/urban-studio/tests/drive-engagement.mjs`, against a server on a store of its own, at 1560 × 1080 pixels: a project begun from the template *Freetown learning from Miyako*, its plan run, the example laid out, the ledger gathered and the turn run, blocks opened, a branch taken, the transfer assessed.

The pictures of §36.1, §47.1, §51, §52, §52.1, §53, §54, §54.1, §54.2 and §54.3 were taken on 2026-11-22 by `node applications/urban-studio/tests/drive-city.mjs`, against a server on a store of its own, at 1600 × 960 pixels. The driver begins each project from its template through the server's API and runs its planned steps from the page by `window.studio.runTool` (for Freetown, only the step of damage). It then selects each step, so that its note stands at the right, and shows one of its tables, charts or map layers.
The four plates of §58 were rendered on 29 November 2026 at 1560 × 980 pixels on warm paper by `python api/tests/render_legislation_gallery.py`, driving headless Chrome directly over live JSON, SVG (`visualization/js/categories/proofs.js`), Lean 4 (`CaseStudies/UNCLOS121.lean` and `Noetarium.*`), and offline local CUDA neural/LLM outputs (`all-MiniLM-L6-v2`, `thenlper/gte-small`, `t5-small`) without network access.

Glossotheca's pictures (§61.1) were taken on 5 December 2026 in headless Chrome, driven over the DevTools protocol against a server on a store of its own with the Melbourne template laid out, at 1500 pixels wide and the height of what each view shows, by day and by night. They were taken again the same morning, after a second reading for error had mended the page's relations and analyses.

The four figures of §62 are not screenshots. They were drawn on 15 December 2026 by `python3 research/experiments/2026-12-15-planets-crossing-their-stars/figures.py`, at 1600 × 1000 pixels, from the experiment's results and, for the first, from Kepler-10's light curve in the data library's cache, flattened by the experiment's program.

The astronomy figures in §63.1–6 were rendered on 18 December 2026 from numerical examples by [render.py](../domains/astronomy/figures/render.py). The [gallery experiments](gallery-experiments/) cover §63.7–15. Each program exports the values used in the plot.

The first five chemistry figures in §64 were drawn on 18 December 2026 by [render.py](../domains/chemistry/figures/render.py) using numerical results from [experiment.cpp](../domains/chemistry/figures/experiment.cpp).

The nine figures in section 65 were rendered on 18 December 2026 by [render.py](gallery-experiments/render.py). A separate build of the committed libraries reproduced all CSV tables and 1,800 × 990 PNGs byte-for-byte.

Sections 68.1–18 use the [environmental experiments](gallery-experiments/README.md#section-68--environment-nature-and-resilience). Sections 63.13, 64.6 and 68.19–21 use the [observational comparisons](gallery-experiments/README.md#observational-comparisons). A separate build with the pinned foundations reproduced all 23 images byte for byte.

Sections 67.15–19, 68.22–23 and 63.14 use [criticality, measurement and memory](gallery-experiments/README.md#criticality-measurement-and-memory). GCC and Clang builds reproduced the eight images byte for byte.

Sections 67.20–22, 68.24–27 and 64.7 use the [finite records and observation experiments](gallery-experiments/README.md#finite-records-and-observation). All eight figures reproduced byte for byte with GCC and Clang builds.

Sections 63.18 and 68.37–43 use [coverage, delays and changing spatial scales](gallery-experiments/README.md#coverage-delays-and-changing-spatial-scales). All eight figures reproduced byte for byte with GCC Release and Clang sanitizer builds in the same plotting environment.

Sections 63.17, 64.10–11 and 67.26–28 use the [uncertainty and external comparison experiments](gallery-experiments/README.md#uncertainty-and-external-comparisons). All six figures reproduced byte for byte with GCC Release and Clang sanitizer builds in the same plotting environment.

Sections 63.16, 67.24–25 and 68.32–36 use the [observation and geometry experiments](gallery-experiments/README.md#observation-and-geometry). All eight figures reproduced byte for byte from separate GCC and Clang builds.

Sections 63.15, 64.8–9, 67.23 and 68.28–31 use the [boundaries and measurements experiments](gallery-experiments/README.md#boundaries-and-measurements). All eight figures reproduced byte for byte with GCC and Clang builds.

Sections 63.19, 64.12, 67.29–30 and 68.44–47 use the [prediction and decision experiments](gallery-experiments/README.md#testing-predictions-and-decisions). All eight figures reproduced byte for byte with GCC Release and Clang sanitizer builds in the same plotting environment.

Sections 64.14, 67.35–36 and 68.57–63 use the [incomplete observation experiments](gallery-experiments/#decisions-with-incomplete-observations). The reproduction guide links each source, calculation and license where applicable.

Sections 63.21, 67.32–34 and 68.53–56 use the [assumption comparisons](gallery-experiments/README.md#when-assumptions-change-the-result). GCC Release and Clang sanitizer builds reproduced all eight figures byte for byte in the same plotting environment.

Sections 63.20, 64.13, 67.31 and 68.48–52 use the [transfer experiments](gallery-experiments/README.md#checking-transfer-to-a-new-setting). GCC Release and Clang sanitizer builds reproduced all eight images byte for byte in the same plotting environment.
