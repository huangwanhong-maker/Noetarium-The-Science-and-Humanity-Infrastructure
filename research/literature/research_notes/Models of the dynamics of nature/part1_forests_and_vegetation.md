# Part 1. Forests and Vegetation Dynamics

*Remark.* Every bibliographic record below carries a verification marker. [V] means the record (authors, year, title, venue, volume and pages, and the DOI where one is given) was checked in this session against Crossref's REST API or the DOI resolver; for software, the repository's own page and stated licence were read on GitHub or on the provider's site. [S] means the record was confirmed only from a secondary source (a review, a manual or a provider page citing it). [M] means the record is given from memory and was not verified; such records carry no DOI. The marker attests the record, not the claim. After each claim a content code states how the claim itself is known: {txt} read in full text this session, {abs} from the abstract or the provider's description, {mem} from memory. Formulas written from memory are flagged "(eq. M)"; they are standard and widely reproduced, but each should be checked against its source before it is coded. Inferences marked "derived here" are this survey's own. The survey reads the infrastructure as of 2026-12-04: the ecology domain (`domains/ecology`, 144 checks, ADR 0101 and ADR 0109), the planned physiology domain (`domains/physiology`, whose `plants` module names Farquhar–von Caemmerer–Berry and stomatal conductance as planned), the meteorology domain's fire weather index (`domains/meteorology/js/fireweather.js`), and the foundations kinesis, tyche, peira, heuresis, eikon, physis and calx where they bear on vegetation.

### 1. Individual-Tree Gap Models Reduce Succession to Birth, Growth and Death of Trees on Small Patches, and Their Core Is a Handful of Equations

#### Takeaway

The gap model is the oldest and most widely reused model of forest dynamics. It follows every tree on a set of independent patches the size of the crown of one large tree, and advances each tree each year by a growth equation, a mortality law and a recruitment rule, each modified by light, temperature, drought and soil. JABOWA (1972) fixed the template; FORET and ForClim adapted it to new regions, SORTIE made it spatially explicit and field-parameterised, and iLand and 4C replaced its growth equation by process-based production. The family's structure is small enough to state exactly and to implement in a few hundred lines; its weakness is not the code but the parameters, above all regeneration and mortality.

#### Cited Findings

- JABOWA follows individual trees of northern hardwood species on 10 m × 10 m plots. Diameter grows by an optimum equation scaled by the light at the tree's crown, by growing degree days and by soil moisture. Leaf area is proportional to D², and light below a tree falls as exp(−k · leaf area above) {mem}. The growth equation is dD/dt = G D (1 − D H/(D_max H_max)) / (274 + 3 b₂ D − 4 b₃ D²), with height H = 137 + b₂ D − b₃ D² (cm), b₂ = 2(H_max − 137)/D_max and b₃ = (H_max − 137)/D_max² (eq. M) [Botkin, Janak and Wallis 1972, Journal of Ecology 60:849–872 [V]](https://doi.org/10.2307/2258570). The companion report on the simulator's assumptions is [Botkin, Janak and Wallis 1972, IBM Journal of Research and Development 16:101–116 [V]](https://doi.org/10.1147/rd.162.0101) {mem}.
- In JABOWA's lineage, intrinsic mortality is a constant annual probability chosen so that about 2% of a cohort reach the species' maximum age, p = 4/A_max, since (1 − 4/A)^A ≈ e⁻⁴ (eq. M). Growth-dependent ("stress") mortality applies a much higher probability to trees whose increment falls below a threshold {mem} [Bugmann 2001, Climatic Change 51:259–305 [V]](https://doi.org/10.1023/a:1012525626267).
- A review of gap models states the family's shared assumptions:
  - patches of 0.01–0.1 ha, horizontally homogeneous, independent of one another;
  - crowns as discs at the top of the stem (or leaf area spread over height);
  - establishment as a stochastic draw from a species pool filtered by environment;
  - the forest as the mean over many patches.

  It identifies the empirical growth equation, the treatment of drought and the establishment submodels as the weakest parts {mem} [Bugmann 2001, Climatic Change 51:259–305 [V]](https://doi.org/10.1023/a:1012525626267).
- FORET carried JABOWA to the Appalachian deciduous forest of Tennessee, on 1/12 ha plots {mem} [Shugart and West 1977, Journal of Environmental Management 5:161–179 [M]].
- ForClim reduced the gap model to the factors that control species composition along climate gradients. It uses a monthly bucket model of soil water to give a drought index, degree days, and the minimum winter temperature, and takes about thirty central European species. It reproduces potential natural vegetation from the subalpine to the colline zone {abs} [Bugmann 1996, Ecology 77:2055–2074 [V]](https://doi.org/10.2307/2265700). A later revision improved its behaviour along drought gradients {abs} [Bugmann and Cramer 1998, Forest Ecology and Management 103:247–263 [V]](https://doi.org/10.1016/s0378-1127(97)00217-x).
- SORTIE is spatially explicit: every tree has coordinates, light is computed for each seedling and sapling from the crowns around it, growth is a saturating function of light, mortality a function of recent growth, and seed rain a dispersal kernel. Every function was fitted to field measurements in a north-eastern forest, with its estimation error carried through to the dynamics {abs} [Pacala et al. 1996, Ecological Monographs 66:1–43 [V]](https://doi.org/10.2307/2963479); the design is in [Pacala, Canham and Silander 1993, Canadian Journal of Forest Research 23:1980–1988 [V]](https://doi.org/10.1139/x93-249).
- iLand couples individual trees, whose competition is computed from "light influence patterns" on a 2 m grid, to production computed at 1 ha resource units by radiation-use efficiency modified by temperature, vapour pressure deficit, soil water, nutrients and CO₂. Allocation, mortality, regeneration on 2 m cells and disturbance modules sit on top {abs} [Seidl et al. 2012, Ecological Modelling 231:87–100 [V]](https://doi.org/10.1016/j.ecolmodel.2012.02.015). An overview of its later development (fire, wind, bark beetles, the generic disturbance module BITE, management) is [Rammer et al. 2024, Ecological Modelling 495:110785 [V]](https://doi.org/10.1016/j.ecolmodel.2024.110785) {abs}.
  - The code is C++ on Qt under GPL-3 (repository `edfm-tum/iland-model`, licence file read) [V]; the project's page states the GPL and a scale of 10,000 ha or more over decades to centuries [iland-model.org [V]](https://iland-model.org/) {abs}.
- 4C (FORESEE) is a cohort-based process model. Photosynthesis follows LPJ's optimised light-use scheme, with soil water, carbon and nitrogen dynamics and management. It was evaluated at four European sites against stand, flux and soil data {abs} [Lasch-Born et al. 2020, Geoscientific Model Development 13:5311–5343 [V]](https://doi.org/10.5194/gmd-13-5311-2020).
- FORMIND transfers the gap concept to species-rich tropical forests by grouping species into plant functional types on 20 m × 20 m patches {abs} [Fischer et al. 2016, Ecological Modelling 326:124–133 [V]](https://doi.org/10.1016/j.ecolmodel.2015.11.018).
- A meta-analysis of 28 models of long-term forest dynamics used for climate change studies coded 52 attributes in five groups: basic assumptions, growth, regeneration, mortality and soil moisture. Over 50 years complexity grew most for growth and only moderately for establishment. Most models are unbalanced in the complexity with which they treat different processes, a legacy of code and preference as much as purpose. Model diversity is lowest at the global scale and highest at the landscape scale. The authors recommend that development focus on establishment and mortality {abs} [Bugmann and Seidl 2022, Journal of Ecology 110:2288–2307 [V]](https://doi.org/10.1111/1365-2745.13989).

#### Inferences

- **The gap model fits the infrastructure's foundations closely** (derived here). A gap model is a piecewise-deterministic Markov process on the state "list of trees on each patch". Growth is deterministic between annual events; death and recruitment are jumps with rates that depend on the state. physis's anchored jump and piecewise-deterministic processes (its decision 0018) and nomos's agent schedules (its decision 0004) already hold the machinery; calx's random streams and heuresis's keyed draws make runs reproducible by identity.
- **The ecology domain's `forest` module is the natural home** of a module `forest/gaps` (derived here). It already holds an inventory of individual trees with taxa, diameters and declared allometry. What it lacks is any growth law conditioned on environment, any mortality law beyond a declared hazard, and any recruitment.
- **Order** (derived here):
  1. JABOWA's three equations as a pure, declared-parameter module, with closed-form checks (below, in "Test Cases").
  2. ForClim's drought index and degree days, with a soil-water bucket (hydrology, or provisionally ecology).
  3. SORTIE-style spatial light, on eikon's grids or physis's geometry.
  4. iLand-style production, after physiology (Section 9).

#### Gaps

- **Shugart and West 1977.** The FORET record could not be found in Crossref; it is given from memory.
- **SORTIE-ND's code and licence** were not verified this session; the C++ successor of SORTIE is known to be distributed from its project site [M].
- **ForClim's code** is not openly distributed as far as could be determined [M].
- **4C's licence** was not verified, although its code is said to be released with the 2020 paper [M].
- **Regeneration and mortality.** In the field, the absence of process-based regeneration and mortality is the family's central weakness (Bugmann and Seidl 2022). Patch independence also excludes spatial seed limitation and contagious disturbance unless the model is made spatial, as in SORTIE and iLand.

### 2. Size-Structured Cohort Models Replace Individuals by a Density in Size and Patch Age, and the Perfect Plasticity Approximation Makes It Tractable

#### Takeaway

Following every tree is too costly at the scale of a continent. The Ecosystem Demography model (ED) showed that the mean behaviour of a stochastic gap model is approximated by two first-order partial differential equations: one for the density of trees in size within a patch, one for the density of patches in age since disturbance. ED2 added sub-daily biophysics; FATES carried ED into the land models of two Earth system models. The perfect plasticity approximation (PPA) gives the same family a closed canopy: trees above a height Z* are in the sun, those below in the shade. The forest's dynamics then reduce to a few parameters per species that can be fitted to inventories. This is the most promising level for the infrastructure: exact enough to have closed forms, coarse enough to run over a city region or a country.

#### Cited Findings

- ED approximates the ensemble mean of an individual-based stochastic gap model by a size- and age-structured system (eq. M):
  - within a patch, the density n(z, a, t) of plants of size z obeys ∂n/∂t = −∂(g n)/∂z − μ n, with growth g and mortality μ depending on light, water and nutrients;
  - the density p(a, t) of patches of age a since disturbance obeys ∂p/∂t = −∂p/∂a − λ(a) p, with p(0, t) = ∫ λ(a) p(a, t) da.

  The approximation reproduced the individual-based model's dynamics across the Americas at a fraction of its cost {abs} [Moorcroft, Hurtt and Pacala 2001, Ecological Monographs 71:557–586 [V]](https://doi.org/10.1890/0012-9615(2001)071[0557:AMFSVD]2.0.CO;2). Lidar-measured canopy heights were used to initialise such a height-structured model {abs} [Hurtt et al. 2004, Ecological Applications 14:873–883 [V]](https://doi.org/10.1890/02-5317).
- ED2 couples ED's demography to a sub-daily, multi-layer canopy of energy, water and carbon. It was evaluated against eddy covariance and inventories at Harvard Forest and nearby sites, with parameters constrained by data {abs} [Medvigy et al. 2009, Journal of Geophysical Research: Biogeosciences 114:G01002 [V]](https://doi.org/10.1029/2008jg000812). The code is Fortran (repository `EDmodel/ED2`); its licence file is Creative Commons Attribution 4.0, an unusual choice for code [V].
- FATES (the Functionally Assembled Terrestrial Ecosystem Simulator) organises cohorts in canopy layers by the PPA and runs inside CLM and E3SM's land model. Its licence is a Lawrence Berkeley National Laboratory BSD-style licence (repository `NGEET/fates`, licence file read) [V].
- A review of vegetation demography in Earth system models identifies the open problems:
  - recruitment;
  - mortality;
  - plant hydraulics;
  - the trait parameterisation of competition;
  - the cost of cohort management (fusion and splitting);
  - the absence of benchmarks for size structure.

  {mem} [Fisher et al. 2018, Global Change Biology 24:35–54 [V]](https://doi.org/10.1111/gcb.13910)
- The PPA assumes crowns can fill any gap perfectly. The canopy then closes at the height Z* at which the crown areas of all taller trees sum to the ground area, Σ_{i : H_i > Z*} A_i(D_i) = A_ground (eq. M). Trees above Z* grow and die at canopy rates and trees below at understorey rates, and the PDE for the size density becomes tractable, with closed-form equilibria and invasion criteria {abs} [Strigul et al. 2008, Ecological Monographs 78:523–545 [V]](https://doi.org/10.1890/08-0082.1).
- With four demographic parameters per species estimated from the US Forest Inventory and Analysis (FIA) data, the PPA predicted successional dynamics of the Lake States' forests over a century, the order and timing of dominance among species, with no free parameter tuned to the dynamics {mem} [Purves et al. 2008, PNAS 105:17018–17022 [V]](https://doi.org/10.1073/pnas.0807754105).
- In tropical forests the PPA with constant understorey growth and mortality predicts that the understorey's size distribution is a power law. Most trees and much of the forest's biomass dynamics then lie in the suppressed understorey, which matched the 50 ha plots {mem} [Farrior et al. 2016, Science 351:155–157 [V]](https://doi.org/10.1126/science.aad0592).
- LM3-PPA brought the PPA into the land model of an Earth system model and showed successional dynamics and size structure emerging from competition for light, with height growth and crown allometry as the key traits {abs} [Weng et al. 2015, Biogeosciences 12:2655–2694 [V]](https://doi.org/10.5194/bg-12-2655-2015).

#### Inferences

- **The PPA's PDE is the infrastructure's first serious target in forest dynamics** (derived here). It is a transport equation in size with a free boundary Z*(t) fixed by an integral constraint. It needs:
  - an upwind finite-volume scheme in size with an influx boundary for recruitment;
  - a root-find for Z* at every step (calx's Brent);
  - killing terms.

  kinesis's `densities` (densities moved by a Markov generator with drift varying by cell, upwinded) and `balance` (balance laws of a density on a graph of cells) already approximate this. Whether they carry a killing rate and a boundary source must be checked before writing anything new.
- **Closed forms anchor the checks** (derived here). For a single species with constant growth g and mortality μ in one layer, the stationary density is N(D) ∝ exp(−μD/g). With relative growth dD/dt = gD it is N(D) ∝ D^{−(1+μ/g)}: a power law of the kind Farrior et al. found. For patch ages under a constant disturbance rate λ, p(a) = λ e^{−λa}. These are exact tests of any solver.
- **Placement** (derived here). The PDE solver belongs in kinesis; crown and height allometry, layer-specific rates and Z* in ecology's `populations` and `forest`.
- **A bridge from the existing matrix model** (derived here). The existing stage model in `forest` (a lower-bidiagonal Usher matrix, Proposition 6.4 of the theory note) is the discretisation of exactly this PDE with no light competition. The PPA is its natural successor and keeps the theory note's propositions as special cases.

#### Gaps

- **Further verification.** ED2.2's description and FATES's benchmarking paper are cited in later sections only after their records were checked.
- **The tropics.** The PPA's good fit in the Lake States did not transfer without modification to all biomes; in mixed tropical forests crown plasticity is imperfect and gaps persist.
- **The integral constraint.** Whether the PPA's constraint is well posed under disturbances that remove the canopy all at once is treated case by case in the literature; no general theorem was found.
- **Size-structure benchmarks.** The field lacks benchmarks for size structure at continental scale (Fisher et al. 2018).

### 3. Dynamic Global Vegetation Models Simulate Plant Functional Types on Grid Cells, and Their Spread in Carbon Turnover, Not Photosynthesis, Dominates the Uncertainty of Their Projections

#### Takeaway

A dynamic global vegetation model (DGVM) represents the vegetation of a grid cell of tens to hundreds of kilometres by a few plant functional types (PFTs). Each carries photosynthesis coupled to stomatal conductance, a water balance, allocation, turnover, establishment and mortality, and sometimes fire and nitrogen. The LPJ family (LPJ, LPJ-GUESS, LPJmL), ORCHIDEE, CLM (now within CTSM, optionally with FATES) and JULES are the land components of most Earth system models and of the Global Carbon Budget. They agree reasonably on gross primary production. They disagree widely on how long carbon stays in vegetation, on how mortality and disturbance remove it, and hence on the size and persistence of the land sink.

#### Cited Findings

- BIOME predicts the dominant plant types from bioclimatic limits: minimum temperature of the coldest month, growing degree days and a moisture index, plus a dominance hierarchy {abs} [Prentice et al. 1992, Journal of Biogeography 19:117–134 [V]](https://doi.org/10.2307/2845499).
- BIOME3 adds net primary production maximised over leaf area under water and light constraints, with optimised photosynthetic capacity: the origin of LPJ's photosynthesis {abs} [Haxeltine and Prentice 1996, Global Biogeochemical Cycles 10:693–709 [V]](https://doi.org/10.1029/96gb02344).
- LPJ combines BIOME3's physiology with average individuals of ten PFTs per cell. It adds annual allocation satisfying allometric constraints, establishment, mortality by light competition, heat stress and low growth efficiency, and fire. It was evaluated against eddy covariance, atmospheric CO₂'s seasonal cycle, satellite greenness and river discharge {abs} [Sitch et al. 2003, Global Change Biology 9:161–185 [V]](https://doi.org/10.1046/j.1365-2486.2003.00569.x).
- LPJ-GUESS keeps LPJ's physiology but replaces the average individual by a gap model's cohorts on replicate patches. Compared with LPJ across Europe it simulates successional dynamics and mixed stands that the area-based scheme cannot {abs} [Smith, Prentice and Sykes 2001, Global Ecology and Biogeography 10:621–637 [V]](https://doi.org/10.1046/j.1466-822x.2001.00256.x). Adding nitrogen cycling and limitation reduced the CO₂ fertilisation response {abs} [Smith et al. 2014, Biogeosciences 11:2027–2054 [V]](https://doi.org/10.5194/bg-11-2027-2014).
  - The research version is distributed from Zenodo under the Mozilla Public Licence 2.0 [LPJ-GUESS download page [V]](https://web.nateko.lu.se/lpj-guess/download.html) {abs}.
- LPJmL adds managed land (crop functional types, irrigation, grazing) and river routing {abs} [Bondeau et al. 2007, Global Change Biology 13:679–706 [V]](https://doi.org/10.1111/j.1365-2486.2006.01305.x). Version 4's description is [Schaphoff et al. 2018, Geoscientific Model Development 11:1343–1375 [V]](https://doi.org/10.5194/gmd-11-1343-2018) {abs}.
  - The code is C under AGPL-3.0, its graphics under CC0 (repository `PIK-LPJmL/LPJmL`, licence file read) [V].
- ORCHIDEE couples a land-surface energy and water scheme (SECHIBA), a carbon scheme (STOMATE) and LPJ's vegetation dynamics, built for coupling to an atmospheric model {abs} [Krinner et al. 2005, Global Biogeochemical Cycles 19:GB1015 [V]](https://doi.org/10.1029/2003gb002199). Its code is distributed by IPSL under the CeCILL licence [M].
- CLM5 introduced or changed, among much else:
  - Medlyn stomatal conductance;
  - photosynthetic capacity optimised by leaf nitrogen (LUNA);
  - plant hydraulics;
  - prognostic crops;
  - a revised nitrogen cycle.

  Its benchmarking with ILAMB showed improvements over CLM4.5, and a sensitivity of the twentieth-century land sink to the choice of meteorological forcing comparable to that of structural changes {abs} [Lawrence et al. 2019, Journal of Advances in Modeling Earth Systems 11:4245–4287 [V]](https://doi.org/10.1029/2018MS001583). The code (CTSM) carries a UCAR BSD-style licence (repository `ESCOMP/CTSM`, licence file read) [V].
- CLM4.5(ED), the precursor of FATES, aims to predict biome boundaries from plant traits through competition rather than from bioclimatic envelopes. At a test boundary in eastern North America, the boundary was reproduced only under particular combinations of leaf traits (sampled from the GLOPNET database) and structural assumptions about the carbon economy of deciduous and evergreen leaves. The authors call for parametric and structural ensembles {abs} [Fisher et al. 2015, Geoscientific Model Development 8:3593–3619 [V]](https://doi.org/10.5194/gmd-8-3593-2015).
- At Barro Colorado Island, FATES's sensitivity to parameters was dominated by a few traits of photosynthesis, allocation and mortality. Its size structure and PFT coexistence were fragile under plausible parameters {mem} [Koven et al. 2020, Biogeosciences 17:3017–3044 [V]](https://doi.org/10.5194/bg-17-3017-2020).
- ED2.2 documents the full ED2 model:
  - multi-layer radiation;
  - cohort-level energy and water;
  - patch dynamics with disturbance;
  - land-use change.

  {abs} [Longo et al. 2019, Geoscientific Model Development 12:4309–4346 [V]](https://doi.org/10.5194/gmd-12-4309-2019)
- JULES describes energy and water fluxes in Part 1 and carbon fluxes and vegetation dynamics in Part 2. Part 2's dynamics come from TRIFFID, whose PFT fractional covers ν_i follow Lotka–Volterra competition with a height-based dominance hierarchy: dν_i/dt = (λ_i Π_i/C_i) ν* (1 − Σ_j c_ij ν_j) − γ_i ν_i (eq. M) {mem} [Best et al. 2011, Geoscientific Model Development 4:677–699 [V]](https://doi.org/10.5194/gmd-4-677-2011); [Clark et al. 2011, Geoscientific Model Development 4:701–722 [V]](https://doi.org/10.5194/gmd-4-701-2011). JULES is obtained from the Met Office under a licence agreement, not as open-source software [M].
- Across seven DGVMs driven by the same climate, differences in carbon residence time in vegetation, not in productivity, dominated the spread in projected vegetation carbon by 2100 {mem} [Friend et al. 2014, PNAS 111:3280–3285 [V]](https://doi.org/10.1073/pnas.1222477110). A later analysis of forest carbon turnover across models traced it to mortality and disturbance formulations that are rarely constrained by observations {mem} [Pugh et al. 2020, Biogeosciences 17:3961–3989 [V]](https://doi.org/10.5194/bg-17-3961-2020).
- In CMIP6 the land carbon–concentration feedback β and carbon–climate feedback γ still span a wide range across models, about as wide as in CMIP5, with nitrogen-limited models showing a weaker β {mem} [Arora et al. 2020, Biogeosciences 17:4173–4222 [V]](https://doi.org/10.5194/bg-17-4173-2020).
- The annual Global Carbon Budget estimates the land sink from an ensemble of DGVMs (the TRENDY ensemble) and compares it with the residual of the budget {mem} [Friedlingstein et al. 2025, Earth System Science Data 17:965–1039 [V]](https://doi.org/10.5194/essd-17-965-2025).

#### Inferences

- **A whole DGVM is not what the infrastructure should write first** (derived here). A DGVM composes about ten submodels (radiation, photosynthesis, stomata, soil water, phenology, allocation, turnover, establishment, mortality, fire, nitrogen), each with a small core and a place under the infrastructure's rules: physiology's `plants`, a hydrology domain, a fire module, ecology's demography. The parts should be written with closed-form checks and composed later (kybernesis or kinesis's systems of systems), not ported from 10⁵ lines of Fortran or C.

- **TRIFFID is the smallest DGVM dynamics to write** (derived here). Its Lotka–Volterra competition among PFT covers has closed-form equilibria and is the ecology domain's planned `communities` module applied to plants. It can be written there, with its equilibria checked, before any physiology exists.

#### Gaps

- **Three licences are from memory** and should be checked before any reuse: ORCHIDEE's CeCILL, JULES's terms, and the BIOME models' availability.
- **Bioclimatic envelopes.** Most DGVMs still use bioclimatic envelopes for establishment and survival; removing them degrades distributions (Fisher et al. 2015), so the field cannot yet predict where a type lives from physiology and competition alone.
- **Mortality, turnover, nitrogen and phosphorus.** These are weakly constrained (Friend et al. 2014; Pugh et al. 2020). Phosphorus is absent from most models, though it limits tropical forests.
- **Sub-grid heterogeneity.** The resolution of a DGVM (0.5° or coarser) is far from a city region's; downscaling or a landscape model (Section 5) is needed for urban questions.

### 4. Stand Growth Is Modelled Either by Empirical Growth-and-Yield Curves or by Light-Use Process Models, and Both Are the Cheapest Tests of a Growth Law

#### Takeaway

Before ecology modelled forests, forestry did. Growth-and-yield models describe how an even-aged stand's height, basal area, volume and stem number change with age, site and density. They use sigmoid curves of the Chapman–Richards family, Reineke's stand density index and the self-thinning line, fitted to permanent plots, and are run operationally in systems such as the US Forest Vegetation Simulator. Process models of the stand, 3-PG and the BGC family, compute production from absorbed radiation or from leaf biochemistry, partition it to organs and keep a water balance. Both families are small, well documented and validated on decades of plot data, which makes them the right first targets for a growth module with checks.

#### Cited Findings

- Richards's generalisation of von Bertalanffy's growth function is dY/dt = η Y^m − γ Y. Its solution, written for forestry, is Y(t) = A (1 − e^{−kt})^{1/(1−m)} (the Chapman–Richards function; eq. M) {mem} [Richards 1959, Journal of Experimental Botany 10:290–301 [V]](https://doi.org/10.1093/jxb/10.2.290). Pienaar and Turnbull carried it to basal area growth and yield in even-aged stands {abs} [Pienaar and Turnbull 1973, Forest Science 19:2–22 [V]](https://doi.org/10.1093/forestscience/19.1.2).
- A comparison of growth equations shows the common sigmoid forms (Chapman–Richards, Gompertz, Korf, Weibull, logistic) to be variants of two forms of the "expansion" and "decline" factors. They differ mainly in how they extrapolate beyond the data {abs} [Zeide 1993, Forest Science 39:594–616 [V]](https://doi.org/10.1093/forestscience/39.3.594).
- Two laws of density are part of every growth-and-yield system:
  - **Reineke's stand density index** (eq. M): SDI = N (D_q / 25.4 cm)^{1.605}, from the maximum-density line ln N = a − 1.605 ln D_q [Reineke 1933, Journal of Agricultural Research 46:627–638 [M]];
  - **the self-thinning rule** (eq. M): w̄ = K N^{−3/2}, between mean plant mass and density [Yoda et al. 1963, Journal of Biology, Osaka City University 14:107–129 [M]].
- The US Forest Vegetation Simulator is a family of regional distance-independent individual-tree growth-and-yield models. It runs on inventory data, with extensions for fire and fuels, insects and economics {abs} [Crookston and Dixon 2005, Computers and Electronics in Agriculture 49:60–80 [V]](https://doi.org/10.1016/j.compag.2005.02.003). The repository `USDAForestService/ForestVegetationSimulator` states that it is a work of the US federal government in the public domain, free and open source (licence file read) [V].
- 3-PG ("Physiological Principles Predicting Growth"; eq. M for the following):
  - gross production is GPP = α_C φ_pa, with absorbed photosynthetically active radiation φ_pa = φ_p (1 − e^{−k L});
  - α_C is reduced by modifiers for temperature, frost, vapour pressure deficit, soil water, fertility and age;
  - NPP is a constant fraction of GPP (about 0.47);
  - the fraction allocated to roots rises under poor growing conditions, and that to stems and foliage follows a stem-diameter-dependent ratio;
  - stem number falls by the −3/2 self-thinning rule.

  It was designed to need only data available to forest managers {abs} [Landsberg and Waring 1997, Forest Ecology and Management 95:209–228 [V]](https://doi.org/10.1016/s0378-1127(97)00026-1). Its parameterisation for plantation *Eucalyptus globulus* in Australia is a standard reference set {abs} [Sands and Landsberg 2002, Forest Ecology and Management 163:273–292 [V]](https://doi.org/10.1016/s0378-1127(01)00586-2).
  - An R implementation with a C/Fortran core is distributed under GPL-3 (repository `trotsiuk/r3PG`, licence file read) [V].
- FOREST-BGC computes canopy gas exchange, the hydrological balance and primary production for regional applications from leaf area index and climate {abs} [Running and Coughlan 1988, Ecological Modelling 42:125–154 [V]](https://doi.org/10.1016/0304-3800(88)90112-3). It added dynamic carbon allocation and nitrogen in a second part [Running and Gower 1991, Tree Physiology 9:147–160 [V]](https://doi.org/10.1093/treephys/9.1-2.147) {mem}.
- Biome-BGC generalised it to biomes. It runs a daily time step, with sun and shade leaves under Farquhar photosynthesis, Penman–Monteith transpiration, and carbon and nitrogen pools with a CENTURY-like decomposition cascade, spun up to steady state. Evaluated against flux towers in evergreen needleleaf forests, it showed that disturbance history controls the net carbon balance as much as climate does {abs} [Thornton et al. 2002, Agricultural and Forest Meteorology 113:185–222 [V]](https://doi.org/10.1016/s0168-1923(02)00108-9).
- The pantropical allometry estimates above-ground biomass in kg as AGB = 0.0673 (ρ D² H)^{0.976}, with wood density ρ in g cm⁻³, D in cm and H in m (eq. M). Where height is not measured, it uses a bioclimatic stress variable in place of H {abs} [Chave et al. 2014, Global Change Biology 20:3177–3190 [V]](https://doi.org/10.1111/gcb.12629).
- CBM-CFS3 is Canada's national forest carbon model. It is driven by merchantable volume yield curves converted to biomass, with IPCC-consistent dead organic matter pools and disturbance matrices; it is a representative of yield-curve-driven inventory carbon accounting {abs} [Kurz et al. 2009, Ecological Modelling 220:480–504 [V]](https://doi.org/10.1016/j.ecolmodel.2008.10.018).

#### Inferences

- **The first growth laws to write** (derived here). Chapman–Richards, Gompertz, Korf and Weibull belong as declared growth schemes in ecology's `forest`, beside the declared allometry. Their ODE forms have closed-form solutions and so serve as checks for any integrator.
  - The general fitting of sigmoid curves to repeated measures with random plot effects is tyche's: nonlinear least squares, mixed models (`mixed`, its decision 0025) and Bayesian fitting (`bayes`).
  - The domain should hold only the named curves and their parameters by species and region.
- **The existing `forest` module's simplification** (derived here). Its "constant increment Δ_i" (theory note, §6.1) is the linear limit of Chapman–Richards. Replacing it by a declared curve keeps Proposition 6.1's exact moments, since the c_i(t) remain deterministic functions of time.
- **3-PG as the first process model of production** (derived here). It is about 30 equations with monthly forcing and is widely used for eucalypts, the dominant trees of Melbourne's inventory. It is the natural first process model for the ecology domain or for a forestry module, and it needs:
  - monthly radiation, temperature, VPD and rain from meteorology;
  - a soil water bucket (hydrology);
  - site fertility, a declared index.

  Its modifiers are products of ramps and exponentials and need no foundation beyond calx.

#### Gaps

- **Reineke and Yoda** are given from memory; both are classics without DOIs.
- **Unverified licences.** Biome-BGC's licence and current distribution (NTSG, and the MuSo fork) were not verified [M].
- **Empirical growth-and-yield models are valid only within their calibration range.** Changing climate and CO₂ move stands outside that range, which is why process models were developed (Landsberg and Waring 1997). How much process is needed to extrapolate reliably is an open question (Section 1's Bugmann and Seidl 2022).
- **Process models for uneven-aged and mixed stands** are much weaker than for monocultures.

### 5. Landscape Models Couple Species–Age Cohorts on Raster Cells to Spatial Disturbance and Seed Dispersal, and Are the Scale at Which Planning Questions Are Asked

#### Takeaway

Forest landscape models represent a landscape of 10³ to 10⁷ ha as a raster of cells, each holding cohorts of species by age (and in later versions by biomass). The cells are linked by seed dispersal and by spatial disturbances (fire, wind, insects, harvest) that spread from cell to cell. LANDIS and its successor LANDIS-II are the best-known framework, with a plug-in architecture of succession and disturbance extensions. iLand reaches the same scale with individual trees. This is the scale of regional planning, protected areas and the hinterland of a city, and the scale at which disturbances interact.

#### Cited Findings

- LANDIS represents species presence by age cohort on cells, with succession driven by species' life-history attributes:
  - longevity;
  - age of maturity;
  - shade tolerance;
  - fire tolerance;
  - seed dispersal distances;
  - vegetative reproduction.

  Disturbances spread spatially. The review places LANDIS among forest landscape models and traces its design choices {abs} [Mladenoff 2004, Ecological Modelling 180:7–19 [V]](https://doi.org/10.1016/j.ecolmodel.2004.03.016).
- A growth and biomass module added cohort biomass to LANDIS: growth by a logistic-like function of age and competition, and mortality by age and competition, validated against yield tables {abs} [Scheller and Mladenoff 2004, Ecological Modelling 180:211–229 [V]](https://doi.org/10.1016/j.ecolmodel.2004.01.022).
- LANDIS-II re-engineered LANDIS around a core and independently developed extensions with flexible temporal and spatial resolution. The extensions cover succession (from age-only to biomass to process-based, such as NECN and PnET-Succession) and disturbance (fire, wind, biological disturbance agents, harvest) {abs} [Scheller et al. 2007, Ecological Modelling 201:409–419 [V]](https://doi.org/10.1016/j.ecolmodel.2006.10.009).
  - The core is C# under Apache 2.0 (repository `LANDIS-II-Foundation/Core-Model-v8`, licence file read) [V]. The project's page states that all components are free and open source [LANDIS-II [V]](https://www.landis-ii.org/) {abs}.
- Forest landscape models are classified by how they represent sites (cells versus individuals), succession (rules versus processes), and disturbance and spatial interaction {abs} [He 2008, Forest Ecology and Management 254:484–498 [V]](https://doi.org/10.1016/j.foreco.2007.08.022). A survey of how landscape models represent climate–disturbance–vegetation interactions found most to be loosely coupled, with climate entering through parameters rather than processes {abs} [Keane et al. 2015, Ecological Modelling 309–310:33–47 [V]](https://doi.org/10.1016/j.ecolmodel.2015.04.009).
- In iLand at landscape scale, climate change amplified the interaction between wind and bark beetles: windthrow supplies breeding material, and warming adds beetle generations, so the two together exceeded the sum of their separate effects {abs} [Seidl and Rammer 2017, Landscape Ecology 32:1485–1498 [V]](https://doi.org/10.1007/s10980-016-0396-4).
- A review of disturbance modelling in forest ecosystems groups models by agent:
  - fire;
  - wind;
  - insects;
  - pathogens;
  - avalanches and drought.

  It finds interactions among agents and feedbacks with vegetation to be the least developed part {abs} [Seidl et al. 2011, Ecological Modelling 222:903–924 [V]](https://doi.org/10.1016/j.ecolmodel.2010.09.040).

#### Inferences

- **A landscape model is a raster of cohort states with three operators** (derived here): local succession (Sections 1, 2, 4), dispersal (a kernel convolution) and disturbance (a contagion process: a cellular automaton, percolation or a front, Section 6). Pieces exist in kinesis's `balance` and `scales`, eikon's grids and distance transforms, morphe's shortest paths, physis's kinematic waves and reaction–diffusion, and ecology's `connectivity` (resistance surfaces, circuits). A module `ecology/landscape` would compose them with species–age cohorts.

- **Seed dispersal kernels are general** (derived here). Their convolution on a grid (FFT, calx; spread, kinesis) belongs in a foundation, the species' parameters in ecology.

#### Gaps

- **Climate enters only through parameters.** Landscape models are mostly parameterised by expert-set life-history attributes and calibrated on yield tables; climate enters through establishment probabilities or maximum biomass, not through processes (Keane et al. 2015).
- **Weak validation.** Validation of landscape models over centuries is necessarily weak (pollen records, chronosequences).
- **Interacting disturbances** are an active research front, with few validated quantitative models (Seidl et al. 2011; Seidl and Rammer 2017).

### 6. Rothermel's Semi-Empirical Spread Equation Is Still the Core of Operational Fire Models, Landscape Spread Is a Front-Propagation Problem, and Global Fire Models Add Ignition, Mortality and Emissions

#### Takeaway

Fire enters vegetation models at three scales:

- **The flame front in a fuel bed.** Rothermel's (1972) model gives a rate of spread from a heat balance closed by laboratory fits. It underlies BehavePlus, FARSITE, FlamMap and the US fuel models, and the global fire module SPITFIRE.
- **The fire's perimeter on a landscape.** It is a front moving with a direction-dependent speed: Huygens's principle with elliptical wavelets (FARSITE), or the minimum travel time on a grid (FlamMap). Mathematically this is an anisotropic eikonal problem.
- **Fire in a DGVM.** It is a regime: ignitions from lightning and people, a daily fire danger, an area burned, the mortality of trees by bark thickness and crown scorch, and emissions.

Coupled combustion–atmosphere models (FIRETEC, WFDS, WRF-SFIRE) are research tools. The infrastructure holds the Fire Weather Index, fast marching and shortest paths; it lacks fuels and the spread equation.

#### Cited Findings

- Rothermel's model predicts the steady rate of spread of a surface fire in a homogeneous fuel bed (eq. M; US customary units in the original: R in ft min⁻¹, σ in ft⁻¹, Q_ig in Btu lb⁻¹):

  R = I_R ξ (1 + φ_w + φ_s) / (ρ_b ε Q_ig),

  where:
  - **Reaction intensity** I_R = Γ′ w_n h η_M η_s, with optimum reaction velocity Γ′, net fuel loading w_n, heat content h, and moisture and mineral damping coefficients. The moisture damping is η_M = 1 − 2.59 r_M + 5.11 r_M² − 3.52 r_M³ with r_M = M_f/M_x, and η_s = 0.174 S_e^{−0.19}.
  - **Propagating flux ratio** ξ = (192 + 0.2595 σ)⁻¹ exp[(0.792 + 0.681 σ^{1/2})(β + 0.1)], for surface-area-to-volume ratio σ and packing ratio β.
  - **Wind factor** φ_w = C U^B (β/β_op)^{−E}, with C = 7.47 exp(−0.133 σ^{0.55}), B = 0.02526 σ^{0.54}, E = 0.715 exp(−3.59 × 10⁻⁴ σ), and optimum packing ratio β_op = 3.348 σ^{−0.8189}.
  - **Slope factor** φ_s = 5.275 β^{−0.3} tan² φ.
  - **Effective heating number** ε = exp(−138/σ), and **heat of pre-ignition** Q_ig = 250 + 1116 M_f.

  {mem} [Rothermel 1972, USDA Forest Service Research Paper INT-115 [V]](https://doi.org/10.2737/int-rp-115). A comprehensive restatement with every equation, its units, its later corrections (Albini's) and the dynamic fuel model is [Andrews 2018, USDA Forest Service General Technical Report RMRS-GTR-371 [V]](https://doi.org/10.2737/rmrs-gtr-371) {mem}.
- The forty standard fuel models of Scott and Burgan, beside the original thirteen, give the fuel bed parameters by fuel type for use with Rothermel's model:
  - loadings by size class;
  - σ;
  - depth;
  - moisture of extinction;
  - heat content.

  {abs} [Scott and Burgan 2005, USDA Forest Service General Technical Report RMRS-GTR-153 [V]](https://doi.org/10.2737/rmrs-gtr-153)
- Byram's fireline intensity I = H w R (kW m⁻¹, for heat yield H, fuel consumed w and spread rate R) and his flame length L = 0.0775 I^{0.46} (m) link spread to effects (eq. M) [Byram 1959, in *Forest Fire: Control and Use*, McGraw-Hill [M]].
- A surface fire passes into the crowns when its intensity exceeds I₀ = (0.010 z (460 + 25.9 M))^{3/2} (kW m⁻¹), for crown base height z (m) and foliar moisture M (%). Crown fire becomes active when the spread rate exceeds about 3.0/CBD (m min⁻¹), for crown bulk density CBD (kg m⁻³) (eq. M) {mem} [Van Wagner 1977, Canadian Journal of Forest Research 7:23–34 [V]](https://doi.org/10.1139/x77-004).
- Richards wrote Huygens's principle for a fire front with elliptical wavelets as a pair of differential equations for the perimeter's points, the basis of FARSITE's perimeter propagation {abs} [Richards 1990, International Journal for Numerical Methods in Engineering 30:1163–1179 [V]](https://doi.org/10.1002/nme.1620300606).
- FARSITE simulates fire growth by that method. It combines Rothermel's surface spread, Van Wagner's crown fire, spotting and fuel moisture conditioning on rasters of fuel, terrain and weather {abs} [Finney 1998, USDA Forest Service Research Paper RMRS-RP-4 [V]](https://doi.org/10.2737/rmrs-rp-4).
- The minimum travel time method computes the fire's arrival time over a landscape as shortest paths through a lattice of nodes with direction-dependent spread rates. It equals the Huygens front under constant conditions, far faster, and is the basis of FlamMap's burn probabilities {mem} [Finney 2002, Canadian Journal of Forest Research 32:1420–1424 [V]](https://doi.org/10.1139/x02-068).
- A three-part review of surface fire spread models from 1990 to 2007 sorts them:
  - physical and quasi-physical models {abs} [Sullivan 2009, International Journal of Wildland Fire 18:349–368 [V]](https://doi.org/10.1071/wf06143);
  - empirical and quasi-empirical models, Rothermel's among them {abs} [Sullivan 2009, International Journal of Wildland Fire 18:369–386 [V]](https://doi.org/10.1071/wf06142).
- FIRETEC couples combustion to a three-dimensional atmosphere, at a cost that confines it to research {abs} [Linn et al. 2002, International Journal of Wildland Fire 11:233–246 [V]](https://doi.org/10.1071/wf02007).
- WRF-SFIRE couples a level-set fire front, advancing at Rothermel's spread rate, to the Weather Research and Forecasting model, so that the fire's heat drives the wind that drives the fire {abs} [Mandel, Beezley and Kochanski 2011, Geoscientific Model Development 4:591–610 [V]](https://doi.org/10.5194/gmd-4-591-2011).
- SPITFIRE is the most widely used process-based fire module in DGVMs. It computes:
  - ignitions from lightning and from people as a function of population density;
  - daily fire danger from the Nesterov index;
  - Rothermel spread on fuel classes taken from litter pools;
  - fire duration and an elliptical burned area;
  - intensity, then crown scorch and cambial kill by bark thickness, giving tree mortality;
  - fuel combustion and trace gas emissions.

  {abs} [Thonicke et al. 2010, Biogeosciences 7:1991–2011 [V]](https://doi.org/10.5194/bg-7-1991-2010)
- Variants revised SPITFIRE for pre-industrial burning {abs} [Pfeiffer, Spessa and Kaplan 2013, Geoscientific Model Development 6:643–685 [V]](https://doi.org/10.5194/gmd-6-643-2013), or estimated burned area without Rothermel (CLM) {abs} [Li, Zeng and Levis 2012, Biogeosciences 9:2761–2780 [V]](https://doi.org/10.5194/bg-9-2761-2012).
- The Fire Model Intercomparison Project set protocols for comparing global fire models {abs} [Rabin et al. 2017, Geoscientific Model Development 10:1175–1197 [V]](https://doi.org/10.5194/gmd-10-1175-2017). A review of global fire modelling found that models reproduce the broad spatial pattern of burned area but disagree on its drivers, its seasonal cycle and its trends, especially the human influence {abs} [Hantson et al. 2016, Biogeosciences 13:3359–3375 [V]](https://doi.org/10.5194/bg-13-3359-2016).

#### Inferences

- **The Rothermel equations are a pure function** (derived here) of fuel bed, moisture, wind and slope, checkable against Andrews (2018)'s worked values and `behave`. Since meteorology holds the Fire Weather Index and ecology stands above meteorology, a fire module in ecology declaring meteorology is the smallest step; a wildland-fire domain is the alternative.

- **Landscape spread is eikonal** (derived here). The minimum travel time method is Dijkstra's algorithm on a lattice with anisotropic edge costs, and the Huygens front under constant conditions is the viscosity solution of an anisotropic eikonal equation.
  - morphe's Dijkstra (decision 0011) and eikon's second-order fast marching (decisions 0001–0003) are therefore the foundations of fire spread.
  - Anisotropic fast marching (an elliptical speed profile) may need an extension in eikon, since the classical method assumes an isotropic speed. Ordered upwind methods or a lattice with many neighbours, as Finney uses, are the alternatives.
  - The infrastructure writes no fire-specific front tracker.
- **Units** (derived here). Rothermel's equations are in US customary units; every constant converted to SI should be checked against Andrews (2018)'s SI tables.

#### Gaps

- **Byram (1959)** is a book chapter without DOI, given from memory. **The elliptical length-to-breadth relations** (Anderson 1983; Alexander 1985) were not verified this session and are not stated here.
- **Rothermel's model assumes** steady spread in a homogeneous, continuous surface fuel bed near the ground. It is not valid for crown fires, smouldering, discontinuous or heterogeneous fuels, or live fuels dominated by moisture effects, and it is fitted to laboratory fires in fine dead fuels. Its biases in shrublands and with live fuels are documented (Sullivan 2009).
- **Global fire models** disagree on drivers and trends (Hantson et al. 2016); the human control of ignition and suppression is the largest gap.
- **Licences of US fire software.** The licence of the `behave` C++ library (repository `firelab/behave`) was not found on its page; as a work of the US federal government it is probably in the public domain, but this was not verified [M]. ELMFIRE's licence (repository `lautenberger/elmfire`) carries a "Commons Clause" condition that restricts selling the software, so it is not open source in the OSI sense [V].

### 7. Wind and Bark Beetles Are Modelled Mechanistically at the Tree and Phenologically at the Insect, and Their Interaction Is Amplified by Warming

#### Takeaway

Wind damage is modelled as mechanics: the turning moment of the wind on a tree's crown against the resistance of its stem to breaking and of its roots to overturning, calibrated by tree-pulling experiments (HWIND, ForestGALES). Bark beetle outbreaks are modelled through the insect's thermal development (how many generations a summer allows) combined with host susceptibility (drought stress, windthrown breeding material). In Europe both disturbances have increased and are projected to increase further. Their interaction (windthrow feeding beetles) is now a major driver of carbon loss in central European spruce forests.

#### Cited Findings

- Two mechanistic models predict the critical wind speeds for breaking and overturning conifers from tree dimensions, stand density and position relative to gaps:
  - HWIND (Finland) computes the maximum turning moment from the wind profile and crown drag, including the deflection of the stem;
  - ForestGALES (Great Britain) computes it at the stand's mean tree with a gust factor.

  Their critical speeds agreed within about 10% in comparable stands {mem} [Gardiner et al. 2000, Ecological Modelling 129:1–23 [V]](https://doi.org/10.1016/s0304-3800(00)00220-9). The Finnish model also covers snow loading {abs} [Peltola et al. 1999, Canadian Journal of Forest Research 29:647–661 [V]](https://doi.org/10.1139/x99-029).
- Three versions of ForestGALES differ in whether they compute the turning moment for the mean tree or for individual trees and in how they treat stand edges. All were validated against observed damage in Europe, with the tree-level version best where stands are heterogeneous {abs} [Hale et al. 2015, Environmental Modelling & Software 68:27–41 [V]](https://doi.org/10.1016/j.envsoft.2015.01.016).
- In the stem-breakage limit the critical turning moment equals the modulus of rupture times the section modulus of the stem, M_crit = MOR × π d³/32. For overturning it equals a species- and soil-specific regression coefficient times stem weight, from tree-pulling (eq. M) {mem}.
- Across the world's forests, climate change is expected to increase disturbances by fire, drought, wind and insects, with warmer and drier conditions favouring fire, drought and insects, warmer and wetter conditions favouring wind and pathogens, interactions among agents amplifying disturbance, and indirect effects through vegetation change dampening it in the long term {abs} [Seidl et al. 2017, Nature Climate Change 7:395–402 [V]](https://doi.org/10.1038/nclimate3303). In Europe, disturbances by wind, bark beetles and fire increased over the twentieth century and are projected to reduce the forests' carbon storage {mem} [Seidl et al. 2014, Nature Climate Change 4:806–810 [V]](https://doi.org/10.1038/nclimate2318).
- PHENIPS computes the development of the European spruce bark beetle *Ips typographus* from bark temperature, derived from air temperature and radiation by aspect. It sums effective temperatures above a developmental threshold, accumulates the degree-days per generation, and starts swarming at a threshold maximum air temperature. This gives the number of generations and sister broods per year, used for hazard rating {abs} [Baier, Pennerstorfer and Schopf 2007, Forest Ecology and Management 249:171–186 [V]](https://doi.org/10.1016/j.foreco.2007.05.020).
- A tree-mortality model for bark beetle infestation in Norway spruce combines beetle phenology with a predisposition index of the stand (share of spruce, age, drought stress, previous damage) {abs} [Seidl et al. 2007, Ecological Modelling 206:383–399 [V]](https://doi.org/10.1016/j.ecolmodel.2007.04.002).
- Bark beetle eruptions in western North America are driven across scales: host abundance and condition, temperature thresholds for development and overwinter survival, and positive feedbacks once populations pass an epidemic threshold, which make outbreaks prone to anthropogenic amplification {abs} [Raffa et al. 2008, BioScience 58:501–517 [V]](https://doi.org/10.1641/b580607). Warming acts directly (development rate, voltinism, cold mortality) and indirectly (host stress) {abs} [Bentz et al. 2010, BioScience 60:602–613 [V]](https://doi.org/10.1525/bio.2010.60.8.6).

#### Inferences

- **Wind mechanics belongs to physis, the trees to ecology** (derived here). A tree's resistance to wind is cantilever beam mechanics (physis's `mechanics` and continuum) with drag from a wind profile (meteorology's boundary layer). Only the regression coefficients of anchorage, MOR and crown drag by species and soil are ecology's. A wind module therefore needs:
  - a logarithmic wind profile in canopies, from meteorology;
  - a gust factor;
  - the beam formula;
  - declared species tables.

  It is small and exactly testable.
- **Beetle phenology is a degree-day sum** (derived here), a pure function of temperature, belonging in ecology. Outbreaks are a bistable population model (ecology's planned `communities`), with kinesis's `transitions` for early warning of the switch.

#### Gaps

- **Validation is rare.** Wind damage models need tree-pulling data by species and soil, which exist for a few European and North American conifers and almost no broadleaves or urban species. Validation against storms is rare and confounded by gusts, soil moisture and stand edges (Hale et al. 2015).
- **No general outbreak model.** Bark beetle models combine well-understood phenology with poorly constrained population dynamics; no general model predicts the onset of an outbreak (Raffa et al. 2008).
- **Pathogens, defoliators and invasive pests** (for example, emerald ash borer, ash dieback) are far less modelled than bark beetles, though they matter most for urban trees.

### 8. Drought Mortality Is Best Explained by Hydraulic Failure, and Plant Hydraulics Is Entering Land Models, but Mortality Is Still Poorly Predicted

#### Takeaway

Drought and heat now kill trees on every forested continent. Of the two hypothesised mechanisms, hydraulic failure (embolism of xylem under tension) is universal, while carbon starvation (depletion of reserves when stomata stay closed) is secondary and inconsistent. Models have moved from empirical drought-stress factors (a soil moisture multiplier on photosynthesis, the β function) to explicit hydraulics: water potential from soil to leaf, vulnerability curves, and stomatal closure as an optimisation of carbon gain against hydraulic risk. These schemes are in CLM5 and FATES-Hydro. They still lack a quantitative link from loss of conductivity to death.

#### Cited Findings

- A global overview documented drought- and heat-induced tree mortality on all forested continents and warned of an emerging climate risk {abs} [Allen et al. 2010, Forest Ecology and Management 259:660–684 [V]](https://doi.org/10.1016/j.foreco.2009.09.001). Field observations of die-off show a "hotter-drought" fingerprint: the events occurred under conditions both drier and hotter than the climatology {abs} [Hammond et al. 2022, Nature Communications 13:1761 [V]](https://doi.org/10.1038/s41467-022-29289-2).
- McDowell et al. framed two mechanisms of death under drought: hydraulic failure and carbon starvation, with biotic attack interacting with both. Isohydric and anisohydric regulation predispose species to one or the other {abs} [McDowell et al. 2008, New Phytologist 178:719–739 [V]](https://doi.org/10.1111/j.1469-8137.2008.02436.x).
- A synthesis of drought experiments across many species found loss of xylem hydraulic conductivity (above about 60%) associated with mortality in all, and carbon depletion in only some, so hydraulic failure was universal {mem} [Adams et al. 2017, Nature Ecology & Evolution 1:1285–1291 [V]](https://doi.org/10.1038/s41559-017-0248-x).
- Across 226 forest species, 70% operate with narrow hydraulic safety margins (the difference between minimum field water potential and the potential at 50% loss of conductivity, P50) of less than 1 MPa, regardless of the rainfall of their biome {mem} [Choat et al. 2012, Nature 491:752–755 [V]](https://doi.org/10.1038/nature11688).
- The vulnerability curve is commonly fitted as PLC(ψ) = 100 / (1 + exp(a(ψ − P50))) (percentage loss of conductivity, eq. M) {mem} [Pammenter and Vander Willigen 1998, Tree Physiology 18:589–593 [V]](https://doi.org/10.1093/treephys/18.8-9.589).
- Resistance to drought depends on timely stomatal closure relative to embolism: the margin between the water potential at stomatal closure and that at embolism is a better predictor than P50 alone {abs} [Martin-StPaul et al. 2017, Ecology Letters 20:1437–1447 [V]](https://doi.org/10.1111/ele.12851).
- The gain–risk optimisation predicts stomatal conductance by choosing, at each instant, the leaf water potential that maximises photosynthetic gain minus a hydraulic cost proportional to the loss of conductance along the soil–plant continuum. It has no fitted stomatal parameter beyond the hydraulic traits {abs} [Sperry et al. 2017, Plant, Cell & Environment 40:816–830 [V]](https://doi.org/10.1111/pce.12852).
- CLM5's plant hydraulic stress scheme solves water potential in soil, root, stem and leaf, with conductances reduced by vulnerability curves, and scales stomatal conductance by the leaf's water potential. It replaced the empirical soil-moisture stress factor {abs} [Kennedy et al. 2019, Journal of Advances in Modeling Earth Systems 11:485–513 [V]](https://doi.org/10.1029/2018ms001500). In a size-structured, trait-driven tropical forest model, hydraulics linked hydraulic traits to the drought responses observed in Amazonian throughfall exclusion experiments {abs} [Christoffersen et al. 2016, Geoscientific Model Development 9:4227–4255 [V]](https://doi.org/10.5194/gmd-9-4227-2016).

#### Inferences

- **Plant hydraulics belongs in physiology's planned `plants` module** (derived here). It is water transport along the soil–plant–atmosphere continuum, a series of nonlinear conductances, and its structure is a Kirchhoff network with conductances that depend on potential.
  - physis's networks of conduits with any increasing loss law (its decision 0029, written for water distribution networks by Todini and Pilati's method) are exactly the solver required.
  - The vulnerability curve is a declared function, and the gain–risk optimisation a one-dimensional maximisation (calx's Brent).
- **Tree mortality from repeated inventories is survival analysis** (derived here). It is fitted best by peira's survival models (Kaplan–Meier, Cox, competing risks; its decisions 0002–0003), with hydraulic stress as a time-varying covariate. ecology's README already names "growth and mortality measured from two inventories of a city" as next. The infrastructure is therefore well placed to fit mortality, given a hazard model whose covariates are the hydraulic state.

#### Gaps

- **The step from loss of conductivity to death** is still empirical: thresholds of 60% or 88% PLC are used, not mechanisms. Recovery after drought (refilling, regrowth of xylem) and legacy effects are poorly represented.
- **Hydraulic traits** are measured for a few hundred species, with methodological disputes over vulnerability curves (open-vessel artefacts).
- **Urban trees** face drought compounded by sealed soils, and their hydraulics are barely parameterised.

### 9. Leaf Physiology Is Settled at Its Core (Farquhar–von Caemmerer–Berry Photosynthesis and an Optimal Stomatal Law), While Allocation and Phenology Remain Empirical

#### Takeaway

Every process-based vegetation model computes carbon uptake from leaf biochemistry. The Farquhar–von Caemmerer–Berry (FvCB) model takes the minimum of Rubisco-limited, electron-transport-limited and triose-phosphate-limited rates. Stomatal conductance follows Ball–Berry, Leuning or (now most often) Medlyn's optimal form. The core equations are standard and exactly testable. The uncertainty lies in their parameters (V_cmax, J_max and their temperature acclimation, the stomatal slope g₁), which optimality theory (the P-model) now predicts from climate. Allocation of carbon to leaves, wood and roots, and phenology (the timing of leaf-out and senescence), are still governed by empirical rules and are major sources of model error.

#### Cited Findings

- **The FvCB model** (eq. M; units µmol m⁻² s⁻¹ and µmol mol⁻¹):

  A = min(W_c, W_j, W_p) (1 − Γ*/C_i) − R_d,

  where:
  - **Rubisco limitation** W_c = V_cmax C_i / (C_i + K_c (1 + O/K_o));
  - **electron transport limitation** W_j = J C_i / (4 C_i + 8 Γ*), with J the smaller root of θ J² − (α I + J_max) J + α I J_max = 0;
  - **triose-phosphate limitation** W_p = 3 TPU (a later addition).

  {mem} [Farquhar, von Caemmerer and Berry 1980, Planta 149:78–90 [V]](https://doi.org/10.1007/bf00386231)
- **Temperature responses of the kinetic constants.** In vivo responses were measured as Arrhenius functions. At 25 °C, K_c ≈ 404.9 µmol mol⁻¹, K_o ≈ 278.4 mmol mol⁻¹ and Γ* ≈ 42.75 µmol mol⁻¹ (eq. M) {mem} [Bernacchi et al. 2001, Plant, Cell & Environment 24:253–259 [V]](https://doi.org/10.1111/j.1365-3040.2001.00668.x).
- **Acclimation of capacity.** The temperature optimum of V_cmax and J_max and the ratio J_max/V_cmax acclimate to growth temperature, from a reanalysis of 36 species {mem} [Kattge and Knorr 2007, Plant, Cell & Environment 30:1176–1190 [V]](https://doi.org/10.1111/j.1365-3040.2007.01690.x).
- **C₄ photosynthesis** is given a coupled photosynthesis–conductance model with its own limiting rates {mem} [Collatz, Ribas-Carbo and Berry 1992, Australian Journal of Plant Physiology 19:519–538 [V]](https://doi.org/10.1071/pp9920519).
- **Stomatal laws** (eq. M for each):
  - **Ball–Berry:** g_s = g₀ + g₁ A h_s / C_s, for relative humidity h_s and CO₂ concentration C_s at the leaf surface {mem} [Ball, Woodrow and Berry 1987, in *Progress in Photosynthesis Research*, 221–224 [V]](https://doi.org/10.1007/978-94-017-0519-6_48). It was coupled to FvCB with a laminar boundary layer {mem} [Collatz et al. 1991, Agricultural and Forest Meteorology 54:107–136 [V]](https://doi.org/10.1016/0168-1923(91)90002-8).
  - **Leuning** replaced humidity by a function of vapour pressure deficit: g_s = g₀ + a₁ A / ((C_s − Γ)(1 + D_s/D₀)) {mem} [Leuning 1995, Plant, Cell & Environment 18:339–355 [V]](https://doi.org/10.1111/j.1365-3040.1995.tb00370.x).
  - **Medlyn** derived from Cowan and Farquhar's optimality (maximising carbon gain for a given water loss) g_s = g₀ + 1.6 (1 + g₁/√D) A/C_a (D in kPa), in which g₁ is proportional to the square root of the marginal water cost of carbon {mem} [Medlyn et al. 2011, Global Change Biology 17:2134–2144 [V]](https://doi.org/10.1111/j.1365-2486.2010.02375.x).
  - **Variation of g₁.** Fitted to a global database of leaf gas exchange, g₁ varies systematically with plant functional type and climate (higher in angiosperms than gymnosperms, and with temperature) {mem} [Lin et al. 2015, Nature Climate Change 5:459–464 [V]](https://doi.org/10.1038/nclimate2550).
- **Scaling from leaf to canopy.** The sun/shade two-big-leaf model scales photosynthesis to the canopy without the errors of a single big leaf. Sunlit leaf area is L_sun = (1 − e^{−k_b L})/k_b, with k_b = 0.5/cos θ for a spherical leaf angle distribution (eq. M) {mem} [De Pury and Farquhar 1997, Plant, Cell & Environment 20:537–557 [V]](https://doi.org/10.1111/j.1365-3040.1997.00094.x).
- **Light-use efficiency.** Production is proportional to absorbed radiation (NPP = ε × APAR) {mem} [Monteith 1972, Journal of Applied Ecology 9:747–766 [V]](https://doi.org/10.2307/2401901).
- **The P-model** combines FvCB with an optimality principle for the ratio of leaf-internal to ambient CO₂ and the coordination of carbon assimilation limits. Its result is a light-use efficiency model of GPP with few parameters, evaluated against FLUXNET {abs} [Stocker et al. 2020, Geoscientific Model Development 13:1545–1581 [V]](https://doi.org/10.5194/gmd-13-1545-2020); its theory is in [Wang et al. 2017, Nature Plants 3:734–741 [V]](https://doi.org/10.1038/s41477-017-0006-8) {mem}. Its least-cost prediction is χ = C_i/C_a = ξ/(ξ + √D), with ξ = √(β (K + Γ*)/(1.6 η*)) (eq. M).
- **The agenda for photosynthesis in Earth system models.** A roadmap identified the representation of V_cmax and J_max (and their temperature, light and nitrogen dependence), mesophyll conductance, and the response to CO₂ as the priorities {mem} [Rogers et al. 2017, New Phytologist 213:22–42 [V]](https://doi.org/10.1111/nph.14283).
- **Nitrogen limitation.** Eleven carbon–nitrogen models confronted with two Free-Air CO₂ Enrichment experiments (Duke and Oak Ridge) mostly reproduced the initial enhancement of NPP. None reproduced both the sustained enhancement at Duke and the declining response at Oak Ridge, because of how they represent nitrogen limitation and allocation {abs} [Zaehle et al. 2014, New Phytologist 202:803–822 [V]](https://doi.org/10.1111/nph.12697). Ecosystem experiments are the strongest test of such assumptions {mem} [Medlyn et al. 2015, Nature Climate Change 5:528–534 [V]](https://doi.org/10.1038/nclimate2621).
- **Allocation.** A review of allocation in tree models found four families of schemes, and no agreed principle:
  - fixed or allometric ratios;
  - functional balance;
  - the pipe model, with sapwood proportional to leaf area;
  - optimisation.

  {mem} [Franklin et al. 2012, Tree Physiology 32:648–666 [V]](https://doi.org/10.1093/treephys/tpr138)
- **Phenology.** Three families of models are in use, and models remain biased:
  - spring models sum forcing temperatures above a threshold, sometimes after a chilling requirement {mem} [Cannell and Smith 1983, Journal of Applied Ecology 20:951–963 [V]](https://doi.org/10.2307/2403139);
  - the unified model combines chilling and forcing in one framework {mem} [Chuine 2000, Journal of Theoretical Biology 207:337–347 [V]](https://doi.org/10.1006/jtbi.2000.2178);
  - the growing season index multiplies ramps in minimum temperature, VPD and photoperiod for both green-up and senescence {mem} [Jolly, Nemani and Running 2005, Global Change Biology 11:619–632 [V]](https://doi.org/10.1111/j.1365-2486.2005.00930.x).

  Across 14 models at North American flux sites, phenology was poorly represented, with systematic biases in the start and length of the growing season that propagated to errors in carbon and water fluxes {mem} [Richardson et al. 2012, Global Change Biology 18:566–584 [V]](https://doi.org/10.1111/j.1365-2486.2011.02562.x). An R framework fits and compares many phenology models against PhenoCam and other data; it is under AGPL-3 (repository `bluegreen-labs/phenor`, licence file read) [V] {mem} [Hufkens et al. 2018, Methods in Ecology and Evolution 9:1276–1285 [V]](https://doi.org/10.1111/2041-210x.12970).

#### Inferences

- **These equations belong in physiology's planned `plants` module** (derived here). FvCB, the C₄ model, the stomatal laws, the temperature functions and the P-model's optimality are what that module plans to hold; ecology should declare physiology when it needs them, as its README already foresees.
  - The equations are algebraic: a quadratic for J, a minimum of rates, and a cubic or quadratic for the coupled C_i when stomata and diffusion are solved together. calx's solvers suffice.
  - **Medlyn's closed form for C_i/C_a** (derived here, implicit in Medlyn et al. 2011). With g₀ = 0, combining A = g_s (C_a − C_i)/1.6 with Medlyn's law gives exactly C_i/C_a = g₁/(g₁ + √D), independent of A. This is a perfect check of a coupled solver.
- **Canopy radiative transfer is general** (derived here). Beer–Lambert, the sun/shade split and the two-stream approximation are physics of radiation in a turbid medium. They belong in physis's `radiation` (planned under physical law), with leaf optical properties declared by ecology or physiology.
- **Phenology is a family of degree-day and ramp functions of temperature and photoperiod series** (derived here). It is pure and testable and belongs in ecology or physiology. Its fitting to PhenoCam or USA-NPN records is a tyche job (nonlinear least squares, Bayesian calibration). Photoperiod needs only the Sun's declination, which the astronomy domain holds.

#### Gaps

- **Mesophyll conductance, TPU limitation and acclimation** to temperature and CO₂ are inconsistently represented (Rogers et al. 2017).
- **The response to rising CO₂ under nutrient limitation** is not predicted by current models (Zaehle et al. 2014). Phosphorus is largely absent.
- **No agreed principle of allocation exists** (Franklin et al. 2012). Allocation schemes strongly affect residence time, the dominant uncertainty of Section 3.
- **Autumn phenology** is much less understood than spring. Phenological models fitted on one species and region transfer poorly.
- **Many abstracts here were not read this session.** The equations, though standard, are marked (eq. M) and must be checked against the sources, in particular the 4/8 versus 4.5/10.5 coefficients in W_j and the units of g₁.

### 10. Plant Traits Are Replacing Fixed Plant Functional Types, but Trait-Based Models Remain Research Tools

#### Takeaway

A plant functional type assigns one parameter set to all broadleaf deciduous trees of a climate zone, hiding within-type variation that is often as large as between-type variation. Global trait databases (TRY) and the discovery of a few dominant axes of variation (the leaf economics spectrum, the global spectrum of form and function) allow models to represent vegetation as a distribution of traits rather than as a few types. Several research models (JeDi-DGVM, aDGVM2, LPJmL-FIT, `plant`) do so and show that diversity of traits confers resilience. For urban forests, where hundreds of species are planted, a trait-based description is the only feasible one.

#### Cited Findings

- **The leaf economics spectrum.** Across 2,548 species, leaf mass per area, nitrogen and phosphorus concentration, photosynthetic capacity, dark respiration and leaf lifespan covary along one axis from "quick-return" to "slow-return" leaves {mem} [Wright et al. 2004, Nature 428:821–827 [V]](https://doi.org/10.1038/nature02403).
- **The global spectrum of form and function.** Six traits (height, stem specific density, leaf area, leaf mass per area, leaf nitrogen, seed mass) of about 46,000 species occupy mostly a plane of two axes: the size of whole plants and their parts, and the leaf economics spectrum {mem} [Díaz et al. 2016, Nature 529:167–171 [V]](https://doi.org/10.1038/nature16489).
- **TRY.** The database has grown since 2007 and provides its data under an open-access policy, with coverage that is still uneven among traits, taxa and regions {abs} [Kattge et al. 2020, Global Change Biology 26:119–188 [V]](https://doi.org/10.1111/gcb.14904). Its file archive offers datasets for unrestricted download to registered users unless their owners restrict them, some under CC BY 3.0 [TRY data portal [V]](https://www.try-db.org/TryWeb/Data.php) {abs}.
- **Traits and competition.** Growth data from more than 3 million trees in over 140,000 plots show three traits (wood density, specific leaf area and maximum height) consistently influencing competitive interactions. Fast maximum growth correlated negatively with wood density in all biomes and positively with specific leaf area in most {abs} [Kunstler et al. 2016, Nature 529:204–207 [V]](https://doi.org/10.1038/nature16476).
- **Trait-based global models:**
  - Using trait–environment relationships in place of fixed PFT parameters changed predicted fluxes {mem} [van Bodegom et al. 2012, Global Ecology and Biogeography 21:625–636 [V]](https://doi.org/10.1111/j.1466-8238.2011.00717.x).
  - JeDi-DGVM samples many plant growth strategies from trade-offs and lets the environment filter them, so that functional diversity emerges {mem} [Pavlick et al. 2013, Biogeosciences 10:4137–4177 [V]](https://doi.org/10.5194/bg-10-4137-2013).
  - aDGVM2 lets traits of individual plants evolve and assemble by community ecology's rules {mem} [Scheiter, Langan and Higgins 2013, New Phytologist 198:957–969 [V]](https://doi.org/10.1111/nph.12210).
  - In LPJmL-FIT, a diversity of traits made simulated Amazon forests more resilient to climate change than a single PFT {mem} [Sakschewski et al. 2016, Nature Climate Change 6:1032–1036 [V]](https://doi.org/10.1038/nclimate3109).
- **The `plant` package** models size-structured, trait-diverse forest communities in the PPA's spirit, with evolutionary assembly of traits {mem} [Falster et al. 2016, Methods in Ecology and Evolution 7:136–146 [V]](https://doi.org/10.1111/2041-210x.12525). It is C++ with an R interface, under AGPL-3 (repository `traitecoevo/plant`, licence file read) [V].

#### Inferences

- **Every species-level parameter as a declared trait with its source** (derived here). The ecology domain's `taxonomy` already names trees at species, genus and family. A trait table keyed on that taxonomy, filled from TRY or BAAD with the source and grade of each value, would generalise the declared allometry scheme. Its matching would fall back from species to genus to family, as the allometry already does: wood density, SLA, maximum height, P50, leaf phenology type.
- **Trait-based diversity has a natural place** (derived here). Functional diversity measures (functional richness, dispersion, Rao's Q) are general and belong in tyche's `classes` or `multivariate`, where Hill numbers and dissimilarities already are. The trait data themselves belong in ecology.
- **Urban forests need traits** (derived here). With 642 species counted in Melbourne alone, no PFT scheme serves; growth, mortality, cooling and drought vulnerability must be predicted from traits. Kunstler et al. (2016)'s trait effects on competition, and Esperon-Rodriguez et al. (2022)'s climate safety margins (Section 15), are the starting points.

#### Gaps

- **Trait coverage** is sparse for hydraulic and root traits and for tropical and urban species (Kattge et al. 2020).
- **Intraspecific variation and plasticity** are rarely modelled.
- **No trait-based model is operational** in an Earth system model at CMIP scale.
- **Several TRY datasets are restricted** by their owners. Reuse of TRY data in a public infrastructure needs a dataset-by-dataset licence check.

### 11. Succession Emerges in Models from Regeneration, Growth and Mortality, and Regeneration Is the Weakest of the Three

#### Takeaway

No vegetation model contains succession as a rule. Succession emerges from three processes:
- which seedlings establish;
- how fast each size class grows in the light left to it;
- which individuals die.

Of these, establishment is the least constrained by data and the most crudely represented, typically as a fixed sapling input filtered by climate thresholds. Integral projection models (IPMs) give a rigorous, data-fitted alternative for the same three processes. They are a continuous-size generalisation of the stage-classified matrices the infrastructure already holds. The best data for recovery are chronosequences of secondary forests, which give the rate at which biomass returns.

#### Cited Findings

- **The three classical mechanisms.** Facilitation, tolerance and inhibition were proposed as alternative mechanisms by which early species alter the establishment of later ones {mem} [Connell and Slatyer 1977, American Naturalist 111:1119–1144 [V]](https://doi.org/10.1086/283241).
- **Regeneration in gap models.** A review found regeneration represented by a few environmental filters on a fixed seed input, with dispersal, seed banks, germination and early seedling mortality rarely modelled. It argued that this limits the models' predictions under climate change {mem} [Price et al. 2001, Climatic Change 51:475–508 [V]](https://doi.org/10.1023/a:1012579107129).
- **Regeneration in DGVMs.** A more recent review found the same in global models: recruitment is mostly a fixed or carbon-limited flux that ignores the "demographic bottleneck" of seedlings, so predicted species shifts after disturbance are poorly founded {mem} [Hanbury-Brown et al. 2022, New Phytologist 235:20–40 [V]](https://doi.org/10.1111/nph.18131). Bugmann and Seidl (2022, Section 1) reached a similar conclusion for gap models.
- **Neotropical recovery.** Across 45 sites and about 1,500 plots, secondary forests recovered on average 122 Mg ha⁻¹ of aboveground biomass after 20 years. Recovery was faster where rainfall was higher and water availability greater {abs} [Poorter et al. 2016, Nature 530:211–214 [V]](https://doi.org/10.1038/nature16512).
- **Natural regrowth worldwide.** A global map of potential carbon accumulation rates in naturally regenerating forests over their first 30 years was compiled from 13,112 georeferenced measurements. It found rates often higher than IPCC defaults {mem} [Cook-Patton et al. 2020, Nature 585:545–550 [V]](https://doi.org/10.1038/s41586-020-2686-x).
- **Integral projection models.** The population at t + 1 is n(y, t+1) = ∫ K(y, x) n(x, t) dx, where the kernel K(y, x) = s(x) g(y | x) + f(y, x) combines survival, growth and fecundity regressions fitted to individual records {mem} [Easterling, Ellner and Dixon 2000, Ecology 81:694–708 [V]](https://doi.org/10.1890/0012-9658(2000)081[0694:SSSAAN]2.0.CO;2). It was extended to stochastic environments and to individuals classified by size and a second variable (age, a trait, or the environment) {mem} [Ellner and Rees 2006, American Naturalist 167:410–428 [V]](https://doi.org/10.1086/499438).

#### Inferences

- **An IPM discretised by the midpoint rule is a non-negative matrix** (derived here).
  - Its dominant eigenvalue λ, the stable size distribution, and the sensitivities and elasticities follow from calx's Perron root and its vectors (calx decision 0016). These already serve the ecology domain's `populations/stages.hpp`.
  - An IPM therefore needs only regression fits (tyche's GLMs for survival, normal or gamma regression for growth) and a kernel assembler.
  - It belongs beside `stages.hpp` in ecology's `populations`, its numerical integration perhaps in kinesis's `densities`, which already moves densities on a grid of cells.
- **Test of an IPM** (derived here). With constant survival s and growth kernel g(y|x) = δ(y − x − c) (deterministic increments), a ceiling at the largest size and no recruitment, λ = s exactly (without the ceiling individuals leave the mesh and λ = 0). With recruitment f(y,x) = b·δ(y − y₀) for all x ≥ x_m, the characteristic equation is solvable by hand. A convergence check in the number of mesh points against these cases is cheap.
- **A recovery curve is a stand-level test of a whole model** (derived here). Poorter et al.'s chronosequences and Cook-Patton et al.'s compiled rates are the targets against which a gap or cohort model's biomass recovery, started from bare ground, should be checked. Chapman–Richards curves fitted to them (Section 4) are the summary.
- **Succession in a city is largely managed** (derived here): regeneration is planting, which `future.hpp` already projects; natural regeneration matters in remnant woodland and abandoned land, where the same gap or IPM models apply.

#### Gaps

- **Establishment data are scarce.** Seedling surveys are short and local, and germination niches are unknown for most species.
- **Dispersal is mostly omitted.** Only landscape models (LANDIS-II, iLand) represent seed dispersal kernels, and their parameters are rarely measured.
- **Recovery data are biased** toward the Neotropics; boreal and temperate secondary forests, and degraded tropical forests, have fewer chronosequences.
- **IPMs are rarely coupled** to physiological growth models, so their projections under novel climates rest on statistical extrapolation.

### 12. Forests Change Climate Through Albedo, Evapotranspiration and Volatile Emissions, and the Sign of the Net Effect Depends on Latitude

#### Takeaway

Forests do not only respond to climate:
- they absorb more sunlight than grass or snow (a warming);
- they transpire and roughen the surface (a cooling);
- they store carbon (a cooling);
- they emit biogenic volatile organic compounds (BVOCs) that form ozone and aerosols (either sign).

The net biophysical effect is cooling in the tropics and warming in boreal regions; in temperate regions it is uncertain. Modelling these feedbacks needs a land-surface scheme (energy balance, roughness, snow masking) coupled to the vegetation state. It also needs an emission model such as MEGAN, whose standard algorithms are short closed forms that are easy to test.

#### Cited Findings

- **The net effect by latitude.** In a review of the climate benefits of forests, tropical forests cool through evaporation, boreal forests may warm through low albedo, and the net effect of temperate forests is uncertain {abs} [Bonan 2008, Science 320:1444–1449 [V]](https://doi.org/10.1126/science.1155121).
- **Albedo can offset carbon.** In a climate model, the reduction of albedo by boreal afforestation can offset the cooling from the carbon sequestered {mem} [Betts 2000, Nature 408:187–190 [V]](https://doi.org/10.1038/35041545).
- **Satellite estimates of the biophysical effect.** Satellite records quantified the effects of land cover change on the surface energy balance, separating radiative and non-radiative terms {mem} [Duveiller, Hooker and Cescatti 2018, Nature Communications 9:679 [V]](https://doi.org/10.1038/s41467-017-02810-8).
- **Transpiration's share of evapotranspiration.** From isotopes, transpiration was estimated as the dominant part (about 80–90%) of terrestrial evapotranspiration {mem} [Jasechko et al. 2013, Nature 496:347–350 [V]](https://doi.org/10.1038/nature11983). The estimate was disputed, with later analyses giving lower and more uncertain fractions {mem} [Schlaepfer et al. 2014, Ecosphere 5:1–9 [V]](https://doi.org/10.1890/es13-00391.1).
- **A simple potential evaporation.** E = α (Δ/(Δ + γ)) (R_n − G)/λ with α ≈ 1.26 is the land models' simplest closure of potential evaporation (eq. M) {mem} [Priestley and Taylor 1972, Monthly Weather Review 100:81–92 [V]](https://doi.org/10.1175/1520-0493(1972)100<0081:OTAOSH>2.3.CO;2).
- **The isoprene emission algorithm** (all eq. M) {mem} [Guenther et al. 1993, Journal of Geophysical Research 98:12609–12617 [V]](https://doi.org/10.1029/93jd00527):

  E = E_s γ_P γ_T,

  where:
  - γ_P = α C_L1 PAR / √(1 + α² PAR²), with α = 0.0027 and C_L1 = 1.066 (PAR in µmol m⁻² s⁻¹);
  - γ_T = exp(C_T1 (T − T_s)/(R T_s T)) / (1 + exp(C_T2 (T − T_M)/(R T_s T))), with C_T1 = 95,000 J mol⁻¹, C_T2 = 230,000 J mol⁻¹, T_s = 303 K and T_M = 314 K.

  Monoterpenes from storage follow exp(β (T − T_s)), with β ≈ 0.09 K⁻¹.
- **MEGAN 2.1** extends these to 147 compounds, with activity factors for leaf age, soil moisture, CO₂ inhibition and canopy environment. It is distributed as a standalone code and within CLM {mem} [Guenther et al. 2012, Geoscientific Model Development 5:1471–1492 [V]](https://doi.org/10.5194/gmd-5-1471-2012).
- **The climate effects of BVOCs.** Historical land-use change reduced forest BVOC emissions. By the study's own title, this reduction cooled global climate, acting through ozone, methane lifetime and secondary organic aerosol; the sizes of these terms were not read this session {mem} [Unger 2014, Nature Climate Change 4:907–910 [V]](https://doi.org/10.1038/nclimate2347).

#### Inferences

- **Exact checks of the emission algorithm** (derived here).
  - At standard conditions (T = T_s = 303 K, PAR = 1000 µmol m⁻² s⁻¹), γ_T = 1/(1 + exp(C_T2 (303 − 314)/(R · 303 · 303))) ≈ 0.965, and γ_P = 2.8782/√(1 + 7.29) ≈ 0.9997.
  - γ_P → α C_L1 PAR as PAR → 0, and → C_L1 as PAR → ∞.
  - γ_T has its maximum near T ≈ 312.5 K.

  Each is a one-line test of an implementation.
- **The surface energy balance belongs to meteorology and physis** (derived here). R_n = H + λE + G, the resistances and Penman–Monteith are exchange physics for physis's `continuum` or a future `radiation` module, shared with the air–sea bridge; ecology supplies leaf area, height, roughness and stomatal conductance.

#### Gaps

- **The temperate sign is uncertain**, and the net effect of forest management on local and regional climate remains debated.
- **The partitioning of evapotranspiration** into transpiration, interception loss and soil evaporation is still uncertain by tens of per cent (Jasechko et al. 2013 against Schlaepfer et al. 2014).
- **Emission factors E_s vary by species** by orders of magnitude and are measured for few species. Urban species are poorly covered.
- **The climate effect of BVOCs** through aerosols is poorly constrained, and the infrastructure has no atmospheric chemistry.

### 13. Satellite Lidar and Radar Now Map Forest Height and Biomass Globally, but Their Uncertainty Is Largest Where Biomass Is Highest

#### Takeaway

Three families of products now describe forests from space:
- **cover and its change** from Landsat (Hansen et al.'s Global Forest Change, 30 m, yearly since 2000);
- **canopy height** from spaceborne lidar (GEDI, ICESat-2), extended to wall-to-wall maps by fusion with optical imagery and machine learning;
- **aboveground biomass** from radar and lidar (ESA CCI Biomass, GEDI L4).

They are the state against which models can now be initialised and assimilated, at hectare resolution. They are calibrated on plot measurements through allometric equations, so their errors include allometric error. Biomass maps saturate or become uncertain above about 250 Mg ha⁻¹, in precisely the dense tropical and temperate rain forests that hold most carbon.

#### Cited Findings

- **GEDI.** The mission was a full-waveform lidar on the International Space Station, measuring vertical structure in footprints of about 25 m {mem} [Dubayah et al. 2020, Science of Remote Sensing 1:100002 [V]](https://doi.org/10.1016/j.srs.2020.100002).
  - **L4A** footprint biomass is predicted from waveform metrics by models calibrated on waveforms simulated from airborne lidar over field plots, stratified by region and plant functional type {abs} [Duncanson et al. 2022, Remote Sensing of Environment 270:112845 [V]](https://doi.org/10.1016/j.rse.2021.112845).
  - **L4B** gives mean biomass on a 1 km grid, with its standard error, from footprints accumulated over the mission's first years {abs} [Dubayah et al. 2022, Environmental Research Letters 17:095001 [V]](https://doi.org/10.1088/1748-9326/ac8694).
- **ESA CCI Biomass.** A global biomass map at 1 ha resolution for 2010 was made from radar (ALOS PALSAR and Envisat ASAR) and validated against 110,897 plots. Its uncertainty is greatest above about 250 Mg ha⁻¹ {abs} [Santoro et al. 2021, Earth System Science Data 13:3927–3950 [V]](https://doi.org/10.5194/essd-13-3927-2021). The project's version 7 provides maps at 100 m for 2005–2012 and 2015–2024 [V]; its licence was not shown on the page consulted.
- **Global Forest Change.**
  - The method mapped tree cover, its loss and its gain from Landsat at 30 m {mem} [Hansen et al. 2013, Science 342:850–853 [V]](https://doi.org/10.1126/science.1244693).
  - Version 1.11 covers 2000–2023 at 1 arc-second and is under CC BY 4.0, with the credit "Hansen/UMD/Google/USGS/NASA" [Global Forest Change data page [V]](https://storage.googleapis.com/earthenginepartners-hansen/GFC-2023-v1.11/download.html) {abs}.
  - Loss in this product includes harvest and fire within managed forests, not only permanent deforestation.
- **Canopy height maps:**
  - a global canopy height map at 30 m was made by fusing GEDI with Landsat {mem} [Potapov et al. 2021, Remote Sensing of Environment 253:112165 [V]](https://doi.org/10.1016/j.rse.2020.112165);
  - a 10 m map for 2020 was made by fusing GEDI with Sentinel-2 using a deep ensemble that gives an uncertainty for each pixel {abs} [Lang et al. 2023, Nature Ecology & Evolution 7:1778–1789 [V]](https://doi.org/10.1038/s41559-023-02206-6);
  - a 1 m map was derived from high-resolution imagery with a self-supervised vision model {mem} [Tolan et al. 2024, Remote Sensing of Environment 300:113888 [V]](https://doi.org/10.1016/j.rse.2023.113888).
- **Pan-tropical biomass.** Benchmark maps of biomass ([Saatchi et al. 2011, PNAS 108:9899–9904 [V]](https://doi.org/10.1073/pnas.1019576108) {mem}) and of its change ([Baccini et al. 2017, Science 358:230–234 [V]](https://doi.org/10.1126/science.aam5962) {mem}) differ substantially among themselves. A global map of fluxes combined Hansen's loss with biomass and growth rates to estimate gross emissions and removals {mem} [Harris et al. 2021, Nature Climate Change 11:234–240 [V]](https://doi.org/10.1038/s41558-020-00976-6).
- **Terrestrial laser scanning** of tropical trees reconstructed their woody volume non-destructively. Biomass from these models agreed with destructive harvests better than allometric estimates did {mem} [Calders et al. 2015, Methods in Ecology and Evolution 6:198–208 [V]](https://doi.org/10.1111/2041-210x.12301).
- **Propagating allometric uncertainty.** An R package propagates the errors of wood density, height and allometry through to plot biomass, using Chave et al. (2014)'s equation {mem} [Réjou-Méchain et al. 2017, Methods in Ecology and Evolution 8:1163–1167 [V]](https://doi.org/10.1111/2041-210x.12753). It is under GPL-2 (CRAN DESCRIPTION read) [V].

#### Inferences

- **These products are rasters with uncertainty** (derived here). The data library already reads GHS-POP tiles and other rasters, so GFC, CCI Biomass, GEDI L4B and the canopy height maps are recipes of the same kind.
  - The canopy height maps are under various licences: Lang et al. publish theirs openly; the licences of Potapov et al.'s and Tolan et al.'s maps were not checked this session.
  - tyche's change of support (decision 0028), which carries values across supports with blocked cross-validation and withholds estimates outside the area of applicability, is the right tool for aggregating them to cells or administrative units.
- **Allometry links remote sensing and models** (derived here). Chave et al. (2014)'s equation is the bridge from a plot to a map and from a model's diameters to biomass. The ecology domain's declared allometry scheme should carry Chave's equation and its standard error, so that the same equation is used in both directions.
- **Initialisation of models** (derived here). A cohort model needs a size distribution, not mean biomass; lidar height distributions can initialise the PPA's canopy layers directly.

#### Gaps

- **Saturation above about 250 Mg ha⁻¹.** Radar saturates, and lidar-derived biomass depends on allometry, so the highest-biomass forests are the least well mapped (Santoro et al. 2021). ESA's BIOMASS P-band mission is meant to address this.
- **Map differences exceed claimed uncertainty.** The pan-tropical products disagree among themselves by more than their stated uncertainties.
- **Change is harder than state.** Biomass change from differencing two maps is dominated by their errors.
- **Licence checks remain.** Products' licences must be checked one by one: some are CC BY, some lack a stated licence on their landing pages, and several canopy height maps were not checked here.
### 14. Data Assimilation and Machine-Learned Emulators Are How Vegetation Models Meet Data, and Their Infrastructure Is Fragmented

#### Takeaway

Vegetation models meet data by Bayesian calibration of parameters (MCMC, made affordable by emulators), sequential assimilation of state (ensemble Kalman filters) and benchmarking (ILAMB). Machine learning either replaces models (FLUXCOM) or emulates them inside calibration or landscape simulation. Each piece exists, in separate codes, mostly in R and Python.

#### Cited Findings

- **Assimilation in a simple carbon model.** An ensemble Kalman filter in the DALEC model, fed a ponderosa pine site's fluxes and stocks, constrained its pools and fluxes better than either model or data alone {mem} [Williams et al. 2005, Global Change Biology 11:89–105 [V]](https://doi.org/10.1111/j.1365-2486.2004.00891.x).
- **Global retrieval of carbon states.** CARDAMOM retrieved carbon allocation, pools and residence times on a global grid by Bayesian model–data fusion with DALEC {mem} [Bloom et al. 2016, PNAS 113:1285–1290 [V]](https://doi.org/10.1073/pnas.1515160113).
- **Algorithms disagree.** In an intercomparison of inversion algorithms on the same model and data, they agreed on well-constrained parameters but not on poorly constrained ones {mem} [Fox et al. 2009, Agricultural and Forest Meteorology 149:1597–1615 [V]](https://doi.org/10.1016/j.agrformet.2009.05.002).
- **The inverse perspective.** Inverse modelling was argued to be the systematic way to connect DGVMs to data {mem} [Hartig et al. 2012, Journal of Biogeography 39:2240–2252 [V]](https://doi.org/10.1111/j.1365-2699.2012.02745.x).
- **PEcAn** is a workflow system that links trait databases, ecosystem models (ED2, SIPNET, LPJ-GUESS, among others) and calibration {mem} [LeBauer et al. 2013, Ecological Monographs 83:133–154 [V]](https://doi.org/10.1890/12-0137.1). It calibrates large models with Gaussian-process emulators in Bayesian inference {mem} [Fer et al. 2018, Biogeosciences 15:5801–5830 [V]](https://doi.org/10.5194/bg-15-5801-2018). It is under BSD-3 (licence file read) [V]. The emulator approach is that of [Kennedy and O'Hagan 2001, JRSS B 63:425–464 [V]](https://doi.org/10.1111/1467-9868.00294) {mem}.
- **Emulators of land and landscape models:**
  - Machine-learned emulators were used to estimate CLM5's biophysical parameters {abs} [Dagon et al. 2020, Advances in Statistical Climatology, Meteorology and Oceanography 6:223–244 [V]](https://doi.org/10.5194/ascmo-6-223-2020).
  - SVD represents a landscape as 10³–10⁶ discrete states whose transition probabilities a deep neural network learns from iLand's simulations, scaling them to large areas {abs} [Rammer and Seidl 2019, Methods in Ecology and Evolution 10:879–890 [V]](https://doi.org/10.1111/2041-210x.13171).
- **Machine learning as a replacement for models.** FLUXCOM upscales fluxes from eddy-covariance towers to the globe by machine learning on remote sensing and meteorology {mem} [Jung et al. 2020, Biogeosciences 17:1343–1365 [V]](https://doi.org/10.5194/bg-17-1343-2020). Hybrid models combining process understanding with deep learning were proposed as the way forward {mem} [Reichstein et al. 2019, Nature 566:195–204 [V]](https://doi.org/10.1038/s41586-019-0912-1).
- **Iterative near-term forecasting** was argued for, with a cycle of forecast, observation and update, and uncertainty partitioned among its sources {mem} [Dietze et al. 2018, PNAS 115:1424–1432 [V]](https://doi.org/10.1073/pnas.1710231115).
- **Benchmarking.** ILAMB scores land models against dozens of observational datasets {mem} [Collier et al. 2018, JAMES 10:2731–2754 [V]](https://doi.org/10.1029/2018ms001354).

#### Inferences

- **The infrastructure already holds the core tools** (derived here):
  - tyche's `bayes` (adaptive Metropolis, HMC, R̂);
  - tyche's `uncertainty` (Latin hypercubes, Sobol' indices);
  - heuresis's surrogates with conformal intervals (decision 0011);
  - kinesis's `induction` (fitting declared templates to records);
  - tyche's `testing` and `learning`.

  An ensemble Kalman filter is missing from tyche, which holds Gaussian conditioning one observation at a time (decision 0004) and Kalman filters for time series.
- **A model must be pure to be assimilated** (derived here). A vegetation model in the infrastructure should be a pure step function of state, forcing and parameters, so that calibration, assimilation and emulation can wrap it without change.
- **Emulators of landscape models are kinesis's transfer operator on a partition** (derived here). An SVD-like emulator is a learned Markov chain on discrete states, which kinesis's transfer operator and tyche's `processes` already describe.

#### Gaps

- **No standard benchmark for forest demography** exists comparable to ILAMB for fluxes. ILAMB has few metrics of size structure, mortality or recruitment.
- **Calibrations rarely transfer** between sites, and equifinality is common (Fox et al. 2009).
- **ML replacements do not respect conservation of mass**, so their projections outside the training climate are untrustworthy.

### 15. Urban Trees Are Modelled for Their Services by Allometry and Deposition, with Little Dynamics, and Their Growth and Mortality Differ from Forest Trees

#### Takeaway

Urban forest assessment is dominated by i-Tree Eco (formerly UFORE). From a plot sample or full inventory and species allometry, it estimates carbon storage and sequestration, pollution removal by dry deposition, rainfall interception, BVOC emissions and energy effects. It is static accounting with a growth projection at fixed mortality. Urban trees grow faster and die younger than forest trees. Their cooling is well measured but non-linear in canopy cover, and climate change puts most planted species outside their range. The evidence is strong for local cooling and stormwater, weak for air quality and greenhouse gases.

#### Cited Findings

- **i-Tree Eco's methods:**
  - **The method.** Plot sampling, measurements of each tree and the services computed from them {mem} [Nowak et al. 2008, Arboriculture & Urban Forestry 34:347–358 [V]](https://doi.org/10.48044/jauf.2008.048).
  - **Pollution removal.** Removal by dry deposition, F = V_d C, with deposition velocity V_d = 1/(R_a + R_b + R_c) from hourly weather and leaf area (eq. M) {mem} [Nowak, Crane and Stevens 2006, Urban Forestry & Urban Greening 4:115–123 [V]](https://doi.org/10.1016/j.ufug.2006.01.007). The resistance formulation follows [Baldocchi et al. 1987, Atmospheric Environment 21:91–101 [V]](https://doi.org/10.1016/0004-6981(87)90274-5) {mem}.
  - **Carbon storage and sequestration** from allometry with urban adjustments {mem} [Nowak and Crane 2002, Environmental Pollution 116:381–389 [V]](https://doi.org/10.1016/s0269-7491(01)00214-7); [Nowak et al. 2013, Environmental Pollution 178:229–236 [V]](https://doi.org/10.1016/j.envpol.2013.03.019).
  - **Availability.** The i-Tree methods page lists these components [V]. Whether i-Tree's code is open source was not stated there.
- **Uncertainty in i-Tree Eco** was quantified by bootstrap and Monte Carlo across 15 US cities {abs} [Lin, Kroll and Nowak 2021, Urban Forestry & Urban Greening 60:127062 [V]](https://doi.org/10.1016/j.ufug.2021.127062).
- **Allometry and growth.** The Urban Tree Database gives allometric equations and growth from 14,487 street trees of 171 species in 16 US climate regions {mem} [McPherson, van Doorn and Peper 2016, USDA Forest Service PSW-GTR-253 [V]](https://doi.org/10.2737/psw-gtr-253). Its data are in the Forest Service Research Data Archive (RDS-2016-0005) [M].
- **Street trees grow fast and die young.** In Boston, size-specific growth, mortality and planting of street trees were measured and combined in a box model {abs}. That their turnover is too fast for planting alone to sustain canopy carbon is recalled, not read {mem} [Smith, Dearborn and Hutyra 2019, PLOS ONE 14:e0215846 [V]](https://doi.org/10.1371/journal.pone.0215846).
  - **Annual survival.** A meta-analysis gave annual survival of street trees of about 94–96% {mem} [Roman and Scatena 2011, Urban Forestry & Urban Greening 10:269–274 [V]](https://doi.org/10.1016/j.ufug.2011.05.008).
  - **A review of urban tree mortality** found inconsistent definitions and methods {mem} [Hilbert et al. 2019, Arboriculture & Urban Forestry 45 [V]](https://doi.org/10.48044/jauf.2019.015).
- **Faster growth in cities.** Urban trees in ten metropolises have grown faster since the 1960s and grow faster than rural trees, but climate change has enhanced rural growth more {abs} [Pretzsch et al. 2017, Scientific Reports 7:15403 [V]](https://doi.org/10.1038/s41598-017-14831-w).
- **Climate risk to urban species.** Of 3,129 species in 164 cities of 78 countries, 56% and 65% already experience temperature and precipitation outside their climatic range. Under RCP6.0 by 2050, 76% and 70% are at risk {abs} [Esperon-Rodriguez et al. 2022, Nature Climate Change 12:950–955 [V]](https://doi.org/10.1038/s41558-022-01465-8).
- **City inventories as data:**
  - 5,660,237 trees in 63 US cities were harmonised {abs} [McCoy et al. 2022, eLife 11:e77891 [V]](https://doi.org/10.7554/eLife.77891);
  - eight cities' open inventories were compared against diversity benchmarks {abs} [Galle et al. 2021, Urban Forestry & Urban Greening 61:127099 [V]](https://doi.org/10.1016/j.ufug.2021.127099).
- **Cooling:**
  - a systematic review found parks on average about 1 K cooler than surroundings by day {mem} [Bowler et al. 2010, Landscape and Urban Planning 97:147–155 [V]](https://doi.org/10.1016/j.landurbplan.2010.05.006);
  - in Madison, cooling rose non-linearly with canopy cover, most strongly above about 40% at the scale of a block (60–90 m) {abs} [Ziter et al. 2019, PNAS 116:7575–7580 [V]](https://doi.org/10.1073/pnas.1817561116);
  - in 293 European cities, urban trees' land surface temperatures were 0–4 K lower than urban fabric in southern regions and 8–12 K lower in central Europe {abs} [Schwaab et al. 2021, Nature Communications 12:6763 [V]](https://doi.org/10.1038/s41467-021-26768-w).
- **Physical urban models with vegetation.** UT&C couples urban energy and water balances with tree physiology (photosynthesis, stomata, roots) {mem} [Meili et al. 2020, Geoscientific Model Development 13:335–362 [V]](https://doi.org/10.5194/gmd-13-335-2020). TEB and ENVI-met do so more simply (Section 12's energy balance).
- **The limits of the evidence.** A review found the evidence strong for local cooling, stormwater and health benefits, and limited for mitigating greenhouse gases and air pollution {abs} [Pataki et al. 2021, Frontiers in Ecology and Evolution 9:603757 [V]](https://doi.org/10.3389/fevo.2021.603757).

#### Inferences

- **What the ecology domain already holds** (derived here). The domain's `forest` module (`allometry.hpp`, `canopy.hpp`, `future.hpp`, `inventory.hpp`) and its `ecosystems/services.hpp` (InVEST's carbon, habitat, water yield and soil loss) already hold i-Tree's structural part:
  - declared allometry;
  - composition;
  - the future under planting, with exact moments;
  - the canopy residents live under.

  What is missing is the services (dry deposition, interception, BVOCs, energy) and growth and mortality fitted to street-tree records.
- **The missing services are short** (derived here). Deposition is a resistance network (physis's Kirchhoff networks hold such networks), interception a storage equation, and BVOCs Section 12's closed forms. All are pure.
- **Dynamics for street trees** (derived here). Mortality is a survival problem with censoring (peira's `survival`: Kaplan–Meier, Cox), and growth an IPM (Section 11). Remeasured inventories give both: New York's three censuses and Melbourne's inventory with its dates.
- **Cooling should be read** (derived here) as a non-linear function of canopy at a declared scale (Ziter et al.), estimated with spatial error models (tyche's `spatial`), never as a linear coefficient.

#### Gaps

- **i-Tree's openness is unclear.** No openly licensed, documented implementation of i-Tree's full service set was found. Its deposition velocities and pollution removal are contested (Pataki et al. 2021).
- **Street-tree mortality** is measured inconsistently (Hilbert et al. 2019), and data outside the US and Europe are few.
- **Species climate safety margins** (Esperon-Rodriguez et al. 2022) are not linked to growth or mortality models.

### 16. Plot Networks, Flux Towers and Trait Databases Are Open Enough to Test Models, with Notable Restrictions

#### Takeaway

Forest plots (ForestGEO, FIA, ICP Forests) test demography; flux towers (FLUXNET2015, ICOS, AmeriFlux) test fluxes; TRY and BAAD give traits and allometry; remote sensing (Section 13) and sink compilations give the large scale. Licences range from CC0 (BAAD) and CC BY 4.0 (FLUXNET2015 Tier One) to on request (ForestGEO, ICP Forests).

#### Cited Findings

- **ForestGEO.** The network has 59 sites from 25°S to 61°N, with a median plot of 25 ha in which every stem ≥1 cm is mapped, measured and identified, re-censused about every five years {abs} [Anderson-Teixeira et al. 2015, Global Change Biology 21:528–549 [V]](https://doi.org/10.1111/gcb.12712). The Barro Colorado Island plot's eight censuses (1982–2015) are on Dryad (286.72 MB) [Condit et al. 2019, Dryad [V]](https://doi.org/10.15146/5xcp-0d46); its licence was not named on the page consulted.
- **FLUXNET2015** has 212 sites with more than 1,500 site-years to 2014, processed by the ONEFlux pipeline {abs} [Pastorello et al. 2020, Scientific Data 7:225 [V]](https://doi.org/10.1038/s41597-020-0534-3). It is CC BY 4.0 for Tier One; six Tier Two sites are restricted [V]. The networks are described in [Heiskanen et al. 2022, BAMS 103:E855–E872 [V]](https://doi.org/10.1175/BAMS-D-19-0364.1) (ICOS) and [Novick et al. 2018, Agricultural and Forest Meteorology 249:444–456 [V]](https://doi.org/10.1016/j.agrformet.2017.10.009) (AmeriFlux) {mem}.
- **BAAD** holds 258,526 measurements of 20,950 individuals of 674 species from 175 studies, under CC0 [V] {abs} [Falster et al. 2015, Ecology 96:1445 [V]](https://doi.org/10.1890/14-1889.1).
- **FIA.** The US inventory's design and data are documented in [Bechtold and Patterson 2005, USDA SRS-GTR-80 [V]](https://doi.org/10.2737/SRS-GTR-80) {mem}. Its DataMart offers CSV, SQLite and FVS inputs [V]; its terms were not on that page. The `rFIA` package reads it, under GPL-3 [V].
- **Global compilations of plots:**
  - in plots from 44 countries, productivity rose with tree species richness {mem} [Liang et al. 2016, Science 354:aaf8957 [V]](https://doi.org/10.1126/science.aaf8957);
  - about 3 × 10¹² trees were estimated worldwide {mem} [Crowther et al. 2015, Nature 525:201–205 [V]](https://doi.org/10.1038/nature14967).
- **The forest carbon sink:**
  - the sink of the world's forests endured through 1990–2019 {mem} [Pan et al. 2024, Nature 631:563–569 [V]](https://doi.org/10.1038/s41586-024-07602-x), updating Pan et al. 2011 [M];
  - intact tropical sinks are saturating, Amazonia's earlier than Africa's {mem} [Brienen et al. 2015, Nature 519:344–348 [V]](https://doi.org/10.1038/nature14283); [Hubau et al. 2020, Nature 579:80–87 [V]](https://doi.org/10.1038/s41586-020-2035-0);
  - regrowth after disturbance accounts for much of the global sink {mem} [Pugh et al. 2019, PNAS 116:4382–4387 [V]](https://doi.org/10.1073/pnas.1810512116);
  - land-use forcing for models is LUH2 {mem} [Hurtt et al. 2020, GMD 13:5425–5464 [V]](https://doi.org/10.5194/gmd-13-5425-2020).

#### Inferences

- **Recipes for the data library** (derived here). BCI, BAAD, single FLUXNET sites, FIA state tables and the city inventories (New York 2015 and Melbourne, already registered) are small enough to be recipes. ForestGEO's other plots and ICP Forests need agreements and cannot be redistributed.

#### Gaps

- **Plot networks** are dense in the Americas and Europe and sparse in Africa, Asia and the boreal zone.
- **Flux towers** are biased toward young, managed and temperate forests.
- **Restrictive licences** (on request, or unstated) block a public test suite drawn from many sources.

## Insufficiency in the Infrastructure

| What exists (path) | What is missing | Priority | Where |
|---|---|---|---|
| `domains/ecology/forest/` (allometry, canopy, future, inventory) | Chave 2014 with its error in the allometry scheme; i-Tree's services (dry deposition, interception, BVOC, energy) | first | ecology |
| `domains/ecology/populations/stages.hpp`; calx non-negative matrices | Integral projection models; street-tree growth and mortality fitted to remeasured inventories | first | ecology (IPM kernel), peira `survival` (mortality) |
| `domains/physiology/` (`plants` planned) | FvCB, C₄, stomatal laws (Medlyn), temperature acclimation, P-model; plant hydraulics with PLC and gain–risk | first | physiology, on physis's conduits (`physis/discretisation/conduits.hpp`) |
| none | A size-structured cohort model (PPA or ED-like) with patches by age | next | ecology, on kinesis `densities`/`balance` |
| none | A gap model (JABOWA/ForClim family) as a declared individual-based model | next | ecology, on nomos `agents` |
| `domains/meteorology/js/fireweather.js` (FWI, JavaScript) | Rothermel spread, Byram intensity, Van Wagner crown initiation; spread by minimum travel time | next | a fire module in disaster risk or meteorology; spread on eikon's fast marching (`eikon/distance`) or morphe's Dijkstra |
| none | Canopy radiative transfer (Beer, sun/shade, two-stream), Penman–Monteith, surface energy balance | next | physis (`radiation`, `continuum`), shared with the air–sea bridge |
| none | MEGAN/Guenther emission algorithms | next | ecology or physiology |
| none | Phenology models (degree days, chilling, GSI) and their fitting | next | ecology; fitting by tyche |
| tyche `bayes`, `uncertainty`; heuresis surrogates | Ensemble Kalman filter; a model–data workflow over a pure vegetation step | later | tyche |
| `data/registry/` (Melbourne and NYC trees and canopy) | Recipes for BCI, BAAD, FLUXNET sites, FIA, GFC tiles, GEDI L4B, CCI Biomass, canopy height maps | first (small) to later (rasters) | data |
| none | Wind and bark-beetle disturbance modules; DGVM-scale biogeography | later | ecology or disaster risk |

## Test Cases and Small Records

**Closed forms and exact checks** (each derived here unless cited):
- **Chapman–Richards** (Section 4). Y(t) → A, and the inflection lies at t = ln(1/(1 − m))/k when the form is written with exponent 1/(1 − m).
- **Stationary size densities** (Section 2). With constant g and μ, N(D) ∝ exp(−μD/g); with dD/dt = gD, N ∝ D^{−(1+μ/g)}. Patch ages under constant disturbance λ: p(a) = λ e^{−λa}, mean 1/λ.
- **JABOWA growth** (Section 1). dD/dt = 0 at D = D_max (with H = H_max), and growth is positive below it.
- **IPMs** (Section 11). With deterministic increments, survival s and a ceiling at the largest size, λ = s.
- **Medlyn** (Section 9). With g₀ = 0, C_i/C_a = g₁/(g₁ + √D). FvCB tends to W_c at low C_i and to W_j at low light.
- **Sun/shade** (Section 9). L_sun = (1 − e^{−k_b L})/k_b → 1/k_b as L → ∞.
- **Guenther** (Section 12). γ_T(303 K) ≈ 0.965, γ_P(1000) ≈ 0.9997.
- **Fire** (Section 6). Byram's I = H w R; Van Wagner's critical intensity I₀ = (0.010 CBH (460 + 25.9 FMC))^{3/2} and R₀ = 3.0/CBD (eq. M). Worked Rothermel values are in Andrews (2018) and are reproduced by the CRAN package `rothermel` [M].
- **Hydraulics** (Section 8). PLC(P50) = 50% exactly.

**Small open records:**

| Record | Size | Licence | Where |
|---|---|---|---|
| BCI 50 ha plot, 8 censuses | 287 MB | not named on page (check) | https://doi.org/10.15146/5xcp-0d46 |
| BAAD | 258,526 measurements | CC0 | https://doi.org/10.1890/14-1889.1 |
| FLUXNET2015, one Tier One site | tens of MB | CC BY 4.0 | https://fluxnet.org |
| NYC 2015 street-tree census | ~680,000 trees | already registered (`nyc-street-trees-2015.json`) | data library |
| Melbourne urban forest and canopy 2021 | 82,064 trees | already registered | data library |
| FIA state tables | per state | terms not found (US public data) [M] | FIA DataMart |
| Hansen GFC v1.11 tile | 10° tiles | CC BY 4.0 | Global Forest Change page |
| GEDI L4B 1 km | global grid | NASA open data [M] | ORNL DAAC (not reached this session) |
| TRY open subset | varies | mostly open to registered users; some datasets restricted | try-db.org |

**Licence problems:**
- **Restricted or on request:** TRY's restricted datasets; ICP Forests and most ForestGEO plots (on request).
- **Code under copyleft or similar terms**, not to be incorporated in MIT code but usable as oracles:
  - ELMFIRE's "Commons Clause";
  - `plant`, LPJmL and `phenor` under AGPL-3;
  - iLand under GPL-3;
  - JULES and ORCHIDEE under their own licences [M].

## Interfaces to Other Systems

| Model family | State | Inputs and forcings | Outputs |
|---|---|---|---|
| Leaf and canopy physiology | leaf area by layer, V_cmax, g₁ | PAR, T, VPD, CO₂, soil water potential | A, g_s, transpiration, GPP |
| Gap and individual models | each tree's species, D, H, position | monthly or yearly climate, light computed internally, disturbance events | stand structure, biomass, composition |
| Cohort/PPA/ED | densities by size, PFT and patch age | GPP or physiology forcing, disturbance rates | size distributions, mortality, recruitment, biomass |
| DGVMs | PFT covers, carbon and nitrogen pools by cell | gridded climate, CO₂, land use (LUH2), N deposition, soil | NPP, NEE, LAI, fire emissions, albedo and roughness to the atmosphere |
| Stand models (3-PG, Chapman–Richards) | stand biomass, stocking | radiation, VPD, frost, soil fertility, age | volume, biomass, mean diameter |
| Landscape models | grid of cohorts or trees, fuel and disturbance history | climate, ignitions, wind, management | cover and age maps, disturbance regimes |
| Fire spread | fuel models, moisture, terrain | wind, weather (FWI), ignition | rate of spread, intensity, burned area (to disaster risk) |
| Urban forest services | inventory of trees, canopy polygons | hourly weather, pollutant concentrations, buildings | carbon, deposition, runoff avoided, cooling (to urban science, risk) |

## Insufficiency in the Field

- **Mortality and establishment** are the dominant uncertainty and the least mechanistic processes: mortality is a fitted or assumed rate, establishment a filtered constant (Sections 1, 8, 11).
- **Structural uncertainty among DGVMs** exceeds parametric uncertainty, with residence time the key unknown (Section 3).
- **No benchmark of demography** exists; ILAMB scores fluxes and stocks (Section 14).
- **Disturbances interact non-linearly**, and global fire models disagree on trends (Sections 6–7).
- **Urban forest dynamics are scarcely modelled**: services are counted statically and street-tree demography is measured inconsistently (Section 15).
- **Remote sensing saturates in the densest forests**, and allometric error propagates into every biomass map (Section 13).
