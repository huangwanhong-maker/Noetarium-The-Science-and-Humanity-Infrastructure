# Noetarium Examines the Trade-Offs of Early Water Rationing

**Summary:** In a reservoir simulation, early rationing cuts the worst monthly shortage by a third while increasing total unmet demand over the year by 26%. Noetarium’s new environmental tools also explore urban drainage, water loss from soil and plants, air quality and habitat protection.

**19 December 2026**

In August, a simulated reservoir still holds enough water to meet the month’s demand. The operator can deliver the full amount or start rationing to keep more water in storage for the dry months ahead.

Noetarium’s [reservoir simulation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/hydrology/water_security.md) follows both decisions through December. The reservoir holds up to 80,000 cubic metres, and customers request 20,000 cubic metres each month. Both operating rules release enough water downstream to meet the same environmental target.

If the operator supplies as much water as possible each month, customers receive the full amount through September. In November, the worst month, deliveries fall short by 13,200 cubic metres. Starting rationing in August cuts November’s shortfall to about 8,900 cubic metres.

Under early rationing, the annual shortfall rises from 25,250 to 31,840 cubic metres, an increase of 26%. The reservoir ends December with an extra 7,753 cubic metres in storage. Customers are still facing shortages under both rules when the simulation ends. What happens to that extra water depends on the following year’s inflows and demand.

![Early rationing leaves more water in the reservoir in December. Monthly shortages begin in August under rationing and in October under the other rule.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/9ef63ecd73082f3bffcbb79f2c05bba733208ba8/assets/gallery/matter-water-security.png)

*The green line shows the water left in storage when deliveries are reduced as accessible water falls below 60,000 cubic metres. The bars show the amount customers requested and did not receive. Noetarium simulation.*

The difference between a peak and a total also matters over the course of a single storm.

In a [model urban catchment](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/hydrology/stormwater.md), a storm drops 63.25 millimetres of rain on one hectare. In one layout, runoff from paved surfaces flows directly towards a drain. In the other, a retention basin covering 500 square metres takes 80% of that runoff. The basin gives water more time to soak into the ground. During the heaviest rain it still overflows.

With the basin in place, peak flow at the outlet falls by 13%, from 157 to 136 litres per second. Both peaks exceed the drain’s capacity of 75 litres per second. Adding up the excess flow over the storm gives a much larger difference. The volume above capacity falls by 52%, from about 127 to 61 cubic metres.

![A retention basin reduces peak flow and halves the volume above the drainage threshold. Less of a tracer reaches the outlet.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/9ef63ecd73082f3bffcbb79f2c05bba733208ba8/assets/gallery/matter-stormwater.png)

*The shaded areas show water arriving above the drain’s capacity. At right, a tracer tracks material washed off the site. The model counts the amount entering the soil separately from the amount removed by treatment. Noetarium simulation.*

A drain may have to cope with storms for decades. Noetarium’s [risk calculation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/climate-risk/hazards.md) illustrates why the length of that period matters. Suppose a particular rainfall level has a 1% chance of being exceeded in any year. If the years are independent and the chance stays constant, the probability of crossing that level at least once in 30 years is about 26%.

The [planning model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/climate-risk/pathways.md) allows that risk to change over time. It also accounts for delays between a decision to build and the day a project begins to protect people. For each proposed timetable, it tracks costs alongside the number of people affected and the time they spend without service.

The choice of time interval also changes which rainfall event stands out in the [weather record near Melbourne](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/climate/extremes/README.md). In 2025 the wettest day was 12 March, with 28.5 millimetres of rain. The wettest five-day stretch came more than seven months later, from 31 October to 4 November, with 51.2 millimetres.

Noetarium used hourly estimates for a grid point near Melbourne from [Open-Meteo’s historical weather archive](https://open-meteo.com/en/docs/historical-weather-api). The program grouped the readings into days using Coordinated Universal Time. Across the complete years from 2009 to 2025, the largest daily total came in 2022. The largest five-day total came in 2011.

![Daily temperatures near Melbourne in 2025 and annual maxima for one-day and five-day rainfall from 2009 to 2025.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/9ef63ecd73082f3bffcbb79f2c05bba733208ba8/assets/gallery/matter-weather.png)

*In 2025, the highest hourly temperature on 56 days exceeded the seasonal threshold calculated from 2009–2018. At right, the largest daily total was 60.6 mm and the largest five-day total was 93.7 mm. Noetarium calculation. Weather data by Open-Meteo.com (CC BY 4.0), from Copernicus ERA5.*

A separate [drought experiment](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/climate/drought/README.md) runs the same year of rainfall twice. In the second run, every day is 4 °C warmer. Wind, relative humidity and sunlight stay the same.

An index based on three months of rainfall gives identical results for the two years. To see the effect of the extra heat, the program estimates how much water would evaporate from the soil and pass through the leaves of [well-watered grass](https://www.fao.org/4/X0490e/x0490e08.htm). Over the year, that demand exceeds rainfall by 182 millimetres in the cooler case and 340 millimetres in the warmer one.

![Identical rainfall produces the same precipitation index. Estimated annual water demand exceeds rainfall by a larger margin in the warmer year.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/9ef63ecd73082f3bffcbb79f2c05bba733208ba8/assets/gallery/matter-drought.png)

*Each simulated year receives 1,110 millimetres of rain. The curves show cumulative rainfall minus the estimated water demand of a reference grass surface. The model uses a synthetic climate at 37° north. Noetarium calculation.*

The location of a measurement matters too. Noetarium’s [air quality model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/air-quality/monitoring.md) uses readings from monitoring stations to estimate concentrations where people live. In a synthetic town of 600 residents, the population-weighted average is 11.8 in the model’s units. Even with that average below an illustrative threshold of 13, the model estimates that about 174 residents live in areas above the threshold.

The software can also compare locations for a new monitor by estimating how much each would reduce uncertainty in the town-wide average.

For wildlife surveys, the number of visits to each site can change the picture just as sharply. In [Noetarium’s monitoring experiment](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/ecology/occupancy/README.md), observers visit each of 320 simulated sites five times in the first season. They record the species at 149 sites. By the seventh season, each site gets one visit and the count falls to 62.

Because the surveys are simulated, the actual number of occupied sites is known. It rises from 181 to 190 over the same period. Each visit has only a 32% chance of detecting the species at an occupied site. The model uses the pattern of sightings and missed detections on repeat visits to estimate how many sites the species uses.

![Fewer visits lead to fewer sightings while the proportion of sites occupied by the species stays close to 60%.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/9ef63ecd73082f3bffcbb79f2c05bba733208ba8/assets/gallery/matter-occupancy.png)

*The boxes below the left curve give the number of visits per site. At right, the dashed line shows actual occupancy in the simulation and the green line shows the model estimate. The panels use different vertical scales. Noetarium simulation.*

A change in map coverage can have the opposite effect, hiding a real loss. In an [example of ecosystem accounting](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/ecology/accounts/README.md), a habitat covers two hectares on both maps. One hectare has changed to another habitat type. A hectare that lay outside the first survey appears on the new map and brings the total back to two.

The [conservation planning experiment](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/156d4b406d25e30c74c3157b1283669cc0b6f520/domains/ecology/conservation/README.md) returns to the trade-off between average performance and the worst outcome. A planner must choose among eight sites within a fixed budget. Each possible selection earns a score for meeting habitat targets under three scenarios.

The plan with the highest weighted average scores 62.3% overall and 29.3% in its worst scenario. At the same cost limit, a plan chosen for its performance in the worst case lifts that low score to 54.7%. Its average falls to 59.6%.

![The plan chosen for its worst result performs better in scenarios B and C. The plan chosen for its average performs better in scenario A.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/9ef63ecd73082f3bffcbb79f2c05bba733208ba8/assets/gallery/matter-conservation.png)

*Both plans have a budget of eight cost units. The average gives weights of 60%, 25% and 15% to scenarios A, B and C. At right, the program chooses sites afresh at each budget. Noetarium calculation.*

As in the reservoir experiment, the choice depends on which outcome matters most. Here the plans differ by less than three percentage points on average and by more than 25 points in the hardest scenario.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
