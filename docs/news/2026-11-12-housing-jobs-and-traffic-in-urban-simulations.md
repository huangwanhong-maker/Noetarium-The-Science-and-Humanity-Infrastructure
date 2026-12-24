# Noetarium connects housing, jobs and traffic in simulations of urban change

12 November 2026 · Research News

**Summary:** Noetarium can now simulate how housing, jobs and congested roads affect one another over ten or twenty years. A companion study examines New York employment records and exposes an important limitation: fitting total growth does not reproduce its neighbourhood distribution. The update makes both scenarios and their empirical tests available for further research.

Noetarium has added a model that follows the interaction of housing, employment and transport year by year. Researchers can place changes on a city map, including a widened road, additional jobs or permission for more dwellings, and compare the resulting development with a baseline scenario.

The update, committed on 12 November, also includes a demanding test of its assumptions. A study using New York employment records finds that the combined model can be adjusted to match overall growth while still failing to explain where that growth occurs. Together, the application and study provide a way to explore urban change and examine whether the mechanisms used to explain it survive comparison with data. [Development record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/16783b81eda9a60964ef04d2128f425bd62843db/development/decisions/0094-land-use-and-transport-interacting.md)

The new layer in the Urban Science Workbench runs ten or twenty simulated years, once with the selected changes and once without them. Cells on the map show differences in the number of households, while roads display their loads during the morning peak. Users can move through the years and inspect changes in rents, journey times and the places gaining or losing households.

Its central mechanism connects processes that operate at different speeds. Construction responds to the previous year’s rents, subject to the space permitted for development. Households choose locations partly according to access to jobs. Their journeys then load the road network, where congestion changes travel costs and accessibility. Those changes feed into the next year’s housing decisions. The underlying C++ model is also available through an API for studies outside the visual application. [Model and application](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/16783b81eda9a60964ef04d2128f425bd62843db/applications/urban-science-workbench/plugins/land-use/README.md)

In a Melbourne demonstration, adding 40,000 jobs at Fishermans Bend and widening a road produces about 1.34% more households in the modelled area after ten years than in the baseline. Rents initially rise in the places gaining demand, then ease as the model adds dwellings. These are consequences of the selected scenario and assumptions, rather than an assessment of an actual development proposal.

![The Urban Science Workbench showing a Melbourne scenario with additional jobs, a widened road, household changes and road loads after ten simulated years.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/16783b81eda9a60964ef04d2128f425bd62843db/assets/gallery/luti-01-fishermans-bend.jpg)

*The Melbourne scenario shows 211,708 modelled households after ten years, compared with 208,905 in the baseline. Colours show simulated household changes and road loads. Image: Noetarium; map sources include JRC, Overture Maps, OpenStreetMap contributors, EOX, NASA, Mapzen and NOAA, with credits displayed in the image.*

The application’s starting conditions contain substantial approximations. Population cells become households using an assumed household size; workplace floor area becomes jobs using an assumed area per job. Road speeds and capacities follow declared road classes. Initial rents are normalised, and behavioural parameters are not fitted separately to each place. These choices make a scenario possible where detailed local records are unavailable, but also determine what its results can support.

The accompanying New York study provides a separate empirical exercise. It uses the US Census Bureau’s LEHD Origin-Destination Employment Statistics, known as LODES, for ten selected years between 2002 and 2023. The project aggregates home–work links to 2,327 census tracts and retains jobs whose home and workplace are both within the five boroughs.

These statistics count jobs linked to residential and workplace locations. A person holding two jobs can contribute twice; the study therefore uses a measure of employment associated with residents in place of actual household counts. The Census Bureau describes its public data as tabulated and modelled administrative records subject to error. [Study methods](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/16783b81eda9a60964ef04d2128f425bd62843db/research/experiments/2026-11-12-land-use-and-transport/README.md), [Census data documentation](https://lehd.ces.census.gov/data/)

One part of the study asks how strongly distance affects the distribution of home–work links. A fitted distance-decay parameter falls from approximately 0.146 per kilometre in 2002 to 0.127 in 2023. Yet the mean straight-line distance remains close to 9.4 kilometres. The changing coefficient describes the model’s relationship between distance and flows; it does not establish that people spent less time travelling.

The fitted relationship also transfers reasonably well between years. Using the 2010 distance parameter with the known 2019 totals at each home and workplace gives an overlap score of 0.598 against the recorded flows, almost identical to 0.597 when using 2019’s own fitted parameter. This comparison tests the allocation of flows given later totals. It does not predict those totals in advance. [Committed results](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/16783b81eda9a60964ef04d2128f425bd62843db/research/experiments/2026-11-12-land-use-and-transport/results/summary.json)

The combined land-use model faces a harder test. Its construction rate is adjusted until growth in the study’s resident employment measure matches the recorded 23.9% increase between 2010 and 2019. Across the 2,215 tracts used for comparison, however, modelled and recorded changes have a correlation of approximately −0.04. Applying the same proportional growth everywhere performs better on the study’s error measure.

![A scatter plot comparing modelled and recorded changes in resident employment across New York census tracts between 2010 and 2019.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/16783b81eda9a60964ef04d2128f425bd62843db/assets/gallery/luti-07-model.jpg)

*Matching the total leaves the spatial pattern unexplained. Each point compares modelled and recorded logarithmic change in the resident employment measure for a tract. The correlation is −0.04 across 2,215 tracts. Figure: Noetarium; underlying employment statistics: US Census Bureau, LODES 8.*

The study also finds that, within boroughs, greater gains in its job-accessibility measure are associated with weaker growth in resident employment. That association challenges the model’s assumed response in this dataset. It does not show that improving transport causes neighbourhood decline, or establish which omitted mechanism explains the pattern.

Important information remains absent. The New York exercise uses straight-line distances rather than subway or road travel times, and it contains no observed rents, rezoning histories or individual relocation records. The workbench’s road simulations also simplify travel to one mode and one dwelling type. The reported failure therefore concerns this specification and test, rather than every possible relationship between accessibility and urban development.

For future research, the value lies in making those mechanisms replaceable and their consequences inspectable. Transit travel times, observed rents or development constraints could support sharper tests. Researchers can compare revised models against the same published results and ask whether greater complexity improves their ability to explain neighbourhood change.

For society, the potential is a more transparent discussion of housing and transport decisions: which outcomes follow from the evidence, which depend on assumptions, and where a model performs poorly. The present release supplies an open research framework for that work. Its scenarios still require local evidence and validation before they can support claims about a real city’s future.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
