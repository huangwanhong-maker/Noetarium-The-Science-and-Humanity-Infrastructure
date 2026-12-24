# Noetarium Examines Movement Into and Out of Poverty in West Africa

**Summary:** Benin’s multidimensional poverty rate fell by almost eight percentage points between 2018 and 2021. Noetarium’s comparison of eight West African countries examines how many people could have entered and left poverty during that period.

**19 December 2026**

Imagine 1,000 people in Benin. In 2018, 591 of them live in households that meet the World Bank’s definition of multidimensional poverty. Three years later, the number is 511.

One way to get there is for 80 people to leave poverty and nobody to enter it. Another is for 489 to leave and 409 to enter. Both give the same final count.

Those examples, rounded to the nearest person, mark the extremes that Noetarium calculated from [Benin’s published survey results](https://datacatalog.worldbank.org/search/dataset/0037589/world-banks-multidimensional-poverty-measure). They assume the same 1,000 people make up the population in both years. The tables show a fall from 59.08 per cent to 51.10 per cent. They contain no links between the people counted in the two years.

Noetarium’s [comparison of West African household surveys](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ec20525b5d8abb223cc0a217eb22560e41432d01/domains/social-provision/overlap/mobility.md) covers Benin, Burkina Faso, Côte d’Ivoire, Guinea-Bissau, Mali, Niger, Senegal and Togo. For each country, the researchers calculated the smallest and largest shares of people who could have crossed the poverty threshold while matching the figures from both years. The ranges take the published rates as given. Sampling error adds a separate source of uncertainty.

![For Benin, the possible share leaving poverty ranges from 7.98 to 48.90 per cent if the whole population remains. With 90 per cent remaining, the minimum falls to zero.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-survey-turnover.png)

*Blue assumes everyone remains in the population. Orange assumes 90 per cent remain. The left panel shows the possible share of continuing residents who left poverty. The right shows the minimum share whose circumstances changed on at least one indicator. Noetarium calculations using the [World Bank’s historical survey summaries](https://datacatalogfiles.worldbank.org/ddh-published/0037589/DR0045427/MPM_AM26_All.xlsx).*

The [World Bank measure](https://www.worldbank.org/en/topic/poverty/brief/multidimensional-poverty-measure) gives equal weight to three aspects of household life. One covers income or consumption, another covers education and the third covers access to electricity, sanitation and drinking water. A person counts as poor when the household’s deprivations add up to at least a third of the total weight.

Consider two households that gain electricity. The first lacks all three basic services and meets every other standard. Electricity accounts for one ninth of the total weight, so the connection takes that household from one third to two ninths, below the poverty threshold. The second household lives below the monetary poverty line. That alone keeps it in the count after the power comes on.

The researchers then tested a different assumption about who lived in each country. Suppose 900 of the original 1,000 people remain and 100 new residents take the place of those who leave. In Benin, that turnover alone could account for the fall in the poverty rate. The same scenario could explain the change in the overall rate in each of the eight countries.

Electricity tells a more specific story. In Benin, the share of people living in households without electricity fell from 54.27 to 34.82 per cent. That works out to about 195 fewer people per 1,000. Even if all 100 departing residents lacked electricity and every newcomer had it, at least 10.5 per cent of those who stayed must have gained access. That is about 95 of the 900 continuing residents.

In five of the eight countries, the figures require a change in at least one indicator for some continuing residents, even with this level of turnover.

A [second study](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ec20525b5d8abb223cc0a217eb22560e41432d01/domains/social-provision/overlap/mpm.md) looked at how much the national figures reveal about conditions within a household. The researchers set aside the overall poverty rate and kept the separate rates for monetary poverty, educational attainment, school enrolment and the three basic services.

For Benin in 2021, those six rates were compatible with an overall poverty rate anywhere from 27.22 to 96.90 per cent. The difference depends on how often the same households experience several deprivations at once. Assuming that each occurs independently gives 54.77 per cent, compared with the published 51.10 per cent.

![All 67 published poverty rates fall within the calculated ranges. Benin has the widest range, from 27.22 to 96.90 per cent.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-service-overlap.png)

*The red dots at left show the poverty rates withheld from the calculation. All 67 fell within the blue ranges. Treating the indicators as independent missed eight published rates by more than five percentage points. Noetarium analysis of the [World Bank’s September 2026 release](https://datacatalogfiles.worldbank.org/ddh-published/0037589/DR0045426/MPM_AM26.xlsx).*

One extra statistic could help planners compare two hypothetical improvements. In one scenario every household has electricity. In the other, every household has adequate drinking water. The calculation counts how many people would leave multidimensional poverty in each case, holding everything else fixed.

In Benin, either service could lead by as much as 23.88 percentage points. That leaves a range nearly 48 points wide. One useful extra count concerns people who lack electricity and qualify as multidimensionally poor even though their household consumption meets or exceeds the monetary poverty line. Publishing that count would cut the widest possible range in half, to about 24 points.

The new [guide to Noetarium’s field studies](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ec20525b5d8abb223cc0a217eb22560e41432d01/docs/field-studies.md) brings these survey comparisons together with research on employment, public services and environmental monitoring. Each entry links a research question to the data, calculations and checks behind it.

**Further illustrations**

The [numerical gallery](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ec20525b5d8abb223cc0a217eb22560e41432d01/docs/gallery.md) includes experiments on job training, transport connections, reef temperatures and astronomical observations. The [reproduction guide](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ec20525b5d8abb223cc0a217eb22560e41432d01/docs/gallery-experiments/README.md) describes how to generate the figures and identifies the data used in each comparison.

<details>
<summary>Employment, education and household support</summary>

![Intervals for average weekly earnings and the fraction gaining under seven selection and outcome definitions.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-earnings-bounds.png)

*In the US Job Corps sample, the estimated average weekly gain for people who would work either way ranges from $1.85 to $19.74 if the offer never prevents employment. Allowing up to one per cent in each group to work only without the offer widens the range to −$4.30 to $26.00. The example weights two groups equally and caps weekly earnings at $500. National Job Corps Study via causalweight.*

![Scenario gains relative to the best available rule and three intervals for a paired earnings difference.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-training-rule.png)

*A model allocates 71 hypothetical training places among 178 people in a test sample. Its estimate of the gain over a lottery is $600 in annual earnings per person. All three ranges include zero. National Supported Work data from Rajeev Dehejia.*

![Enrollment and subsidy rates versus score, and adjusted jump intervals at three curvature limits.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-cutoff-width.png)

*At a Colombian scholarship threshold, the share receiving aid rises more sharply than enrolment. The range of plausible effects depends on how much the curves on either side can bend. Londoño-Vélez, Rodríguez and Sánchez, replicated by Cattaneo, Idrobo and Titiunik.*

![Home and workplace earnings divergence in Rhode Island at six spatial scales in 2019 and 2023.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-jobs-scale.png)

*Grouping Rhode Island jobs by census tract suggests greater separation between earnings groups at work than at home. Grouping the same records by county reverses the comparison. US Census Bureau, LODES.*

![Payments relative to the design budget and changes in unmet need relative to an equal distribution of annual spending.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-maize-support.png)

*In a model of support for maize growers in Burkina Faso, equal annual payments leave slightly less need unmet than payments tied to a combined index. Using a weather index alone reverses the result. CY-Bench harvest data and hypothetical payments.*

![Costs for four illustrative index contracts in adverse fitting conditions and later seasons with unchanged fitted resources.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-funding-seasons.png)

*A single coverage limit gives the lowest costs in the worst quarter of the Florida storm seasons used to choose a plan. A contract that restores coverage performs better over the next 15 seasons. NOAA rainfall records with simulated bills and insurance terms.*

</details>

<details>
<summary>Urban transport and water infrastructure</summary>

![January maximum regret at five hold limits and changes in daily passenger time during February.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-holding-cost.png)

*A simulated one-minute hold at Utrecht Centraal saves 137 passenger-minutes per morning in February 2025. Omit 14 February and the saving falls to just over two. The model assumes 60 free places. Train times from Rijden de Treinen, CC BY 4.0.*

![Station transfers before rush hour and the minimum service level under four policies.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-bikes-peak.png)

*A Dublin simulation moves eight bikes out of a full station. Sharing them among three destinations raises the lowest pickup or return success rate from 50.6 to 72.1 per cent, at a cost of 1.49 extra unserved requests on average. Dublin City Council station reports via Smart Dublin, Creative Commons Attribution.*

![Changes in admitted load by event and sensitivity to delayed readings, concentration errors and initial storage.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-capture-gates.png)

*A simulated gate captures 40.1 kg more chemical oxygen demand than passive storage in the first 12 Berlin storms. One storm accounts for the entire advantage. Across ten later events it captures 13.2 kg less. MIA-CSO data from Caradot, Matzinger and Sonnenberg, CC BY 4.0.*

![Measured hydrographs and two predictions with and without delay in laboratory storms of 30 and 80 millimetres per hour.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-outlet-time.png)

*Allowing water time to reach a pipe outlet improves the match with measured flow at two rainfall rates held back from the fit. A difference in total volume remains. WASHTREET data from Naves, Anta, Suárez and Puertas, CC BY 4.0.*

</details>

<details>
<summary>Seas, rivers and the atmosphere</summary>

![A histogram of increases in tidal peaks and the number exceeding each threshold under two sampling schedules.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-tide-sampling.png)

*At Charleston, South Carolina, six-minute readings catch eight tidal peaks above the local minor flood threshold in 2024. Hourly readings catch seven in the same 694 cycles. NOAA tide station 8665530.*

![Cumulative distributions of temperature interval widths and heat exposure at the surface and at reef depth.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-reef-records.png)

*Daily heat reports let the model recover which side of a temperature threshold all 154 hidden observations in Palau fell on. Weekly reports leave every case open. The second panel compares underwater and surface heat exposure. NOAA Coral Reef Watch and Lippert and colleagues, CC BY 4.0.*

![Global maps of coarse sea-surface temperature and the fraction of ocean within each cell at or above 28 degrees Celsius.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-warm-support.png)

*On 4 July 2024, averaging sea temperatures over larger cells before applying a 28 °C threshold reduces the estimated warm area by 376,490 km². Counting the warm fraction of each cell preserves the total. NOAA OISST v2.1.*

![Shared and distinct sites of two designs, with three expected squared error comparisons.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-station-loss.png)

*Moving one simulated Pacific temperature sensor 60 degrees east reduces the largest expected error during outages. Average error rises slightly. NOAA ERSSTv5 temperatures and simulated instrument errors.*

![Arctic launch locations paired with prediction errors for individual and block omissions in time order.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-arctic-flux.png)

*A model of Arctic water vapour transport makes much larger errors when whole segments of a flight are withheld than when single measurements are removed. HALO observations from George and colleagues, PANGAEA 968900, CC BY 4.0.*

![Footprint coverage on 20 and 21 June 2023 and local differences of tropospheric nitrogen dioxide where both visits have accepted measurements.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-swath-change.png)

*Two satellite passes near Athens both cover 8,588 of the 9,746 square kilometres observed across the two days. The comparison uses that common area to measure changes in nitrogen dioxide. Contains modified Copernicus Sentinel-5P TROPOMI data (2023), processed by KNMI.*

![Measured and predicted particulate mass and errors when sulfate is observed, downweighted or missing.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-sulfate-test.png)

*Withholding sulphate measurements from a Baltimore aerosol model raises its error in predicting particle mass from 2.83 to 3.32 micrograms per cubic metre. US Environmental Protection Agency example via ESAT.*

![Ranked changes in lake height error and observed residuals for storage change at Calamus Reservoir.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-lake-passes.png)

*Across 97 lakes, accounting for repeat satellite passes lowers average height prediction error by less than half a millimetre. At Calamus Reservoir, intervals based on satellite errors alone cover just one of 19 measured storage changes. SWOT, USGS and Bureau of Reclamation.*

</details>

<details>
<summary>Forests, grasslands and changes in the land surface</summary>

![Individual ring widths and their average alongside cumulative counts under two recovery definitions.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-pine-recovery.png)

*Eleven of twelve ponderosa pines in Arizona regain their pre-2002 growth rate at least once by 2007. Only two reach it in consecutive years. Tree rings from O’Neill and Fulé, NOAA archive AZ618.*

![Expected richness by plot count and joint detection of three rare taxa under two budget policies.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-meadow-design.png)

*A simulated meadow survey designed to find as many species as possible can miss rare plants. Setting a minimum detection chance for each of three rare taxa raises the chance of finding all three together to four per cent under one model. Dutch dune meadow records from Jongman, ter Braak and van Tongeren via vegan.*

![Tree locations and fitted intensity across a 50-hectare plot with prediction error under three spatial validation designs.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-terrain-transfer.png)

*In strips of a Panamanian forest held back from a model fit, observers counted 3,604 stems. A model using area alone predicts 3,680. A more flexible model that performed well close to known sites predicts 7,235. Barro Colorado Island plot.*

![Hours of observed and filled carbon exchange and root mean square errors after seven-day and 120-day omissions.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-carbon-outages.png)

*At Harvard Forest, reconstructing 120 days of missing carbon exchange observations yields larger errors than filling short gaps at all three turbulence thresholds tested. Data from Munger and Wofsy, Harvard Forest HF004.*

![Estimated forest gains and losses, uncertainty of net change, and a sensitivity range that crosses zero.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-forest-labels.png)

*The same 4,629 US reference sites support different estimates of forest change between 2011 and 2016 as analysts vary how much weight to give alternative land-cover labels. USGS National Land Cover Database reference data.*

![A California grid of hits, misses and false alarms next to specificity inside and outside the mapped fire.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-severity-window.png)

*A fire disturbance rule developed in New Mexico correctly excludes 85 per cent of negative cases in a California window. Restricting the comparison to cells with more mapped burn coverage lowers the figure to 30 per cent. MODIS reflectance and Monitoring Trends in Burn Severity data.*

![Arcs connect 61 acquisitions. The same graph permits three different ranges on the highlighted date.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-radar-bridge.png)

*One radar image pair connects a date near Mount Etna to the rest of the record. A 28 mm shift on that link changes the recovered movement on that date while leaving all closed-loop checks unchanged. Envisat sample from Dalaison and Jolivet.*

</details>

<details>
<summary>Stars, gravitational waves and gamma rays</summary>

![Model radial velocities across 1,127 candidate stars and cumulative residual distributions for all available spectra and a precision subset.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-cluster-radial.png)

*A common motion model for the Pleiades predicts velocities along the line of sight. The median absolute error across 424 withheld measurements is 1.95 km/s. Large discrepancies push the root mean square error to 39.17 km/s. ESA Gaia DR3 and the catalogue of Li, Pang and Tang, CC BY 4.0.*

![The later Keck visits miss the narrow velocity minimum. A cumulative error curve favors the eccentric fit.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-eccentric-test.png)

*An eccentric orbit reduces the error in predicting 49 later velocity measurements of HD 3651 from 10.39 to 4.42 metres per second. Five earlier visits set the instrument offset. NASA Exoplanet Archive, Fischer and colleagues, Howard and Fulton.*

![Sky maps, numbered discrete telescope footprints and the counterpart star, covered only in the later calculation.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-host-fields.png)

*A revised sky map for the gravitational wave event GW170817 changes where a telescope would point. Redesigning a hypothetical search for that map raises the modelled chance of finding the source from 21 to 34 per cent. The revised map became available after the initial alert.*

![Published and calculated gravitational-wave background limits at 25 Hz and their fractional differences across 27 power-law slopes.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-gw-slope.png)

*A simplified analysis of data from the first four gravitational wave observing runs through O4a yields upper limits that differ from the published values by up to 10.7 per cent. LIGO, Virgo and KAGRA, release G2502630-v1.*

![Log score gains from curvature and multipliers for source counts predicted for five instruments.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-crab-counts.png)

*Leaving out each of five instruments in turn, a curved gamma-ray spectrum predicts the missing Crab Nebula counts more closely than a simple power law. Joint Crab data from Nigro and colleagues.*

</details>

<details>
<summary>Chemistry and materials</summary>

![Temperature and enthalpy estimates with one standard error under five heat capacity and uncertainty assumptions.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-melting-fit.png)

*A more flexible heat capacity model shifts the predicted melting point of vanillin from 356.57 to 355.62 kelvin. The measured value is 355.7 kelvin. Uncertainty in the heat of fusion increases. Almeida and colleagues via NIST ThermoML.*

![Late measurements near 775 nanometres and errors for ten spectral bands under two fits.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-film-transfer.png)

*Ten bands of light track how a perovskite film responds to a pulse. At one tenth of the original excitation, refitting the decay rates improves late predictions over changing the amplitudes alone. Li and colleagues (2026), CC BY 4.0.*

![Liquidus temperatures beside the heat absorbed at the eutectic, with two alternatives for solid solubility.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-alloy-heat.png)

*Lowering the assumed solubility recovers a missing peak in a tin alloy containing ten mole per cent bismuth. It increases the average error in six measurements of the temperature at which the alloy becomes fully liquid. Božinović and colleagues and NIST.*

![Free energies in two decoupling stages and the discrepancy between two computational estimates and the experimental hydration energy.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-hydration.png)

*Two ways of estimating the free energy of transferring benzene into water agree within their sampling error. The gap between the calculations and the laboratory value is larger. Ian Kenney’s benzene data via alchemtest.*

![Paired nitrogen-15 and oxygen-18 measurements of aerosol nitrate with uncertainty bars and calibration lines.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-nitrate.png)

*A calibration of nitrate isotope measurements accounts for uncertainty on both axes. The scatter in the oxygen-18 results still exceeds the stated measurement uncertainties. W. W. Walters, CC BY 4.0.*

</details>

<details>
<summary>Quantum measurements and physical signals</summary>

![Spin measurements at 48 pulses in two delay windows with predictions from a white floor and a banded noise spectrum.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-diamond-delay.png)

*Measurements of a single spin in diamond help predict two dips in longer pulse sequences. The overall shape is more reliable than the estimated strength in any one frequency band. Martina and colleagues (2023).*

![Paired multinomial deviances with the same pulse settings held out under each model.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-pulse-test.png)

*Allowing correlations across two time intervals improves predictions on 47 of 66 test settings in Queensland and 41 of 66 on IBM Perth. Control and readout errors can also influence the comparison. Data from Giarmatzi and colleagues.*

![Heat current and variance rate at four energy splittings under clustered and resolved descriptions.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-heat-contact.png)

*Two nearby transitions in a simulated three-level system can interact with heat reservoirs together or separately. At one small separation the two calculations give currents that differ by a factor of nearly nine.*

![Minimum channel distances between five simulated times and a comparison of model, sample estimate and independent lower bound.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-channel-relay.png)

*In a simulated pair of qubits, the study measures how closely a physical operation on an earlier output can reproduce a later one. A second simulated measurement places a lower limit on the error.*

![Log pressure amplitudes and change alerts for two rates of driving voltage increase.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-pressure-onset.png)

*In a heated tube, a warning 51.9 seconds before a pressure change falls outside a two-second response window. A second run gives 0.35 seconds of warning. Measurements from Pavithran and Sujith via Bury and colleagues.*

![Training estimates with profile support and later confidence sets for two backgrounds and five selections.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-aftershock-ratio.png)

*The estimated average number of direct aftershocks per event in the Ridgecrest model falls from 0.838 to 0.331 when the model allows the background rate to decline. CaltechDATA AWR catalogue, version 2.*

</details>

<details>
<summary>Geometry and statistical physics</summary>

![Ten pairs of cities with circles at tabulated distances and squares at the fitted ultrametric under two error criteria.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-road-hierarchies.png)

*A historical road table lists 1,662 km from Cologne to Geneva. Adding its distances via Paris gives 978 km. Fitting all five cities into a distance hierarchy requires at least one adjustment of 574.5 km. R eurodist data.*

![Convergence of the transported frame and displacement, then two circular calculations compared with Gravity Probe B.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-frame-drift.png)

*A numerical model of gyroscope drift agrees with the circular-orbit formula to 0.001 milliarcseconds per year. The more detailed Gravity Probe B mission model gives a difference of about 15 in the same units. Everitt and colleagues (2011).*

![Contours of minimum weighted energy with a diagonal zero set on the left and a single zero on the right.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-sensor-lifts.png)

*Changing the constraints at hidden sensors changes the minimum cost of reconciling the same two visible readings. The example tracks which hidden values remain free.*

![First imaginary field zero against number of spins and crossing temperatures for adjacent sizes of square lattices.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-partition-edge.png)

*In a small system, a zero of the partition function moves towards the real axis as the system grows. The one-dimensional comparison initially follows a similar path before settling at a positive distance.*

![Scatter and covariance ellipses for partition zeros, and distributions of estimated variance using contiguous or mixed blocks.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-block-variance.png)

*Shuffling observations within each simulated record preserves its histogram. Mixing observations across blocks reduces the estimated variance of the real part of a fitted root by a factor of about 15.*

</details>

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
