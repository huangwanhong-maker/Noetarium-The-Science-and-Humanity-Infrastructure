# Environment, nature and resilience

## Questions for a development project

A town is comparing flood storage, a raised pumping station and restoration of an upstream wetland. What fails today, who loses service, which changes would help, and what evidence would change the choice? Start with the units that matter to residents and operators. One cubic metre stored upstream may have little effect on the downstream peak if it would have arrived after the peak. An avoided dollar of building damage says little about how long a household waits for water.

The [IPCC assessment of impacts and adaptation](https://www.ipcc.ch/report/ar6/wg2/chapter/summary-for-policymakers/) frames risk through interactions among hazards, exposure and vulnerability. [Country Climate and Development Reports](https://www.worldbank.org/en/publication/country-climate-development-reports) connect climate and development priorities at country scale. For a project, the World Bank [Resilience Rating System](https://www.worldbank.org/en/brief/2024/04/25/resilience-rating-system-rrs) distinguishes resilience **of** a project from resilience **through** it. Test both. For the pump, check whether it keeps working during a flood, then whether the distribution system actually delivers water to affected households. The following research tools can supply evidence for such a review. They do not issue a rating.

## Method map

Each row links to available code or a domain guide. The comparison column suggests additional analyses and identifies gaps. Methods listed there may need external software.

| Decision or observation | Available calculation | Comparison or extension |
|---|---|---|
| How much land or population falls inside a footprint? | [Exact planar overlay](../domains/geography/overlay/) of polygon boundaries, population and hazard rasters | Change grid origin and resolution. Compare area weighting with ancillary weights and worst-case placement bounds. |
| Which mapped patches connect? | [Landscape structure](../domains/geography/landscape/) on projected rasters, including single-cell changes and uncertain coverage | Hold the frame fixed and compare adjacency choices. Test multiple thresholds together. Vary the size of blocks that may be exchanged. |
| Do marked observations cluster? | [Conditional spatial scans](../domains/geography/scan/) across discs and network neighbourhoods | Keep denominators and search scales explicit. Scan missingness separately and vary the grid origin. |
| Can radar detect a change through clouds? | [Paired intensities, coherence and polarimetric covariance](../domains/geography/remote_sensing/sar.md) with a two-date Sentinel-1 example | Match acquisition geometry, estimate effective looks in homogeneous areas and vary that assumption. Check terrain, wind, vegetation and reference water labels before interpreting a low return. |
| Where has spectral behaviour changed? | [Optical Earth observation](../domains/geography/remote_sensing/) with calibration, composites, seasonal departures and reference-sample area correction | Validate cloud masks, cross-sensor offsets, and omission and commission errors separately. |
| Is a hot season unusual? | [Daily extremes](../domains/climate/extremes/) with calendar thresholds, coverage, runs, in-base bootstrapping, Sen slope and Mann–Kendall statistics | Test station moves, sensor drift, serial dependence and field significance. Compare local civil and UTC days. |
| How does event frequency vary with a changing climate? | [Bias-reduced event models and standardized risks](../domains/climate/event_risk/) | Check common support and the effect of a time trend. Distinguish comparisons of observations from controlled forcing experiments. |
| Will projected weather preserve the modelled signal? | [Empirical mapping and quantile delta mapping](../domains/climate/adjustment/) for temperature, wet frequency and intensity | Compare raw, historical mapping and change-preserving corrections on held-out years. Check temporal sequencing and joint humidity, heat and rainfall separately. |
| Is drought driven by precipitation or evaporative demand? | [Seasonal gamma SPI and FAO-56 reference evapotranspiration](../domains/climate/drought/) with monthly water balances and drought runs | Compare soil moisture, streamflow, storage and vegetation anomalies with different response lags. SPI alone cannot detect a rise in demand at unchanged rainfall. |
| Which hazards coincide? | [Moving GEV frequency curves, design-life exceedance and compound events](../domains/climate-risk/hazards.md) | Compare block maxima with declustered peaks over threshold. Check tail dependence at several levels, event timing and the effect of shared meteorology. |
| Can residents still reach appointments after a disruption? | [Scheduled routes, departure profiles and capacity allocation](../domains/urban-science/journeys/) | Compare protected bookings with full reallocation. Check transfer times, cancellations, opening windows and which groups lose coverage. |
| Where and when does heat accumulate? | [Urban thermal conditions](../domains/urban-science/thermal/) from matched observations, person-hours, street geometry, directional radiation and shade | Compare paired periods with common data coverage. Treat air, satellite surface and radiant temperatures separately. |
| Where do people encounter poor air quality? | [Inverse distance weighting, universal kriging and population exposure](../domains/air-quality/monitoring.md) | Compare land-use regression, chemical transport fields, satellite aerosol retrievals and collocated sensors in withheld regions. |
| What flows off the land? | [Catchment storage, Muskingum routing and hydrological skill](../domains/hydrology/) and [terrain drainage](../domains/geography/js/hydrology.js) | Evaluate baseflow, event peaks, seasonality and water balance separately. Hold out entire basins for regional transfer. |
| Can a street drain this storm? | [Runoff, infiltration, storage, treatment, bypass and routing](../domains/hydrology/stormwater.md) | Compare against the rational method for peak screening, then dynamic drainage and surface hydraulics for surcharge, backwater and flood extent. |
| How dependable is a water supply? | [Active storage, yield, environmental release, hedging and recovery](../domains/hydrology/water_security.md) and [pressurized network service](../domains/civil-engineering/theory/water-networks.md) | Test multiyear drought, water quality, pump outages, leakage, operational rules and unmet demand by neighbourhood. |
| Are species disappearing or harder to observe? | [Dynamic occupancy](../domains/ecology/occupancy/) with transition and detection covariates, [diversity and connectivity](../domains/ecology/) | Vary observation effort, audit misclassification, and compare repeated surveys with independent observation methods. |
| Is forest biomass changing? | [Paired inventories, lidar structure and map-assisted estimation](../domains/ecology/forest/analysis/) | Hold out entire geographic blocks. Compare direct and residual-corrected survey variances separately for stock and change. |
| How much stand carbon remains after a disturbance? | [Interval-censored mortality, stand growth, deadwood and product pools](../domains/ecology/forest/dynamics/) | Keep transfers within the accounting boundary separate from emissions. Check causes of loss on a withheld census panel. |
| Where does carbon circulate and how does a disturbance propagate? | [Food webs and seasonal dynamics](../domains/ecology/foodweb/) | Audit the external flows and vary diet bounds. Compare the response to each season with the ordered product over a full year. |
| How have ecosystem assets and benefits changed? | [Physical accounts](../domains/ecology/accounts/) for extent, paired condition, carbon stocks and delivered flows | Reconcile boundary and coverage changes, uncertainty in classification, and changes in condition within stable land cover. |
| Which sites or investments remain useful? | [Budgeted conservation](../domains/ecology/conservation/) and [adaptation pathways](../domains/climate-risk/pathways.md) | Stress test irreversible actions, lead times, changing prices and exposure. Distinguish preference weights, probabilities and service constraints. |
| Can another set of priorities reverse the choice? | [Monotone additive preference models, adverse laws and expected shortfall](../domains/policy/robustness/) | State the ranges and inspect the weights or probabilities required to reverse each comparison. |
| Which conditions are associated with failure? | [Rectangular scenario discovery](../domains/policy/discovery/) with weighted coverage and density | Lock the rule and test on withheld scenario families. Compare simpler single-factor rules and trees. |
| Where can a route interruption change prices and resource use? | [Trade equilibrium, input–output links and pressure attribution](../domains/economics/equilibrium/) | Separate higher delivery costs from a rebated tariff. Check the geographic coverage of flows and compare the local derivative with a full equilibrium at the proposed shock. |
| Who gains and who loses across households? | [Distribution and opportunity](../domains/economics/distribution/) with person weights, clustered survey inference, poverty decomposition, paired transitions and joint scenarios | Compare coverage with opportunity by circumstance and keep sampling variation separate from variation across scenarios. |
| Who loses access or income during a disaster? | [Road and response networks](../domains/urban-risk-management/), [disruption, evacuation and vulnerability](../domains/disaster-risk/), [financing and household recovery](../domains/risk-management/) | Check displaced journeys, dependency on utilities, informal livelihoods, exclusion from transfers and recovery outside the observation window. |

## Working from observations

**Declare the study population and observation process.** A monitor, satellite footprint, survey plot, catchment and administrative unit average over different places and times. Record the observation window, support, coordinate system, vertical reference, area convention, population year, sensor, quality masks and source version. Keep zero, below detection, unvisited and unavailable distinct. A shift in sampled geography can change a city average even when every measured location is unchanged.

**Construct matched comparisons.** Area fractions conserve quantities such as counts only under a declared within-cell allocation. Intensive values such as concentration require weights appropriate to the estimand. For a resident-weighted mean, use people in each valid overlap. Report excluded population. Never silently assign the measured mean to unmeasured neighbourhoods. Report both fixed geography and current boundaries where administrative changes matter.

**Test the observation model.** The [dynamic occupancy checks](../domains/ecology/occupancy/tests/check_occupancy.cpp) include missing visits. The [monitoring checks](../domains/air-quality/tests/check_monitoring.cpp) withhold blocks and retain prediction-error covariance in the city mean. Include the entire calibration pipeline inside the training data of each split. A new location, a new season and a new sensor require different tests. The 2026 paper on [adjustment for monitoring bias](https://link.springer.com/article/10.1007/s13253-026-00755-4) motivates examining where sites were selected. Detection conditional on a visit and selection into the network are separate mechanisms.

**Test scale sensitivity.** In the [Melbourne tree inventory comparison](../domains/geography/scan/#melbourne-inventory-and-grid-sensitivity), the strongest concentration of short assessed life moves when the grid shifts by half a cell. The written assessment is missing for over 17,000 trees. The reference test accounts for window selection within a grid. It cannot determine the cause of clustering or correct selective assessment.

**Use change alerts as sampling information.** [Rapid land-change monitoring](https://www.nature.com/articles/s41467-025-64014-9) provides a route from frequent observations to candidate disturbances. Check cloud and shadow, sensor transitions, crop rotation, phenology and time since disturbance. Validate both flagged and unflagged regions. A reference sample taken only at alerts cannot estimate the area missed. Match mapped disturbance with inventory dates before inferring loss of biomass.

## Urban water from event to service

1. **Define forcing.** Preserve storm duration, intensity profile and antecedent wetness. A 24-hour maximum does not determine a 15-minute intensity. Specify infiltration and connected impervious area from measurements. Test hyetographs with the same depth but different timing.
2. **Close the event budget.** An area of one hectare receiving one millimetre takes in ten cubic metres. Reconcile inputs, initial water, infiltration, bypass, discharge and final storage. Repeat in mass units for pollutants. Water entering soil can transport material elsewhere. Run the outlet long enough to distinguish detention from volume removal.
3. **Check the downstream boundary.** The event module reports volume and duration above a stated capacity. They cannot directly give inundation depth. Check pipe capacity, tides, river stage, blockages and the overflow route with surveyed geometry and an appropriate solver, for example [EPA SWMM](https://www.epa.gov/water-research/storm-water-management-model-swmm).
4. **Reconcile supply periods.** Integrate rates over elapsed seconds, route to the reservoir, and account for evaporation, conveyance, treatment and operating rules. Give environmental flows their own performance series. Compare reliability, deficit volume, worst shortfall and recovery. Mark unresolved end-of-record shortages as censored.
5. **Evaluate delivery.** A reservoir release can be sufficient while a junction lacks pressure. Feed boundary conditions, demand patterns and outages to the [distribution model](../domains/civil-engineering/). Compare junction heads, flows, tank states and requested versus supplied demand using [EPANET](https://www.epa.gov/water-research/epanet). Water age alone does not establish potability.
6. **Test restoration.** [Urban water service](../domains/urban-risk-management/water/) evaluates overlapping outages and repair schedules on pressure-driven reservoir networks. A crew restoring the largest volume first can leave more people with incomplete service. In the two-branch example, switching the first repair reduces the burden from 225 to 150 equivalent person-hours while increasing unmet volume from 3.6 to 4.5 m³. The example excludes tanks and operational controls.

For nature-based options, the [World Bank catalogue](https://documents1.worldbank.org/curated/en/502101636360985715/pdf/A-Catalogue-of-Nature-based-Solutions-for-Urban-Resilience.pdf) provides a set of intervention types. Translate each option into measurable mechanisms. For example, describe a bioretention area by its contributing catchment, ponding depth, infiltration, outflow, maintenance and bypass. Separate trees retained, carbon stored, stormwater delayed and households served. Model establishment time and failure modes as well as the mature design.

### From model fit to process evidence

A lumped bucket can conserve water and still allocate too much to evaporation. Compare independent observations of storage and evapotranspiration. [Differentiable process and parameter learning](https://doi.org/10.1016/j.jhydrol.2025.133594) offers a way to estimate poorly known process terms in a physical model. A [2026 study on hybrid hydrological models](https://www.sciencedirect.com/science/article/pii/S0022169426012448) asks how to use them for process discovery. A useful comparison would hold forcings, sites and test years fixed across a conceptual model, a data-driven predictor and a hybrid. Score mass residuals, drought persistence and performance in unseen basins alongside average prediction error. The present hydrology code supplies the conceptual models and budget checks.

## Ecosystems and development accounts

The [UN ecosystem accounting framework](https://seea.un.org/en/methodology/ecosystem-accounting) links spatially defined assets, their condition and the services they supply. The [physical accounts guide](../domains/ecology/accounts/) implements selected balances. Work in physical units before choosing a valuation model.

- For land conversion, match the two grids and separate persistent classes from transitions. Give both gross flows and net changes. A net zero can conceal losses and gains in different places.
- For a carbon stock, multiply each density by the valid area it represents. In the twelve-cell example the measured stock increases by 79 Mg C. Changed coverage explains 47 Mg C, with 12 from persistent classes and 20 from conversions. Including the entire 79 as a physical gain would misstate the result. Emissions require a process and transfers model.
- For a service, define suppliers, actual users, physical limits, beneficiaries and period. Reconcile use with supply. Shared flood protection cannot be allocated like divisible water withdrawals. Check overlap with avoided damages before adding monetary benefits.
- For a portfolio, test the consequences of uncertain habitat persistence, corridors, acquisition costs and the distribution of benefits. Inspect the worst-performing feature and scenario as well as the weighted mean. Keep any optimality gap if a search stops early.

## Risk, adaptation and evaluation

The [distribution example](../domains/economics/distribution/#worked-example) illustrates why population group summaries can disagree. The mean for the bottom 40% rises slightly even though more people enter than leave poverty. Membership at a given rank can change. Separate repeated cross-sections from histories of the same households. Likewise, the example's clustered survey error and variation across shocks are different quantities. Use `--suite=decisions` to run these checks.

The [World Bank decision tree for water projects](https://ppp.worldbank.org/sites/default/files/2022-03/DecisionTreeFramework.pdf) starts with a project and its vulnerabilities. In practice the following sequence brings together the available calculations.

| Step | Required evidence | Failure to look for |
|---|---|---|
| Establish a reference | Maintain-current-service asset, price and population paths under each future | A changing baseline gets credited to the project |
| Quantify disruption | Coherent event footprints and times, damage surveys, lifeline states and restoration histories | Independent sampling breaks the dependencies among losses in one event |
| Specify policy | Observable trigger, duration of confirmation, delivery lead, cost at commitment and cost after delivery | A rule uses information that arrives after the decision |
| Stress test | Plausible combinations of climate, demand, maintenance, prices, delays and network failures | Counting favourable scenarios as probability without sampling weights |
| Compare | Residual loss, funding gap, person-days by group, service misses, dominance and regret | A small citywide average hides recurrent failure in one district |
| Learn after delivery | Independent service records, matched comparison sites, pre-intervention trends, exposure and reporting histories | Confounding by placement of projects in the most exposed districts |

[Losses and service](../domains/climate-risk/pathways.md#losses-and-service) reproduces annual and largest-event curves from the [Freetown simulated flood catalogue](../data/registry/freetown-flood-risk.json). It can test aggregation and tail summaries. It supplies no causal estimate of an intervention. [Decisions and lead times](../domains/climate-risk/pathways.md#decisions-and-lead-times) compares predeclared rules under deep uncertainty. For network consequences, [Lifelines](https://documents1.worldbank.org/curated/en/775891600098079887/pdf/Lifelines-The-Resilient-Infrastructure-Opportunity.pdf) motivates looking beyond direct asset damage. Use the [wellbeing model](../domains/risk-management/theory/wellbeing.md) for household consumption trajectories with explicit savings, transfers and reconstruction assumptions.

For ex post evaluation, a [municipal heavy-rain study](https://nhess.copernicus.org/articles/25/4283/2025/) illustrates a difference-in-differences design with insured losses. Distinguish damage conditional on storm severity, total losses and insurance participation. Check pre-trends and early action, staggered adoption, spatial spillovers to adjacent catchments, changing asset values, and shifts in claims reporting. No comparison design establishes effectiveness from the existence of a project alone.

## Reproducing the environmental checks

Initialize Calx, Morphe, Physis, Tyche, Kinesis, Peira, Nomos and Syntaxis for the environment suite. For decision analysis also initialize Apodeixis, Heuresis and Tekmerion. Klimax is in this repository. The [runner](../development/tools/check-field-methods.mjs) needs Node.js, CMake and a C++20 toolchain. Run from the repository root.

```sh
node development/tools/check-field-methods.mjs --suite=environment --offline --verbose
```

This builds the geography, climate, hydrology, ecology, air-quality, urban heat and journeys, water restoration and climate-risk methods in their own CMake projects. Add `--suite=decisions` to include policy, household distribution and economic equilibrium. Omit the suite filter for all field surveys. To include the optional World Bank catalogue comparison, populate the [registered cache](../data/registry/freetown-flood-risk.json) and allow the runner to use it.

```sh
python data/acquisition/fetch.py freetown-flood-risk
node development/tools/check-field-methods.mjs --suite=environment --verbose
```

Each guide identifies its own assumptions, checks and independent numerical references. The optional references use Python with NumPy and SciPy. The [hourly weather aggregation](../domains/climate/extremes/README.md#reproduction-and-hourly-data) additionally uses the [Open-Meteo registry](../data/registry/open-meteo-hourly.json). The top-level CMake build with `SCIENCE_CHECKS=ON` also exposes existing water engineering, urban disruption, disaster, risk financing and wellbeing checks. Use `ctest --test-dir build -N` after configuring to inspect the list. Check for skipped comparisons in verbose logs before interpreting a successful run.

For a study, preserve input versions and licences, preparation commands, data exclusions, partitions and uncertainty assumptions alongside the results. The repository retains acquisition instructions and reproducible experiments. Data caches and temporary tables stay local.
