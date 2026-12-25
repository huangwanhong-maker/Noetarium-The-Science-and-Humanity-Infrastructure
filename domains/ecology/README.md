# ecology

*Draft. Field, height 5, on geography, climate and evolution.* The domain began with the [urban forest](theory/the-urban-forest.md) and individual tree inventories ([ADR 0101](../../development/decisions/0101-ecology-founded-the-urban-forest.md)). Its nineteen C++20 modules cover field observations, populations, communities, ecosystem services and landscape decisions. The broader research agenda is in [ADR 0061](../../development/decisions/0061-the-domains-of-life.md).

For a landscape assessment, begin with [physical ecosystem accounts](accounts/) to separate changes in area, condition, data coverage, carbon stocks and actual service flows. Use [dynamic occupancy](occupancy/) when field visits can miss a species. Compare [conservation portfolios](conservation/) across scenarios, with explicit targets and costs. Each guide includes assumptions, a C++ example and an optional independent Python reference calculation.

For mapped sightings and quadrats, use [species distributions](distributions/). The [Panama example](distributions/forest.md) compares neighboring cells and buffered holdouts, with a separate experiment on biased search effort.

For movement between habitat patches, compare [network and circuit measures with paths that have a deadline](connectivity/). The [Augusta land-cover study](connectivity/augusta.md) shows why ranking by visits can differ from ranking by improvement.

For a permanent forest plot, start with [remeasurement and inventory estimates](forest/analysis/). Use [tree allometry and uncertainty](forest/allometry/) for shared errors in aboveground carbon and stock change. The [direct harvest comparison](forest/allometry/harvest.md) evaluates four equations on 4,004 trees from 58 sites. Then use [forest dynamics](forest/dynamics/) for mortality, growth, carbon transfers and paired thinning scenarios. The [Rhode Island example](forest/dynamics/#rhode-island-application) checks model predictions against withheld US Forest Service revisits.

For annual growth records, use [tree rings](tree_rings/) to check core alignment, estimate recovery under incomplete follow-up and separate growth persistence from delayed climate responses. The [Arizona case](tree_rings/arizona.md) evaluates 35 later years of ponderosa pine observations.

For ecosystem networks, use [food webs and disturbance response](foodweb/) to separate feeding paths, material recycling and dynamic stability. The [Chesapeake Bay example](foodweb/#chesapeake-bay-application) examines diet uncertainty and reports the corrections needed to close the published carbon budgets.

For exchange between land and atmosphere, use [tower carbon fluxes](flux/) to distinguish measured exchange, gap estimates and modeled respiration and photosynthesis. The [Harvard Forest example](flux/harvard.md) checks seven-day and 120-day outages on later years of hourly observations.

## 1. Purpose

- **A population is a dynamical system, often a structured one.** For one species: logistic growth, delays and harvest. For a population structured by age or stage: a non-negative projection matrix A. When A is primitive, its dominant eigenvalue λ is the asymptotic rate of growth, its right eigenvector the stable structure and its left eigenvector the reproductive values (Perron–Frobenius; Caswell 2001).
- **A community is a system of interacting populations.** Its models are Lotka–Volterra and consumer–resource equations; the Lotka–Volterra equations for n species are equivalent to the replicator equation for n + 1 strategies (Hofbauer and Sigmund 1998). A large random community whose self-regulation is scaled to one is stable, almost surely, only when σ√(nC) < 1, for n species, connectance C and interaction strength σ (May 1972). Food webs follow simple rules of niche (Williams and Martinez 2000).
- **Diversity is a family of means.** Hill's numbers ^qD = (Σᵢ pᵢ^q)^{1/(1−q)} are the effective numbers of species of order q: richness at q = 0, the exponential of Shannon's entropy as q → 1, the inverse of Simpson's index at q = 2 (Hill 1973). Rarefaction and estimators correct for what a sample misses (Chao 1984).
- **Distributions follow climate and history.** Where a species lives is a point process over the land whose intensity depends on climate and terrain; MaxEnt is such a model, a Poisson process fitted by penalised likelihood (Renner and Warton 2013). Island biogeography balances immigration against extinction (MacArthur and Wilson 1967); neutral theory asks what follows when species are ecologically equivalent (Hubbell 2001).
- **An ecosystem is a network of stocks and flows.** Energy enters by photosynthesis and passes up trophic levels, with losses at each (Lindeman 1942); carbon and nitrogen cycle through compartments.

## 2. Scope

| Module | Scope | Status |
|---|---|---|
| `taxonomy` | Individuals named at species, genus and family, a rank possibly unknown; tallies at a rank with the unnamed apart; a species given two genera refused; taxonomic distinctness Δ⁺, Λ⁺ and Δ* (Warwick and Clarke) and the funnel of random draws from a master list | draft (15 checks) |
| `biodiversity` | An assemblage's Hill numbers of orders 0, 1, 2 at a rank, counted and estimated, with its coverage and Chao1 (tyche's `classes`); areas compared at one common coverage, set by the areas large enough; the partition among areas, equally weighted, with its overlaps | draft (18 checks) |
| [`survey`](survey/) | Finite-plot species accumulation, correlated detections, joint recovery of priority lists and robust allocation of plots and repeat visits. The [Dutch dune meadow study](survey/dune.md) compares fixed budgets. | draft (98 checks) |
| `populations` | Stage-classified models from vital rates (Lefkovitch); λ, the stable structure, reproductive values, sensitivities and elasticities to entries and to vital rates (calx's non-negative matrices); life expectancy by stage and R₀; projection with an input and its equilibrium; what a constant input sustains and its exact sensitivities; demographic stochasticity. Logistic, delayed and harvested growth, Fisher–KPP spread: planned | draft (24 checks) |
| [`forest_analysis`](forest/analysis/) | Permanent plot remeasurement, pulse-aware lidar profiles, held-out biomass calibration, stratified estimates with auxiliary maps and small-area estimation | draft (230 checks) |
| [`forest_allometry`](forest/allometry/) | Harvest calibration with site effects, shared uncertainty in stem and stand carbon, repeated inventories, equation mixtures, geographic validation and site-total prediction intervals | draft (118 checks) |
| [`forest_dynamics`](forest/dynamics/) | Competing mortality and removal, repeated DBH estimates, competition, drought memory, carbon in trees, dead wood and products, fire, thinning and recovery under matched scenarios | draft (250 checks) |
| [`flux`](flux/) | Eddy covariance screening, seasonal response models, partial identification of gross fluxes, carbon budgets and blocked validation | draft (124 checks) |
| [`tree_rings`](tree_rings/) | Annual growth, crossdating, signal strength, tree-level recovery, censoring bounds, climate memory and paired scenarios | draft (166 checks) |
| `forest` | A forest as an inventory of trees: allometry as declared schemes (biomass, roots, carbon; height and crown where a scheme states them), with the rank each estimate matched and the range of its source; composition against declared limits by rank; size classes; increments from one inventory; the stock of carbon; the forest's future with exact moments, the planting that holds carbon, and the stage model a forest implies; crowns on a grid, and the canopy the residents of each cell live under | draft (48 checks) |
| [`connectivity`](connectivity/) | Habitat as a network: the integral index and the probability of connectivity with each patch's importance split into intra, flux and connector parts; least-cost distances (morphe's Dijkstra) and circuit theory's effective resistances and current on resistance grids (physis's Kirchhoff networks), first arrivals, route observations and robust corridor choices | draft (782 checks) |
| [`foodweb`](foodweb/) | Feeding paths and diet bounds, resource loss, ecosystem throughflow, recycling, information measures, local community matrices, pulse and press responses, stationary variability and seasonal stability | draft (216 checks) |
| `communities` | [Metapopulation capacity and community dynamics](communities/include/ecology/communities/communities.hpp), interior equilibria and stability bounds | draft (10 checks) |
| `soils` | [Compartmental and microbial soil carbon models](soils/include/ecology/soils/soils.hpp), steady states, transit times and input changes | draft (11 checks) |
| [`occupancy`](occupancy/) | Repeated surveys, transitions between seasons, detection, coefficient uncertainty and conditional site counts | draft (72 checks) |
| [`conservation`](conservation/) | Budgeted portfolio search with required and excluded sites, coverage targets and alternative scenarios | draft (70 checks) |
| [`accounts`](accounts/) | Spatial extent, condition on paired cells, changes in known carbon stocks and physical service delivery to users | draft (74 checks) |
| `behaviour` | Charnov (1976) Marginal Value Theorem optimal patch foraging tangent rule and Maynard Smith & Price (1973) Hawk–Dove ESS with replicator dynamics | draft (C++: `ecology::behaviour`, 6 checks, [ADR 0286](../../development/decisions/0286-developmental-biology-oceanography-geophysics-and-ecology-emergence-modules.md)) |
| [`distributions`](distributions/) | Joint counts, presence and relative intensity, campaign offsets, block uncertainty, buffered validation and inhomogeneous clustering | draft (393 checks) |
| `ecosystems` | Ecosystem services on a grid of land cover, InVEST's four closed-form models (ADR 0109): carbon stored in four pools; habitat quality under threats decaying linearly or exponentially, with the half-saturation curve; the annual water yield by Budyko's curve in Fu's form; soil loss by RUSLE with McCool's L and S. Every coefficient declared by the caller. Planned: primary production from NDVI, nutrient cycles | draft (17 checks) |
| `fisheries` | Schaefer (1954) surplus production ($B_{\text{MSY}} = K/2$, $\mathrm{MSY} = rK/4$, collapse threshold), Beverton–Holt (1957) saturating recruitment, and Ricker (1954) period-doubling route to chaos with Lyapunov exponents | draft (C++: `ecology::fisheries`, 7 checks, [ADR 0286](../../development/decisions/0286-developmental-biology-oceanography-geophysics-and-ecology-emergence-modules.md)) |

### Run the checks

With the Calx, Morphe, Physis, Tyche and Peira submodules present, run these commands from the repository root.

```sh
cmake -S domains/ecology -B build/ecology -DCMAKE_BUILD_TYPE=Release
cmake --build build/ecology --parallel 2
ctest --test-dir build/ecology --output-on-failure
```

The 33 programs exercise 1,976 checks. Use `-R '^check_ecology_survey_'` for the three sampling-design checks. Use `-R '^check_ecology_foodweb_'` for the six food-web programs. Add `-R '^check_ecology_(accounts|occupancy|conservation|flux|tree_rings|distribution.*|forest_.*)$'` to the CTest command to select the sixteen monitoring, forest and planning programs. They need no external datasets.

## 3. Dependencies

| Source | What ecology uses from it |
|---|---|
| geography | Terrain, land cover, remote sensing (NDVI), zonal statistics, regions |
| climate | Climate classes and normals (Köppen–Geiger), and through it meteorology and oceanography |
| evolution | Phylogeny (phylogenetic diversity), population genetics |
| physis | `discretisation` (Kirchhoff networks, for circuits of habitat); later `dynamics`, `chemistry` (reaction–diffusion, for spread), `statistical_mechanics` (birth–death processes) |
| tyche | `classes` (diversity and the number of classes, its decision 0017) and `mixed` (calibrating biomass equations across forest sites) |
| peira | Survey observations, single-season comparisons and survey designs for imperfect detection |
| morphe | `combinatorics` (shortest paths, for patches and least-cost distances) |
| calx | `linalg`, `optimisation`, `quadrature`, random numbers and verification |

Physiology will be declared when `ecosystems` needs photosynthesis, or the metabolic theory of ecology (Brown et al. 2004).

## 4. Used By

The API's `science/ecology.hpp` composes it for any work's engine, and `science.ecology` asks it from Python. The Urban Studio's plug-in *Ecology and life* is its first work ([ADR 0102](../../development/decisions/0102-the-urban-studio.md)): Melbourne's 82,064 trees and New York's 2015 street-tree census through the data library's `urban_forest.py`. The Earth Atlas's vegetation and Köppen–Geiger classes could supply additional predictors for `distributions` and `ecosystems`.

## 5. Open Questions

- Whether ecology should stand on climate, which makes it the highest domain in the order (height 5, through air–sea), or on meteorology and oceanography directly until climate's bridge is complete. Climate's classes are needed early, so climate is declared.
- Microbial communities: microbiology's `communities`, or here once ecology declares microbiology.
- Eco-evolutionary dynamics, where ecological and evolutionary time meet: a module here, since ecology already stands on evolution.
- GBIF's occurrences carry CC0, CC BY or CC BY-NC record by record; the data library must keep each record's licence.
- Urban questions compose ecology with urban science through the API, since ecology stands above it in the order; a bridge of urban ecology would hold what is neither's, when such content appears.
- An allometry for southern trees (eucalypts, planes and elms by equations fitted to them), as a second declared scheme beside Jenkins et al.'s.
- Calibrating city-specific growth and mortality from revisits, with pruning, street reconstruction and removals recorded separately.

## 6. References

- Begon, M. and Townsend, C. R. (2021), *Ecology: From Individuals to Ecosystems*, 5th ed., Wiley.
- Kot, M. (2001), *Elements of Mathematical Ecology*, Cambridge University Press.
- May, R. M. (1973), *Stability and Complexity in Model Ecosystems*, Princeton University Press.
- Caswell, H. (2001), *Matrix Population Models*, 2nd ed., Sinauer.
- Hofbauer, J. and Sigmund, K. (1998), *Evolutionary Games and Population Dynamics*, Cambridge University Press.
- May, R. M. (1972), Will a large complex system be stable?, *Nature* 238, 413–414.
- Williams, R. J. and Martinez, N. D. (2000), Simple rules yield complex food webs, *Nature* 404, 180–183.
- Hill, M. O. (1973), Diversity and evenness: a unifying notation and its consequences, *Ecology* 54, 427–432.
- Chao, A. (1984), Nonparametric estimation of the number of classes in a population, *Scandinavian Journal of Statistics* 11, 265–270.
- MacArthur, R. H. and Wilson, E. O. (1967), *The Theory of Island Biogeography*, Princeton University Press.
- Hubbell, S. P. (2001), *The Unified Neutral Theory of Biodiversity and Biogeography*, Princeton University Press.
- Phillips, S. J., Anderson, R. P. and Schapire, R. E. (2006), Maximum entropy modeling of species geographic distributions, *Ecological Modelling* 190, 231–259.
- Renner, I. W. and Warton, D. I. (2013), Equivalence of MAXENT and Poisson point process models for species distribution modeling in ecology, *Biometrics* 69, 274–281.
- Lindeman, R. L. (1942), The trophic-dynamic aspect of ecology, *Ecology* 23, 399–417.
- Charnov, E. L. (1976), Optimal foraging, the marginal value theorem, *Theoretical Population Biology* 9, 129–136.
- Schaefer, M. B. (1954), Some aspects of the dynamics of populations important to the management of the commercial marine fisheries, *Bulletin of the Inter-American Tropical Tuna Commission* 1, 27–56.
- Beverton, R. J. H. and Holt, S. J. (1957), *On the Dynamics of Exploited Fish Populations*, Fishery Investigations, Series II, 19, HMSO.
- Ricker, W. E. (1954), Stock and recruitment, *Journal of the Fisheries Research Board of Canada* 11, 559–623.
- Brown, J. H., Gillooly, J. F., Allen, A. P., Savage, V. M. and West, G. B. (2004), Toward a metabolic theory of ecology, *Ecology* 85, 1771–1789.
- The sources of the written modules (Jenkins et al. 2003, Santamour 1990, Clarke and Warwick 1998, Chao and Jost 2012, Jost 2007, Usher 1966, McRae 2006, Saura and Rubio 2010 and others) are in the theory note's §9.
