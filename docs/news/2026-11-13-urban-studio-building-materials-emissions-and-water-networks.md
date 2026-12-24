# Urban Studio estimates building materials, traces emissions and tests water networks

13 November 2026 · Research News

**Summary:** Noetarium has added tools for estimating materials held in buildings, tracing emissions through supply chains and testing water-network service. Examples examine Melbourne’s city centre, EU production and an EPANET test network. New appraisal tools compare alternatives while keeping thresholds, preferences and modelling assumptions explicit.

Noetarium has expanded Urban Studio with tools for investigating the physical systems that sustain everyday life: materials held in buildings, emissions associated with production and consumption, and water delivered through pipes. A companion set of appraisal tools lets researchers compare alternatives while showing how the result depends on their chosen criteria.

The update, committed on 13 November, establishes industrial ecology and civil engineering as implemented domains within the project. Its *Materials and flows* plug-in offers seven tools and three worked examples; *Appraisal and futures* adds four tools for researchers’ own tables. The release also extends the ecology library and adds research-planning templates to Tabula. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/e0e7cf6abfac75b68b10227cccbbd4a685e373f3/development/release-notes/2026-11-13.md).

The first example estimates the materials in 1,524 buildings in Melbourne’s Hoddle Grid. It combines the City of Melbourne’s 2024 building records with OpenStreetMap footprints to approximate floor area, then applies regional material-intensity ranges from RASMI, a published dataset describing construction materials per square metre. [RASMI research](https://pmc.ncbi.nlm.nih.gov/articles/PMC11039455/).

![Urban Studio maps estimated material stocks in Melbourne’s Hoddle Grid, with the calculation’s assumptions and range beside the map.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/e0e7cf6abfac75b68b10227cccbbd4a685e373f3/assets/gallery/urban-studio-materials-01-what-the-buildings-hold.jpg)

*The map shows modelled material stocks, not measured building weights. Screenshot: Noetarium, MIT licence. Sources: City of Melbourne CLUE and RASMI, CC BY 4.0; OpenStreetMap contributors, ODbL 1.0.*

The central estimate is about 11.2 million tonnes across eight materials, with concrete accounting for roughly 61%. But an equally important result is the range: approximately 0.79 million to 50.4 million tonnes under the supplied intensity bounds and unknown building attributes.

No structural type is recorded for these buildings, so the calculation spans all compatible types in the dataset. The central value averages the matching median intensities; it is not a measurement of the actual mix of structures. The resulting envelope is also not a statistical confidence interval for the neighbourhood’s total mass. It expresses the range produced by the selected assumptions, holding the estimated floor areas fixed. [Building-stock method](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/e0e7cf6abfac75b68b10227cccbbd4a685e373f3/domains/industrial-ecology/buildings/include/industrial_ecology/buildings/buildings.hpp).

This makes missing information visible. Better records of structural systems and floor areas could make a material account more useful for studying demolition waste, refurbishment or opportunities to recover materials.

A renewal scenario follows the same stock towards 2050. Keeping floor area constant and assuming a building-lifetime distribution with a mean of 80 years, the example estimates about 3.3 million tonnes leaving through replacement and 3.1 million tonnes entering new buildings. These are conditional flows, not a demolition forecast. The lifetime is declared rather than fitted to Melbourne demolition records, and the scenario does not model refurbishment.

A second example examines emissions through a different kind of account. Using Eurostat’s domestic input–output table and air-emissions accounts for the EU27 in 2022, the tool traces production requirements through interconnected industries and attributes emissions to final uses, including household consumption, investment and exports.

![Urban Studio charts greenhouse-gas emissions attributed to final purchases through EU supply chains.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/e0e7cf6abfac75b68b10227cccbbd4a685e373f3/assets/gallery/urban-studio-materials-05-what-final-demand-emits.jpg)

*The chart displays the leading product groups in the example’s domestic supply-chain account. Emissions embodied in production abroad are excluded. Screenshot: Noetarium, MIT licence. Data: Eurostat, CC BY 4.0.*

The calculation allocates approximately 3.60 billion tonnes of carbon-dioxide-equivalent emissions, including households’ direct heating and travel emissions. Household consumption accounts for about 57% and exports for 23% of the modelled total.

Its boundary matters: this is an allocation of emissions within the domestic account, not a complete global footprint of EU consumption. Production abroad embodied in imports is omitted. The model also assumes fixed input proportions and emissions proportional to output. It can reveal how an account is distributed through supply chains, but does not by itself predict how industries would adapt to a policy change. [Materials and flows documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/e0e7cf6abfac75b68b10227cccbbd4a685e373f3/applications/urban-studio/plugins/materials/README.md).

The water example addresses access to a resource. The new hydraulics solver reads EPANET network files and calculates pressures, flows and delivered demand. EPANET is an established US Environmental Protection Agency tool for modelling water-distribution systems; Noetarium implements its own solver and compares selected results with EPANET. [EPA documentation](https://www.epa.gov/water-research/epanet).

In the supplied Net3 test network, closing each of 117 pipes in turn identifies 19 closures that reduce delivery at one or more junctions under the chosen pressure requirement. The largest modelled disruption leaves about 59% of total requested demand delivered.

![Urban Studio compares reductions in delivered demand when individual pipes in EPANET’s Net3 example are closed.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/e0e7cf6abfac75b68b10227cccbbd4a685e373f3/assets/gallery/urban-studio-materials-09-pipes-lost.jpg)

*An analysis of an example network under stated pressure and initial tank conditions. These are simulated service losses, not incidents in a working city network. Screenshot: Noetarium, MIT licence. Network: EPANET examples, US EPA/Open Water Analytics.*

The project reports agreement within a millimetre of hydraulic head with EPANET 2.2 on the smaller Net1 example at its initial instant. That comparison has a specific scope: the day-long simulator still handles tank and control events at time-step boundaries rather than at EPANET’s exact event times. The demonstration supports further evaluation of the implementation, rather than establishing accuracy for every network or operating condition. [Water-network methods](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/e0e7cf6abfac75b68b10227cccbbd4a685e373f3/domains/civil-engineering/theory/water-networks.md).

The appraisal tools provide a way to discuss choices alongside such calculations. Analysts can specify limits that alternatives must meet before ranking the survivors, assign weights to different criteria, and examine how changing those weights changes the leading option. Other tools compare costs and benefits over time, organise expert-panel rounds and compatible future configurations, and measure agreement between people coding evidence. The software leaves the criteria, thresholds and preferences to the analyst. [Appraisal documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/e0e7cf6abfac75b68b10227cccbbd4a685e373f3/applications/urban-studio/plugins/appraisal/README.md).

Beyond the interface, the ecology library now includes calculations for carbon storage, habitat quality, annual water yield and soil loss on land-cover grids. These are library capabilities; an Urban Studio tool for them remains future work. Tabula’s new research templates provide places to record questions, protocols, model choices and uncertainties.

Together, the additions offer a practical basis for studying how material use, environmental pressures and infrastructure service relate to people’s lives. Their value for future research and public decisions will depend on the quality of local data and validation. The immediate advance is that researchers can inspect both the calculation and the assumptions behind it—and identify which missing information could most improve the next study.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

