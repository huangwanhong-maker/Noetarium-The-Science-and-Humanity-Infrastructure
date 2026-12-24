# Noetarium generates city-block designs and compares sunlight, floor space and heating demand

11 November 2026 · Research News

**Summary:** Noetarium’s new architecture tool generates alternative building forms and compares six measures, including floor space, winter sunlight and modelled heating demand. A study of three Melbourne blocks reveals trade-offs between density, setbacks and exposed walls. The update brings design search, environmental calculations and comparison charts into one research workflow.

Noetarium has added an architecture tool that generates alternative arrangements of buildings on a city block and shows what each gains or gives up. Users can choose height and setback rules, search thousands of possibilities, and compare floor space, winter sunlight, heating demand and connections to the surrounding streets.

Committed on 11 November, the update gives the open-source project’s Urban Science Workbench a working design loop: define constraints, generate building forms, evaluate them and inspect the alternatives in their geographic setting. Its first study examines three Melbourne blocks and finds that designs admitting more winter sunlight can sacrifice substantial floor space, while exposing more exterior wall can raise the modelled heat needed per square metre. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/82506ded3b1045e3adc4abf5e5182cda8d344e2f/development/release-notes/2026-11-11.md)

The tool begins with a block selected on the map. Existing building footprints stand in for land parcels. It constructs lower building bases, or podiums, with upper sections that must fit inside envelopes determined by the chosen rules. A design may also include a six-metre-wide passage across or along the block.

Three example rule sets explore different forms: street walls with towers set back above them, mid-rise buildings, and towers separated from their neighbours. They specify limits on height and total floor area, distances from boundaries, and the proportion of the street edge occupied by buildings. These are declared research assumptions; they do not reproduce Melbourne’s planning scheme. [Architecture tool](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/82506ded3b1045e3adc4abf5e5182cda8d344e2f/applications/urban-science-workbench/plugins/architecture/README.md)

![A generated arrangement of podiums and towers on a Melbourne block, with a panel comparing six measures against the existing buildings.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/82506ded3b1045e3adc4abf5e5182cda8d344e2f/assets/gallery/design-01-balanced.jpg)

*The workbench’s “balanced” example contains about 135,000 m² of floor space, compared with 181,000 m² in the mapped existing block, and approximately 18% more modelled winter sunlight on surrounding open ground. Its estimated heating demand per square metre is higher. This interface demonstration is separate from the study runs below. Image: Noetarium; geographic credits appear in the screenshot.*

Each candidate receives six scores: floor area, winter sunlight on surrounding streets, sunlight on neighbouring façades, heating demand per square metre, street-network integration, and floor area reachable within a five-minute walk. The last two are measures of network structure and spatial reach; they do not directly count pedestrian activity, residents or jobs.

The search uses NSGA-III, an established evolutionary optimisation method developed by Kalyanmoy Deb and Himanshu Jain. It retains a set of competing alternatives rather than reducing every objective to a single score. In the resulting set, improving one measure generally requires giving up something elsewhere. These are the trade-offs found by the search, not proof that no better design exists. [Original method](https://www.egr.msu.edu/~kdeb/papers/k2012009.pdf)

The workbench can highlight designs that favour a particular measure or select a “balanced” option using the worst of six rescaled scores. That label describes the software’s selection rule, rather than a judgement that the design best represents community priorities.

The accompanying draft study applies the same design engine to blocks near Collins Street and Bourke Street, and to a row-house block in Carlton. Each standard run evaluates 7,680 candidates. The Collins Street case is repeated with different random seeds to examine how much the search result changes. [Study methods and findings](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/82506ded3b1045e3adc4abf5e5182cda8d344e2f/research/experiments/2026-11-09-what-could-be-built/README.md)

On the Collins Street block, one rule set permits a street wall up to 24 metres, with towers set back 10 metres above it and an overall height limit of 100 metres. Across three searches that require at least half the existing floor space to remain, the designs with the most floor space retain approximately 96–98% of the mapped baseline. On the Bourke Street block, the corresponding search reaches about 78%.

Sunlight improves at a cost. The strongest street-sunlight results in those three Collins Street searches are 38–54% above the baseline. Among designs retaining at least four-fifths of existing floor space, the best sunlight gains are approximately 10–16%. The metric combines sunlit area with sampled exposure around midday on the winter solstice; it is not a year-round daylight or thermal-comfort assessment.

Carlton produces a different range of possibilities. Under the street-wall-and-towers rules, the search finds designs with roughly twice the existing floor area. Other alternatives provide about 16% more winter sunlight. These are separate options, illustrating how the same assumptions produce different trade-offs in a low-rise block and a dense city-centre block.

![Parallel-coordinate chart comparing six measures for 128 retained Collins Street designs against the existing block.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/82506ded3b1045e3adc4abf5e5182cda8d344e2f/assets/gallery/design-05-front.jpg)

*Each line represents one retained design from a Collins Street study run. The dashed line marks the existing block. More floor space and sunlight score favourably, while lower heating demand is preferred. The alternatives expose the trade-offs between these measures; they are not approved building proposals. Image: Noetarium; source geometry: OpenStreetMap contributors.*

The heat calculation offers a counterweight to the sunlight gains. None of the retained designs in the study’s reported results uses less modelled heating energy per square metre than its existing-block baseline. In the repeated Collins Street searches, even the lowest heating-demand alternatives require about 7–20% more. Shared walls help the existing buildings in this calculation: stepping towers back exposes additional surfaces to the outside air.

That finding concerns a deliberately simplified model. It balances heat losses through exposed walls and roofs against solar gains, using assumed outdoor temperatures of 8°C by day and 4°C by night. It leaves out heat storage, ventilation, internal gains, diffuse light and shading of roofs by neighbouring buildings. The results compare building envelopes under those assumptions; they do not predict energy bills. [Heat-model implementation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/82506ded3b1045e3adc4abf5e5182cda8d344e2f/domains/architecture/environment/include/architecture/environment/balance.hpp)

The calculations are also limited by the geometry and search. Building footprints substitute for actual parcels, mapped heights can be incomplete, and shadows are calculated for simplified building volumes on flat ground. The study reports that the search has not converged: changing its random seed still changes the extremes. Its results are candidates for further investigation, not established physical limits on what a block could accommodate.

The update also makes comparisons easier to share. Capturing a design view sends five accompanying trade-off charts into the project’s Studio, where they can be arranged alongside the map. Beneath the interface, reusable geometry and architecture components handle setbacks, building form, frontage, shadows and heat; the same design engine can run a study without opening the workbench. [Development record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/82506ded3b1045e3adc4abf5e5182cda8d344e2f/development/decisions/0089-what-could-be-built.md)

For future research and public discussion, the value lies in making design choices examinable. More floor area, more sunlight and lower heating demand need not favour the same building form. Better parcel records, floor-by-floor uses and more complete environmental models could make the comparisons more useful. The current tool provides a way to show those competing objectives together, and to ask which assumptions and priorities should guide the next design.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
