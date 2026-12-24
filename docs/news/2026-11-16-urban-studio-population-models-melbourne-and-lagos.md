# Urban Studio adds population modelling with tests on Melbourne and Lagos

16 November 2026

**Summary:** Noetarium's Urban Studio can now compare models of population growth and spatial change, using historical population grids and years withheld from fitting. The first examples, Melbourne and Lagos, show sharply different model performance. Interactive maps expose errors and let users explore future scenarios, while distinguishing population estimates, published projections and the models' own extrapolations.

Noetarium has added a population-dynamics workspace to Urban Studio, allowing users to follow decades of population change, fit competing mathematical models and inspect where their predictions fail. The first comparisons, for Melbourne and Lagos, produce a useful result for anyone seeking a general model of urban growth: approaches that perform well in one city can perform poorly in another.

Committed on 16 November, the new extension brings together population data, the project's dynamical-systems library and interactive maps. It tests growth and movement equations against later years excluded from fitting, then allows selected models to run forward under stated assumptions. The contribution is a working environment for comparing explanations of spatial change, with their errors visible alongside their outputs. [Project design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/25326cb3d4043734a8277feb193d2edac07673ad/development/decisions/0124-population-dynamics.md).

The starting point is GHS-POP R2023A, a population dataset from the European Commission's Joint Research Centre. It provides residential population estimates at five-year intervals from 1975 to 2020, plus projections for 2025 and 2030. Census and administrative counts are distributed across grid cells using information about built-up areas. These maps therefore estimate where people live; they are not direct counts independently observed in every square kilometre. [JRC dataset description](https://data.jrc.ec.europa.eu/dataset/2ff68a52-5b5b-4a22-8f40-c41da8332cfe).

Urban Studio places those estimates on a local one-kilometre grid. The two supplied examples cover an 80-kilometre square around Melbourne and a 70-kilometre square around Lagos Island, rather than administrative city boundaries. Their grids contain 5,636 and 3,047 land cells respectively. Users can step through the years, play the sequence, display changes between successive snapshots or open an individual cell's history. The data-building tool also accepts other locations by latitude and longitude.

![Urban Studio displays Melbourne's estimated residential population in 2020 on a one-kilometre grid.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/25326cb3d4043734a8277feb193d2edac07673ad/assets/gallery/urban-population-01-recorded.jpg)

*Melbourne's population estimates appear cell by cell, with historical years and the dataset's projected years distinguished on the timeline. Screenshot: Noetarium, MIT licence. Population data: GHS-POP R2023A, European Commission JRC, CC BY 4.0; resampled by the project.*

The models borrow mathematical forms used to describe changing physical fields. Growth adds population within a cell; diffusion spreads it down a density gradient; drift redistributes it in relation to a declared spatial feature, such as distance from the centre or the earlier settlement pattern. Other candidates allow growth to slow as density increases. Arrows make the resulting modelled currents visible, but these currents are inferred mathematical quantities, not measurements of individual migration.

The underlying library now fits these equations to thousands of cells observed at relatively few times. Alongside them, the application compares simpler alternatives: leaving the last map unchanged, assigning each cell its own growth rate, and extracting recurring spatial patterns through dynamic mode decomposition. That last method represents the record as combinations of patterns whose contributions change over time.

For the reported comparison, fitting uses 1975–2010, with 2015 and 2020 held aside. One score measures errors across the predicted population field. A second rescales predictions to the later map's total before assessing their spatial pattern; this asks whether a model places population better than simply growing every cell by the same proportion. Total-population error is also reported separately. A close match to the total can otherwise conceal a poor map of where people are estimated to live.

Melbourne illustrates that distinction. The project reports that several growth-and-drift models underestimate the selected area's 2020 population by roughly 16%, missing its later acceleration. Their spatial predictions offer little improvement over uniform proportional growth. The record's dynamic modes perform much better in this comparison, with a reported spatial skill score of 0.87, where zero represents the baseline and one a perfect fit to the held-out maps.

![Model comparisons for Melbourne show an error map and separate scores for the population field and its spatial pattern.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/25326cb3d4043734a8277feb193d2edac07673ad/assets/gallery/urban-population-04-laws-error.jpg)

*The error map shows where the leading model places too many or too few people relative to the 2020 estimate. Rankings concern the two held-out years in this example. Screenshot: Noetarium, MIT licence. Underlying population data: European Commission JRC, CC BY 4.0.*

Lagos gives a different result. The modes and individual-cell growth rates perform poorly. A model combining growth with drift relative to the earlier settlement pattern gives a modest spatial improvement, yet its 2020 total is about 18% too high. In a separate analysis of the area's total alone, a Gompertz growth curve follows the slowing trajectory more closely: the project reports approximately 0.6% relative root-mean-square error across the 2015 and 2020 totals. Success at reproducing that aggregate does not establish where future growth will occur. [Experiment record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/25326cb3d4043734a8277feb193d2edac07673ad/research/experiments/2026-11-16-population-dynamics/README.md).

The fitted examples also offer little support for substantial simple diffusion at this resolution. Candidate diffusion coefficients are either rejected as negative or too small to produce much spreading. That is a result about these model families and estimated population grids. It does not establish that urban migration is absent, nor that buildings alone explain the outcome. The input maps already incorporate built-up-area information, so a fitted model partly learns the structure of the estimation process.

The scenario view makes the consequences of extrapolation accessible. Users can choose a fitted equation, alter its spreading term and add a specified annual population source at a location. The application then displays the resulting trajectory through 2050, alongside the source dataset's projections where years overlap. The distinction matters: the JRC series used here ends in 2030, while the later values come from the selected model and user assumptions.

![The Lagos scenario interface shows modelled currents, an added population source and a trajectory extending to 2050.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/25326cb3d4043734a8277feb193d2edac07673ad/assets/gallery/urban-population-08-lagos-ahead.jpg)

*The scenario controls and trajectory expose the consequences of a chosen equation and added source. The map's selected year is 2020; the curve extends to 2050. This is an illustrative run, not an official population forecast. Screenshot: Noetarium, MIT licence; underlying GHS-POP data: European Commission JRC, CC BY 4.0.*

For research and teaching, this creates a practical way to examine why a model succeeds or fails across places. For planning, it could help frame sensitivity studies: which assumptions alter the distribution most, and which missing variables deserve investigation? Such work could inform discussion of future housing, transport or service demand, provided it is connected to local evidence and more complete demographic and land-use models.

Those connections remain unfinished. The extension does not yet represent births, deaths and migration as separate demographic components, nor provide the planned road, access and land-use inputs or spatial uncertainty analysis. Its reported comparisons are project experiments against historical estimates, not independent validation of future forecasts. The new capability makes those limits examinable: users can compare the model, its errors and its extrapolation in the same workspace.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
