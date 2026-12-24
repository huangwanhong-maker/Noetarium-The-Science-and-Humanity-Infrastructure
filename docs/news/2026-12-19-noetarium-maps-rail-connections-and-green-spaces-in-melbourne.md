# Noetarium Maps Rail Connections and Green Spaces in Melbourne

**Summary:** One change of train puts 97 more stations within an hour of Box Hill in a study of Melbourne’s morning rail services. New Noetarium studies also trace connections across gaps in satellite images and follow rainwater from a street to a pipe outlet.

**19 December 2026**

At 7.47 am on 2 December, a train was due to leave Box Hill in Melbourne’s east. A passenger on board could reach Southern Cross at 8.10 and catch the 8.19 service, arriving in Footscray at 8.27. With five minutes to change trains there, the passenger could reach Sunshine at 8.43.

For someone ready to leave at 7.45, that puts Sunshine just inside an hour. Noetarium’s new [analysis of Melbourne’s metropolitan rail timetable](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/urban-science/journeys/README.md#melbourne-metropolitan-rail) traces every destination a passenger could reach in that time.

Staying on one train puts 41 other stations within reach by 8.45. One change adds 97 destinations, including Footscray. A second adds another 19, including Sunshine.

![Scheduled connections from Box Hill reach 42 stations on a single train, 139 with up to one change and 158 with up to two, including Box Hill.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-rail-access.png)

*The curves include Box Hill itself, bringing the totals to 42, 139 and 158 stations. Grey dots fall outside the hour or have no available route. Noetarium analysis of the Victorian Department of Transport and Planning’s [GTFS Schedule](https://opendata.transport.vic.gov.au/dataset/gtfs-schedule), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).*

The calculation follows 1,858 scheduled train runs across 225 stations. If passengers can stay seated as the train continues under a new trip number, the program counts it as one ride. A transfer requires at least three minutes. The times come from the published schedule and exclude delays and travel to and from stations.

On a rail map, a missed connection can put a destination out of reach. In a satellite image of Melbourne, a gap just 20 metres wide can leave it unclear whether two stretches of vegetation belong to the same patch.

Noetarium’s [satellite study](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/geography/remote_sensing/README.md) starts with a Sentinel-2 image taken on 16 March 2020. It covers an area 2.56 kilometres on each side. The satellite measures how much red and near-infrared light the surface reflects. Their relative strengths give a measure of greenness called the normalised difference vegetation index, or NDVI. Of the 16,384 squares in the image, 13,331 passed the quality checks.

![A satellite view of Melbourne beside a map with vegetation in green and rejected measurements in grey.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-sentinel.png)

*The two panels show the same part of Melbourne. Grey marks a gap in the measurements. Contains modified Copernicus Sentinel data (2020) from [Earth Search](https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/S2A_55HCU_20200316_0_L2A).*

The index reaches 0.50 or higher in 5,903 of the squares. The [mapping program](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/geography/landscape/README.md) joins qualifying squares along shared sides. Filling a single gap can join two large patches.

If every missing square falls below the threshold, the largest patch covers about 121 hectares. If all of them qualify, it reaches 239 hectares. Both maps fit the same satellite readings.

![Green patches on a Melbourne map and curves showing the largest patch shrinking as the greenness threshold rises.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-landscape.png)

*The red ring marks a square that connects large parts of the patch. The solid and dashed lines give the two extremes for filling the gaps. Blue curves also allow squares to meet at corners. Contains modified Copernicus Sentinel data (2020).*

The next test varied the threshold from 0.45 to 0.55 and allowed each measured value to shift by up to 0.03 in either direction. A [core of 110.8 hectares](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/geography/landscape/persistence.md) stayed connected through every combination the test allowed. The result describes a pattern of greenness in the image. Whether an animal can travel across it depends on the species and the terrain.

![A dark green core covers 110.8 hectares. Orange areas around it could extend the connected patch to 273.72 hectares.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-patch-core.png)

*The dark green core stays connected throughout the test. Including all the orange areas that could join it brings the total to 273.72 hectares. Contains modified Copernicus Sentinel data (2020).*

A separate [terrain study](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/geography/terrain/README.md#melbourne-tile-experiment) in metropolitan Melbourne lets water enter from 165 low points along the edge of a map. At a hypothetical water level of two metres on the map’s elevation scale, 5.62 square kilometres lie at or below the waterline. Water can reach 5.02 square kilometres by passing between cells that share a side. Higher ground cuts off the remaining 60 hectares from those starting points.

![Orange pockets lie below the two-metre waterline but have no connection to the blue water entering from the edge of the map.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-terrain-stage.png)

*Orange marks low ground isolated from the water supply along the map edge. This experiment includes existing water and assumes a constant level, unlimited water and unlimited time. Elevations from [Mapzen Terrain Tiles](https://registry.opendata.aws/terrain-tiles/), using SRTM and GMTED.*

In Freetown, Sierra Leone, Noetarium followed water downhill. One [drainage model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/geography/terrain/routing.md#freetown-comparison) sends all the flow to the steepest downhill neighbour. A second divides it among several slopes and also splits the flow where the ground is flat.

The two models send almost the same share of water to cells at or below zero elevation, about 68 to 69 per cent. Yet they draw different channel maps. Of all the locations where either model collects runoff from at least 25 hectares, only 44 per cent appear on both maps.

![Two maps of Freetown show a few concentrated channels under the steepest descent rule and branching paths under the split flow rule.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-split-drainage.png)

*Darker lines collect water from larger areas. Both maps show modelled routes, with the same terrain and no inflow from outside the map. Elevations from Mapzen Terrain Tiles, using [SRTM and GMTED](https://github.com/tilezen/joerd/blob/master/docs/attribution.md).*

On a [laboratory street in A Coruña, Spain](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/hydrology/inundation/street.md), researchers measured when water actually arrived. They sprayed the road at the CITEEC facility with artificial rain for five minutes and tracked the flow for another five. Noetarium used the measured rainfall and street elevations to simulate water leaving the surface, then compared that flow with readings at the pipe outlet.

For rain falling at a nominal 50 millimetres per hour, the best [fixed delay](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/hydrology/response.md#street-experiment) was 90 seconds. Applying that delay to the trial at 80 millimetres per hour cut the average absolute error in outlet flow from 0.143 to 0.064 litres per second. Over ten minutes, the model still sent about 28 litres more water off the street than the gauge recorded at the outlet.

The [latest calculation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/domains/hydrology/delivery.md) lets the travel time vary from one parcel of water to the next, up to a limit of ten minutes. In the trial at 50 millimetres per hour, matching every five-second reading to within about 0.009 litres per second requires room for roughly 48 litres in transit at once. Cap that storage at 30 litres and the smallest achievable margin widens almost tenfold, to 0.089 litres per second. These volumes describe the storage the model needs to reproduce the readings. Measuring the actual capacity of the pipes would require a separate test.

The street measurements come from [WASHTREET](https://zenodo.org/records/3935914) by Juan Naves, Jose Anta, Joaquín Suárez and Jerónimo Puertas, licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

**Further illustrations**

The [Noetarium gallery](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/docs/gallery.md) also follows the movement of water through a damaged supply network, the passage of planets across their stars and the motion of individual molecules. The figures below are grouped by subject. [Data sources and credits](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/docs/gallery.md#69-credits) accompany the collection.

<details>
<summary>Melbourne’s trees, temperatures and rainfall</summary>

![Three maps of Melbourne colour the fraction of trees in the shortest life class and outline a different winning region on each grid.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-tree-grid.png)

*Move a 250-metre grid half a square along each axis and a different cluster of trees stands out for short remaining life expectancy. The survey covers 64,654 trees with recorded assessments. City of Melbourne Urban Forest inventory, CC BY 4.0.*

![Two park temperature traces with daytime windows and a comparison of four sensors with coverage hours.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-urban-air.png)

*Across two daytime periods in January 2025, Birrarung Marr accumulated 24.8 degree-hours above 30 °C and Batman Park 10.8. A degree-hour means one degree above the threshold for one hour. City of Melbourne microclimate sensors, CC BY 4.0.*

![Cumulative distribution errors for two rain event models and the difference in their predictive scores by year.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-rain-events.png)

*A more complex model fits past Melbourne rain events more closely. The simpler model scores better in four of the seven later years. Weather data from Open-Meteo and Copernicus ERA5, CC BY 4.0.*

</details>

<details>
<summary>Flood exposure, water supplies and adaptation</summary>

![A synthetic flood overlapping part of a district and exposure estimates as the district boundary moves east.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-overlay.png)

*In a square kilometre with 1,000 evenly distributed residents, the overlap of the district and flood maps places 88 people in water at least half a metre deep inside the district. Multiplying the two area shares gives 240. Simulated example.*

![Three views of the same area with zero, 252 and 1,190 blocks flagged under three assumptions about speckle.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-radar-looks.png)

*Radar images of Mozambique six days apart in March 2019 yield different counts of darkened areas as the assumed measurement noise changes. Flooding is one possible cause of a darker return. Contains modified Copernicus Sentinel data (2019), processed by Digital Earth Africa.*

![Annual aggregate return levels and cumulative fractions of simulated losses for Freetown.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-freetown.png)

*In a simulation of 10,000 years of flood risk in Freetown, the worst 100 years account for 50.9 per cent of losses. Based on the World Bank and JBA Risk Management assessment with Freetown City Council, CC BY 4.0.*

![Unmet litres per second and residents without service over an hour under two repair orders.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-water-repairs.png)

*Restoring the branch that serves more people first cuts lost service from 225 to 150 person-hours. It also leaves an extra 900 litres of demand unmet. Both repair schedules take half an hour in this simulation.*

![Training and held-out grids show missed failures on both sides of a rectangular rule and a region of false alarms.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-failure-rule.png)

*A rule based on customer demand and reservoir inflow identifies 85.9 per cent of failures in a second set of 1,600 simulations. Some combinations near the boundary escape detection.*

![Group service interruptions over 30 years and total discounted costs under three forcing scenarios.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-pathways.png)

*Staging construction saves money in the two milder scenarios. In the most severe one, building in full at the outset saves about $815,000. All costs and scenarios are illustrative.*

![Maximum expected loss and regret for three plans as the uncertainty radius grows, with infeasible choices dashed.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-policy-regret.png)

*Plan B limits expected costs under the least favourable mix of scenarios. Plan C comes closest in the worst case to the plan an operator would have picked with advance knowledge of each outcome.*

![Five relative sea level histories and a 6.5 percent decision threshold compared with four modeled breach probabilities.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-baltimore.png)

*A single flagged annual reading in the Baltimore sea-level record changes the expansion decision in a hypothetical coastal plan. Data from the Permanent Service for Mean Sea Level.*

![Joint summer temperature patterns and loss for fixed and monitored plans under design, adverse and later frequencies.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-monitored-plan.png)

*A plan that responds to early dry conditions faces an unfamiliar combination of dryness and summer heat in Colorado and New Mexico. The fixed plan incurs smaller losses in the later decade under the assumed costs.*

</details>

<details>
<summary>Forests, air quality and ecosystems</summary>

![Cumulative site prediction errors for two biomass equations and the ratio of uncertainty estimates with and without covariances.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-harvest-errors.png)

*Trees from the same site can share errors in estimated biomass. The comparison uses 4,004 harvested trees across 58 sites and tests each site in turn. Data from Chave and colleagues (2014).*

![Predicted against measured aboveground biomass and six paired comparisons of direct and map-assisted inventory estimates.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-forest-stock.png)

*Four simulated forest plots hold 62.25 tonnes in total. A map corrected with measurements from two plots narrows the spread of estimates across all possible sample pairs.*

![Observed vegetation and a smoothed level before and after the fire, followed by two forecasts on a closer scale.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-wallaby.png)

*Vegetation readings at Wallaby Creek drop sharply around the 2009 fire. Several dates fit the later shift in growth almost equally well. NASA MODIS observations via ORNL DAAC.*

![Growth across one cycle as the duration of a season varies and divergent predictions for a single perturbation.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-seasonal.png)

*A simulated community recovers from a disturbance under either season’s conditions held steady. Alternating the seasons can amplify the disturbance from one year to the next.*

![One day of dissolved oxygen in a Connecticut river and observed versus nominal interval coverage in five tests.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-stream-coverage.png)

*A stream model’s prediction bands aim to include 90 per cent of readings. They capture just 38 to 61 per cent across five site-year records. Connecticut stream measurements from Izbicki and Morrison, USGS.*

![Maps of fine particles, point uncertainty and expected variance reduction from an added station.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-monitoring.png)

*In a simulated neighbourhood, adding an air monitor near a cluster of residents halves the estimated variance of the population average. The highest concentrations occur elsewhere.*

![Operational and CAMS-adjusted nitrogen dioxide maps for one TROPOMI orbit with common color limits.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-athens-column.png)

*Changing the assumed vertical distribution of nitrogen dioxide alters the estimated amount above Athens. The maps cover the atmospheric column. Contains modified Copernicus Sentinel-5P data (2023), processed by KNMI with CAMS regional information via TEMIS.*

</details>

<details>
<summary>Households, employment and trade</summary>

![Cumulative distributions of census interval widths and absolute errors in 1,967 areas in Melbourne West.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-census-width.png)

*Two methods allocate the same regional totals to smaller areas. Information about local population splits narrows the estimated ranges considerably. Derived from 2021 Census Mesh Block counts, Australian Bureau of Statistics, © Commonwealth of Australia, CC BY 4.0.*

![Modeled changes in employment and rents in each New York City borough under three transport and housing scenarios.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-boroughs.png)

*In a model of New York’s five boroughs, adding housing reverses the direction of Manhattan’s rent change after a hypothetical disruption. Commuting data from the US Census Bureau.*

![Household poverty probabilities and two different ways to aggregate poverty rates under a range of thresholds.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-household-risk.png)

*In a simulated survey, 26.9 per cent of people fall below the welfare line when each household’s future outcomes are averaged first. Counting people below the line in each scenario first gives 30.8 per cent.*

![Consumption losses against domestic purchase shares and comparison of local responses with the full nonlinear equilibrium.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-trade-cost.png)

*Raising international trade costs by 10 per cent in a 30-economy model lowers real consumption per worker by 0.8 to 6.5 per cent. Based on Peter Herman’s trade sample.*

![California and a weighted comparison before and after 1989 with the feasible range of annual differences as donor constraints are relaxed.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-donor-history.png)

*Several sets of comparison states match California’s earlier cigarette sales equally closely. The estimated annual gap ranges from 11.69 to 17.28 fewer packs per person. Proposition 99 data from the synthdid panel.*

</details>

<details>
<summary>Stellar light, planetary transits and galaxy spectra</summary>

![Folded u, g, r, i and z magnitudes at the preferred period and a competing daily alias, with fitted periodic curves.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-stellar-alias.png)

*A star observed 269 times through five filters shows a repeating pattern every 0.62245 days. A rival period shifts the cycle count by about one per day and scatters the points more widely. Stripe 82 measurements from Sesar and colleagues via astroML.*

![Folded flux of Kepler-8 during transit and central depths for the fitted profile and aperture sum by event number.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-kepler-pixels.png)

*Measuring starlight from the shape of the stellar image and summing pixels inside an aperture give median transit depths just 0.0032 percentage points apart across 24 Kepler-8 events. NASA Kepler data via MAST.*

![TrES-2b flux with the exposure-averaged and instantaneous predictions and residuals for each model.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-transit-exposure.png)

*A fit to four transits recorded at short intervals predicts 14 later transits of TrES-2b. Averaging the model over each long exposure improves the match at ingress and egress, where the light changes rapidly. NASA Kepler data via MAST.*

![Oxygen, hydrogen and nitrogen peaks in an SDSS spectrum with the convolved joint fit and local continuum.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-redshift.png)

*Oxygen and nitrogen lines help identify the shift of a galaxy’s spectrum. The inferred shift differs from the catalogue value by the equivalent of 0.54 kilometres per second. Sloan Digital Sky Survey, Data Release 17.*

</details>

<details>
<summary>Molecular motion, mixtures and cloud formation</summary>

![Two phase composition curves against spectroscopy and chromatography data with the extrapolation range shaded.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-liquid-branches.png)

*A model fitted to measurements of water and a solvent separating into two liquids makes larger errors on a second set of measurements covering higher temperatures and pressures. Data from Glass and colleagues via NIST ThermoML.*

![Mean first-passage time with jackknife error bars in nanoseconds and successful path duration in picoseconds as the model lag changes.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-passage.png)

*A molecule can return to its starting state many times before crossing into a new one. Widely spaced observations miss some of those returns. Alanine dipeptide simulations from Freie Universität Berlin via mdshare.*

![Nuclear density in two channels over time and the effect of the speed correction on transmission.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-packet-speed.png)

*A simulated wave splits between two channels. The slower outgoing wave carries less flux than its height alone suggests.*

![Measured versus predicted concentrations and errors by supersaturation for three particle models.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-aerosol.png)

*Splitting particles into two classes improves the fit to the first observations and increases errors on later cloud droplet counts. ACE-SPACE observations from Schmale, Tatzelt and colleagues, CC BY 4.0.*

</details>

<details>
<summary>Physics, geometry and measurement</summary>

![A clockwise-biased six-state ring and the relative entropy of binary words of length two through eight.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-camera.png)

*A detector records a walker’s position as one of two values. In steady state, three successive frames look equally likely in either time direction. A fourth frame can reveal the direction of motion.*

![Two ordered contact correlations and net current noise for three detection efficiencies.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-contacts.png)

*An occupied site can hold one excitation. With perfect detection, recorded entries and exits differ by at most one. Missed events let the uncertainty in that difference grow over time.*

![Distributions of a capped count total and the original, biased and reweighted probabilities of individual records.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-photon-records.png)

*A simulation makes rare photon records easier to collect. Reweighting each record by its probability under the original model recovers the original statistics.*

![Spin contrast after a pulse with and without retained bath memory and error against an analytic dephasing solution.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-echo.png)

*Two simulated qubits receive the same pulse. Only the calculation that retains correlations with the surroundings shows a return of coherence.*

![Repeated count series with a common oscillation and two estimates of persistence from twelve positive lags.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-relaxation.png)

*A periodic signal shared by 32 trials makes the system appear to relax more slowly. Removing the shared signal brings the estimate closer to the simulated value.*

![Variance of a site contrast and mean, with expected evidence under known and unknown sensor offsets.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-contrast-mode.png)

*The difference between two sites responds more slowly as a spatial instability approaches. Averaging the two sites hides the change.*

![Survival and active fractions over time alongside two limiting distributions of the active count.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-survival.png)

*Sampling the surviving runs at a fixed time catches more runs near extinction than sampling midway through a much longer surviving trajectory.*

![Binder ratios of five periodic square lattices and intersections approaching the infinite-lattice value.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-binder.png)

*As the simulated lattice grows, the crossing of successive curves shifts even when every possible state has been counted exactly.*

![Differences in winding probabilities as occupancy increases and five estimated roots with Monte Carlo uncertainty.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-winding.png)

*A single diagonal loop can wrap around a periodic grid in both directions. The score distinguishes it from two independent loops.*

![Equal-scale magnitude contours of a genus-two theta function for diagonal and coupled period matrices.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-theta.png)

*Coupling two directions in a Riemann theta function removes the intersecting lines where its value was zero.*

![Curvature estimates in two rows of a mesh and three bending energy sequences as the torus is refined.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6417ddcb5b94553e4d5ecef5cf23d3a5014058b8/assets/gallery/matter-torus-bending.png)

*Flipping the diagonals of a triangular mesh leaves all 8,192 vertices in place. The estimated bending energy of the torus still changes by 12.5 per cent.*

</details>

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
