# Urban Studio links city tree inventories with canopy maps and planting scenarios

13 November 2026 · Research News

**Summary:** Noetarium’s new Urban Studio brings tree diversity, canopy cover, carbon estimates and planting scenarios into one project workspace. Its Melbourne example combines public records with explicit modelling assumptions, showing how canopy varies around homes and how the survival of young trees affects a simulated forest’s future.

Noetarium has added a new workspace for studying a city’s living environment, beginning with its trees. Urban Studio brings inventories, ecological calculations, maps and research notes into one project, allowing users to examine what an urban forest contains, where its canopy lies and how it might change under different planting assumptions.

The release, committed on 13 November, also establishes the project’s ecology domain with implemented methods for biodiversity, tree populations, carbon estimation and habitat connectivity. Its first plug-in supplies ten tools and example projects using Melbourne’s urban forest and New York’s 2015 street-tree census. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ea03ce3b879716d5f7113352f6c200154d258071/development/release-notes/2026-11-13.md).

![Urban Studio displays Melbourne’s tree inventory coloured by genus, alongside the project’s data, tools and methods register.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ea03ce3b879716d5f7113352f6c200154d258071/assets/gallery/urban-studio-01-the-forest.jpg)

*The Melbourne example brings an inventory of 82,064 managed trees into a project with maps, calculations and a register of methods. Screenshot: Noetarium, MIT licence. Underlying Urban Forest and CLUE data: City of Melbourne, CC BY 4.0.*

The Melbourne project uses a city-managed tree inventory whose recorded update is September 2025. It contains 82,064 trees in streets and parks, with species names and, where available, trunk diameters and arborists’ assessments of remaining useful life. A separate 2021 canopy dataset covers public and private land. These are different records, with different dates and coverage; together they support complementary questions about the municipality’s trees. [Dataset records](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ea03ce3b879716d5f7113352f6c200154d258071/data/registry/melbourne-urban-forest.json), [canopy source](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ea03ce3b879716d5f7113352f6c200154d258071/data/registry/melbourne-tree-canopies.json).

One result shows why the choice of summary matters. Across 603 city blocks, the example’s average canopy cover is 20.1% when each block counts equally. Weighting those same blocks by their number of dwellings lowers the figure to 15.8%. About three quarters of the 114,150 dwellings in the analysis are in blocks with less than 20% canopy cover.

That comparison describes canopy around residential locations at block scale. It does not measure the shade reaching an individual home, a resident’s exposure to heat or differences between social groups. It nevertheless gives researchers a more specific question to investigate: how does the distribution of greenery relate to where people live?

![Melbourne blocks appear as circles sized by dwelling counts and coloured by canopy cover.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ea03ce3b879716d5f7113352f6c200154d258071/assets/gallery/urban-studio-07-the-canopy-homes-stand-under.jpg)

*Each circle represents a block; its size reflects dwellings and its colour represents canopy cover. The calculation uses 2021 canopy mapped onto city blocks. Screenshot: Noetarium, MIT licence. Tree Canopies 2021 and CLUE data: City of Melbourne, CC BY 4.0.*

The tree inventory supports another kind of comparison. Urban Studio counts 642 named species and evaluates the concentration of trees within species, genera and families. Under the supplied 10–20–30 guideline, no single species should exceed 10% of trees, no genus 20% and no family 30%. The example exceeds all three thresholds: river red gum accounts for 10.3% of trees named to species, *Eucalyptus* for 21.6% at genus level and Myrtaceae for 36.0% at family level.

Those are comparisons against a declared guideline, not a measurement of future losses. Users can inspect or replace the rule. Other tools compare diversity across areas at a common estimated level of sampling completeness and examine how closely related their tree species are. [Ecology methods](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ea03ce3b879716d5f7113352f6c200154d258071/domains/ecology/theory/the-urban-forest.md).

The planting tools make the dependence on assumptions especially visible. In the supplied stage model, planting 3,000 trees each year sustains a long-run population of roughly 105,000 under the specified growth and survival rates. The result is most sensitive to survival in the smallest diameter class. This offers a way to examine how maintaining young trees might affect a planting programme, while leaving the rates open to scrutiny.

The calculation is a scenario. Its growth and survival assumptions are inferred or prescribed from a single inventory, rather than measured by following trees through repeated surveys. The separate individual-tree projection calculates variation from independent removals, but that spread does not include uncertainty in the assumed rates themselves.

Carbon estimates have a similar boundary. The example assigns roughly 20,000 tonnes of carbon to the 37,172 trees with usable diameters. More than half the inventory has no diameter-based estimate. The supplied equations also originate in research on United States tree species; applying them to Melbourne introduces a transferability question that the project explicitly records. Equations fitted to southern Australian trees remain future work. [Original biomass research](https://research.fs.usda.gov/treesearch/6996), [implementation notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ea03ce3b879716d5f7113352f6c200154d258071/domains/ecology/theory/the-urban-forest.md).

For habitat connections, the software treats canopy patches as a network and can use an electrical-circuit analogy to identify routes and bottlenecks under a specified resistance surface. The demonstration is not calibrated to a particular animal species. It provides a structure into which species-specific movement assumptions could later be introduced.

These analyses sit within a workspace that keeps data, parameters, results and explanatory boards together. Users can add Python tools, inspect the methods used and send geographically located results to the Urban Science Workbench for viewing in three dimensions. An accompanying Workbench update adds switches for plug-ins and drawing settings, giving users control over the analyses and visual detail they load. [Studio design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ea03ce3b879716d5f7113352f6c200154d258071/development/decisions/0102-the-urban-studio.md), [Workbench documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ea03ce3b879716d5f7113352f6c200154d258071/applications/urban-science-workbench/README.md).

For future research and public discussion, the value lies in making the relationship between records, assumptions and conclusions easier to examine. A planting proposal can be accompanied by its survival assumptions; a canopy comparison by its geographic scale and weighting; a carbon figure by the trees and equations it includes. The studio remains a draft research tool. Repeated inventories, locally fitted equations and field observations will be needed to assess how well its scenarios describe the places where they are used.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

