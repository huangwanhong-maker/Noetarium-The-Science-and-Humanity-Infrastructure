# Models of the Dynamics of Nature: Forests, Climate, Atmospheric Chemistry, Animals, Soils and Water, and What Records Identify. A Survey

*A survey of the models by which the sciences describe the dynamics of nature, field by field. It covers forests and vegetation; climate; atmospheric chemistry and air quality; animals, populations and communities; and biogeochemistry, soils, water and aquatic ecosystems. A sixth part treats the empirical counterpart: what a record of a natural system identifies of its dynamics and of the coupling among its parts. For each family of models the survey states what is known, where the models disagree, and which small cases have exact answers. It also says what the infrastructure holds and lacks, and what the field itself has not settled.*

Status: `draft` (a survey for design, 2026-12-04). Activity: research, in service of use. It serves the idea `development/ideas/2026-12-04-nature-from-reconstructed-trajectories.md` and [ADR 0212](../../../development/decisions/0212-substructures-and-influence.md) (substructures and influence). It also serves the session of the infrastructure that holds the work on ecosystems, to which this survey is offered as a check.

## 0. Scope, Method and Markers

### 0.1 The Question

On 2026-12-04 the author asked for ecosystem models of nature: "forest, planet, animals, geography, chemistry, atmosphere, climate". The first stage would consider each separately; a later survey would cover their integrative analysis and its use in urban design and policy. Since another session holds the implementation of ecological analysis, the author then narrowed the request for this session:

> "And please check insufficiency, survey comprehensively (parallelly) in the models of various nature ecosystem's dynamics. Especially forest, climate, atomosphere chemistry, etc. They are important for our subsequent research, merci."
>
> "check and survey only. As another session are mainly responsible for the ecoanalysis tasks."

The survey therefore builds no model of nature. It records two kinds of insufficiency:

- **in the field:** what the models of each science do not yet settle;
- **in the infrastructure:** what it holds and lacks for each family of models.

The author's own insight, that nature be read from reconstructed trajectories and its coupling as a combinatorial problem among substructures, is surveyed in Part 6. The general method built from it is kinesis's `substructure` (ADR 0212).

### 0.2 How the Survey Was Made

Six surveys were written in parallel from the literature on 2026-12-04, each by a separate agent to one brief. They are kept whole as Parts 1 to 6:

- **Part 1, forests and vegetation:** gap models, size-structured cohorts, global vegetation models, stands, landscapes and disturbance (fire, wind, insects), drought and plant hydraulics, leaf physiology, traits, succession, forests and climate, remote sensing, assimilation, urban trees, and open records.
- **Part 2, climate:** energy balance and simple climate models, carbon boxes, ocean boxes and the overturning, ENSO, stochastic models of variability, sea ice, ice sheets, glacial cycles, models of intermediate complexity, CMIP, climate sensitivity, tipping elements, emulators, downscaling and extremes, the urban heat island and thermal comfort, and observational records.
- **Part 3, atmospheric chemistry and air quality:** the gas-phase box and its mechanisms, stiff solvers, photolysis, the stratosphere, OH and methane, aerosol microphysics and secondary organic aerosol, inorganic thermodynamics, deposition, transport models, urban dispersion and street canyons, source apportionment, emissions, observations and assimilation, health burdens, and the coupling of chemistry to vegetation and climate.
- **Part 4, animals, populations and communities:** single populations and their fitting, communities and food webs, space and invasion, individual-based models, movement, species distributions and occupancy, macroecology, biodiversity scenarios, wildlife disease, fisheries, eco-evolutionary dynamics, early warning and forecasting, and animals in cities.
- **Part 5, biogeochemistry, soils, water and aquatic ecosystems:** soil carbon and nitrogen, the global carbon budget, land-surface models, evapotranspiration, catchments, routing and groundwater, snow and glaciers, erosion and landscape evolution, wetlands and methane, lakes, marine ecosystems, the carbonate system, coasts and blue carbon, urban water, and open records.
- **Part 6, reconstruction and coupling:** delay embedding and its hypotheses, event series, empirical dynamic modelling, convergent cross mapping, transfer entropy and its multivariate forms, causal discovery, partitions of a reconstructed state space, combinatorial search over structures, topological methods, surrogate nulls, guarantees, scaling, reference software, applications, corrections to the idea record, and test cases.

**The common structure.** Every part follows one structure:

- numbered sections with declarative headings, each holding a takeaway, cited findings, inferences and gaps;
- four closing sections: insufficiency in the infrastructure (what exists, with its path; what is missing; priority; where it belongs), test cases and small records, interfaces to other systems, and insufficiency in the field.

The agents read the infrastructure's code to say what it holds, and changed nothing. This front matter (§0 and §1) was written after the six parts, from them. Where §1 states a number, the part and section it comes from are named, and the citation is there.

### 0.3 Markers

Every bibliographic record in the parts carries one marker:

- **[V]** verified in the session against a primary record: the Crossref REST API or the DOI resolver for works with a DOI; the publisher's page, arXiv or the software's own repository and licence otherwise;
- **[S]** confirmed only from a secondary source;
- **[M]** from memory and unverified (no DOI is given for these).

After a claim, a code says how the claim itself was obtained:

- **{txt}** read in the full text in the session;
- **{abs}** read in the abstract;
- **{mem}** from memory.

A formula written from memory is flagged "(eq. M)". A statement derived in a part is marked "derived here". **[V] attests the bibliographic record, not every figure quoted from it.** A figure marked {mem} should be checked before it is relied on.

| Part | Words | [V] | [S] | [M] |
|---|---|---|---|---|
| 1. Forests and vegetation | about 16,100 | about 222 | 0 | 17 |
| 2. Climate | about 19,500 | about 275 (245 DOIs) | 3 | 1, with about 27 claims {mem} |
| 3. Atmospheric chemistry | about 22,300 | about 243 | 4 | 24, with 72 claims {mem} |
| 4. Animals and communities | about 16,000 | about 327 | 13 | 51 |
| 5. Soils, water, oceans | about 21,000 | about 296 (256 DOIs) | 1 | 42 |
| 6. Reconstruction and coupling | about 16,400 | about 229 | 0 | 4 |

The counts are the agents' own, by a search of each file; they include repeated citations of one record.

### 0.4 What the Survey Does Not Do

- **No models built, no data fetched.** The survey implements no model of nature and fetches no data.
- **Recommendations, not decisions.** Where a part proposes a place for something (a module, a foundation, a new domain), it is a recommendation. A new domain, or a change to the order of domains, needs the author's agreement (CLAUDE.md §6.5). §1.10 lists the decisions that are the author's.
- **No reading of licences.** Licences are reported as the agents found them. Some are marked as recalled and unchecked; check those before use.
- **The integrative stage is not surveyed.** The second stage the author named (integration across the systems, and its use in urban design and policy) is not this survey. §1.9 records only the interfaces each part found.

## 1. What the Six Parts Say Together

### 1.1 The Models of Nature Are of a Few Mathematical Kinds

Across five sciences the same few structures recur:

- **Linear compartment systems.** Examples:
  - soil carbon in RothC, Yasso and CENTURY (Part 5 §1);
  - carbon-cycle boxes and impulse responses (Part 2 §3; Part 5 §3);
  - stage-structured populations (Part 4 §§1–3).

  Their steady states, transit times and ages have closed forms as phase-type laws (Part 5 §1).
- **Stiff networks of mass action.** Examples:
  - gas-phase chemistry, its every model the same system with a different mechanism (Part 3 §§1–3);
  - nutrient–plankton models (Part 5 §13);
  - wildlife disease compartments (Part 4 §17).
- **Balance laws and transport on graphs and grids:**
  - river routing as a kinematic or diffusive wave, groundwater as Darcy's law (Part 5 §7);
  - fire spread as a minimum travel time (Part 1 §6);
  - invasion as reaction–diffusion or integrodifference (Part 4 §10).
- **Densities structured by size or age:**
  - forest cohorts with patch ages, after the ecosystem demography and perfect-plasticity models (Part 1 §2);
  - integral projection models and age-structured fish stocks (Part 4 §§3, 18).
- **Individual-based models:** gap models of forests (Part 1 §1); animals and their movement (Part 4 §§11–12).
- **Energy balances:**
  - the climate's two-layer model (Part 2 §1);
  - the surface energy balance and Penman–Monteith (Part 5 §5);
  - the urban canopy (Part 2 §16).
- **Low-order bifurcation models:**
  - the overturning fold (Part 2 §4);
  - sea ice (Part 2 §7);
  - lakes after Carpenter (Part 5 §12);
  - ENSO oscillators (Part 2 §5).

*Inference.* The infrastructure already holds general machinery for most of these kinds:

| Machinery | Holder |
|---|---|
| reaction networks, master equations, transport on graphs | physis's `chemistry` and `continuum` |
| balance laws, Markov densities, critical transitions | kinesis's `balance`, `densities` and `transitions` |
| non-negative matrices | calx |
| imperfect detection | peira |
| agents | nomos |

What it lacks is mostly specific solvers and the content of each science (§1.10).

### 1.2 Every Science Has Small Cases with Exact Answers

Each part found models whose answers are known in closed form. They are the infrastructure's natural checks:

- **Climate (Part 2 §1).** The two-layer energy balance model has τ_f = 3.88 yr, τ_s = 241.6 yr, ECS 3.27 K and TCR 2.014 K. A Gregory regression on its own output, at efficacy 1.28, underestimates the equilibrium warming by 7% (6.10 against 6.55 K). Halfar's and Bueler's solutions test ice-sheet codes (Part 2 §8).
- **Atmospheric chemistry (Part 3 §1).** Chapman's ozone, the photostationary state and the methane–CO–OH box, whose exact feedback factor is derived there. The volatility basis set's root condition and ammonium nitrate's equilibrium.
- **Soils (Part 5 §1).** Steady states, transit times and ages of the compartment models. The microbial steady state mK/(εV − m) is independent of input, derived there.
- **Populations and communities (Part 4):**
  - Levins's p* = 1 − e/c;
  - metapopulation capacity as a Perron root;
  - May's and Allesina and Tang's stability bounds;
  - Fisher's speed and integrodifference spread speeds;
  - Schaefer's MSY = rK/4;
  - the final size of an SIR epidemic.
- **Forests (Part 1 §2).** The stationary size densities (exponential or power law) and exponential patch ages of the cohort models under perfect plasticity. The forest module's stage matrix is a special case of them.
- **Lakes (Part 5 §12).** Carpenter's phosphorus model, with its folds.
- **Cities (Part 2 §§16–17).** Exact sky view factors and heat-island values from the street geometry the infrastructure already holds.

### 1.3 Where Models Disagree, the Disagreement Is in Their Structure

The largest spreads come from structure, not from parameters:

- **Vegetation (Part 1 §3).** Global vegetation models disagree most through how long carbon stays in vegetation, set by mortality and disturbance. Their leaf physiology is standard.
- **Atmospheric chemistry (Part 3 §2).** The chemical mechanism, more than the solver, drives the disagreement among box models.
- **Oceans (Part 5 §13).** Marine ecosystem models disagree on the sign of projected low-latitude productivity, from −25% to +40%.
- **Soils (Part 5 §1).** Projections of soil carbon disagree by more than the change itself, and microbial models change the qualitative behaviour.
- **Climate (Part 2 §12).** Climate sensitivity depends on the pattern of warming, which biases estimates from the historical record. The likely range is still about 2.5–4 K, and AR6's very likely range is 2–5 K.
- **Health (Part 3 §15).** The choice of concentration–response function changes the global burden of air pollution by a factor of two (4.0 against 8.9 million deaths).

*Inference.* A single model's answer understates what is known to be unknown. Part 3 recommends that the concentration–response functions be kept as a credal library, as ADR 0149 keeps the damage functions of floods. The same form fits each of the following, with an answer given as a range over the declared models:

- soil carbon models;
- chemical mechanisms;
- marine ecosystem models;
- tree mortality laws.

### 1.4 Simple Baselines Beat Complex Models More Often Than Expected

- Land-surface models lose to simple empirical regressions on the same forcing, for sensible heat above all (PLUMBER; Part 5 §4).
- On gauged catchments a long short-term memory network beats conceptual models, but it does not conserve mass and extrapolates poorly to climates outside its training (Part 5 §6).
- On short population series the random walk forecasts best (Ward et al. 2014; Part 4 §20).
- Once internal variability is counted, plain pattern scaling beats deep-learning climate emulators on ClimateBench (Part 2 §14).
- The simplest urban surface schemes do as well as the most complex (Urban-PLUMBER; Part 2 §16).

*Inference.* Every model of nature in the infrastructure should be held to a declared naive baseline, as kinesis already holds learned laws (its decision 0009).

### 1.5 Observation Is the Binding Constraint

- **Populations.** Ignoring observation error manufactures density dependence (Knape and de Valpine 2012; Part 4 §4). Population models need fitting in state space, not least squares.
- **Species distributions.** A presence-only distribution model, MaxEnt included, is an inhomogeneous Poisson process. It identifies relative intensity only, and sampling bias looks like habitat preference unless it is modelled (Part 4 §13).
- **Evapotranspiration.** The 10–30% that eddy covariance fails to close in the energy balance biases every evaluation against flux towers (Part 5 §5).
- **Inferred quantities.** The troposphere's OH is inferred, not observed (Part 3 §6). Methane estimated from sources exceeds methane inferred from the atmosphere by about 100 Tg a year, 669 against 575 (Part 5 §11).
- **Satellites.** Retrievals of NO₂ depend on assumed profiles (Part 3 §14), and biomass maps saturate in the densest forests (Part 1 §13).
- **Occurrence records** are biased in space, time and taxon (Part 4, insufficiency in the field).

*Inference.* The mechanisms of observation (peira's subject) and fitting in state space (which tyche lacks; §1.10) matter more for these sciences than further process detail.

### 1.6 Detection from Records Works in a Narrow Range

- **Early warnings.** Early warning signals caught true change in only 9–13% of 126 field series, with more false positives than true ones (Burthe et al. 2016; Part 4 §20). They are reliable only for slow bifurcation tipping (Part 2 §13).
- **Embedding.** Delay embedding gives a chart only up to a diffeomorphism. Under stochastic forcing that chart depends on the noise's realisation (Stark et al. 2003), so pooling across sites assumes their dynamics interchangeable (Part 6 §1).
- **Convergent cross mapping (Part 6 §4).**
  - It fails under synchrony, shared seasonality, a fixed embedding and indirect links.
  - At best it recovers the transitive closure of the interaction graph.
  - On ecological test systems linear Granger causality does about as well.
- **Transfer entropy.** It is a log-likelihood ratio (Barnett and Bossomaier 2012), so a held-out, smoothed transfer entropy is a sound objective, while the plug-in always prefers the finest partition (Part 6 §5).
- **Selection.** Partitions chosen by in-sample scores overfit. Molecular dynamics fixed this with cross-validated variational scores (McGibbon and Pande 2015), and coupling detection has not followed (Part 6 §§8, 10).
- **Seasonal nulls.** A null by whole seasons cannot give a p-value below about one over the number of seasons: 0.033 on thirty years (Part 6 §12).

*Inference.* The field can say whether a record shows nonlinearity and a coarse, predictive coupling. It cannot yet say, with finite-sample guarantees, which direct, signed couplings a short natural record identifies (Part 6 §20). kinesis's `substructure` was revised by Part 6 the same day: a seasonal null now uses every shift it may draw when they are few, and "not detected" needs the test's power (ADR 0212).

### 1.7 Cities Are Where the Models Are Weakest, and Where the Infrastructure Can Add Most

In every part the urban models are the least developed:

- **Urban forests are counted statically** (i-Tree), and street trees grow fast and die young. Cooling depends non-linearly on canopy cover, with about 40% at block scale marking the change. Most planted species are already outside their climatic range (Esperon-Rodriguez et al. 2022). The evidence for benefits to air quality and greenhouse gases is weak (Part 1 §15).
- **Urban climate models** have improved little in longwave radiation and momentum in a decade (Part 2 §16).
- **In a street canyon, chemistry and ventilation compete,** at a Damköhler number of about 2–4 derived in Part 3 §11. Street models are validated mostly in European canyons of moderate aspect ratio.
- **Urban hydrology is data-poor** (Part 5 §16). The Storm Water Management Model (SWMM) is calibrated catchment by catchment and seldom validated.
- **Urban animals are modelled with general tools.** Pollination and mortality on roads and glass are missing (Part 4 §21).

*Inference.* The infrastructure holds what most urban models lack: the geometry of streets and buildings.

- **Exact values.** Urban science's `section` and architecture's `environment` give exact sky view factors, aspect ratios and sun on faces.
- **A design objective.** A street-canyon box fed by `section` could be an objective of the design loop that already exists (ADR 0089; Part 3 §11).

This is where a contribution distinct from the large existing models lies.

### 1.8 Reference Software Is Largely Copyleft or Non-Commercial

An MIT library must write its own code from the papers, and may use these packages only to generate reference values:

| Family | Software or data | Terms (as the parts found them) |
|---|---|---|
| Vegetation and forests (Part 1) | LPJmL, `plant`, `phenor`; iLand; ELMFIRE | AGPL-3; GPL-3; Commons Clause |
| Vegetation and forests (Part 1) | JULES, ORCHIDEE | recalled, unchecked [M] |
| Atmospheric chemistry (Part 3) | KPP, PALM; ADMS-Urban, OSPM; EPA PMF | GPL-3; licensed products; closed |
| Atmospheric chemistry (Part 3) | ISORROPIA, MCM | unverified |
| Reconstruction and coupling (Part 6) | Tigramite; cppEDM and pyEDM | GPL-3; non-commercial |
| Permissive references | GEOS-Chem, CMAQ (MIT); MICM (Apache-2.0); CAMP (MIT); MODFLOW and SWMM (public domain) | open to read and test against |
| Data on request or restricted | TRY's restricted data, ICP Forests, most ForestGEO plots; GRDC streamflow (no redistribution); HWSD v2 (non-commercial, recalled) | in the cache only, never committed fixtures |
| Data with terms per record | eBird (non-commercial); GBIF downloads (may hold CC BY-NC records); BioTIME and Movebank (terms per study) | filter by licence before use |
| Data with no licence found | COMPADRE and COMADRE; GPDD and LPI terms unverified | check before use |

### 1.9 The Systems Couple Mostly One Way, and the Interfaces Are Drawn More Often Than Built

Each part's interfaces name what one family of models takes from another and gives back. Read together, they form a graph of couplings among the systems of nature. That graph is the object of the author's later research on integration, and of the coupling searched by kinesis's `substructure`.

| From → to | What passes (the parts' interface tables) |
|---|---|
| Climate → forests, soils, animals, water | temperature, precipitation, radiation, CO₂, seasons; pattern-scaled fields with variability (Part 2) |
| Forests → atmosphere | albedo and roughness, evapotranspiration, biogenic volatile emissions (isoprene, monoterpenes) (Parts 1 §12, 3 §16) |
| Atmosphere → forests | ozone dose through stomatal conductance, nitrogen deposition, diffuse light (Parts 1, 3 §16) |
| Forests → soils | litter by quality (Part 5 §1) |
| Soils → atmosphere, water | CO₂ efflux, N₂O, CH₄; leached nitrate (Part 5 §§1–2) |
| Water → forests, soils | soil water potential (plant hydraulics), water table (peat, methane) (Parts 1 §8, 5 §11) |
| Land → lakes, coasts, ocean | nutrient and sediment loads, discharge (Part 5 §§12, 15) |
| Ocean → climate | heat uptake, CO₂ and O₂ fluxes through the carbonate system (Parts 2 §3, 5 §14) |
| Habitat, climate → animals | habitat fields, temperature (metabolic rates, vectors), nutrient supply (Part 4) |
| Animals → plants | pollination, grazing, seed dispersal (Part 4 §21) |
| Cities → all | heat, emissions, impervious surfaces, barriers, light and glass (Parts 1 §15, 2 §16, 3 §11, 4 §21, 5 §16) |

In the field the couplings are mostly one way (Part 5, insufficiency in the field):

- catchment models do not feed land-surface models;
- groundwater rarely feeds back to the atmosphere;
- lakes are absent from most climate models;
- urban drainage is separate from the rivers downstream.

A part's interface table says what a composition must supply and receive. Part 5 adds one rule: most of these models carry state between calls and need a long spin-up, so a composition must carry their state from one turn to the next (kybernesis's wires, or the API's sessions).

### 1.10 Insufficiency in the Infrastructure, Across the Parts

The parts' tables give paths and priorities; here they are grouped by layer.

#### Foundations

| Library | What the parts found missing |
|---|---|
| **calx** | a sparse LU reusing its symbolic factorisation; Rosenbrock methods with error control and variable-order BDF, with the climate domain's ROS2 moved down (Part 3); a solver of delay differential equations (Part 4); reverse-mode automatic differentiation, needed for Laplace approximations and large assessments (Part 4; the infrastructure's Open Decision 4); general non-symmetric eigenvalues (Part 4, to be checked against physis); an exact k-d tree with exclusion windows (Part 6) |
| **physis** | `radiation` (Planck, grey and band transfer, radiative–convective equilibrium, canopy and urban longwave exchange; Parts 1, 2, 3); a mechanism language with typed rate laws (Arrhenius, Troe, photolysis as input) and the analytic sparse Jacobian, read in BNF on morphe (Part 3); Saint-Venant on channel networks and Richards' equation (Part 5); Glen's law and the shallow-ice approximation (Part 2); population balances of aerosols (Part 3); Penman–Monteith and canopy transfer (Part 1); plume kernels (Part 3) |
| **tyche** | a general state-space module (Kalman filter and smoother, particle filter, iterated filtering, the Laplace approximation, emission families beyond the Gaussian; Part 4); extreme values (GEV and GPD, non-stationary, return levels; Part 2); estimators of mutual information for continuous states (KSG, Frenzel–Pompe; Part 6); the inhomogeneous Poisson likelihood and MaxEnt's features (Part 4); positive matrix factorisation (Part 3); hydrological skill scores (NSE, KGE; Part 5); the ensemble Kalman filter (Parts 1, 3); twin surrogates and shift nulls shared across libraries (Part 6) |
| **kinesis** | linear compartment systems with transit times and ages as phase-type laws (Part 5); integrodifference and delay equations (Part 4); one owner for reconstruction, with simplex projection, S-maps and Jacobian fields stated with their chart (Part 6); catalogue entries (Lorenz-84 and -96, the Eisenman–Wettlaufer column, the recharge oscillator, Saltzman–Maasch, Imbrie and Imbrie; Part 2); in `substructure`, joint sources, conditions found by search, a continuous-state estimator, a null of the whole search, pooling as a stated assumption (Part 6) |
| **peira** | dynamic and multi-species occupancy, Cormack–Jolly–Seber, spatial capture–recapture (Part 4); Granger tests and PCMCI-type condition selection (Part 6) |

#### Domains

| Domain | What the parts found missing |
|---|---|
| **ecology** | the planned `communities` (generalised Lotka–Volterra, consumer–resource, allometric food webs), `metapopulations`, integral projection models, size-structured cohorts, a gap model, `fisheries`, `disease`, `distributions`, `behaviour`, pollination in `ecosystems`, i-Tree's services with Chave's allometry, phenology, MEGAN's emissions (Parts 1, 4) |
| **physiology** | the planned `plants`: photosynthesis (FvCB, C₄), stomatal laws, the P-model, plant hydraulics on physis's conduits (Part 1) |
| **meteorology** | the planned `chemistry` (species, rate data, mechanisms, the box, the stratosphere, methane) and `boundary_layer` (Part 3) |
| **oceanography** | the planned `seawater` (TEOS-10) and `biogeochemistry` (the carbonate system, NPZD) (Parts 2, 5) |
| **climate** | the two-layer model with Geoffroy's analytic responses and a sourced parameter distribution; tipping thresholds as versioned, sourced data; orbital forcing (DE440 covers only 1849–2150); Joos's impulse response and carbon boxes as modules; variability; pattern scaling (Part 2) |
| **civil engineering** | the planned `drainage` (SWMM) (Part 5) |
| **urban science** | the urban energy balance, mean radiant temperature, UTCI and PET, local climate zones (Part 2) |
| **geography** | D8, flow accumulation and the χ transform in C++, not only provisional JavaScript (Part 5) |

#### Domains Proposed (the Author's Decision)

| Proposal | Part | Why |
|---|---|---|
| `hydrology`, a bridge at height 3 over geography and meteorology (catchments, columns, evaporation, routing, groundwater, snow and glaciers) | 5 | Catchments, rivers and aquifers are objects named by no domain. The urban-water compositions of ADR 0201 and 0203 have no runoff model beneath them, and disaster risk reads flood maps it cannot make |
| `air-quality`, a bridge at height 3 over meteorology, urban science, demography and industrial ecology | 3 | The street canyon needs both the city's geometry and the atmosphere's chemistry, and urban science (height 1) cannot stand on meteorology (height 2). The bridge would also hold exposure, burden and source apportionment |
| `soils`, a field at height 0, or a module of ecology | 5 | Soil carbon and nitrogen serve agriculture, ecology and climate alike |
| `coasts`, a bridge over geography, oceanography and ecology | 5 | Already named by geography's README |
| `cryosphere` | 2 | Already planned (README priority 3.4) |
| A fire module, in disaster risk or meteorology | 1 | Rothermel's spread on eikon's fast marching or morphe's shortest paths |

#### The Data Library

It holds no records of:

- **ecological populations:** Portal (CC0), RAM Legacy (CC BY 4.0), BioTIME, GBIF filtered by licence, Movebank;
- **forests:** BCI, BAAD, FLUXNET, FIA, Global Forest Change, GEDI L4B, CCI Biomass;
- **streamflow, soils or ocean chemistry:** CAMELS and Caravan, USGS NWIS, SoilGrids, GLODAP, SOCAT, the Global Carbon Budget;
- **air quality:** EEA, CAMS EAC4, TROPOMI, AQS;
- **climate records:** HadCRUT5, GISTEMP, Berkeley Earth, CERES EBAF, Mauna Loa, CMIP6, LR04, EPICA, ClimateBench, the global map of local climate zones.

Parts 1, 2 and 5 each judge the small records first.

#### Duplication Against "Reuse Before Writing"

Found by the parts in other sessions' work, and reported, not changed:

- **klimax.** It writes its own FFT, linear solver and random numbers, and its delay embedding duplicates ploke's (Part 6 §18).
- **ADR 0195's climate modules.** `geochem_sphere` and `landscape` carry their own random generators, a Rosenbrock integrator, a spherical Laplacian and continuation of folds and Hopf points, all of which the foundations hold (Parts 2, 5).
- **The climate domain's README** lists 3 of its 11 C++ modules.
- **Speculative modules.** Part 2 recommends grading `landscape`, `geochem_sphere` and `renormalization` as speculative constructions with no validation against records, and moving the general operator in `geochem_sphere` to physis.

### 1.11 Insufficiency in the Field, Across the Parts

Read together, the parts' lists of what the field has not settled share five themes:

1. **The least mechanistic processes decide the answers.**
   - In forests, mortality and establishment: a fitted rate and a filtered constant (Part 1).
   - In soils, microbial control of decomposition (Part 5).
   - In atmospheric chemistry, secondary organic aerosol and the recycling of OH (Part 3).
   - In fisheries and disease, natural mortality and transmission (Part 4).
   - In ice sheets, basal and calving processes (Part 2).
2. **Thresholds rest on judgement.**
   - No tipping element has a threshold derived from first principles with a quantified probability, and cascade models rely on elicited interactions (Part 2 §13).
   - A particular lake's threshold cannot be predicted reliably from data (Part 5 §12).
   - Early warnings fail often in the field (Parts 2, 4, 6).
3. **Validation is in space more than in time.**
   - Species distribution and pressure–response models are validated mostly in space, and forecasts of change are seldom tested (Part 4).
   - Glacial-cycle models are not told apart by the record (Part 2).
   - Bias adjustment can improve projections' looks without their correctness (Part 2 §15).
4. **Benchmarks are uneven.**
   - Hydrology has large-sample benchmarks (CAMELS, KGE), land surfaces PLUMBER and ILAMB, and the carbonate system intercomparisons.
   - Soil carbon, lakes, methane, urban drainage and forest demography have none of comparable reach (Parts 1 §14, 5).
   - Natural benchmarks of known coupling are few and short (Part 6 §19).
5. **Finite records, asymptotic theory.** Convergence of cross mapping, the bias of nearest-neighbour estimators under dependence, the power of causal-discovery tests and the inflation from searching over symbolisations have no finite-sample guarantees at the lengths of ecological records (Part 6 §20).

### 1.12 An Order Suggested to the Session That Holds the Ecosystem Work

The survey recommends, and decides nothing. Each item cites its part.

- **First: cheap, exactly checkable, widely used.**
  - The exact small models of §1.2 as modules with closed-form checks: the two-layer energy balance; RothC and Yasso on a compartment object in kinesis; Levins and metapopulation capacity; generalised Lotka–Volterra; Carpenter's lake; Chapman and the methane box.
  - tyche's state-space module, the Kalman filter first, and its extreme values.
  - calx's Rosenbrock methods, moved down from the climate domain.
  - physis's mechanism language.
  - A naive baseline beside every model (§1.4).
  - The small records named in §1.10.
- **Next: what connects to the city.**
  - A catchment model and SWMM's drainage, after the author decides on hydrology.
  - The carbonate system.
  - Integral projection models and street-tree demography from remeasured inventories.
  - The urban energy balance with mean radiant temperature on the existing geometry.
  - The street-canyon box as a design objective, after the author decides on air quality.
- **Later: large and well served elsewhere.**
  - Global vegetation models, chemical transport models and ice sheets. Composition with open models (GEOS-Chem and CMAQ, for instance) through files at a work's edge; Part 3 recommends not writing a three-dimensional transport model at all.

### 1.13 Corrections to the Idea Record

Part 6 checked the sixteen references of the idea `2026-12-04-nature-from-reconstructed-trajectories.md` and found them correct. It also corrected four of its claims:

- the similarity of Jacobians across charts holds at fixed points only;
- the bound on identifiable cells is for one partition, not a search over many;
- pruning on the lattice of partitions runs from fine to coarse, not from coarse to fine;
- the counts of hypotheses omitted lags, self-couplings and the choice of partition.

The corrections are written into the idea record, and two of them into kinesis's `substructure` (ADR 0212).


## Part 1. Forests and Vegetation Dynamics

*Remark.* Every bibliographic record below carries a verification marker. [V] means the record (authors, year, title, venue, volume and pages, and the DOI where one is given) was checked in this session against Crossref's REST API or the DOI resolver; for software, the repository's own page and stated licence were read on GitHub or on the provider's site. [S] means the record was confirmed only from a secondary source (a review, a manual or a provider page citing it). [M] means the record is given from memory and was not verified; such records carry no DOI. The marker attests the record, not the claim. After each claim a content code states how the claim itself is known: {txt} read in full text this session, {abs} from the abstract or the provider's description, {mem} from memory. Formulas written from memory are flagged "(eq. M)"; they are standard and widely reproduced, but each should be checked against its source before it is coded. Inferences marked "derived here" are this survey's own. The survey reads the infrastructure as of 2026-12-04: the ecology domain (`domains/ecology`, 144 checks, ADR 0101 and ADR 0109), the planned physiology domain (`domains/physiology`, whose `plants` module names Farquhar–von Caemmerer–Berry and stomatal conductance as planned), the meteorology domain's fire weather index (`domains/meteorology/js/fireweather.js`), and the foundations kinesis, tyche, peira, heuresis, eikon, physis and calx where they bear on vegetation.

#### 1. Individual-Tree Gap Models Reduce Succession to Birth, Growth and Death of Trees on Small Patches, and Their Core Is a Handful of Equations

##### Takeaway

The gap model is the oldest and most widely reused model of forest dynamics. It follows every tree on a set of independent patches the size of the crown of one large tree, and advances each tree each year by a growth equation, a mortality law and a recruitment rule, each modified by light, temperature, drought and soil. JABOWA (1972) fixed the template; FORET and ForClim adapted it to new regions, SORTIE made it spatially explicit and field-parameterised, and iLand and 4C replaced its growth equation by process-based production. The family's structure is small enough to state exactly and to implement in a few hundred lines; its weakness is not the code but the parameters, above all regeneration and mortality.

##### Cited Findings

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

##### Inferences

- **The gap model fits the infrastructure's foundations closely** (derived here). A gap model is a piecewise-deterministic Markov process on the state "list of trees on each patch". Growth is deterministic between annual events; death and recruitment are jumps with rates that depend on the state. physis's anchored jump and piecewise-deterministic processes (its decision 0018) and nomos's agent schedules (its decision 0004) already hold the machinery; calx's random streams and heuresis's keyed draws make runs reproducible by identity.
- **The ecology domain's `forest` module is the natural home** of a module `forest/gaps` (derived here). It already holds an inventory of individual trees with taxa, diameters and declared allometry. What it lacks is any growth law conditioned on environment, any mortality law beyond a declared hazard, and any recruitment.
- **Order** (derived here):
  1. JABOWA's three equations as a pure, declared-parameter module, with closed-form checks (below, in "Test Cases").
  2. ForClim's drought index and degree days, with a soil-water bucket (hydrology, or provisionally ecology).
  3. SORTIE-style spatial light, on eikon's grids or physis's geometry.
  4. iLand-style production, after physiology (Section 9).

##### Gaps

- **Shugart and West 1977.** The FORET record could not be found in Crossref; it is given from memory.
- **SORTIE-ND's code and licence** were not verified this session; the C++ successor of SORTIE is known to be distributed from its project site [M].
- **ForClim's code** is not openly distributed as far as could be determined [M].
- **4C's licence** was not verified, although its code is said to be released with the 2020 paper [M].
- **Regeneration and mortality.** In the field, the absence of process-based regeneration and mortality is the family's central weakness (Bugmann and Seidl 2022). Patch independence also excludes spatial seed limitation and contagious disturbance unless the model is made spatial, as in SORTIE and iLand.

#### 2. Size-Structured Cohort Models Replace Individuals by a Density in Size and Patch Age, and the Perfect Plasticity Approximation Makes It Tractable

##### Takeaway

Following every tree is too costly at the scale of a continent. The Ecosystem Demography model (ED) showed that the mean behaviour of a stochastic gap model is approximated by two first-order partial differential equations: one for the density of trees in size within a patch, one for the density of patches in age since disturbance. ED2 added sub-daily biophysics; FATES carried ED into the land models of two Earth system models. The perfect plasticity approximation (PPA) gives the same family a closed canopy: trees above a height Z* are in the sun, those below in the shade. The forest's dynamics then reduce to a few parameters per species that can be fitted to inventories. This is the most promising level for the infrastructure: exact enough to have closed forms, coarse enough to run over a city region or a country.

##### Cited Findings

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

##### Inferences

- **The PPA's PDE is the infrastructure's first serious target in forest dynamics** (derived here). It is a transport equation in size with a free boundary Z*(t) fixed by an integral constraint. It needs:
  - an upwind finite-volume scheme in size with an influx boundary for recruitment;
  - a root-find for Z* at every step (calx's Brent);
  - killing terms.

  kinesis's `densities` (densities moved by a Markov generator with drift varying by cell, upwinded) and `balance` (balance laws of a density on a graph of cells) already approximate this. Whether they carry a killing rate and a boundary source must be checked before writing anything new.
- **Closed forms anchor the checks** (derived here). For a single species with constant growth g and mortality μ in one layer, the stationary density is N(D) ∝ exp(−μD/g). With relative growth dD/dt = gD it is N(D) ∝ D^{−(1+μ/g)}: a power law of the kind Farrior et al. found. For patch ages under a constant disturbance rate λ, p(a) = λ e^{−λa}. These are exact tests of any solver.
- **Placement** (derived here). The PDE solver belongs in kinesis; crown and height allometry, layer-specific rates and Z* in ecology's `populations` and `forest`.
- **A bridge from the existing matrix model** (derived here). The existing stage model in `forest` (a lower-bidiagonal Usher matrix, Proposition 6.4 of the theory note) is the discretisation of exactly this PDE with no light competition. The PPA is its natural successor and keeps the theory note's propositions as special cases.

##### Gaps

- **Further verification.** ED2.2's description and FATES's benchmarking paper are cited in later sections only after their records were checked.
- **The tropics.** The PPA's good fit in the Lake States did not transfer without modification to all biomes; in mixed tropical forests crown plasticity is imperfect and gaps persist.
- **The integral constraint.** Whether the PPA's constraint is well posed under disturbances that remove the canopy all at once is treated case by case in the literature; no general theorem was found.
- **Size-structure benchmarks.** The field lacks benchmarks for size structure at continental scale (Fisher et al. 2018).

#### 3. Dynamic Global Vegetation Models Simulate Plant Functional Types on Grid Cells, and Their Spread in Carbon Turnover, Not Photosynthesis, Dominates the Uncertainty of Their Projections

##### Takeaway

A dynamic global vegetation model (DGVM) represents the vegetation of a grid cell of tens to hundreds of kilometres by a few plant functional types (PFTs). Each carries photosynthesis coupled to stomatal conductance, a water balance, allocation, turnover, establishment and mortality, and sometimes fire and nitrogen. The LPJ family (LPJ, LPJ-GUESS, LPJmL), ORCHIDEE, CLM (now within CTSM, optionally with FATES) and JULES are the land components of most Earth system models and of the Global Carbon Budget. They agree reasonably on gross primary production. They disagree widely on how long carbon stays in vegetation, on how mortality and disturbance remove it, and hence on the size and persistence of the land sink.

##### Cited Findings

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

##### Inferences

- **A whole DGVM is not what the infrastructure should write first** (derived here). A DGVM composes about ten submodels (radiation, photosynthesis, stomata, soil water, phenology, allocation, turnover, establishment, mortality, fire, nitrogen), each with a small core and a place under the infrastructure's rules: physiology's `plants`, a hydrology domain, a fire module, ecology's demography. The parts should be written with closed-form checks and composed later (kybernesis or kinesis's systems of systems), not ported from 10⁵ lines of Fortran or C.

- **TRIFFID is the smallest DGVM dynamics to write** (derived here). Its Lotka–Volterra competition among PFT covers has closed-form equilibria and is the ecology domain's planned `communities` module applied to plants. It can be written there, with its equilibria checked, before any physiology exists.

##### Gaps

- **Three licences are from memory** and should be checked before any reuse: ORCHIDEE's CeCILL, JULES's terms, and the BIOME models' availability.
- **Bioclimatic envelopes.** Most DGVMs still use bioclimatic envelopes for establishment and survival; removing them degrades distributions (Fisher et al. 2015), so the field cannot yet predict where a type lives from physiology and competition alone.
- **Mortality, turnover, nitrogen and phosphorus.** These are weakly constrained (Friend et al. 2014; Pugh et al. 2020). Phosphorus is absent from most models, though it limits tropical forests.
- **Sub-grid heterogeneity.** The resolution of a DGVM (0.5° or coarser) is far from a city region's; downscaling or a landscape model (Section 5) is needed for urban questions.

#### 4. Stand Growth Is Modelled Either by Empirical Growth-and-Yield Curves or by Light-Use Process Models, and Both Are the Cheapest Tests of a Growth Law

##### Takeaway

Before ecology modelled forests, forestry did. Growth-and-yield models describe how an even-aged stand's height, basal area, volume and stem number change with age, site and density. They use sigmoid curves of the Chapman–Richards family, Reineke's stand density index and the self-thinning line, fitted to permanent plots, and are run operationally in systems such as the US Forest Vegetation Simulator. Process models of the stand, 3-PG and the BGC family, compute production from absorbed radiation or from leaf biochemistry, partition it to organs and keep a water balance. Both families are small, well documented and validated on decades of plot data, which makes them the right first targets for a growth module with checks.

##### Cited Findings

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

##### Inferences

- **The first growth laws to write** (derived here). Chapman–Richards, Gompertz, Korf and Weibull belong as declared growth schemes in ecology's `forest`, beside the declared allometry. Their ODE forms have closed-form solutions and so serve as checks for any integrator.
  - The general fitting of sigmoid curves to repeated measures with random plot effects is tyche's: nonlinear least squares, mixed models (`mixed`, its decision 0025) and Bayesian fitting (`bayes`).
  - The domain should hold only the named curves and their parameters by species and region.
- **The existing `forest` module's simplification** (derived here). Its "constant increment Δ_i" (theory note, §6.1) is the linear limit of Chapman–Richards. Replacing it by a declared curve keeps Proposition 6.1's exact moments, since the c_i(t) remain deterministic functions of time.
- **3-PG as the first process model of production** (derived here). It is about 30 equations with monthly forcing and is widely used for eucalypts, the dominant trees of Melbourne's inventory. It is the natural first process model for the ecology domain or for a forestry module, and it needs:
  - monthly radiation, temperature, VPD and rain from meteorology;
  - a soil water bucket (hydrology);
  - site fertility, a declared index.

  Its modifiers are products of ramps and exponentials and need no foundation beyond calx.

##### Gaps

- **Reineke and Yoda** are given from memory; both are classics without DOIs.
- **Unverified licences.** Biome-BGC's licence and current distribution (NTSG, and the MuSo fork) were not verified [M].
- **Empirical growth-and-yield models are valid only within their calibration range.** Changing climate and CO₂ move stands outside that range, which is why process models were developed (Landsberg and Waring 1997). How much process is needed to extrapolate reliably is an open question (Section 1's Bugmann and Seidl 2022).
- **Process models for uneven-aged and mixed stands** are much weaker than for monocultures.

#### 5. Landscape Models Couple Species–Age Cohorts on Raster Cells to Spatial Disturbance and Seed Dispersal, and Are the Scale at Which Planning Questions Are Asked

##### Takeaway

Forest landscape models represent a landscape of 10³ to 10⁷ ha as a raster of cells, each holding cohorts of species by age (and in later versions by biomass). The cells are linked by seed dispersal and by spatial disturbances (fire, wind, insects, harvest) that spread from cell to cell. LANDIS and its successor LANDIS-II are the best-known framework, with a plug-in architecture of succession and disturbance extensions. iLand reaches the same scale with individual trees. This is the scale of regional planning, protected areas and the hinterland of a city, and the scale at which disturbances interact.

##### Cited Findings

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

##### Inferences

- **A landscape model is a raster of cohort states with three operators** (derived here): local succession (Sections 1, 2, 4), dispersal (a kernel convolution) and disturbance (a contagion process: a cellular automaton, percolation or a front, Section 6). Pieces exist in kinesis's `balance` and `scales`, eikon's grids and distance transforms, morphe's shortest paths, physis's kinematic waves and reaction–diffusion, and ecology's `connectivity` (resistance surfaces, circuits). A module `ecology/landscape` would compose them with species–age cohorts.

- **Seed dispersal kernels are general** (derived here). Their convolution on a grid (FFT, calx; spread, kinesis) belongs in a foundation, the species' parameters in ecology.

##### Gaps

- **Climate enters only through parameters.** Landscape models are mostly parameterised by expert-set life-history attributes and calibrated on yield tables; climate enters through establishment probabilities or maximum biomass, not through processes (Keane et al. 2015).
- **Weak validation.** Validation of landscape models over centuries is necessarily weak (pollen records, chronosequences).
- **Interacting disturbances** are an active research front, with few validated quantitative models (Seidl et al. 2011; Seidl and Rammer 2017).

#### 6. Rothermel's Semi-Empirical Spread Equation Is Still the Core of Operational Fire Models, Landscape Spread Is a Front-Propagation Problem, and Global Fire Models Add Ignition, Mortality and Emissions

##### Takeaway

Fire enters vegetation models at three scales:

- **The flame front in a fuel bed.** Rothermel's (1972) model gives a rate of spread from a heat balance closed by laboratory fits. It underlies BehavePlus, FARSITE, FlamMap and the US fuel models, and the global fire module SPITFIRE.
- **The fire's perimeter on a landscape.** It is a front moving with a direction-dependent speed: Huygens's principle with elliptical wavelets (FARSITE), or the minimum travel time on a grid (FlamMap). Mathematically this is an anisotropic eikonal problem.
- **Fire in a DGVM.** It is a regime: ignitions from lightning and people, a daily fire danger, an area burned, the mortality of trees by bark thickness and crown scorch, and emissions.

Coupled combustion–atmosphere models (FIRETEC, WFDS, WRF-SFIRE) are research tools. The infrastructure holds the Fire Weather Index, fast marching and shortest paths; it lacks fuels and the spread equation.

##### Cited Findings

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

##### Inferences

- **The Rothermel equations are a pure function** (derived here) of fuel bed, moisture, wind and slope, checkable against Andrews (2018)'s worked values and `behave`. Since meteorology holds the Fire Weather Index and ecology stands above meteorology, a fire module in ecology declaring meteorology is the smallest step; a wildland-fire domain is the alternative.

- **Landscape spread is eikonal** (derived here). The minimum travel time method is Dijkstra's algorithm on a lattice with anisotropic edge costs, and the Huygens front under constant conditions is the viscosity solution of an anisotropic eikonal equation.
  - morphe's Dijkstra (decision 0011) and eikon's second-order fast marching (decisions 0001–0003) are therefore the foundations of fire spread.
  - Anisotropic fast marching (an elliptical speed profile) may need an extension in eikon, since the classical method assumes an isotropic speed. Ordered upwind methods or a lattice with many neighbours, as Finney uses, are the alternatives.
  - The infrastructure writes no fire-specific front tracker.
- **Units** (derived here). Rothermel's equations are in US customary units; every constant converted to SI should be checked against Andrews (2018)'s SI tables.

##### Gaps

- **Byram (1959)** is a book chapter without DOI, given from memory. **The elliptical length-to-breadth relations** (Anderson 1983; Alexander 1985) were not verified this session and are not stated here.
- **Rothermel's model assumes** steady spread in a homogeneous, continuous surface fuel bed near the ground. It is not valid for crown fires, smouldering, discontinuous or heterogeneous fuels, or live fuels dominated by moisture effects, and it is fitted to laboratory fires in fine dead fuels. Its biases in shrublands and with live fuels are documented (Sullivan 2009).
- **Global fire models** disagree on drivers and trends (Hantson et al. 2016); the human control of ignition and suppression is the largest gap.
- **Licences of US fire software.** The licence of the `behave` C++ library (repository `firelab/behave`) was not found on its page; as a work of the US federal government it is probably in the public domain, but this was not verified [M]. ELMFIRE's licence (repository `lautenberger/elmfire`) carries a "Commons Clause" condition that restricts selling the software, so it is not open source in the OSI sense [V].

#### 7. Wind and Bark Beetles Are Modelled Mechanistically at the Tree and Phenologically at the Insect, and Their Interaction Is Amplified by Warming

##### Takeaway

Wind damage is modelled as mechanics: the turning moment of the wind on a tree's crown against the resistance of its stem to breaking and of its roots to overturning, calibrated by tree-pulling experiments (HWIND, ForestGALES). Bark beetle outbreaks are modelled through the insect's thermal development (how many generations a summer allows) combined with host susceptibility (drought stress, windthrown breeding material). In Europe both disturbances have increased and are projected to increase further. Their interaction (windthrow feeding beetles) is now a major driver of carbon loss in central European spruce forests.

##### Cited Findings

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

##### Inferences

- **Wind mechanics belongs to physis, the trees to ecology** (derived here). A tree's resistance to wind is cantilever beam mechanics (physis's `mechanics` and continuum) with drag from a wind profile (meteorology's boundary layer). Only the regression coefficients of anchorage, MOR and crown drag by species and soil are ecology's. A wind module therefore needs:
  - a logarithmic wind profile in canopies, from meteorology;
  - a gust factor;
  - the beam formula;
  - declared species tables.

  It is small and exactly testable.
- **Beetle phenology is a degree-day sum** (derived here), a pure function of temperature, belonging in ecology. Outbreaks are a bistable population model (ecology's planned `communities`), with kinesis's `transitions` for early warning of the switch.

##### Gaps

- **Validation is rare.** Wind damage models need tree-pulling data by species and soil, which exist for a few European and North American conifers and almost no broadleaves or urban species. Validation against storms is rare and confounded by gusts, soil moisture and stand edges (Hale et al. 2015).
- **No general outbreak model.** Bark beetle models combine well-understood phenology with poorly constrained population dynamics; no general model predicts the onset of an outbreak (Raffa et al. 2008).
- **Pathogens, defoliators and invasive pests** (for example, emerald ash borer, ash dieback) are far less modelled than bark beetles, though they matter most for urban trees.

#### 8. Drought Mortality Is Best Explained by Hydraulic Failure, and Plant Hydraulics Is Entering Land Models, but Mortality Is Still Poorly Predicted

##### Takeaway

Drought and heat now kill trees on every forested continent. Of the two hypothesised mechanisms, hydraulic failure (embolism of xylem under tension) is universal, while carbon starvation (depletion of reserves when stomata stay closed) is secondary and inconsistent. Models have moved from empirical drought-stress factors (a soil moisture multiplier on photosynthesis, the β function) to explicit hydraulics: water potential from soil to leaf, vulnerability curves, and stomatal closure as an optimisation of carbon gain against hydraulic risk. These schemes are in CLM5 and FATES-Hydro. They still lack a quantitative link from loss of conductivity to death.

##### Cited Findings

- A global overview documented drought- and heat-induced tree mortality on all forested continents and warned of an emerging climate risk {abs} [Allen et al. 2010, Forest Ecology and Management 259:660–684 [V]](https://doi.org/10.1016/j.foreco.2009.09.001). Field observations of die-off show a "hotter-drought" fingerprint: the events occurred under conditions both drier and hotter than the climatology {abs} [Hammond et al. 2022, Nature Communications 13:1761 [V]](https://doi.org/10.1038/s41467-022-29289-2).
- McDowell et al. framed two mechanisms of death under drought: hydraulic failure and carbon starvation, with biotic attack interacting with both. Isohydric and anisohydric regulation predispose species to one or the other {abs} [McDowell et al. 2008, New Phytologist 178:719–739 [V]](https://doi.org/10.1111/j.1469-8137.2008.02436.x).
- A synthesis of drought experiments across many species found loss of xylem hydraulic conductivity (above about 60%) associated with mortality in all, and carbon depletion in only some, so hydraulic failure was universal {mem} [Adams et al. 2017, Nature Ecology & Evolution 1:1285–1291 [V]](https://doi.org/10.1038/s41559-017-0248-x).
- Across 226 forest species, 70% operate with narrow hydraulic safety margins (the difference between minimum field water potential and the potential at 50% loss of conductivity, P50) of less than 1 MPa, regardless of the rainfall of their biome {mem} [Choat et al. 2012, Nature 491:752–755 [V]](https://doi.org/10.1038/nature11688).
- The vulnerability curve is commonly fitted as PLC(ψ) = 100 / (1 + exp(a(ψ − P50))) (percentage loss of conductivity, eq. M) {mem} [Pammenter and Vander Willigen 1998, Tree Physiology 18:589–593 [V]](https://doi.org/10.1093/treephys/18.8-9.589).
- Resistance to drought depends on timely stomatal closure relative to embolism: the margin between the water potential at stomatal closure and that at embolism is a better predictor than P50 alone {abs} [Martin-StPaul et al. 2017, Ecology Letters 20:1437–1447 [V]](https://doi.org/10.1111/ele.12851).
- The gain–risk optimisation predicts stomatal conductance by choosing, at each instant, the leaf water potential that maximises photosynthetic gain minus a hydraulic cost proportional to the loss of conductance along the soil–plant continuum. It has no fitted stomatal parameter beyond the hydraulic traits {abs} [Sperry et al. 2017, Plant, Cell & Environment 40:816–830 [V]](https://doi.org/10.1111/pce.12852).
- CLM5's plant hydraulic stress scheme solves water potential in soil, root, stem and leaf, with conductances reduced by vulnerability curves, and scales stomatal conductance by the leaf's water potential. It replaced the empirical soil-moisture stress factor {abs} [Kennedy et al. 2019, Journal of Advances in Modeling Earth Systems 11:485–513 [V]](https://doi.org/10.1029/2018ms001500). In a size-structured, trait-driven tropical forest model, hydraulics linked hydraulic traits to the drought responses observed in Amazonian throughfall exclusion experiments {abs} [Christoffersen et al. 2016, Geoscientific Model Development 9:4227–4255 [V]](https://doi.org/10.5194/gmd-9-4227-2016).

##### Inferences

- **Plant hydraulics belongs in physiology's planned `plants` module** (derived here). It is water transport along the soil–plant–atmosphere continuum, a series of nonlinear conductances, and its structure is a Kirchhoff network with conductances that depend on potential.
  - physis's networks of conduits with any increasing loss law (its decision 0029, written for water distribution networks by Todini and Pilati's method) are exactly the solver required.
  - The vulnerability curve is a declared function, and the gain–risk optimisation a one-dimensional maximisation (calx's Brent).
- **Tree mortality from repeated inventories is survival analysis** (derived here). It is fitted best by peira's survival models (Kaplan–Meier, Cox, competing risks; its decisions 0002–0003), with hydraulic stress as a time-varying covariate. ecology's README already names "growth and mortality measured from two inventories of a city" as next. The infrastructure is therefore well placed to fit mortality, given a hazard model whose covariates are the hydraulic state.

##### Gaps

- **The step from loss of conductivity to death** is still empirical: thresholds of 60% or 88% PLC are used, not mechanisms. Recovery after drought (refilling, regrowth of xylem) and legacy effects are poorly represented.
- **Hydraulic traits** are measured for a few hundred species, with methodological disputes over vulnerability curves (open-vessel artefacts).
- **Urban trees** face drought compounded by sealed soils, and their hydraulics are barely parameterised.

#### 9. Leaf Physiology Is Settled at Its Core (Farquhar–von Caemmerer–Berry Photosynthesis and an Optimal Stomatal Law), While Allocation and Phenology Remain Empirical

##### Takeaway

Every process-based vegetation model computes carbon uptake from leaf biochemistry. The Farquhar–von Caemmerer–Berry (FvCB) model takes the minimum of Rubisco-limited, electron-transport-limited and triose-phosphate-limited rates. Stomatal conductance follows Ball–Berry, Leuning or (now most often) Medlyn's optimal form. The core equations are standard and exactly testable. The uncertainty lies in their parameters (V_cmax, J_max and their temperature acclimation, the stomatal slope g₁), which optimality theory (the P-model) now predicts from climate. Allocation of carbon to leaves, wood and roots, and phenology (the timing of leaf-out and senescence), are still governed by empirical rules and are major sources of model error.

##### Cited Findings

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

##### Inferences

- **These equations belong in physiology's planned `plants` module** (derived here). FvCB, the C₄ model, the stomatal laws, the temperature functions and the P-model's optimality are what that module plans to hold; ecology should declare physiology when it needs them, as its README already foresees.
  - The equations are algebraic: a quadratic for J, a minimum of rates, and a cubic or quadratic for the coupled C_i when stomata and diffusion are solved together. calx's solvers suffice.
  - **Medlyn's closed form for C_i/C_a** (derived here, implicit in Medlyn et al. 2011). With g₀ = 0, combining A = g_s (C_a − C_i)/1.6 with Medlyn's law gives exactly C_i/C_a = g₁/(g₁ + √D), independent of A. This is a perfect check of a coupled solver.
- **Canopy radiative transfer is general** (derived here). Beer–Lambert, the sun/shade split and the two-stream approximation are physics of radiation in a turbid medium. They belong in physis's `radiation` (planned under physical law), with leaf optical properties declared by ecology or physiology.
- **Phenology is a family of degree-day and ramp functions of temperature and photoperiod series** (derived here). It is pure and testable and belongs in ecology or physiology. Its fitting to PhenoCam or USA-NPN records is a tyche job (nonlinear least squares, Bayesian calibration). Photoperiod needs only the Sun's declination, which the astronomy domain holds.

##### Gaps

- **Mesophyll conductance, TPU limitation and acclimation** to temperature and CO₂ are inconsistently represented (Rogers et al. 2017).
- **The response to rising CO₂ under nutrient limitation** is not predicted by current models (Zaehle et al. 2014). Phosphorus is largely absent.
- **No agreed principle of allocation exists** (Franklin et al. 2012). Allocation schemes strongly affect residence time, the dominant uncertainty of Section 3.
- **Autumn phenology** is much less understood than spring. Phenological models fitted on one species and region transfer poorly.
- **Many abstracts here were not read this session.** The equations, though standard, are marked (eq. M) and must be checked against the sources, in particular the 4/8 versus 4.5/10.5 coefficients in W_j and the units of g₁.

#### 10. Plant Traits Are Replacing Fixed Plant Functional Types, but Trait-Based Models Remain Research Tools

##### Takeaway

A plant functional type assigns one parameter set to all broadleaf deciduous trees of a climate zone, hiding within-type variation that is often as large as between-type variation. Global trait databases (TRY) and the discovery of a few dominant axes of variation (the leaf economics spectrum, the global spectrum of form and function) allow models to represent vegetation as a distribution of traits rather than as a few types. Several research models (JeDi-DGVM, aDGVM2, LPJmL-FIT, `plant`) do so and show that diversity of traits confers resilience. For urban forests, where hundreds of species are planted, a trait-based description is the only feasible one.

##### Cited Findings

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

##### Inferences

- **Every species-level parameter as a declared trait with its source** (derived here). The ecology domain's `taxonomy` already names trees at species, genus and family. A trait table keyed on that taxonomy, filled from TRY or BAAD with the source and grade of each value, would generalise the declared allometry scheme. Its matching would fall back from species to genus to family, as the allometry already does: wood density, SLA, maximum height, P50, leaf phenology type.
- **Trait-based diversity has a natural place** (derived here). Functional diversity measures (functional richness, dispersion, Rao's Q) are general and belong in tyche's `classes` or `multivariate`, where Hill numbers and dissimilarities already are. The trait data themselves belong in ecology.
- **Urban forests need traits** (derived here). With 642 species counted in Melbourne alone, no PFT scheme serves; growth, mortality, cooling and drought vulnerability must be predicted from traits. Kunstler et al. (2016)'s trait effects on competition, and Esperon-Rodriguez et al. (2022)'s climate safety margins (Section 15), are the starting points.

##### Gaps

- **Trait coverage** is sparse for hydraulic and root traits and for tropical and urban species (Kattge et al. 2020).
- **Intraspecific variation and plasticity** are rarely modelled.
- **No trait-based model is operational** in an Earth system model at CMIP scale.
- **Several TRY datasets are restricted** by their owners. Reuse of TRY data in a public infrastructure needs a dataset-by-dataset licence check.

#### 11. Succession Emerges in Models from Regeneration, Growth and Mortality, and Regeneration Is the Weakest of the Three

##### Takeaway

No vegetation model contains succession as a rule. Succession emerges from three processes:
- which seedlings establish;
- how fast each size class grows in the light left to it;
- which individuals die.

Of these, establishment is the least constrained by data and the most crudely represented, typically as a fixed sapling input filtered by climate thresholds. Integral projection models (IPMs) give a rigorous, data-fitted alternative for the same three processes. They are a continuous-size generalisation of the stage-classified matrices the infrastructure already holds. The best data for recovery are chronosequences of secondary forests, which give the rate at which biomass returns.

##### Cited Findings

- **The three classical mechanisms.** Facilitation, tolerance and inhibition were proposed as alternative mechanisms by which early species alter the establishment of later ones {mem} [Connell and Slatyer 1977, American Naturalist 111:1119–1144 [V]](https://doi.org/10.1086/283241).
- **Regeneration in gap models.** A review found regeneration represented by a few environmental filters on a fixed seed input, with dispersal, seed banks, germination and early seedling mortality rarely modelled. It argued that this limits the models' predictions under climate change {mem} [Price et al. 2001, Climatic Change 51:475–508 [V]](https://doi.org/10.1023/a:1012579107129).
- **Regeneration in DGVMs.** A more recent review found the same in global models: recruitment is mostly a fixed or carbon-limited flux that ignores the "demographic bottleneck" of seedlings, so predicted species shifts after disturbance are poorly founded {mem} [Hanbury-Brown et al. 2022, New Phytologist 235:20–40 [V]](https://doi.org/10.1111/nph.18131). Bugmann and Seidl (2022, Section 1) reached a similar conclusion for gap models.
- **Neotropical recovery.** Across 45 sites and about 1,500 plots, secondary forests recovered on average 122 Mg ha⁻¹ of aboveground biomass after 20 years. Recovery was faster where rainfall was higher and water availability greater {abs} [Poorter et al. 2016, Nature 530:211–214 [V]](https://doi.org/10.1038/nature16512).
- **Natural regrowth worldwide.** A global map of potential carbon accumulation rates in naturally regenerating forests over their first 30 years was compiled from 13,112 georeferenced measurements. It found rates often higher than IPCC defaults {mem} [Cook-Patton et al. 2020, Nature 585:545–550 [V]](https://doi.org/10.1038/s41586-020-2686-x).
- **Integral projection models.** The population at t + 1 is n(y, t+1) = ∫ K(y, x) n(x, t) dx, where the kernel K(y, x) = s(x) g(y | x) + f(y, x) combines survival, growth and fecundity regressions fitted to individual records {mem} [Easterling, Ellner and Dixon 2000, Ecology 81:694–708 [V]](https://doi.org/10.1890/0012-9658(2000)081[0694:SSSAAN]2.0.CO;2). It was extended to stochastic environments and to individuals classified by size and a second variable (age, a trait, or the environment) {mem} [Ellner and Rees 2006, American Naturalist 167:410–428 [V]](https://doi.org/10.1086/499438).

##### Inferences

- **An IPM discretised by the midpoint rule is a non-negative matrix** (derived here).
  - Its dominant eigenvalue λ, the stable size distribution, and the sensitivities and elasticities follow from calx's Perron root and its vectors (calx decision 0016). These already serve the ecology domain's `populations/stages.hpp`.
  - An IPM therefore needs only regression fits (tyche's GLMs for survival, normal or gamma regression for growth) and a kernel assembler.
  - It belongs beside `stages.hpp` in ecology's `populations`, its numerical integration perhaps in kinesis's `densities`, which already moves densities on a grid of cells.
- **Test of an IPM** (derived here). With constant survival s and growth kernel g(y|x) = δ(y − x − c) (deterministic increments), a ceiling at the largest size and no recruitment, λ = s exactly (without the ceiling individuals leave the mesh and λ = 0). With recruitment f(y,x) = b·δ(y − y₀) for all x ≥ x_m, the characteristic equation is solvable by hand. A convergence check in the number of mesh points against these cases is cheap.
- **A recovery curve is a stand-level test of a whole model** (derived here). Poorter et al.'s chronosequences and Cook-Patton et al.'s compiled rates are the targets against which a gap or cohort model's biomass recovery, started from bare ground, should be checked. Chapman–Richards curves fitted to them (Section 4) are the summary.
- **Succession in a city is largely managed** (derived here): regeneration is planting, which `future.hpp` already projects; natural regeneration matters in remnant woodland and abandoned land, where the same gap or IPM models apply.

##### Gaps

- **Establishment data are scarce.** Seedling surveys are short and local, and germination niches are unknown for most species.
- **Dispersal is mostly omitted.** Only landscape models (LANDIS-II, iLand) represent seed dispersal kernels, and their parameters are rarely measured.
- **Recovery data are biased** toward the Neotropics; boreal and temperate secondary forests, and degraded tropical forests, have fewer chronosequences.
- **IPMs are rarely coupled** to physiological growth models, so their projections under novel climates rest on statistical extrapolation.

#### 12. Forests Change Climate Through Albedo, Evapotranspiration and Volatile Emissions, and the Sign of the Net Effect Depends on Latitude

##### Takeaway

Forests do not only respond to climate:
- they absorb more sunlight than grass or snow (a warming);
- they transpire and roughen the surface (a cooling);
- they store carbon (a cooling);
- they emit biogenic volatile organic compounds (BVOCs) that form ozone and aerosols (either sign).

The net biophysical effect is cooling in the tropics and warming in boreal regions; in temperate regions it is uncertain. Modelling these feedbacks needs a land-surface scheme (energy balance, roughness, snow masking) coupled to the vegetation state. It also needs an emission model such as MEGAN, whose standard algorithms are short closed forms that are easy to test.

##### Cited Findings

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

##### Inferences

- **Exact checks of the emission algorithm** (derived here).
  - At standard conditions (T = T_s = 303 K, PAR = 1000 µmol m⁻² s⁻¹), γ_T = 1/(1 + exp(C_T2 (303 − 314)/(R · 303 · 303))) ≈ 0.965, and γ_P = 2.8782/√(1 + 7.29) ≈ 0.9997.
  - γ_P → α C_L1 PAR as PAR → 0, and → C_L1 as PAR → ∞.
  - γ_T has its maximum near T ≈ 312.5 K.

  Each is a one-line test of an implementation.
- **The surface energy balance belongs to meteorology and physis** (derived here). R_n = H + λE + G, the resistances and Penman–Monteith are exchange physics for physis's `continuum` or a future `radiation` module, shared with the air–sea bridge; ecology supplies leaf area, height, roughness and stomatal conductance.

##### Gaps

- **The temperate sign is uncertain**, and the net effect of forest management on local and regional climate remains debated.
- **The partitioning of evapotranspiration** into transpiration, interception loss and soil evaporation is still uncertain by tens of per cent (Jasechko et al. 2013 against Schlaepfer et al. 2014).
- **Emission factors E_s vary by species** by orders of magnitude and are measured for few species. Urban species are poorly covered.
- **The climate effect of BVOCs** through aerosols is poorly constrained, and the infrastructure has no atmospheric chemistry.

#### 13. Satellite Lidar and Radar Now Map Forest Height and Biomass Globally, but Their Uncertainty Is Largest Where Biomass Is Highest

##### Takeaway

Three families of products now describe forests from space:
- **cover and its change** from Landsat (Hansen et al.'s Global Forest Change, 30 m, yearly since 2000);
- **canopy height** from spaceborne lidar (GEDI, ICESat-2), extended to wall-to-wall maps by fusion with optical imagery and machine learning;
- **aboveground biomass** from radar and lidar (ESA CCI Biomass, GEDI L4).

They are the state against which models can now be initialised and assimilated, at hectare resolution. They are calibrated on plot measurements through allometric equations, so their errors include allometric error. Biomass maps saturate or become uncertain above about 250 Mg ha⁻¹, in precisely the dense tropical and temperate rain forests that hold most carbon.

##### Cited Findings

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

##### Inferences

- **These products are rasters with uncertainty** (derived here). The data library already reads GHS-POP tiles and other rasters, so GFC, CCI Biomass, GEDI L4B and the canopy height maps are recipes of the same kind.
  - The canopy height maps are under various licences: Lang et al. publish theirs openly; the licences of Potapov et al.'s and Tolan et al.'s maps were not checked this session.
  - tyche's change of support (decision 0028), which carries values across supports with blocked cross-validation and withholds estimates outside the area of applicability, is the right tool for aggregating them to cells or administrative units.
- **Allometry links remote sensing and models** (derived here). Chave et al. (2014)'s equation is the bridge from a plot to a map and from a model's diameters to biomass. The ecology domain's declared allometry scheme should carry Chave's equation and its standard error, so that the same equation is used in both directions.
- **Initialisation of models** (derived here). A cohort model needs a size distribution, not mean biomass; lidar height distributions can initialise the PPA's canopy layers directly.

##### Gaps

- **Saturation above about 250 Mg ha⁻¹.** Radar saturates, and lidar-derived biomass depends on allometry, so the highest-biomass forests are the least well mapped (Santoro et al. 2021). ESA's BIOMASS P-band mission is meant to address this.
- **Map differences exceed claimed uncertainty.** The pan-tropical products disagree among themselves by more than their stated uncertainties.
- **Change is harder than state.** Biomass change from differencing two maps is dominated by their errors.
- **Licence checks remain.** Products' licences must be checked one by one: some are CC BY, some lack a stated licence on their landing pages, and several canopy height maps were not checked here.
#### 14. Data Assimilation and Machine-Learned Emulators Are How Vegetation Models Meet Data, and Their Infrastructure Is Fragmented

##### Takeaway

Vegetation models meet data by Bayesian calibration of parameters (MCMC, made affordable by emulators), sequential assimilation of state (ensemble Kalman filters) and benchmarking (ILAMB). Machine learning either replaces models (FLUXCOM) or emulates them inside calibration or landscape simulation. Each piece exists, in separate codes, mostly in R and Python.

##### Cited Findings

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

##### Inferences

- **The infrastructure already holds the core tools** (derived here):
  - tyche's `bayes` (adaptive Metropolis, HMC, R̂);
  - tyche's `uncertainty` (Latin hypercubes, Sobol' indices);
  - heuresis's surrogates with conformal intervals (decision 0011);
  - kinesis's `induction` (fitting declared templates to records);
  - tyche's `testing` and `learning`.

  An ensemble Kalman filter is missing from tyche, which holds Gaussian conditioning one observation at a time (decision 0004) and Kalman filters for time series.
- **A model must be pure to be assimilated** (derived here). A vegetation model in the infrastructure should be a pure step function of state, forcing and parameters, so that calibration, assimilation and emulation can wrap it without change.
- **Emulators of landscape models are kinesis's transfer operator on a partition** (derived here). An SVD-like emulator is a learned Markov chain on discrete states, which kinesis's transfer operator and tyche's `processes` already describe.

##### Gaps

- **No standard benchmark for forest demography** exists comparable to ILAMB for fluxes. ILAMB has few metrics of size structure, mortality or recruitment.
- **Calibrations rarely transfer** between sites, and equifinality is common (Fox et al. 2009).
- **ML replacements do not respect conservation of mass**, so their projections outside the training climate are untrustworthy.

#### 15. Urban Trees Are Modelled for Their Services by Allometry and Deposition, with Little Dynamics, and Their Growth and Mortality Differ from Forest Trees

##### Takeaway

Urban forest assessment is dominated by i-Tree Eco (formerly UFORE). From a plot sample or full inventory and species allometry, it estimates carbon storage and sequestration, pollution removal by dry deposition, rainfall interception, BVOC emissions and energy effects. It is static accounting with a growth projection at fixed mortality. Urban trees grow faster and die younger than forest trees. Their cooling is well measured but non-linear in canopy cover, and climate change puts most planted species outside their range. The evidence is strong for local cooling and stormwater, weak for air quality and greenhouse gases.

##### Cited Findings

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

##### Inferences

- **What the ecology domain already holds** (derived here). The domain's `forest` module (`allometry.hpp`, `canopy.hpp`, `future.hpp`, `inventory.hpp`) and its `ecosystems/services.hpp` (InVEST's carbon, habitat, water yield and soil loss) already hold i-Tree's structural part:
  - declared allometry;
  - composition;
  - the future under planting, with exact moments;
  - the canopy residents live under.

  What is missing is the services (dry deposition, interception, BVOCs, energy) and growth and mortality fitted to street-tree records.
- **The missing services are short** (derived here). Deposition is a resistance network (physis's Kirchhoff networks hold such networks), interception a storage equation, and BVOCs Section 12's closed forms. All are pure.
- **Dynamics for street trees** (derived here). Mortality is a survival problem with censoring (peira's `survival`: Kaplan–Meier, Cox), and growth an IPM (Section 11). Remeasured inventories give both: New York's three censuses and Melbourne's inventory with its dates.
- **Cooling should be read** (derived here) as a non-linear function of canopy at a declared scale (Ziter et al.), estimated with spatial error models (tyche's `spatial`), never as a linear coefficient.

##### Gaps

- **i-Tree's openness is unclear.** No openly licensed, documented implementation of i-Tree's full service set was found. Its deposition velocities and pollution removal are contested (Pataki et al. 2021).
- **Street-tree mortality** is measured inconsistently (Hilbert et al. 2019), and data outside the US and Europe are few.
- **Species climate safety margins** (Esperon-Rodriguez et al. 2022) are not linked to growth or mortality models.

#### 16. Plot Networks, Flux Towers and Trait Databases Are Open Enough to Test Models, with Notable Restrictions

##### Takeaway

Forest plots (ForestGEO, FIA, ICP Forests) test demography; flux towers (FLUXNET2015, ICOS, AmeriFlux) test fluxes; TRY and BAAD give traits and allometry; remote sensing (Section 13) and sink compilations give the large scale. Licences range from CC0 (BAAD) and CC BY 4.0 (FLUXNET2015 Tier One) to on request (ForestGEO, ICP Forests).

##### Cited Findings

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

##### Inferences

- **Recipes for the data library** (derived here). BCI, BAAD, single FLUXNET sites, FIA state tables and the city inventories (New York 2015 and Melbourne, already registered) are small enough to be recipes. ForestGEO's other plots and ICP Forests need agreements and cannot be redistributed.

##### Gaps

- **Plot networks** are dense in the Americas and Europe and sparse in Africa, Asia and the boreal zone.
- **Flux towers** are biased toward young, managed and temperate forests.
- **Restrictive licences** (on request, or unstated) block a public test suite drawn from many sources.

### Insufficiency in the Infrastructure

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

### Test Cases and Small Records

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

### Interfaces to Other Systems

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

### Insufficiency in the Field

- **Mortality and establishment** are the dominant uncertainty and the least mechanistic processes: mortality is a fitted or assumed rate, establishment a filtered constant (Sections 1, 8, 11).
- **Structural uncertainty among DGVMs** exceeds parametric uncertainty, with residence time the key unknown (Section 3).
- **No benchmark of demography** exists; ILAMB scores fluxes and stocks (Section 14).
- **Disturbances interact non-linearly**, and global fire models disagree on trends (Sections 6–7).
- **Urban forest dynamics are scarcely modelled**: services are counted statically and street-tree demography is measured inconsistently (Section 15).
- **Remote sensing saturates in the densest forests**, and allometric error propagates into every biomass map (Section 13).


## Part 2. Climate Dynamics, from Conceptual Models to Earth System Models

*Remark.* This Part was written on 2026-12-04 for planning only. Each bibliographic record was checked, where marked [V], against Crossref's REST API (query by bibliographic string, top hits compared by authors, year, title, venue, volume and pages) or against the DOI resolver; software repositories and their licences were checked against GitHub's API or the project's own page. [S] marks a record confirmed only through a secondary source (another paper's reference list, a data provider's citation page). [M] marks a record from memory, given without a DOI. The markers attest the bibliographic record, not the claim. After each claim a content code says how the claim itself is known: {txt} read in full text this session, {abs} read from the abstract or the provider's page, {mem} from memory. Almost all claims here are {abs} or {mem}: full texts were not read, so every number below should be compared once with the source before it enters a theory note or a check. Equations given from memory are flagged (eq. M); equations taken from the infrastructure's own headers, which cite their sources, are flagged (eq. code). Derivations made here are marked "derived here".

The infrastructure's own holdings were read for this Part: `domains/climate/` (README, `module.json` and the header comments of its eleven C++ modules), ADRs 0135, 0195, 0197 and 0201, the READMEs of `domains/meteorology`, `domains/oceanography`, `foundations/klimax` and the module table of `foundations/kinesis`, and the data library's registry (`data/registry/`).

---

#### 1. Energy Balance Models Are Exactly Solvable, and the Two-Layer Model Is the Common Core of Every Reduced Climate Model

##### Takeaway

Three families of energy balance model (EBM) matter for the infrastructure. The zero-dimensional Budyko–Sellers model gives the planet's two climates and their folds. North's diffusive model on the sphere, written in Legendre polynomials, gives the ice edge and the small-ice-cap instability. The two-layer (two-box) ocean model of Held et al. and Geoffroy et al. gives the fast and slow responses of global mean temperature to forcing, with closed-form time constants. The last of these is the energy module inside FaIR, the RCMIP emulators and the infrastructure's own `climate::memory_lag`. All three have exact answers, so they are first-rate test cases. The infrastructure holds the first (`climate::energy_balance`) and a variant of the third. It lacks the second, which is the bridge between a global mean and a latitude-resolved climate, and the only EBM that can tell a city's latitude anything.

##### Cited Findings

- Budyko and Sellers independently built global energy balance models in which an ice–albedo feedback gives two stable climates (the present one and a snowball) for the same insolation, and a reduction of a few per cent in the solar constant can glaciate the Earth. {abs} [Budyko 1969, Tellus 21:611–619 [V]](https://doi.org/10.1111/j.2153-3490.1969.tb00466.x); [Sellers 1969, J. Appl. Meteor. 8:392–400 [V]](https://doi.org/10.1175/1520-0450%281969%29008%3C0392:AGCMBO%3E2.0.CO%3B2)
- The zero-dimensional form the infrastructure implements is C dT/dt = Q(1 − α(T)) − (A + BT), with a ramp or tanh albedo (eq. code, `climate/energy_balance/energy_balance.hpp`). On a branch with constant albedo the equilibrium is T* = (Q(1 − α) − A)/B and the restoring rate is B/C exactly; the ramp's folds are non-smooth, the tanh's smooth. {txt} (the header was read). The values A = 203.3 W m⁻², B = 2.09 W m⁻² K⁻¹ are recorded in the header as taken "from memory, to be checked against the paper"; they are the values of North et al. (1981) as commonly quoted {mem} [North, Cahalan and Coakley 1981, Rev. Geophys. 19:91–121 [V]](https://doi.org/10.1029/RG019i001p00091).
- North's diffusive EBM writes the zonal mean surface temperature T(x, t), x = sin φ, as C ∂T/∂t = ∂/∂x[D(1 − x²) ∂T/∂x] − (A + BT) + Q S(x) a(x, x_s), with annual-mean insolation distribution S(x) ≈ 1 + S₂P₂(x), S₂ ≈ −0.482, and co-albedo a jumping at the ice edge x_s (eq. M). With constant D and no ice edge, the Legendre modes decouple and T_n = Q a_n S_n/(B + n(n + 1)D) (eq. M); the ice-edge latitude then follows from an algebraic equation in hypergeometric functions. {mem} [North 1975, J. Atmos. Sci. 32:2033–2043 [V]](https://doi.org/10.1175/1520-0469%281975%29032%3C2033:TOEBCM%3E2.0.CO%3B2); the review [North, Cahalan and Coakley 1981, Rev. Geophys. 19:91–121 [V]](https://doi.org/10.1029/RG019i001p00091) gives the solution methods and the seasonal model. {abs}
- Ghil found the multiple equilibria of a Sellers-type model on the sphere by bifurcation theory: the S-shaped curve of temperature against solar constant. {abs} [Ghil 1976, J. Atmos. Sci. 33:3–20 [V]](https://doi.org/10.1175/1520-0469%281976%29033%3C0003:CSFAST%3E2.0.CO%3B2)
- The "small ice cap instability": in diffusive EBMs an ice cap smaller than a length set by the diffusive scale √(D/B) cannot be stable, so the climate jumps from ice-free to a finite cap. {abs} [North 1984, J. Atmos. Sci. 41:3390–3395 [V]](https://doi.org/10.1175/1520-0469%281984%29041%3C3390:TSICII%3E2.0.CO%3B2); Held and Suarez studied the same feedback in simple albedo models. {abs} [Held and Suarez 1974, Tellus 26:613–629 [V]](https://doi.org/10.1111/j.2153-3490.1974.tb01641.x)
- Wagner and Eisenman built an EBM with a sea-ice thermodynamic layer and showed that the bistability of sea ice (and the small-ice-cap instability) disappears when meridional heat transport and the seasonal cycle are both represented; whether a model shows a tipping point in Arctic sea ice depends on model structure. {abs} [Wagner and Eisenman 2015, J. Climate 28:3998–4014 [V]](https://doi.org/10.1175/JCLI-D-14-00654.1)
- The two-layer model: C dT/dt = F − λT − εγ(T − T_D), C_D dT_D/dt = γ(T − T_D), with T the upper layer (mixed layer plus atmosphere) anomaly, T_D the deep ocean anomaly, λ the feedback parameter, γ the heat-exchange coefficient and ε the efficacy of deep-ocean heat uptake. Held et al. used it to split GFDL CM2.1's warming into a fast component (a few years) and a slow "recalcitrant" component (centuries), by returning the model abruptly to preindustrial forcing. {abs} [Held et al. 2010, J. Climate 23:2418–2427 [V]](https://doi.org/10.1175/2009JCLI3466.1)
- Geoffroy et al. gave the analytic solution: the time constants are τ_f, τ_s = (C C_D/(2λεγ))(b ∓ √δ), with b = (λ + εγ)/C + εγ/C_D and δ = b² − 4λεγ/(C C_D), and the mode amplitudes a_f = φ_s τ_f λ/(C(φ_s − φ_f)), a_s = −φ_f τ_s λ/(C(φ_s − φ_f)), φ_{f,s} = (C/(2εγ))(b* ∓ √δ), b* = (λ + εγ)/C − εγ/C_D (eq. M; consistency a_f + a_s = 1 checked numerically, derived here). They calibrated it on 16 CMIP5 models from abrupt-4×CO₂ runs (Part I) and added the efficacy ε to represent the curvature of the Gregory plot (Part II). {abs} [Geoffroy et al. 2013a, J. Climate 26:1841–1857 [V]](https://doi.org/10.1175/JCLI-D-12-00195.1), [Geoffroy et al. 2013b, J. Climate 26:1859–1876 [V]](https://doi.org/10.1175/JCLI-D-12-00196.1)
- Gregory's two-box analysis of ocean heat uptake and Winton et al.'s ocean heat uptake efficacy are the sources of the "efficacy" term and of the observation that deep-ocean heat uptake is less effective at cooling the surface than radiative damping. {abs} [Gregory 2000, Clim. Dyn. 16:501–515 [V]](https://doi.org/10.1007/s003820000059); [Winton, Takahashi and Held 2010, J. Climate 23:2333–2344 [V]](https://doi.org/10.1175/2009JCLI3139.1)
- climlab is an open Python toolkit (MIT licence, verified on GitHub) with zero- and one-dimensional EBMs (including the diffusive model with an ice edge), radiative–convective models and process coupling; it is the most convenient reference implementation for cross-checking an EBM. {abs} [Rose 2018, J. Open Source Softw. 3:659 [V]](https://doi.org/10.21105/joss.00659) ([github.com/climlab/climlab](https://github.com/climlab/climlab), MIT [V]).

##### Inferences

- **A diffusive EBM on the sphere belongs in `climate::energy_balance` next to the zero-dimensional model** (derived here). It needs: a Legendre (spectral) solver in x = sin φ with the exact steady state for constant D; a finite-volume solver for an ice edge, with the conservative cos φ-weighted Laplacian that `climate::geochem_sphere::ZonalBandOperator` already provides (its header claims conservation to 10⁻¹³; that operator should be moved down, or the energy balance should call it); the seasonal insolation from §9's orbital module; and an optional sea-ice layer after Wagner and Eisenman. Order: steady state with constant D (closed form) → ice edge (algebraic) → seasonal cycle → sea-ice layer.
- **The two-layer model should be a module of its own** (`climate::two_layer`, or a part of `energy_balance`), not only an internal of `memory_lag`. Its analytic step and ramp responses are a fixture: with C = 7.3 W yr m⁻² K⁻¹, C_D = 106 W yr m⁻² K⁻¹, λ = 1.13 W m⁻² K⁻¹, γ = 0.73 W m⁻² K⁻¹, ε = 1 and F₂ₓ = 3.7 W m⁻² (values of the order of Geoffroy et al.'s CMIP5 mean, {mem}), one has τ_f = 3.88 yr, τ_s = 241.6 yr, a_f = 0.594, a_s = 0.406, ECS = 3.27 K and TCR = 2.014 K at year 70 of a 1 % yr⁻¹ ramp, the last confirmed by numerical integration to four digits (derived here). It should also offer the stochastic three-layer form of Cummins et al. (§2) for fitting.

##### Gaps

- The diffusive EBM's diffusivity D is a fitted parameter, not a derived one; moist EBMs that diffuse moist static energy improve the pattern of transport but not its theory. {mem}
- North's 1975 Legendre solution, the value of S₂ and the hypergeometric ice-edge formula were not re-read; the forms above are (eq. M).
- The efficacy ε is a fitting device for the pattern effect of §12, not a physical constant; whether two layers or three are needed depends on the model and the forcing (see Cummins et al., §2).

---

#### 2. Simple Climate Models Emulate Earth System Models Through Impulse Responses, and Their Value Lies in Calibrated Ensembles, Not in New Physics

##### Takeaway

FaIR, MAGICC, Hector and their relatives are reduced-complexity climate models (RCMs): a few boxes of carbon (and other gases), a forcing law per agent, and a two- or three-layer energy balance. They run in milliseconds, so they are used for probabilistic projections, scenario assessment (IPCC WG1 and WG3 both use them) and integrated assessment. Their skill comes from calibration to ESMs and to observed warming, organised by RCMIP. FaIR (Apache-2.0) and Hector (GPL-3.0, C++) are open; MAGICC moved to open development on GitLab with versions 7.6 onward, but the licence was not stated on the page read. For the infrastructure, the right move is to implement one RCM natively (FaIR's equations are short and fully published) and hold it to FaIR's published outputs, rather than to bind to an external code.

##### Cited Findings

- FaIR v1 combines the four-pool carbon impulse response of Joos et al. with a state-dependent time scaling α, so that the 100-year integrated airborne fraction iIRF₁₀₀ = r₀ + r_C C_acc + r_T T rises with cumulative uptake and warming (eq. M), and a two-time-scale temperature response. {abs} [Millar et al. 2017, Atmos. Chem. Phys. 17:7213–7228 [V]](https://doi.org/10.5194/acp-17-7213-2017); FaIR v1.3 adds forcing from all major agents and a large-ensemble mode. {abs} [Smith et al. 2018, Geosci. Model Dev. 11:2273–2297 [V]](https://doi.org/10.5194/gmd-11-2273-2018)
- FaIRv2.0.0 generalises the impulse response to every gas, each with its own pools and state-dependent lifetime, in about six equations, and is calibrated to CMIP6 and observed warming; it is offered as the minimal model for uncertainty exploration. {abs} [Leach et al. 2021, Geosci. Model Dev. 14:3007–3036 [V]](https://doi.org/10.5194/gmd-14-3007-2021) The code is at [github.com/OMS-NetZero/FAIR](https://github.com/OMS-NetZero/FAIR) (Apache-2.0 [V]); version 2.1 and later use a three-layer stochastic energy balance (Cummins et al.) {mem}.
- Cummins et al. fit a k-layer stochastic energy balance model, with internal variability as noise in the upper layer, to abrupt-4×CO₂ runs by maximum likelihood via a Kalman filter, and argue that three layers are needed for most CMIP models. {abs} [Cummins, Stephenson and Stott 2020, J. Climate 33:7909–7926 [V]](https://doi.org/10.1175/JCLI-D-19-0589.1)
- MAGICC6 emulates 19 CMIP3 AOGCMs and 10 C4MIP carbon-cycle models with an upwelling–diffusion ocean, hemispheric land–ocean boxes and a carbon cycle with temperature feedbacks; it has been the IPCC's standard emulator for two decades. {abs} [Meinshausen, Raper and Wigley 2011, Atmos. Chem. Phys. 11:1417–1456 [V]](https://doi.org/10.5194/acp-11-1417-2011) Its site states that development of 7.6 and later is open on GitLab ([gitlab.com/magicc/magicc](https://gitlab.com/magicc/magicc)); the page shows "© 2026 MAGICC7 Plus IP Co Ltd. All rights reserved" and does not name a licence. {abs} ([magicc.org](https://magicc.org/) [V])
- Hector is an object-oriented C++ RCM with an R interface: a land carbon cycle with CO₂ fertilisation and temperature-dependent respiration, an ocean with four boxes and explicit carbonate chemistry, and (from v2) the DOECLIM energy balance. {abs} [Hartin et al. 2015, Geosci. Model Dev. 8:939–955 [V]](https://doi.org/10.5194/gmd-8-939-2015); v3.2 adds permafrost carbon and recalibration against CMIP6 and observations. {abs} [Dorheim et al. 2024, Geosci. Model Dev. 17:4855–4869 [V]](https://doi.org/10.5194/gmd-17-4855-2024) The code is at [github.com/JGCRI/hector](https://github.com/JGCRI/hector) (GPL-3.0 [V]).
- BEAM (Bern–Economic–Atmosphere Model, after Glotter et al.) replaces the linear three-reservoir carbon model of DICE with one that carries the ocean's carbonate chemistry, so that ocean uptake saturates as dissolved inorganic carbon rises; DICE's linear model takes up carbon too fast at high emissions. {abs} [Glotter et al. 2014, Climatic Change 126:319–335 [V]](https://doi.org/10.1007/s10584-014-1224-y)
- RCMIP compared about fifteen RCMs on a common protocol; Phase 1 found most could reproduce ESM global-mean temperature under idealised and scenario runs within tenths of a kelvin when calibrated; Phase 2 calibrated them probabilistically to an assessed range of ECS, TCR, ocean heat uptake and historical warming, and showed that projections differ when the constraints differ even if each model fits its own. {abs} [Nicholls et al. 2020, Geosci. Model Dev. 13:5175–5190 [V]](https://doi.org/10.5194/gmd-13-5175-2020), [Nicholls et al. 2021, Earth's Future 9:e2020EF001900 [V]](https://doi.org/10.1029/2020EF001900)
- Effective radiative forcing of CO₂ by Myhre et al.'s fit: ΔF = 5.35 ln(C/C₀) W m⁻², giving 3.71 W m⁻² for a doubling (eq. M) {abs} [Myhre et al. 1998, Geophys. Res. Lett. 25:2715–2718 [V]](https://doi.org/10.1029/98GL01908); Etminan et al. revised the CO₂, CH₄ and N₂O expressions, raising methane's forcing by about a quarter (eq. not reproduced) {abs} [Etminan et al. 2016, Geophys. Res. Lett. 43 [V]](https://doi.org/10.1002/2016GL071930). AR6 assesses the ERF of doubled CO₂ at 3.93 ± 0.47 W m⁻² {mem} [Forster et al. 2021 (IPCC AR6 WG1 Ch. 7), Cambridge Univ. Press, pp. 923–1054 [V]](https://doi.org/10.1017/9781009157896.009).
- Historical and SSP concentrations of 43 greenhouse gases, with extensions to 2500, are the standard forcing inputs for CMIP6-era RCMs. {abs} [Meinshausen et al. 2020, Geosci. Model Dev. 13:3571–3605 [V]](https://doi.org/10.5194/gmd-13-3571-2020)

##### Inferences

- **Implement FaIR v2-style equations natively** (derived here), as a climate-domain module `climate::emulator` (or `simple`): gas cycles (impulse response with state-dependent lifetimes), forcing laws (logarithmic CO₂, square-root CH₄/N₂O, linear aerosols as declared), and the k-layer energy balance of §1. Hold the module to (i) the closed-form step and ramp responses of §1; (ii) FaIR's own published outputs for a declared parameter set (Apache-2.0 allows copying test vectors with attribution); (iii) RCMIP's protocol data, if their licence allows redistribution (not checked).
- **The stochastic layer belongs in tyche, the deterministic one in the climate domain** (derived here). Cummins et al.'s Kalman-filter likelihood is a linear Gaussian state-space model; tyche already holds filters and Gaussian conditioning, so the fit is tyche's and the layer structure the climate domain's.
- **Ensembles are the product**: a calibrated parameter ensemble (FaIR's posterior, if licensed) carried as data and propagated with tyche's `uncertainty`, so that every downstream number carries an interval.
- **Hector (GPL-3.0) is a cross-check run as a separate program, never linked** into the MIT libraries (derived here).

##### Gaps

- RCMs inherit their parameters from ESMs and observations; they do not resolve regional patterns, precipitation or extremes, which need pattern scaling or emulators (§14).
- Non-CO₂ forcings (aerosols in particular) dominate the uncertainty of historical calibration; aerosol ERF remains uncertain by a factor of about two (AR6, {mem}).
- MAGICC's current licence could not be read from the page; the earlier binary distribution was under a restrictive licence {mem}. Check GitLab before any use.

---

#### 3. Carbon-Cycle Boxes Are Fixed by an Impulse Response with a Permanent Fraction, by Carbonate Chemistry and by a Logarithmic Land Sink

##### Takeaway

The atmospheric response to a pulse of CO₂ is well fitted by a sum of exponentials plus a constant: about a fifth of a pulse stays airborne for millennia, because ocean carbonate chemistry saturates and only sediment dissolution and weathering remove it. The Joos et al. multi-model fit is the standard. Process boxes (an atmosphere, a mixed layer with carbonate equilibria, a deep ocean, a land biosphere with CO₂ fertilisation and temperature-dependent respiration) reproduce it and are what Hector and BEAM carry. Cumulative emissions map nearly linearly to warming (the TCRE), which is the most useful single relation for policy, and which an urban carbon budget would use. The infrastructure's `memory_lag` module contains the Joos impulse response; it has no carbonate chemistry and no land sink.

##### Cited Findings

- Joos et al. compared 15 carbon-cycle models of different complexity on a 100 Gt C pulse added to present-day conditions and fitted the multi-model mean airborne fraction as IRF(t) = a₀ + Σᵢ aᵢ exp(−t/τᵢ) with a₀ = 0.2173, a₁ = 0.2240, a₂ = 0.2824, a₃ = 0.2763 and τ = 394.4, 36.54, 4.304 yr (eq. M). These give airborne fractions of 0.60 after 20 yr, 0.41 after 100 yr and 0.24 after 1000 yr, and an integral over 100 yr of 52.4 yr (derived here from the coefficients). {abs} [Joos et al. 2013, Atmos. Chem. Phys. 13:2793–2825 [V]](https://doi.org/10.5194/acp-13-2793-2013)
- Archer et al. compared models of the long tail: 20–35 % of a fossil-fuel pulse remains in the atmosphere after the ocean equilibrates (2–20 kyr), the rest removed by CaCO₃ neutralisation and silicate weathering over 10⁴–10⁵ yr. {abs} [Archer et al. 2009, Annu. Rev. Earth Planet. Sci. 37:117–134 [V]](https://doi.org/10.1146/annurev.earth.031208.100206)
- Matthews et al. showed that warming is nearly proportional to cumulative carbon emissions, independent of the emission path, a carbon–climate response of about 1–2.5 K per 1000 Gt C. {abs} [Matthews et al. 2009, Nature 459:829–832 [V]](https://doi.org/10.1038/nature08047)
- C4MIP and its CMIP6 successor quantify the land and ocean carbon–concentration (β) and carbon–climate (γ) feedbacks; land β and γ differ across models by factors of several, ocean less so. {abs} [Friedlingstein et al. 2006, J. Climate 19:3337–3353 [V]](https://doi.org/10.1175/JCLI3800.1), [Arora et al. 2020, Biogeosciences 17:4173–4222 [V]](https://doi.org/10.5194/bg-17-4173-2020)
- Ocean carbonate chemistry: DIC = [CO₂*] + [HCO₃⁻] + [CO₃²⁻], with equilibrium constants K₀ (Henry), K₁, K₂ depending on temperature, salinity and pressure; the Revelle factor R = (Δp_CO₂/p_CO₂)/(ΔDIC/DIC) ≈ 8–15 rises as DIC rises, which is why ocean uptake weakens (eq. M; the standard text is Zeebe and Wolf-Gladrow 2001, *CO₂ in Seawater* [M]). PyCO2SYS is an open Python implementation of the full marine carbonate system, with the constant sets of CO2SYS. {abs} [Humphreys et al. 2022, Geosci. Model Dev. 15:15–43 [V]](https://doi.org/10.5194/gmd-15-15-2022)
- The land sink in box models is usually NPP = NPP₀(1 + β ln(C/C₀)) with heterotrophic respiration scaled by Q₁₀^{ΔT/10} (eq. M), as in Hector {abs} [Hartin et al. 2015, Geosci. Model Dev. 8:939–955 [V]](https://doi.org/10.5194/gmd-8-939-2015) and MAGICC {abs} [Meinshausen, Raper and Wigley 2011, Atmos. Chem. Phys. 11:1417–1456 [V]](https://doi.org/10.5194/acp-11-1417-2011).

##### Inferences

- **Carbonate chemistry belongs in oceanography's planned `biogeochemistry`, on a TEOS-10 `seawater`** (derived here): the equilibria are chemistry (physis's `chemistry` holds kinetics and equilibria in general), the constants (Lueker, Millero) name seawater. Order: TEOS-10 density and the constants → the carbonate system solved for any two of DIC, alkalinity, pH, p_CO₂, held to PyCO2SYS on a table of cases → a mixed layer–deep ocean box that takes up CO₂ → a land box. Each is small; together they give a BEAM- or Hector-class carbon cycle with mechanistic saturation.
- **The Joos IRF is a fixture, not a model**: its coefficients give exact airborne fractions (above) against which any box carbon cycle can be checked at 20, 100 and 1000 years.
- **The TCRE is the interface to cities** (derived here): an inventory (industrial ecology's `emissions`) times the TCRE's distribution gives a share of warming with its interval.

##### Gaps

- Land carbon is the most uncertain term of the global budget and the one most coupled to vegetation dynamics (Part 1); box models compress it into β and Q₁₀ that are not observable as such.
- The permanent fraction a₀ depends on pulse size and background state; the Joos fit is for a 100 Gt C pulse on a present-day background and should not be applied to very large pulses. {mem}
- Permafrost carbon and its response (the "compost bomb" in `climate::rtipping`) are absent from most RCMs or represented by tuned boxes.
- PyCO2SYS's licence was not checked (GitHub's API limit was reached in this session).

---

#### 4. Ocean Box Models Reduce the Atlantic Overturning to a Fold Whose Existence Is Robust and Whose Position Is Not

##### Takeaway

Stommel's two boxes show that a circulation driven by temperature and opposed by salinity has two stable states and a saddle-node in the freshwater forcing; every later box model (Welander's oscillator, Rahmstorf's Atlantic boxes, Cessi's stochastic form, Gnanadesikan's pycnocline, Wood et al.'s five boxes fitted to a GCM) keeps the fold and changes its position, its width and what controls it. Comprehensive models show the hysteresis too, but its width varies from almost nothing to large, and many CMIP models sit on the monostable side because their freshwater transport at 34° S has the wrong sign. Observation-based estimates of when the AMOC might tip span decades to "not this century", and the uncertainty is dominated by model structure, not by data. The infrastructure holds Stommel–Cessi in Berglund and Gentz's form (`climate::overturning`) and an AMOC rate ramp (`climate::rtipping`); it lacks the classic Stommel form with its exact fold at f = 1/4, Welander's oscillator, Rahmstorf's diagnostic of bistability, and any model with geography.

##### Cited Findings

- Stommel's model: two well-mixed boxes exchanging water at a rate proportional to their density difference, q = k(αΔT − βΔS), with temperature and salinity relaxed or forced at the surface; two stable steady states (thermally driven, salinity driven) coexist over a range of forcing. {abs} [Stommel 1961, Tellus 13:224–230 [V]](https://doi.org/10.1111/j.2153-3490.1961.tb00079.x)
- In the limit of fast temperature relaxation (ΔT fixed), with x = βΔS/(αΔT), f = βF/(k(αΔT)²) and time in units of 1/(kαΔT), the salinity equation is dx/dt = f − |1 − x| x (eq. M). The thermal branch (x < 1) satisfies f = x(1 − x) and exists only for f ≤ 1/4, with the stable root x = (1 − √(1 − 4f))/2; the haline branch (x > 1) satisfies f = x(x − 1) and exists for every f > 0. The system is bistable for 0 < f < 1/4, with a saddle-node at f = 1/4, x = 1/2, where the overturning is half its value without freshwater forcing (derived here).
- The infrastructure's form is Cessi's: exchange Q(Δρ) = 1/τ_d + (q/V)Δρ², reduced on its slow manifold to y' = p − y[1 + η²(y − 1)²], with folds y± = 2/3 ± √(η² − 3)/(3η), bistable for η² > 3, and, at Cessi's η² ≈ 7.5, the freshwater interval [0.964, 1.480] (eq. code, `climate/overturning/overturning.hpp`, citing Berglund and Gentz) {txt}. Cessi's original: {abs} [Cessi 1994, J. Phys. Oceanogr. 24:1911–1920 [V]](https://doi.org/10.1175/1520-0485%281994%29024%3C1911:ASBMOS%3E2.0.CO%3B2).
- Welander's heat–salt model with convective mixing switched on when the upper box becomes denser than the lower gives self-sustained relaxation oscillations ("flip-flops") between convecting and non-convecting states. {abs} [Welander 1982, Dyn. Atmos. Oceans 6:233–242 [V]](https://doi.org/10.1016/0377-0265%2882%2990030-6)
- Rahmstorf's Atlantic box model gives the critical freshwater forcing explicitly and identifies the freshwater transport by the overturning across the Atlantic's southern boundary as the sign that separates monostable from bistable regimes; when the overturning exports freshwater from the Atlantic, the basin is bistable. {abs} [Rahmstorf 1996, Clim. Dyn. 12:799–811 [V]](https://doi.org/10.1007/s003820050144)
- An intercomparison of eleven models of intermediate complexity found hysteresis in all of them, but with widths and positions of the present climate relative to the folds that differ widely. {abs} [Rahmstorf et al. 2005, Geophys. Res. Lett. 32 [V]](https://doi.org/10.1029/2005GL023655)
- Gnanadesikan's model sets the pycnocline depth by a balance of Southern Ocean Ekman transport, eddy return flow, low-latitude diapycnal upwelling and northern sinking, so that the overturning depends on Southern Ocean winds as well as on buoyancy forcing. {abs} [Gnanadesikan 1999, Science 283:2077–2079 [V]](https://doi.org/10.1126/science.283.5410.2077)
- Wood et al. fitted a five-box model to a GCM (FAMOUS) and used it to map the freshwater-forcing thresholds in terms of observable quantities. {abs} [Wood et al. 2019, Clim. Dyn. 53:6815–6834 [V]](https://doi.org/10.1007/s00382-019-04956-1)
- The review of Weijer et al. synthesises the evidence: AMOC bistability exists in models from boxes to GCMs; the freshwater transport indicator suggests bistability in observations; many CMIP models have biased salinity that makes them too stable. {abs} [Weijer et al. 2019, J. Geophys. Res. Oceans 124:5336–5375 [V]](https://doi.org/10.1029/2019JC015083)
- From an SST fingerprint, Caesar et al. inferred a weakening of about 15 % since the mid-twentieth century {abs} [Caesar et al. 2018, Nature 556:191–196 [V]](https://doi.org/10.1038/s41586-018-0006-5); Boers found early-warning signals (rising variance and restoring-rate estimates) in eight AMOC indices {abs} [Boers 2021, Nat. Clim. Change 11:680–688 [V]](https://doi.org/10.1038/s41558-021-01097-4); Ditlevsen and Ditlevsen fitted a stochastic fold normal form to an SST index and estimated a collapse window centred in mid-century {abs} [Ditlevsen and Ditlevsen 2023, Nat. Commun. 14 [V]](https://doi.org/10.1038/s41467-023-39810-w); van Westen et al. found a collapse in CESM under slowly increasing freshwater forcing and proposed the minimum of the overturning's freshwater transport as a physics-based early-warning signal {abs} [van Westen, Kliphuis and Dijkstra 2024, Sci. Adv. 10:eadk1189 [V]](https://doi.org/10.1126/sciadv.adk1189). Ben-Yami et al. showed that uncertainties in the data, the model assumptions and the fingerprints are too large for tipping times to be predicted from historical data {abs} [Ben-Yami et al. 2024, Sci. Adv. 10:eadl4841 [V]](https://doi.org/10.1126/sciadv.adl4841).

##### Inferences

- **Add Stommel's original and its fixed-temperature limit to `climate::overturning`** (derived here), with the exact fold f = 1/4, the half-strength overturning at the fold, and the haline branch, as the first-taught case beside Cessi's. Then Welander's oscillator (a hybrid system with a switch: kinesis's systems with events already hold this class), then Rahmstorf's four-box Atlantic with its freshwater-transport diagnostic.
- **Every AMOC tipping claim should pass through kinesis's three-valued `transitions` verdicts**, which already make Ben-Yami et al.'s point.

##### Gaps

- No box model can say where the real AMOC sits relative to its fold; that depends on salinity biases that GCMs have not resolved. {abs} [Weijer et al. 2019, J. Geophys. Res. Oceans 124:5336–5375 [V]](https://doi.org/10.1029/2019JC015083)
- Box models omit wind-driven gyres, eddies and Southern Ocean dynamics except as parameters; Gnanadesikan's adds the last only as a closure.
- Collapse timing from statistics on short records is contested; the fingerprints themselves (SST in the subpolar gyre) respond to other processes.
- Stommel's fixed-temperature nondimensional form above was derived here from the model's structure, not checked against the 1961 paper's notation.

---

#### 5. ENSO Is Captured by Low-Order Oscillators with Closed-Form Periods, While Its Diversity and Irregularity Need Noise, Seasonality and Intermediate Models

##### Takeaway

Two conceptual mechanisms explain the El Niño–Southern Oscillation's few-year period: the recharge and discharge of equatorial heat content (Jin's recharge oscillator) and the delayed negative feedback of reflected Rossby waves (the Suarez–Schopf and Battisti–Hirst delayed oscillators). Both are two-variable or delay models whose linear periods are closed-form. Irregularity comes from noise and from the annual cycle (frequency locking, the "devil's staircase"); diversity of events (central versus eastern Pacific) needs spatial structure. The Zebiak–Cane intermediate model made the first dynamical ENSO forecasts. The infrastructure has the Suarez–Schopf delayed oscillator inside `climate::memory_lag`, on klimax's delay solver; it lacks the recharge oscillator, any linear inverse model, and any model with spatial structure.

##### Cited Findings

- Jin's recharge oscillator couples eastern Pacific SST anomaly T and western Pacific thermocline depth anomaly h: dT/dt = RT + γh, dh/dt = −rh − αbT, with R = γb − c the Bjerknes growth rate minus damping (eq. M). {abs} [Jin 1997a, J. Atmos. Sci. 54:811–829 [V]](https://doi.org/10.1175/1520-0469%281997%29054%3C0811:AEORPF%3E2.0.CO%3B2), [Jin 1997b, J. Atmos. Sci. 54:830–847 [V]](https://doi.org/10.1175/1520-0469%281997%29054%3C0830:AEORPF%3E2.0.CO%3B2)
- Its eigenvalues are (R − r)/2 ± √((R + r)²/4 − αbγ), so it oscillates when αbγ > (R + r)²/4, with frequency √(αbγ − (R + r)²/4), and is neutral when R = r (derived here). With the commonly used nondimensional parameters c = 1, γ = 0.75, r = 0.25, α = 0.125, b = 2.5μ and time unit two months (eq. M; {mem}), neutrality falls at μ = 2/3 and the period is about 41 months (derived here).
- Burgers et al. fitted the recharge oscillator to observed SST and warm-water volume: a damped oscillator with a period of about four years. {mem} [Burgers, Jin and van Oldenborgh 2005, Geophys. Res. Lett. 32 [V]](https://doi.org/10.1029/2005GL022951)
- The delayed oscillator: dT/dt = T − T³ − αT(t − δ) (Suarez and Schopf, nondimensional, α < 1) {abs} [Suarez and Schopf 1988, J. Atmos. Sci. 45:3283–3287 [V]](https://doi.org/10.1175/1520-0469%281988%29045%3C3283:ADAOFE%3E2.0.CO%3B2); Battisti and Hirst derived a dimensional analogue from a coupled model and showed how the basic state and ocean geometry set the period {abs} [Battisti and Hirst 1989, J. Atmos. Sci. 46:1687–1712 [V]](https://doi.org/10.1175/1520-0469%281989%29046%3C1687:IVIATA%3E2.0.CO%3B2).
- The linear delay equation x' = ax − bx(t − τ) with b > |a| loses stability by a Hopf bifurcation at τ_c = arccos(a/b)/√(b² − a²), with angular frequency √(b² − a²) (standard; derived here). Linearising Suarez–Schopf about T* = √(1 − α) gives a = 3α − 2, b = α; for α = 0.75 the onset is at δ_c = 1.741 with period 8.89 nondimensional units (derived here). `climate::memory_lag` states that it finds "the exact delay-Hopf threshold" for this oscillator {txt}, so these numbers are a direct check.
- The Zebiak–Cane model (shallow-water ocean and Gill-type atmosphere for anomalies on an equatorial β-plane, with a thermocline feedback on SST) produced self-sustained ENSO-like oscillations and was the basis of the first successful ENSO forecasts. {abs} [Zebiak and Cane 1987, Mon. Weather Rev. 115:2262–2278 [V]](https://doi.org/10.1175/1520-0493%281987%29115%3C2262:AMENO%3E2.0.CO%3B2)
- Jin, Neelin and Ghil showed that a coupled model forced by the annual cycle locks to subharmonics in a devil's staircase and becomes chaotic by overlapping resonances, an explanation of ENSO's irregularity without noise. {abs} [Jin, Neelin and Ghil 1994, Science 264:70–72 [V]](https://doi.org/10.1126/science.264.5155.70)
- A linear inverse model (dx/dt = Lx + ξ, L estimated from lagged covariances) reproduces tropical SST anomaly growth by non-normal transient amplification and remains a competitive ENSO forecast baseline. {abs} [Penland and Sardeshmukh 1995, J. Climate 8:1999–2024 [V]](https://doi.org/10.1175/1520-0442%281995%29008%3C1999:TOGOTS%3E2.0.CO%3B2)
- Timmermann et al. review ENSO's complexity: diversity of spatial patterns, asymmetry of El Niño and La Niña, decadal modulation, and the open question of ENSO's response to warming. {abs} [Timmermann et al. 2018, Nature 559:535–545 [V]](https://doi.org/10.1038/s41586-018-0252-6)

##### Inferences

- **A recharge oscillator module** (`climate::variability`, planned in the README) should hold the two-variable linear and nonlinear forms, with the closed-form eigenvalues as a check, and a stochastic version driven by red or multiplicative noise (state-dependent noise, westerly wind bursts) through kinesis's stochastic differentials (Euler–Maruyama and Milstein are there).
- **The delayed oscillator should move from `memory_lag` into `variability`**, on klimax's delay solver.
- **A linear inverse model is general and belongs in tyche** (derived here): it is a continuous-time vector autoregression estimated from lag-0 and lag-τ covariances, L = τ⁻¹ log(C(τ)C(0)⁻¹), whose noise covariance follows from the fluctuation–dissipation relation; tyche holds VARs, kinesis holds linear operators in `induction`. The climate domain would supply the EOF truncation of SST.
- **Zebiak–Cane later**: it needs an equatorial β-plane shallow-water solver and climatologies from the already registered OISST and NCEP-R1 products.

##### Gaps

- Conceptual ENSO models are tuned to observed periods; none predicts ENSO's response to warming, where CMIP models disagree. {abs} [Timmermann et al. 2018, Nature 559:535–545 [V]](https://doi.org/10.1038/s41586-018-0252-6)
- The recharge-oscillator parameter set above is from memory and should be checked against Jin (1997a) before it becomes a fixture.
- The relative roles of noise, nonlinearity and seasonal locking in ENSO's irregularity are not settled.

---

#### 6. Hasselmann's Stochastic Model Is the Null Hypothesis of Climate Variability, and Low-Order Models of the Atmosphere and the Monsoon Show Thresholds That Comprehensive Models May Lack

##### Takeaway

Hasselmann's model, a slow variable integrating fast weather noise, explains red spectra in SST and is the null against which signals and early warnings are tested; it is an Ornstein–Uhlenbeck process with exact moments. Lorenz's 1984 model is the standard three-variable caricature of the mid-latitude jet and eddies, used to test coupled atmosphere–ocean toy systems and data assimilation. Conceptual monsoon models with a moisture–advection feedback have a saddle-node threshold; a GCM study found the monsoon's response to forcing nearly linear instead, which makes the monsoon the clearest case where a conceptual threshold may be an artefact. The infrastructure has the OU process implicitly (kinesis's `transitions` fits stationary linear nulls) and Lorenz-63 in kinesis's catalogue; it lacks Lorenz-84 and any monsoon model.

##### Cited Findings

- Hasselmann proposed that slow climate components integrate short-time-scale weather forcing as a random walk limited by feedback, giving red spectra; in its linear form dT/dt = −λT + ξ(t) with white ξ of spectral density Q, the spectrum is S(ω) = Q/(λ² + ω²) and the stationary variance Q/(2λ) (eq. M). {abs} [Hasselmann 1976, Tellus 28:473–485 [V]](https://doi.org/10.1111/j.2153-3490.1976.tb00696.x)
- Frankignoul and Hasselmann reproduced mid-latitude SST spectra with it, with damping times of months. {abs} [Frankignoul and Hasselmann 1977, Tellus 29:289–305 [V]](https://doi.org/10.1111/j.2153-3490.1977.tb00740.x)
- Lorenz's 1984 model: dx/dt = −y² − z² − ax + aF, dy/dt = xy − bxz − y + G, dz/dt = bxy + xz − z, with the standard chaotic parameters a = 0.25, b = 4, F = 8, G = 1 (eq. M); x is the strength of the westerly jet, y and z the amplitudes of a travelling eddy. {abs} [Lorenz 1984, Tellus A 36:98–110 [V]](https://doi.org/10.3402/tellusa.v36i2.11473)
- Zickfeld et al.'s box model of the Indian monsoon, with a moisture–advection feedback, has a saddle-node: below a threshold in planetary albedo or insolation the monsoon circulation cannot be sustained. {abs} [Zickfeld et al. 2005, Geophys. Res. Lett. 32 [V]](https://doi.org/10.1029/2005GL022771) Levermann et al. reduced it to a single equation showing the threshold's origin {abs} [Levermann et al. 2009, Proc. Natl. Acad. Sci. 106:20572–20577 [V]](https://doi.org/10.1073/pnas.0901414106).
- Boos and Storelvmo found the mean monsoon strength in a GCM responds nearly linearly to a wide range of radiative forcings, with no threshold, arguing that the box models' threshold arises from omitted terms of the energy budget. {abs} [Boos and Storelvmo 2016, PNAS 113:1510–1515 [V]](https://doi.org/10.1073/pnas.1517143113)
- Ghil and Lucarini review climate variability as a problem of nonequilibrium statistical mechanics and dynamical systems (response theory, pullback attractors, the hierarchy of models). {abs} [Ghil and Lucarini 2020, Rev. Mod. Phys. 92 [V]](https://doi.org/10.1103/RevModPhys.92.035002)

##### Inferences

- **Add Lorenz-84 to kinesis's catalogue** (it is a three-component flow, the catalogue's own category), with its source; a coupled Lorenz-84–ocean box toy (an atmosphere driving a slow Stommel ocean) is the smallest test of `kinesis::coupling` across time scales (derived here).
- **Hasselmann's model is already the null of `kinesis::transitions` and of `climate::attribution`'s AR(1) noise**; the climate domain should state that identity in its theory note, with the exact spectrum as a check of any spectral estimator (tyche's multitaper spectra, calx's `signal`).
- **The monsoon is a negative control** (derived here): a conceptual model with a threshold (Zickfeld) and a GCM without one (Boos and Storelvmo) is exactly the case where `kinesis::transitions` must not report a fold from a record that does not show slowing. A monsoon box model belongs in `climate::variability`, labelled with the dispute.

##### Gaps

- Whether monsoons have thresholds in nature is disputed; palaeorecords of abrupt monsoon shifts are read both ways {abs} [Boos and Storelvmo 2016, PNAS 113:1510–1515 [V]](https://doi.org/10.1073/pnas.1517143113), [Levermann et al. 2009, Proc. Natl. Acad. Sci. 106:20572–20577 [V]](https://doi.org/10.1073/pnas.0901414106).
- Hasselmann's model assumes white forcing and linear damping; multiplicative (state-dependent) noise changes skewness and extremes, and the fluctuation–dissipation relation it implies fails for some modes.
- Lorenz-84's parameter set and equations are given from memory (eq. M) and should be checked against the paper.

---


#### 7. Sea-Ice Models Run from a Seasonally Forced Column with a Disputed Bifurcation to a Thickness Distribution Advected by Ice Dynamics, and the Infrastructure Holds None of Them

##### Takeaway

Sea ice matters through a growth rate that falls with thickness (stabilising), an albedo that amplifies loss, and a thickness distribution, moved and ridged by the wind, that sets the open water. Conceptual models resolve the first two in a seasonally forced column and ask whether summer Arctic ice has a tipping point. The answer is model-dependent, and the weight of evidence is now that summer loss is reversible and closely proportional to cumulative emissions. Comprehensive models resolve all three with a thickness distribution. The infrastructure has no sea ice at all: the README places it in a planned cryosphere domain (field, on geodesy, priority 3.4).

##### Cited Findings

- Maykut and Untersteiner built the first one-dimensional thermodynamic model of perennial Arctic ice, with brine pockets storing latent heat, snow and seasonal forcing; it gave an equilibrium thickness of about 3 m and a strong sensitivity to the ocean heat flux and to albedo. {abs} [Maykut and Untersteiner 1971, J. Geophys. Res. 76:1550–1575 [V]](https://doi.org/10.1029/JC076i006p01550)
- Semtner reduced it to a "zero-layer" and a three-layer model cheap enough for climate models; the zero-layer model, with a linear temperature profile and no heat capacity, is still the default in many reduced models. {abs} [Semtner 1976, J. Phys. Oceanogr. 6:379–389 [V]](https://doi.org/10.1175/1520-0485%281976%29006%3C0379:AMFTTG%3E2.0.CO%3B2)
- Thorndike et al. introduced the ice thickness distribution g(h), the fraction of area with thickness in (h, h + dh), obeying ∂g/∂t = −∇·(g**u**) − ∂(fg)/∂h + ψ, with f(h) the thermodynamic growth rate and ψ the redistribution by ridging and opening (eq. M). {abs} [Thorndike et al. 1975, J. Geophys. Res. 80:4501–4513 [V]](https://doi.org/10.1029/JC080i033p04501)
- Thorndike's toy model links the growth rate to the longwave balance and gives an equilibrium thickness and its sensitivity in closed form, the simplest model with a thickness–growth feedback. {abs} [Thorndike 1992, J. Geophys. Res. Oceans 97:9401–9410 [V]](https://doi.org/10.1029/92JC00695)
- Eisenman and Wettlaufer wrote a column model in one variable, the energy per unit area E (sensible heat of the mixed layer when E > 0, latent deficit of the ice, h = −E/L_i, when E < 0), seasonally forced. In it the loss of perennial ice is smooth, and a bifurcation appears only at the loss of winter ice, where the ice–albedo feedback is no longer opposed by the thickness–growth feedback. {abs} [Eisenman and Wettlaufer 2009, Proc. Natl. Acad. Sci. 106:28–32 [V]](https://doi.org/10.1073/pnas.0806887106)
- Eisenman showed that the bifurcation structure of such models depends on how the albedo is smoothed across the ice edge and on the representation of the seasonal cycle. {abs} [Eisenman 2012, J. Geophys. Res. Atmos. 117 [V]](https://doi.org/10.1029/2011JD016164); Wagner and Eisenman (§1) found that the bistability vanishes when meridional transport and the seasons are both resolved. {abs} [Wagner and Eisenman 2015, J. Climate 28:3998–4014 [V]](https://doi.org/10.1175/JCLI-D-14-00654.1)
- Notz argued from models and physics that summer Arctic sea-ice loss has no tipping point, while the loss of winter ice and of ice sheets may. {abs} [Notz 2009, Proc. Natl. Acad. Sci. 106:20590–20595 [V]](https://doi.org/10.1073/pnas.0902356106)
- Notz and Stroeve found that September Arctic sea-ice area has fallen linearly with cumulative CO₂ emissions, about 3 m² per tonne, which implies reversibility and makes the remaining budget to an ice-free September a matter of emissions, not of a threshold. {abs} [Notz and Stroeve 2016, Science 354:747–750 [V]](https://doi.org/10.1126/science.aag2345)
- The SIMIP community found that CMIP6 models simulate the observed loss better than CMIP5 but still struggle to match area and sensitivity together; most project practically ice-free Septembers (below 10⁶ km²) before 2050 in many scenarios. {mem} [SIMIP Community (Notz et al.) 2020, Geophys. Res. Lett. 47 [V]](https://doi.org/10.1029/2019GL086749)
- Eisenman, Untersteiner and Wettlaufer showed that GCMs simulated plausible Arctic ice while carrying longwave cloud biases far larger than the forcing that would melt it, compensated by tuning; a good present-day sea-ice simulation is therefore no evidence of a good sensitivity. {abs} [Eisenman, Untersteiner and Wettlaufer 2007, Geophys. Res. Lett. 34 [V]](https://doi.org/10.1029/2007GL029914)
- The CICE Consortium's CICE and Icepack (github.com/CICE-Consortium) are the community sea-ice models with thickness categories, mushy-layer thermodynamics and elastic–viscous–plastic dynamics; GitHub reports their licence as unrecognised (NOASSERTION), and it was not read. [S]

##### Inferences

- **Stefan's law is the smallest fixture** (derived here): for ice of conductivity k_i growing on water at the freezing point under a surface held at T_s, h² = h₀² + (2k_i/(ρ_i L_f)) ∫(T_f − T_s) dt. With k_i = 2.03 W m⁻¹ K⁻¹, ρ_i = 917 kg m⁻³, L_f = 3.34 × 10⁵ J kg⁻¹ and 4000 freezing degree-days, h = 2.14 m from h₀ = 0. Lebedev's empirical law h = 1.33 FDD^0.58 cm (eq. M) gives 1.63 m for the same winter. The difference (snow insulation, ocean heat) is what the Maykut–Untersteiner model adds.
- **The Eisenman–Wettlaufer column belongs in kinesis's catalogue** as a periodically forced flow (`kinesis` holds Floquet multipliers through physis). Its annual Poincaré map and the fold of its periodic orbit are a direct test of `kinesis::transitions` on a non-autonomous system with a seasonal cycle, which no present check covers (derived here).
- **The proportionality of ice area to cumulative emissions is a check for `climate::memory_lag`**: any reduced model claiming to carry the cryosphere should reproduce about 3 m² t⁻¹ over 1953–2015 when driven by historical emissions. As it is, `memory_lag`'s cryosphere is a single relaxing anomaly I, not sea ice (derived here).
- **Placement.** Sea-ice thermodynamics names the Earth's ice and belongs to the planned cryosphere domain; the thickness distribution is a transport equation in a non-spatial coordinate (h) and needs only physis's conservative transport (`continuum`'s kinematic waves) and kinesis's `balance`; the elastic–viscous–plastic rheology is continuum mechanics and belongs in physis.

##### Gaps

- Whether the loss of winter Arctic ice has a bifurcation remains model-dependent; observations cannot test it before it happens.
- Snow on sea ice, melt ponds and floe-size distributions are the main structural uncertainties of the column models and are absent from the conceptual ones.
- Antarctic sea ice, which grew until 2015 and then fell sharply, is not explained by any conceptual model surveyed here.
- The SIMIP projection is from memory.

---

#### 8. Ice-Sheet Dynamics Rests on Glen's Law and the Shallow-Ice Approximation, Whose Exact Solutions Make Verification Possible, While the Marine Instability Makes Projections Depend on the Grounding Line

##### Takeaway

An ice sheet is a shear-thinning fluid on a deformable bed. Under the shallow-ice approximation (SIA) the thickness obeys a degenerate nonlinear diffusion equation with exact similarity solutions (Halfar) and exact manufactured solutions with thermocoupling (Bueler et al.), so that a solver can be verified, not only compared. Fast ice streams and floating shelves need membrane stresses (the shallow-shelf approximation, SSA). Where the bed deepens inland, the grounding-line flux grows steeply with depth (Schoof), so the grounding line has no stable position on a retrograde bed: the marine ice-sheet instability. The infrastructure holds no ice-sheet model; `climate::memory_lag` has a scalar cryosphere anomaly with a millennial time constant.

##### Cited Findings

- Glen established from laboratory creep tests that ice deforms as ε̇ = Aτⁿ, n ≈ 3, with A depending on temperature; it is the constitutive law of every ice-sheet model. {abs} [Glen 1955, Proc. R. Soc. Lond. A 228:519–538 [V]](https://doi.org/10.1098/rspa.1955.0066)
- Under the SIA the thickness H obeys ∂H/∂t = ∇·(D∇s) + M, with surface s = b + H, accumulation M and D = 2A(ρg)ⁿ H^{n+2} |∇s|^{n−1}/(n + 2) (eq. M); the equation degenerates where H → 0 and where ∇s → 0.
- Halfar found the similarity solution for a dome on a flat bed without accumulation: for n = 3, H(r, t) = H₀ (t₀/t)^{1/9} [1 − ((t₀/t)^{1/18} r/R₀)^{4/3}]^{3/7} (eq. M; the exponents 1/9, 1/18, 4/3 and 3/7 re-derived here from the scaling of the equation). {abs} [Halfar 1981, J. Geophys. Res. Oceans 86:11065–11072 [V]](https://doi.org/10.1029/JC086iC11p11065)
- Bueler et al. gave exact solutions of the isothermal SIA (including Halfar's as a test) and then of the thermocoupled SIA, with which a model's error can be measured against the truth and its convergence rate found. {abs} [Bueler et al. 2005, J. Glaciol. 51:291–306 [V]](https://doi.org/10.3189/172756505781829449); [Bueler et al. 2007, J. Glaciol. 53:499–516 [V]](https://doi.org/10.3189/002214307783258396)
- The EISMINT intercomparison set benchmark experiments for three-dimensional thermomechanical ice-sheet models; models agreed on geometry and differed in basal temperature and in the "spokes" of cold ice that thermomechanical coupling can produce. {abs} [Huybrechts et al. 1996, Ann. Glaciol. 23:1–12 [V]](https://doi.org/10.3189/S0260305500013197)
- Weertman argued that a marine ice sheet on a bed sloping down inland cannot be stable. {abs} [Weertman 1974, J. Glaciol. 13:3–11 [V]](https://doi.org/10.3189/S0022143000023327); Schoof proved by boundary-layer analysis that the grounding-line flux is q = [A(ρ_i g)^{n+1}(1 − ρ_i/ρ_w)ⁿ/(4ⁿC)]^{1/(m+1)} h_g^{(m+n+3)/(m+1)} for a sliding law with exponent m and coefficient C (eq. M), so that steady grounding lines on retrograde beds are unstable and hysteresis follows. {abs} [Schoof 2007, J. Geophys. Res. Earth Surf. 112 [V]](https://doi.org/10.1029/2006JF000664) With m = 1/3, n = 3 the exponent of h_g is 4.75 (derived here).
- MISMIP showed that models with coarse grids or without membrane stresses at the grounding line did not reproduce the analytic reversibility; resolution of a few hundred metres near the grounding line, or sub-grid interpolation, is needed. {abs} [Pattyn et al. 2012, The Cryosphere 6:573–588 [V]](https://doi.org/10.5194/tc-6-573-2012)
- Oerlemans built a vertically integrated ice-sheet model with isostatic bedrock and showed that the bedrock's delayed response can give internal oscillations of glacial length. {abs} [Oerlemans 1981, Tellus 33:1–11 [V]](https://doi.org/10.1111/j.2153-3490.1981.tb01726.x)
- PISM combines the SIA and the SSA as a hybrid ("sliding law + SIA") on a regular grid, with an enthalpy formulation; PISM-PIK adds calving, a sub-grid grounding line and a parametrisation of shelves for Antarctica. {abs} [Bueler and Brown 2009, J. Geophys. Res. Earth Surf. 114 [V]](https://doi.org/10.1029/2008JF001179); [Winkelmann et al. 2011, The Cryosphere 5:715–726 [V]](https://doi.org/10.5194/tc-5-715-2011) PISM is open source under GPL-3.0 ([github.com/pism/pism](https://github.com/pism/pism), GPL-3.0 [V]).
- Robinson, Calov and Ganopolski found the Greenland ice sheet multistable, with a threshold for its loss at a global warming of about 1.6 K (range 0.8–3.2 K). {abs} [Robinson, Calov and Ganopolski 2012, Nat. Clim. Change 2:429–432 [V]](https://doi.org/10.1038/nclimate1449)
- Garbe et al. traced the Antarctic ice sheet's hysteresis with PISM: West Antarctica is lost beyond about 2 K of sustained warming, and the loss is not reversed by cooling to preindustrial temperature. {mem} [Garbe et al. 2020, Nature 585:538–544 [V]](https://doi.org/10.1038/s41586-020-2727-5)
- DeConto and Pollard added hydrofracture and ice-cliff failure (the marine ice-cliff instability) and projected a much larger Antarctic contribution; the mechanism and its calibration are disputed. {abs} [DeConto and Pollard 2016, Nature 531:591–597 [V]](https://doi.org/10.1038/nature17145)
- ISMIP6's Antarctic projections for 2100 span both signs under high emissions, dominated by ocean melt; Greenland's are a few to about fifteen centimetres. {mem} [Seroussi et al. 2020, The Cryosphere 14:3033–3070 [V]](https://doi.org/10.5194/tc-14-3033-2020); [Goelzer et al. 2020, The Cryosphere 14:3071–3096 [V]](https://doi.org/10.5194/tc-14-3071-2020) Edwards et al. emulated them statistically. {abs} [Edwards et al. 2021, Nature 593:74–82 [V]](https://doi.org/10.1038/s41586-021-03302-y)

##### Inferences

- **Halfar's dome is the fixture for any nonlinear diffusion solver in the infrastructure**, not only for ice (derived here). Its volume is conserved exactly, its radius grows as t^{1/18}, its central thickness falls as t^{−1/9}; a finite-volume solver on kinesis's `balance` graph of cells, or physis's `continuum`, should reproduce these exponents and Bueler et al.'s convergence rates.
- **Two steady profiles give closed-form checks** (derived here). Nye's perfectly plastic profile H = √(2τ₀(L − x)/(ρ_i g)) (eq. M) with τ₀ = 100 kPa, ρ_i = 910 kg m⁻³ and L − x = 1000 km gives H = 4.73 km at the divide, the order of the East Antarctic summit. Vialov's profile for uniform accumulation, H = H₀[1 − (r/L)^{(n+1)/n}]^{n/(2n+2)} (eq. M), has exponents 4/3 and 3/8 for n = 3.
- **Schoof's flux makes a one-dimensional marine ice-sheet model a fold problem.** A flowline model with Schoof's grounding-line condition reduces to an algebraic balance of accumulation and flux, whose folds on an overdeepened bed are exact; it is the natural fourth canonical example for `kinesis::transitions` beside the energy balance, the overturning and the compost bomb (derived here).
- **Placement.** Glen's law, the SIA and the SSA are continuum mechanics of a power-law fluid and belong in physis (`continuum`); the beds, the climate forcing, calving and the ice sheets themselves name the Earth and belong in the planned cryosphere domain. PISM's GPL-3.0 licence forbids linking it into the MIT libraries; it could run as a separate program behind a file interface.

##### Gaps

- Basal sliding laws (Weertman, Coulomb, regularised Coulomb) and ocean-induced melting are the largest uncertainties and are not constrained by theory.
- The marine ice-cliff instability is neither confirmed nor excluded by observations.
- Garbe et al.'s thresholds and the ISMIP6 ranges are from memory.
- The coupling of ice sheets to the solid Earth (glacial isostatic adjustment, which the geophysics domain's PREM could support) is not surveyed here.

---

#### 9. Orbital Forcing Is Computable to Myr from Published Series, and Glacial Cycles Are Modelled as Forced Relaxation Oscillators Whose Phase Is Paced, Not Determined, by Insolation

##### Takeaway

Eccentricity (about 100 and 400 kyr), obliquity (41 kyr) and precession (19–23 kyr) vary predictably. Berger's trigonometric series give them to about a million years; Laskar's numerical solutions give them to about 50 Myr, beyond which the chaos of the inner Solar System forbids a deterministic solution. From them, daily insolation at any latitude and day follows from spherical trigonometry. The late Pleistocene's 100-kyr glacial cycles are not a linear response to insolation, which has little power at 100 kyr. Conceptual models make them a relaxation oscillation, or a sequence of threshold transitions, whose timing insolation paces. The infrastructure has no orbital elements beyond DE440's 1849–2150, and no insolation function.

##### Cited Findings

- Hays, Imbrie and Shackleton found spectral peaks near 23, 42 and 100 kyr in deep-sea δ¹⁸O and radiolarian records, the "pacemaker" evidence for Milankovitch forcing. {abs} [Hays, Imbrie and Shackleton 1976, Science 194:1121–1132 [V]](https://doi.org/10.1126/science.194.4270.1121)
- Berger gave trigonometric series for eccentricity, obliquity and the longitude of perihelion, with insolation over the last million years. {abs} [Berger 1978, J. Atmos. Sci. 35:2362–2367 [V]](https://doi.org/10.1175/1520-0469%281978%29035%3C2362:LTVODI%3E2.0.CO%3B2) Berger and Loutre extended them over 10 Myr. {abs} [Berger and Loutre 1991, Quat. Sci. Rev. 10:297–317 [V]](https://doi.org/10.1016/0277-3791%2891%2990033-Q)
- Laskar et al.'s La2004 solution is accurate to about 40–50 Myr {abs} [Laskar et al. 2004, Astron. Astrophys. 428:261–285 [V]](https://doi.org/10.1051/0004-6361:20041335); chaos in the inner Solar System limits any solution to about 50–60 Myr (La2010). {abs} [Laskar et al. 2011, Astron. Astrophys. 532:A89 [V]](https://doi.org/10.1051/0004-6361/201116836)
- Daily mean insolation at the top of the atmosphere is Q̄ = (S₀/π)(1 + e cos(λ − ϖ))²/(1 − e²)² [h₀ sin φ sin δ + cos φ cos δ sin h₀], with cos h₀ = −tan φ tan δ (h₀ = π in polar day, 0 in polar night) and sin δ = sin ε sin λ, λ the true solar longitude and ϖ the longitude of perihelion measured from the moving equinox (eq. M).
- Imbrie and Imbrie modelled ice volume as dV/dt = (x − V)/T_m with T_m = T_mean(1 ∓ b) for growth and decay, b = 0.6, T_mean = 17 kyr, x summer insolation; it fits the last 150 kyr well but leaves the 100-kyr power unexplained (eq. M). {abs} [Imbrie and Imbrie 1980, Science 207:943–953 [V]](https://doi.org/10.1126/science.207.4434.943)
- Saltzman and Maasch built a three-variable model of global ice, atmospheric CO₂ and deep-ocean state with a slowly declining CO₂ forcing; a Hopf bifurcation gives a free 100-kyr oscillation and reproduces the mid-Pleistocene transition from 41-kyr to 100-kyr cycles. {abs} [Saltzman and Maasch 1990, Trans. R. Soc. Edinb. Earth Sci. 81:315–325 [V]](https://doi.org/10.1017/S0263593300020824); [Saltzman and Maasch 1991, Clim. Dyn. 5:201–210 [V]](https://doi.org/10.1007/BF00210005)
- Paillard's model of three regimes (interglacial, mild glacial, full glacial) with threshold transitions on insolation and ice volume reproduces the timing of the last million years' terminations. {abs} [Paillard 1998, Nature 391:378–381 [V]](https://doi.org/10.1038/34891) Paillard and Parrenin made the thresholds physical through Antarctic ice and deep-water formation. {abs} [Paillard and Parrenin 2004, Earth Planet. Sci. Lett. 227:263–271 [V]](https://doi.org/10.1016/j.epsl.2004.08.023)
- Crucifix reviewed the conceptual models as oscillators, relaxation oscillators and excitable systems; insolation can synchronise or pace them, and models of quite different physics give similar fits, so that the fit of a conceptual model is weak evidence for its mechanism. {abs} [Crucifix 2012, Phil. Trans. R. Soc. A 370:1140–1165 [V]](https://doi.org/10.1098/rsta.2011.0315)
- Ganopolski and Calov reproduced the 100-kyr cycles in CLIMBER-2 with ice sheets, the terminations needing CO₂ feedback and dust on snow. {abs} [Ganopolski and Calov 2011, Clim. Past 7:1415–1425 [V]](https://doi.org/10.5194/cp-7-1415-2011) Ganopolski, Winkelmann and Schellnhuber found a critical relation between summer insolation and CO₂ for glacial inception, from which they argued the next inception is postponed by at least 50 kyr under natural CO₂ and by far longer under anthropogenic emissions. {abs} [Ganopolski, Winkelmann and Schellnhuber 2016, Nature 529:200–203 [V]](https://doi.org/10.1038/nature16494)
- The LR04 stack averages 57 benthic δ¹⁸O records over 5.3 Myr on an age model tuned to a simple ice model. {abs} [Lisiecki and Raymo 2005, Paleoceanography 20 [V]](https://doi.org/10.1029/2004PA001071) Westerhold et al.'s CENOGRID gives an astronomically dated benthic record over 66 Myr. {abs} [Westerhold et al. 2020, Science 369:1383–1387 [V]](https://doi.org/10.1126/science.aba6853)
- The EPICA Dome C core gave eight glacial cycles (740 kyr), later 800 kyr of temperature and of CO₂; Bereiter et al. revised the CO₂ composite. {abs} [EPICA community members 2004, Nature 429:623–628 [V]](https://doi.org/10.1038/nature02599); [Jouzel et al. 2007, Science 317:793–796 [V]](https://doi.org/10.1126/science.1141038); [Lüthi et al. 2008, Nature 453:379–382 [V]](https://doi.org/10.1038/nature06949); [Bereiter et al. 2015, Geophys. Res. Lett. 42:542–549 [V]](https://doi.org/10.1002/2014GL061957)

##### Inferences

- **Insolation has exact fixtures** (derived here). For a circular orbit (e = 0) at an equinox (δ = 0), the equator receives S₀/π = 433.2 W m⁻² for S₀ = 1361 W m⁻². At a pole at the solstice (δ = ε = 23.44°, polar day, h₀ = π) it receives S₀ sin ε = 541.4 W m⁻², more than the equator. Averaging max(sin ε sin λ, 0) over a circular orbit gives the pole's annual mean S₀ sin ε/π = 172.3 W m⁻², exactly. Cases with e > 0 are checked best numerically against climlab's implementation (MIT), which follows Berger 1978.
- **An orbital module is the single most-needed piece of palaeoclimate in the infrastructure.** It needs Berger's 1978 series (coefficients printed in the paper, so implementable without a licence question) for ±1 Myr; Laskar's La2004 or La2010 tables for longer spans (downloadable from IMCCE, terms of reuse not stated: flag before fetching); and the insolation formula with a choice of calendar (true longitude or fixed-day, which differ by days at high eccentricity). The series and tables are the Earth's orbit and belong in the astronomy domain; the insolation at the top of the atmosphere names the climate's forcing and belongs in the climate domain (derived here).
- **Imbrie and Imbrie, Saltzman and Paillard are kinesis declarations with a forcing input.** The first is a linear relaxation with switching rate, solvable by quadrature; the second a three-variable flow with a Hopf point under slow forcing, a test of `kinesis::transitions` on a Hopf rather than a fold; the third a hybrid system with events, which kinesis already supports.
- **The LR04 stack is a small record (about 2,100 rows, 5.3 Myr) that every conceptual model should be scored against, with the tuning caveat stated**: its age model was tuned to an ice model, so fitting a model to it is partly circular (derived here).

##### Gaps

- No model explains from first principles why the dominant period changed near 1 Myr; regolith removal, CO₂ decline and ice-sheet dynamics each have advocates.
- Whether terminations follow obliquity, precession or both is debated, and the answer depends on the age models of the records used.
- The insolation formula above and Imbrie and Imbrie's parameters are given from memory (eq. M).
- Laskar's tables' terms of reuse and the IMCCE distribution were not checked.

---

#### 10. Models of Intermediate Complexity Fill the Gap Between Boxes and GCMs, and the Long-Term Commitments They Compute Are Their Distinctive Product

##### Takeaway

An Earth system model of intermediate complexity (EMIC) resolves the components of a GCM, coarsely: a statistical-dynamical or energy–moisture atmosphere, a zonally averaged or frictional-geostrophic ocean, and dynamic vegetation, carbon and ice sheets. It does so cheaply enough to run for tens of thousands of years or in large ensembles. EMICs computed the long tail of the airborne fraction, the millennial commitment of sea level and the zero-emissions commitment (ZEC). They also run the glacial cycles (§9). The infrastructure has nothing between its boxes and the GCM forecasts it reads. The closest it comes is `climate::geochem_sphere`, which couples a diffusive zonal-band climate to chemistry on the sphere: a speculative, ungraded construction, not a calibrated EMIC.

##### Cited Findings

- Claussen et al. defined EMICs by their place in a spectrum of integration (how many components interact), number of processes and detail of description, between conceptual models and GCMs. {abs} [Claussen et al. 2002, Clim. Dyn. 18:579–586 [V]](https://doi.org/10.1007/s00382-001-0200-1)
- CLIMBER-2 couples a 2.5-dimensional statistical-dynamical atmosphere to a zonally averaged ocean in three basins, at about 10° × 51° resolution, fast enough for glacial cycles. {abs} [Petoukhov et al. 2000, Clim. Dyn. 16:1–17 [V]](https://doi.org/10.1007/PL00007919) Its successor CLIMBER-X v1.0 has a 5° × 5° grid, a frictional-geostrophic three-dimensional ocean, sea ice, land and vegetation, simulating about 10,000 years a day. {abs} [Willeit et al. 2022, Geosci. Model Dev. 15:5905–5948 [V]](https://doi.org/10.5194/gmd-15-5905-2022) CLIMBER-X is open source under GPL-3.0 ([github.com/cxesmc/climber-x](https://github.com/cxesmc/climber-x), GPL-3.0 [V]).
- LOVECLIM 1.2 couples a quasi-geostrophic atmosphere (ECBilt), an ocean GCM with sea ice (CLIO), vegetation, carbon and ice sheets. {abs} [Goosse et al. 2010, Geosci. Model Dev. 3:603–633 [V]](https://doi.org/10.5194/gmd-3-603-2010) Its licence was not checked.
- The UVic Earth System Climate Model couples an energy–moisture balance atmosphere to a full ocean GCM, sea ice and land carbon {abs} [Weaver et al. 2001, Atmos.-Ocean 39:361–428 [V]](https://doi.org/10.1080/07055900.2001.9649686); version 2.10 added permafrost carbon and an updated ocean biogeochemistry {abs} [Mengis et al. 2020, Geosci. Model Dev. 13:4183–4204 [V]](https://doi.org/10.5194/gmd-13-4183-2020).
- GENIE's C-GOLDSTEIN ocean is frictional-geostrophic with an energy–moisture atmosphere {abs} [Edwards and Marsh 2005, Clim. Dyn. 24:415–433 [V]](https://doi.org/10.1007/s00382-004-0508-8); cGENIE adds ocean carbonate chemistry and sediments for long-timescale carbon cycling. {abs} [Ridgwell et al. 2007, Biogeosciences 4:87–104 [V]](https://doi.org/10.5194/bg-4-87-2007) The "muffin" release is open source under MIT ([github.com/derpycode/cgenie.muffin](https://github.com/derpycode/cgenie.muffin), MIT [V]).
- In an intercomparison of EMICs on millennial time scales, 15–40 % of emitted CO₂ remained airborne after 1,000 years, warming persisted with little decline after emissions stopped, and sea-level rise from thermal expansion continued for centuries. {mem} [Eby et al. 2013, Clim. Past 9:1111–1140 [V]](https://doi.org/10.5194/cp-9-1111-2013)
- ZECMIP found the zero-emissions commitment 50 years after a 1,000 PgC pulse to lie between about −0.36 and +0.29 K across models (EMICs and ESMs), with a mean near zero, so that warming stops roughly when CO₂ emissions stop. {mem} [MacDougall et al. 2020, Biogeosciences 17:2987–3016 [V]](https://doi.org/10.5194/bg-17-2987-2020)

##### Inferences

- **An EMIC is not the infrastructure's task; a reduced zonal model is** (derived here). North's diffusive EBM (§1) per hemisphere, coupled to a Stommel–Cessi overturning (`climate::overturning`) through the meridional temperature gradient, and to Joos's carbon IRF (§3), would be a "conceptual EMIC" of perhaps three hundred lines. It would have exact sub-cases (each component's closed forms) for verification, and could reproduce the qualitative ZEC and TCRE results as checks against Eby et al. and MacDougall et al.
- **ZEC ≈ 0 and the TCRE are emergent checks for `climate::memory_lag`**: its header claims ZEC and committed warming. A pulse of 1,000 PgC should give a ZEC within ZECMIP's range, and a 1 % yr⁻¹ ramp a TCRE in AR6's likely range of 1.0–2.3 K per 1,000 PgC (the range given from memory; checked in AR6 Ch. 5 before use).
- **Licences decide how an EMIC is used** (derived here). CLIMBER-X (GPL-3.0) can be run as a separate program fed through files, never linked into an MIT library. cGENIE (MIT) could in principle be wrapped, though it is Fortran and large. Neither belongs in the core: both belong at the edge, as a work's engine.

##### Gaps

- EMICs are calibrated and evaluated against GCMs and the observed record; their structural differences (zonal ocean versus three-dimensional) are not systematically tested.
- The ZECMIP and Eby et al. ranges above are given from memory.
- The coupling of EMICs to ice sheets and permafrost is where their projections diverge most, and those components are least constrained.

---

#### 11. Comprehensive Climate Models Are Coordinated Through CMIP, and Their Spread in Sensitivity, Not Their Resolution, Is What a Reduced Model Must Carry

##### Takeaway

GCMs and ESMs solve the primitive equations with parametrised clouds, convection, turbulence and radiation, and ESMs add interactive carbon. CMIP coordinates their experiments; CMIP7's design makes the assessment runs continuous. In CMIP6, a subset of models had equilibrium sensitivities above 5 K that the observed warming does not support: the "hot model" problem. Using the ensemble as a democracy of models is therefore wrong. The ensemble should be weighted, or its members screened, by observational constraints. Held's hierarchy argument sets the infrastructure's role. Understanding comes from a ladder of models, from boxes through dry dynamical cores and aquaplanets to ESMs. The infrastructure can hold the lower rungs and read the upper ones; it should not try to build a GCM.

##### Cited Findings

- Held argued that the gap between simulation and understanding in climate science must be closed by a hierarchy of models, each linked to the next, as in biology's model organisms. {abs} [Held 2005, Bull. Amer. Meteor. Soc. 86:1609–1614 [V]](https://doi.org/10.1175/BAMS-86-11-1609)
- Held and Suarez's benchmark replaces all physics in a dry dynamical core by Newtonian relaxation to T_eq(φ, p) = max{200 K, [315 K − ΔT_y sin²φ − Δθ_z ln(p/p₀) cos²φ](p/p₀)^κ}, with ΔT_y = 60 K and Δθ_z = 10 K, and Rayleigh friction below σ = 0.7 (eq. M), so that dynamical cores can be compared by their climates. {abs} [Held and Suarez 1994, Bull. Amer. Meteor. Soc. 75:1825–1830 [V]](https://doi.org/10.1175/1520-0477%281994%29075%3C1825:APFTIO%3E2.0.CO%3B2)
- Isca is a framework for building idealised models of the hierarchy (dry, moist, aquaplanet, other planets) on GFDL's spectral core. {abs} [Vallis et al. 2018, Geosci. Model Dev. 11:843–859 [V]](https://doi.org/10.5194/gmd-11-843-2018) It is open source under GPL-3.0 ([github.com/ExeClim/Isca](https://github.com/ExeClim/Isca), GPL-3.0 [V]).
- CMIP6's design: the DECK (pre-industrial control, abrupt quadrupling of CO₂, a 1 % yr⁻¹ CO₂ ramp, AMIP), historical simulations, and endorsed MIPs. {abs} [Eyring et al. 2016, Geosci. Model Dev. 9:1937–1958 [V]](https://doi.org/10.5194/gmd-9-1937-2016) ScenarioMIP's SSP–RCP scenarios {abs} [O'Neill et al. 2016, Geosci. Model Dev. 9:3461–3482 [V]](https://doi.org/10.5194/gmd-9-3461-2016) and their projections, warmer than CMIP5's for the same forcing because of higher sensitivity in some models {abs} [Tebaldi et al. 2021, Earth Syst. Dynam. 12:253–293 [V]](https://doi.org/10.5194/esd-12-253-2021).
- CMIP7's design adds an Assessment Fast Track and runs the evaluation continuously. {abs} [Dunne et al. 2025, Geosci. Model Dev. 18:6671–6700 [V]](https://doi.org/10.5194/gmd-18-6671-2025)
- CMIP6 models' effective sensitivities span about 1.8–5.6 K, with more models above 4.5 K than in CMIP5, mostly from stronger extratropical low-cloud feedbacks. {abs} [Zelinka et al. 2020, Geophys. Res. Lett. 47:e2019GL085782 [V]](https://doi.org/10.1029/2019GL085782); [Meehl et al. 2020, Sci. Adv. 6:eaba1981 [V]](https://doi.org/10.1126/sciadv.aba1981)
- Tokarska et al. found that models with high sensitivity overestimate the warming since the 1980s, and constrained future warming by past warming. {abs} [Tokarska et al. 2020, Sci. Adv. 6:eaaz9549 [V]](https://doi.org/10.1126/sciadv.aaz9549) Hausfather et al. warned against averaging the "hot models" with the rest. {abs} [Hausfather et al. 2022, Nature 605:26–29 [V]](https://doi.org/10.1038/d41586-022-01192-2)
- Model tuning (choosing uncertain parameters to match the top-of-atmosphere balance, the historical warming or other targets) is widespread and seldom documented. {abs} [Hourdin et al. 2017, Bull. Amer. Meteor. Soc. 98:589–602 [V]](https://doi.org/10.1175/BAMS-D-15-00135.1)
- Large ensembles of single models separate internal variability from the forced response: CESM-LE's 40 members {abs} [Kay et al. 2015, Bull. Amer. Meteor. Soc. 96:1333–1349 [V]](https://doi.org/10.1175/BAMS-D-13-00255.1) and the multi-model collection of large ensembles {abs} [Deser et al. 2020, Nat. Clim. Change 10:277–286 [V]](https://doi.org/10.1038/s41558-020-0731-2).
- DYAMOND compared global storm-resolving models at kilometre scale over 40 days. {abs} [Stevens et al. 2019, Prog. Earth Planet. Sci. 6 [V]](https://doi.org/10.1186/s40645-019-0304-z) CPMIP defined measures of models' computational performance (simulated years per day, core-hours per simulated year, data intensity). {abs} [Balaji et al. 2017, Geosci. Model Dev. 10:19–34 [V]](https://doi.org/10.5194/gmd-10-19-2017)
- Licences of the models (checked on their repositories or pages): E3SM BSD-3-Clause with separable exceptions; CESM under UCAR's terms (BSD-like); MOM6 Apache-2.0; WRF public domain. [V]

##### Inferences

- **The infrastructure's rungs** (derived here). Rung 0 is boxes (held: `energy_balance`, `overturning`, part of `memory_lag`). Rung 1 is zonal and two-dimensional models (missing: §1, §10). Rung 2 is single-layer flows on the sphere: the meteorology domain's provisional JavaScript barotropic and shallow-water models (ADR 0019), and physis's two-layer quasi-geostrophic flow. Rung 3, a dry dynamical core with Held–Suarez forcing, is absent; a spectral transform on the sphere is planned in physis only as a JavaScript stand-in. The next useful step up the ladder is a C++ spectral shallow-water model on the sphere with Williamson's standard tests, before any primitive-equation core.
- **CMIP6 data are the missing input.** The data library holds GFS, IFS, AIFS and Pangu forecasts and ERA5 through Open-Meteo, but no CMIP6 access (ESGF). An acquisition module for a few monthly global-mean and gridded variables (tas, rsdt, rsut, rlut, pr) from the DECK experiments would feed §2's calibrations, §12's Gregory regressions and §14's emulators. The data are CC BY 4.0 with a citation required (§18).

##### Gaps

- Kilometre-scale models remove convective parametrisation but not cloud microphysics or turbulence; whether they narrow the sensitivity spread is unknown.
- How to weight models by observational constraints without double-counting the historical record used in tuning is unresolved.
- Held and Suarez's forcing parameters are given from memory (eq. M).

---

#### 12. Climate Sensitivity Is Not a Constant: Feedbacks Depend on the Pattern of Warming, Which Biases Every Estimate from the Historical Record

##### Takeaway

The equilibrium climate sensitivity (ECS) is the warming from doubled CO₂ at equilibrium; the effective sensitivity is what a Gregory regression of the top-of-atmosphere imbalance N on warming T gives over a finite run. The feedback parameter λ in N = F − λT is not constant. It changes as the pattern of sea-surface warming changes, because regions of strong subsidence and low cloud warm later than others: the pattern effect. As a result, regressions over 150 years underestimate long-run sensitivity, and the historical record, with its particular pattern, implies a lower sensitivity than the forced response will. Sherwood et al.'s combination of process, historical and palaeo evidence, carried into AR6, gives a likely range of about 2.5–4 K. The infrastructure computes ECS only as F/λ inside `memory_lag`, with an efficacy term, and has no Gregory regression, no kernels and no pattern effect.

##### Cited Findings

- Gregory et al. regressed N on T in abrupt-CO₂ runs, so that the intercept is the effective forcing and the x-intercept the equilibrium warming, without running to equilibrium. {abs} [Gregory et al. 2004, Geophys. Res. Lett. 31 [V]](https://doi.org/10.1029/2003GL018747)
- Feedbacks vary in time in CMIP5 models, mostly through the evolving pattern of surface warming. {abs} [Andrews, Gregory and Webb 2015, J. Climate 28:1630–1648 [V]](https://doi.org/10.1175/JCLI-D-14-00545.1) Armour, Bitz and Roe explained the curvature of the Gregory plot by regional feedbacks of fixed strength weighted by a warming pattern that evolves. {abs} [Armour, Bitz and Roe 2013, J. Climate 26:4518–4534 [V]](https://doi.org/10.1175/JCLI-D-12-00544.1) Proistosescu and Huybers attributed it to slow modes of warming that the observed record barely samples. {abs} [Proistosescu and Huybers 2017, Sci. Adv. 3:e1602821 [V]](https://doi.org/10.1126/sciadv.1602821)
- LongRunMIP's millennial runs showed equilibrium sensitivities exceeding the 150-year regression estimates in most models. {abs} [Rugenstein et al. 2020, Geophys. Res. Lett. 47:e2019GL083898 [V]](https://doi.org/10.1029/2019GL083898)
- Zhou, Zelinka and Klein showed that the cloud feedback inferred from recent decades depends on the pattern of sea-surface temperature change and was unusually negative. {abs} [Zhou, Zelinka and Klein 2016, Nat. Geosci. 9:871–874 [V]](https://doi.org/10.1038/ngeo2828) Dong et al. attributed feedbacks to where the surface warms through a Green's function of SST patches. {abs} [Dong et al. 2019, J. Climate 32:5471–5491 [V]](https://doi.org/10.1175/JCLI-D-18-0843.1)
- Andrews et al. found that accounting for changing patterns raises historical estimates of sensitivity {abs} [Andrews et al. 2018, Geophys. Res. Lett. 45:8490–8499 [V]](https://doi.org/10.1029/2018GL078887); AMIP-piForcing experiments quantify the pattern effect across models {abs} [Andrews et al. 2022, J. Geophys. Res. Atmos. 127:e2022JD036675 [V]](https://doi.org/10.1029/2022JD036675); Armour et al. concluded that pattern effects have slowed global warming and biased low the warming-based constraints on sensitivity. {abs} [Armour et al. 2024, PNAS 121 [V]](https://doi.org/10.1073/pnas.2312093121)
- Sherwood et al. combined process, historical and palaeoclimate evidence in a Bayesian assessment: likely range 2.6–3.9 K, 5–95 % range 2.3–4.7 K. {abs} [Sherwood et al. 2020, Rev. Geophys. 58:e2019RG000678 [V]](https://doi.org/10.1029/2019RG000678) AR6 gave a best estimate of 3 K, likely 2.5–4 K, very likely 2–5 K. {mem} [Forster et al. 2021 (IPCC AR6 WG1 Ch. 7), Cambridge Univ. Press, pp. 923–1054 [V]](https://doi.org/10.1017/9781009157896.009)
- Radiative kernels split the feedback into Planck, lapse-rate, water-vapour, albedo and cloud contributions by multiplying the sensitivity of the TOA fluxes to each variable by the variable's change. {abs} [Soden et al. 2008, J. Climate 21:3504–3520 [V]](https://doi.org/10.1175/2007JCLI2110.1)
- Hansen et al. defined the efficacy of a forcing, its warming per unit forcing relative to CO₂'s. {abs} [Hansen et al. 2005, J. Geophys. Res. Atmos. 110 [V]](https://doi.org/10.1029/2005JD005776) Effective radiative forcing in CMIP6 was diagnosed by RFMIP with fixed-SST runs. {abs} [Smith et al. 2020, Atmos. Chem. Phys. 20:9591–9618 [V]](https://doi.org/10.5194/acp-20-9591-2020)
- Stevens et al. set out how the sensitivity range could be narrowed and which lines of evidence are independent. {abs} [Stevens et al. 2016, Earth's Future 4:512–522 [V]](https://doi.org/10.1002/2016EF000376) Knutti, Rugenstein and Hegerl reviewed the definitions and estimates beyond ECS. {abs} [Knutti, Rugenstein and Hegerl 2017, Nat. Geosci. 10:727–736 [V]](https://doi.org/10.1038/ngeo3017)

##### Inferences

- **The Gregory regression has an exact fixture in the two-layer model** (derived here). The TOA imbalance of §1's model is N = F − λT − (ε − 1)γ(T − T_D). With ε = 1, N = F − λT exactly, and the regression recovers λ and F to rounding. With ε = 1.28 (Geoffroy et al.'s order of magnitude, {mem}) and the other parameters of §1, an abrupt 4×CO₂ run (F = 7.4 W m⁻²) regressed over annual means of years 1–150 gives λ_app = 1.111 W m⁻² K⁻¹, F_app = 6.775 W m⁻² and an apparent equilibrium of 6.10 K against the true 6.55 K: a 7 % underestimate from efficacy alone. This was computed here by forward integration (Δt = 0.01 yr). A Gregory regression function in the climate domain should reproduce both numbers.
- **The pattern effect needs a two-dimensional model** (derived here). A reduced model can carry it only as an efficacy, a time-varying λ(t), or regional feedbacks weighted by a pattern (Armour et al.). The last can be done in a diffusive EBM with latitude-dependent λ(x), which §1's North model would make possible: a second reason to build it.
- **`memory_lag`'s "exact ECS" is exact for its parameters, not for the planet**: sensitivity should enter as Sherwood et al.'s or AR6's declared distribution, with its source.
- **Placement.** Kernels are data (fields on the sphere, from published kernel datasets) and belong to the data library; the decomposition is climate-domain code on physis's fields; the regression is tyche's least squares with a robust covariance, which exists.

##### Gaps

- The physical cause of the recent eastern Pacific cooling pattern, and so whether the pattern effect will reverse, is unknown; models do not reproduce the observed pattern.
- Cloud feedbacks remain the largest source of spread, and their low-cloud component is constrained only statistically.
- The AR6 ranges are given from memory and should be checked in Chapter 7.

---

#### 13. Tipping Elements Are Identified by Expert Assessment and Conceptual Models, Their Interactions Lower Thresholds in Network Models, and Overshoot Need Not Tip if It Is Brief

##### Takeaway

Tipping elements (subsystems that can change qualitatively, often irreversibly, past a threshold) were named by expert judgement (Lenton et al., 2008) and re-assessed by literature synthesis (Armstrong McKay et al., 2022). Several have central threshold estimates near 1.5–2 K of global warming. The dynamical content is a small set of mechanisms. A fold under slow forcing gives bifurcation tipping (B), and only it slows down. A fast forcing past a moving equilibrium gives rate-induced tipping (R), and noise gives noise-induced tipping (N); neither need slow down. Coupling among elements gives cascades. Overshooting a threshold and returning in time can avoid tipping, so a threshold is a statement about duration as well as level. The infrastructure is unusually strong here. `climate::cascades` implements Wunderling et al.'s coupled cusp network; `climate::rtipping` implements rate-induced tipping with the compost bomb; `climate::overturning` and `climate::energy_balance` hold the canonical folds; and kinesis's `transitions` holds the detectors. What it lacks is the thresholds as sourced data.

##### Cited Findings

- Lenton et al. defined tipping elements and listed nine policy-relevant ones (Arctic summer sea ice, the Greenland and West Antarctic ice sheets, the AMOC, ENSO, the Indian monsoon, the West African monsoon, the Amazon and boreal forests), with thresholds and time scales by expert elicitation. {abs} [Lenton et al. 2008, Proc. Natl. Acad. Sci. 105:1786–1793 [V]](https://doi.org/10.1073/pnas.0705414105)
- Armstrong McKay et al. re-assessed 16 elements (nine global "core" elements and seven regional "impact" ones). Their central estimates put several thresholds (Greenland, West Antarctica, low-latitude coral reefs, abrupt boreal permafrost thaw, Labrador Sea convection) at or below about 2 K, and some possibly within 1.5 K. {abs} [Armstrong McKay et al. 2022, Science 377:eabn7950 [V]](https://doi.org/10.1126/science.abn7950)
- Kriegler et al. elicited imprecise probabilities of tipping from experts: a probability of at least 16 % of crossing at least one of five thresholds under medium warming (2–4 K) by 2200. {mem} [Kriegler et al. 2009, Proc. Natl. Acad. Sci. 106:5041–5046 [V]](https://doi.org/10.1073/pnas.0809117106)
- Ashwin et al. classified tipping into bifurcation-, noise- and rate-induced. {abs} [Ashwin et al. 2012, Phil. Trans. R. Soc. A 370:1166–1184 [V]](https://doi.org/10.1098/rsta.2011.0306) Wieczorek et al. found rate-induced tipping in a soil-carbon model, the "compost bomb", in which a heat-releasing reaction runs away if the atmosphere warms faster than a critical rate, with no bifurcation. {abs} [Wieczorek et al. 2011, Proc. R. Soc. A 467:1243–1269 [V]](https://doi.org/10.1098/rspa.2010.0485)
- Ritchie et al. showed that a threshold can be exceeded temporarily without tipping if the excursion is short compared with the element's time scale, the safe overshoot set by the area under the overshoot. {abs} [Ritchie et al. 2021, Nature 592:517–523 [V]](https://doi.org/10.1038/s41586-021-03263-2)
- Wunderling et al. coupled Greenland, West Antarctica, the AMOC and the Amazon as cusp systems with interactions from expert estimates; interactions were mostly destabilising and lowered effective thresholds, with Greenland and the AMOC often the initiators of cascades. {abs} [Wunderling et al. 2021, Earth Syst. Dynam. 12:601–619 [V]](https://doi.org/10.5194/esd-12-601-2021) The risk grows with the peak and duration of overshoot. {abs} [Wunderling et al. 2023, Nat. Clim. Change 13:75–82 [V]](https://doi.org/10.1038/s41558-022-01545-9) The interactions and cascades were reviewed in 2024. {abs} [Wunderling et al. 2024, Earth Syst. Dynam. 15:41–74 [V]](https://doi.org/10.5194/esd-15-41-2024)
- Lohmann and Ditlevsen found that a fast rate of meltwater input can tip the overturning before its bifurcation point is reached, and that the safe region of forcing can be fractal. {abs} [Lohmann and Ditlevsen 2021, Proc. Natl. Acad. Sci. 118:e2017989118 [V]](https://doi.org/10.1073/pnas.2017989118)
- Boulton, Lenton and Boers found a loss of resilience (rising lag-one autocorrelation in satellite vegetation optical depth) over more than three quarters of the Amazon since the early 2000s. {abs} [Boulton, Lenton and Boers 2022, Nat. Clim. Change 12:271–278 [V]](https://doi.org/10.1038/s41558-022-01287-8)
- Hirota et al. and Staver et al. found tropical tree cover bimodal (forest and savanna) over a range of rainfall, read as alternative stable states. {abs} [Hirota et al. 2011, Science 334:232–235 [V]](https://doi.org/10.1126/science.1210657); [Staver, Archibald and Levin 2011, Science 334:230–232 [V]](https://doi.org/10.1126/science.1210465)
- Lucarini and Bódai computed the edge state (the "Melancholia" saddle) between warm and snowball climates in a climate model, the object that controls noise-induced transitions between them. {abs} [Lucarini and Bódai 2017, Nonlinearity 30:R32–R66 [V]](https://doi.org/10.1088/1361-6544/aa6b11)

##### Inferences

- **The cascades module's normalisation is exact** (derived here). Its uncoupled element τ dx/dt = −x³ + x + √(4/27)(T − T_base)/(T_crit − T_base) has folds where the forcing term equals ±2/(3√3) = ±√(4/27) = ±0.3849, the extremes of x³ − x. The scaling therefore puts the fold exactly at T = T_crit, as Wunderling et al. intended; a check in `climate::cascades` should state this identity.
- **The missing piece is the thresholds as data** (derived here). Armstrong McKay et al.'s table (element, central threshold, range, time scale, impact), Kriegler et al.'s elicited probabilities and Wunderling et al.'s interaction strengths should be a versioned data file. It should carry each value's source and grade, in the style of the needs and history domains' assertions with grades. `cascades`' preset should read that file and not hard-code numbers, and should report the threshold ranges' effect as an ensemble, not a single run.
- **Each mechanism has a canonical model already in the infrastructure, and kinesis's detectors should be scored on all of them together** (derived here): B-tipping (smooth energy balance, the overturning), non-smooth B-tipping without slowing (the ramp energy balance), R-tipping (the compost bomb in `rtipping`), N-tipping (two wells under noise, held in kinesis's test models), cascades (`cascades`). A missing case is a fold reached by a Hopf (§9's Saltzman model) and a fold of a periodic orbit (§7's sea-ice column).
- **Tree-cover bimodality is a mixture-model question** that tyche's latent classes (`latent`) can answer, with the caveat that bimodality across space is not bistability in time (derived here).

##### Gaps

- Threshold estimates rest on few models and much expert judgement; their ranges are wide and not probabilistic in a strict sense.
- Interaction strengths in cascade models are elicited, not derived, and their signs are uncertain for several pairs.
- Early-warning indicators assume local bifurcation under slow forcing (Part I of the survey *Critical transitions in structured systems*); for R- and N-tipping they may give no warning.
- Kriegler et al.'s probability and the list of elements below 2 K are from memory or abstract and should be checked.

---

#### 14. Machine-Learned Emulators Reproduce Forecasts Well and Climates Less Well, and Simple Pattern Scaling Remains a Hard Baseline Once Internal Variability Is Counted

##### Takeaway

Machine learning serves as forecaster (Pangu-Weather, GraphCast; hybrids such as NeuralGCM run stable climates), as emulator of climate fields from forcing (ClimateBench) and as sub-grid parametrisation (ClimSim). For climate emulation the decisive finding is negative: when internal variability is counted properly, linear pattern scaling matches or beats deep learning on ClimateBench's temperature and precipitation. Emulators must therefore be scored against variability-aware baselines. The infrastructure runs Pangu-Weather and reads AIFS and AIGEFS forecasts, and its foundations hold the tools (tyche's networks and Gaussian conditioning, heuresis's surrogates with conformal intervals, kinesis's sparse law discovery). It has no climate emulator, no pattern scaling and no benchmark data.

##### Cited Findings

- Pattern scaling approximates a local change as a fixed spatial pattern times the global mean warming. {abs} [Mitchell 2003, Climatic Change 60:217–242 [V]](https://doi.org/10.1023/A:1026035305597) It works well for temperature and less well for precipitation, at low forcing, and where aerosols dominate. {abs} [Tebaldi and Arblaster 2014, Climatic Change 122:459–471 [V]](https://doi.org/10.1007/s10584-013-1032-9)
- MESMER emulates grid-point annual temperature as pattern scaling plus spatially correlated autoregressive variability, trained on ESM runs, to produce large ensembles cheaply. {abs} [Beusch, Gudmundsson and Seneviratne 2020, Earth Syst. Dynam. 11:139–159 [V]](https://doi.org/10.5194/esd-11-139-2020) Its repository (github.com/MESMER-group/mesmer) is GPL-3.0. [V]
- ClimateBench v1.0 provides NorESM2 simulations to learn the map from emissions of CO₂, CH₄, SO₂ and black carbon to annual maps of temperature, diurnal range, precipitation and its 90th percentile, scored by normalised RMSE, with Gaussian-process, random-forest and neural baselines. {abs} [Watson-Parris et al. 2022, J. Adv. Model. Earth Syst. 14 [V]](https://doi.org/10.1029/2021MS002954) Its code repository (github.com/duncanwp/ClimateBench) is MIT. [V]
- Lütjens et al. found that, once internal variability is accounted for, linear pattern scaling outperforms deep-learning emulators on ClimateBench's temperature and precipitation, and proposed a benchmark with a large ensemble. {abs} [Lütjens et al. 2025, J. Adv. Model. Earth Syst. 17 [V]](https://doi.org/10.1029/2024MS004619)
- FaIRGP puts a Gaussian process on top of FaIR's energy balance, giving calibrated uncertainty for emulated surface temperature. {abs} [Bouabid, Sejdinovic and Watson-Parris 2024, J. Adv. Model. Earth Syst. 16 [V]](https://doi.org/10.1029/2023MS003926)
- Pangu-Weather (3D transformer) {abs} [Bi et al. 2023, Nature 619:533–538 [V]](https://doi.org/10.1038/s41586-023-06185-3) and GraphCast (graph network) {abs} [Lam et al. 2023, Science 382:1416–1421 [V]](https://doi.org/10.1126/science.adi2336) forecast global weather at 0.25° to ten days with skill rivalling or exceeding ECMWF's deterministic forecast. WeatherBench 2 is their common benchmark. {abs} [Rasp et al. 2024, J. Adv. Model. Earth Syst. 16 [V]](https://doi.org/10.1029/2023MS004019)
- NeuralGCM couples a differentiable dynamical core to learned physics and runs stable multi-decade climate simulations, with skill comparable to physical models on some climate metrics. {abs} [Kochkov et al. 2024, Nature 632:1060–1066 [V]](https://doi.org/10.1038/s41586-024-07744-y)
- Rasp, Pritchard and Gentine replaced the convection of a superparametrised model by a neural network running stably online. {abs} [Rasp, Pritchard and Gentine 2018, PNAS 115:9684–9689 [V]](https://doi.org/10.1073/pnas.1810286115) ClimSim is a large dataset from E3SM-MMF for such hybrid parametrisations. {abs} [Yu et al. 2023, NeurIPS 36:22070–22084 [V]](https://doi.org/10.52202/075280-0968)
- ACE (Ai2's climate emulator) is a learned atmospheric model run stably for decades with forced SSTs; it is a preprint (arXiv:2310.02074), not reviewed here. [S] {mem}
- Ham, Kim and Luo forecast ENSO with a convolutional network up to about one and a half years ahead, beyond dynamical models' skill, training on CMIP5 and reanalysis. {abs} [Ham, Kim and Luo 2019, Nature 573:568–572 [V]](https://doi.org/10.1038/s41586-019-1559-7)

##### Inferences

- **Pattern scaling is the first emulator to build, and the baseline every later one must beat** (derived here). It is a regression of local on global temperature per grid point, with variability as a spatially correlated AR(1) (MESMER's form). It needs only tyche's least squares and spatial Gaussian conditioning, and physis's fields for the pattern. It belongs in the climate domain as `climate::emulation`, fed by §2's reduced models for the global mean.
- **An emulator should be scored as `kinesis::induction` scores learned laws** (derived here): against naive forecasts, within the record's support, with withheld cases, and with internal variability estimated from an ensemble before any skill is claimed. That is Lütjens et al.'s lesson made a rule.
- **ClimateBench is a small enough record to hold**: four scenarios plus historical and a few idealised runs, annual maps on the 96 × 144 NorESM2 grid (data on Zenodo; its licence was not checked here and must be before registering it).
- **Weather ML stays at the edge**: Pangu, AIFS and AIGEFS are forecasts the data library fetches. NeuralGCM's pattern (a learned tendency added to a dynamical core) is for later.

##### Gaps

- Emulators extrapolate poorly outside their training forcings (aerosol-dominated or overshoot scenarios), and no benchmark measures this well.
- Learned weather models have not been shown to conserve energy or mass, which matters for climate; NeuralGCM's dynamical core is the partial answer.
- ACE's claims were not checked against a reviewed paper.

---

#### 15. Downscaling and Bias Adjustment Can Correct Distributions but Not Processes, and Extremes Need Extreme-Value Statistics That the Infrastructure Does Not Yet Hold

##### Takeaway

Global output is downscaled dynamically (a regional model inside the global one, CORDEX) or statistically (regression on large-scale predictors, or quantile mapping and its trend-preserving variants). Bias adjustment can match distributions but cannot repair a wrong process, and it can corrupt trends. Extremes need their own statistics: block maxima follow the generalised extreme value (GEV) law and threshold excesses the generalised Pareto law (GPD). Record-shattering extremes depend on the rate of warming, not only its level. Attribution of single events now follows a published protocol. The infrastructure holds detection and attribution by optimal fingerprinting (`climate::attribution`), exceedance curves of losses (tyche's `descriptive`) and the AIGEFS ensemble. It lacks GEV and GPD fitting, quantile mapping and any downscaling.

##### Cited Findings

- Maraun et al. reviewed precipitation downscaling: dynamical, perfect-prognosis, model-output statistics and weather generators, and their assumptions. {abs} [Maraun et al. 2010, Rev. Geophys. 48 [V]](https://doi.org/10.1029/2009RG000314) Fowler, Blenkinsop and Tebaldi reviewed downscaling for hydrological impacts. {abs} [Fowler, Blenkinsop and Tebaldi 2007, Int. J. Climatol. 27:1547–1578 [V]](https://doi.org/10.1002/joc.1556) SDSM is a regression-based downscaling tool. {abs} [Wilby, Dawson and Barrow 2002, Environ. Model. Softw. 17:145–157 [V]](https://doi.org/10.1016/S1364-8152%2801%2900060-3)
- Maraun et al. argued that bias correction cannot fix misrepresented processes, and that it should be informed by a model's processes, not applied blindly. {abs} [Maraun et al. 2017, Nat. Clim. Change 7:764–773 [V]](https://doi.org/10.1038/nclimate3418)
- Cannon, Sobie and Murdock showed that quantile delta mapping preserves the model's projected relative changes in quantiles, which ordinary quantile mapping distorts. In its multiplicative form, x̂(t) = F_obs⁻¹(τ_t) · x(t)/F_hist⁻¹(τ_t), with τ_t = F_proj,t(x(t)) (eq. M). {abs} [Cannon, Sobie and Murdock 2015, J. Climate 28:6938–6959 [V]](https://doi.org/10.1175/JCLI-D-14-00754.1)
- ISIMIP3BASD adjusts biases while preserving trends and downscales statistically; it is the method of the ISIMIP3 impact simulations. {abs} [Lange 2019, Geosci. Model Dev. 12:3055–3070 [V]](https://doi.org/10.5194/gmd-12-3055-2019)
- NEX-GDDP-CMIP6 provides daily, 0.25° bias-corrected and downscaled projections from CMIP6 models. {abs} [Thrasher et al. 2022, Sci. Data 9 [V]](https://doi.org/10.1038/s41597-022-01393-4)
- DeepSD downscaled by stacked super-resolution networks. {abs} [Vandal et al. 2017, Proc. 23rd ACM SIGKDD:1663–1672 [V]](https://doi.org/10.1145/3097983.3098004)
- CORDEX coordinates regional climate model ensembles over continental domains as a diagnostic MIP of CMIP6. {abs} [Gutowski et al. 2016, Geosci. Model Dev. 9:4087–4095 [V]](https://doi.org/10.5194/gmd-9-4087-2016)
- Block maxima of n i.i.d. variables tend, after normalisation, to the GEV law G(z) = exp{−[1 + ξ(z − μ)/σ]^{−1/ξ}}, with ξ = 0 the Gumbel law; the T-year return level is z_T = μ − (σ/ξ)[1 − {−ln(1 − 1/T)}^{−ξ}] (eq. M). Threshold excesses tend to the GPD. Fitting is by maximum likelihood or probability-weighted moments, with non-stationary covariates (such as global temperature) in the location. {mem} [Coles 2001, An Introduction to Statistical Modeling of Extreme Values (Springer) [V]](https://doi.org/10.1007/978-1-4471-3675-0)
- Zscheischler et al. drew attention to compound events (combinations of drivers or hazards) whose risk is underestimated when hazards are treated one at a time {abs} [Zscheischler et al. 2018, Nat. Clim. Change 8:469–477 [V]](https://doi.org/10.1038/s41558-018-0156-3), and gave a typology (preconditioned, multivariate, temporally and spatially compounding) {abs} [Zscheischler et al. 2020, Nat. Rev. Earth Environ. 1:333–347 [V]](https://doi.org/10.1038/s43017-020-0060-z).
- Fischer, Sippel and Knutti found that the probability of record-shattering extremes depends on the rate of warming, so that the coming decades will see more of them than a stationary or slowly warming climate would. {abs} [Fischer, Sippel and Knutti 2021, Nat. Clim. Change 11:689–695 [V]](https://doi.org/10.1038/s41558-021-01092-9)
- Philip et al. set out a protocol for probabilistic event attribution: define the event, fit a non-stationary extreme-value distribution with global temperature as covariate, compare models with observations, and synthesise probability ratios with their uncertainty. {abs} [Philip et al. 2020, Adv. Stat. Clim. Meteorol. Oceanogr. 6:177–203 [V]](https://doi.org/10.5194/ascmo-6-177-2020) Stott, Stone and Allen's attribution of the 2003 European heatwave (risk at least doubled by human influence) was the first such study. {abs} [Stott, Stone and Allen 2004, Nature 432:610–614 [V]](https://doi.org/10.1038/nature03089)
- AR6 Chapter 11 assessed the observed and projected changes of extremes, finding hot extremes more frequent and intense and heavy precipitation increasing at about 7 % per kelvin over most regions. {mem} [Seneviratne et al. 2021 (IPCC AR6 WG1 Ch. 11), Cambridge Univ. Press, pp. 1513–1766 [V]](https://doi.org/10.1017/9781009157896.013)

##### Inferences

- **GEV and GPD belong in tyche, not in the climate domain** (derived here). They name no object in nature, and the disaster-risk domain, the urban studio's flood risk and the attribution protocol all need them. They need maximum likelihood with profile-likelihood intervals for return levels, probability-weighted moments, non-stationary location and scale, and the return-level plot. The Gumbel case is a closed-form fixture: z_100 = μ + 4.600σ, since −ln(−ln 0.99) = 4.600.
- **Quantile delta mapping is three lines on tyche's quantiles** and belongs in the climate domain as `climate::adjustment`, with the empirical CDFs from tyche. Its invariance (the model's relative change in each quantile preserved exactly) is a check (derived here).
- **The attribution protocol composes existing pieces**: tyche's GEV (missing), `climate::attribution`'s time of emergence, and model evaluation. The probability ratio and its bootstrap interval would be a function of `climate::attribution` once GEV exists.
- **Dynamical downscaling is beyond the core**; WRF (public domain) is an edge program if ever needed. Statistical downscaling (perfect prognosis by regression) is tyche's regression with physis's fields, and belongs in the climate domain once ERA5 and CMIP6 are readable.

##### Gaps

- Bias adjustment of several variables at once (multivariate quantile mapping) can break physical consistency, and no method guarantees it.
- Extreme-value fits on short records have wide return-level intervals; record-shattering events lie outside fits made before them.
- The 7 % K⁻¹ scaling and AR6's statements are given from memory.

---

#### 16. The Urban Heat Island Is a Surface Energy Balance Problem Whose Magnitude Is Set by Geometry, Moisture and Background Climate, and Simple Urban Schemes Perform as Well as Complex Ones

##### Takeaway

A city alters the surface energy balance Q* + Q_F = Q_H + Q_E + ΔQ_S + ΔQ_A: canyons trap longwave radiation, the fabric stores heat, people add heat, and less water evaporates. The nocturnal canopy-layer heat island grows with canyon height-to-width ratio (Oke). Across cities, the daytime heat island is controlled by how efficiently the city convects heat compared with its rural surroundings, which depends on background rainfall (Zhao et al., 2014; Manoli et al., 2019). Urban land-surface schemes range from slabs through single-layer canyons (TEB, Kusaka's SLUCM) to multi-layer models (BEP). Two intercomparisons, the second (Urban-PLUMBER) at the same site, found the simplest schemes as good as the most complex, provided their vegetation and hydrology are good. The infrastructure has the geometry: urban science's `section` computes the sky view factor of a street, and architecture's `environment` computes sun, shade and an envelope's heat. It has no urban energy balance, no heat island and no urban land-surface scheme.

##### Cited Findings

- Oke related the maximum heat island to city population, ΔT_max ∝ log P, with different lines for North American and European cities (eq. M for the coefficients). {abs} [Oke 1973, Atmos. Environ. 7:769–779 [V]](https://doi.org/10.1016/0004-6981%2873%2990140-6)
- Oke related the maximum nocturnal heat island to canyon geometry in a scale model and in the field: ΔT_max = 7.54 + 3.97 ln(H/W), or equivalently in terms of the sky view factor ψ, ΔT_max = 15.27 − 13.88ψ (eq. M for both). {abs} [Oke 1981, J. Climatol. 1:237–254 [V]](https://doi.org/10.1002/joc.3370010304)
- Oke set out the energetic basis of the heat island: canyon radiative geometry, thermal properties of the fabric, anthropogenic heat, the greenhouse effect of a polluted boundary layer, reduced evaporation and reduced turbulent transfer. {abs} [Oke 1982, Q. J. R. Meteorol. Soc. 108:1–24 [V]](https://doi.org/10.1002/qj.49710845502)
- Grimmond, Cleugh and Oke's objective hysteresis model (OHM) gives storage heat as ΔQ_S = Σ_i f_i (a₁ᵢQ* + a₂ᵢ ∂Q*/∂t + a₃ᵢ) over surface types (eq. M). {abs} [Grimmond, Cleugh and Oke 1991, Atmos. Environ. B 25:311–326 [V]](https://doi.org/10.1016/0957-1272%2891%2990003-W) LUMPS partitions the remaining energy into sensible and latent heat by a modified Priestley–Taylor form. {abs} [Grimmond and Oke 2002, J. Appl. Meteor. 41:792–810 [V]](https://doi.org/10.1175/1520-0450%282002%29041%3C0792:THFIUA%3E2.0.CO%3B2)
- Masson's Town Energy Balance (TEB) represents the city as roofs, roads and walls of a canyon with separate energy budgets, radiation trapping and heat conduction. {abs} [Masson 2000, Boundary-Layer Meteorol. 94:357–397 [V]](https://doi.org/10.1023/A:1002463829265) Kusaka et al.'s single-layer canopy model is comparable and became WRF's SLUCM. {abs} [Kusaka et al. 2001, Boundary-Layer Meteorol. 101:329–358 [V]](https://doi.org/10.1023/A:1019207923078) Martilli, Clappier and Rotach's multi-layer scheme (BEP) distributes the urban exchanges over model levels. {abs} [Martilli, Clappier and Rotach 2002, Boundary-Layer Meteorol. 104:261–304 [V]](https://doi.org/10.1023/A:1016099921195) Chen et al. integrated these into WRF/Urban. {abs} [Chen et al. 2011, Int. J. Climatol. 31:273–288 [V]](https://doi.org/10.1002/joc.2158) Oleson et al. built CLMU, the urban parametrisation of a global climate model. {abs} [Oleson et al. 2008, J. Appl. Meteor. Climatol. 47:1038–1060 [V]](https://doi.org/10.1175/2007JAMC1597.1)
- SUEWS (Surface Urban Energy and Water Balance Scheme) combines OHM, LUMPS-type partitioning, a water balance and vegetation phenology. {abs} [Järvi, Grimmond and Christen 2011, J. Hydrol. 411:219–237 [V]](https://doi.org/10.1016/j.jhydrol.2011.10.001); [Ward et al. 2016, Urban Climate 18:1–32 [V]](https://doi.org/10.1016/j.uclim.2016.05.001) SuPy wraps it in Python. {abs} [Sun and Grimmond 2019, Geosci. Model Dev. 12:2781–2795 [V]](https://doi.org/10.5194/gmd-12-2781-2019) SUEWS is open source under MPL-2.0 ([github.com/UMEP-dev/SUEWS](https://github.com/UMEP-dev/SUEWS), MPL-2.0 [V]); TEB under CeCILL 2.1 ([github.com/teb-model/teb](https://github.com/teb-model/teb) [V]); WRF is public domain [V].
- The first international comparison of urban energy balance models found no model best for all fluxes, and simpler models as good as complex ones for net radiation and sensible heat. {abs} [Grimmond et al. 2010, J. Appl. Meteor. Climatol. 49:1268–1292 [V]](https://doi.org/10.1175/2010JAMC2354.1); [Grimmond et al. 2011, Int. J. Climatol. 31:244–272 [V]](https://doi.org/10.1002/joc.2227) Urban-PLUMBER Phase 1 evaluated 30 models at the same site: shortwave, sensible and latent heat improved over a decade, longwave and momentum did not. Simple slab schemes with good hydrology and vegetation performed well, and the most complex three-dimensional schemes did not. {abs} [Lipson et al. 2024, Q. J. R. Meteorol. Soc. 150:126–169 [V]](https://doi.org/10.1002/qj.4589) The site is Preston, Melbourne. {mem}
- Zhao et al. found that the daytime heat island across North American cities is explained mostly by the convection efficiency of urban relative to rural surfaces, which is larger in humid climates, so cities in humid regions have stronger daytime heat islands. {abs} [Zhao et al. 2014, Nature 511:216–219 [V]](https://doi.org/10.1038/nature13462) Manoli et al. found heat-island magnitude across 30,000 cities explained by population and precipitation, with greening more effective in dry cities. {abs} [Manoli et al. 2019, Nature 573:55–60 [V]](https://doi.org/10.1038/s41586-019-1512-9)
- Peng et al. found the surface heat island over 419 large cities larger by day than by night on average, the daytime one correlated with the urban–rural difference in vegetation. {abs} [Peng et al. 2012, Environ. Sci. Technol. 46:696–703 [V]](https://doi.org/10.1021/es2030438) Chakraborty and Lee mapped surface heat islands globally with a simplified urban extent. {abs} [Chakraborty and Lee 2019, Int. J. Appl. Earth Obs. Geoinf. 74:269–280 [V]](https://doi.org/10.1016/j.jag.2018.09.015)
- Heat islands intensify during heatwaves {abs} [Li and Bou-Zeid 2013, J. Appl. Meteor. Climatol. 52:2051–2064 [V]](https://doi.org/10.1175/JAMC-D-13-02.1); US urban expansion could warm cities as much as greenhouse warming by 2100 {abs} [Krayenhoff et al. 2018, Nat. Clim. Change 8:1097–1103 [V]](https://doi.org/10.1038/s41558-018-0320-9); urban warming is projected to exceed rural {abs} [Zhao et al. 2021, Nat. Clim. Change 11:152–157 [V]](https://doi.org/10.1038/s41558-020-00958-8).
- Sobstyl et al. related the nocturnal heat island to an order parameter of building positions {abs} [Sobstyl et al. 2018, Phys. Rev. Lett. 120 [V]](https://doi.org/10.1103/PhysRevLett.120.108701); Masson et al. reviewed the input data urban models need {abs} [Masson et al. 2020, Urban Climate 31:100536 [V]](https://doi.org/10.1016/j.uclim.2019.100536).

##### Inferences

- **The street-canyon geometry already in the infrastructure gives the heat-island fixture** (derived here). urban science's `section` defines the sky at a canyon's centreline as ψ = (cos β_l + cos β_r)/2, tan β = H/d (its theory note, Definition 2.2). For a symmetric canyon this is cos(arctan(2H/W)), which equals 0.707, 0.447, 0.243 and 0.164 for H/W = 0.5, 1, 2 and 3. Oke's two regressions then give ΔT_max = 4.79, 7.54, 10.29 and 11.90 K by H/W, and 5.46, 9.07, 11.90 and 12.99 K by ψ. They differ by up to 1.5 K at H/W = 1: they are separate fits, not one law, and a module must say which it uses. The canyon floor's mean sky view factor is √(1 + (H/W)²) − H/W (0.414 at H/W = 1), which differs from the centreline's; the module must say which point it means.
- **A slab-plus-OHM urban energy balance is the first urban-climate module to build** (derived here). It should take net radiation from geometry (sky view factor, albedo, emissivity), store heat by OHM with published coefficients per surface, and partition the remainder by LUMPS. Urban-PLUMBER's finding that such schemes match complex ones justifies starting there. It should be scored on the Preston, Melbourne record if its licence allows. It belongs in urban science (it names the street and the city), on physis's radiation (planned) and continuum.
- **The cross-city laws (Manoli et al., Zhao et al.) are checks**, to be reproduced by any module claiming heat islands across cities.
- **SUEWS (MPL-2.0, file-level copyleft) may be linked if its files stay under MPL; TEB (CeCILL 2.1, copyleft) should run beside the libraries as a reference program** (derived here; licences read from repository metadata only).

##### Gaps

- Anthropogenic heat is the least observed term of the urban energy balance.
- Advection between neighbourhoods (ΔQ_A) is neglected by every one-dimensional scheme.
- Oke's regression coefficients and the OHM form are given from memory, and the Preston site attribution is from memory.

---

#### 17. Thermal Comfort in Streets Is Governed by Mean Radiant Temperature, Which Geometry Determines, and Local Climate Zones Give Cities a Common Vocabulary of Form

##### Takeaway

Thermal comfort indices (PET, UTCI) combine air temperature, humidity, wind and the mean radiant temperature T_mrt, and by day in summer T_mrt dominates. T_mrt depends on direct and reflected sun, on sky view and on the temperatures of the surfaces around a person. SOLWEIG, in the open UMEP toolbox, computes T_mrt over a city from a digital surface model. ENVI-met resolves the full three-dimensional flow and energy balance, but it is proprietary. Local climate zones (LCZ), ten built and seven land-cover types, classify urban form for climate, and global LCZ maps now exist. The infrastructure holds what SOLWEIG needs for its geometry: architecture's sun, shade and visible sky at a point, and urban science's sections and the city model's buildings. It has no T_mrt, no UTCI or PET, and no LCZ classification.

##### Cited Findings

- Lindberg, Holmer and Thorsson built SOLWEIG to model three-dimensional radiant fluxes and T_mrt in complex urban settings from a digital surface model, sky view factors and shadow patterns. {abs} [Lindberg, Holmer and Thorsson 2008, Int. J. Biometeorol. 52:697–713 [V]](https://doi.org/10.1007/s00484-008-0162-7) UMEP (Urban Multi-scale Environmental Predictor), a QGIS plug-in, integrates SOLWEIG, SUEWS and morphometric tools for climate services. {abs} [Lindberg et al. 2018, Environ. Model. Softw. 99:70–87 [V]](https://doi.org/10.1016/j.envsoft.2017.09.020) UMEP is open source under GPL-3.0 ([github.com/UMEP-dev/UMEP](https://github.com/UMEP-dev/UMEP), GPL-3.0 [V]).
- Bruse and Fleer built ENVI-met, a three-dimensional model of surface–plant–air interactions in cities. {abs} [Bruse and Fleer 1998, Environ. Model. Softw. 13:373–384 [V]](https://doi.org/10.1016/S1364-8152%2898%2900042-5) ENVI-met is proprietary software sold under commercial, science, PhD and student licences. [S]
- RayMan computes radiation fluxes and T_mrt for thermal indices. {abs} [Matzarakis, Rutz and Mayer 2007, Int. J. Biometeorol. 51:323–334 [V]](https://doi.org/10.1007/s00484-006-0061-8)
- Höppe's physiological equivalent temperature (PET) is the air temperature at which, in a reference indoor setting, a person's heat balance matches the outdoor one. {abs} [Höppe 1999, Int. J. Biometeorol. 43:71–75 [V]](https://doi.org/10.1007/s004840050118)
- The Universal Thermal Climate Index (UTCI) is the equivalent temperature of a multi-node thermoregulation model with an adaptive clothing model; its operational form is a sixth-order polynomial regression in air temperature, T_mrt − T_a, wind at 10 m and vapour pressure. {abs} [Bröde et al. 2012, Int. J. Biometeorol. 56:481–494 [V]](https://doi.org/10.1007/s00484-011-0454-1) It was compared with other indices by Błażejczyk et al. {abs} [Błażejczyk et al. 2012, Int. J. Biometeorol. 56:515–535 [V]](https://doi.org/10.1007/s00484-011-0453-2)
- The mean radiant temperature from six-directional fluxes is T_mrt = [(Σ_i w_i (a_k K_i + a_l L_i))/(a_l σ)]^{1/4} − 273.15, with weights w_i = 0.22 for the four lateral and 0.06 for the up and down directions for a standing person, a_k ≈ 0.7 and a_l ≈ 0.97 (eq. M).
- Stewart and Oke defined 17 local climate zones (ten built types from compact high-rise to heavy industry, seven land-cover types), each with ranges of sky view factor, aspect ratio, building and impervious fractions, height, roughness and anthropogenic heat. {abs} [Stewart and Oke 2012, Bull. Amer. Meteor. Soc. 93:1879–1900 [V]](https://doi.org/10.1175/BAMS-D-11-00019.1)
- Demuzere et al. mapped LCZs globally at 100 m {abs} [Demuzere et al. 2022, Earth Syst. Sci. Data 14:3835–3873 [V]](https://doi.org/10.5194/essd-14-3835-2022); the LCZ Generator makes a map for any city from training areas. {abs} [Demuzere, Kittner and Bechtel 2021, Front. Environ. Sci. 9 [V]](https://doi.org/10.3389/fenvs.2021.637455)

##### Inferences

- **T_mrt is the missing link between the infrastructure's geometry and people** (derived here). architecture's `panes` and `sun` already compute direct sun and the visible sky at a point among neighbours; the urban studio already places people by GHS-POP. T_mrt at pedestrian height needs, beyond them, diffuse and reflected shortwave (a sky model and surface albedos), longwave from walls and ground (surface temperatures from §16's energy balance or from air temperature), and the six-direction weighting. A SOLWEIG-like module belongs in urban science, on physis's radiation (planned). It should be checked against SOLWEIG's published cases, which is possible because UMEP is open, though GPL-3.0 code must be read as a reference and not copied into MIT files.
- **UTCI's operational polynomial is a fixture** once T_mrt exists. Its coefficients are published (Bröde et al.'s supplementary material and the reference Fortran), and its validity domain (air temperature −50 to +50 °C, T_mrt − T_a up to 70 K, wind 0.5–17 m s⁻¹) should be enforced as a refusal outside it, as the infrastructure's conventions require (derived here; ranges {mem}).
- **LCZ classification needs only geometry the infrastructure has** (derived here). The city model's buildings give height, building fraction and sky view factor per cell. Stewart and Oke's property ranges then classify each cell, as a declared scheme in the style of the urban studio's indicators, with the Demuzere map as an independent check. It belongs in urban science (`classification` already classifies streets).

##### Gaps

- Comfort indices are validated against people's reported sensation in few climates; their thresholds of "strong heat stress" are not universal.
- T_mrt models disagree most under trees and near sunlit walls.
- The T_mrt weights, absorption coefficients and UTCI validity ranges are from memory (eq. M).

---

#### 18. Observational Records of Temperature, Radiation and Carbon Dioxide Agree Within Stated Ensembles, and Each Comes with Terms of Reuse That Must Be Checked Before It Is Fetched

##### Takeaway

Global temperature records now come as uncertainty ensembles (HadCRUT5's 200 members, GISTEMP's), with Berkeley Earth and ERA5 as independent checks. Satellite radiation (CERES EBAF) gives the top-of-atmosphere imbalance, which has roughly doubled since 2005. Mauna Loa and the ice cores give CO₂ over 800 kyr. Annual syntheses (Forster et al.'s indicators, the Global Carbon Budget) give consistent forcing, warming and budgets. These records are the reference values for every reduced model above. Their terms differ: the Open Government Licence (HadCRUT5), CC BY 4.0 (CMIP6, ERA5 through Copernicus), no stated licence but a requested citation (NOAA GML, LR04). The data library holds ERA5 only through Open-Meteo and none of the others.

##### Cited Findings

- HadCRUT5 blends land air and sea-surface temperature anomalies on a 5° grid, monthly since 1850, with a 200-member ensemble of measurement and bias uncertainty and a statistically infilled analysis. {abs} [Morice et al. 2021, J. Geophys. Res. Atmos. 126 [V]](https://doi.org/10.1029/2019JD032361) Its current version is 5.2.0.0 under the Open Government Licence v3. [V]
- GISTEMP's uncertainty model {abs} [Lenssen et al. 2019, J. Geophys. Res. Atmos. 124:6307–6326 [V]](https://doi.org/10.1029/2018JD029522) and its v4 ensemble {abs} [Lenssen et al. 2024, J. Geophys. Res. Atmos. 129 [V]](https://doi.org/10.1029/2023JD040179); ERSSTv5 gives the sea-surface temperatures many records use. {abs} [Huang et al. 2017, J. Climate 30:8179–8205 [V]](https://doi.org/10.1175/JCLI-D-16-0836.1)
- Berkeley Earth's land–ocean record is an independent statistical reconstruction. {abs} [Rohde and Hausfather 2020, Earth Syst. Sci. Data 12:3469–3479 [V]](https://doi.org/10.5194/essd-12-3469-2020)
- ERA5 is ECMWF's global reanalysis, hourly at about 31 km, from 1940. {abs} [Hersbach et al. 2020, Q. J. R. Meteorol. Soc. 146:1999–2049 [V]](https://doi.org/10.1002/qj.3803)
- CERES EBAF gives top-of-atmosphere fluxes adjusted to the ocean heat uptake. {abs} [Loeb et al. 2018, J. Climate 31:895–918 [V]](https://doi.org/10.1175/JCLI-D-17-0208.1) Satellite and ocean data together show Earth's heating rate approximately doubled between 2005 and 2019. {abs} [Loeb et al. 2021, Geophys. Res. Lett. 48 [V]](https://doi.org/10.1029/2021GL093047) The Earth's heat inventory places about 89 % of the energy gained since 1960 in the ocean. {abs} [von Schuckmann et al. 2023, Earth Syst. Sci. Data 15:1675–1709 [V]](https://doi.org/10.5194/essd-15-1675-2023)
- Keeling et al. reported the Mauna Loa record. {abs} [Keeling et al. 1976, Tellus 28:538–551 [V]](https://doi.org/10.1111/j.2153-3490.1976.tb00701.x) Meinshausen et al. compiled the historical greenhouse-gas concentrations used to force CMIP6. {abs} [Meinshausen et al. 2017, Geosci. Model Dev. 10:2057–2116 [V]](https://doi.org/10.5194/gmd-10-2057-2017)
- Forster et al. update the indicators of global climate change each year (forcing, warming, human-induced warming, remaining budget). {abs} [Forster et al. 2023, Earth Syst. Sci. Data 15:2295–2327 [V]](https://doi.org/10.5194/essd-15-2295-2023); [Forster et al. 2024, Earth Syst. Sci. Data 16:2625–2658 [V]](https://doi.org/10.5194/essd-16-2625-2024); [Forster et al. 2025, Earth Syst. Sci. Data 17:2641–2680 [V]](https://doi.org/10.5194/essd-17-2641-2025) The Global Carbon Budget does the same for emissions and sinks. {abs} [Friedlingstein et al. 2023, Earth Syst. Sci. Data 15:5301–5369 [V]](https://doi.org/10.5194/essd-15-5301-2023); [Friedlingstein et al. 2025, Earth Syst. Sci. Data 17:965–1039 [V]](https://doi.org/10.5194/essd-17-965-2025)

##### Inferences

- **Every reduced model in the climate domain should have a historical-run check against these records** (derived here). Its observed counterparts are the global mean temperature (HadCRUT5 with its ensemble), the imbalance (CERES), CO₂ (Mauna Loa and Meinshausen et al.) and the carbon sinks (the Global Carbon Budget). The checks should be scored against the observational ensemble, not a single series.
- **The registry entries are small** (sizes and terms in *Test Cases and Small Records*); each needs its licence recorded beside it.

##### Gaps

- Coverage bias in the Arctic and Africa before the satellite era remains the main uncertainty of the early record.
- The CERES imbalance's absolute value rests on ocean heat content, not on the satellites alone.

---

### Insufficiency in the Infrastructure

The climate domain (`domains/climate`, a bridge at height 4, status draft) holds eleven C++ modules and the JavaScript `zones`. Its README lists only `zones`, `energy_balance` and `overturning`, with `coupled`, `variability` and `orbital_forcing` planned. It does not mention the nine modules added by ADRs 0195 and 0197 (`memory_lag`, `predictability`, `renormalization`, `landscape`, `geochem_sphere`, `cascades`, `rtipping`, `attribution`, `adaptation`), so the README no longer matches the code. `module.json` declares klimax among its foundations, as the CMake file uses it.

| What exists (path) | What is missing | Priority | Where it belongs |
|---|---|---|---|
| `climate/energy_balance`: zero-dimensional Budyko–Sellers EBM, ramp and tanh albedo, folds in closed form; A and B "from memory" | North's diffusive EBM on the sphere (Legendre steady state, ice edge, seasonal cycle, sea-ice layer); constants checked against North et al. 1981 (§1) | first | climate; the spherical Laplacian moved to physis |
| `climate/memory_lag`: two-layer model with efficacy, Joos IRF, scalar ice anomaly, ENSO and ice–albedo DDEs on `klimax::memory`, ECS, TCR, ZEC | the two-layer model as a module with Geoffroy's analytic responses; Gregory regression; parameters as a declared, sourced distribution (FaIR's calibration); TCRE, ZEC and sea-ice-per-emission checks (§1, §2, §10, §12) | first | climate |
| `climate/overturning`: Stommel with Cessi's exchange law in Berglund and Gentz's form, folds exact | Welander's and Rahmstorf's models; a nonlinear equation of state (oceanography's `seawater`, TEOS-10, is planned only) (§4) | next | climate; seawater in oceanography |
| `climate/cascades`: Wunderling et al.'s coupled cusp network on `klimax::cycles`, overshoot | thresholds and interactions as a versioned data file with sources and grades (Armstrong McKay et al., Kriegler et al.); ensembles over their ranges (§13) | first | climate (data beside the module) |
| `climate/rtipping`: rate-induced tipping (compost bomb and three others), critical rates by bisection | joint scoring of kinesis's detectors on every canonical mechanism, including a Hopf (§9) and a periodic-orbit fold (§7) | next | kinesis's checks |
| `climate/attribution`: regularised optimal fingerprinting, time of emergence | event attribution (probability ratio with non-stationary GEV, Philip et al.'s protocol) (§15) | next, after tyche's GEV | climate |
| `climate/predictability`: ensemble skill, CRPS, Brier decomposition, error-growth fits | Lorenz-84 and Lorenz-96 as declarations (§6) | later | kinesis's catalogue |
| `climate/landscape`, `climate/geochem_sphere`, `climate/renormalization` (ADR 0195): potential landscapes with a Ruppeiner metric, chemistry–climate PDE with Turing patterns on S², renormalisation of fields and teleconnection networks | an explicit grade: these are speculative constructions with no validation against records; `geochem_sphere::ZonalBandOperator` (a conservative cos φ-weighted Laplacian) is general and should move down | next (review) | physis for the operator; the rest kept, marked seed |
| `climate/adaptation` (ADR 0197): adaptation-lag ratios, disaster ratchets, rankings with a care-ethics guardrail | review of placement: it is social, not climate dynamics | later | risk-management or the planned climate-risk bridge |
| none: physis `radiation` planned only | Planck's law, grey and band radiative transfer, radiative–convective equilibrium, the forcing of CO₂ from a line-by-line or band model; longwave exchange among urban surfaces | first | physis |
| none in tyche | GEV and GPD by maximum likelihood and probability-weighted moments, non-stationary parameters, return levels with profile intervals (§15) | first | tyche |
| none: astronomy's DE440 spans 1849–2150 | Berger 1978 series (±1 Myr), Laskar's tables (to about 50 Myr), daily insolation (§9) | first | astronomy (elements); climate (insolation, the README's planned `orbital_forcing`) |
| Joos IRF inside `memory_lag` only | carbonate chemistry (checked against PyCO2SYS), a logarithmic land sink, FaIR-type carbon pools with temperature dependence (§3) | next | oceanography's planned `biogeochemistry`; climate |
| ENSO DDE inside `memory_lag` | recharge oscillator with noise and seasonal coupling; a Zebiak–Cane-type intermediate model (§5) | next | climate `variability` (planned) |
| none | Hasselmann's model and a monsoon box model labelled with its dispute (§6) | next | climate `variability` |
| none (the README plans a cryosphere domain, priority 3.4) | Stefan's law and the Eisenman–Wettlaufer column; SIA with Halfar and Bueler tests; a flowline with Schoof's grounding line (§7, §8) | next | cryosphere domain; Glen's law and the SIA in physis `continuum` |
| none | pattern scaling with AR(1) variability, scored against ClimateBench with internal variability counted (§14) | next | climate (`emulation`) |
| none | quantile delta mapping; perfect-prognosis regression (§15) | later | climate (`adjustment`) |
| architecture `environment` (sun, shade, visible sky, daylight factor, envelope heat, Δ₃ heat of rooms and massings); urban-science `section` (sky view factor at a centreline) | urban energy balance (OHM + LUMPS slab), heat island, mean radiant temperature, UTCI and PET, LCZ classification (§16, §17) | first | urban science, on physis `radiation` |
| meteorology: `radiation_budget`, `boundary_layer`, `moist`, `chemistry` planned | an urban boundary layer for the heat island's vertical extent; radiative–convective equilibrium | later | meteorology |
| data registry: `koppen-geiger`, `ncep-r1-climatology`, `oisst`, `terraclimate-normals`, `open-meteo-hourly` (ERA5 via Open-Meteo), GFS, IFS, AIFS, Pangu, WW3 | HadCRUT5, GISTEMP, Berkeley Earth, CERES EBAF, Mauna Loa CO₂, Global Carbon Budget, Forster et al.'s indicators, CMIP6 (ESGF), RCMIP, LR04, EPICA Dome C, ClimateBench, the global LCZ map (§18) | first (the small records) | data library |
| kinesis's catalogue holds Lorenz-63, not these | Lorenz-84, the Eisenman–Wettlaufer column, Saltzman–Maasch, the recharge oscillator, Imbrie and Imbrie (§5–§9) | next | kinesis |

### Test Cases and Small Records

**Closed forms** (derived or recomputed here; the section gives each derivation and flags formulas from memory):

1. Zero-dimensional EBM: T* = (Q(1 − α) − A)/B, restoring rate B/C (§1, eq. code).
2. Two-layer model (C = 7.3, C_D = 106, λ = 1.13, γ = 0.73, ε = 1, F₂ₓ = 3.7): τ_f = 3.88 yr, τ_s = 241.6 yr, a_f = 0.594, ECS = 3.27 K, TCR = 2.014 K (§1).
3. Gregory regression on it: exact for ε = 1; for ε = 1.28 and 4×CO₂, 6.10 K apparent against 6.55 K true (§12).
4. Joos IRF airborne fraction: 0.596, 0.409, 0.235 at 20, 100, 1000 yr; 100-yr integral 52.4 yr (§3). CO₂ doubling: 5.35 ln 2 = 3.71 W m⁻² (§2).
5. Stommel at fixed temperature: fold at f = 1/4, x = 1/2; Cessi form: y± = 2/3 ± √(η² − 3)/(3η) (§4).
6. Recharge oscillator: neutral at μ = 2/3, period ≈ 41 months; delayed oscillator (a = 0.25, b = 0.75): δ_c = 1.741, period 8.89 (§5).
7. Stefan's law: 2.14 m for 4000 freezing degree-days (§7). Halfar exponents 1/9, 1/18, 4/3, 3/7; Nye 4.73 km at 1000 km; Schoof exponent 4.75 (§8).
8. Insolation (e = 0): 433.2 W m⁻² equator at equinox, 541.4 W m⁻² pole at solstice, 172.3 W m⁻² pole annual mean (§9).
9. Cusp folds at ±√(4/27) = ±0.3849 (§13). Gumbel z₁₀₀ = μ + 4.600σ (§15).
10. Canyon sky view factor 0.707, 0.447, 0.243, 0.164 for H/W = 0.5, 1, 2, 3; Oke's two fits differ by up to 1.5 K (§16).

**Small open records** (sizes approximate, {mem} unless stated; terms checked where marked [V]):

| Record | Size | Terms | Where |
|---|---|---|---|
| HadCRUT5 global annual and monthly means (v5.2.0.0) | ~175 annual, ~2,100 monthly rows; gridded 200-member ensemble several GB | Open Government Licence v3 [V] | metoffice.gov.uk/hadobs/hadcrut5 |
| NOAA GML Mauna Loa CO₂ (monthly, annual) | ~800 monthly rows from 1958 | no licence stated; credit Lan (NOAA GML) and Keeling (Scripps) requested [V] | gml.noaa.gov/webdata/ccgg/trends/co2/co2_mm_mlo.csv |
| LR04 benthic stack | ~2,100 rows, 5.3 Myr | no terms beyond a requested citation [V] | lorraine-lisiecki.com/stack.html |
| CMIP6 global means and fields (DECK, historical, ScenarioMIP) | per variable and model, MB to GB | CC BY 4.0 with data citation and acknowledgement [V] | ESGF nodes |
| GISTEMP v4 global means | ~145 annual rows | NASA data; licence not checked: flag | data.giss.nasa.gov/gistemp |
| Berkeley Earth land–ocean global means | ~175 annual rows | licence not checked (believed CC BY): flag | berkeleyearth.org/data |
| CERES EBAF TOA global means | ~300 monthly rows from 2000 | NASA open data, registration may be required: flag | ceres.larc.nasa.gov |
| Global Carbon Budget tables | a few spreadsheets | licence not checked (believed CC BY 4.0): flag | globalcarbonbudget.org |
| Forster et al.'s indicators | annual series of forcing and warming | licence not checked (believed CC BY 4.0): flag | the ESSD papers' data repositories |
| EPICA Dome C CO₂ composite and temperature | ~1,900 and ~5,800 rows | NOAA paleoclimatology archive; terms not checked: flag | ncei.noaa.gov (paleoclimatology) |
| Berger 1978 orbital series | tables in the paper | published coefficients; climlab's implementation MIT [V] | the paper; github.com/climlab/climlab |
| La2004 and La2010 orbital solutions | tables of a few MB | terms of reuse not stated: flag before fetching | IMCCE |
| ClimateBench data | a few GB of NorESM2 annual maps | Zenodo record not checked: flag; code MIT [V] | github.com/duncanwp/ClimateBench |
| Global LCZ map (100 m) | several GB GeoTIFF | believed CC BY 4.0, not checked: flag | Zenodo (Demuzere et al. 2022) |
| Urban flux-tower records (Urban-PLUMBER sites, Preston among them) | half-hourly, ~1–5 yr per site | not checked: flag | Urban-PLUMBER's data papers |

### Interfaces to Other Systems

| Model family | State | Inputs | Outputs | Connects to |
|---|---|---|---|---|
| Zero-dimensional and diffusive EBMs | T, or T(x) with an ice edge | insolation (orbital module), forcing F(t), albedo and diffusivity laws | temperature, ice edge, restoring rates, folds | kinesis transitions; FaIR-type models; the urban energy balance's background climate |
| Two- and three-layer models, FaIR-type emulators | upper and deep temperatures, carbon pools | emissions or concentrations, ERF by agent, calibrated parameter distribution | global temperature, imbalance, TCR, ECS, TCRE, ZEC | pattern scaling (§14); risk domains' scenarios; allocation's evaluators |
| Carbon boxes and chemistry | atmospheric CO₂, ocean DIC and alkalinity, land pools | emissions, temperature | concentration, sinks, airborne fraction, pH | industrial ecology's inventories (emissions in); the economics domain's carbon accounts |
| Ocean boxes (AMOC) | ΔT, ΔS or y, z | freshwater forcing p(t), temperature contrast | overturning strength, folds, hysteresis | cascades; kinesis transitions |
| ENSO oscillators | T_E, h_W (or T(t − δ)) | coupling μ, noise, seasonal modulation | Niño-3.4-like index, period, growth | variability; regional impacts; the urban studio's seasonal risk |
| Sea-ice column and thickness distribution | E or g(h) | seasonal shortwave, longwave, ocean heat, transport | thickness, area, albedo | EBMs (albedo); cryosphere; kinesis Floquet tools |
| Ice-sheet SIA and flowline | H(x, y, t), grounding line | surface mass balance, bed, ocean melt, sliding law | volume, sea-level contribution, folds | geophysics (bed, isostasy); coastal risk |
| Glacial-cycle models | V, CO₂, deep-ocean state, regime | insolation, CO₂ forcing | ice volume, terminations | LR04, EPICA records |
| Pattern scaling and emulators | fields as patterns × global mean + AR(1) noise | global temperature from a reduced model | gridded annual fields with variability | downscaling; ecology and urban studio impacts |
| Extremes and attribution | GEV/GPD parameters with covariates | annual maxima or exceedances, global temperature | return levels, probability ratios | disaster-risk vulnerability; tyche descriptive losses |
| Urban energy balance and heat island | surface and canopy temperatures, storage | radiation from geometry (sky view factor), meteorology (ERA5, forecasts), land cover, anthropogenic heat | fluxes, ΔT of the canopy layer | urban science section and city model; architecture environment |
| Mean radiant temperature and comfort | T_mrt field at pedestrian height | sun position (astronomy), DSM, albedos, surface temperatures, meteorology | T_mrt, UTCI, PET, heat-stress classes | urban studio's people (GHS-POP); risk domains (heat as hazard) |
| LCZ classification | class per cell | building heights and footprints, cover fractions | LCZ map | urban energy balance parameters; urban indicators |

### Insufficiency in the Field

- **Climate sensitivity is still uncertain by a factor of about two** (AR6's very likely 2–5 K), and its pattern dependence makes historical estimates biased in a direction that depends on whether the recent eastern Pacific cooling pattern persists, which models do not reproduce.
- **Thresholds of tipping elements rest on expert judgement and few models.** No element has a threshold derived from first principles with a quantified probability, and cascade models rely on elicited interactions.
- **Conceptual models of glacial cycles are not discriminated by the record.** Several structurally different models fit LR04 and EPICA about equally well, so the 100-kyr problem remains open.
- **Early-warning indicators are reliable only for slow bifurcation tipping**, and real forcings are fast, noisy and multiple. Rate- and noise-induced tipping may give no warning.
- **Machine-learned climate emulators extrapolate poorly** and have not beaten pattern scaling on climate (as opposed to weather) once internal variability is counted. Their conservation properties are unproven.
- **Bias adjustment can make projections look better without making them more correct**, and multivariate adjustment can break physical consistency.
- **Urban climate models have improved little in longwave radiation and momentum in a decade**, and the most complex urban schemes do not outperform the simplest. Anthropogenic heat and advection are barely observed.
- **Ice-sheet projections are dominated by poorly constrained basal and calving processes**, including whether the marine ice-cliff instability exists.
- **Observational records disagree most where coverage was poorest** (the Arctic, Africa, the early ocean), and the top-of-atmosphere imbalance's absolute value depends on ocean heat content.


## Part 3. Atmospheric Chemistry and Air Quality

*Remark.* This Part was written on 2026-12-04 for checking and planning only. Every bibliographic record marked [V] was resolved in this session against Crossref's REST API (`api.crossref.org/works/<DOI>`, which returns the publisher's registered title, venue, volume and pages), against the DOI resolver, or, for software and datasets, against the provider's own page or repository (GitHub's API for stated licences). [S] marks a record confirmed only through a secondary source (a review, a model's documentation, a provider's page that cites it). [M] marks a record recalled from memory and not resolved; such records carry no DOI. The marker attests the bibliographic record, not the claim. After each claim a content code says how the claim itself was read: {txt} read in full text this session, {abs} read from the abstract or the registered metadata and a provider's description, {mem} from memory. Almost all claims here are {abs} or {mem}: full texts behind publishers' walls were not read, and numbers given {mem} must be checked against the source before they become fixtures. Formulas written from memory are flagged "(eq. M)"; they are standard and appear in Seinfeld and Pandis's textbook [M] and in Jacob's *Introduction to Atmospheric Chemistry* [M], but were not compared with a printed page in this session. Anything derived here is marked "derived here". Units are SI unless a field's convention (molecules cm⁻³, ppb, Dobson units, µg m⁻³) is the one in which its data and limits are published; such units are named where they occur.

The Part is organised from the smallest closed system outward: the gas-phase box and its mechanisms (§§1–4), the stratosphere and the troposphere's oxidising capacity (§§5–6), aerosols (§§7–8), removal (§9), the three-dimensional models that compose all of it (§10), the urban scale at which the infrastructure's cities live (§11), the inverse problems of apportionment, emissions and assimilation (§§12–14), what the concentrations do to people, plants and climate (§§15–16), and then the four closing sections the house style asks for.

#### 1. The Gas-Phase Box Is a Stiff Mass-Action System Whose Smallest Cases Have Closed Forms

##### Takeaway

Every chemical model of the atmosphere, from a zero-dimensional box to a global Earth-system model, solves at each grid point the same object: dc/dt = N v(c, T, M, J(t)) + E − D(c), with N a stoichiometric matrix, v mass-action rates whose constants depend on temperature, air density [M] and actinic flux, and E and D emission and deposition terms. The rate constants span about fifteen orders of magnitude in their inverse time scales (O(¹D) quenching in nanoseconds against methane oxidation in years), so the system is stiff. Three small sub-systems have closed-form steady states that make exact tests: the Chapman cycle (oxygen only), the NO–NO₂–O₃ photostationary state of Leighton, and the coupled O–O₃ "odd oxygen" family. These are textbook results, but their algebraic structure (conserved families as the left kernel of N, fast equilibria as a quotient) is exactly what physis's `chemistry` already computes for abstract networks.

##### Cited Findings

- Chapman's mechanism (O₂ + hν → 2O, J₁; O + O₂ + M → O₃ + M, k₂; O₃ + hν → O + O₂, J₃; O + O₃ → 2O₂, k₄) gives, with O in fast equilibrium with O₃ and odd oxygen O_x = O + O₃ in slow balance, the steady state [O₃] = [O₂] (J₁ k₂ [M] / (J₃ k₄))^{1/2} and [O]/[O₃] = J₃ / (k₂ [M] [O₂]) (eq. M). It overestimates observed stratospheric ozone by roughly a factor of two, the discrepancy that led to the catalytic cycles of §5 {mem}. — [Chapman 1930, Mem. R. Meteorol. Soc. 3:103–125 [M]]; the same theory is in [Chapman 1930, Phil. Mag. 10:369–383, "On ozone and atomic oxygen in the upper atmosphere" [V]](https://doi.org/10.1080/14786443009461588).
- The photostationary state: NO₂ + hν → NO + O(³P) (J_NO₂), O + O₂ + M → O₃ + M, NO + O₃ → NO₂ + O₂ (k₃) give [O₃] = J_NO₂ [NO₂] / (k₃ [NO]) when no other oxidant converts NO to NO₂ (eq. M). The Leighton ratio Φ = J_NO₂[NO₂] / (k₃[NO][O₃]) equals 1 in that case; Φ > 1 measures the peroxy radicals (HO₂, RO₂) that make net ozone {mem}. — [Leighton 1961, *Photochemistry of Air Pollution*, Academic Press [M]].
- The kinetic constants used everywhere in the field come from two evaluations: the NASA/JPL panel's *Chemical Kinetics and Photochemical Data for Use in Atmospheric Studies*, whose Evaluation No. 20 was published in 2025 as JPL Publication 25-1 (No. 19, JPL Publication 19-5, 2019–2020; No. 18, 15-10, 2015), and the IUPAC Task Group's datasheets, published in a series of volumes in *Atmospheric Chemistry and Physics* from 2004 {abs}. — [NOAA CSL, list of JPL evaluations, read 2026-12-04 [V]](https://www.csl.noaa.gov/groups/csl5/datasets); [Atkinson et al. 2004, Atmos. Chem. Phys. 4:1461–1738 [V]](https://doi.org/10.5194/acp-4-1461-2004); [Atkinson et al. 2006, Atmos. Chem. Phys. 6:3625–4055 [V]](https://doi.org/10.5194/acp-6-3625-2006).
- Representative constants (JPL form k(T) = A exp(−E/RT), termolecular reactions in Troe's falloff form): NO + O₃, A = 3.0 × 10⁻¹² cm³ molecule⁻¹ s⁻¹, E/R = 1500 K; O + O₃, A = 8.0 × 10⁻¹², E/R = 2060 K; O + O₂ + M, k₀ = 6.0 × 10⁻³⁴ (T/300)^{−2.4} cm⁶ molecule⁻² s⁻¹; OH + CH₄, A = 2.45 × 10⁻¹², E/R = 1775 K (eq. M; JPL values recalled, to be checked against Evaluation No. 20) {mem}. — [Burkholder et al. 2020, JPL Publication 19-5 [S]](https://www.csl.noaa.gov/groups/csl5/datasets).
- The ozone production rate in the troposphere is P(O₃) = k_{HO₂+NO}[HO₂][NO] + Σᵢ k_{RᵢO₂+NO}[RᵢO₂][NO] − (losses), and its dependence on NOx and VOC divides regimes into NOx-limited (radical termination by peroxide formation) and VOC-limited (termination by OH + NO₂ → HNO₃); indicator ratios such as H₂O₂/HNO₃ and HCHO/NO₂ locate a place in the regime (eq. M) {abs}. — [Sillman 1999, Atmos. Environ. 33:1821–1845 [V]](https://doi.org/10.1016/S1352-2310(98)00345-8). The two regimes follow analytically from a balance of radical production P(HOx) against its two sinks, 2k[HO₂]² + … (low NOx) and k[OH][NO₂] (high NOx), giving P(O₃) ∝ [NO] in the first and ∝ [VOC]/[NOx] in the second (eq. M) {abs: title}. — [Kleinman 1994, J. Geophys. Res. 99:16831–16838 [V]](https://doi.org/10.1029/94JD01028).
- The tropospheric OH radical is produced mainly by O₃ + hν → O(¹D) + O₂, O(¹D) + H₂O → 2OH; its prediction from this source is the founding result of tropospheric photochemistry {abs}. — [Levy 1971, Science 173:141–143 [V]](https://doi.org/10.1126/science.173.3992.141).

##### Inferences

- **Derived here: the photostationary state as a fixture.** With k₃ = 3.0 × 10⁻¹² exp(−1500/298) = 1.95 × 10⁻¹⁴ cm³ s⁻¹ and J_NO₂ = 8 × 10⁻³ s⁻¹ (a clear-sky midday value, {mem}), [O₃] = 4.1 × 10¹¹ ([NO₂]/[NO]) molecule cm⁻³, which is 16.7 ppb per unit ratio at 2.46 × 10¹⁹ molecule cm⁻³ (298 K, 1013 hPa). With the families conserved (NOx = NO + NO₂, O_x = O₃ + NO₂ fixed) the steady state is the positive root of k₃(NOx − x)(O_x − x) = J x for x = [NO₂], a quadratic: an exact test of any stiff integrator, of the conservation-law module (`conservation_laws` must return NOx and O_x over ℤ) and of positivity near titration (O_x ≈ NOx, as in a street at night).
- **Derived here: Chapman as a fixture.** At 30 km (US Standard Atmosphere 1976: [M] ≈ 3.8 × 10¹⁷ cm⁻³, T ≈ 227 K), with J₁ = 10⁻¹¹ s⁻¹ and J₃ = 10⁻³ s⁻¹ (assumed), the closed form gives [O₃] ≈ 5.6 × 10¹² cm⁻³, about 15 ppm; atomic oxygen relaxes in 1/(k₂[M][O₂]) ≈ 0.03 s, ozone cycles through O in 1/J₃ ≈ 17 min, and odd oxygen relaxes in 1/(2k₄[O]) ≈ 40 days (with [O] ≈ 1.6 × 10⁸ cm⁻³ from the closed form). The ratio of time scales, about 10⁸ here and larger still with O(¹D), is the elementary illustration of stiffness and of the family (quasi-steady-state) approximation. The infrastructure's meteorology domain already computes [M] and T from the 1976 atmosphere (`meteorology::atmosphere`), so this test needs only the four reactions and two photolysis frequencies.
- **Where it belongs.** The mechanism-independent part (stoichiometry, families as the left kernel, rate laws of JPL/IUPAC/Troe form, a fast-equilibrium quotient, the integrator) is general chemistry: physis's `chemistry`, beside `kinetics.hpp` and `field_kinetics.hpp`. The species, the constants and the photolysis belong to an atmospheric-chemistry home (§ "Insufficiency in the Infrastructure"). physis's `Network` holds mass action with fixed constants; the atmosphere needs rate constants that are functions of (T, [M], [H₂O], J) evaluated each step, and the "third body" M and photons as non-species factors. That is a small extension of `Reaction`, not a new theory.

##### Gaps

- The Chapman memoir of 1930 in the *Memoirs of the Royal Meteorological Society* has no registered DOI that this session could resolve; the *Philosophical Magazine* paper of the same year was resolved by its title only, and its equations were not read.
- JPL Evaluation No. 20's values were not read; the constants above are from memory of Evaluation No. 19 and earlier. A fixture must be regenerated from the evaluation's tables, with the evaluation's number written beside each constant.
- The photostationary state fails near sources (the NO + O₃ titration is not instantaneous on the time scale of mixing in a street, about 10–100 s) and under cloud; any fixture built on it should declare that it tests the solver, not the atmosphere.

#### 2. Chemical Mechanisms Span Three Orders of Magnitude in Size, and Their Differences Dominate the Disagreement of Box Models

##### Takeaway

A mechanism is a finite reaction network that stands for the thousands of organic species actually emitted. Two families exist. *Explicit* mechanisms, of which the Master Chemical Mechanism (MCM) is the reference, write each species by a protocol of structure–activity rules: MCM v3.3.1 has 5,832 species and 17,224 reactions by its provider's count. *Condensed* mechanisms lump species either by bond type (the Carbon Bond family: CB-IV, CB05, CB6), by surrogate molecules (RADM2, RACM, RACM2; SAPRC-07), or by representative intermediates that conserve ozone-forming potential (CRI); they have about 50 to 400 species and 100 to 1000 reactions and are what three-dimensional models run. Intercomparisons find that mechanisms with the same inorganic core disagree on ozone by roughly 10–30 % in polluted conditions and much more on radicals and secondary products, and that the disagreement is in the organic chemistry, not in the solver. The EKMA ozone isopleth (peak ozone as a function of initial VOC and NOx, computed by a box model) is the classical summary of a mechanism's regime behaviour. For the infrastructure the important structural fact is that the explicit mechanisms are *generated* from molecular structure by rules: a reaction network written by graph rewriting on molecules, which morphe and the molecular-science domain already hold in part.

##### Cited Findings

- The MCM is built by a published protocol: initiation by OH, NO₃, O₃ and photolysis with rate coefficients from structure–activity relationships, peroxy-radical reactions with a lumped "RO₂ pool", decomposition and isomerisation of alkoxy radicals {abs}. — [Jenkin, Saunders and Pilling 1997, Atmos. Environ. 31:81–104 [V]](https://doi.org/10.1016/S1352-2310(96)00105-7); [Saunders et al. 2003, Atmos. Chem. Phys. 3:161–180 [V]](https://doi.org/10.5194/acp-3-161-2003); [Jenkin et al. 2003, Atmos. Chem. Phys. 3:181–193 [V]](https://doi.org/10.5194/acp-3-181-2003).
- MCM v3.3.1 revised isoprene's degradation with the HOx-recycling isomerisation of its peroxy radicals {abs}. — [Jenkin et al. 2015, Atmos. Chem. Phys. 15:11433–11459 [V]](https://doi.org/10.5194/acp-15-11433-2015).
- The MCM's website states v3.3.1, "17224 reactions comprising 5832 different species", and offers subsets exported in FACSIMILE and, since 2023-11-13, KPP format; no licence is stated on its front page {abs}. — [MCM, University of York, read 2026-12-04 [V]](https://mcm.york.ac.uk/MCM/).
- The Carbon Bond Mechanism IV lumps organic carbon by bond type (PAR for single-bonded carbon, OLE, ETH, TOL, XYL, and explicit formaldehyde) {abs}. — [Gery et al. 1989, J. Geophys. Res. 94:12925–12956 [V]](https://doi.org/10.1029/JD094iD10p12925). Its successors CB05 and CB6 (with revisions CB6r2–r5 in CMAQ and CAMx) are documented in reports to US agencies rather than journals {mem}. — [Yarwood et al. 2005, CB05, report to US EPA [M]]; [Yarwood et al. 2010, CB6, report [M]].
- The Regional Atmospheric Chemistry Mechanism and its second version lump by reactivity with OH and by molecular surrogate {abs}. — [Stockwell et al. 1990, J. Geophys. Res. 95:16343–16367 (RADM2) [V]](https://doi.org/10.1029/JD095iD10p16343); [Stockwell et al. 1997, J. Geophys. Res. 102:25847–25879 (RACM) [V]](https://doi.org/10.1029/97JD00849); [Goliff, Stockwell and Lawson 2013, Atmos. Environ. 68:174–185 (RACM2) [V]](https://doi.org/10.1016/j.atmosenv.2012.11.038).
- SAPRC-07 is a condensed mechanism derived with a mechanism generation system and evaluated against environmental-chamber experiments {abs}. — [Carter 2010, Atmos. Environ. 44:5324–5335 [V]](https://doi.org/10.1016/j.atmosenv.2010.01.026).
- The Common Representative Intermediates mechanism (CRI v2) reduces the MCM by keeping, for each VOC, the number of NO-to-NO₂ conversions (an index of ozone-forming potential) in its intermediates, and is evaluated against the MCM {abs}. — [Jenkin et al. 2008, Atmos. Environ. 42:7185–7195 [V]](https://doi.org/10.1016/j.atmosenv.2008.07.028).
- Intercomparisons of mechanisms in box models: an early study of the gas-phase chemistry of several chemistry–transport models found ozone agreed better than radicals and reservoir species {abs}. — [Kuhn et al. 1998, Atmos. Environ. 32:693–709 [V]](https://doi.org/10.1016/S1352-2310(97)00329-4). Comparisons of photochemical mechanisms for air-quality modelling {abs}. — [Jimenez, Baldasano and Dabdub 2003, Atmos. Environ. 37:4179–4194 [V]](https://doi.org/10.1016/S1352-2310(03)00567-3). Global schemes compared against the MCM {abs}. — [Emmerson and Evans 2009, Atmos. Chem. Phys. 9:1831–1845 [V]](https://doi.org/10.5194/acp-9-1831-2009). Tagged ozone production potential, which attributes ozone produced to each emitted VOC, differs among mechanisms by VOC {abs}. — [Coates and Butler 2015, Atmos. Chem. Phys. 15:8795–8808 [V]](https://doi.org/10.5194/acp-15-8795-2015).
- The EKMA approach (Empirical Kinetic Modeling Approach) draws isopleths of peak ozone over initial (VOC, NOx) from a one-day trajectory box model, and was the US regulatory method for VOC/NOx control in the 1970s–80s {mem}. — [Dodge 1977, US EPA report [M]].
- Explicit generation by computer (GECKO-A) produces mechanisms with millions of species for long-chain organics {mem}. — [Aumont, Szopa and Madronich 2005, Atmos. Chem. Phys. 5:2497–2517 [V]](https://doi.org/10.5194/acp-5-2497-2005).
- Open box-model frameworks that run these mechanisms: CAABA/MECCA (community box model with the MECCA mechanism, KPP-generated) {abs} — [Sander et al. 2019, Geosci. Model Dev. 12:1365–1385 [V]](https://doi.org/10.5194/gmd-12-1365-2019); F0AM, in MATLAB, GPL-3.0 on GitHub {abs} — [Wolfe et al. 2016, Geosci. Model Dev. 9:3309–3319 [V]](https://doi.org/10.5194/gmd-9-3309-2016), [github.com/AirChem/F0AM, GPL-3.0 [V]](https://github.com/AirChem/F0AM); AtChem2, for the MCM, MIT on GitHub {abs} — [Sommariva et al. 2020, Geosci. Model Dev. 13:169–183 [V]](https://doi.org/10.5194/gmd-13-169-2020), [github.com/AtChem/AtChem2, MIT [V]](https://github.com/AtChem/AtChem2); PyCHAM, a Python box model with aerosol microphysics for chamber simulation, GPL-3.0 {abs} — [O'Meara et al. 2020, J. Open Source Softw. 5:1918 [V]](https://doi.org/10.21105/joss.01918), [github.com/simonom/PyCHAM, GPL-3.0 [V]](https://github.com/simonom/PyCHAM).

##### Inferences

- **A mechanism reader is the first missing piece.** Every mechanism above is distributed as text in one of a few formats: KPP's `.eqn`/`.spc`/`.def` (CAABA/MECCA, GEOS-Chem, WRF-Chem, the MCM's export), FACSIMILE (the MCM), CMAQ's mechanism-definition files, and MICM's JSON or YAML (§3). The infrastructure's habit is a grammar in BNF read by morphe (kategoria, kinesis, apodeixis and thesmos all read their languages so). A reader of KPP's equation language into physis's `Network` plus a table of rate-law expressions is small (the language has species declarations, reactions `{n} A + B = C + 2 D : rate;` and an expression sublanguage for rates) and would at once make every public mechanism a fixture. Derived here.
- **The rate-law sublanguage is the hard part.** KPP's rate expressions call functions (ARR, TROE, EP2, EP3 for the HNO₃ and HO₂NO₂ forms, photolysis lookups), and the MCM's FACSIMILE files use named generic rate coefficients (KRO2NO, KMT01 …). A reader must name each function and its source (JPL or IUPAC form) and refuse what it does not know, in the infrastructure's manner of a refusal with a reason.
- **Generation by rules belongs beside graph rewriting.** The MCM protocol and GECKO-A are rule systems that act on molecular graphs: abstraction of a hydrogen at a site with a structure–activity rate, addition to a double bond, decomposition of an alkoxy radical. morphe holds double-pushout graph rewriting with relabelling and canonical forms; molecular-science holds molecules as labelled graphs read from SMILES. A generator of explicit mechanisms is therefore a composition the infrastructure is unusually well placed for, in molecular-science's planned `reactions` module, after the reader. This is research, not a first priority (derived here).
- **Mechanism reduction is a general method.** Lumping, quasi-steady-state species and directed-relation-graph reduction name no molecule; they act on any network and its Jacobian, and belong in physis's `chemistry` (with heuresis for searches over lumpings, if one wants an evolutionary reduction scored on a box-model ensemble).
- **Order.** (1) KPP reader into `Network` with typed rate laws; (2) the MCM inorganic core and one condensed mechanism (CB6 or RACM2, whichever's text is cleanly licensed) as fixtures; (3) EKMA isopleths as a computed figure (a grid of box-model runs: a direct use of the infrastructure's ensemble tools); (4) reduction; (5) generation.

##### Gaps

- The licences of the mechanisms themselves are unclear. The MCM's front page states none; CB6's text is in CAMx's and CMAQ's distributions (CMAQ is MIT), SAPRC's files are on its author's site, RACM2 is published in a journal's supplement. A mechanism is a set of facts (rate constants, products), which may not be copyrightable in every jurisdiction, but the files are; each fixture must record where its text came from and under what terms.
- CB05 and CB6 are documented only in reports to agencies; their journal descriptions were not found this session, and the citations above are [M].
- The numbers on mechanism disagreement (10–30 % on ozone) are a summary from memory of the intercomparisons, not values read from them.
- No intercomparison found in this session gives a small mechanism with a published reference solution to many digits that a new solver could be held to (KPP's examples come closest, §3); such a benchmark is something the infrastructure could publish.

#### 3. Stiff Chemistry Is Solved by Generated Code and Rosenbrock or BDF Methods, and the Licences of the Generators Matter

##### Takeaway

The integration of atmospheric chemistry is a solved problem in principle and an expensive one in practice: chemistry is typically half or more of a chemical transport model's run time. Since the 1990s benchmarks have shown that linearly implicit Rosenbrock methods of order 2–4 with embedded error control (ROS2, ROS3, RODAS3, RODAS4) and variable-order BDF codes (LSODE, VODE, CVODE) are the reliable choices at the relaxed tolerances (relative 10⁻² to 10⁻³) the field uses, and that their cost is dominated by the sparse LU factorisation of I − hγJ. Code generation is how the field gets that sparsity: the Kinetic PreProcessor (KPP) reads a mechanism and writes the right-hand side, the analytic Jacobian, a symbolically pre-ordered sparse LU and an integrator from a library of templates. Newer frameworks (MICM in NCAR's MUSICA, CAMP) do the same at run time from JSON. The licences differ sharply: KPP is GPL (version 2 or later in the GEOS-Chem fork, version 3 in the community repository), MICM is Apache-2.0, CAMP is MIT, SUNDIALS is BSD-3-Clause. physis already has an L-stable SDIRK for stiff kinetics in a well-mixed volume (`integrate_stiff`), and the climate domain has a ROS2 with error control (`climate::geochem_sphere::solve_ros2`); neither has a sparse Jacobian, symbolic LU or code generation, and the ROS2 is in a domain where a general method does not belong.

##### Cited Findings

- KPP translates a chemical mechanism into Fortran, C or MATLAB code for the ODE function, its Jacobian (sparse, in a fixed order chosen to reduce fill-in), Hessian and adjoint, with a library of Rosenbrock, Runge–Kutta and BDF integrators {abs}. — [Damian et al. 2002, Comput. Chem. Eng. 26:1567–1579 [V]](https://doi.org/10.1016/S0098-1354(02)00128-X); [Sandu and Sander 2006, Atmos. Chem. Phys. 6:187–195 [V]](https://doi.org/10.5194/acp-6-187-2006).
- KPP's repositories: the community repository states GPL-3.0; GEOS-Chem's fork carries a licence text "under the terms of the General Public Licence … either version 2 of the License, or (at your option) any later version" {txt: licence files read}. — [github.com/KineticPreProcessor/KPP, GPL-3.0 [V]](https://github.com/KineticPreProcessor/KPP); [github.com/geoschem/KPP, LICENSE.txt [V]](https://github.com/geoschem/KPP).
- An adaptive auto-reduction solver, which at each step drops species and reactions whose rates fall below a threshold, speeds up chemistry in GEOS-Chem through KPP {abs: title}. — [Lin et al. 2023, J. Adv. Model. Earth Syst. 15:e2022MS003293 [V]](https://doi.org/10.1029/2022MS003293).
- Benchmarks of stiff solvers on atmospheric mechanisms: Rosenbrock methods with embedded error control were found efficient and robust at the tolerances of air-quality models {abs: title}. — [Sandu et al. 1997, Atmos. Environ. 31:3459–3472 [V]](https://doi.org/10.1016/S1352-2310(97)83212-8). The second-order ROS2 with γ = 1 + 1/√2 for stiff atmospheric chemistry is L-stable and positivity-friendly {mem}. — [Verwer et al. 1999, SIAM J. Sci. Comput. 20:1456–1480 [V]](https://doi.org/10.1137/S1064827597326651). Implicit and explicit solvers were compared on the same problems in Part I of the benchmarks {abs: title} — [Sandu et al. 1997, Atmos. Environ. 31:3151–3166 [V]](https://doi.org/10.1016/S1352-2310(97)00059-9); and an earlier comparison of stiff ODE solvers for atmospheric chemistry {abs: title} — [Verwer et al. 1996, Atmos. Environ. 30:49–58 [V]](https://doi.org/10.1016/1352-2310(95)00283-5).
- A Rosenbrock step of s stages solves (I − hγJ) kᵢ = h f(yₙ + Σⱼ<ᵢ αᵢⱼ kⱼ) + hJ Σⱼ<ᵢ γᵢⱼ kⱼ and sets yₙ₊₁ = yₙ + Σ bᵢ kᵢ, with an embedded solution for the error estimate; one LU factorisation of I − hγJ per step serves all stages (eq. M). — [Hairer and Wanner 1996, *Solving Ordinary Differential Equations II*, Springer [V]](https://doi.org/10.1007/978-3-642-05221-7).
- SUNDIALS (CVODE for BDF/Adams, IDA, KINSOL) is a suite of nonlinear and differential-algebraic solvers {abs}. — [Hindmarsh et al. 2005, ACM Trans. Math. Softw. 31:363–396 [V]](https://doi.org/10.1145/1089014.1089020). Its licence is BSD-3-Clause {mem}.
- MUSICA, NCAR's infrastructure for chemistry and aerosols across scales, separates chemistry from host models; its chemistry solver MICM is Apache-2.0 on GitHub, with a box/column model, MusicBox, also Apache-2.0 {abs}. — [Pfister et al. 2020, Bull. Am. Meteorol. Soc. 101:E1743–E1760 [V]](https://doi.org/10.1175/BAMS-D-19-0331.1); [github.com/NCAR/micm, Apache-2.0 [V]](https://github.com/NCAR/micm); [github.com/NCAR/music-box, Apache-2.0 [V]](https://github.com/NCAR/music-box); [github.com/NCAR/musica, Apache-2.0 [V]](https://github.com/NCAR/musica).
- CAMP (Chemistry Across Multiple Phases) builds the gas, aerosol and aqueous chemistry of a model at run time from JSON input and solves it with CVODE {abs: title}. — [Dawson et al. 2022, Geosci. Model Dev. 15:3663–3689 [V]](https://doi.org/10.5194/gmd-15-3663-2022); [github.com/open-atmos/camp, MIT [V]](https://github.com/open-atmos/camp).
- Older and simpler solvers survive in operational models: the Euler-backward iterative (EBI) solver with species grouped for analytic sub-solutions, and the two-step Gauss–Seidel solver TWOSTEP {mem}. — [Hertel et al. 1993, Atmos. Environ. 27A:2591–2611 [M]].
- In the infrastructure: physis's `field_kinetics.hpp` steps kinetics of any form by Strang splitting with an L-stable SDIRK for the reaction part and `integrate_stiff` for a well-mixed volume, with dense Newton iterations per vertex {txt: header read}; `climate::geochem_sphere` holds `solve_ros2`, a two-stage L-stable Rosenbrock with γ = 1 − 1/√2, embedded error control and positivity clipping, applied to a six-variable normalised CO₂–CH₄–OH–H₂O–O₃–aerosol box {txt: header read}.

##### Inferences

- **What is needed, in order (derived here).**
  1. *Typed rate laws and a run-time evaluator* in physis's `chemistry`: Arrhenius, Troe falloff, the JPL and IUPAC special forms, photolysis frequencies as inputs, third-body and water dependence. Small and exact to test.
  2. *Analytic Jacobians.* calx's jets (forward differentiation, its decision 0005) give the Jacobian of any network's rate function at once; for mass action the Jacobian is also exact symbolically from N and α. Both should agree, which is itself a check.
  3. *Sparse symbolic LU with fill-reducing order*, computed once per mechanism (minimum degree or KPP's "diagonal Markowitz" heuristic), then numeric LU per step. This is general linear algebra and belongs in calx (it currently has CSR, conjugate gradients, dense and band LU).
  4. *Rosenbrock family with embedded error control* (ROS2, ROS3, RODAS3, RODAS4, Rodas5P) and a *BDF with variable order* in calx's `integrators`, each taking a sparse Jacobian. The ROS2 in `climate::geochem_sphere` should move down to calx (the infrastructure's rule that a general method is written in its foundation), where it would be checked on the Chapman and Leighton fixtures and on the classical stiff tests (Robertson's problem, HIRES, OREGO).
  5. *Optional code generation.* The infrastructure is C++20 header-only; a template-generated right-hand side and Jacobian for a mechanism fixed at compile time (constexpr stoichiometry) would give KPP's speed without its licence. A reader plus run-time sparse evaluation, as MICM does, is simpler and may suffice; generation is an optimisation, later.
- **Licences.** KPP's integrator templates are copied into the code it generates, so code generated by KPP carries GPL text; an MIT infrastructure must not vendor KPP or its templates. Its *input language* is not the licensed object, so a reader of `.eqn` files written from the documentation is free to write. MICM (Apache-2.0) and CAMP (MIT) are compatible with MIT and could serve as cross-checks or be borrowed behind an interface; SUNDIALS (BSD-3) likewise. Derived here; confirm with the licences' texts before any code is borrowed.
- **Positivity and conservation.** Atmospheric species span 10⁻⁵ to 10¹⁹ molecule cm⁻³; negative values from overshoot are clipped in practice, which breaks conservation of families. The infrastructure's checks should include the conservation of the left-kernel combinations (which physis already computes over ℤ) to the solver's tolerance, and should report clipping rather than hide it.
- **Ensembles.** The infrastructure's strength in deterministic parallel execution (calx's task graphs and lanes) maps onto the field's main cost: independent boxes at every grid point. Vectorising across boxes (the same mechanism, many cells) is what MICM and KPP's "vector" mode do; calx's lanes are the place.

##### Gaps

- The licence of KPP's *generated* code is not stated explicitly in the licence files read; whether output that embeds integrator templates is a derived work is the usual GPL question, not settled here.
- The SUNDIALS licence was not resolved this session ([M]); the ROS2 paper was resolved by its title only.
- No published benchmark gives a full mechanism's solution at, say, 10⁻¹⁰ relative error over a diurnal cycle that a new solver could be held to digit for digit; papers report solver comparisons at the field's tolerances. A reference solution computed by the infrastructure in extended precision (morphe's rationals cannot exponentiate, but long double or double-double with tight tolerances can) would be a contribution.
- The cost share of chemistry in CTMs ("half or more") is from memory; it varies by model and mechanism.

#### 4. Photolysis Frequencies Are Integrals of Actinic Flux, and the Fast Schemes Trade Spectral Resolution for Cloud Treatment

##### Takeaway

A photolysis frequency is J = ∫ σ(λ, T) φ(λ, T) F(λ) dλ over roughly 120–750 nm, with σ the absorption cross-section, φ the quantum yield (both from JPL and IUPAC) and F the spherically integrated actinic flux, which depends on solar zenith angle, the overhead ozone column, aerosols, clouds and surface albedo (eq. M). Two families of codes compute F. The Tropospheric Ultraviolet and Visible model (TUV) solves radiative transfer with many wavelength bins and discrete ordinates (DISORT) or two-stream methods, and is the reference used to build lookup tables; its successor TUV-x is Apache-2.0 on GitHub. Fast-J, Fast-JX and Cloud-J compress the spectrum into about 18 bins with an eight-stream scattering solution and treat cloud overlap, and run inside global models. The infrastructure has no radiative transfer at all (meteorology's `radiation_budget` and physis's `radiation` are planned); photolysis is the narrowest place where it is needed first, and a clear-sky table from a two-stream solution is a reasonable first step.

##### Cited Findings

- Fast-J computes photolysis rates in and below cloud with an eight-stream solution in seven wavelength bins for the troposphere {abs: title}. — [Wild, Zhu and Prather 2000, J. Atmos. Chem. 37:245–282 [V]](https://doi.org/10.1023/A:1006415919030). Fast-J2 extends it to the stratosphere {abs: title}. — [Bian and Prather 2002, J. Atmos. Chem. 41:281–296 [V]](https://doi.org/10.1023/A:1014980619462).
- Cloud-J 7.3 treats correlated overlapping cloud fields by sampling cloud-overlap configurations {abs: title}. — [Prather 2015, Geosci. Model Dev. 8:2587–2595 [V]](https://doi.org/10.5194/gmd-8-2587-2015). Fast-JX v6.4 was implemented in the UK Met Office's UKCA chemistry {abs: title}. — [Telford et al. 2013, Geosci. Model Dev. 6:161–177 [V]](https://doi.org/10.5194/gmd-6-161-2013).
- DISORT, a numerically stable discrete-ordinate algorithm for multiple scattering and emission in layered media, underlies TUV's accurate mode and many retrievals {abs: title}. — [Stamnes et al. 1988, Appl. Opt. 27:2502–2509 [V]](https://doi.org/10.1364/AO.27.002502).
- TUV is described in a handbook chapter on tropospheric UV radiation and its algorithms {mem}. — [Madronich and Flocke 1999, in *Environmental Photochemistry*, Handbook of Environmental Chemistry 2L, Springer, 1–26 [M]]. TUV-x, a photolysis rate constant calculator, is Apache-2.0 {abs}. — [github.com/NCAR/TUV-x, Apache-2.0 [V]](https://github.com/NCAR/TUV-x).
- The cross-sections and quantum yields used by all these codes are those of the JPL and IUPAC evaluations (§1), which also tabulate the temperature dependence of σ for O₃ (Hartley and Huggins bands), NO₂ and HCHO {mem}.
- Representative clear-sky noon values at the surface in mid-latitude summer: J(NO₂) ≈ 8–9 × 10⁻³ s⁻¹; J(O₃ → O(¹D)) ≈ 3–4 × 10⁻⁵ s⁻¹; J(HCHO, radical channel) ≈ 3 × 10⁻⁵ s⁻¹ (eq. M; values recalled, order-of-magnitude only) {mem}.

##### Inferences

- **What photolysis needs from elsewhere.** Solar zenith angle at a place and instant (the astronomy domain computes the Sun's position; the Urban Science Workbench already lights cities by it), the ozone column (a climatology or the CAMS reanalysis, §14), surface albedo (remote sensing), aerosol optical depth and cloud fraction (meteorology). All but the radiative transfer exist or are data. Derived here.
- **Where it belongs.** Radiative transfer through a plane-parallel or spherical atmosphere is physics that names no species; it belongs in physis's planned `radiation` (a two-stream and a discrete-ordinate solver with Rayleigh scattering), and the cross-sections and quantum yields belong with the atmospheric-chemistry data, read from the evaluations' tables by the data library. The atmospheric-chemistry home then evaluates J by quadrature over bins.
- **First step (derived here).** A clear-sky delta-Eddington two-stream in about 100 bins from 290 to 420 nm with a fixed ozone column, checked against tabulated TUV output for a few zenith angles, gives J(NO₂) and J(O¹D) within roughly 10–20 % at the surface, which is sufficient for urban box models and much better than a constant. TUV-x (Apache-2.0) can generate the reference tables; its output, not its code, would enter the fixtures.
- **Cloud and urban shading.** Inside a street canyon the actinic flux is reduced by the canyon's sky-view factor and its walls' reflection; the urban-science domain's `section` already measures a street's enclosure and the sky of its section, and architecture's `environment` computes sun and shade on faces. Photolysis in a canyon is therefore composable in this infrastructure, where most urban chemistry models take it as a parameter. Derived here; I found no standard model of canyon actinic flux in this session.

##### Gaps

- TUV's documentation chapter and the Fast-JX code's licence were not verified; Fast-JX is distributed from its author's group page, and its terms were not read.
- The representative J values are from memory and should not be used as fixtures; tabulated TUV output for named conditions should be.
- The uncertainty of quantum yields (the O(¹D) yield of ozone near 310 nm; the NO₃ quantum yields) propagates into OH and is rarely carried in models; an uncertainty analysis by tyche's Sobol' indices over σ and φ would be straightforward once J is computed.

#### 5. Stratospheric Ozone Loss Is Catalytic, and the Ozone Hole Requires Heterogeneous Chemistry on Polar Stratospheric Clouds

##### Takeaway

Chapman's oxygen-only cycle overestimates ozone because small amounts of radicals X (H, OH, NO, Cl, Br) destroy odd oxygen catalytically: X + O₃ → XO + O₂, XO + O → X + O₂, net O + O₃ → 2O₂, each X destroying thousands of ozone molecules before it is held in a reservoir (HCl, ClONO₂, HNO₃). The catalysts were found in sequence: HOx (Bates and Nicolet 1950), NOx (Crutzen 1970; Johnston 1971 for supersonic aircraft), chlorine (Stolarski and Cicerone 1974; Molina and Rowland 1974 for CFCs). The Antarctic ozone hole (Farman et al. 1985) could not be explained by gas-phase chemistry: it needs reactions on polar stratospheric cloud particles (nitric acid trihydrate, supercooled ternary solutions, ice) that convert reservoirs to active chlorine (ClONO₂ + HCl → Cl₂ + HNO₃), the ClO-dimer cycle that needs no atomic oxygen, and denitrification by sedimenting particles. The models used for the Montreal Protocol's assessments are two-dimensional models for long scenarios, three-dimensional chemical transport models driven by reanalyses (SLIMCAT/TOMCAT) and chemistry–climate models (the CCMI ensemble); the assessments' scenario quantity, equivalent effective stratospheric chlorine (EESC), is a closed-form weighted sum that the infrastructure can compute exactly.

##### Cited Findings

- Hydrogen radicals from water vapour as a sink of odd oxygen {abs: title}. — [Bates and Nicolet 1950, J. Geophys. Res. 55:301–327 [V]](https://doi.org/10.1029/JZ055i003p00301).
- Nitrogen oxides catalyse ozone loss {abs: title}. — [Crutzen 1970, Q. J. R. Meteorol. Soc. 96:320–325 [V]](https://doi.org/10.1002/qj.49709640815); supersonic transport's exhaust as a source {abs: title} — [Johnston 1971, Science 173:517–522 [V]](https://doi.org/10.1126/science.173.3996.517).
- Chlorine as a catalyst and CFCs as its source {abs: title}. — [Stolarski and Cicerone 1974, Can. J. Chem. 52:1610–1615 [V]](https://doi.org/10.1139/v74-233); [Molina and Rowland 1974, Nature 249:810–812 [V]](https://doi.org/10.1038/249810a0).
- Large losses of total ozone over Antarctica in spring, attributed in the paper to a seasonal ClOx/NOx interaction {abs: title}. — [Farman, Gardiner and Shanklin 1985, Nature 315:207–210 [V]](https://doi.org/10.1038/315207a0). Heterogeneous reactions on polar stratospheric clouds proposed as the mechanism {abs: title}. — [Solomon et al. 1986, Nature 321:755–758 [V]](https://doi.org/10.1038/321755a0). The ClO self-reaction producing Cl₂O₂, the basis of the dimer cycle 2(Cl + O₃ → ClO + O₂); ClO + ClO + M → Cl₂O₂ + M; Cl₂O₂ + hν → Cl + ClOO; ClOO + M → Cl + O₂, net 2O₃ → 3O₂ {abs: title; cycle eq. M}. — [Molina and Molina 1987, J. Phys. Chem. 91:433–436 [V]](https://doi.org/10.1021/j100286a035).
- Particle composition: nitric acid trihydrate is stable at polar stratospheric temperatures {abs: title} — [Hanson and Mauersberger 1988, Geophys. Res. Lett. 15:855–858 [V]](https://doi.org/10.1029/GL015i008p00855); an analytic expression gives the composition of supercooled HNO₃–H₂SO₄–H₂O droplets, used in models {abs: title} — [Carslaw, Luo and Peter 1995, Geophys. Res. Lett. 22:1877–1880 [V]](https://doi.org/10.1029/95GL01668).
- Review of concepts and history of stratospheric ozone depletion {abs: title}. — [Solomon 1999, Rev. Geophys. 37:275–316 [V]](https://doi.org/10.1029/1999RG900008).
- In a "world avoided" simulation with unregulated ODSs growing 3 % per year, 17 % of the global column was destroyed by 2020 and 67 % by 2065 relative to 1980; tropical lower-stratospheric ozone collapsed after 2053 by heterogeneous chemistry, and erythemal UV more than doubled in northern mid-latitude summer by 2060 {abs}. — [Newman et al. 2009, Atmos. Chem. Phys. 9:2113–2128 [V]](https://doi.org/10.5194/acp-9-2113-2009).
- EESC is computed from surface mixing ratios of each halocarbon, its number of chlorine and bromine atoms, a fractional release factor and an age-of-air spectrum, with bromine weighted by a factor α ≈ 60 relative to chlorine (eq. M for the value of α) {abs: title}. — [Newman et al. 2007, Atmos. Chem. Phys. 7:4537–4552 [V]](https://doi.org/10.5194/acp-7-4537-2007).
- The global models of the Chemistry–Climate Model Initiative phase 1 are reviewed, with their chemistry, transport and heterogeneous schemes {abs: title}. — [Morgenstern et al. 2017, Geosci. Model Dev. 10:639–671 [V]](https://doi.org/10.5194/gmd-10-639-2017). The off-line CTM TOMCAT/SLIMCAT, driven by analysed winds {abs: title}. — [Chipperfield 2006, Q. J. R. Meteorol. Soc. 132:1179–1203 [V]](https://doi.org/10.1256/qj.05.51).
- The Montreal Protocol's reductions of ODS also avoided a radiative forcing several times larger than the first commitment of the Kyoto Protocol (eq. none; number recalled) {mem}. — [Velders et al. 2007, Proc. Natl Acad. Sci. 104:4814–4819 [V]](https://doi.org/10.1073/pnas.0610328104).
- An unexpected, persistent increase in global CFC-11 emissions after 2012 was detected from the slowing of its atmospheric decline {abs: title}. — [Montzka et al. 2018, Nature 557:413–417 [V]](https://doi.org/10.1038/s41586-018-0106-2). Emergence of healing in the Antarctic ozone layer in September {abs: title}. — [Solomon et al. 2016, Science 353:269–274 [V]](https://doi.org/10.1126/science.aae0061).
- The WMO/UNEP *Scientific Assessment of Ozone Depletion: 2022* projected the return of Antarctic springtime column ozone to 1980 values around 2066, Arctic around 2045 and the near-global (60°S–60°N) mean around 2040 {mem}. — [WMO 2022, Global Ozone Research and Monitoring Project Report No. 278 [M]].

##### Inferences

- **Relevance to the infrastructure's purposes.** Stratospheric chemistry enters urban design and policy through surface UV (the UV index, skin cancer, materials) and through climate (ozone and halocarbons as forcers, HFCs under the Kigali Amendment). For a city, the stratosphere is a boundary condition: an ozone column climatology or reanalysis that sets photolysis and UV at the surface. A full stratospheric mechanism is *later*. Derived here.
- **What is cheap and exact.** EESC (a weighted, lagged sum of mixing ratios), ODP-weighted emissions and the Chapman-plus-catalysis box (Chapman, then NOx, HOx, ClOx cycles as fixed-family steady states) are learning artefacts with closed forms or simple integrations; they would sit in the atmospheric-chemistry home as `stratosphere` with checks against the closed forms of §1. The climate domain's `geochem_sphere` holds a normalised "Chapman + catalytic NOx/ClOx" ozone equation in Dobson units with dimensionless catalytic loads; it is a conceptual model, not a chemical mechanism, and should be labelled so where it is presented beside one (derived here, from reading its header).
- **Heterogeneous chemistry is general.** Reactive uptake on particles, rate = (γ c̄ A / 4)[X] with γ the uptake coefficient, c̄ the mean molecular speed and A the surface area density (eq. M), is the same expression for PSCs, sulphate aerosol, mineral dust and urban surfaces (N₂O₅ uptake at night, HONO formation on walls). It belongs in physis's `chemistry` as a rate law of a declared form, with the aerosol's surface area from §7.

##### Gaps

- The 2022 WMO assessment's projected recovery dates are from memory; the report was not read, and no DOI was resolved for it.
- The magnitude of the Montreal Protocol's avoided forcing in Velders et al. is recalled, not read.
- Models still underestimate the depth of Arctic ozone loss in cold years and disagree on the recovery of lower-stratospheric ozone at mid-latitudes, where observations show continued decline; the role of very short-lived halogens (CH₂Cl₂, bromoform) is uncertain. These are known open problems {mem}.

#### 6. The Troposphere's Oxidising Capacity Is Set by OH, Which Is Inferred, Not Observed, Globally

##### Takeaway

The hydroxyl radical removes most reduced gases (CH₄, CO, VOCs, HCFCs, SO₂, NO₂), so its global abundance (about 10⁶ molecule cm⁻³ in a mass-weighted mean) sets the lifetime of methane and of most pollutants. OH's local lifetime is about one second and it cannot be measured globally; its mean is inferred from methyl chloroform (CH₃CCl₃), a gas with known emissions removed mainly by OH, giving a methane lifetime against tropospheric OH of about 11 years and a total atmospheric lifetime of about 9 years. Because methane is itself OH's main sink after CO, adding methane lowers OH and lengthens methane's lifetime: the perturbation lifetime exceeds the steady-state lifetime by a feedback factor f ≈ 1.3–1.4. Models agree on the global mean OH within about 10 % of observation-derived values but disagree in its distribution and sign of change: the ACCMIP models' preindustrial-to-present changes range from −12.7 % to positive, and their northern/southern hemispheric ratios (1.13–1.42) contradict observation-based estimates that place more OH in the south. Isoprene's chemistry in forests was for years the largest local failure: measured OH far exceeded modelled OH, resolved in part by HOx-regenerating isomerisation of isoprene's peroxy radicals.

##### Cited Findings

- Seventeen ACCMIP models overestimate present-day mean OH by 5–10 % relative to methane- and methyl-chloroform-derived lifetimes, simulate north/south ratios of 1.13 to 1.42 against observation-based estimates of higher southern OH, and differ in the preindustrial-to-present change from −12.7 % to an increase, the global mean changing little because increases in humidity, ozone, NOx and UV are offset by increases in CH₄, CO and NMVOC {abs}. — [Naik et al. 2013, Atmos. Chem. Phys. 13:5277–5298 [V]](https://doi.org/10.5194/acp-13-5277-2013).
- CMIP6/AerChemMIP models find tropospheric OH changed little from 1850 to about 1980 and then rose about 9 % to 2014, driven by more NOx and less CO; halocarbons reduced the stratospheric methane lifetime by about 15–40 % {abs}. — [Stevenson et al. 2020, Atmos. Chem. Phys. 20:12905–12920 [V]](https://doi.org/10.5194/acp-20-12905-2020).
- In three CTMs over 1997–2009, temperature, water vapour, the stratospheric ozone column, biomass burning and lightning NOx dominate the interannual variability of methane's lifetime; a parametric model of the CTMs reproduces it and propagates uncertainties to 2100; the methane 100-year GWP with stratospheric effects is estimated at 32 {abs}. — [Holmes et al. 2013, Atmos. Chem. Phys. 13:285–302 [V]](https://doi.org/10.5194/acp-13-285-2013).
- Reactive greenhouse gas scenarios were explored systematically for uncertainties in methane's lifetime and its feedback {abs: title}. — [Prather, Holmes and Hsu 2012, Geophys. Res. Lett. 39:L09803 [V]](https://doi.org/10.1029/2012GL051440). The theory of the feedback: a perturbation decays with the lifetime of the chemical system's slowest eigenmode, not the species' own lifetime, so for methane τ_pert = f τ with f = 1/(1 − s) and s = ∂ ln τ / ∂ ln [CH₄] ≈ 0.28–0.32 (eq. M for the value of s) {abs: title}. — [Prather 1994, Geophys. Res. Lett. 21:801–804 [V]](https://doi.org/10.1029/94GL00840).
- Methyl chloroform observations implied substantial OH variations in the 1980s–1990s {abs: title} — [Prinn et al. 2001, Science 292:1882–1888 [V]](https://doi.org/10.1126/science.1058673); a later analysis found small interannual variability of global OH {abs: title} — [Montzka et al. 2011, Science 331:67–69 [V]](https://doi.org/10.1126/science.1197640).
- For 2008–2017, global methane emissions by atmospheric inversions were 576 Tg CH₄ yr⁻¹ (range 550–594), about 60 % anthropogenic, and the destruction by OH is one of the two main challenges to closing the budget {abs}. — [Saunois et al. 2020, Earth Syst. Sci. Data 12:1561–1623 [V]](https://doi.org/10.5194/essd-12-1561-2020).
- OH correlates closely with solar UV (J(O¹D)) at a mid-latitude site over five years, a near-linear relation {abs: title}. — [Rohrer and Berresheim 2006, Nature 442:184–187 [V]](https://doi.org/10.1038/nature04924). Measurements of OH and HO₂ by laser-induced fluorescence and chemical ionisation are reviewed {abs: title}. — [Heard and Pilling 2003, Chem. Rev. 103:5163–5198 [V]](https://doi.org/10.1021/cr020522s).
- Over a tropical forest, measured OH was far above models' values: the oxidation capacity is sustained by a forest {abs: title} — [Lelieveld et al. 2008, Nature 452:737–740 [V]](https://doi.org/10.1038/nature06870); HOx regeneration through the isomerisation of isoprene's peroxy radicals was proposed {abs: title} — [Peeters, Nguyen and Vereecken 2009, Phys. Chem. Chem. Phys. 11:5935 [V]](https://doi.org/10.1039/b908511d).
- The global tropospheric ozone budget (production ≈ 4500–5000 Tg yr⁻¹, chemical loss ≈ 4000–4500, deposition ≈ 1000, stratospheric input ≈ 500) varies widely among models {abs: title; numbers mem}. — [Wild 2007, Atmos. Chem. Phys. 7:2643–2660 [V]](https://doi.org/10.5194/acp-7-2643-2007); ACCMIP projected tropospheric ozone from preindustrial to 2100 {abs: title} — [Young et al. 2013, Atmos. Chem. Phys. 13:2063–2090 [V]](https://doi.org/10.5194/acp-13-2063-2013).
- The climate domain's `geochem_sphere` takes the methane–OH coupling as CH₄ oxidation at k(T) = k₂₈₈ exp(−1775 (1/T − 1/288.15)) with a normalised OH whose production scales with O₃ and the square root of humidity and whose loss rises with CH₄, set so that the lifetime is about 10 years at 14 °C {txt: header read}.

##### Inferences

- **A one-box methane–CO–OH model is a first-class fixture (derived here).** d[CH₄]/dt = E_CH₄ − k₁[OH][CH₄]; d[CO]/dt = E_CO + k₁[OH][CH₄] − k₂[OH][CO]; and OH in steady state, [OH] = P_OH / (k₁[CH₄] + k₂[CO] + k_X), gives the feedback factor analytically: with [CO] and P_OH held fixed, τ = 1/(k₁[OH]) = (k₁[CH₄] + k₂[CO] + k_X)/(k₁P_OH), so s = ∂ ln τ / ∂ ln [CH₄] = k₁[CH₄]/(k₁[CH₄] + k₂[CO] + k_X), the share of OH's loss due to methane; counting the CO that methane's own oxidation yields (each CH₄ oxidised consumes a second OH through its CO) raises s towards twice that share. It reproduces f ≈ 1.3–1.4 with present-day numbers, has exact Jacobian eigenvalues (the "eigenstates" of Prather 1994), and connects the physis `Network` with conservation and eigen-analysis tools the infrastructure already has. It would replace the normalised OH equation in `geochem_sphere` with one whose parameters have chemical meaning; that replacement is the climate domain's decision, and is recommended here.
- **Methyl chloroform inversion is a small inverse problem.** One species, known emissions (from industry reports), two boxes (hemispheres) with exchange: estimating OH and its trend with uncertainty is a tyche problem (state-space, Kalman or Bayesian), suitable as a learning artefact and as a check of the infrastructure's inference tools on a real record (NOAA's and AGAGE's methyl chloroform series are open; their terms must be checked).
- **For cities.** OH sets the photochemical age of urban plumes and the lifetime of NO₂ (a few hours at midday). The urban box needs OH computed, not prescribed; this comes with any mechanism of §2.

##### Gaps

- The numerical values of the tropospheric ozone budget and of the feedback sensitivity s are from memory; Wild (2007) and Prather (1994) were resolved by title only.
- The cause of methane's renewed growth since 2007 (wetlands, agriculture, fossil leakage, or a fall in OH) is unresolved; the methyl chloroform constraint weakens as the gas disappears from the atmosphere, and no replacement tracer is established {mem}.
- Halogen chemistry in the troposphere (bromine and iodine from the ocean) reduces ozone and OH and is omitted in most regional models {mem}.

#### 7. Aerosol Microphysics Is Represented by Sections, Modes or Particles, and Nucleation Rates Now Come From Chamber Experiments

##### Takeaway

An aerosol is a population of particles distributed over size and composition, governed by the general dynamic equation: ∂n(v)/∂t = ½ ∫₀^v K(v − v′, v′) n(v − v′) n(v′) dv′ − n(v) ∫₀^∞ K(v, v′) n(v′) dv′ − ∂(I(v) n(v))/∂v + J₀ δ(v − v₀) + E(v) − R(v) n(v), with K the coagulation kernel, I the condensational growth rate, J₀ the nucleation rate at the critical size v₀, E emission and R removal (eq. M). Three discretisations are in use. *Sectional* models (MOSAIC with 4 or 8 bins in WRF-Chem; Gelbard and Seinfeld's multicomponent sections) resolve the distribution on fixed or moving bins and are the most faithful to composition. *Modal* models (MAM3/MAM4 in CESM, GLOMAP-mode in UKCA, CMAQ's three-mode AERO) carry two or three moments of a few lognormal modes; they are cheap and dominate climate models. *Particle-resolved* Monte Carlo (PartMC) tracks individual particles and their mixing state, the reference for testing the others. New particle formation by nucleation is now parameterised from the CERN CLOUD chamber (sulphuric acid with ammonia, amines, ions and highly oxygenated organics) rather than from classical nucleation theory, which errs by orders of magnitude. For the infrastructure, the moment equations of a lognormal mode, coagulation in the free-molecular and continuum regimes, and Köhler activation are general physics (physis), and the atmosphere's specific species and modes are the atmospheric-chemistry home's.

##### Cited Findings

- MOSAIC (Model for Simulating Aerosol Interactions and Chemistry) treats inorganic and organic aerosol thermodynamics, gas–particle mass transfer and sectional size distributions, solved with an adaptive time-stepping scheme for the dynamic partitioning {abs: title; detail mem}. — [Zaveri et al. 2008, J. Geophys. Res. 113:D13204 [V]](https://doi.org/10.1029/2007JD008782).
- The Modal Aerosol Module in the Community Atmosphere Model, in seven- and three-mode versions, as a minimal representation of aerosols for climate models {abs: title} — [Liu et al. 2012, Geosci. Model Dev. 5:709–739 [V]](https://doi.org/10.5194/gmd-5-709-2012); MAM4 adds a primary-carbon mode for the microphysical ageing of fresh carbonaceous aerosol, raising remote column burdens of primary organic matter and black carbon by up to 40 % {abs} — [Liu et al. 2016, Geosci. Model Dev. 9:505–522 [V]](https://doi.org/10.5194/gmd-9-505-2016).
- GLOMAP-mode, a modal two-moment scheme in UKCA {abs: title}. — [Mann et al. 2010, Geosci. Model Dev. 3:519–551 [V]](https://doi.org/10.5194/gmd-3-519-2010). Modal aerosol dynamics: the moment equations of lognormal modes {abs: title}. — [Whitby and McMurry 1997, Aerosol Sci. Technol. 27:673–688 [V]](https://doi.org/10.1080/02786829708965504). CMAQ's aerosol component, three lognormal modes {abs: title}. — [Binkowski and Roselle 2003, J. Geophys. Res. 108:4183 [V]](https://doi.org/10.1029/2001JD001409).
- Sectional multicomponent aerosol dynamics {abs: title}. — [Gelbard and Seinfeld 1980, J. Colloid Interface Sci. 78:485–501 [V]](https://doi.org/10.1016/0021-9797(80)90587-1). Particle-resolved simulation of soot's mixing state (PartMC-MOSAIC) {abs: title}. — [Riemer et al. 2009, J. Geophys. Res. 114:D09202 [V]](https://doi.org/10.1029/2008JD011073).
- Binary H₂SO₄–H₂O nucleation parameterised for tropospheric and stratospheric conditions {abs: title} — [Vehkamäki et al. 2002, J. Geophys. Res. 107:4622 [V]](https://doi.org/10.1029/2002JD002184); neutral and ion-induced sulphuric acid–water nucleation in the kinetic regime {abs: title} — [Määttänen et al. 2018, J. Geophys. Res. 123:1269–1296 [V]](https://doi.org/10.1002/2017JD027429).
- CLOUD showed that ammonia and ions enhance sulphuric acid nucleation but cannot explain boundary-layer rates alone {abs: title; claim mem} — [Kirkby et al. 2011, Nature 476:429–433 [V]](https://doi.org/10.1038/nature10343); a global parameterisation from CLOUD measurements {abs: title} — [Dunne et al. 2016, Science 354:1119–1124 [V]](https://doi.org/10.1126/science.aaf2649); highly oxygenated, extremely low-volatility organics from monoterpene oxidation are a large source of particle growth {abs: title} — [Ehn et al. 2014, Nature 506:476–479 [V]](https://doi.org/10.1038/nature13032); direct observation of nucleation down to ~1.5 nm clusters {abs: title} — [Kulmala et al. 2013, Science 339:943–946 [V]](https://doi.org/10.1126/science.1227385).
- Analytical formulae connect the "real" nucleation rate at the critical cluster size with the "apparent" rate of appearance at a detectable size, through growth and coagulation scavenging, J_d = J_* exp(−η (1/d_* − 1/d_d)) (eq. M) {abs: title}. — [Kerminen and Kulmala 2002, J. Aerosol Sci. 33:609–622 [V]](https://doi.org/10.1016/S0021-8502(01)00194-X).
- Particle dry deposition schemes in models disagree, and a revisited scheme lowers the deposition velocity of accumulation-mode particles, changing aerosol radiative effects {abs: title} — [Emerson et al. 2020, Proc. Natl Acad. Sci. 117:26076–26082 [V]](https://doi.org/10.1073/pnas.2014761117) (see §9).
- PyCHAM couples gas chemistry to sectional microphysics for chamber experiments (GPL-3.0) — §2.

##### Inferences

- **What is general (physis, derived here).** The coagulation kernel (Brownian in the Fuchs interpolation between regimes), condensation with the Fuchs–Sutugin transition correction, the moment equations of lognormal modes (closed for the free-molecular and continuum kernels), sectional discretisations that conserve number and mass (the moving-centre and two-moment schemes), Köhler theory of activation, and settling by Stokes with the Cunningham correction (meteorology's `transport` already has Stokes settling in JavaScript). Exact tests exist: the constant-kernel Smoluchowski equation has a closed-form solution for an exponential initial distribution, and the additive and multiplicative kernels have known solutions. These belong in physis's `continuum` or a new `aerosols` module there, since they name no atmospheric species.
- **What is atmospheric.** The modes and their species (sulphate, nitrate, ammonium, black carbon, organic matter, dust, sea salt), the nucleation parameterisations, the emission size distributions and hygroscopicities (κ-Köhler) belong to the atmospheric-chemistry home.
- **What the city needs.** PM₂.₅ and PM₁₀ mass (regulated), black carbon (a health and climate indicator), and ultrafine particle number near roads (where traffic nucleation and dilution dominate). A two- or three-mode scheme with fixed widths is enough for urban PM₂.₅; ultrafine number in streets needs condensation, coagulation and dilution resolved on the street's time scale, which a sectional box suffices for. Derived here.
- **Order.** (1) Smoluchowski with closed-form tests (physis); (2) lognormal moments and a three-mode box with sulphate–nitrate–ammonium (§8) and primary BC/OM; (3) nucleation from Määttänen and Dunne; (4) particle-resolved Monte Carlo (the infrastructure's Gillespie machinery in physis is the same algorithm in a different state space) as the reference.

##### Gaps

- MOSAIC's and MAM's code licences were not checked; both are distributed inside WRF (public domain) and CESM (whose licence was not read), which suggests open terms but is not a verified statement.
- Nucleation in polluted urban air (high condensation sink, yet frequent events in megacities) is not well explained by CLOUD-derived parameterisations; the roles of amines and of traffic-emitted organics are open {mem}.
- Particle-resolved models are too expensive for three dimensions; the error of modal schemes in mixing state, which determines absorption by black carbon and activation, is known to be large but is case-specific.

#### 8. Secondary Organic Aerosol Is the Least Constrained Part of Particulate Matter, While Inorganic Thermodynamics Is a Solved but Non-Smooth Equilibrium

##### Takeaway

Organic matter is 20–90 % of submicron particle mass, and most of it is secondary: formed from the oxidation of gas-phase precursors into lower-volatility products that partition into particles. Its representation progressed from fixed yields, through Odum's two-product model on Pankow's absorptive partitioning, to the volatility basis set (VBS), which lumps organics into bins of saturation concentration C* (decades from 10⁻² to 10⁶ µg m⁻³) with partitioning fraction ξᵢ = (1 + C*ᵢ/C_OA)⁻¹ and C_OA = Σᵢ Cᵢ ξᵢ, a fixed-point equation, and ages them by stepping bins down under OH. The two-dimensional VBS adds the oxygen-to-carbon ratio. Despite this, global models disagree on organic aerosol by more than an order of magnitude in the vertical, their SOA source spans 13–121 Tg yr⁻¹, and urban SOA was long underestimated by large factors. The inorganic part (sulphate, nitrate, ammonium, sodium, chloride, and the crustal cations) is computed by equilibrium models: ISORROPIA and ISORROPIA II solve the equilibrium by regime by regime analytic and iterative steps, and E-AIM is the reference against which they are checked. Their equilibria change regime at deliquescence and crystallisation, so the map from composition to particle phase is non-smooth, which matters for solvers, adjoints and emulators.

##### Cited Findings

- Absorptive partitioning of organic compounds between gas and particle phases, with partitioning coefficient Kₚ = f_om 760 R T / (MW_om 10⁶ ζ p°_L) (eq. M) {abs: title}. — [Pankow 1994, Atmos. Environ. 28:185–188 [V]](https://doi.org/10.1016/1352-2310(94)90093-0). The two-product model of SOA yields, Y = M₀ Σᵢ αᵢ Kᵢ / (1 + Kᵢ M₀) (eq. M) {abs: title}. — [Odum et al. 1996, Environ. Sci. Technol. 30:2580–2585 [V]](https://doi.org/10.1021/es950943+).
- The volatility basis set couples partitioning, dilution and chemical ageing of semivolatile organics in fixed decadal bins of C* {abs: title}. — [Donahue et al. 2006, Environ. Sci. Technol. 40:2635–2643 [V]](https://doi.org/10.1021/es052297c). Its two-dimensional extension in volatility and O:C, with mixing thermodynamics {abs: title}. — [Donahue et al. 2011, Atmos. Chem. Phys. 11:3303–3318 [V]](https://doi.org/10.5194/acp-11-3303-2011). A "1.5-dimensional" VBS for CAMx and CMAQ {abs: title}. — [Koo et al. 2014, Atmos. Environ. 95:158–164 [V]](https://doi.org/10.1016/j.atmosenv.2014.06.031).
- Primary organic aerosol is semivolatile and evaporates on dilution, then ages photochemically into SOA {abs: title} — [Robinson et al. 2007, Science 315:1259–1262 [V]](https://doi.org/10.1126/science.1133061); the evolution of organic aerosol from aerosol mass spectrometer networks, converging to oxygenated forms {abs: title} — [Jimenez et al. 2009, Science 326:1525–1529 [V]](https://doi.org/10.1126/science.1180353); SOA from anthropogenic pollution in Mexico City formed faster and in larger amounts than models predicted {abs: title} — [Volkamer et al. 2006, Geophys. Res. Lett. 33:L17811 [V]](https://doi.org/10.1029/2006GL026899).
- Reviews of SOA formation, properties and impacts {abs: title} — [Hallquist et al. 2009, Atmos. Chem. Phys. 9:5155–5236 [V]](https://doi.org/10.5194/acp-9-5155-2009); and of its implications for climate forcing {abs: title} — [Shrivastava et al. 2017, Rev. Geophys. 55:509–559 [V]](https://doi.org/10.1002/2016RG000540).
- In AeroCom phase II, 31 global models used 2 to 62 organic aerosol species; diversity increased with SOA complexity, exceeded an order of magnitude in the vertical distribution, and the median global POA source was 56 Tg a⁻¹ (34–144) and SOA 19 Tg a⁻¹ (13–121) {abs}. — [Tsigaridis et al. 2014, Atmos. Chem. Phys. 14:10845–10895 [V]](https://doi.org/10.5194/acp-14-10845-2014).
- Aerosol liquid water and liquid–liquid phase separation change the predicted organic aerosol mass in CMAQ {abs: title}. — [Pye et al. 2017, Atmos. Chem. Phys. 17:343–369 [V]](https://doi.org/10.5194/acp-17-343-2017).
- Volatile chemical products (coatings, inks, adhesives, personal care products) emerged as the largest petrochemical source of urban organic emissions in US cities, with implications for SOA and ozone {abs: title}. — [McDonald et al. 2018, Science 359:760–764 [V]](https://doi.org/10.1126/science.aaq0524).
- ISORROPIA, a thermodynamic equilibrium model for the multiphase multicomponent inorganic aerosol {abs: title} — [Nenes, Pandis and Pilinis 1998, Aquat. Geochem. 4:123–152 [V]](https://doi.org/10.1023/A:1009604003981); ISORROPIA II adds K⁺, Ca²⁺, Mg²⁺ {abs: title} — [Fountoukis and Nenes 2007, Atmos. Chem. Phys. 7:4639–4659 [V]](https://doi.org/10.5194/acp-7-4639-2007). The E-AIM model of the H⁺–NH₄⁺–SO₄²⁻–NO₃⁻–H₂O system, a Pitzer–Simonson–Clegg activity model, serves as the reference {abs: title} — [Clegg, Brimblecombe and Wexler 1998, J. Phys. Chem. A 102:2137–2154 [V]](https://doi.org/10.1021/jp973042r).
- The dissociation constant of solid ammonium nitrate, NH₄NO₃(s) ⇌ NH₃(g) + HNO₃(g), ln Kₚ = 118.87 − 24084/T − 6.025 ln T with Kₚ in ppb² (eq. M) {mem}. — [Mozurkewich 1993, Atmos. Environ. 27A:261–270 [V]](https://doi.org/10.1016/0960-1686(93)90356-4) (the record resolved; the constant's coefficients were not read).

##### Inferences

- **Two exact fixtures (derived here).** (a) The VBS partitioning fixed point C_OA = Σᵢ Cᵢ (1 + C*ᵢ/C_OA)⁻¹ reduces, for C_OA > 0, to Σᵢ Cᵢ/(C_OA + C*ᵢ) = 1, whose left side decreases strictly from Σ Cᵢ/C*ᵢ to 0: a unique positive root exists exactly when Σ Cᵢ/C*ᵢ > 1, and otherwise no absorbing phase forms (with a non-volatile seed of mass C₀ in the absorbing phase, C_OA = C₀ + Σᵢ Cᵢ ξᵢ always has a unique root). It is solvable by Brent's method in calx, and its derivative with respect to each Cᵢ is closed-form by implicit differentiation. (b) Ammonium nitrate formation: solid forms exactly when the product of free NH₃ and HNO₃ mixing ratios exceeds Kₚ(T); with total ammonia and total nitrate fixed this is a quadratic. Both are learning artefacts and tests of any aerosol thermodynamics module; (b) also shows why cold winter mornings in cities have nitrate episodes.
- **Thermodynamics belongs low.** Equilibrium of electrolytes with activity models (Pitzer, Bromley, Kusik–Meissner) is chemical thermodynamics, which physis's `chemistry` lists as planned. A small aerosol thermodynamics (sulphate–nitrate–ammonium–water, deliquescence by a declared relative-humidity table) would be the first instance; ISORROPIA's regime logic is the practical reference, E-AIM's output (it runs online) the check.
- **SOA as a declared choice.** Given the spread among schemes, the infrastructure should not adopt one SOA scheme as truth. A VBS with declared yields, a two-product model and fixed yields as alternatives, with their outputs compared (the infrastructure's habit of keeping rivals and saying what a conclusion turns on), fits the evidence better. Derived here.
- **Volatile chemical products are an urban design issue.** They come from buildings and their uses (coatings, cleaning), which the architecture and urban-science domains hold; an emission model from floor space by use is composable (industrial ecology's material stock of buildings, urban science's floor space by use), and absent from the field's standard inventories until recently. Derived here.

##### Gaps

- ISORROPIA's licence was not verified; it is distributed by its authors' group and embedded in GEOS-Chem (MIT) and CMAQ (MIT) as source, which suggests permissive terms but is not a verified statement for the standalone code.
- Organic aerosol's viscosity (glassy particles that do not equilibrate), multiphase chemistry in cloud and aerosol water (isoprene epoxydiols forming SOA in acidic sulphate), and the SOA yields of VCPs and of intermediate-volatility compounds are open problems {mem}.
- The Mozurkewich constant is recalled and must be checked against the paper or against E-AIM before it becomes a fixture.

#### 9. Deposition Is a Network of Resistances Whose 1980s Parameterisations Still Dominate the Models

##### Takeaway

Gases and particles leave the boundary layer by dry deposition (uptake at surfaces) and wet deposition (scavenging by cloud and rain). Dry deposition is written as a flux F = −v_d C(z_r) at a reference height, with v_d = 1/(R_a + R_b + R_c): an aerodynamic resistance R_a from Monin–Obukhov similarity, a quasi-laminar boundary resistance R_b, and a surface or canopy resistance R_c that combines stomata, mesophyll, cuticles, soil and lower canopy in parallel (eq. M). Wesely's 1989 scheme, with tabulated resistances by land use and season and a species's reactivity and solubility scaling them, is still the scheme of most CTMs; a comparison of 15 global models found ozone deposition fluxes differing by up to a factor of two against measurements. Particle deposition adds gravitational settling and a surface collection efficiency that depends on size (Zhang et al. 2001), and current schemes overestimate accumulation-mode deposition. Wet scavenging is a first-order loss with a scavenging coefficient that depends on precipitation rate and on the species's solubility (Henry's law) and, for particles, on activation and impaction. For a city the dry-deposition network is also the model of what trees and green roofs remove: i-Tree's estimates of pollution removal by urban trees are this resistance scheme applied to leaf area.

##### Cited Findings

- Wesely's parameterisation of surface resistances to gaseous dry deposition for regional-scale models: resistances for leaf stomata, mesophyll, upper canopy, lower canopy and ground, tabulated for 11 land-use types and five seasons, scaled for any gas by its effective Henry's constant and reactivity relative to SO₂ and O₃ {abs: title; detail mem}. — [Wesely 1989, Atmos. Environ. 23:1293–1304 [V]](https://doi.org/10.1016/0004-6981(89)90153-4).
- Ozone dry deposition across 15 TF HTAP models, all using 1980s "resistance in series" schemes: modelled fluxes differ from measurements by up to a factor of two with no clear systematic bias at the sites examined {abs}. — [Hardacre, Wild and Emberson 2015, Atmos. Chem. Phys. 15:6419–6436 [V]](https://doi.org/10.5194/acp-15-6419-2015). A review of processes, measurement and modelling of ozone dry deposition over land, with non-stomatal uptake as the least understood term {abs: title; claim mem}. — [Clifton et al. 2020, Rev. Geophys. 58:e2019RG000670 [V]](https://doi.org/10.1029/2019RG000670).
- A revised gaseous dry deposition scheme for air-quality models, with stomatal and non-stomatal resistances depending on meteorology and leaf area {abs: title} — [Zhang, Brook and Vet 2003, Atmos. Chem. Phys. 3:2067–2082 [V]](https://doi.org/10.5194/acp-3-2067-2003); a size-segregated particle dry deposition scheme {abs: title} — [Zhang et al. 2001, Atmos. Environ. 35:549–560 [V]](https://doi.org/10.1016/S1352-2310(00)00326-5); particle dry deposition revisited, schemes overestimating it for accumulation-mode particles {abs: title; claim mem} — [Emerson et al. 2020, Proc. Natl Acad. Sci. 117:26076–26082 [V]](https://doi.org/10.1073/pnas.2014761117).
- Wet deposition in a global CTM, constrained by the radionuclides ²¹⁰Pb and ⁷Be, with in-cloud and below-cloud scavenging and re-evaporation {abs: title} — [Liu et al. 2001, J. Geophys. Res. 106:12109–12128 [V]](https://doi.org/10.1029/2000JD900839).
- The EMEP MSC-W model's technical description includes its stomatal-flux-based ozone deposition (DO₃SE) and its deposition of nitrogen and sulphur by ecosystem for critical loads {abs: title; detail mem} — [Simpson et al. 2012, Atmos. Chem. Phys. 12:7825–7865 [V]](https://doi.org/10.5194/acp-12-7825-2012); stomatal ozone flux modelled across Europe {abs: title} — [Emberson et al. 2000, Environ. Pollut. 109:403–413 [V]](https://doi.org/10.1016/S0269-7491(00)00043-9).
- Urban trees and shrubs in the US were estimated to remove of order 7 × 10⁵ t of O₃, PM₁₀, NO₂, SO₂ and CO a year, using a resistance model on leaf area with hourly meteorology and concentrations (i-Tree's method) {abs: title; number mem} — [Nowak, Crane and Stevens 2006, Urban For. Urban Green. 4:115–123 [V]](https://doi.org/10.1016/j.ufug.2006.01.007); and the health effects of that removal across the US {abs: title} — [Nowak et al. 2014, Environ. Pollut. 193:119–129 [V]](https://doi.org/10.1016/j.envpol.2014.05.028).
- CMAQ 5.3 offers two bidirectional deposition models, M3Dry and STAGE (Surface Tiled Aerosol and Gaseous Exchange) {abs}. — [Appel et al. 2021, Geosci. Model Dev. 14:2867–2897 [V]](https://doi.org/10.5194/gmd-14-2867-2021).

##### Inferences

- **What exists to compose (derived here).** The ecology domain's `forest` holds individual trees with crowns and the canopy residents live under; the ecology domain's `ecosystems` holds land cover; the urban-science domain's `section` holds street enclosure; meteorology's planned `boundary_layer` would supply u*, the Obukhov length and R_a. A resistance model on leaf area index per tree crown is therefore composable in this infrastructure at the resolution of single trees, which i-Tree does at the resolution of a city's canopy fraction.
- **Where it belongs.** The resistance network and Monin–Obukhov's R_a are general surface-exchange physics (physis's `continuum` or meteorology's `boundary_layer`); the tabulated resistances by land use and species (Wesely's tables, Zhang's) belong to the atmospheric-chemistry home as data with their sources; stomatal conductance belongs with vegetation (ecology, and the plant physiology of Part 1 of this survey), since the same g_s governs transpiration and carbon uptake. That shared stomatal conductance is the key integration point between chemistry and vegetation (ozone damage, §16).
- **Caveat on urban removal estimates.** Deposition removes pollution but trees also reduce ventilation in street canyons (§11, §16) and emit BVOCs; any planning tool must show all three effects, not removal alone. Derived here from the cited findings.

##### Gaps

- Non-stomatal ozone deposition (to wet cuticles, soil, and by reaction with soil NO and BVOCs in the canopy) is poorly constrained and a leading cause of model ozone biases {mem}.
- Deposition to urban surfaces (walls, roofs, roads) has almost no parameterisation in CTMs; urban areas are a single land-use class in Wesely's tables.
- The removal figure for US urban trees is from memory.

#### 10. Chemical Transport Models Share One Operator-Split Architecture, and Differ in Coupling, Scale and Licence

##### Takeaway

A chemical transport model solves, for each species i, ∂cᵢ/∂t = −∇·(u cᵢ) + ∇·(K ∇cᵢ) + Pᵢ(c) − Lᵢ(c) cᵢ + Eᵢ − Dᵢ, splitting the operator into advection (flux-form semi-Lagrangian or piecewise-parabolic), turbulent mixing and convection, chemistry (§§1–3), aerosol microphysics and thermodynamics (§§7–8), and deposition (§9), each advanced in turn. Models differ in whether the meteorology is computed with the chemistry ("online": WRF-Chem, CAM-chem, IFS-COMPO) or read from a meteorological model or reanalysis ("offline": GEOS-Chem from NASA's GEOS, CMAQ from WRF via MCIP, CAMx, CHIMERE, LOTOS-EUROS, EMEP, MOZART-4). They differ in scale: global (GEOS-Chem, MOZART/CAM-chem, TM5, IFS) against regional and urban (CMAQ, CAMx, CHIMERE, LOTOS-EUROS, WRF-Chem at 1–25 km). Their licences matter for borrowing: GEOS-Chem and CMAQ are MIT, WRF and WRF-Chem are public domain, CHIMERE is GPL and requires registration, CAABA/MECCA is GPL, LOTOS-EUROS has an open-source release whose licence was not confirmed, and CAMx is distributed by its developer (Ramboll) free of charge under its own terms. Evaluations against the same observations show the models agree on seasonal ozone better than on PM, NO₂ in cities or its diurnal cycle, and that a multi-model ensemble median usually beats every member.

##### Cited Findings

- GEOS-Chem: global tropospheric chemistry driven by assimilated meteorology {abs: title} — [Bey et al. 2001, J. Geophys. Res. 106:23073–23095 [V]](https://doi.org/10.1029/2001JD000807); its high-performance distributed version GCHP on a cubed sphere {abs: title} — [Eastham et al. 2018, Geosci. Model Dev. 11:2941–2953 [V]](https://doi.org/10.5194/gmd-11-2941-2018); licence "The MIT License" in its LICENSE.txt {txt} — [github.com/geoschem/geos-chem [V]](https://github.com/geoschem/geos-chem). Transport by the flux-form semi-Lagrangian scheme {abs: title} — [Lin and Rood 1996, Mon. Weather Rev. 124:2046–2070 [V]](https://doi.org/10.1175/1520-0493(1996)124<2046:MFFSLT>2.0.CO;2).
- CMAQ: governing equations, algorithms and components of the Models-3 system {abs: title} — [Byun and Schere 2006, Appl. Mech. Rev. 59:51–77 [V]](https://doi.org/10.1115/1.2128636); versions 5.3 and 5.3.1 with the AERO7 aerosol module, updated SOA, chlorine, bromine and iodine chemistry, DMS chemistry in CB6r3, M3Dry and STAGE deposition, and the DESID emission-scaling system {abs} — [Appel et al. 2021, Geosci. Model Dev. 14:2867–2897 [V]](https://doi.org/10.5194/gmd-14-2867-2021); licence MIT {txt: GitHub API} — [github.com/USEPA/CMAQ, MIT [V]](https://github.com/USEPA/CMAQ). CB05's implementation in CMAQ {abs: title} — [Sarwar et al. 2008, J. Appl. Meteorol. Climatol. 47:3–14 [V]](https://doi.org/10.1175/2007JAMC1393.1).
- WRF-Chem: chemistry fully coupled "online" within WRF {abs: title} — [Grell et al. 2005, Atmos. Environ. 39:6957–6975 [V]](https://doi.org/10.1016/j.atmosenv.2005.04.027); WRF's licence text: NCAR and UCAR "consider WRF to be in the public domain for use by any person or entity for any purpose" {txt} — [github.com/wrf-model/WRF, LICENSE.txt [V]](https://github.com/wrf-model/WRF).
- CHIMERE 2013 as a reference description of a regional chemistry-transport model {abs} — [Menut et al. 2013, Geosci. Model Dev. 6:981–1028 [V]](https://doi.org/10.5194/gmd-6-981-2013); distributed free under the GNU GPL after registration, current release v2023r1 archived on Zenodo {abs: search summary of the developer's page} — [LMD, CHIMERE download page [S]](https://www.lmd.polytechnique.fr/chimere/2023_getcode.php).
- LOTOS-EUROS v2.0 released as an open-source version; developed by a Dutch consortium since 2005, used for operational smog forecasts, emission scenarios and source apportionment {abs} — [Manders et al. 2017, Geosci. Model Dev. 10:4145–4173 [V]](https://doi.org/10.5194/gmd-10-4145-2017).
- MOZART-4, a global CTM for ozone and related tracers {abs: title} — [Emmons et al. 2010, Geosci. Model Dev. 3:43–67 [V]](https://doi.org/10.5194/gmd-3-43-2010); its successor chemistry in CESM2 (MOZART-TS1 and TS2 in CAM-chem and WACCM) {abs: title} — [Emmons et al. 2020, J. Adv. Model. Earth Syst. 12:e2019MS001882 [V]](https://doi.org/10.1029/2019MS001882).
- The EMEP MSC-W model, used for the Convention on Long-Range Transboundary Air Pollution {abs: title} — [Simpson et al. 2012, Atmos. Chem. Phys. 12:7825–7865 [V]](https://doi.org/10.5194/acp-12-7825-2012).
- ECMWF's IFS with CB05-based tropospheric chemistry, the basis of CAMS's global forecasts {abs: title} — [Flemming et al. 2015, Geosci. Model Dev. 8:975–1003 [V]](https://doi.org/10.5194/gmd-8-975-2015).
- The European regional ensemble of seven models (CHIMERE, EMEP, EURAD-IM, LOTOS-EUROS, MATCH, MOCAGE, SILAM) gave daily 96-h forecasts of ten species at eight levels to 5 km, with an a-posteriori surface analysis from monitoring stations; the ensemble's performance is assessed by statistical indicators {abs}. — [Marécal et al. 2015, Geosci. Model Dev. 8:2777–2813 [V]](https://doi.org/10.5194/gmd-8-2777-2015).
- AQMEII's evaluation and ensemble of surface ozone in Europe and North America {abs: title} — [Solazzo et al. 2012, Atmos. Environ. 53:60–74 [V]](https://doi.org/10.1016/j.atmosenv.2012.01.003); TOAR's assessment of global models' ozone performance {abs: title} — [Young et al. 2018, Elementa 6:10 [V]](https://doi.org/10.1525/elementa.265).
- Recommended statistics and benchmarks for photochemical model performance (normalised mean bias and error, correlation, with "goal" and "criteria" values for ozone and PM) {abs: title; detail mem} — [Emery et al. 2017, J. Air Waste Manag. Assoc. 67:582–598 [V]](https://doi.org/10.1080/10962247.2016.1265027); performance criteria from measurement uncertainty, the basis of the EU's FAIRMODE modelling quality objective {abs: title; detail mem} — [Thunis, Pederzoli and Pernigotti 2012, Atmos. Environ. 59:476–482 [V]](https://doi.org/10.1016/j.atmosenv.2012.05.043); general air-quality model evaluation (FAC2, fractional bias, NMSE) {abs: title} — [Chang and Hanna 2004, Meteorol. Atmos. Phys. 87:167–196 [V]](https://doi.org/10.1007/s00703-003-0070-7).
- CAMx is maintained by Ramboll and distributed without fee; its user's guide documents CB6 and SAPRC mechanisms, PM chemistry and source-apportionment tools (OSAT, PSAT) {mem}. — [Ramboll, CAMx user's guide [M]](https://www.camx.com).

##### Inferences

- **The infrastructure should not write a CTM first (derived here).** Its domains are local: a city, a district, a street. What it needs from regional chemistry is boundary conditions (background ozone, PM, NO₂), which the CAMS reanalysis and forecasts provide as data (CC BY 4.0, §14). What it needs locally is street-scale dispersion with fast chemistry (§11) and a box model to reason with (§§1–3). A three-dimensional CTM would duplicate GEOS-Chem and CMAQ, both MIT and borrowable behind an interface if ever needed.
- **What the infrastructure has for the transport operator.** physis's `continuum` holds kinematic waves and transport on graphs; `discretisation` holds cochains, the Hodge decomposition and flows; climate's `geochem_sphere` has a conservative spherical Laplacian and Thomas solver. A conservative finite-volume advection with a monotone limiter (the piecewise-parabolic method or Lin–Rood) is missing and would be general (physis's `continuum`), needed for any tracer in any fluid, including the ocean of Part 6 if that is where this survey's ocean part places it.
- **Evaluation statistics are general.** The FAIRMODE modelling quality indicator, normalised mean bias and error, fractional bias, FAC2, Taylor diagrams: these are tyche-level statistics with declared thresholds, the kind of declared scheme the infrastructure already uses for scorecards (kybernesis's `scorecards`). An air-quality model's evaluation against EEA stations under FAIRMODE's criteria is a natural first use. Derived here.
- **Operator splitting is a composition.** The splitting of advection, diffusion and chemistry (Strang, as physis's `field_kinetics` already does for diffusion and kinetics) is the pattern; its error is known to second order. A general "split stepper" over physis's operators is a small generalisation of what exists.

##### Gaps

- LOTOS-EUROS's and CAMx's licences were not confirmed; CHIMERE's from a search summary of its page, not the page.
- Urban NO₂ is systematically underestimated by regional models at 5–25 km because roads are sub-grid; PM₂.₅'s organic and nitrate components carry the largest biases; models disagree on the vertical mixing of the nocturnal boundary layer, which controls morning NO₂ and ozone titration {mem}.

#### 11. Urban Dispersion Runs From Closed-Form Plumes Through Street-Canyon Boxes to Large-Eddy Simulation, and Fast Chemistry Cannot Be Ignored in a Street

##### Takeaway

At the scale of a street the regional grid is useless (a 5 km cell holds hundreds of streets), and concentrations are set by emission, dilution and the building geometry. The models form a ladder. The Gaussian plume, C(x, y, z) = Q/(2π u σ_y σ_z) exp(−y²/2σ_y²)[exp(−(z − H)²/2σ_z²) + exp(−(z + H)²/2σ_z²)], with dispersion parameters σ_y(x), σ_z(x) from stability classes (Pasquill–Gifford) or from boundary-layer similarity (AERMOD, ADMS), is closed-form (eq. M). Line sources (CALINE4, RLINE) integrate it along roads. Street canyons need their own models because the flow between buildings recirculates: OSPM combines a direct plume from the traffic with a recirculation box ventilated at roof level, and adds the NO–NO₂–O₃ photostationary chemistry; SIRANE and MUNICH treat a city's streets as a network of boxes exchanging along streets and across intersections, coupled to a regional CTM above. CFD with Reynolds-averaged equations and LES (PALM-4U with KPP-generated chemistry) resolve buildings and trees explicitly, at costs of hours to days per scenario. The decisive physical fact is that a street ventilates in about one to two minutes, while NO + O₃ → NO₂ proceeds with a time scale of about one minute at background ozone: the Damköhler number is of order one, so neither "frozen" nor "equilibrium" chemistry is right, and NO₂ in a street depends on both. This is the scale at which the infrastructure's urban-science and architecture domains already compute geometry (street width, enclosure, sky view), so it is the scale where the infrastructure can add the most.

##### Cited Findings

- AERMOD's formulation: a steady-state plume model with boundary-layer scaling for σ_y and σ_z in convective and stable layers, plume rise, building downwash and terrain {abs: title} — [Cimorelli et al. 2005, J. Appl. Meteorol. 44:682–693 [V]](https://doi.org/10.1175/JAM2227.1); its performance against 17 field studies {abs: title} — [Perry et al. 2005, J. Appl. Meteorol. 44:694–708 [V]](https://doi.org/10.1175/JAM2228.1). AERMOD is the US EPA's preferred regulatory model and is distributed as Fortran source from EPA's SCRAM site as a US government work {mem}.
- UK-ADMS, a Gaussian-type model with boundary-layer similarity in place of stability classes {abs: title} — [Carruthers et al. 1994, J. Wind Eng. Ind. Aerodyn. 52:139–153 [V]](https://doi.org/10.1016/0167-6105(94)90044-2); ADMS-Urban's developments from city to local scale {abs: title} — [Stocker et al. 2012, Int. J. Environ. Pollut. 50:308 [V]](https://doi.org/10.1504/IJEP.2012.051202); a coupled regional-to-local system for London (EMEP4UK with ADMS-Urban) {abs: title} — [Hood et al. 2018, Atmos. Chem. Phys. 18:11221–11245 [V]](https://doi.org/10.5194/acp-18-11221-2018). ADMS-Urban is a commercial product of CERC {mem}.
- CALINE3 and CALINE4 line-source models for roads, reviewed {abs: title} — [Benson 1992, Atmos. Environ. 26B:379–390 [V]](https://doi.org/10.1016/0957-1272(92)90013-I); RLINE, a line-source model for near-surface releases with numerical integration of a point-source kernel along the road {abs: title} — [Snyder et al. 2013, Atmos. Environ. 77:748–756 [V]](https://doi.org/10.1016/j.atmosenv.2013.05.074).
- OSPM, the Operational Street Pollution Model: direct plume plus recirculation zone, with traffic-produced turbulence and NO₂ by the photostationary chemistry {abs: title; detail mem} — [Berkowicz 2000, Environ. Monit. Assess. 65:323–331 [V]](https://doi.org/10.1023/A:1006448321977); its applications and validations reviewed {abs: title} — [Kakosimos et al. 2010, Environ. Chem. 7:485–503 [V]](https://doi.org/10.1071/EN10070); a simple model for urban background pollution used with it {abs: title} — [Berkowicz 2000, Environ. Monit. Assess. 65:259–267 [V]](https://doi.org/10.1023/A:1006466025186). OSPM is licensed by Aarhus University and not open-source {mem}.
- SIRANE, a street-network box model of urban dispersion {abs: title} — [Soulhac et al. 2011, Atmos. Environ. 45:7379–7395 [V]](https://doi.org/10.1016/j.atmosenv.2011.07.008); MUNICH, a street-in-grid model coupling street boxes to a regional CTM {abs: title} — [Kim et al. 2018, Geosci. Model Dev. 11:611–629 [V]](https://doi.org/10.5194/gmd-11-611-2018).
- Street-canyon modelling reviewed: box, Gaussian, semi-empirical and CFD approaches and their validation {abs: title} — [Vardoulakis et al. 2003, Atmos. Environ. 37:155–182 [V]](https://doi.org/10.1016/S1352-2310(02)00857-9); flow and dispersion in urban areas {abs: title} — [Britter and Hanna 2003, Annu. Rev. Fluid Mech. 35:469–496 [V]](https://doi.org/10.1146/annurev.fluid.35.101101.161147). Flow regimes by aspect ratio H/W: isolated roughness, wake interference and skimming flow, with thresholds near 0.3 and 0.7 for long canyons (numbers mem) {abs: title} — [Oke 1988, Energy Build. 11:103–113 [V]](https://doi.org/10.1016/0378-7788(88)90026-6).
- CFD for urban physics: importance, scales, limitations, and ten tips and tricks for best practice {abs: title} — [Blocken 2015, Build. Environ. 91:219–245 [V]](https://doi.org/10.1016/j.buildenv.2015.02.015).
- PALM 6.0 with urban components (land surface, radiation, chemistry, indoor) {abs} — [Maronga et al. 2020, Geosci. Model Dev. 13:1335–1372 [V]](https://doi.org/10.5194/gmd-13-1335-2020); its online gas-phase chemistry uses KPP 2.2.3 with mechanisms from the photostationary state (PHSTAT) through KPP's SMOG mechanism to CBM4, user mechanisms addable {abs} — [Khan et al. 2021, Geosci. Model Dev. 14:1171–1193 [V]](https://doi.org/10.5194/gmd-14-1171-2021). PALM is GPL-3.0 {abs: search summary} — [DKRZ nat-ESM, PALM entry [S]](https://nat-esm-system.dkrz.de/Optional%20Components/PALM.html).
- LES of reactive pollutants in a deep street canyon, and a coupled two-box model with detailed chemistry, show that the canyon's vertical structure and chemistry interact {abs: title} — [Zhong, Cai and Bloss 2015, Environ. Pollut. 200:42–52 [V]](https://doi.org/10.1016/j.envpol.2015.02.009); [Zhong, Cai and Bloss 2016, Atmos. Environ. 143:86–107 [V]](https://doi.org/10.1016/j.atmosenv.2016.08.027); [Zhong, Cai and Bloss 2017, Environ. Pollut. 224:171–184 [V]](https://doi.org/10.1016/j.envpol.2017.01.076).
- Trees in a street canyon reduce the exchange with the air above and raise concentrations at the leeward wall in wind-tunnel experiments {abs: title; claim mem} — [Gromke and Ruck 2007, Atmos. Environ. 41:3287–3302 [V]](https://doi.org/10.1016/j.atmosenv.2006.12.043); in a modelling study of Antwerp, urban vegetation's aerodynamic effect on concentrations outweighed its deposition, worsening street-level air in canyons ("to tree or not to tree?") {abs: title; claim mem} — [Vos et al. 2013, Environ. Pollut. 183:113–122 [V]](https://doi.org/10.1016/j.envpol.2012.10.021); urban vegetation and particles, deposition against dispersion, reviewed {abs: title} — [Janhäll 2015, Atmos. Environ. 105:130–137 [V]](https://doi.org/10.1016/j.atmosenv.2015.01.052).

##### Inferences

- **Derived here: the street's Damköhler number.** At 40 ppb of background ozone (9.8 × 10¹¹ molecule cm⁻³ at 298 K) and k₃ = 1.9 × 10⁻¹⁴ cm³ s⁻¹, NO's lifetime against titration is 1/(k₃[O₃]) ≈ 53 s. A canyon of height H = 20 m ventilated at an exchange velocity u_e ≈ 0.1–0.2 m s⁻¹ (a tenth of a few m s⁻¹ roof-level wind) has a residence time H/u_e ≈ 100–200 s. Da = τ_vent/τ_chem ≈ 2–4: chemistry and ventilation compete. The steady box with chemistry, (C − C_b) u_e/H = q/(W H) + chemistry, is a two-species algebraic system (NO and O₃, with NO₂ by conservation) whose solution is a cubic in general and a quadratic when the photolysis term is held fixed: an exact fixture of a canyon box with chemistry.
- **Derived here: the box model's dependence on geometry.** In the simplest box, C − C_b = Q_L/(W u_e) with Q_L the emission per unit length of road; u_e falls as H/W rises into skimming flow, so the urban-science domain's measured enclosure along a street maps directly into concentration once u_e(H/W, wind direction) is declared. OSPM's parameterisation of u_e and of traffic-produced turbulence is the practical reference; the infrastructure would declare its own form with its source.
- **What the infrastructure already holds for this scale.** Urban science's `section` (width, enclosure, sky of a section along a street), `movement` (walkers on the walkway, for exposure along routes), `access` (catchments), `events` (the city's record of buildings changing); architecture's `form`, `rules`, `frontage` and the generative design loop with NSGA-III over six measures (ADR 0089); the GIS of cities in three dimensions; meteorology's standard atmosphere. Missing: traffic emissions per road (an emission factor model such as COPERT or HBEFA, both licensed, or a declared factor table), roof-level wind and stability (a reanalysis or a forecast read by the data library; Open-Meteo is already registered), the box or OSPM-like model itself, and observations to hold it to (§14).
- **Air quality as a design objective (derived here).** The design loop could take a street's ventilation (u_e from H/W and orientation against the wind rose) and the resulting NO₂ or PM₂.₅ increment at the footpath as further objectives beside sun, floor and heat. A box model is fast enough to evaluate inside NSGA-III; LES is not, and would serve, as in the field, to validate a few designs.
- **Where it belongs.** A street-canyon model names streets and buildings, which suggests urban science, beside `section`. But urban science stands at height 1 and meteorology at height 2, so urban science cannot import the atmosphere's species and rate constants. Either the canyon module takes its rate constants as declared inputs (the three reactions of the photostationary state are few enough), or it belongs to a bridge standing on both. The closing section recommends the bridge. The Gaussian plume and line-source kernels name no object and belong in physis's `continuum` (as solutions of the advection–diffusion equation) or meteorology's planned `boundary_layer` (where σ's depend on stability).

##### Gaps

- OSPM's, ADMS-Urban's and AERMOD's terms of use were not verified this session; OSPM and ADMS-Urban are understood to be licensed products, AERMOD a public US government code.
- Street-canyon models are validated mostly at kerbside monitors in European canyons of moderate aspect ratio; their skill in deep Asian canyons, in streets with trees, and for ultrafine particles is weaker and less tested {mem}.
- Non-exhaust particle emissions (brake, tyre and road wear, resuspension) now rival exhaust in PM₁₀ from traffic and are poorly parameterised {mem}.
- No open, maintained street-network model with chemistry was found with a permissive licence: SIRANE and MUNICH are research codes whose terms were not checked.


#### 12. Source Apportionment Is Either a Weighted Non-Negative Factorisation of Receptor Data or a Tagging of Model Species, and the Two Answer Different Questions

##### Takeaway

Two families attribute pollution to sources:

- **Receptor models** factor a matrix of measured composition. Positive matrix factorisation (PMF) is a non-negative factorisation weighted by each measurement's uncertainty, and it is the standard tool.
- **Source-oriented methods** work inside a chemical transport model. They either tag the species by origin or perturb emissions (brute force, or the decoupled direct method).

Under linear chemistry the two coincide. Under non-linear chemistry, sensitivities do not give contributions and contributions do not give the effect of an abatement. Ozone, nitrate and secondary organic aerosol are the cases that matter.

##### Cited Findings

- PMF minimises Q = Σᵢⱼ (eᵢⱼ/σᵢⱼ)² for X = GF + E, subject to G ≥ 0 and F ≥ 0, with σᵢⱼ the uncertainty of each datum {abs: title; equation from mem, eq. M}. [Paatero and Tapper 1994, Environmetrics 5:111–126 [V]](https://doi.org/10.1002/env.3170050203). The multilinear engine that generalises it to arbitrary models: [Paatero 1997, Chemom. Intell. Lab. Syst. 37:23–35 [V]](https://doi.org/10.1016/S0169-7439(96)00044-5).
- EPA PMF 5.0 and the multilinear engine ME-2 estimate the uncertainty of a solution in three ways: classical bootstrap, displacement of factor elements, and the two combined. The methods are meant to capture both random error and rotational ambiguity, and none dominates on every data set {abs}. [Paatero et al. 2014, Atmos. Meas. Tech. 7:781–797 [V]](https://doi.org/10.5194/amt-7-781-2014). EPA PMF is distributed by the US EPA as free, closed-source software {mem}.
- PMF on aerosol mass spectra separates hydrocarbon-like from oxygenated organic aerosol; the factors are interpreted by their spectra and by correlation with tracers {abs: title}. [Ulbrich et al. 2009, Atmos. Chem. Phys. 9:2891–2918 [V]](https://doi.org/10.5194/acp-9-2891-2009).
- A review and meta-analysis of European receptor-model studies of particulate matter compared factor profiles and contributions across studies {abs: title}. [Belis et al. 2013, Atmos. Environ. 69:94–108 [V]](https://doi.org/10.1016/j.atmosenv.2012.11.009).
- Four source-oriented methods were compared: brute force top-down, brute force bottom-up, tagged species and the decoupled direct method. Where concentration is linear in emissions, impacts (sensitivity) and contributions (apportionment) are equivalent. Where it is non-linear, sensitivity approaches cannot recover contributions, and apportionment cannot evaluate abatement; the non-linearity should be quantified first {abs}. [Clappier et al. 2017, Geosci. Model Dev. 10:4245–4256 [V]](https://doi.org/10.5194/gmd-10-4245-2017). The same group's assessment of the approaches for air-quality planning: [Thunis et al. 2019, Environ. Int. 130:104825 [V]](https://doi.org/10.1016/j.envint.2019.05.019).
- Ozone is tagged by its NOx and VOC precursors' origins in a global model {abs: title}. [Butler et al. 2018, Geosci. Model Dev. 11:2825–2840 [V]](https://doi.org/10.5194/gmd-11-2825-2018). Intercontinental source–receptor relationships for ozone come from multi-model emission perturbations of 20 % {abs: title; 20 % from mem}. [Fiore et al. 2009, J. Geophys. Res. 114:D04301 [V]](https://doi.org/10.1029/2008JD010816).

##### Inferences

- **PMF is a weighted NMF** (derived here). With weights Wᵢⱼ = σᵢⱼ⁻², Q is the weighted Frobenius objective ‖W^{1/2} ∘ (X − GF)‖². The multiplicative updates of Lee and Seung generalise to it (eq. M). tyche's NMF and NNLS (its decision 0006) are therefore the core of PMF. What PMF adds:
  - elementwise weights;
  - a robust mode that downweights residuals beyond a multiple of σ, a Huber loss (eq. M);
  - the rotational tools that move along GF = (GT)(T⁻¹F) while keeping non-negativity;
  - bootstrap and displacement estimates of uncertainty.
- **Expected Q** (eq. M). With n × m data and p factors, Q_expected ≈ nm − p(n + m). Its ratio to Q is the standard check of the uncertainties. A small Q against this figure means the σ were overstated.
- **Sensitivities do not add up to the total** (derived here). Take c = k e₁ e₂, two sources forming a secondary species together. Zeroing either source removes all of c, so the brute-force "impacts" sum to 2c. The 5 %-perturbation sensitivities, scaled to 100 %, are ∂ln c/∂ln eᵢ · c = c each, and also sum to 2c. Tagging divides c by a rule, for example in proportion to the limiting reactant. This is Clappier's point in its smallest form, and a test case.

##### Gaps

- EPA PMF is closed-source and runs on Windows only {mem}. Open implementations exist (for example the R and Python ports of PMF and ESAT {mem}), but their licences were not verified this session. A weighted, robust NMF with bootstrap and displacement in tyche would be an open, reproducible PMF.
- Rotational ambiguity is reported far less often than it should be, and factor naming is subjective. The meta-analysis shows wide spread in "traffic" and "biomass burning" contributions across studies for this reason {mem}.
- Receptor models assume that source profiles stay constant between source and receptor. Secondary and ageing aerosol breaks this; the resulting factors are "oxygenated" or "secondary" rather than sources.

#### 13. Emissions Are Inventories Built From Activities and Factors, Mosaicked Across Scales, While Biogenic Emissions Are a Model of Light and Temperature

##### Takeaway

**What the inventories are.** Anthropogenic emissions are E = Σ A·EF·(1 − abatement): activity data times an emission factor, summed over sectors, fuels and technologies. They are then distributed in space by proxies and in time by profiles.

- The main open products are EDGAR, CEDS, CAMS-GLOB-ANT, CAMS-REG and the HTAP mosaic. Each makes different choices of activity data, emission factors and proxies. Their disagreement for a species and region is commonly a factor of 1.5–2 for NMVOC, NH₃ and carbonaceous aerosol {mem}.
- Fires come from burned area (GFED) or fire radiative power (GFAS).
- Biogenic VOC come from MEGAN, an empirical model of light, temperature, leaf area and leaf age.
- In cities, volatile chemical products (paints, cleaning agents, personal care products) now rival traffic as a source of VOC.

##### Cited Findings

- **EDGAR v4.3.2.** Gridded air pollutants for 1970–2012 {abs: title}. [Crippa et al. 2018, Earth Syst. Sci. Data 10:1987–2013 [V]](https://doi.org/10.5194/essd-10-1987-2018). EDGAR v8.1 extends this to 1970–2022 at 0.1° {txt: dataset page}. Its terms require attribution. The IEA energy statistics inside it are "all rights reserved", which may restrict redistribution of derived products {txt}.
- **CEDS.** Historical emissions of reactive gases and aerosols for 1750–2014, from the open-source Community Emissions Data System {abs: title}. [Hoesly et al. 2018, Geosci. Model Dev. 11:369–408 [V]](https://doi.org/10.5194/gmd-11-369-2018). CEDS GBD-MAPS covers seven pollutants for 1970–2017 by 11 sectors and four fuel categories, gridded monthly at 0.5° {abs}. [McDuffie et al. 2020, Earth Syst. Sci. Data 12:3413–3442 [V]](https://doi.org/10.5194/essd-12-3413-2020).
- **CAMS-GLOB-ANT.** Monthly global emissions of 36 compounds at 0.1° for 17 sectors, 2000–2023. Agreement with other inventories is good for some species and regions and poor for others, the differences traced sector by sector {abs}. [Soulie et al. 2024, Earth Syst. Sci. Data 16:2261–2279 [V]](https://doi.org/10.5194/essd-16-2261-2024).
- **CAMS-REG-v4.** Europe at 0.05° × 0.1° for 2000–2017, about 250 sector–fuel combinations. It is built on officially reported emissions, replaced by GAINS estimates where those are erroneous, incomplete or inconsistent, with point sources from facility reports {abs}. [Kuenen et al. 2022, Earth Syst. Sci. Data 14:491–515 [V]](https://doi.org/10.5194/essd-14-491-2022).
- **HTAP_v2.2.** A mosaic of the EPA's, Canada's, EMEP/TNO's and MICS-Asia's regional grids for 2008 and 2010, gap-filled with EDGAR {abs}. [Janssens-Maenhout et al. 2015, Atmos. Chem. Phys. 15:11411–11432 [V]](https://doi.org/10.5194/acp-15-11411-2015).
- **Fires.** GFED4 covers 1997–2016 {abs: title}. [van der Werf et al. 2017, Earth Syst. Sci. Data 9:697–720 [V]](https://doi.org/10.5194/essd-9-697-2017). GFAS assimilates observed fire radiative power {abs: title}. [Kaiser et al. 2012, Biogeosciences 9:527–554 [V]](https://doi.org/10.5194/bg-9-527-2012).
- **MEGAN.**
  - The light and temperature dependence of isoprene emission (eq. M): E = E_s · C_L · C_T, with
    - C_L = αc_{L1}Q/√(1 + α²Q²), where α = 0.0027 and c_{L1} = 1.066 for PAR flux Q in μmol m⁻² s⁻¹;
    - C_T = exp[C_{T1}(T − T_s)/(RT_sT)] / (1 + exp[C_{T2}(T − T_M)/(RT_sT)]), where C_{T1} = 95 000 J mol⁻¹, C_{T2} = 230 000 J mol⁻¹, T_s = 303 K and T_M = 314 K.

    [Guenther et al. 1993, J. Geophys. Res. 98:12609–12617 [V]](https://doi.org/10.1029/93JD00527).
  - Global isoprene by MEGAN {abs: title}: [Guenther et al. 2006, Atmos. Chem. Phys. 6:3181–3210 [V]](https://doi.org/10.5194/acp-6-3181-2006).
  - MEGAN2.1 estimates total BVOC at about 1 Pg yr⁻¹. Isoprene is about half of it, and ten further compounds (methanol, acetone, α- and β-pinene among them) another 30 %. It runs offline and is coupled into land-surface and chemistry models {abs}. [Guenther et al. 2012, Geosci. Model Dev. 5:1471–1492 [V]](https://doi.org/10.5194/gmd-5-1471-2012).
  - A 30-year MEGAN data set (MEGAN-MACC) {abs: title}: [Sindelarova et al. 2014, Atmos. Chem. Phys. 14:9317–9341 [V]](https://doi.org/10.5194/acp-14-9317-2014).
- **Volatile chemical products** (pesticides, coatings, inks, adhesives, cleaning agents, personal care products) contribute half of emitted VOC in 33 industrialised cities, as traffic emissions have fallen {abs}. [McDonald et al. 2018, Science 359:760–764 [V]](https://doi.org/10.1126/science.aaq0524).
- **Emissions from space.**
  - NOx emissions were constrained from GOME's NO₂ columns {abs: title}. [Martin et al. 2003, J. Geophys. Res. 108:4537 [V]](https://doi.org/10.1029/2003JD003453).
  - Megacities' NOx emissions and lifetimes were estimated from the downwind evolution of their plumes {abs}. [Beirle et al. 2011, Science 333:1737–1739 [V]](https://doi.org/10.1126/science.1207824).

##### Inferences

- **An inventory is a tensor contraction** (derived here). E[species, cell, hour] = Σ_{sector, fuel} A[sector, fuel, region] · EF[species, sector, fuel, technology mix] · proxy[sector, cell | region] · profile[sector, hour] · split[species | sector]. The last factor is the speciation of NMVOC into a mechanism's lumped species (§2), which differs for each mechanism. An inventory processor (SMOKE in the US, HERMES or the CAMS temporal profiles in Europe {mem}) is this contraction. It needs:
  - typed axes with units;
  - conservation checks: the proxy sums to one over a region's cells, and the profile to one over the period;
  - provenance.
- **The infrastructure's industrial ecology `emissions`** already keeps a community's greenhouse-gas inventory by GPC sector and scope, with notation keys and uncertainty by the IPCC's Approach 1. Extending it to the air pollutants (NOx, SO₂, NMVOC, NH₃, CO, PM₂.₅, PM₁₀, BC and OC, the EMEP/EEA Guidebook's tier-1 factors {mem}) is the shortest path to urban emissions for a box or canyon model. The Eurostat registry entry already holds national PM₂.₅ and acidifying gases.
- **MEGAN as a field model** (derived here). MEGAN's emission is a field over a vegetation base: E(x,t) = ε(x) · LAI(x,t) · γ(PAR, T, age, soil moisture). It belongs with the ecology domain's `forest` (crowns, leaf area, species, from which emission factors by species follow) as a module producing a flux that the chemistry consumes. A city's trees, with their species, then give their own isoprene and monoterpene fluxes. §16 shows why that matters for ozone.

##### Gaps

- EDGAR's and CAMS's terms were read from their pages {txt}, CEDS's code licence from memory (it is understood to be BSD-3-Clause {mem}). The IEA rights flag on EDGAR needs checking before derived grids are redistributed.
- Bottom-up inventories lag by two to four years. Top-down constraints from TROPOMI fill the gap for NOx, SO₂ and CH₄, but carry the retrieval's and the model's errors (§14).
- City-scale inventories are rarely open. Traffic emissions at street level need fleet composition, speeds and emission factors (COPERT, HBEFA, MOVES {mem}), whose licences vary; COPERT and HBEFA are proprietary {mem}.

#### 14. Observations Are Sparse at the Surface and Indirect From Space, and Chemical Data Assimilation Corrects States and Emissions Together

##### Takeaway

**Sources of observation.**

- **Surface networks** measure regulated pollutants hourly at points. They are dense in Europe, North America and China and sparse elsewhere.
- **Satellites** measure columns (NO₂, O₃, CO, SO₂, HCHO, CH₄ and aerosol optical depth). A column becomes a concentration only through a retrieval, whose air-mass factor depends on a model's profile, and through an averaging kernel.
- **Reanalyses** combine the two with a model.
  - CAMS uses 4D-Var in ECMWF's IFS.
  - TCR-2 uses an ensemble Kalman filter in MIROC-CHASER.
  - Their analyses become the boundary conditions and the reference fields of regional and urban work.

The state of the art optimises emissions jointly with concentrations, which needs adjoints or ensembles of the chemistry.

##### Cited Findings

- **CAMS reanalysis.** It assimilates total-column CO, tropospheric NO₂, aerosol optical depth and ozone columns and profiles in the IFS, at about 80 km with 3-hourly fields. Its biases against independent observations are smaller than those of the MACC reanalysis and the CAMS interim reanalysis {abs}. [Inness et al. 2019, Atmos. Chem. Phys. 19:3515–3556 [V]](https://doi.org/10.5194/acp-19-3515-2019).
  - The data set page lists EAC4 as 2003–2025, 0.75°, 60 model levels, 3-hourly, under a CC-BY licence through the Atmosphere Data Store {txt}.
  - The assimilation of satellite ozone, CO and NO₂ in the composition-IFS {abs: title}: [Inness et al. 2015, Atmos. Chem. Phys. 15:5275–5303 [V]](https://doi.org/10.5194/acp-15-5275-2015).
- **TCR-2.** It assimilates ozone, CO, NO₂, HNO₃ and SO₂ from OMI, SCIAMACHY, GOME-2, TES, MLS and MOPITT for 2005–2018 at 1.1°. Its ensemble Kalman filter optimises both concentrations and several precursors' emissions. Multi-constituent assimilation brought the OH profile and interhemispheric gradient closer to observational estimates {abs}. [Miyazaki et al. 2020, Earth Syst. Sci. Data 12:2223–2259 [V]](https://doi.org/10.5194/essd-12-2223-2020).
- **Methods.** A review of chemical data assimilation and of its future in coupled chemistry–meteorology models {abs: title}: [Bocquet et al. 2015, Atmos. Chem. Phys. 15:5325–5358 [V]](https://doi.org/10.5194/acp-15-5325-2015). Emission rates and chemical state estimated together by 4D-Var {abs: title}: [Elbern et al. 2007, Atmos. Chem. Phys. 7:3749–3769 [V]](https://doi.org/10.5194/acp-7-3749-2007). The adjoint of GEOS-Chem {abs: title}: [Henze et al. 2007, Atmos. Chem. Phys. 7:2413–2433 [V]](https://doi.org/10.5194/acp-7-2413-2007).
- **Satellite instruments.**
  - TROPOMI on Sentinel-5 Precursor {abs: title}: [Veefkind et al. 2012, Remote Sens. Environ. 120:70–83 [V]](https://doi.org/10.1016/j.rse.2011.09.027). Its nadir pixel is 3.5 × 5.5 km² since August 2019, and 3.5 × 7 km² before {mem}.
  - OMI on Aura {abs: title}: [Levelt et al. 2006, IEEE Trans. Geosci. Remote Sens. 44:1093–1101 [V]](https://doi.org/10.1109/TGRS.2006.872333).
  - TROPOMI's NO₂ retrieval: [van Geffen et al. 2020, Atmos. Meas. Tech. 13:1315–1335 [V]](https://doi.org/10.5194/amt-13-1315-2020); and its improved processor, which raised the tropospheric columns that validation had found low {abs: title; the low bias from mem}: [van Geffen et al. 2022, Atmos. Meas. Tech. 15:2037–2060 [V]](https://doi.org/10.5194/amt-15-2037-2022).
- **Satellite-derived PM₂.₅.** Satellite aerosol optical depth is related to surface PM₂.₅ by a model's simulated ratio and calibrated to ground monitors {abs: titles; method from mem}. [van Donkelaar et al. 2021, Environ. Sci. Technol. 55:15287–15300 [V]](https://doi.org/10.1021/acs.est.1c05309); [Hammer et al. 2020, Environ. Sci. Technol. 54:7879–7890 [V]](https://doi.org/10.1021/acs.est.0c01764). An earlier regional example: [Glantz et al. 2009, Atmos. Environ. 43:5838–5846 [V]](https://doi.org/10.1016/j.atmosenv.2009.05.017).
- **Surface networks.** The TOAR database of global surface ozone observations and metrics {abs: title}: [Schultz et al. 2017, Elementa 5:58 [V]](https://doi.org/10.1525/elementa.244).
  - **OpenAQ** aggregates government and research networks. Its terms say each provider keeps its own licence, an API key is required, and one key is issued per person {txt}. Its API code is MIT-licensed {txt}.
  - **The EEA's air-quality download service** gives zipped Parquet files: verified data (E1a) up to the end of the previous reporting cycle, and up-to-date unverified data (E2a), under CC BY with stated exceptions {txt: S}.
  - **The US EPA's AQS API** needs a key requested by e-mail and limits use to 10 requests per minute and a million rows per request {txt}. Pre-generated AirData files are offered for bulk download {mem}.

##### Inferences

- **The observation operator for a column** (eq. M). With a model profile x on layers l, the comparison is ŷ = Σ_l A_l x_l: the averaging kernel A_l applied to the model's partial columns. It is not the model's raw column. For DOAS retrievals of NO₂, A_l = m_l/M, the layer's box air-mass factor over the total, so the retrieval inherits the a-priori profile's shape. Swapping the a priori for one's own model's profile (M′ = Σ m_l x′_l / Σ x′_l) removes that dependence, and is what a regional study should do.
- **Assimilation in the infrastructure** (derived here).
  - tyche's Gaussian conditioning one observation at a time (its decision 0004) is the Kalman update. An ensemble Kalman filter over a box or canyon model needs only the model and the observation operator. 4D-Var needs the tangent-linear and adjoint of the chemistry. KPP generates both (§3), and a mechanism reader in physis could generate them from the same Jacobian.
  - Joint estimation of emissions is the same machinery with emissions in the state. This ties the inventory (§13) to observations. It is also where kinesis's templates (unknowns fitted from records) and tyche's `bayes` meet chemistry.
- **For a city study the minimal set of observations is**:
  - the EEA's or AQS's hourly stations within the city;
  - TROPOMI's NO₂ over it, with averaging kernels;
  - CAMS EAC4 at its boundary.

  All three are open, though OpenAQ's one-key-per-person and the AQS key mean that a fetcher must keep the person's key in their settings folder, as `science.models` keeps model keys, never in the repository.

##### Gaps

- None of these sources is in the data library: its registry holds Eurostat's national air emissions only. EEA, AQS, OpenAQ, TROPOMI and CAMS readers are all missing.
- TROPOMI's licence (the Copernicus Sentinel data policy, free and open with attribution) and OMI's (NASA's open data) are stated from memory.
- Assimilation corrects the state, but the model's structural errors return within a day or two. The reanalyses' trends are affected when the assimilated instruments change (Inness 2019 notes better consistency in time, not perfect consistency) {mem}.
- Surface ozone at urban stations is depressed by NO titration (§11). A 0.75° reanalysis cannot represent this, so CAMS fields are boundary conditions, not urban truth.

#### 15. Health Burdens Are Concentration–Response Functions Applied to Exposure and Baseline Rates, and the Choice of Function Changes the Global Burden by a Factor of Two

##### Takeaway

**The calculation.** Attributable deaths are D = Σ_cells P · y₀ · PAF(C), where:

- P is the population;
- y₀ is the baseline rate of the cause;
- PAF = (RR(C) − 1)/RR(C) is the population attributable fraction at concentration C, computed against a counterfactual concentration.

**The epidemiological input** is the form of RR.

- The integrated exposure–response function (IER), used in the GBD until 2019, borrowed the high-concentration shape from smoking and household fuel.
- The GEMM used outdoor cohorts only and roughly doubled the global estimate.
- A recent cohort at very low concentrations found the response supralinear below 5 μg m⁻³. That is the WHO's 2021 annual guideline for PM₂.₅.

No threshold has been found for PM₂.₅. Ozone and NO₂ carry their own, less certain functions.

##### Cited Findings

- **The IER.** RR functions over the whole global exposure range, for IHD, stroke, COPD, lung cancer and children's ALRI. They integrate information on ambient air, second-hand smoke, household solid fuel and active smoking, the last converted to equivalent PM₂.₅ by inhaled dose. PAFs were derived for every country {abs}. [Burnett et al. 2014, Environ. Health Perspect. 122:397–403 [V]](https://doi.org/10.1289/ehp.1307049). Its form (eq. M): RR(z) = 1 + α{1 − exp[−γ(z − z_cf)^δ]} for z > z_cf, and 1 otherwise.
- **The GEMM.** A hazard-ratio function built from 41 cohorts of outdoor air pollution in 16 countries. It predicts 8.9 million deaths in 2015 (95 % CI 7.5–10.3): 30 % more than the sum of five specific causes, and 120 % more than the GBD's function (4.0 million). The difference grows for a 20 % reduction in concentration, with GEMM predicting 220 % more excess deaths avoided {abs}. [Burnett et al. 2018, Proc. Natl Acad. Sci. 115:9592–9597 [V]](https://doi.org/10.1073/pnas.1803222115). Its form (eq. M): HR(z) = exp{θ ln(z/α + 1) / (1 + exp[−(z − μ)/ν])}, with z = max(0, C − 2.4 μg m⁻³).
- **At very low concentrations.** A cohort of 7.1 million adults in one of the world's lowest-exposure environments shows a supralinear response below 5 μg m⁻³, the WHO's 2021 annual guideline. The updated global function adds 1.5 million deaths a year to previous estimates {abs}. [Weichenthal et al. 2022, Sci. Adv. 8:eabo3381 [V]](https://doi.org/10.1126/sciadv.abo3381).
- **Cohort evidence.**
  - The American Cancer Society cohort: each 10 μg m⁻³ of PM₂.₅ was associated with about 4 %, 6 % and 8 % increases in all-cause, cardiopulmonary and lung-cancer mortality {mem}. [Pope et al. 2002, JAMA 287:1132 [V]](https://doi.org/10.1001/jama.287.9.1132).
  - Long-term ozone was associated with respiratory and circulatory mortality in the same cohort's later follow-up {abs: title; finding from mem}. [Turner et al. 2016, Am. J. Respir. Crit. Care Med. 193:1134–1142 [V]](https://doi.org/10.1164/rccm.201508-1633OC).
  - A meta-analysis for the WHO guidelines gives a pooled RR of about 1.08 per 10 μg m⁻³ for natural-cause mortality {mem}. [Chen and Hoek 2020, Environ. Int. 143:105974 [V]](https://doi.org/10.1016/j.envint.2020.105974).
- **Global burdens.**
  - The GBD 2019 comparative risk assessment of 87 risk factors {abs: title}. Ambient PM₂.₅ is credited with about 4.1 million deaths in 2019 {mem}. [Murray et al. 2020, Lancet 396:1223–1249 [V]](https://doi.org/10.1016/S0140-6736(20)30752-2).
  - Outdoor air pollution's deaths attributed to sources by a global model: residential energy is largest in South and East Asia, agriculture in Europe and the eastern US {mem}. [Lelieveld et al. 2015, Nature 525:367–371 [V]](https://doi.org/10.1038/nature15371).
  - Paediatric asthma incidence attributable to NO₂, about 4 million new cases a year, most in urban areas {mem}. [Achakulwisut et al. 2019, Lancet Planet. Health 3:e166–e178 [V]](https://doi.org/10.1016/S2542-5196(19)30046-4).
  - PM₂.₅ trends and burdens in some 13,000 urban areas {abs: title; count from mem}. [Southerland et al. 2022, Lancet Planet. Health 6:e139–e146 [V]](https://doi.org/10.1016/S2542-5196(21)00350-8).
- **Tools.** BenMAP-CE estimates the health and economic benefits of changes in air quality {abs: title}. [Sacks et al. 2018, Environ. Model. Softw. 104:118 [V]](https://doi.org/10.1016/j.envsoft.2018.02.009). It is a US EPA program released as open source {mem}.
- **The WHO 2021 air-quality guidelines** (values from memory):
  - PM₂.₅: 5 μg m⁻³ annual (confirmed above {abs}), 15 μg m⁻³ over 24 h;
  - PM₁₀: 15 annual, 45 over 24 h;
  - NO₂: 10 annual, 25 over 24 h;
  - O₃: 60 μg m⁻³ for the peak season, 100 over 8 h;
  - SO₂: 40 μg m⁻³ over 24 h;
  - CO: 4 mg m⁻³ over 24 h.

  The interim targets lie above these {mem}.

##### Inferences

- **The population PAF** (eq. M). With exposure distribution pᵢ over strata, PAF = Σᵢ pᵢ(RRᵢ − 1) / [Σᵢ pᵢ(RRᵢ − 1) + 1] (Levin's formula generalised). Applying the formula cell by cell and summing is exact only when y₀ is uniform over cells. With demography's life tables (by age, sex and cause), the burden in years of life lost follows from the same PAFs by age.
- **Concentration–response functions as a credal set** (derived here). The IER, the GEMM, the GEMM with Weichenthal's update and a log-linear function all fit the evidence in parts of the range. Their spread at a city's concentration is the model uncertainty of the burden, larger than the statistical CI of any one of them.
  - The infrastructure already treats a library of damage functions this way: the disaster-risk domain's `vulnerability` reports a loss as a range with the wider envelope beside it (ADR 0149). The same construction (each function with its source and range of validity, and the burden as an interval over them) suits health impact.
  - The benefit of an intervention is a difference of burdens. Its sign is robust across the set even where its size is not, and that is worth reporting.
- **Exposure is not ambient concentration** (derived here). People spend most of the day indoors and move through microenvironments. The sociology domain's `time` already reads a day as a composition of 1440 minutes over activities. Exposure E = Σ_a t_a C_a/1440, with C_a by microenvironment (home, transport, work, street), is a linear functional of that composition. It needs concentration fields at street and indoor levels, which §11's canyon model and an infiltration factor would supply.
- **Where it belongs.** Concentration–response functions name a health effect, so they are not foundation material. They belong with the burden calculation where exposure, demography and the health outcome meet. That is an argument for a bridge (see "Insufficiency in the Infrastructure").

##### Gaps

- The forms of the IER and the GEMM and their parameters were taken from memory (eq. M), and their parameter tables were not fetched. The GBD's later MR-BRT splines supersede the IER and are distributed only as tables {mem}.
- The causal status of NO₂'s effects independent of co-pollutants is debated. The toxicity of PM₂.₅ by composition (black carbon, metals, secondary organic aerosol) is not settled, so every function treats a microgram as a microgram.
- Ultrafine particles are unregulated and have no global concentration–response function.

#### 16. Chemistry Couples to Vegetation Through Biogenic Emissions, Ozone Uptake and Nitrogen Deposition, and to Climate Through Short-Lived Forcers Whose Aerosol Term Is the Largest Uncertainty of Forcing

##### Takeaway

**Vegetation.** Vegetation is both a source and a sink.

- **Source.** Trees emit isoprene and monoterpenes (§13). In a city with NOx these make ozone and secondary aerosol, most strongly in heatwaves.
- **Sink, by deposition.** Leaves take up ozone through their stomata. Uptake damages them in proportion to the dose above a threshold, not to the ambient concentration, and so reduces the land's carbon sink.
- **Sink, with harm.** Nitrogen deposited on ecosystems is the main driver of change in plant species composition across biomes.

**Climate.** The short-lived climate forcers (methane, tropospheric ozone, aerosols and their precursors) are tied to climate both ways.

- Their effective radiative forcings are emission-attributable and partly offsetting. The aerosol total is −1.6 to −0.6 W m⁻² at 68 % confidence, the widest interval among forcings.
- Climate changes their natural emissions and chemistry, a feedback that CMIP6 finds negative overall.

##### Cited Findings

- **Ozone and the land carbon sink.**
  - Ozone damage reduces the land carbon sink, an indirect radiative forcing of climate change {abs: title}. [Sitch et al. 2007, Nature 448:791–794 [V]](https://doi.org/10.1038/nature06059).
  - Tropospheric ozone reduces net primary productivity {abs: title}. [Ainsworth et al. 2012, Annu. Rev. Plant Biol. 63:637–661 [V]](https://doi.org/10.1146/annurev-arplant-042110-103829).
- **TOAR-Vegetation.** Present-day ozone was assessed at over 3300 vegetated sites and trends at nearly 1200. The metrics are M12 (mean of 08:00–19:59), AOT40 (accumulated hourly excess over 40 ppb in daylight) and W126 (weighted towards high values). Values are highest in northern mid-latitudes: the southern USA, the Mediterranean, northern India, China, Korea and Japan {abs}. [Mills et al. 2018, Elementa 6:47 [V]](https://doi.org/10.1525/elementa.302).
- **Stomatal flux.** Stomatal ozone flux was modelled across Europe as the basis for flux-based critical levels {abs: title}. [Emberson et al. 2000, Environ. Pollut. 109:403–413 [V]](https://doi.org/10.1016/S0269-7491(00)00043-9). The DO3SE model descends from this work {mem}.
- **Nitrogen deposition.** Across ecosystems from arctic to tropical, nitrogen accumulation is the main driver of changes in species composition. Direct toxicity, ammonium, acidification and secondary stress are site-specific supporting effects {abs}. [Bobbink et al. 2010, Ecol. Appl. 20:30–59 [V]](https://doi.org/10.1890/08-1140.1). The transformation of the nitrogen cycle {abs: title}: [Galloway et al. 2008, Science 320:889–892 [V]](https://doi.org/10.1126/science.1136674).
- **Urban trees and ozone.**
  - In Berlin's 2006 heatwave, WRF-Chem with MEGAN attributes 9–11 % of ozone formation to biogenic VOC in June, 17–20 % in July and 6–9 % in August, and up to 60 % on particular days. The model underestimates isoprene over urban forests and parks by 0.6–1.4 ppbv, so the true contribution is likely higher {abs}. [Churkina et al. 2017, Environ. Sci. Technol. 51:6120–6130 [V]](https://doi.org/10.1021/acs.est.6b06514).
  - A review of urban trees' BVOC and ozone {abs: title}: [Calfapietra et al. 2013, Environ. Pollut. 183:71–80 [V]](https://doi.org/10.1016/j.envpol.2013.03.012).
  - Trees' removal of pollutants in the United States by deposition is estimated with the i-Tree methods. The national tonnage and health value are large, but the improvement in concentration is typically below 1 % {abs: title; magnitudes from mem}. [Nowak et al. 2014, Environ. Pollut. 193:119–129 [V]](https://doi.org/10.1016/j.envpol.2014.05.028).
- **Short-lived climate forcers in AR6.** [Szopa et al. 2021, in *Climate Change 2021: The Physical Science Basis*, Cambridge University Press, 817–922 [V]](https://doi.org/10.1017/9781009157896.008). The assessed 1750–2019 ERFs are about 0.47 W m⁻² for tropospheric ozone and −1.3 W m⁻² for total aerosol (90 % range −2.0 to −0.6) {mem}.
- **Emission-attributable ERFs in CMIP6** (1850–2014, multi-model means ± s.d.) {abs}. [Thornhill et al. 2021, Atmos. Chem. Phys. 21:853–874 [V]](https://doi.org/10.5194/acp-21-853-2021).
  - SO₂ −1.03 ± 0.37 W m⁻², organic carbon −0.25 ± 0.09, black carbon 0.15 ± 0.17, NH₃ −0.07 ± 0.01, combined aerosols −1.01 ± 0.25.
  - Methane 0.67 ± 0.17, N₂O 0.26 ± 0.07, ozone-depleting halocarbons 0.12 ± 0.2.
  - NOx 0.14 ± 0.13, VOC 0.09 ± 0.14, both together 0.20 ± 0.07.
- **Feedbacks.** The climate feedback through chemistry and aerosols is negative in CMIP6 Earth system models. Its main causes are increased emissions of sea salt and BVOC under warming, and faster chemical loss of ozone and methane. Methane's lifetime nevertheless lengthens with more BVOC, and the experimental design did not let methane's lifetime or emissions act back on climate {abs}. [Thornhill et al. 2021, Atmos. Chem. Phys. 21:1105–1126 [V]](https://doi.org/10.5194/acp-21-1105-2021).
- **Aerosol forcing.** Multiple lines of evidence bound the total aerosol ERF to −1.6 to −0.6 W m⁻² (68 %) or −2.0 to −0.4 W m⁻² (90 %). The aerosol effects on cloud liquid water, cloud fraction and ice clouds are the least constrained {abs}. [Bellouin et al. 2020, Rev. Geophys. 58:e2019RG000660 [V]](https://doi.org/10.1029/2019RG000660).
- **Co-benefits.** Seven measures on methane and black carbon, rapidly implemented, would reduce warming over the next 50 years and prevent millions of deaths from outdoor air pollution, with benefits well above their costs {abs}. [Shindell et al. 2012, Science 335:183–189 [V]](https://doi.org/10.1126/science.1210026). The CMIP6 experiments that separate chemistry and aerosols {abs: title}: [Collins et al. 2017, Geosci. Model Dev. 10:585–607 [V]](https://doi.org/10.5194/gmd-10-585-2017).

##### Inferences

- **Exposure metrics** (definitions: AOT40 from the TOAR abstract, POD from mem, eq. M).
  - AOT40 = Σ_{daylight hours} max(0, [O₃] − 40 ppb).
  - The phytotoxic ozone dose above a threshold Y is POD_Y = ∫ max(0, F_st(t) − Y) dt. Here F_st = g_sto [O₃]_leaf is the stomatal flux, and g_sto is a product of functions of light, temperature, vapour-pressure deficit, soil water and phenology (Jarvis's form).
  - The two disagree where dry air closes the stomata. The Mediterranean has high AOT40 and low POD, so a flux model, not a concentration metric, is what vegetation science asks for.
  - A g_sto model is the same object as the Wesely surface resistance's stomatal term (§9). Deposition and damage share it.
- **A city's trees act both ways** (derived here).
  - Removal by deposition is v_d·C per unit leaf area. For v_d ≈ 0.5 cm s⁻¹ and a mixed layer of 1000 m, the removal time is H/(LAI·v_d) ≈ 10⁵ s ≈ 1 day at LAI = 2. The urban improvement is therefore of order (residence time of air over the city)/(1 day), about 1 % for a residence time of 15 minutes. This is consistent with Nowak's magnitude.
  - Their isoprene, by contrast, enters fast chemistry, so a high-emitting species can add more ozone than its leaves remove.
  - The ecology domain's `forest` holds each tree's species and crown. With MEGAN emission factors by species and a stomatal model, it can give both terms per tree, letting a planting plan be scored on ozone as well as on carbon.
- **The forcing of an emission** (derived here). The infrastructure's climate domain could carry Thornhill's emission-attributable ERFs per unit emission as a linear map from an inventory (§13) to forcing. Joined with industrial ecology's `emissions`, this would let a city's measures be credited on greenhouse gases, air pollutants and short-lived forcing together, the Shindell co-benefit calculation in miniature. The aerosol term should travel as an interval.

##### Gaps

- Sitch 2007's numbers and the AR6 values were not read this session (mem). The AR6 chapter's figure of emission-based ERFs is the authoritative table and should be fetched before use.
- Critical loads of nitrogen are tabulated by ecosystem type (5–25 kg N ha⁻¹ yr⁻¹ in the European tables {mem}). They are declared ranges, not functions, and suit a declared scheme of thresholds rather than a model.
- Urban BVOC inventories by species are sparse. MEGAN's emission factors are for plant functional types, and species-level factors (for example the Benjamin and Winer or the Karl et al. compilations {mem}) are scattered and unharmonised.

### Insufficiency in the Infrastructure

**What exists.** The infrastructure has the general machinery of chemical kinetics:

- physis `chemistry`: networks, stoichiometry, conservation laws over ℤ by the Smith form, mass action, the exact chemical master equation, Gillespie, reaction–diffusion, and an L-stable SDIRK with Strang splitting in `field_kinetics`;
- calx's integrators, dense and band LU, and CSR storage;
- tyche's NMF, Gaussian conditioning and Sobol' indices;
- the city's geometry: urban science's `section`, and architecture's design loop.

**What it lacks** is the atmosphere's own chemistry:

- no rate laws beyond mass action with constant coefficients;
- no sparse stiff solver;
- no mechanism, photolysis, aerosol thermodynamics or deposition;
- no observations of air quality in the data library;
- no place where concentration, exposure and population meet.

The one atmospheric box, `climate::geochem_sphere`, is a normalised conceptual model (ADR 0195) and not a chemical mechanism.

| Need | What exists (path) | What is missing | Priority | Where it belongs |
|---|---|---|---|---|
| Mechanism language and typed rate laws | `foundations/physis/chemistry/` (networks, mass action, conservation laws); morphe's BNF reader | A reader of a KPP-like language (species, equations, rate expressions, families, lumped species, an RO₂ sum). Typed rate laws: Arrhenius, Troe fall-off, termolecular, photolysis J as an input, pressure- and water-dependent laws. The analytic sparse Jacobian and its structure, and tangent-linear and adjoint for §14 | first | physis `chemistry` (the language names no object in nature); mechanisms as data in the atmospheric home |
| Sparse stiff solvers | calx `integrators`, θ-method, dense and band LU, CSR; `domains/climate/geochem_sphere/` (`solve_ros2`) | Sparse LU with symbolic factorisation reused across steps. Rosenbrock methods with embedded error control (ROS2, ROS3, RODAS3, RODAS4). Variable-order BDF. Positivity handling stated and tested. The climate domain's ROS2 moved down | first | calx |
| Rate data, species, mechanisms | none | JPL and IUPAC rate expressions as data with source and evaluation number. Small mechanisms (Chapman, NOx–Ox, the methane chain, a CB6- or RACM2-class mechanism transcribed from its paper). MCM subsets only after its terms are known | first | meteorology `chemistry` (planned) |
| Box model with closed-form checks | `geochem_sphere` (conceptual) | A box with mechanism, emissions, deposition, dilution by entrainment and photolysis by time of day. Fixtures: Chapman, the photostationary state, the methane box, Robertson | first | meteorology `chemistry` |
| Photolysis | none; astronomy's solar position; physis `radiation` planned | J = ∫σφF dλ with tabulated σ and φ. A clear-sky two-stream actinic flux. A Fast-J-like binned scheme with cloud scaling. TUV tables as reference | next | physis `radiation` (transfer); meteorology `chemistry` (cross sections) |
| Stratospheric chemistry | none | EESC from mixing ratios; a column with catalytic families and PSC heterogeneous chemistry as a learning artefact | later | meteorology `chemistry` (`stratosphere`) |
| Methane and OH | `geochem_sphere` | The one-box CH₄–CO–OH model with its exact feedback factor; the methyl chloroform inversion as a tyche problem | next | meteorology `chemistry`; climate for forcing |
| Aerosol thermodynamics and partitioning | none; physis chemical thermodynamics planned | Inorganic equilibrium (sulphate–nitrate–ammonium–water, with deliquescence) as a non-smooth equilibrium solver. VBS partitioning with its root condition | next | physis (equilibrium partitioning is general); species and coefficients in meteorology `chemistry` |
| Aerosol microphysics | meteorology `transport` (Stokes settling, JavaScript) | Smoluchowski coagulation with closed-form tests, lognormal moment dynamics, sectional schemes, nucleation parameterisations, Köhler activation | later | physis (population balance); meteorology (aerosol) |
| Deposition | ecology `forest` (crowns, leaf area); urban-science `section` | A resistance network (Wesely or Zhang form) with a stomatal conductance shared with ozone damage; wet scavenging coefficients | next | meteorology `boundary_layer` (planned) and `chemistry`; stomatal conductance in ecology |
| Transport | physis `continuum` (transport on graphs), physis `field_kinetics` (Strang splitting), kinesis `balance` | No three-dimensional advection on the sphere, and none recommended. Regional fields come from CAMS. A column or a chain of boxes suffices for learning | later | not built; CAMS through the data library |
| Urban dispersion | urban-science `section`, `movement`, `access`, `exposure`; architecture design loop (ADR 0089) | Gaussian plume and line-source kernels. A street-canyon box with NO–NO₂–O₃ chemistry and exchange velocity as a declared function of H/W and wind. Traffic emission factors as a declared table | first | plume kernels in physis `continuum`; the canyon in the air-quality bridge (recommended below) |
| Emissions of air pollutants | `domains/industrial-ecology/` `emissions` (greenhouse gases only); `data/registry/eurostat-air-emissions.json` | Air pollutants in the inventory with tier-1 factors. Speciation into a mechanism's species. Spatial and temporal allocation as a contraction with conservation checks. Readers for EDGAR, CEDS and CAMS-GLOB-ANT | next | industrial ecology (inventory); data library (readers) |
| Biogenic emissions | ecology `forest` (species, crowns) | MEGAN's activity factors per tree and species-level emission factors | next | ecology |
| Observations | none for air quality | Readers for EEA Parquet, AQS, OpenAQ (each key kept in the person's settings folder), CAMS EAC4 through the Atmosphere Data Store, and TROPOMI L2 NO₂ with averaging kernels | first (EEA, CAMS); next (TROPOMI, AQS) | data library |
| Data assimilation | tyche Gaussian conditioning, `bayes`; kinesis templates | An ensemble Kalman filter over a box or canyon model with a column observation operator; emissions in the state | later | tyche (general); meteorology `chemistry` (operators) |
| Source apportionment | tyche NMF, NNLS (its decision 0006) | Weighted, robust NMF (PMF) with bootstrap and displacement estimates of uncertainty | next | tyche |
| Health burden | demography life tables and `health`; urban-science `exposure`, `access`; disaster-risk `vulnerability` (credal library, ADR 0149); sociology `time` | Concentration–response functions as a credal library with sources and ranges. PAF and YLL by age and cause. Exposure by microenvironment from time use | next | the air-quality bridge |
| Evaluation | kybernesis `scorecards`; tyche forecasts compared | FAIRMODE's modelling quality indicator and the Emery benchmarks (NMB, NME, r) as declared schemes | next | kybernesis (schemes); the bridge (application) |
| Forcing of emissions | climate energy balance; industrial-ecology `emissions` | Emission-attributable ERFs per unit emission as an interval-valued linear map | later | climate |
| Mechanism generation and reduction | morphe double-pushout rewriting; molecular-science `graphs`; heuresis | Generation by structure–activity relationships (GECKO-A-like). Reduction by search over lumpings judged against the full mechanism | later | molecular-science `reactions` (planned); heuresis |

**Recommendation 1: a mechanism reader in physis's `chemistry`. Yes, for the language and machinery; no, for the mechanisms.**

- **It names nothing.** A mechanism language names no object in nature. Species are symbols, a rate law is a function of temperature, air density and given inputs, and a photolysis frequency is an input. The reader therefore belongs beside the networks it would produce.
- **It completes what exists.** physis already holds the network, the stoichiometry and the conservation laws. The reader adds typed rate laws and the sparse Jacobian. It is written in BNF on morphe's reader, as kinesis's and kategoria's languages are.
- **The infrastructure must write its own.** KPP is GPL-3.0 and cannot sit behind an MIT interface (§3). MICM (Apache-2.0) and CAMP (MIT) are the permissive references to read and test against.
- **The mechanisms are data.** CB6, RACM2 and MCM subsets are atmospheric data, carrying the rate constants of named species. They belong in the atmospheric home, so that physis stays general and a mechanism of combustion or of a cell could use the same reader.

**Recommendation 2: the atmosphere's chemistry in meteorology's planned `chemistry`; air quality as a bridge of its own, proposed to the user.**

- **The chemistry.** Meteorology is atmospheric science in the broad sense (§1 of CLAUDE.md, ADR 0007), and its README already plans `chemistry`. That module should hold species, rate data, mechanisms, photolysis data, the box, the stratosphere and methane. A separate domain of atmospheric chemistry would duplicate meteorology's remit.
- **Air quality is a composition across fields that do not stand on one another.** Concentrations come from meteorology (height 2), streets and exposure from urban science (height 1), population and life tables from demography (height 0), and emissions from industrial ecology (height 1). The house rule says a check joining domains that do not stand on each other belongs to a work or a bridge.
- **The proposal.** A bridge `air-quality` at height 3 over meteorology, urban science, demography and industrial ecology. It would hold:
  - the street-canyon model, which needs both the city's geometry and the atmosphere's chemistry, and which urban science cannot hold with rate constants of its own (§11);
  - exposure, and the burden through a credal library of concentration–response functions;
  - evaluation against limit values and guidelines;
  - source apportionment for planning.

  It is the analogue of the urban-risk-management bridge. Ecology (height 5) could then declare it for ozone damage and deposition, and climate already stands on meteorology for short-lived forcers.
- **Order of work.** Adding a domain needs the user's agreement (CLAUDE.md §6.5). Until then, the burden can be composed at the API, as other cross-domain questions are.

**Recommendation 3: no three-dimensional chemical transport model.** A CTM is a large investment whose value lies in its validated whole, and open, permissive CTMs exist (GEOS-Chem and CMAQ are MIT-licensed, §10). The infrastructure's distinctive contribution is the exact, checked small model: the box, the canyon, the column, the methane box. Those should be composed with CAMS fields at their boundaries. A coupling to GEOS-Chem through files, if ever needed, belongs to a work.

### Test Cases and Small Records

**Closed forms and derived fixtures.** Each item below is derived here, or recalled where marked "eq. M".

1. **Chapman steady state.** [O₃] = [O₂](J₁k₂[M]/(J₃k₄))^{1/2}, with [O]/[O₃] = J₃/(k₂[M][O₂]). §1 gives a worked value at 30 km: about 5.6 × 10¹² cm⁻³ with the stated J's. The test has two parts:
   - a stiff integration from zero ozone must reach the closed form;
   - the integration must show the three time scales (0.03 s, 17 min, about 40 days).
2. **Photostationary state with conservation** (derived here). With NOx = [NO] + [NO₂] and Ox = [O₃] + [NO₂] conserved, J[NO₂] = k₃[NO][O₃] gives x² − (NOx + Ox + J/k₃)x + NOx·Ox = 0 for x = [NO₂].
   - Inputs: J = 8 × 10⁻³ s⁻¹ and k₃ = 1.9 × 10⁻¹⁴ cm³ s⁻¹ at 298 K and 1 atm, so J/k₃ = 4.2 × 10¹¹ cm⁻³ ≈ 17 ppb. Take NOx = 20 ppb and Ox = 50 ppb.
   - Result: x = 13.63 ppb, [NO] = 6.37 ppb, [O₃] = 36.37 ppb.
   - Checks: the Leighton ratio is exactly 1, and NOx and Ox are conserved to rounding.
3. **Street canyon with titration** (derived here). Steady state of NO and O₃ in a box with an emission of NO, exchange with background at rate u_e/H and the reaction NO + O₃. Eliminating NO gives a quadratic in [O₃]. As u_e → ∞ it reduces to background, and as u_e → 0 to the photostationary state of item 2. Both limits are tests.
4. **Methane–CO–OH box** (§6). s = k₁[CH₄]/(k₁[CH₄] + k₂[CO] + k_X) with P_OH and [CO] fixed, and f = 1/(1 − s). The Jacobian's slowest eigenvalue gives the perturbation lifetime f·τ (Prather 1994). Inputs: k₁ = 2.45 × 10⁻¹² exp(−1775/T) cm³ s⁻¹ (eq. M) and declared [CO], k_X and P_OH. The test compares the integrated decay of a methane pulse with fτ.
5. **VBS partitioning** (derived here). For a single volatility bin with no pre-existing organic aerosol, C_OA = C_tot − C*. A positive root exists if and only if Σ C_tot,i/C*_i > 1. For several bins the root is unique and found by bisection on C_OA. The tests check the condition at its boundary.
6. **Ammonium nitrate** (eq. M for the constant, to be checked: §8). At 298 K, ln Kₚ = 118.87 − 24084/298 − 6.025 ln 298 = 3.73, so Kₚ ≈ 41.5 ppb². With total NH₃ = 10 ppb and HNO₃ = 5 ppb, solid forms in an amount x satisfying (10 − x)(5 − x) = 41.5, so x ≈ 0.59 ppb. Below the product Kₚ, no solid forms. The non-smooth switch is the test.
7. **Smoluchowski coagulation, constant kernel** (eq. M). N(t) = N₀/(1 + KN₀t/2), and total mass is conserved. A sectional or moment scheme must reproduce both.
8. **EESC** (§5). A weighted, lagged sum. The test checks the recovery date for a declared emission history against hand computation.
9. **Gaussian plume** (eq. M). C(x, y, 0) = Q/(πσ_yσ_zu) exp(−y²/2σ_y²) exp(−H²/2σ_z²) with ground reflection. The tests are the integral over y at fixed x (it must equal Q/u times the vertical factor) and the location of the ground maximum, where σ_z = H/√2 for σ's in constant ratio.
10. **Stiff ODE benchmarks.** These are standard tests of the solvers in calx.
    - Robertson's problem (k₁ = 0.04, k₂ = 3 × 10⁷, k₃ = 10⁴) to t = 10¹¹, with y₁ + y₂ + y₃ = 1 conserved. Reference values are from the test sets of Hairer and Wanner (1996, cited in §3) {mem}.
    - HIRES and OREGO from the same test sets.
11. **Box-model and solver intercomparisons** (all cited in §§2–3, [V]):
    - Kuhn et al. (1998), mechanisms on common scenarios;
    - Jimenez, Baldasano and Dabdub (2003), mechanisms' ozone;
    - Emmerson and Evans (2009), mechanisms' OH and ozone;
    - Coates and Butler (2015), ozone production by VOC across mechanisms;
    - Sandu et al. (1997), solvers on atmospheric chemistry.

    Their scenario definitions are in the papers and can be restated as fixtures without redistributing code. KPP's example mechanisms (for example `small_strato`) are in a GPL-3.0 repository. The small stratospheric mechanism's equations can be restated from the literature; KPP's files should not be copied.
12. **Evaluation statistics.** NMB, NME and r with the Emery et al. (2017) goals and criteria, and FAIRMODE's modelling quality indicator, MQI ≤ 1 (Thunis, Pederzoli and Pernigotti 2012). Both are [V] in §10, and their thresholds are from memory. Fixtures of model–observation pairs can be synthetic.

**Small open records for fixtures.**

| Record | Size for a fixture | Licence or terms | URL | Flag |
|---|---|---|---|---|
| EEA air-quality e-reporting, one city, one year, hourly NO₂, O₃, PM₂.₅ | a few MB of Parquet | CC BY with stated exceptions {txt: S} | https://aqportal.discomap.eea.europa.eu/download-data | check exceptions per country |
| US EPA AirData pre-generated hourly files, one county | tens of MB per pollutant and year | US government data; terms not stated on the page read | https://aqs.epa.gov/aqsweb/airdata/download_files.html | terms not verified; AQS API needs a key |
| OpenAQ measurements | small per location | each provider's own licence; key required, one per person {txt} | https://openaq.org | not suitable as a committed fixture; fetch from the upstream network instead |
| CAMS EAC4 reanalysis, one grid column, one year | about 1 MB as NetCDF subset | CC-BY {txt}; account at the Atmosphere Data Store | https://ads.atmosphere.copernicus.eu/datasets/cams-global-reanalysis-eac4 | account and key in settings folder |
| TROPOMI L2 NO₂, one orbit over a city | hundreds of MB per orbit {mem} | Copernicus Sentinel data policy, free and open with attribution {mem} | https://dataspace.copernicus.eu | too large to commit; subset to the city |
| TOAR surface ozone metrics, one station | kB | understood to be open with attribution {mem} | https://toar-data.fz-juelich.de | licence not verified |
| EDGAR v8.1 national totals of air pollutants | kB (CSV) | attribution required; IEA energy data "all rights reserved" {txt} | https://edgar.jrc.ec.europa.eu/dataset_ap81 | IEA flag on derived products |
| CEDS country totals | kB–MB | open (repository licence understood as BSD-3-Clause for code; data terms not verified) {mem} | https://github.com/JGCRI/CEDS | verify data licence |
| MCM subset (methane or isoprene chain) | kB | no licence stated on the site {txt} | https://mcm.york.ac.uk | licence flag: do not commit until terms are known |
| JPL Evaluation 20 rate expressions | transcribed table, kB | US government publication, hosted at NOAA CSL {txt} | https://csl.noaa.gov (JPL Evaluation 20) | transcribe with citation |
| IUPAC evaluated kinetic data sheets | transcribed, kB | terms not known; site did not respond this session | https://iupac.aeris-data.fr | licence flag |
| Eurostat air emissions accounts (env_ac_ainah_r2) | already in the registry | CC BY 4.0 | `data/registry/eurostat-air-emissions.json` | none |

### Interfaces to Other Systems

| Family | State | Inputs (forcings) | Outputs | Consumers in the infrastructure |
|---|---|---|---|---|
| Gas-phase box | concentrations of N species (molecule cm⁻³ or mixing ratio) | T, p, [M], [H₂O]; photolysis frequencies J(t); emissions; deposition velocities; entrainment rate and background | concentrations, rates of each reaction, family budgets (P(O₃), L(O₃)), OH reactivity | canyon model; methane box; assimilation; learning notes |
| Photolysis | none (diagnostic) | solar zenith angle (astronomy), ozone column, surface albedo, cloud optical depth, aerosol optical depth, altitude | J for each photolysed species | every chemical model |
| Stratospheric column | ozone, families, reservoirs by altitude | temperature profile, J's, halocarbon loadings or EESC, PSC surface area | ozone column (DU), loss rates | climate (forcing); learning |
| Methane–CO–OH box | CH₄, CO, OH (and optionally isotopes) | emissions of CH₄, CO and NOx; P_OH; temperature | lifetime, feedback factor, concentration path | climate (forcing of methane); industrial ecology (crediting measures) |
| Aerosol thermodynamics | total (gas + particle) of each semi-volatile; water | T, RH, total species | gas–particle split, aerosol water, pH | box; deposition; health (PM₂.₅ mass) |
| Aerosol microphysics | number and mass by section or mode | nucleating vapours, condensable flux, coagulation, primary emissions by size | size distribution, CCN, PM₁, PM₂.₅, PM₁₀ | climate (activation); health |
| Deposition | none (fluxes) | u*, stability, LAI, stomatal conductance, wetness, precipitation | v_d by species and surface; scavenging coefficients | box; canyon; ecology (dose, nitrogen loading) |
| Street canyon | NO, NO₂, O₃ (and PM) in the canyon | traffic emissions per length, roof-level wind and direction, H/W (urban-science `section`), background concentrations (CAMS or stations), J(NO₂) | kerbside concentrations by side; exceedances | architecture design loop (objective); health burden; urban studio |
| Gaussian plume and line source | none (kernel) | source strength, height, wind, stability or boundary-layer scaling | concentration field | canyon (background); risk (accidental release) |
| PMF | none (factorisation) | composition matrix X with uncertainties σ | factor profiles F, contributions G, Q, uncertainty intervals | planning; learning |
| Emissions | inventory tensor | activity data, emission factors, proxies, profiles, speciation | gridded, hourly, speciated emissions | every chemical model; industrial ecology (crediting) |
| Biogenic emissions | none (flux) | species, LAI, PAR, leaf temperature, leaf age, soil moisture | isoprene and monoterpene fluxes | box; canyon; ecology (planting plans) |
| Data assimilation | model state ± emissions, with covariance | observations with operators (stations, columns with averaging kernels) | analysis, posterior emissions, increments | reanalysis-style fields; evaluation |
| Health burden | none | concentration (annual or seasonal), population by age and sex, baseline rates by cause, CRF set | attributable deaths and YLL as intervals over the CRF set | policy domain (options); allocation; urban studio |
| Vegetation damage | accumulated dose | O₃, g_sto (light, T, VPD, soil water, phenology) | POD_Y, AOT40, yield or growth loss | ecology; economics (crop losses) |
| Climate forcing | none | emissions by species | ERF by species as intervals; temperature response through the energy balance | climate; industrial ecology `emissions` |

### Insufficiency in the Field

- **Mechanisms disagree, and the disagreement is structural.** Box-model intercomparisons (§2) find ozone production differing by tens of per cent among mechanisms on the same scenario. The differences trace to the lumping of VOC and to RO₂ chemistry. OH under low NOx over isoprene-rich forests is underestimated by standard mechanisms, and the recycling now added (isoprene peroxy radical isomerisation) is still being parameterised {mem}. Measured OH reactivity exceeds the sum of measured species' reactivities ("missing reactivity") in forests and cities {mem}.
- **Global models' surface ozone is biased.** They overestimate it in northern mid-latitudes in summer and spread widely in budget terms (Wild 2007; Young et al. 2018, §§6 and 10) {mem}. The tropospheric ozone budget is not closed among models to better than about ±20 % {mem}.
- **Methane's renewed growth is unexplained**, and OH's trend cannot be measured directly. The methyl chloroform constraint is fading (§6).
- **Secondary organic aerosol is the least constrained component of PM** (§8). VBS parameters are fitted to chambers whose wall losses bias them. Urban SOA from volatile chemical products was underestimated until 2018 (McDonald et al. 2018).
- **Nitrate and ammonia remain uncertain.** Ammonia emissions are uncertain by factors (agriculture, bidirectional exchange), and models often overestimate nitrate {mem}. The inorganic equilibrium is solved, but its inputs are not.
- **Nucleation and growth in polluted boundary layers, and ultrafine particles in streets, are poorly predicted** (§7) {mem}.
- **Aerosol–cloud interactions dominate the uncertainty of forcing.** The total aerosol ERF is −2.0 to −0.4 W m⁻² at 90 % (Bellouin et al. 2020), and the cloud-amount and ice-cloud terms are least constrained.
- **Deposition rests on 1980s parameterisations** (Wesely 1989, §9). Bidirectional exchange of ammonia and stomatal versus non-stomatal ozone uptake are under-represented. Models disagree on deposition velocities by factors {mem}.
- **Night-time and halogen chemistry are often omitted** in regional models: N₂O₅ uptake, ClNO₂ and bromine and iodine from the ocean, all of which change ozone and nitrate {mem}.
- **Scale mismatch at the street.** Grid models cannot resolve kerbside NO₂, and street models are validated mostly in European canyons of moderate aspect ratio (§11). Non-exhaust particles now rival exhaust and are poorly quantified.
- **Emissions are out of date and inconsistent.** Inventories lag by years and disagree by factors for NMVOC, NH₃ and carbonaceous aerosol (§13). City inventories are rarely open, and road traffic factors (COPERT, HBEFA) are proprietary.
- **Satellites carry retrieval biases.** NO₂ columns depend on a priori profiles and cloud treatment; TROPOMI's first processors were biased low (§14) {mem}. PM₂.₅ from aerosol optical depth depends on a model's vertical profile and composition.
- **Health functions are uncertain at both ends.** The shape of the concentration–response function at low concentrations (supralinear: Weichenthal et al. 2022) and at high ones (IER versus GEMM) changes global burdens by a factor of two (§15). Toxicity by composition and the causal independence of NO₂ are open.
- **Stratospheric recovery is incomplete.** Antarctic recovery is emerging, but lower-stratospheric ozone outside the poles has not clearly recovered. Unexpected CFC-11 emissions after 2012 (Montzka et al. 2018, §5) showed that compliance itself must be monitored {mem}.
- **Many reference codes are not permissively licensed**, which limits reuse behind an MIT interface:
  - KPP and PALM are GPL-3.0;
  - ADMS-Urban and OSPM are licensed products;
  - EPA PMF is closed;
  - ISORROPIA's standalone terms were not verified;
  - MCM's data terms are unstated.

  The permissive core that exists consists of GEOS-Chem and CMAQ (MIT), and MICM (Apache-2.0) and CAMP (MIT) for solvers. It is enough to test against, but not to borrow everything from.


## Part 4. Animals, Populations, Communities and Biodiversity

*Remark.* Every bibliographic record below was checked in this session against Crossref's REST API (a bibliographic query, the record's DOI, authors, year, venue, volume and pages compared with the citation) or, for software, against the repository or the CRAN page that states its licence. A record so checked is marked [V]; one known only from a secondary source (a citing paper, a review, a provider's description of a third party) is marked [S]; one written from memory and not checked is marked [M] and given no DOI. The markers attest the bibliographic record, not the claim. After each claim a content code says how the claim itself is known: {txt} read in full text this session, {abs} from the abstract or the publisher's summary, {mem} from memory. Most claims carry {abs} or {mem}. Formulas written from memory are flagged "(eq. M)"; each is a standard form to be re-derived or checked against its source before it is implemented. Counts of markers are given at the end.

*Scope.* This Part covers the dynamics of animals (and, where the mathematics is shared, plants as populations): single populations, structured populations, communities and food webs, metapopulations and spread, individual-based models, movement, species distributions, macroecology and biodiversity scenarios, wildlife disease, fisheries, eco-evolutionary dynamics, early warnings, empirical dynamic modelling, and the animals of cities. Forests as stands of trees, soils, water and the ocean's physics are other Parts; where a population model needs them they appear under "Interfaces to Other Systems".

*What the infrastructure already holds.* This was read from `domains/ecology/README.md`, the theory note `domains/ecology/theory/the-urban-forest.md` and the root CLAUDE.md. The code was skimmed, not read in full.

- **The ecology domain.**
  - `populations` (24 checks): Lefkovitch matrices with λ, sensitivities, R₀, an affine input and demographic stochasticity.
  - `biodiversity` and `taxonomy`: Hill numbers, Chao estimators, coverage and taxonomic distinctness.
  - `connectivity`: the probability of connectivity, least-cost paths and circuits.
  - `ecosystems`: InVEST's carbon, habitat quality, water yield and soil loss, but not pollination.
  - Planned, with no code: `communities`, `behaviour`, `distributions` and `fisheries`.
- **The foundations beneath.**
  - peira: occupancy, the N-mixture model, closed capture–recapture and distance sampling.
  - tyche: Gaussian HMMs, `spatial` (point patterns; blocked cross-validation, conformal intervals and the area of applicability), `bayes`, `mixed`, `latent`, `time_series` and `census`.
  - kinesis: the catalogue (logistic, Lotka–Volterra, SIR), `balance` (Fisher's front), `induction`, `transitions` and `prisms`.
  - nomos: `agents` and population games.
  - calx: non-negative matrices.
- **Other domains.** Demography's life tables and Leslie projection; evolution's population genetics.

### Part 4.A. Populations

#### 1. Unstructured Population Models Are a Small Family of Maps, Flows and Delay Equations Whose Dynamics Are Known Exactly

##### Takeaway

The single-population models are the logistic, Ricker, Beverton–Holt, Hassell, Maynard Smith–Slatkin, the delayed logistic and Nicholson's blowfly equation. Host–parasitoid systems add Nicholson–Bailey and its aggregated variants. The family is small, and its bifurcations are known in closed form. These models are building blocks, used as stock–recruitment relations, as the local map of an integrodifference equation and as the growth term of a reaction–diffusion law. They are also test cases. The hard part is fitting them to short, noisy records (Section 4), not the models themselves. kinesis's catalogue has the logistic flow and map, and its `balance` has logistic and Gompertz growth. No domain holds the Ricker, Beverton–Holt, Hassell or host–parasitoid maps, and nothing in the infrastructure solves delay differential equations.

##### Cited Findings

- **Ricker.** The map $N_{t+1} = N_t \exp[r(1 - N_t/K)]$ (eq. M) was introduced as a stock–recruitment relation for fish [Ricker 1954, J. Fish. Res. Board Can. 11:559–623 [V]](https://doi.org/10.1139/f54-039) {mem}. K is stable for $0<r<2$; the map period-doubles at $r=2$ and is chaotic beyond about 2.69 (eq. M) {mem}.
- **The logistic map.** First-order difference equations pass from stable points through cycles of period $2^n$ to chaos as the growth rate rises; the logistic map is the canonical case [May 1976, Nature 261:459–467 [V]](https://doi.org/10.1038/261459a0) {mem}.
- **Hassell and Maynard Smith–Slatkin.**
  - Hassell's map $N_{t+1} = \lambda N_t (1 + aN_t)^{-b}$ (eq. M) separates growth λ from the severity of density dependence b. Fitted to insect life tables, most field populations lay in the region of a stable point [Hassell 1975, J. Anim. Ecol. 44:283 [V]](https://doi.org/10.2307/3863) {mem}.
  - The analogue $N_{t+1} = \lambda N_t/[1 + (aN_t)^b]$ (eq. M) is [Maynard Smith and Slatkin 1973, Ecology 54:384–391 [V]](https://doi.org/10.2307/1934346) {mem}.
- **Beverton–Holt.** The map $N_{t+1} = RN_t/(1 + N_t/M)$ converges monotonically to $K=(R-1)M$ with the closed-form solution $N_t = KN_0/[N_0 + (K-N_0)R^{-t}]$ (eq. M). It comes from Beverton and Holt's 1957 monograph [M] {mem}.
- **Nicholson–Bailey.** The model $H_{t+1} = \lambda H_t e^{-aP_t}$, $P_{t+1} = cH_t(1-e^{-aP_t})$ has the equilibrium $H^* = \lambda\ln\lambda/[(\lambda-1)ac]$, $P^* = \ln\lambda/a$, which is always unstable (eq. M) [Nicholson and Bailey 1935, Proc. Zool. Soc. Lond. 105:551–598 [V]](https://doi.org/10.1111/j.1096-3642.1935.tb01680.x) {mem}. Negative-binomial escape $(1+aP/k)^{-k}$ stabilises it when $k<1$ (May 1978, [M]) {mem}.
- **Delays.**
  - Hutchinson's delayed logistic $\dot N = rN(t)[1 - N(t-\tau)/K]$ is stable for $r\tau<\pi/2$, with a Hopf bifurcation there and cycles of period about 4τ (eq. M) [Hutchinson 1948, Ann. N. Y. Acad. Sci. 50:221–246 [V]](https://doi.org/10.1111/j.1749-6632.1948.tb39854.x) {mem}.
  - Delays were carried into discrete models in [May et al. 1974, J. Anim. Ecol. 43:747 [V]](https://doi.org/10.2307/3535) {mem}.
- **Nicholson's blowflies.**
  - Cultures fed a fixed ration cycled with a period of about 35–40 days [Nicholson 1954, Aust. J. Zool. 2:9–65 [V]](https://doi.org/10.1071/ZO9540009); [Nicholson 1957, Cold Spring Harb. Symp. Quant. Biol. 22:153–173 [V]](https://doi.org/10.1101/sqb.1957.022.01.017) {mem}.
  - The cycles are explained by $\dot N = PN(t-\tau)e^{-N(t-\tau)/N_0} - \delta N(t)$ (eq. M) [Gurney, Blythe and Nisbet 1980, Nature 287:17–21 [V]](https://doi.org/10.1038/287017a0) {mem}.
  - The series is the standard test of synthetic likelihood [Wood 2010, Nature 466:1102–1104 [V]](https://doi.org/10.1038/nature09319) {mem}.
- **Tribolium.** Flour beetles moved through the bifurcations of the stage-structured LPA map when adult mortality was manipulated, including chaos [Costantino et al. 1997, Science 275:389–391 [V]](https://doi.org/10.1126/science.275.5298.389) {mem}. Transients near its saddles were detected [Cushing et al. 1998, J. Anim. Ecol. 67:298–306 [V]](https://doi.org/10.1046/j.1365-2656.1998.00194.x) {mem}.
- **Transients.** Long transients are often what is observed, not the attractor [Hastings et al. 2018, Science 361:eaat6412 [V]](https://doi.org/10.1126/science.aat6412) {mem}.

##### Inferences

- **Where.** The maps name populations, so they belong in ecology `populations`, which plans "logistic, delayed and harvested growth". Their bifurcation analysis is kinesis's. A DDE solver is missing (derived here). It needs the method of steps with Hermite interpolation of the history (Bellen and Zennaro, [M]) in calx, the declaration of a delay in kinesis's language, and the characteristic equation $\lambda + re^{-\lambda\tau}=0$ for stability.
- **Order.**
  1. The maps, each checked against its equilibrium and first bifurcation.
  2. The DDE solver, checked against Hutchinson's Hopf point and the blowfly cycle.
  3. Harvest (constant catch, effort or threshold) as an input to every map, shared with `fisheries` (Section 18).
- **Fitting.** Offer each map as a kinesis template for `induction`. Pair it with tyche's state-space machinery, since deterministic least squares on a noisy record is the wrong estimator (Section 4).

##### Gaps

- No single-species form wins on real series. Selection among Ricker, Beverton–Holt, θ-logistic and Gompertz is dominated by observation error and series length.
- Allee effects, essential for small and invading populations, are absent from the forms above, and their evidence in time series is weak (Gregory et al. 2010, [S]) {mem}.

#### 2. Structured Population Models Reduce to the Spectral Theory of Positive Operators, and the Integral Projection Model Is the Continuous Case of the Matrix Model the Domain Already Holds

##### Takeaway

A population classified by age (Leslie), stage (Lefkovitch) or a continuous trait (the integral projection model, IPM) is projected by a positive linear operator.

- Its growth rate is the dominant eigenvalue.
- Its stable structure and reproductive values are the eigenvectors.
- Its sensitivities are the eigenvalue's derivatives.

The ecology domain's `populations` and the demography domain's `projection` hold the matrix case with exact sensitivities. Missing are the IPM (a kernel discretised by quadrature, with pitfalls of its own), density dependence and environment inside the operator, and readers for COMPADRE and COMADRE.

##### Cited Findings

- **Leslie and Lefkovitch.** Age-classified projection $n(t+1)=An(t)$ has its growth rate solving $1=\sum_x\lambda^{-x}l_xm_x$ (eq. M) [Leslie 1945, Biometrika 33:183–212 [V]](https://doi.org/10.1093/biomet/33.3.183) {mem}. Stages in which individuals may remain are added in [Lefkovitch 1965, Biometrics 21:1 [V]](https://doi.org/10.2307/2528348) {mem}.
- **The IPM.**
  - The model is $n(z',t+1)=\int_L^U[P(z',z)+F(z',z)]n(z,t)\,dz$ with $P = s(z)G(z'\mid z)$ (eq. M), each vital rate a regression on individuals [Easterling, Ellner and Dixon 2000, Ecology 81:694–708 [V]](https://doi.org/10.1890/0012-9658(2000)081[0694:SSSAAN]2.0.CO;2) {mem}.
  - Its general theory is in [Ellner and Rees 2006, Am. Nat. 167:410–428 [V]](https://doi.org/10.1086/499438) {mem}, and varying environments with stochastic growth rates are in [Rees and Ellner 2009, Ecol. Monogr. 79:575–594 [V]](https://doi.org/10.1890/08-1474.1) {mem}.
  - The textbook is [Ellner, Childs and Rees 2016, Springer [V]](https://doi.org/10.1007/978-3-319-28893-2).
- **Implementation hazards** are eviction beyond $[L,U]$, the mesh size needed for λ to converge, the choice of growth distribution, and parameter uncertainty [Merow et al. 2014, Methods Ecol. Evol. 5:99–110 [V]](https://doi.org/10.1111/2041-210X.12146) {mem}.
- **Databases.** COMPADRE (plants) [Salguero-Gómez et al. 2015, J. Ecol. 103:202–218 [V]](https://doi.org/10.1111/1365-2745.12334) and COMADRE (animals) [Salguero-Gómez et al. 2016, J. Anim. Ecol. 85:371–384 [V]](https://doi.org/10.1111/1365-2656.12482) hold matrices with sources and metadata. They are described as open for research and teaching; I found no licence statement [S].
- **Software (licences checked on CRAN).**
  - `popbio`, GPL-3 [Stubben and Milligan 2007, J. Stat. Softw. 22(11) [V]](https://doi.org/10.18637/jss.v022.i11).
  - `popdemo` GPL ≥ 2; `Rage` and `Rcompadre` GPL-3; `ipmr` MIT.
  - `IPMpack` [Metcalf et al. 2013, Methods Ecol. Evol. 4:195–200 [V]](https://doi.org/10.1111/2041-210x.12001) is archived.

##### Inferences

- **Exists.** `domains/ecology/populations/include/ecology/populations/stages.hpp` (on calx `nonnegative`) and the demography domain's Leslie projection share methods and differ only in subject, human or non-human (derived here).
- **Next: the IPM in `populations`.**
  - The kernel is declared from tyche's regressions and discretised by calx's quadrature.
  - Eviction is handled and its mass reported.
  - Convergence of λ in the mesh is reported.
  - The check is the linear-Gaussian kernel with closed-form λ (Ellner, Childs and Rees 2016) {mem}.
- **Density dependence and environment.** $n(t+1)=A(n,\theta_t)n$, with $\theta_t$ a Markov chain or a climate driver, links Section 3 and climate.
- **Data.** A COMPADRE/COMADRE reader gives thousands of real matrices for regression tests against `popbio`. It must keep the data in the cache only until the licence is settled.

##### Gaps

- Short studies confound parameter uncertainty with environmental variation.
- Most matrices come from one site and a few years, and their transfer to cities is untested.


#### 3. Stochastic Population Models Separate Demographic from Environmental Noise, and Their Currency Is the Stochastic Growth Rate and the Distribution of Times to Extinction

##### Takeaway

Chance enters a population in two ways that scale differently:

- **demographic stochasticity**, the independent fates of individuals, gives a variance of the change in N proportional to N;
- **environmental stochasticity**, shared fluctuations in vital rates, gives a variance proportional to N².

In a random environment, a structured population's long-run growth rate is $\log\lambda_s$, which is below the log of the mean matrix's λ. The domain has demographic stochasticity for stage matrices. It lacks environmental stochasticity, $\log\lambda_s$, quasi-extinction probabilities, and the diffusion approximation on which population viability analysis rests.

##### Cited Findings

- **The stochastic growth rate.** $\log\lambda_s = \lim t^{-1}\log\lVert A_t\cdots A_1 n_0\rVert$ governs persistence (eq. M) [Tuljapurkar and Orzack 1980, Theor. Popul. Biol. 18:314–342 [V]](https://doi.org/10.1016/0040-5809(80)90057-x) {mem}. Its small-noise approximation is $\log\lambda_s \approx \log\bar\lambda - \frac{1}{2\bar\lambda^2}\sum S_{ij}S_{kl}\operatorname{Cov}(a_{ij},a_{kl})$ (eq. M) {mem}.
- **Time to extinction.** It grows nearly exponentially with carrying capacity under demographic noise alone, but only as a power under environmental noise [Lande 1993, Am. Nat. 142:911–927 [V]](https://doi.org/10.1086/285580) {mem}. WKB methods give its exponent [Ovaskainen and Meerson 2010, Trends Ecol. Evol. 25:643–652 [V]](https://doi.org/10.1016/j.tree.2010.07.009) {mem}.
- **Count-based viability analysis.** Treating $\log N$ as Brownian motion with drift gives quasi-extinction probabilities in closed form [Dennis, Munholland and Scott 1991, Ecol. Monogr. 61:115–143 [V]](https://doi.org/10.2307/1943004) {mem}.
- **Omitted sources of noise.** Demographic heterogeneity and sex ratio, absent from standard models, made laboratory extinction risk higher than predicted [Melbourne and Hastings 2008, Nature 454:100–103 [V]](https://doi.org/10.1038/nature06922) {mem}.
- **Software.** RAMAS and Vortex, the usual tools, are closed [M].

##### Inferences

- **Where.** $\log\lambda_s$ is a Lyapunov exponent of a random product, so it belongs in kinesis, which already reports finite-time exponents with their error (derived here).
- **Extinction.** Quasi-extinction is computed by simulation (calx streams, nomos Gillespie). Exact birth–death chains are solved with physis's phase-type first passage, and serve as test cases.
- **Order.**
  1. The Dennis diffusion PVA (closed forms).
  2. $\log\lambda_s$ for i.i.d. and Markov environments.
  3. Demographic and environmental noise in one stage simulator.

##### Gaps

- Quasi-extinction intervals from 20–30 years of counts span most of [0, 1] {mem}.
- There is no standard way to choose among noise models, catastrophes and Allee effects.

#### 4. State-Space Models Are Necessary Because a Single Count Series Confounds Observation Error with Process Noise, and Ignoring It Manufactures Density Dependence

##### Takeaway

Almost every population record is an index observed with error. Ignoring the error inflates both the estimated strength of density dependence and the evidence for it.

The remedy is a state-space model, with two parts:

- a latent process (Gompertz, Ricker, a stage matrix, movement);
- an observation model (Poisson, negative binomial, log-normal, binomial detection).

It is fitted by the Kalman filter, by the Laplace approximation with automatic differentiation (TMB), by MCMC, or by particle filtering and iterated filtering. tyche has Gaussian conditioning, Gaussian HMMs and HMC. It has no general state-space module, no particle filter and no Laplace approximation.

##### Cited Findings

- **The GPDD.** In 627 series fitted by Gompertz models with observation error, at least 45% showed density dependence, though often weak. Ignoring observation error made both the magnitude of and the evidence for it strong [Knape and de Valpine 2012, Ecol. Lett. 15:17–23 [V]](https://doi.org/10.1111/j.1461-0248.2011.01702.x) {abs}.
- **Weak regulation.** In ARMA analyses, longer series more often showed weak regulation. Of series with 20 or more points, over 35% had return times above 6 years [Ziebarth, Abbott and Ives 2010, Ecol. Lett. 13:21–31 [V]](https://doi.org/10.1111/j.1461-0248.2009.01393.x) {abs}.
- **The Gompertz state-space model.** $x_{t+1}=a+bx_t+\varepsilon_t$, $y_t=x_t+\eta_t$ (eq. M) is fitted through the Kalman filter, but its two variances are weakly identified in short series [Dennis et al. 2006, Ecol. Monogr. 76:323–341 [V]](https://doi.org/10.1890/0012-9615(2006)76[323:EDDPNA]2.0.CO;2) {mem}. Earlier tests without observation error: [Dennis and Taper 1994, Ecol. Monogr. 64:205–224 [V]](https://doi.org/10.2307/2937041).
- **Nonlinear models** are fitted by integrating the state likelihood [de Valpine and Hastings 2002, Ecol. Monogr. 72:57–76 [V]](https://doi.org/10.1890/0012-9615(2002)072[0057:FPMIPN]2.0.CO;2) {mem}.
- **A guide.** It covers population, movement and capture–recapture models, all four estimators, and the problems of identifiability [Auger-Méthé et al. 2021, Ecol. Monogr. 91:e01470 [V]](https://doi.org/10.1002/ecm.1470) {abs}.
- **Simulation-based fitting.** Iterated filtering needs only simulations of the process [Ionides, Bretó and King 2006, PNAS 103:18438–18443 [V]](https://doi.org/10.1073/pnas.0603181103) {mem}. It is implemented in `pomp`, GPL-3 [King, Nguyen and Ionides 2016, J. Stat. Softw. 69(12) [V]](https://doi.org/10.18637/jss.v069.i12).
- **TMB** (GPL-2) underlies SAM, SPiCT and `sdmTMB` [Kristensen et al. 2016, J. Stat. Softw. 70(5) [V]](https://doi.org/10.18637/jss.v070.i05).
- **The lynx–hare cycle** is read as a delayed nonlinear autoregression of order 2–3 [Stenseth et al. 1997, PNAS 94:5147–5152 [V]](https://doi.org/10.1073/pnas.94.10.5147); [Bjørnstad and Grenfell 2001, Science 293:638–643 [V]](https://doi.org/10.1126/science.1062226) {mem}.

##### Inferences

- **First: a tyche state-space module.** A latent Markov process with any observation density, in discrete or continuous time, and three estimators:
  1. the Kalman filter and smoother for linear-Gaussian models;
  2. a bootstrap particle filter with an unbiased likelihood, and iterated filtering;
  3. the Laplace approximation, which needs reverse-mode differentiation that calx lacks (its Open Decision 4; this survey supplies a concrete user, derived here).
- **Checks.** A linear-Gaussian Gompertz model with white observation error is ARMA(1,1) (eq. M), so the Kalman likelihood must equal the ARMA likelihood. The particle filter must converge to the Kalman value (derived here).
- **kinesis.** Templates in `induction` should take their observation model from tyche, so that fitting a Ricker map to an index is never least squares on the index.

##### Gaps

- Separating process and observation variance needs replicate surveys, a design question for peira.
- The field leans on TMB and Stan, for which the infrastructure has no equivalent.
- The GPDD's heterogeneity makes cross-taxon conclusions depend on how series are screened {mem}.

### Part 4.B. Communities

#### 5. Lotka–Volterra and Consumer–Resource Models Are the Core of Community Dynamics, and Coexistence Theory Gives Them a Decision Procedure

##### Takeaway

Interacting populations are modelled in two ways:

- **phenomenologically**, by generalised Lotka–Volterra, $\dot N_i = N_i(r_i + \sum_j a_{ij}N_j)$;
- **mechanistically**, by consumers depleting resources through saturating functional responses.

Their behaviour is understood: the feasibility and stability of the equilibrium, permanence, the paradox of enrichment, exclusion by $R^*$, and the split of coexistence into niche and fitness differences. All of this is the obvious content of the planned `communities` module. kinesis's catalogue holds only two-species Lotka–Volterra, and nomos's `games` holds the replicator equation, to which n-species Lotka–Volterra is equivalent.

##### Cited Findings

- **Predator and prey.**
  - The Rosenzweig–MacArthur model $\dot N = rN(1-N/K) - aNP/(1+ahN)$, $\dot P = eaNP/(1+ahN) - mP$ is stable when the predator isocline crosses to the right of the prey's hump (eq. M).
  - Enrichment destabilises it into a limit cycle by a Hopf bifurcation [Rosenzweig and MacArthur 1963, Am. Nat. 97:209–223 [V]](https://doi.org/10.1086/282272) {mem}.
- **Competition from shared resources.** Lotka–Volterra competition coefficients follow from consumers sharing resources at fast equilibrium [MacArthur 1970, Theor. Popul. Biol. 1:1–11 [V]](https://doi.org/10.1016/0040-5809(70)90039-0) {mem}.
- **Coexistence theory.**
  - Coexistence is split into stabilising niche differences and equalising fitness differences, with the storage effect and relative nonlinearity as the fluctuation-dependent mechanisms [Chesson 2000, Annu. Rev. Ecol. Syst. 31:343–366 [V]](https://doi.org/10.1146/annurev.ecolsys.31.1.343) {mem}.
  - The theory's assumptions and its calculus of invasion growth rates are reviewed in [Barabás, D'Andrea and Stump 2018, Ecol. Monogr. 88:277–303 [V]](https://doi.org/10.1002/ecm.1302) {mem}.
- **Robustness of coexistence.** The size of the feasibility domain of an interaction matrix measures how robust coexistence is [Saavedra et al. 2017, Ecol. Monogr. 87:470–486 [V]](https://doi.org/10.1002/ecm.1263) {mem}.
- **Higher-order interactions** change predictions of coexistence [Levine et al. 2017, Nature 546:56–64 [V]](https://doi.org/10.1038/nature22898), and stabilise random competitive models [Grilli et al. 2017, Nature 548:210–213 [V]](https://doi.org/10.1038/nature23273) {mem}.
- **The community matrix.** Its inverse predicts responses to press perturbations, but it is hard to estimate from data [Novak et al. 2016, Annu. Rev. Ecol. Evol. Syst. 47:409–432 [V]](https://doi.org/10.1146/annurev-ecolsys-032416-010215) {mem}.
- **Non-feeding interactions** belong in multiplex webs [Kéfi et al. 2012, Ecol. Lett. 15:291–300 [V]](https://doi.org/10.1111/j.1461-0248.2011.01732.x) {mem}.

##### Inferences

- **First content of `communities`.**
  - Generalised Lotka–Volterra: $N^* = -A^{-1}r$, its feasibility, local stability from the eigenvalues of $\operatorname{diag}(N^*)A$, and Volterra–Lyapunov stability. A diagonal $D>0$ with $DA+A^\top D$ negative definite gives global stability (eq. M).
  - The saturated equilibrium as a linear complementarity problem.
  - Holling types I–III and Beddington–DeAngelis responses.
  - $R^*$ (Tilman 1982, [M]).
  - Chesson's invasion growth rates.
- **Reuse.** The Lotka–Volterra–replicator correspondence lets nomos's population-game Lyapunov functions be reused and checked against (derived here).
- **Checks.**
  - The Rosenzweig–MacArthur Hopf point in closed form.
  - The LCP solution against brute-force enumeration of supports for n ≤ 8 (derived here).
- **Fitting.** Interaction coefficients from time series, by sparse discovery in kinesis, need an observation model (Section 4). Otherwise spurious interactions are found.

##### Gaps

- Mapping measured quantities onto model coefficients is the field's main weakness (Novak et al.).
- Coexistence theory remains largely pairwise.

#### 6. Food Webs Have Simple Structural Models and Body-Size-Scaled Dynamic Models, and Both Are Testable

##### Takeaway

Who eats whom is reproduced to first order by one-dimensional ordering models parameterised by richness S and connectance C: the cascade, the niche model and the probabilistic niche model. The dynamics on that structure are bioenergetic consumer–resource models whose rates scale with body mass (Yodzis–Innes; the allometric trophic network, ATN). Both have open implementations and are the natural animal compartment between vegetation, as the basal resource, and fisheries.

##### Cited Findings

- **The niche model.**
  - Each species has a niche value $n_i\sim U(0,1)$ and a range $r_i = xn_i$, with $x\sim\mathrm{Beta}(1,\beta)$ and $\beta = 1/(2C)-1$.
  - Its centre is $c_i\sim U(r_i/2,n_i)$, and it eats every species in $[c_i-r_i/2, c_i+r_i/2]$ (eq. M).
  - With only S and C it reproduced seven empirical webs better than the cascade and random models [Williams and Martinez 2000, Nature 404:180–183 [V]](https://doi.org/10.1038/35004572) {mem}.
- **Alternatives and structure.**
  - Latent-trait generalisations: [Allesina, Alonso and Pascual 2008, Science 320:658–661 [V]](https://doi.org/10.1126/science.1156269). Inference from body-size ratios: [Gravel et al. 2013, Methods Ecol. Evol. 4:1083–1090 [V]](https://doi.org/10.1111/2041-210x.12103).
  - Network properties depend on connectance and size [Dunne, Williams and Martinez 2002, PNAS 99:12917–12922 [V]](https://doi.org/10.1073/pnas.192407699) {mem}.
- **Dynamics scaled by body mass.**
  - Rates scale as $M^{-1/4}$ by metabolic type [Yodzis and Innes 1992, Am. Nat. 139:1151–1175 [V]](https://doi.org/10.1086/285380) {mem}.
  - The ATN model is $\dot B_i = r_iG_iB_i - x_iB_i + \sum_j x_iy_{ij}F_{ij}B_i - \sum_k x_ky_{ki}F_{ki}B_k/e_{ki}$, with a Hill exponent q in $F$ (eq. M). Realistic body-mass ratios increased persistence [Brose, Williams and Martinez 2006, Ecol. Lett. 9:1228–1236 [V]](https://doi.org/10.1111/j.1461-0248.2006.00978.x) {mem}.
  - The ATN reproduced Lake Constance's plankton succession [Boit et al. 2012, Ecol. Lett. 15:594–602 [V]](https://doi.org/10.1111/j.1461-0248.2012.01777.x), and animal diversity raised functioning in dynamic webs [Schneider et al. 2016, Nat. Commun. 7:12718 [V]](https://doi.org/10.1038/ncomms12718) {mem}.
  - Generalised models need only elasticities at equilibrium [Gross et al. 2009, Science 325:747–750 [V]](https://doi.org/10.1126/science.1173536) {mem}.
- **Software and data.**
  - `ATNr`, GPL ≥ 2 [Gauzens et al. 2023, Methods Ecol. Evol. 14:2766–2773 [V]](https://doi.org/10.1111/2041-210x.14212).
  - `EcologicalNetworksDynamics.jl`, AGPL-3 (copyleft over a network).
  - `cheddar`, BSD-2, and `bipartite`, GPL (checked).
  - The mangal network database [Poisot et al. 2016, Ecography 39:384–390 [V]](https://doi.org/10.1111/ecog.00976). A methods review is [Delmas et al. 2019, Biol. Rev. 94:16–36 [V]](https://doi.org/10.1111/brv.12433).

##### Inferences

- **Generators.** The niche and cascade models as generators, with expected connectance C checked by Monte Carlo (derived here). Trophic levels by prey-averaging, a linear system.
- **Dynamics.** ATN as a kinesis declaration generated from a web and body masses, with extinctions as events. Graph algorithms come from morphe.
- **Licence.** AGPL and GPL implementations may produce reference values only; no code may enter an MIT library (derived here).

##### Gaps

- Published webs are aggregated, unevenly resolved and static.
- ATN parameters for endotherms and terrestrial webs are poorly constrained.

#### 7. Random-Matrix Stability Criteria Are Exact Statements About Ensembles, Not About Real Communities, and Mutualistic and Trophic Architectures Push in Opposite Directions

##### Takeaway

- **May's criterion.** A random community matrix is stable almost surely only if $\sigma\sqrt{SC}<d$.
- **The elliptic law** (Allesina and Tang) adds correlated pairs: predator–prey pairs stabilise, while competition and mutualism destabilise.
- **The cavity method** gives exact phase diagrams of coexistence in random Lotka–Volterra systems.

Real networks are not random. Nested mutualistic and compartmentalised trophic architectures are each associated with stability in their own model families. These results are exact, which makes them ideal checks, but they say little about a particular place.

##### Cited Findings

- **May's criterion** for random community matrices: [May 1972, Nature 238:413–414 [V]](https://doi.org/10.1038/238413a0) {mem}.
- **The elliptic law.** With pair correlation ρ, eigenvalues fill an ellipse with semi-axes $\sigma\sqrt{SC}(1\pm\rho)$ (eq. M) [Allesina and Tang 2012, Nature 483:205–208 [V]](https://doi.org/10.1038/nature10832) {mem}.
- **Random Lotka–Volterra assemblages.**
  - The cavity method, with multiple attractors at strong interaction: [Bunin 2017, Phys. Rev. E 95:042414 [V]](https://doi.org/10.1103/PhysRevE.95.042414) {mem}.
  - About half the species of a random competitive pool coexist, independently of pool size [Serván et al. 2018, Nat. Ecol. Evol. 2:1237–1242 [V]](https://doi.org/10.1038/s41559-018-0603-6) {mem}.
  - Generic assembly patterns: [Barbier et al. 2018, PNAS 115:2156–2161 [V]](https://doi.org/10.1073/pnas.1710352115).
- **Mutualistic networks.**
  - Plant–animal mutualistic networks are nested [Bascompte et al. 2003, PNAS 100:9383–9387 [V]](https://doi.org/10.1073/pnas.1633576100). Nestedness reduces effective competition and raises coexistence [Bastolla et al. 2009, Nature 458:1018–1020 [V]](https://doi.org/10.1038/nature07950) {mem}.
  - The architectures that favour stability differ between trophic networks (compartmented, weakly connected) and mutualistic ones (nested, connected) [Thébault and Fontaine 2010, Science 329:853–856 [V]](https://doi.org/10.1126/science.1188321) {abs}.
  - Structural stability is maximised at intermediate nestedness [Rohr, Saavedra and Bascompte 2014, Science 345:1253497 [V]](https://doi.org/10.1126/science.1253497) {mem}.

##### Inferences

- **Checks.** Sampled spectra against May's and Allesina–Tang's limits (derived here: for S = 500, C = 0.2, the rightmost eigenvalue lies within a few per cent of $\sigma\sqrt{SC}(1+\rho)-d$).
- **Prerequisite.** A general non-symmetric eigensolver (Hessenberg QR) in calx, also needed by kinesis's `transitions`. Whether one already exists in kinesis or physis must be checked (derived here).
- **Mutualistic models in `communities`.** Bastolla's mutualistic Lotka–Volterra model, NODF, and structural stability as a cone volume. Pollination as a service is separate (Section 21).

##### Gaps

- Real community matrices have structure (body size, trophic order) that changes the spectrum, and few are measured.
- Feasibility is as restrictive as stability and is often ignored.

#### 8. Community Assembly Is Described by Four Processes, but Its Operational Models Are Still Few

##### Takeaway

Communities are assembled by selection (niche differences, environmental filtering), drift, dispersal and speciation, with historical contingency through priority effects. Mechanistic assembly models are sequential invasions into Lotka–Volterra or consumer–resource systems, whose end states can be computed. The statistical side (trait-based filtering inferred from co-occurrence) is fragile. For the infrastructure, assembly is a simulation over the `communities` module plus a species pool from the distribution models, with outcomes that depend on order (which the allocation domain's machinery for orders of grants already treats in another setting).

##### Cited Findings

- Vellend's synthesis reduces community ecology to four processes: selection, drift, speciation and dispersal [Vellend 2010, Q. Rev. Biol. 85:183–206 [V]](https://doi.org/10.1086/652373) {mem}.
- Sequential invasion of Lotka–Volterra communities reaches end states that are permanent but not necessarily reachable by every order of invasion; some end states require species that later go extinct (the "Humpty Dumpty" effect) [Law and Morton 1996, Ecology 77:762–775 [V]](https://doi.org/10.2307/2265500) {mem}.
- Historical contingency (priority effects) depends on the species pool, niche pre-emption and niche modification [Fukami 2015, Annu. Rev. Ecol. Evol. Syst. 46:1–23 [V]](https://doi.org/10.1146/annurev-ecolsys-110411-160340) {mem}.
- "Environmental filtering" inferred from trait patterns in co-occurrence data cannot be separated from competitive exclusion without demographic data; the term is misused [Kraft et al. 2015, Funct. Ecol. 29:592–599 [V]](https://doi.org/10.1111/1365-2435.12345) {mem}.

##### Inferences

- An assembly simulator over generalised Lotka–Volterra: invade, integrate to the saturated equilibrium (or solve the LCP of Section 5 directly), remove species below threshold, repeat; record the order. Assembly end states versus order is a question of words over an alphabet with an independence relation (morphe's decision 0021 on traces) when two invasions commute (derived here: whether invasions commute is decidable for LV by checking whether the saturated equilibria coincide). This is research, not first priority.
- For cities, the relevant "assembly" is which species of a regional pool can establish in a designed habitat; that needs the species pool from distributions (Section 13), traits, and dispersal through connectivity (Sections 9 and 21).

##### Gaps

- Few assembly models are validated against observed assembly sequences (restorations, new ponds, green roofs).
- Trait-based assembly rules lack demographic grounding (Kraft et al. 2015).

### Part 4.C. Space, Individuals and Movement

#### 9. Metapopulation Models Turn a Patch Network into a Leading Eigenvalue, Which Is What the Domain's Connectivity Indices Approximate Without Dynamics

##### Takeaway

A metapopulation is a set of local populations linked by dispersal, each going extinct and being recolonised. Levins's model gives the equilibrium fraction of occupied patches, $p^* = 1 - e/c$. Hanski's incidence function model makes extinction depend on patch area and colonisation on connectivity, and is fitted to one or a few snapshots of occupancy. The metapopulation capacity $\lambda_M$, the leading eigenvalue of a landscape matrix, says whether a network can sustain a species at all. The ecology domain's `connectivity` module computes the probability of connectivity and circuit-theoretic resistances, static indices without extinction–colonisation dynamics; metapopulation capacity is the dynamic counterpart and costs one eigenvalue.

##### Cited Findings

- Levins's model, $\dot p = c\,p(1-p) - e\,p$ (eq. M), has the equilibrium $p^* = 1 - e/c$ and persists only if $c > e$ [Levins 1969, Bull. Entomol. Soc. Am. 15:237–240 [V]](https://doi.org/10.1093/besa/15.3.237) {mem}.
- The incidence function model gives each patch a stationary occupancy probability $J_i = C_i / (C_i + E_i - C_i E_i)$ with extinction $E_i = \min(1, e/A_i^x)$ and colonisation $C_i = S_i^2 / (S_i^2 + y^2)$, connectivity $S_i = \sum_{j \ne i} p_j e^{-\alpha d_{ij}} A_j^b$ (eq. M), and is fitted by logistic-type regression on a snapshot of occupancy [Hanski 1994, J. Anim. Ecol. 63:151 [V]](https://doi.org/10.2307/5591) {mem}. A synthesis of metapopulation dynamics in fragmented landscapes, centred on the Glanville fritillary of Åland, is [Hanski 1998, Nature 396:41–49 [V]](https://doi.org/10.1038/23876) {mem}.
- The metapopulation capacity of a landscape is the leading eigenvalue $\lambda_M$ of $M_{ij} = e^{-\alpha d_{ij}} A_i A_j$ ($i \ne j$, $M_{ii} = 0$; eq. M); a species persists if $\lambda_M > e/c$, and patches can be ranked by their contribution to $\lambda_M$ [Hanski and Ovaskainen 2000, Nature 404:755–758 [V]](https://doi.org/10.1038/35008063) {mem}; the global and local theory is in [Ovaskainen and Hanski 2001, Theor. Popul. Biol. 60:281–302 [V]](https://doi.org/10.1006/tpbi.2001.1548) {mem}.

##### Inferences

- **Cheap and first.** `connectivity` already builds a patch network with distances (Euclidean, least-cost by morphe's Dijkstra, or circuit resistance by physis). Metapopulation capacity is the Perron root of a non-negative symmetric matrix (calx's `nonnegative.hpp` gives it and its eigenvector, so each patch's contribution $\lambda_M$'s sensitivity $v_i^2$ follows). Levins's model and the stochastic patch occupancy model (a Markov chain on $\{0,1\}^n$ with exact stationary law for small $n$ and simulation for large) go in a new module or in `populations`; derived here: a module `metapopulations` within ecology, because it is neither a single population nor a community.
- **Fitting.** The IFM's parameters from occupancy snapshots must account for imperfect detection: peira's single-season occupancy is there; dynamic (multi-season) occupancy with colonisation and extinction (MacKenzie et al. 2003; Section 14) is the missing link and belongs in peira.
- **Urban relevance.** For green-space networks in a city, $\lambda_M$ and each patch's share of it give a defensible "which park matters" ranking that complements the probability of connectivity (derived here).

##### Gaps

- Classic metapopulation theory assumes a binary patch–matrix landscape; real urban landscapes are gradients of quality, for which spatially continuous models or resistance surfaces are better.
- IFM parameters estimated from one snapshot assume stationarity, which a changing city violates.

#### 10. Spread and Invasion Speed Have Exact Answers for Reaction–Diffusion and Integrodifference Equations, and Fat-Tailed Kernels Make Spread Accelerate

##### Takeaway

The speed at which a population spreads is, for the Fisher–KPP equation, $c^* = 2\sqrt{rD}$; for an integrodifference equation $n_{t+1}(x) = \int k(x - y) f(n_t(y))\,dy$ with a thin-tailed kernel, $c^* = \min_{s>0} s^{-1}\ln[R_0 M(s)]$, where $M$ is the kernel's moment-generating function; for kernels without one (fat tails), there is no constant speed and spread accelerates. Stage structure and Allee effects modify these formulas in known ways. kinesis's `balance` already runs Fisher's front on a strip and checks its speed against $2\sqrt{rD}$ less Bramson's delay. What is missing is the integrodifference equation, with kernels fitted to dispersal data, and the stage-structured invasion speed.

##### Cited Findings

- Fisher posed $\partial_t u = D\partial_{xx} u + r u(1-u)$ (eq. M) for the spread of an advantageous gene and found the minimal travelling-wave speed $2\sqrt{rD}$ [Fisher 1937, Ann. Eugen. 7:355–369 [V]](https://doi.org/10.1111/j.1469-1809.1937.tb02153.x) {mem}. Skellam applied diffusion with exponential growth to the spread of the muskrat in Europe, the square root of the invaded area growing linearly in time [Skellam 1951, Biometrika 38:196–218 [V]](https://doi.org/10.1093/biomet/38.1-2.196) {mem}.
- Weinberger proved the existence of asymptotic spreading speeds for a broad class of discrete-time growth–dispersal models [Weinberger 1982, SIAM J. Math. Anal. 13:353–396 [V]](https://doi.org/10.1137/0513028) {mem}; Kot and Schaffer introduced integrodifference equations to ecology [Kot and Schaffer 1986, Math. Biosci. 80:109–136 [V]](https://doi.org/10.1016/0025-5564(86)90069-6) {mem}.
- Dispersal kernels fitted to data are often fat-tailed; with such kernels integrodifference equations give accelerating invasions rather than constant-speed waves [Kot, Lewis and van den Driessche 1996, Ecology 77:2027–2042 [V]](https://doi.org/10.2307/2265698) {mem}. Rare long-distance dispersal explains the rapid post-glacial migration of trees (Reid's paradox) [Clark 1998, Am. Nat. 152:204–224 [V]](https://doi.org/10.1086/286162) {mem}.
- For a stage-structured population with stage-specific kernels, the invasion speed is $c^* = \min_s s^{-1}\ln\rho(H(s))$ with $H(s)$ the matrix of projection entries times the kernels' moment-generating functions (eq. M), and its sensitivity to each vital rate and dispersal parameter follows from eigenvector sensitivities [Neubert and Caswell 2000, Ecology 81:1613 [V]](https://doi.org/10.1890/0012-9658(2000)081[1613:DADCAS]2.0.CO;2) {mem}.
- Allee dynamics slow invasions and can stop them (pushed rather than pulled fronts) [Lewis and Kareiva 1993, Theor. Popul. Biol. 43:141–158 [V]](https://doi.org/10.1006/tpbi.1993.1007); [Taylor and Hastings 2005, Ecol. Lett. 8:895–908 [V]](https://doi.org/10.1111/j.1461-0248.2005.00787.x) {mem}.
- Persistence in a habitat patch of finite size under an integrodifference model requires the dominant eigenvalue of the kernel operator restricted to the patch to exceed one; there is a critical patch size [Van Kirk and Lewis 1997, Bull. Math. Biol. 59:107–137 [V]](https://doi.org/10.1007/bf02459473) {mem}.
- Reviews: [Hastings et al. 2005, Ecol. Lett. 8:91–101 [V]](https://doi.org/10.1111/j.1461-0248.2004.00687.x); seed dispersal kernels [Nathan and Muller-Landau 2000, Trends Ecol. Evol. 15:278–285 [V]](https://doi.org/10.1016/s0169-5347(00)01874-7).
- Spreading can evolve: cane toads at the invasion front of Australia have longer legs and move faster, accelerating the invasion [Phillips et al. 2006, Nature 439:803 [V]](https://doi.org/10.1038/439803a) {mem}.

##### Inferences

- **kinesis or ecology.** Integrodifference equations are general (they name no species): a module in kinesis beside `balance` (derived here), computing a step by FFT convolution on a grid (calx has the FFT) or by direct summation on a graph of cells, with a library of kernels (Gaussian, Laplace, exponential-power, Student-t, 2Dt, and fat-tailed ones) and their moment-generating functions; the speed formula as a one-dimensional minimisation (calx's Brent). The ecology domain then supplies kernels fitted to dispersal data and the stage-structured speed of Neubert and Caswell, which reuses `populations`' sensitivities.
- **Checks.** For a Gaussian kernel of variance $\sigma^2$ and linear growth $R_0$, $c^* = \sigma\sqrt{2\ln R_0}$ (eq. M); for a Laplace kernel the formula is transcendental but solvable; simulated fronts on a long 1-D grid must converge to these speeds (derived here). The critical patch size for a Laplace kernel has a closed form (Van Kirk and Lewis) {mem}.
- **Spread in a city** needs the integrodifference equation on a graph of cells with resistance, the carrier kinesis's `balance` already uses (derived here).

##### Gaps

- Long-distance dispersal is rarely measured; kernels' tails are extrapolated, and they decide the predicted speed.
- Human-mediated dispersal (roads, trade) dominates many invasions and is not a kernel on distance.

#### 11. Individual-Based Models Are Documented by a Protocol, Calibrated by Patterns, and Implemented Mostly in Interpreted Platforms

##### Takeaway

Individual-based (agent-based) models represent organisms with their own states and rules, so that population patterns emerge from individual behaviour, physiology and space. The field has settled on a documentation standard (the ODD protocol, revised twice), a modelling strategy (pattern-oriented modelling: a model must reproduce several patterns at once), a documentation of testing (TRACE), and calibration by simulation-based inference. Implementations are mostly NetLogo (GPL-2), with a long tail of Java (Repast, MASON), Python (Mesa, Apache-2.0) and bespoke C++. inSTREAM, a model of stream trout driven by flow and temperature, is the standard example of an IBM used to set environmental flows. nomos's `agents` already provides agent-based simulation in stated schedules with reproducible draws by identity; it is the right foundation for ecological IBMs, which then need habitats on grids and physiological energy budgets.

##### Cited Findings

- The ODD protocol (Overview, Design concepts, Details) standardises the description of individual- and agent-based models [Grimm et al. 2006, Ecol. Model. 198:115–126 [V]](https://doi.org/10.1016/j.ecolmodel.2006.04.023) {mem}; its second update extends it to other simulation models and adds guidance [Grimm et al. 2020, JASSS 23(2):7 [V]](https://doi.org/10.18564/jasss.4259) {mem}.
- Pattern-oriented modelling uses multiple patterns observed at different scales to choose model structure and parameters [Grimm et al. 2005, Science 310:987 [V]](https://doi.org/10.1126/science.1116681) {mem}; TRACE documents a model's development, testing and analysis for decision support [Grimm et al. 2014, Ecol. Model. 280:129–139 [V]](https://doi.org/10.1016/j.ecolmodel.2014.01.018) {mem}.
- Stochastic simulation models can be fitted by approximate Bayesian computation, synthetic likelihood or emulators; a review gives the theory and ecological applications [Hartig et al. 2011, Ecol. Lett. 14:816–827 [V]](https://doi.org/10.1111/j.1461-0248.2011.01640.x) {mem}.
- Individual-based models in ecology after four decades: their strengths (local interactions, variation among individuals, adaptive behaviour) and the problem of generality [DeAngelis and Grimm 2014, F1000Prime Rep. 6:39 [V]](https://doi.org/10.12703/P6-39) {mem}.
- inSTREAM 7 simulates trout individuals in a stream with daily flow and temperature, habitat cells from hydraulic models, feeding and predation risk, and is used to assess instream flow management [Railsback, Ayllón and Harvey 2021, River Res. Appl. 37:1294–1302 [V]](https://doi.org/10.1002/rra.3845) {mem}; an earlier version is a U.S. Forest Service technical report [Railsback et al. 2009, PSW-GTR-218 [V]](https://doi.org/10.2737/psw-gtr-218). Its habitat-selection rules (maximising expected fitness over a horizon) were tested against observed patterns [Railsback and Harvey 2002, Ecology 83:1817 [M]] {mem}. inSTREAM's licence: [M] (distributed freely as a NetLogo model; I did not verify a licence text).
- Platforms: NetLogo, GPL-2 (repository licence file read: GNU GPL version 2); Mesa (Python), Apache-2.0 (licence file read); RangeShifter, a platform for eco-evolutionary range dynamics with individual dispersal, GPL-3 for its R package (licence file read) [Bocedi et al. 2014, Methods Ecol. Evol. 5:388 [M]] {mem}.

##### Inferences

- **The base is nomos's `agents`.** It already provides schedules, Gillespie simulation, event logs, spaces and keyed draws.
  - The ecology domain declares organisms (position, mass, stage, reserve), their rules (movement by the step-selection kernel of Section 12) and habitat fields (physis `fields`).
  - Individual energy budgets (DEB, Kooijman 2010, [M]) go to physiology when that domain is founded (derived here).
- **Documentation as data.** ODD's elements become fields of each IBM's declaration, checked for completeness (derived here).
- **Calibration.** heuresis (evolution strategies, surrogates with conformal intervals) and tyche (adaptive Metropolis) supply simulation-based inference; synthetic likelihood (Wood 2010) and ABC are missing as named methods and belong in tyche (derived here).
- **inSTREAM as a later target.** A trout IBM on civil engineering's hydraulics suits river restoration in cities.

##### Gaps

- IBMs are rarely validated out of sample; pattern-oriented calibration can overfit the patterns chosen.
- Few IBMs report seeds and platform versions.
- I did not verify Railsback and Harvey 2002, Bocedi et al. 2014 or Kooijman's DEB book through Crossref.

#### 12. Movement Ecology Has Converged on Four Model Families, Each with a Mature Open Implementation in R and None in the Infrastructure

##### Takeaway

Animal tracks are analysed by (i) step-selection functions, which estimate habitat selection and movement jointly by conditional logistic regression on observed versus available steps; (ii) hidden Markov models of behavioural states with step-length and turning-angle distributions; (iii) Brownian bridges for the utilisation distribution between fixes; and (iv) continuous-time stochastic processes (Ornstein–Uhlenbeck with velocity, OUF) fitted by the Kalman filter, giving autocorrelated kernel density estimates of home ranges that correct a large negative bias of classical estimators. All four have mature R packages under GPL. The infrastructure has the pieces underneath (nomos's conditional logit, tyche's Gaussian HMMs and Gaussian conditioning, kinesis's OU process and its `prisms` of possible paths under a speed bound) but no movement module; the ecology domain plans one under `behaviour`.

##### Cited Findings

- Movement ecology's paradigm frames movement as the product of internal state, motion capacity, navigation capacity and external factors [Nathan et al. 2008, PNAS 105:19052 [V]](https://doi.org/10.1073/pnas.0800375105) {mem}; tracking makes animals sensors of the planet [Kays et al. 2015, Science 348:aaa2478 [V]](https://doi.org/10.1126/science.aaa2478) {mem}.
- Step-selection functions compare each observed step to random steps from the same start, $f(x_t \mid x_{t-1}) \propto \phi(\ell, \theta)\exp[\beta^\top w(x_t)]$ (eq. M), fitted by conditional logistic regression; the elk–wolf study in Yellowstone introduced them [Fortin et al. 2005, Ecology 86:1320–1330 [V]](https://doi.org/10.1890/04-0953) {mem}. A review of applications is [Thurfjell, Ciuti and Boyce 2014, Mov. Ecol. 2:4 [V]](https://doi.org/10.1186/2051-3933-2-4) {mem}. Integrated step selection analysis estimates the movement kernel's parameters (step length and turning angle) jointly with selection by including their sufficient statistics as covariates [Avgar et al. 2016, Methods Ecol. Evol. 7:619–630 [V]](https://doi.org/10.1111/2041-210X.12528) {mem}; a guide to interpreting the parameters is [Fieberg et al. 2021, J. Anim. Ecol. 90:1027–1043 [V]](https://doi.org/10.1111/1365-2656.13441) {mem}. Software: `amt` (GPL-3, checked) [Signer, Fieberg and Avgar 2019, Ecol. Evol. 9:880–890 [V]](https://doi.org/10.1002/ece3.4823).
- Hidden Markov and state-space models of movement: mixtures of random walks for behavioural states [Morales et al. 2004, Ecology 85:2436 [V]](https://doi.org/10.1890/03-0269); state-space models with location error [Jonsen, Flemming and Myers 2005, Ecology 86:2874–2880 [V]](https://doi.org/10.1890/04-1852); a review [Patterson et al. 2008, Trends Ecol. Evol. 23:87–94 [V]](https://doi.org/10.1016/j.tree.2007.10.009); HMMs with covariates on transition probabilities, random effects and model checking by pseudo-residuals [Langrock et al. 2012, Ecology 93:2336 [V]](https://doi.org/10.1890/11-2241.1) {mem}. Software: `moveHMM` (gamma step lengths, von Mises turning angles; GPL-3, checked) [Michelot, Langrock and Patterson 2016, Methods Ecol. Evol. 7:1308–1315 [V]](https://doi.org/10.1111/2041-210X.12578); `momentuHMM` (multivariate, with location error by multiple imputation; GPL-3, checked) [McClintock and Michelot 2018, Methods Ecol. Evol. 9:1518–1530 [V]](https://doi.org/10.1111/2041-210X.12995).
- The Brownian bridge movement model estimates the utilisation distribution between successive fixes with variance $\sigma_m^2 t(T-t)/T$ plus location error (eq. M) [Horne et al. 2007, Ecology 88:2354–2363 [V]](https://doi.org/10.1890/06-0957.1) {mem}; the dynamic version lets $\sigma_m^2$ vary along the track [Kranstauber et al. 2012, J. Anim. Ecol. 81:738 [V]](https://doi.org/10.1111/j.1365-2656.2012.01955.x) {mem}.
- Continuous-time models: a correlated random walk in continuous time fitted by the Kalman filter, handling irregular fixes [Johnson et al. 2008, Ecology 89:1208–1215 [V]](https://doi.org/10.1890/07-1032.1) {mem} (`crawl`, CC0, checked); the semivariance (variogram) approach to choosing among Brownian, OU and OUF processes [Fleming et al. 2014, Am. Nat. 183:E154 [V]](https://doi.org/10.1086/675504) {mem}; the autocorrelated kernel density estimator [Fleming et al. 2015, Ecology 96:1182 [V]](https://doi.org/10.1890/14-2010.1) {mem}; `ctmm` (GPL-3, checked) [Calabrese, Fleming and Gurarie 2016, Methods Ecol. Evol. 7:1124–1132 [V]](https://doi.org/10.1111/2041-210X.12559).
- On 369 GPS-tracked individuals of 27 species, AKDE's 95% home ranges were on average twice as large as conventional IID-based estimates, and the conventional estimates' negative bias grew as the effective sample size fell [Noonan et al. 2019, Ecol. Monogr. 89:e01344 [V]](https://doi.org/10.1002/ecm.1344) {abs}.
- Mammals' movements in areas of high human footprint were on average one half to one third of those in low-footprint areas [Tucker et al. 2018, Science 359:466 [V]](https://doi.org/10.1126/science.aam9712) {mem}; human disturbance increased mammals' nocturnality across 62 species [Gaynor et al. 2018, Science 360:1232–1235 [V]](https://doi.org/10.1126/science.aar7121) {mem}.
- Movebank stores and shares animal tracking data under study-specific terms [Kays et al. 2022, Methods Ecol. Evol. 13:419 [V]](https://doi.org/10.1111/2041-210X.13767) {mem}; `move2` reads it (GPL ≥ 3, checked).

##### Inferences

- **Order.** Each family maps onto a foundation:
  1. SSF is nomos's conditional logit. Ecology adds only the sampling of available steps and the resulting resistance surface for `connectivity` (Section 21).
  2. HMMs need tyche's `hidden_markov.hpp` generalised from Gaussian emissions to gamma, Weibull, von Mises and binomial emissions, covariate-dependent transitions and pseudo-residuals, through an emission-family interface (derived here).
  3. Brownian bridges are Gaussian densities summed on a grid (ecology).
  4. OU and OUF processes need exact discretisation at irregular times, the Kalman likelihood and AKDE (tyche).

  (1) and (2) come first, then (4), which supplies the home ranges that urban wildlife planning asks for.
- **kinesis's `prisms`** (paths under a speed bound) are a deterministic counterpart of the Brownian bridge, useful for gaps in tracks (derived here).
- **Data.** A Movebank reader respecting each study's licence, and synthetic tracks with known parameters.

##### Gaps

- SSF results depend on the sampling interval; parameters are not comparable across intervals or species without care (Fieberg et al. 2021) {mem}.
- Behavioural states from HMMs are statistical, not behaviours; their number is chosen by criteria that overfit with large data.
- Movement models for urban animals face GPS error in street canyons and sparse fixes; few studies quantify it.

### Part 4.D. Distributions and Biodiversity

#### 13. A Presence-Only Species Distribution Model Is an Inhomogeneous Poisson Process, Which Identifies Relative Intensity Only and Fails Where Sampling Is Biased

##### Takeaway

The many species distribution models (SDMs) used in ecology reduce to a few statistical forms. Presence–absence data go to a GLM, GAM or boosted trees. Presence-only data go to an inhomogeneous Poisson point process (IPP) with log-intensity $\log\lambda(x) = \alpha + \beta^\top z(x)$ (eq. M). MaxEnt is that IPP up to the intercept, so presence-only data identify the relative intensity and not prevalence. Sampling bias in the records is then indistinguishable from habitat preference unless it is modelled. Evaluation must use spatially blocked folds and must state where the model extrapolates. tyche's `spatial/prediction.hpp` already does both for linear models: blocked cross-validation, conformal intervals and Meyer and Pebesma's area of applicability. The infrastructure therefore lacks the point-process likelihood and the ecology module `distributions`, not the discipline of evaluation.

##### Cited Findings

- **MaxEnt.**
  - MaxEnt estimates a species' distribution as the maximum-entropy density over the study region subject to matching feature means at presences [Phillips, Anderson and Schapire 2006, Ecol. Model. 190:231–259 [V]](https://doi.org/10.1016/j.ecolmodel.2005.03.026) {mem}.
  - Its statistical explanation for ecologists is [Elith et al. 2011, Divers. Distrib. 17:43–57 [V]](https://doi.org/10.1111/j.1472-4642.2010.00725.x) {mem}, and a practical guide is [Merow, Smith and Silander 2013, Ecography 36:1058–1069 [V]](https://doi.org/10.1111/j.1600-0587.2013.07872.x) {mem}.
  - The Java source was released under MIT [Phillips et al. 2017, Ecography 40:887–893 [V]](https://doi.org/10.1111/ecog.03049) (repository `mrmaxent/Maxent`, licence file read: MIT). Its R reimplementation `maxnet` is MIT (CRAN, checked).
- **Equivalence with point processes.**
  - Poisson point process models solve the "pseudo-absence problem" for presence-only data [Warton and Shepherd 2010, Ann. Appl. Stat. 4:1383–1402 [V]](https://doi.org/10.1214/10-AOAS331) {mem}.
  - MAXENT is equivalent to Poisson regression except for a scale-dependent intercept [Renner and Warton 2013, Biometrics 69:274–281 [V]](https://doi.org/10.1111/j.1541-0420.2012.01824.x) {abs}.
  - IPP and MaxEnt give the same density, and presence-only data identify only relative intensity [Fithian and Hastie 2013, Ann. Appl. Stat. 7:1917–1939 [V]](https://doi.org/10.1214/13-AOAS667) {abs}.
- **Sampling bias.**
  - Records are biased toward accessible and well-surveyed places. Target-group background data approximate the bias [Phillips et al. 2009, Ecol. Appl. 19:181–197 [V]](https://doi.org/10.1890/07-2153.1) {mem}.
  - Pooling survey and collection data for many species corrects the bias [Fithian et al. 2015, Methods Ecol. Evol. 6:424–438 [V]](https://doi.org/10.1111/2041-210X.12242) {mem}.
- **Comparisons of methods.**
  - In 16 methods over 226 species in 6 regions, fitted to presence-only data and evaluated on independent presence–absence data, the novel methods (boosted trees, MaxEnt) consistently outperformed established ones [Elith et al. 2006, Ecography 29:129–151 [V]](https://doi.org/10.1111/j.2006.0906-7590.04596.x) {abs}.
  - Across 33 variants of 15 SDMs, the most precise predictions were often poorly calibrated, and no method performed well for every task [Norberg et al. 2019, Ecol. Monogr. 89:e01370 [V]](https://doi.org/10.1002/ecm.1370) {abs}.
  - Reviews: [Guisan and Thuiller 2005, Ecol. Lett. 8:993–1009 [V]](https://doi.org/10.1111/j.1461-0248.2005.00792.x); [Elith and Leathwick 2009, Annu. Rev. Ecol. Evol. Syst. 40:677–697 [V]](https://doi.org/10.1146/annurev.ecolsys.110308.120159).
- **Evaluation and reporting.**
  - Random folds on spatially, temporally or phylogenetically structured data overstate skill; blocked cross-validation is needed [Roberts et al. 2017, Ecography 40:913–929 [V]](https://doi.org/10.1111/ecog.02881) {mem}. The `blockCV` package implements it [Valavi et al. 2019, Methods Ecol. Evol. 10:225–232 [V]](https://doi.org/10.1111/2041-210X.13107).
  - The area of applicability marks where the predictors are unlike the training data [Meyer and Pebesma 2021, Methods Ecol. Evol. 12:1620–1633 [V]](https://doi.org/10.1111/2041-210X.13650) {mem}.
  - The ODMAP protocol standardises reporting [Zurell et al. 2020, Ecography 43:1261–1277 [V]](https://doi.org/10.1111/ecog.04960) {mem}.
- **Correlative versus process-based models.**
  - Under climate change, process-based range models beat purely correlative SDMs in a virtual-species benchmark, with no clear winner among them [Zurell et al. 2016, Glob. Change Biol. 22:2651–2664 [V]](https://doi.org/10.1111/gcb.13251) {abs}.
  - Process-explicit models are matched to applications in [Briscoe et al. 2019, Ecol. Lett. 22:1940–1956 [V]](https://doi.org/10.1111/ele.13348).
  - The coupling of SDMs to stochastic population models is shown in [Keith et al. 2008, Biol. Lett. 4:560–563 [V]](https://doi.org/10.1098/rsbl.2008.0049) and [Pagel and Schurr 2012, Glob. Ecol. Biogeogr. 21:293–304 [V]](https://doi.org/10.1111/j.1466-8238.2011.00663.x).
- **Software (licences checked on CRAN).** `dismo`, `ENMeval` and `biomod2` are GPL; `spatstat`, `mgcv` and `inlabru` are GPL ≥ 2; `sdmTMB` is GPL-3. Only `maxnet` is permissive.

##### Inferences

- **First: an IPP likelihood in tyche.** Fit it with Berman–Turner quadrature, which turns the likelihood into a weighted Poisson GLM (Berman and Turner 1992, [M]); tyche's GLMs already provide the solver. Add a lasso path, the form of MaxEnt's regularisation, using tyche's penalised regression. Place it in `tyche/spatial` beside `point_patterns.hpp` (derived here).
- **Then: an ecology module `distributions`.**
  - It declares MaxEnt's feature classes (linear, quadratic, product, hinge, threshold) as transforms of covariates.
  - It handles bias by a covariate for observer effort, fixed at a reference value when predicting.
  - It reuses `tyche/spatial/prediction.hpp`'s blocked cross-validation, conformal intervals and area of applicability. That module is linear; derived here, its three questions should be generalised to any predictor through an interface ("fit on these units, predict at those").
- **Inputs from elsewhere.** Covariates come from the climate and geography domains as physis fields. Occurrence records come from GBIF through the data library, filtered by licence (the section "Test Cases and Small Records").
- **Checks.** A MaxEnt fit with linear features must equal the IPP up to the intercept (Renner and Warton 2013).

##### Gaps

- SDMs are correlative: they confound niche, dispersal limitation and biotic interactions, and they extrapolate badly to novel climates.
- Calibration and uncertainty are rarely reported. Predictions with high discrimination (AUC) can be wrong in absolute terms (Norberg et al. 2019).
- I did not verify Berman and Turner 1992 through Crossref.

#### 14. Occupancy, Joint and Integrated Distribution Models Handle Imperfect Detection, Co-Occurrence and Several Data Types, and peira Holds Only the Single-Season Core

##### Takeaway

Three extensions of the SDM matter in practice:

- **Occupancy models** separate occurrence from detection by repeated visits, and their dynamic form adds colonisation and extinction between seasons.
- **Joint SDMs** model many species at once with latent factors for residual co-occurrence. HMSC adds traits and phylogeny.
- **Integrated SDMs** share one latent intensity between presence-only, presence–absence and count data, each with its own observation model.

peira's `detection` already holds single-season occupancy, the N-mixture model, closed capture–recapture and distance sampling, each written as Horvitz–Thompson with an estimated inclusion probability. Missing are dynamic occupancy, multi-species and spatial occupancy, open capture–recapture (Cormack–Jolly–Seber, spatial capture–recapture) and the joint and integrated likelihoods.

##### Cited Findings

- **Occupancy models.**
  - Single-season occupancy: occupancy ψ and detection p are estimated from repeated visits [MacKenzie et al. 2002, Ecology 83:2248–2255 [V]](https://doi.org/10.1890/0012-9658(2002)083[2248:ESORWD]2.0.CO;2) {mem}.
  - Dynamic occupancy adds colonisation γ and extinction ε, ψ_{t+1} = ψ_t(1−ε) + (1−ψ_t)γ (eq. M) [MacKenzie et al. 2003, Ecology 84:2200–2207 [V]](https://doi.org/10.1890/02-3090) {mem}.
  - Range dynamics can be mapped with dynamic occupancy models [Kéry, Guillera-Arroita and Lahoz-Monfort 2013, J. Biogeogr. 40:1463–1474 [V]](https://doi.org/10.1111/jbi.12087) {mem}.
- **N-mixture models and software.**
  - N-mixture models estimate abundance from spatially replicated counts [Royle 2004, Biometrics 60:108–115 [V]](https://doi.org/10.1111/j.0006-341X.2004.00142.x) {mem}.
  - `unmarked` fits these hierarchical models, GPL ≥ 3 [Fiske and Chandler 2011, J. Stat. Softw. 43(10) [V]](https://doi.org/10.18637/jss.v043.i10).
  - `spOccupancy` adds single-species, multi-species and integrated spatial occupancy with Gaussian processes, GPL ≥ 3 [Doser et al. 2022, Methods Ecol. Evol. 13:1670–1678 [V]](https://doi.org/10.1111/2041-210X.13897).
- **Joint SDMs.**
  - Joint SDMs model co-occurrence through correlated residuals [Pollock et al. 2014, Methods Ecol. Evol. 5:397–406 [V]](https://doi.org/10.1111/2041-210x.12180) {mem}.
  - A review of joint modelling in community ecology is [Warton et al. 2015, Trends Ecol. Evol. 30:766–779 [V]](https://doi.org/10.1016/j.tree.2015.09.007).
  - HMSC is a hierarchical framework with species' responses depending on traits and phylogeny and with latent factors at several spatial levels [Ovaskainen et al. 2017, Ecol. Lett. 20:561–576 [V]](https://doi.org/10.1111/ele.12757) {mem}.
  - `Hmsc` is the R package, GPL-3 [Tikhonov et al. 2020, Methods Ecol. Evol. 11:442 [V]](https://doi.org/10.1111/2041-210X.13345). Pages from memory.
  - Residual co-occurrence is not evidence of interaction; this caveat is widely stated [Warton et al. 2015] {mem}.
- **Integrated SDMs.**
  - Combining presence-only, presence–absence and count data through a shared intensity: [Dorazio 2014, Glob. Ecol. Biogeogr. 23:1472–1484 [V]](https://doi.org/10.1111/geb.12216); [Koshkina et al. 2017, Methods Ecol. Evol. 8:420–430 [V]](https://doi.org/10.1111/2041-210x.12738); [Fletcher et al. 2019, Ecology 100:e02710 [V]](https://doi.org/10.1002/ecy.2710); [Miller et al. 2019, Methods Ecol. Evol. 10:22–37 [V]](https://doi.org/10.1111/2041-210X.13110); [Isaac et al. 2020, Trends Ecol. Evol. 35:56–67 [V]](https://doi.org/10.1016/j.tree.2019.08.006).
  - `PointedSDMs` (on `inlabru`) is GPL ≥ 3 (CRAN, checked).

##### Inferences

- **First: dynamic occupancy in peira.** It is a two-state hidden Markov model whose emission is the detection history. Its forward algorithm is tyche's HMM with a binomial emission (derived here), which is a second reason for the emission-family interface proposed in Section 12. Multi-species occupancy comes next, with species random effects from tyche's `mixed`.
- **Next: open populations.**
  - The Cormack–Jolly–Seber model for survival from marked animals.
  - Spatial capture–recapture, the camera-trap standard for density: a detection function of distance to an activity centre, integrated over a state-space grid.

  Both belong in peira, beside `capture_recapture.hpp`, which says it holds closed populations only.
- **Joint SDMs** belong in tyche's `latent`, which has factor analysis and latent classes; a probit link with latent factors is the core. The ecology domain declares traits and phylogeny, the latter from the evolution domain's `phylogeny`.
- **Integrated SDMs** follow once Section 13's IPP and dynamic occupancy exist: one likelihood over a shared log-Gaussian intensity, which needs an SPDE or low-rank basis for size (derived here).

##### Gaps

- Occupancy assumes closure within a season and no false positives. False positives, common in acoustic and eDNA surveys, need their own models (Royle and Link 2006, [M]).
- Joint SDMs scale poorly beyond a few hundred species, and their latent factors are not interactions.
- Integrated models are sensitive to misspecifying the most abundant data type, usually presence-only.

#### 15. Macroecological Theories Predict Abundance Distributions and Species–Area Curves, but Neutral, Maximum-Entropy and Niche Models Often Predict the Same Curves

##### Takeaway

- **Neutral theory** has closed-form sampling formulas for the species abundance distribution: the log-series in the metacommunity and Etienne's formula with dispersal limitation.
- **METE** derives abundance, body-size and spatial distributions from maximum entropy under a few state variables.
- **Species–area relations** are fitted as power laws or as many alternative curves.
- **MacArthur and Wilson's** equilibrium gives island richness from immigration and extinction.

These are cheap to implement and good test cases. Their weakness is that different mechanisms predict indistinguishable abundance distributions, so fitting a curve does not identify a mechanism. The ecology domain's `biodiversity` (Hill numbers, Chao estimators, coverage and rarefaction through tyche's `classes`) is the natural home for the sampling side.

##### Cited Findings

- **Neutral theory.**
  - Neutral theory predicts relative species abundance with an analytic form fitted to tropical forests [Volkov et al. 2003, Nature 424:1035–1037 [V]](https://doi.org/10.1038/nature01883) {mem}.
  - A sampling formula for neutral biodiversity with immigration from a metacommunity is [Etienne 2005, Ecol. Lett. 8:253–260 [V]](https://doi.org/10.1111/j.1461-0248.2004.00717.x) {mem}.
  - A review of the unified neutral theory at age ten is [Rosindell, Hubbell and Etienne 2011, Trends Ecol. Evol. 26:340–348 [V]](https://doi.org/10.1016/j.tree.2011.03.024). Hubbell's 2001 monograph has no DOI checked [M].
  - Niche and neutral models predict asymptotically equivalent species abundance distributions [Chisholm and Pacala 2010, PNAS 107:15821–15825 [V]](https://doi.org/10.1073/pnas.1009387107) {mem}.
  - More than 27 models of species abundance distributions exist, and single-prediction tests should give way to integration [McGill et al. 2007, Ecol. Lett. 10:995–1015 [V]](https://doi.org/10.1111/j.1461-0248.2007.01094.x) {mem}.
- **METE.**
  - METE: the state variables are area $A_0$, species $S_0$, individuals $N_0$ and metabolic energy $E_0$. Its predicted species abundance distribution is close to the log-series [Harte et al. 2008, Ecology 89:2700–2711 [V]](https://doi.org/10.1890/07-1369.1) {mem}; [Harte and Newman 2014, Trends Ecol. Evol. 29:384–389 [V]](https://doi.org/10.1016/j.tree.2014.04.009).
  - A strong test across 60 communities found the species abundance distribution well predicted but the individual size distribution and the size–abundance relation poorly predicted [Xiao, McGlinn and White 2015, Am. Nat. 185:E70–E80 [V]](https://doi.org/10.1086/679576) {mem}.
- **Species–area relations.**
  - Origin and form: [Arrhenius 1921, J. Ecol. 9:95 [V]](https://doi.org/10.2307/2255763); [Preston 1962, Ecology 43:185 [V]](https://doi.org/10.2307/1931976); a statistical critique in [Connor and McCoy 1979, Am. Nat. 113:791–833 [V]](https://doi.org/10.1086/283438).
  - The `sars` package fits and compares 20 species–area models, GPL-3 [Matthews et al. 2019, Ecography 42:1446–1455 [V]](https://doi.org/10.1111/ecog.04271) {mem}.
  - Fragmentation and habitat-loss extinction estimates from SARs are contested (see "Insufficiency in the Field").
- **Island biogeography.**
  - Richness at equilibrium is where immigration I(S) equals extinction E(S) [MacArthur and Wilson 1963, Evolution 17:373 [V]](https://doi.org/10.2307/2407089).
  - The equilibrium was tested experimentally by defaunating mangrove islands [Simberloff and Wilson 1969, Ecology 50:278–296 [V]](https://doi.org/10.2307/1934856).
  - A long-view review is [Whittaker et al. 2017, Science 357:eaam8326 [V]](https://doi.org/10.1126/science.aam8326).
- **Metabolic theory** scales rates as $M^{3/4} e^{-E/kT}$ (eq. M) [Brown et al. 2004, Ecology 85:1771–1789 [V]](https://doi.org/10.1890/03-9000) {mem}.
- **Software:** `untb` GPL, `meteR` GPL-2 (CRAN, checked).

##### Inferences

- **Order.** The log-series and Etienne's sampling formula need exact large-integer arithmetic (Stirling numbers of the first kind), which morphe's integers without bound and rationals provide (derived here). They belong in ecology `biodiversity`, with fitting by tyche. METE's distributions are maximum-entropy problems with Lagrange multipliers solved by calx's root finders. SARs are curve fits. All three are first-tier test cases, but next-tier priority for use.
- **Island biogeography and urban patches.** MacArthur–Wilson in urban parks connects to Section 21 and to the `connectivity` module's patches.
- **Metabolic scaling** constants also parametrise ATN food webs (Section 6) and Madingley (Section 16). They should be declared once, with their source, in the ecology domain (derived here).

##### Gaps

- The species abundance distribution is a weak test. Mechanisms are distinguished only by dynamics, space or experiments.
- SAR-based extinction forecasts ignore the extinction debt and the matrix around fragments.

#### 16. Biodiversity Scenario Models Range from Pressure–Response Tables to a Mechanistic Model of All Heterotrophs, and Their Projections Disagree More than Their Inputs Do

##### Takeaway

Global and regional biodiversity scenarios use three kinds of model:

- **Pressure–response models.** GLOBIO multiplies mean species abundance (MSA) factors for land use, roads, fragmentation, nitrogen and climate. PREDICTS fits mixed models of local diversity against land use and gives the Biodiversity Intactness Index.
- **Correlative macroecological and SDM-based projections.**
- **Mechanistic general ecosystem models.** Madingley simulates cohorts of all heterotrophs by body mass, with metabolic rules.

The BES-SIM intercomparison runs them on the same land-use and climate scenarios. The spread among models exceeds the spread among scenarios for some indicators.

For the infrastructure, a GLOBIO-like pressure–response calculation is simple. It is a product of declared factors on a grid, much like `ecosystems/services.hpp`'s InVEST models. PREDICTS-style mixed models can use tyche's `mixed`. Madingley is a later project.

##### Cited Findings

- **GLOBIO.** GLOBIO3 combines pressure–impact relations from meta-analyses into MSA [Alkemade et al. 2009, Ecosystems 12:374–390 [V]](https://doi.org/10.1007/s10021-009-9229-5) {mem}. GLOBIO4 runs at 10 arc-seconds (about 300 m). It estimates global mean MSA at 0.56 in 2015, with declines by 2050 of −0.02 (SSP1), −0.06 (SSP3) and −0.05 (SSP5) [Schipper et al. 2020, Glob. Change Biol. 26:760–771 [V]](https://doi.org/10.1111/gcb.14848) {abs}. GLOBIO's code licence: [M], not verified.
- **PREDICTS.**
  - Land use reduced local species richness and abundance globally, with the largest losses in the most intensive uses [Newbold et al. 2015, Nature 520:45–50 [V]](https://doi.org/10.1038/nature14324) {mem}.
  - Using over 2 million records for nearly 40,000 terrestrial species, biotic intactness has declined beyond the proposed 10% "safe" boundary across 65% of the terrestrial surface [Newbold et al. 2016, Science 353:288–291 [V]](https://doi.org/10.1126/science.aaf2201) {abs}.
  - The database: [Hudson et al. 2014, Ecol. Evol. 4:4701 [V]](https://doi.org/10.1002/ece3.1303); [Hudson et al. 2017, Ecol. Evol. 7:145–188 [V]](https://doi.org/10.1002/ece3.2579).
  - Insect biodiversity is reshaped by the interaction of agriculture and climate warming [Outhwaite, McCann and Newbold 2022, Nature 605:97–102 [V]](https://doi.org/10.1038/s41586-022-04644-x) {mem}.
- **Madingley.**
  - Madingley simulates the cohorts of all heterotrophs worldwide from metabolic and ecological rules, and reproduces emergent structure and function without fitting to them [Harfoot et al. 2014, PLoS Biol. 12:e1001841 [V]](https://doi.org/10.1371/journal.pbio.1001841) {mem}.
  - The call to "model all life on Earth" is [Purves et al. 2013, Nature 493:295–297 [V]](https://doi.org/10.1038/493295a). The R interface is described in [Hoeks et al. 2021, Glob. Ecol. Biogeogr. 30:1922–1933 [V]](https://doi.org/10.1111/geb.13354); its licence was not verified [M].
- **Intercomparisons and indicators.**
  - BES-SIM protocol for intercomparing biodiversity and ecosystem-service models on harmonised scenarios: [Kim et al. 2018, Geosci. Model Dev. 11:4537–4562 [V]](https://doi.org/10.5194/gmd-11-4537-2018) {mem}.
  - Trends and scenarios from 1900 to 2050 estimate that biodiversity declined by 2–11% in the twentieth century [Pereira et al. 2024, Science 384:458–465 [V]](https://doi.org/10.1126/science.adn3441) {abs}.
  - Bending the curve of terrestrial biodiversity needs combined conservation and food-system action [Leclère et al. 2020, Nature 585:551–556 [V]](https://doi.org/10.1038/s41586-020-2705-y) {mem}.
  - Indicators projected under development scenarios: [Visconti et al. 2016, Conserv. Lett. 9:5–13 [V]](https://doi.org/10.1111/conl.12159).
  - BILBI, high-resolution community-level modelling of compositional turnover: [Hoskins et al. 2020, Environ. Model. Softw. 132:104806 [V]](https://doi.org/10.1016/j.envsoft.2020.104806).

##### Inferences

- **Next: a pressure–response calculator.** It would live in ecology `ecosystems` or a new `scenarios` module: MSA = ∏ MSA_i(pressure_i), with each factor table declared with its source (eq. M, GLOBIO's multiplicative form).
  - Its pressures are inputs from geography (land use), urban science (roads, built area) and climate.
  - It mirrors the existing InVEST habitat-quality model, which declares threats with weights and reach.
  - The infrastructure's rule that no coefficient is any jurisdiction's until declared carries over directly (derived here).
- **Next: PREDICTS models.** These are linear mixed models with study random effects (tyche `mixed`). The PREDICTS database is CC BY 4.0 per the NHM portal [M] and needs a data-library reader.
- **Later: Madingley.** It needs cohort dynamics, metabolic scaling and dispersal on a global grid. It is a candidate for physical-computing-style performance work, not a first task.

##### Gaps

- Pressure–response factors come from space-for-time substitution and assume equilibrium.
- MSA and BII aggregate across species in ways that hide which species are lost.
- Model disagreement is large, and few projections are tested against observed change.

### Part 4.E. Disease, Harvest, Evolution and Forecasting

#### 17. Wildlife Disease Models Are Compartmental Systems Whose Threshold Depends on the Form of Transmission, and Vector and Spillover Models Need Climate and Land Use as Inputs

##### Takeaway

The core is the SIR family, $\dot S = -\beta SI/f(N) + \dots$, $\dot I = \beta SI/f(N) - (\gamma+\mu+\alpha)I$ (eq. M, Kermack and McKendrick 1927; Anderson and May 1979).

- **Transmission.** Density-dependent transmission ($f(N)=1$) implies a host threshold density. Frequency-dependent transmission ($f(N)=N$), typical of sexual or vector transmission, does not. Real wildlife rarely shows a sharp threshold.
- **Vector-borne disease.** Ross–Macdonald gives $R_0 = \frac{m a^2 b c\, e^{-g n}}{r g}$ (eq. M, Smith et al. 2012). Its thermal performance curves make it a function of temperature.
- **Computing R₀.** For any compartmental system, $R_0$ is the spectral radius of the next-generation matrix $FV^{-1}$. That is the same Perron-root calculation that the ecology domain's `stages.hpp` already performs for $R_0=\rho(FN)$ in demography (derived here: the code can be shared through calx's `nonnegative`).

The infrastructure has no epidemiology domain. CLAUDE.md plans it on demography; wildlife disease would sit in ecology or in a bridge.

##### Cited Findings

- **Foundations.**
  - The threshold theorem and final-size relation $\ln(S_\infty/S_0) = -R_0(1 - S_\infty/N)$ (eq. M) come from [Kermack and McKendrick 1927, Proc. R. Soc. Lond. A 115:700–721 [V]](https://doi.org/10.1098/rspa.1927.0118) {mem}.
  - Host–pathogen population biology with regulation by disease is in [Anderson and May 1979, Nature 280:361–367 [V]](https://doi.org/10.1038/280361a0) {mem}.
- **R₀ by the next-generation matrix.** [Diekmann, Heesterbeek and Metz 1990, J. Math. Biol. 28:365 [V]](https://doi.org/10.1007/BF00178324); [van den Driessche and Watmough 2002, Math. Biosci. 180:29–48 [V]](https://doi.org/10.1016/S0025-5564(02)00108-6) {mem}.
- **Transmission and thresholds.**
  - How transmission should be modelled, density- versus frequency-dependence: [McCallum, Barlow and Hone 2001, Trends Ecol. Evol. 16:295–300 [V]](https://doi.org/10.1016/S0169-5347(01)02144-9) {mem}.
  - Sharp population thresholds for wildlife disease should not be expected, given stochasticity, heterogeneity and the form of transmission [Lloyd-Smith et al. 2005, Trends Ecol. Evol. 20:511–519 [V]](https://doi.org/10.1016/j.tree.2005.07.004) {mem}.
  - Individual variation in infectiousness (superspreading) makes emergence rarer but more explosive [Lloyd-Smith et al. 2005, Nature 438:355–359 [V]](https://doi.org/10.1038/nature04153) {mem}.
  - Removing parasites prevented the population cycles of red grouse, an experimental demonstration of regulation by a parasite [Hudson, Dobson and Newborn 1998, Science 282:2256–2258 [V]](https://doi.org/10.1126/science.282.5397.2256) {mem}.
- **Vectors.**
  - A synthesis of Ross–Macdonald theory is [Smith et al. 2012, PLoS Pathog. 8:e1002588 [V]](https://doi.org/10.1371/journal.ppat.1002588) {mem}.
  - The thermal biology of mosquito-borne disease shows unimodal responses of transmission to temperature, with optima near 23–29 °C depending on the system [Mordecai et al. 2019, Ecol. Lett. 22:1690–1708 [V]](https://doi.org/10.1111/ele.13335) {mem}.
- **Spillover, biodiversity and cities.**
  - Spillover is a sequence of barriers from reservoir density to human susceptibility [Plowright et al. 2017, Nat. Rev. Microbiol. 15:502–510 [V]](https://doi.org/10.1038/nrmicro.2017.45) {mem}.
  - The dilution effect: biodiversity loss tends to increase transmission [Keesing et al. 2010, Nature 468:647–652 [V]](https://doi.org/10.1038/nature09575) {mem}. A meta-analysis found the biodiversity–disease relationship weak and heterogeneous [Salkeld, Padgett and Jones 2013, Ecol. Lett. 16:679–686 [V]](https://doi.org/10.1111/ele.12101) {abs}.
  - Zoonotic host diversity increases in human-dominated ecosystems [Gibb et al. 2020, Nature 584:398–402 [V]](https://doi.org/10.1038/s41586-020-2562-8) {mem}.
  - Urbanisation changes wildlife disease through resource provisioning, density and contact [Bradley and Altizer 2007, Trends Ecol. Evol. 22:95–102 [V]](https://doi.org/10.1016/j.tree.2006.11.001). The wildlife–livestock–human interface in cities is reviewed in [Hassell et al. 2017, Trends Ecol. Evol. 32:55–67 [V]](https://doi.org/10.1016/j.tree.2016.09.012).
- **Software.** `pomp` (GPL-3) fits partially observed Markov process models by iterated filtering [King, Nguyen and Ionides 2016, J. Stat. Softw. 69(12) [V]](https://doi.org/10.18637/jss.v069.i12); [Ionides, Bretó and King 2006, PNAS 103:18438–18443 [V]](https://doi.org/10.1073/pnas.0603181103).

##### Inferences

- **Next: a compartmental module.** It declares compartments and rates in kinesis's language (a flow, or a reaction network for exact stochastic simulation by Gillespie, which nomos and physis's `chemistry` already provide). It computes $R_0$ by the next-generation matrix and the final size by Brent's root. Placement: wildlife disease in ecology, a planned module `disease`; human epidemiology in the planned epidemiology domain on demography. The two share general parts, such as the next-generation matrix, which belong in kinesis (derived here).
- **Fitting.** Fitting to incidence needs the state-space machinery of Section 4: particle filtering and iterated filtering in tyche.
- **Vectors.** Vector-borne models take temperature fields from climate and meteorology, and land cover from geography. The urban-science domain's heat islands become an input (derived here).

##### Gaps

- Wildlife transmission rates are rarely measured; contact structure is assumed.
- The dilution effect is unresolved and scale-dependent; claims in either direction outrun the evidence.
- I did not verify the Mordecai optima numerically; they are {mem}.

#### 18. Fisheries Science Has the Most Mature Population Models in Ecology, Run as Open Integrated Assessments, and Its Weak Point Is the Majority of Stocks That Have Only Catch Data

##### Takeaway

The ladder of fisheries models:

- **Surplus production.** Schaefer: $\dot B = rB(1-B/K) - C$, with $\text{MSY} = rK/4$ at $B_{MSY}=K/2$ and $F_{MSY}=r/2$ (eq. M). Fox and Pella–Tomlinson are the alternatives.
- **Stock–recruitment.** Beverton–Holt and Ricker.
- **The Baranov catch equation.** $C = \frac{F}{F+M} N (1-e^{-(F+M)})$ (eq. M).
- **Age-structured assessment.**
  - Integrated statistical catch-at-age: Stock Synthesis, CC0.
  - State-space models: SAM, GPL-2; SPiCT, GPL-3.
  - All are built on TMB's Laplace approximation with reverse-mode automatic differentiation.
- **Ecosystem models.** Ecopath's mass balance and Ecosim's dynamics; the size-spectrum model mizer.
- **Management strategy evaluation.** Simulates the whole loop of monitoring, assessment and harvest control rule.

The RAM Legacy database (CC BY 4.0) supplies assessed stocks. Most of the world's stocks have only catches, and catch-only methods perform poorly.

The infrastructure holds none of this. The ecology domain plans `fisheries`; calx lacks the reverse-mode differentiation that makes integrated assessments feasible.

##### Cited Findings

- **Surplus production and stock–recruitment.**
  - The exponential surplus-yield model is [Fox 1970, Trans. Am. Fish. Soc. 99:80–88 [V]](https://doi.org/10.1577/1548-8659(1970)99<80:AESMFO>2.0.CO;2). Schaefer 1954 and Pella and Tomlinson 1969 have no DOI checked [M].
  - Ricker's stock–recruitment curve: [Ricker 1954, J. Fish. Res. Board Can. 11:559–623 [V]](https://doi.org/10.1139/f54-039).
- **Integrated assessment.**
  - Statistical catch-at-age dates from [Fournier and Archibald 1982, Can. J. Fish. Aquat. Sci. 39:1195–1207 [V]](https://doi.org/10.1139/f82-157).
  - Stock Synthesis is described in [Methot and Wetzel 2013, Fish. Res. 142:86–99 [V]](https://doi.org/10.1016/j.fishres.2012.10.012) (code `nmfs-ost/ss3-source-code`, licence file read: CC0).
  - Integrated analysis is reviewed in [Maunder and Punt 2013, Fish. Res. 142:61–74 [V]](https://doi.org/10.1016/j.fishres.2012.07.025).
- **State-space assessment.**
  - SAM is a state-space age-structured model with time-varying selectivity [Nielsen and Berg 2014, Fish. Res. 158:96–101 [V]](https://doi.org/10.1016/j.fishres.2014.01.014) (`fishfollower/SAM`, GPL-2, read).
  - SPiCT is a stochastic surplus-production model in continuous time [Pedersen and Berg 2017, Fish Fish. 18:226–243 [V]](https://doi.org/10.1111/faf.12174) (`DTUAqua/spict`, GPL ≥ 3, read).
  - TMB provides the Laplace approximation with automatic differentiation [Kristensen et al. 2016, J. Stat. Softw. 70(5) [V]](https://doi.org/10.18637/jss.v070.i05) (GPL-2, CRAN).
- **Ecosystem models.**
  - Ecopath balances each group's production as $B_i (P/B)_i\, EE_i = \sum_j B_j (Q/B)_j DC_{ji} + Y_i + E_i + BA_i$ (eq. M) [Polovina 1984, Coral Reefs 3:1–11 [V]](https://doi.org/10.1007/BF00306135); [Christensen and Walters 2004, Ecol. Model. 172:109–139 [V]](https://doi.org/10.1016/j.ecolmodel.2003.09.003).
  - Ecosim's foraging-arena dynamics are in [Walters, Christensen and Pauly 1997, Rev. Fish Biol. Fish. 7:139–172 [V]](https://doi.org/10.1023/a:1018479526149), and the source code's capabilities in [Steenbeek et al. 2016, Ecol. Model. 319:178 [V]](https://doi.org/10.1016/j.ecolmodel.2015.06.031). EwE's licence was not verified [M].
  - Rpath, an open reimplementation, is [Lucey, Gaichas and Aydin 2020, Ecol. Model. 427:109057 [V]](https://doi.org/10.1016/j.ecolmodel.2020.109057) (`NOAA-EDAB/Rpath`, a U.S. Government work, read).
  - mizer, a multispecies size-spectrum model, is [Scott, Blanchard and Andersen 2014, Methods Ecol. Evol. 5:1121–1125 [V]](https://doi.org/10.1111/2041-210X.12256) (GPL-3). FishMIP's intercomparison protocol is [Tittensor et al. 2018, Geosci. Model Dev. 11:1421–1442 [V]](https://doi.org/10.5194/gmd-11-1421-2018).
- **Data and status.**
  - The RAM Legacy Stock Assessment Database: [Ricard et al. 2012, Fish Fish. 13:380–398 [V]](https://doi.org/10.1111/j.1467-2979.2011.00435.x).
  - For assessed stocks (about half the reported catch), abundance is on average increasing and at target levels. Regions with less-developed management have about 3-fold greater harvest rates and half the abundance [Hilborn et al. 2020, PNAS 117:2218–2224 [V]](https://doi.org/10.1073/pnas.1909726116) {abs}.
- **Catch-only methods and MSE.**
  - CMSY estimates reference points from catch and resilience [Froese et al. 2017, Fish Fish. 18:506–526 [V]](https://doi.org/10.1111/faf.12190).
  - Catch-only methods estimated biomass status poorly when tested against assessed stocks ("blood from a stone") [Free et al. 2020, Fish. Res. 223:105452 [V]](https://doi.org/10.1016/j.fishres.2019.105452) {mem}.
  - Best practices for management strategy evaluation are in [Punt et al. 2016, Fish Fish. 17:303–334 [V]](https://doi.org/10.1111/faf.12104).

##### Inferences

- **First:**
  - a surplus-production model, deterministic and state-space, the latter on the tyche state-space module of Section 4;
  - Beverton–Holt and Ricker stock–recruitment;
  - yield-per-recruit;
  - the Baranov equation.

  All go in ecology `fisheries`, because each has closed-form test values.
- **Next:**
  - Ecopath mass balance, a linear system solved for missing B or EE with the diet matrix; Rpath's open code serves as reference (derived here);
  - age-structured models, which need reverse-mode differentiation or TMB-like Laplace approximation in calx and tyche.
- **Management strategy evaluation** is a loop of evidence to action: kybernesis's architecture is exactly that form. A harvest control rule is a block whose laws can be declared and checked (derived here).
- **Data.** RAM Legacy into the data library (CC BY 4.0, Zenodo [S]).

##### Gaps

- Natural mortality M and steepness are poorly identified, yet decide reference points.
- Catch-only methods are unreliable, and most stocks are unassessed.
- Ecosystem models are poorly validated.

#### 19. Eco-Evolutionary Dynamics Couple Trait Change to Population Change on the Same Time Scale, and the Infrastructure Holds the Two Halves in Separate Domains

##### Takeaway

When evolution is as fast as ecology, models couple population density and trait means. Three frameworks do this:

- **Quantitative genetics.** Lande: $\Delta\bar z = G\,\partial \bar w/\partial \bar z$ (eq. M).
- **Adaptive dynamics.** The canonical equation $\dot x = \tfrac12\mu\sigma^2\hat N(x)\,\partial_y s(x,y)|_{y=x}$ (eq. M, Dieckmann and Law 1996), with evolutionary branching points.
- **Evolutionary IPMs.** Traits are structured states.

Rapid evolution reversed the phase of predator–prey cycles in rotifer–alga chemostats. Cities impose strong selection.

The evolution domain holds population genetics and selection; ecology holds populations. Neither holds the coupling. nomos's population games, with replicator and other dynamics, are the game-theoretic special case.

##### Cited Findings

- **Rapid evolution drives ecological dynamics.**
  - Rapid prey evolution produced long cycles with predator and prey nearly out of phase in rotifer–alga chemostats [Yoshida et al. 2003, Nature 424:303–306 [V]](https://doi.org/10.1038/nature01767) {mem}.
  - The convergence of ecological and evolutionary time is reviewed in [Hairston et al. 2005, Ecol. Lett. 8:1114–1127 [V]](https://doi.org/10.1111/j.1461-0248.2005.00812.x). Methods to measure the impact of rapid evolution on ecological change are in [Ellner, Geber and Hairston 2011, Ecol. Lett. 14:603–614 [V]](https://doi.org/10.1111/j.1461-0248.2011.01616.x).
- **Frameworks.**
  - Phenotypic evolution under selection and drift: [Lande 1976, Evolution 30:314–334 [V]](https://doi.org/10.1111/j.1558-5646.1976.tb00911.x).
  - The canonical equation: [Dieckmann and Law 1996, J. Math. Biol. 34:579–612 [V]](https://doi.org/10.1007/BF02409751). Singular strategies and branching: [Geritz et al. 1998, Evol. Ecol. 12:35–57 [V]](https://doi.org/10.1023/A:1006554906681).
  - Evolutionary demography links life history, quantitative genetics and population dynamics through IPMs [Coulson, Tuljapurkar and Childs 2010, J. Anim. Ecol. 79:1226–1240 [V]](https://doi.org/10.1111/j.1365-2656.2010.01734.x).
  - Theoretical models of eco-evolutionary feedbacks are reviewed in [Govaert et al. 2019, Funct. Ecol. 33:13–30 [V]](https://doi.org/10.1111/1365-2435.13241).
- **Urban evolution.** [Alberti 2015, Trends Ecol. Evol. 30:114–126 [V]](https://doi.org/10.1016/j.tree.2014.11.007); [Johnson and Munshi-South 2017, Science 358:eaam8327 [V]](https://doi.org/10.1126/science.aam8327); and socio-eco-evolutionary dynamics in cities [Des Roches et al. 2021, Evol. Appl. 14:248–267 [V]](https://doi.org/10.1111/eva.13065).

##### Inferences

- **Later: a bridge module.** Coupling density and trait mean is a flow in kinesis's language, with the selection gradient computed by kinesis's exact derivatives (derived here). The pairwise invasibility plot and branching conditions are kinesis bifurcation tools applied to invasion fitness.
- **Placement.** Either ecology declares evolution (it already depends on it, by module.json) and holds `ecoevolution`, or the evolution domain gains a module that declares ecology. The former respects the current order. tyche's `census` (the Price decomposition) already partitions trait change into selection and transmission. It applies directly to eco-evolutionary records (derived here).

##### Gaps

- Additive genetic (co)variances are rarely known for wild populations. Adaptive dynamics assumes rare, small mutations.
- Separating ecological and evolutionary contributions to change in the field is method-dependent.

#### 20. Early Warning Signals Work in Experiments and Fail Often in Field Records, and Simple Forecasts Beat Complex Ones on Short Population Series

##### Takeaway

Rising variance and lag-1 autocorrelation before a fold ("critical slowing down") were confirmed in yeast, *Daphnia* and a whole-lake experiment. In 126 long-term field series they detected true change only 9–13% of the time, with more false positives than true ones.

Empirical dynamic modelling (simplex projection, the S-map and convergent cross-mapping on delay embeddings) forecasts nonlinear systems without a mechanistic model. On Tribolium data it beat the correctly specified model fitted by MCMC. Across 2,379 short vertebrate series, however, the random walk was the most accurate forecast.

kinesis's `transitions` already embodies the lesson of the first point: verdicts of signal, no signal or undecidable, with tested power and false-alarm rates. EDM is absent from `induction`. Its reference implementation (cppEDM) carries a non-commercial licence.

##### Cited Findings

- **Theory and experiments.**
  - The theory of early warning signals is [Scheffer et al. 2009, Nature 461:53–59 [V]](https://doi.org/10.1038/nature08227).
  - Experiments: *Daphnia* populations in a deteriorating environment [Drake and Griffen 2010, Nature 467:456–459 [V]](https://doi.org/10.1038/nature09389); yeast [Dai et al. 2012, Science 336:1175–1177 [V]](https://doi.org/10.1126/science.1219805); a whole lake [Carpenter et al. 2011, Science 332:1079–1082 [V]](https://doi.org/10.1126/science.1203672).
  - Trait (body-size) indicators improve the prediction of collapse [Clements and Ozgul 2016, Nat. Commun. 7:10984 [V]](https://doi.org/10.1038/ncomms10984) and preceded the collapse of whale stocks [Clements et al. 2017, Nat. Ecol. Evol. 1:0188 [V]](https://doi.org/10.1038/s41559-017-0188) {mem}.
- **Failures in field records and limits.**
  - In 55 taxa and 126 data sets, variance detected true change in 9% of cases and autocorrelation in 13%. For variance, false positives (53%) exceeded false negatives (38%) [Burthe et al. 2016, J. Appl. Ecol. 53:666–676 [V]](https://doi.org/10.1111/1365-2664.12519) {abs}.
  - Limits to detection: [Boettiger and Hastings 2012, J. R. Soc. Interface 9:2527–2539 [V]](https://doi.org/10.1098/rsif.2012.0125). Selecting series by their transitions is a prosecutor's fallacy [Boettiger and Hastings 2012, Proc. R. Soc. B 279:4734–4739 [V]](https://doi.org/10.1098/rspb.2012.2085).
  - Regime shifts can occur with no warning [Hastings and Wysham 2010, Ecol. Lett. 13:464–472 [V]](https://doi.org/10.1111/j.1461-0248.2010.01439.x).
  - Methods: [Dakos et al. 2012, PLoS ONE 7:e41010 [V]](https://doi.org/10.1371/journal.pone.0041010); `EWSmethods`, MIT [O'Brien et al. 2023, Ecography 2023:e06674 [V]](https://doi.org/10.1111/ecog.06674).
- **Empirical dynamic modelling.**
  - Delay embedding rests on [Takens 1981, Lect. Notes Math. 898:366–381 [V]](https://doi.org/10.1007/BFb0091924) and [Deyle and Sugihara 2011, PLoS ONE 6:e18295 [V]](https://doi.org/10.1371/journal.pone.0018295).
  - Simplex projection to tell chaos from noise: [Sugihara and May 1990, Nature 344:734–741 [V]](https://doi.org/10.1038/344734a0).
  - Convergent cross-mapping: [Sugihara et al. 2012, Science 338:496–500 [V]](https://doi.org/10.1126/science.1227079).
  - Forecasting salmon recruitment: [Ye et al. 2015, PNAS 112:E1569 [V]](https://doi.org/10.1073/pnas.1417063112). Interaction strengths tracked in real time: [Deyle et al. 2016, Proc. R. Soc. B 283:20152258 [V]](https://doi.org/10.1098/rspb.2015.2258). A time-varying interaction network of a fish community: [Ushio et al. 2018, Nature 554:360–363 [V]](https://doi.org/10.1038/nature25504).
  - Guides: [Chang, Ushio and Hsieh 2017, Ecol. Res. 32:785–796 [V]](https://doi.org/10.1007/s11284-017-1469-9); [Munch et al. 2020, ICES J. Mar. Sci. 77:1463–1479 [V]](https://doi.org/10.1093/icesjms/fsz209).
  - Licences: rEDM is listed as "BSD_2_clause + file LICENSE" with a University of California copyright. The SugiharaLab cppEDM and pyEDM licence permits educational, research and non-profit use only (licence file read).
- **Forecasting comparisons.**
  - On seven experimental Tribolium series, MCMC fits of correctly specified models converged far from the known parameters, and a model-free method based on state-space reconstruction gave the most accurate short-term forecasts [Perretti, Munch and Sugihara 2013, PNAS 110:5253–5257 [V]](https://doi.org/10.1073/pnas.1216076110) {abs}.
  - Across 2,379 vertebrate series and 49 models, low-dimensional autoregressive models were best and the most recent observation was the most accurate forecast; complex models did worse except for cyclic species [Ward et al. 2014, Oikos 123:652–661 [V]](https://doi.org/10.1111/j.1600-0706.2014.00916.x) {abs}.
  - Permutation entropy tracks the forecast error of 461 series [Pennekamp et al. 2019, Ecol. Monogr. 89:e01359 [V]](https://doi.org/10.1002/ecm.1359) {abs}.
  - Calls for iterative near-term forecasting: [Clark et al. 2001, Science 293:657–660 [V]](https://doi.org/10.1126/science.293.5530.657); [Dietze et al. 2018, PNAS 115:1424–1432 [V]](https://doi.org/10.1073/pnas.1710231115).

##### Inferences

- **First:** run kinesis's `transitions` on population records (BioTIME, GPDD-like series) as they are; nothing new is needed.
- **Next: EDM in kinesis `induction`.** Simplex projection, the S-map and CCM with surrogate tests, written from the papers and never from cppEDM, whose non-commercial licence is incompatible with MIT (derived here).
- **Forecast tests.** Every population forecaster should be scored against the random walk with tyche's Diebold–Mariano and Clark–West tests (derived here).

##### Gaps

- Field series are short (median a few decades) and noisy, which leaves indicators underpowered.
- CCM can infer spurious causality under synchrony and strong forcing.

### Part 4.F. Animals in Cities

#### 21. Urban Animals Are Modelled by the General Tools Applied to Cities, and the Missing Pieces Are Pollination, Mortality from Roads and Buildings, and Conflict

##### Takeaway

Cities keep most of their native bird and plant species, but at much lower densities of species. Urban areas can be hotspots for bees but not for flies and moths. The models used are:

- occupancy across cities, as in the Urban Wildlife Information Network;
- connectivity by circuit theory, which the ecology domain's `connectivity/circuits.hpp` already holds;
- resistance surfaces from step selection (Section 12);
- pollination supply as in Lonsdorf's model, used by InVEST, whose four closed-form models in `ecosystems/services.hpp` do not include pollination;
- collision mortality estimated by stratified extrapolation;
- road-avoidance population models.

Human–wildlife conflict has reviews but few dynamic models.

##### Cited Findings

- **Urban biodiversity.**
  - Across 54 cities for birds and 110 for plants, most urban species are native. Only 8% of native bird and 25% of native plant species are present compared with non-urban species densities, explained by land cover and city age [Aronson et al. 2014, Proc. R. Soc. B 281:20133330 [V]](https://doi.org/10.1098/rspb.2013.3330) {abs}.
  - The factors of intra-urban biodiversity are patch area and corridors [Beninde, Veith and Hochkirch 2015, Ecol. Lett. 18:581–592 [V]](https://doi.org/10.1111/ele.12427). Tolerance of urbanisation and the loss of avian diversity are in [Sol et al. 2014, Ecol. Lett. 17:942–950 [V]](https://doi.org/10.1111/ele.12297).
- **Pollinators.**
  - Cities are hotspots for bees and pollination, but not for all insects [Theodorou et al. 2020, Nat. Commun. 11:576 [V]](https://doi.org/10.1038/s41467-020-14496-6) {abs}. Urban areas support flower-visiting insects in the UK [Baldock et al. 2015, Proc. R. Soc. B 282:20142849 [V]](https://doi.org/10.1098/rspb.2014.2849). A systematic review is [Wenzel et al. 2020, Biol. Conserv. 241:108321 [V]](https://doi.org/10.1016/j.biocon.2019.108321).
  - Pollination services across landscapes are modelled from nesting suitability and floral resources, with foraging decaying exponentially with distance [Lonsdorf et al. 2009, Ann. Bot. 103:1589–1600 [V]](https://doi.org/10.1093/aob/mcp069) {mem}.
  - Framework and evidence: [Kremen et al. 2007, Ecol. Lett. 10:299–314 [V]](https://doi.org/10.1111/j.1461-0248.2007.01018.x); [Ricketts et al. 2008, Ecol. Lett. 11:499–515 [V]](https://doi.org/10.1111/j.1461-0248.2008.01157.x); [Klein et al. 2007, Proc. R. Soc. B 274:303–313 [V]](https://doi.org/10.1098/rspb.2006.3721); a pollinator population model [Häussler et al. 2017, Ecol. Evol. 7:1898–1908 [V]](https://doi.org/10.1002/ece3.2765).
  - InVEST is Apache-2.0 (`natcap/invest`, licence read).
- **Connectivity.**
  - Circuit theory: [McRae et al. 2008, Ecology 89:2712–2724 [V]](https://doi.org/10.1890/07-1861.1). Circuitscape.jl and Omniscape.jl are MIT (read).
  - Estimating landscape resistance is reviewed in [Zeller, McGarigal and Whiteley 2012, Landsc. Ecol. 27:777–797 [V]](https://doi.org/10.1007/s10980-012-9737-0).
- **Mortality.**
  - Road kills and amphibian populations: [Hels and Buchwald 2001, Biol. Conserv. 99:331–340 [V]](https://doi.org/10.1016/S0006-3207(00)00215-9).
  - Bird–vehicle collisions on US roads: [Loss, Will and Marra 2014, J. Wildl. Manag. 78:763–771 [V]](https://doi.org/10.1002/jwmg.721). Bird–building collisions: [Loss et al. 2014, Condor 116:8–23 [V]](https://doi.org/10.1650/CONDOR-13-090.1).
  - An interactive model of road avoidance, traffic mortality and fencing: [Jaeger et al. 2005, Ecol. Model. 185:329–348 [V]](https://doi.org/10.1016/j.ecolmodel.2004.12.015). A review of road effects on abundance: [Fahrig and Rytwinski 2009, Ecol. Soc. 14:21 [V]](https://doi.org/10.5751/es-02815-140121).
  - A trait-based model estimates about 194 million birds and 29 million mammals killed each year on European roads; the species killed most are not those whose persistence is most vulnerable [Grilo et al. 2020, Front. Ecol. Environ. 18:323–328 [V]](https://doi.org/10.1002/fee.2216) {abs}.
- **Mammals and conflict.**
  - Multi-city camera-trap networks: [Magle et al. 2019, Front. Ecol. Environ. 17:232–239 [V]](https://doi.org/10.1002/fee.2030). 569 sites in 10 cities show that city-level landscape differences alter species' responses [Fidino et al. 2021, Ecol. Appl. 31:e02253 [V]](https://doi.org/10.1002/eap.2253) {abs}.
  - Movement in human-modified landscapes: [Tucker et al. 2018] and [Gaynor et al. 2018] (Section 12).
  - Conflict and coexistence: [Nyhus 2016, Annu. Rev. Environ. Resour. 41:143–171 [V]](https://doi.org/10.1146/annurev-environ-110615-085634); urban conflicts and benefits [Soulsbury and White 2015, Wildl. Res. 42:541–553 [V]](https://doi.org/10.1071/wr14229); carnivores in cities [Bateman and Fleming 2012, J. Zool. 287:1–23 [V]](https://doi.org/10.1111/j.1469-7998.2011.00887.x).

##### Inferences

- **First: pollination in `ecosystems`.** Add Lonsdorf's model beside InVEST's other four. It is closed-form on a land-cover grid: a nesting index times floral resources, convolved with an exponential foraging kernel, which is calx's FFT convolution (derived here). It takes its land cover from the urban-science and geography domains.
- **Next: mortality and conflict.**
  - Road mortality: a crossing probability on urban science's street network (traffic, width), feeding a population model (Section 3) and connectivity.
  - Building collisions from glass area, which the architecture domain's shell supplies.
  - Conflict as encounter rates from movement models (Section 12) against human activity fields, such as the pedestrian counts the urban-science domain already holds (derived here).
- **Data.** Urban multi-city occupancy data (UWIN) are needed. Their terms were not checked [M].

##### Gaps

- Urban studies are concentrated in the Global North and on birds.
- Pollination service models in cities are rarely validated against observed visitation.
- Conflict models seldom include people's decisions; nomos's agents could supply them.

### Insufficiency in the Infrastructure

Paths are relative to the repository root. "Derived here" applies to every placement in this table.

| What exists (path) | What is missing | Priority | Where it belongs |
|---|---|---|---|
| `domains/ecology/populations/include/ecology/populations/stages.hpp` (Lefkovitch λ, sensitivities, R₀, multinomial demographic noise) | Unstructured maps (Ricker, Beverton–Holt, Hassell, Nicholson–Bailey), their bifurcation diagrams; environmental stochasticity and log λ_s; extinction-time distributions | first | ecology `populations`; maps' analysis in kinesis |
| kinesis flows and maps; `foundations/kinesis/catalogue` | Delay differential equations (Hutchinson, Gurney's blowflies) with method of steps and DDE stability | first | kinesis (solver), calx (integrator) |
| `foundations/tyche/processes/include/tyche/processes/hidden_markov.hpp` (Gaussian emissions); `tyche/spatial/conditioning.hpp` (Gaussian conditioning) | A general state-space module: Kalman filter and smoother for linear Gaussian models, particle filter, iterated filtering, Laplace approximation; emission families (Poisson, negative binomial, gamma, von Mises, binomial) | first | tyche (`processes` or new `statespace`) |
| none | Generalised Lotka–Volterra and consumer–resource models, feasibility, saturated equilibrium (LCP), invasion growth rates (Chesson) | first | ecology `communities` (planned) |
| `domains/ecology/connectivity/include/ecology/connectivity/{patches,circuits}.hpp` | Levins, Hanski's incidence function model, metapopulation capacity λ_M | first | ecology `metapopulations` (new) using calx `nonnegative` |
| `foundations/kinesis/balance` (reaction–diffusion on graphs) | Integrodifference equations with dispersal kernels; spread speed (Fisher, Weinberger, Neubert–Caswell); critical patch size | first | kinesis (IDE), ecology (kernels, speeds) |
| `foundations/tyche/spatial/include/tyche/spatial/point_patterns.hpp`, `prediction.hpp` (blocked CV, conformal, area of applicability for linear models) | Inhomogeneous Poisson process likelihood (Berman–Turner), lasso path, MaxEnt features; prediction checks generalised beyond linear models | first | tyche `spatial`; ecology `distributions` (planned) |
| `foundations/peira/detection/include/peira/detection/{occupancy,n_mixture,capture_recapture,distance}.hpp` | Dynamic and multi-species occupancy; Cormack–Jolly–Seber; spatial capture–recapture | first (dynamic occupancy), next (CJS), later (SCR) | peira `detection` |
| nomos econometrics (conditional logit) | Step-selection sampling of available steps; integrated SSA; Brownian bridge UD | first | ecology `behaviour` (planned) |
| none | Surplus production (deterministic and state-space), stock–recruitment, yield per recruit, Baranov catch | first | ecology `fisheries` (planned) |
| data library (no ecology series) | Readers and fixtures: Portal (CC0), RAM Legacy (CC BY 4.0), BioTIME (per study), GBIF (filtered by licence), Movebank (per study) | first | `data/` |
| none | Integral projection models (kernel, mesh, eviction checks) | next | ecology `populations` |
| none | Allometric trophic network (ATN) dynamics; niche model generator | next | ecology `communities` |
| `foundations/tyche/latent` (factor analysis, latent classes) | Joint SDMs with latent factors (HMSC-like); integrated SDMs with a shared log-Gaussian intensity | next | tyche `latent`, `spatial`; ecology `distributions` |
| kinesis OU process | Exact OU/OUF discretisation at irregular times, ctmm-like model selection, AKDE | next | tyche `spatial` / `processes`; ecology `behaviour` |
| `foundations/kinesis/induction` | Empirical dynamic modelling (simplex, S-map, CCM) written from the papers, not from cppEDM | next | kinesis `induction` |
| none | Compartmental disease models, next-generation R₀, final size, vector models with temperature | next | ecology `disease` (new) and planned epidemiology domain; NGM in kinesis |
| none | Ecopath mass balance | next | ecology `fisheries` |
| `domains/ecology/ecosystems/include/ecology/ecosystems/services.hpp` (carbon, habitat quality, water yield, soil loss) | Lonsdorf pollination supply; GLOBIO-like pressure–response MSA | next (pollination first among these) | ecology `ecosystems` |
| `foundations/tyche/mixed` | PREDICTS-style models and reader | next | ecology `biodiversity`/`scenarios`; `data/` |
| none | Neutral sampling formulas (log-series, Etienne), METE, species–area model set | next | ecology `biodiversity` using morphe exact arithmetic |
| none | Road and building mortality models; conflict encounter rates | next | ecology (`urban` module or `behaviour`) composed with urban-science and architecture through the API |
| calx forward-mode jets | Reverse-mode automatic differentiation (needed for TMB-like assessments and large state-space fits) | next | calx (Open Decision 4) |
| calx symmetric eigenproblem | General non-symmetric eigenvalues for community matrices, random-matrix spectra, Floquet | next (verify what physis already has) | calx `linalg` |
| none | Integrated age-structured assessment; Ecosim; MSE loop | later | ecology `fisheries`; MSE as a kybernesis architecture |
| `foundations/nomos/agents` | Ecological IBMs (inSTREAM-like) with habitats on fields and energy budgets | later | ecology on nomos `agents` |
| nomos population games; `domains/evolution` | Eco-evolutionary coupling (Lande, canonical equation, evolutionary IPMs) | later | ecology `ecoevolution` (ecology already declares evolution) |
| none | Madingley-like general ecosystem model; BES-SIM-style ensembles | later | ecology; a work for ensembles |
| none | Structural stability (feasibility domain volume), higher-order interactions, cavity solutions | later | ecology `communities` |

### Test Cases and Small Records

#### Closed forms and benchmark values (each a check with an exact or published answer)

- **Ricker** $N_{t+1} = N_t e^{r(1-N_t/K)}$: equilibrium K is stable for 0 < r < 2; the period-2 cycle appears at r = 2 (eq. M, May 1976).
- **Beverton–Holt** $N_{t+1} = R N_t/(1 + (R-1)N_t/K)$: the exact solution $N_t = K N_0/(N_0 + (K-N_0)R^{-t})$ (eq. M).
- **Nicholson–Bailey:** $H^* = \lambda\ln\lambda/((\lambda-1)a c)$ and $P^* = \ln\lambda/a$; unstable oscillations for all λ > 1 (eq. M).
- **Hutchinson's delayed logistic:** stable for rτ < π/2, Hopf at rτ = π/2 with period about 4τ (eq. M).
- **Lotka–Volterra predator–prey:** $V = \delta x - \gamma\ln x + \beta y - \alpha\ln y$ is conserved (eq. M); a check on any integrator. Rosenzweig–MacArthur has a Hopf where the prey isocline's hump meets the predator isocline (eq. M).
- **Random matrices:**
  - May: random community matrices with diagonal −d are stable with probability → 1 if $\sigma\sqrt{SC} < d$ (eq. M).
  - Allesina–Tang: with correlation ρ between pairs, the eigenvalues fill an ellipse with semi-axes $\sigma\sqrt{SC}(1\pm\rho)$ (eq. M).
  - Both are checked by sampling and spectra.
- **Levins:** $p^* = 1 - e/c$ (eq. M). For the spatially realistic model, persistence iff λ_M > e/c (eq. M, Hanski and Ovaskainen 2000).
- **Spread:** Fisher–KPP speed $c^* = 2\sqrt{rD}$ (eq. M). An IDE with a Gaussian kernel of variance σ² and geometric growth R₀ spreads at $c^* = \sigma\sqrt{2\ln R_0}$ (eq. M, Kot et al. 1996); kernels without a moment-generating function accelerate.
- **Fisheries:** Schaefer MSY = rK/4 at B = K/2 with F_MSY = r/2. The Baranov catch with F = M = 0.2 removes $\tfrac12(1-e^{-0.4}) \approx 0.165$ of N (derived here).
- **SIR:** final size solves $z = 1 - e^{-R_0 z}$; for R₀ = 2, z ≈ 0.7968 (derived here from the eq. M final-size relation).
- **State-space:** a Gompertz model on log scale with observation error has the ARMA(1,1) autocovariance (eq. M, Ives et al. 2010 via Ziebarth 2010 [V] above). A Kalman fit to simulated data must recover the parameters.
- **OU home range:** an isotropic OU with mean reversion θ and diffusion σ has stationary variance σ²/(2θ) per axis (eq. M). Its 95% home-range area is $-2\ln(0.05)\pi\,\sigma^2/(2\theta)$ (derived here).
- **Neutral metacommunity:** the expected number of species with n individuals is $\theta x^n/n$, Fisher's log-series (eq. M).
- **Species–area:** $S = cA^z$ with z typically 0.15–0.35 (eq. M).
- **Next-generation matrix:** R₀ for SEIR equals $\frac{\beta\sigma}{(\sigma+\mu)(\gamma+\mu)}$ (eq. M), computed as $\rho(FV^{-1})$.

#### Small open records

| Record | Size | Licence or terms | URL | Flag |
|---|---|---|---|---|
| Portal Project (rodents, plants, weather; Ernest et al. 2009 [V]) | about 40 years, monthly trapping; tens of thousands of rodent captures [M] | CC0 (licence file of `weecology/PortalData` read [V]) | https://github.com/weecology/PortalData | none |
| Hudson's Bay Company lynx and hare (Elton and Nicholson 1942 [V]; Stenseth et al. 1997 [V]) | lynx 1821–1934, 114 annual values (R's `datasets::lynx`) [M] | historical; the R dataset is distributed with R (GPL) [M] | R `datasets` | provenance of hare series varies [M] |
| Nicholson's blowflies (Nicholson 1954, 1957 [V]) | about 360 observations every 2 days [M] | distributed in R packages (e.g. `pomp`, GPL-3) [M] | — | redistribution terms unclear |
| Benincà's mesocosm (Benincà et al. 2008 [V]) | 2,319 days, plankton functional groups [M] | supplementary data of the paper [M] | publisher's supplement | licence not stated [M] |
| Tribolium LPA (Costantino et al. 1997 [V]; Cushing et al. 1998 [V]) | short replicated series [M] | published tables [M] | — | — |
| Isle Royale wolves and moose (Vucetich and Peterson 2004 [V]) | annual since 1959 [M] | project reports [M] | https://isleroyalewolf.org [M] | terms not checked |
| GPDD (Inchausti and Halley 2001 [V]) | about 5,000 series [M] | NERC Centre for Population Biology; terms not verified [M] | — | flag: terms unknown |
| BioTIME (Dornelas et al. 2018 [V]) | hundreds of studies of assemblage time series [M] | per-study licences (CC BY, CC BY-SA, CC0, ODbL and others) [S] | https://biotime.st-andrews.ac.uk [S] | flag: filter by study |
| Living Planet Index data (Loh et al. 2005 [V]; Collen et al. 2009 [V]) | tens of thousands of population series [M] | terms not verified; some series withheld [M] | https://www.livingplanetindex.org [M] | flag |
| North American BBS (Sauer and Link 2011 [V]; Sauer et al. 2017 [V]) | about 3,000 routes since 1966 [M] | USGS public domain [M] | https://www.sciencebase.gov [M] | none known |
| eBird Basic Dataset (Sullivan et al. 2009 [V]) | over a billion observations [M] | access on request; non-commercial research and education only; commercial use needs written permission; citation required [S] | https://ebird.org/science/use-ebird-data [S] | flag: non-commercial |
| GBIF occurrences | billions of records [M] | each dataset CC0, CC BY or CC BY-NC; the most restrictive applies to a download [S] | https://www.gbif.org [S] | flag: CC BY-NC records |
| Movebank (Kays et al. 2022 [V]) | thousands of studies [M] | set per study; many restricted [M] | https://www.movebank.org [M] | flag: per study |
| COMPADRE and COMADRE (Salguero-Gómez et al. 2015, 2016 [V]) | thousands of matrix models [M] | described as open for research and teaching; no licence text found [S] | https://compadre-db.org [S] | flag: licence unknown |
| PREDICTS (Hudson et al. 2017 [V]) | over 3 million records [M] | CC BY 4.0, NHM data portal [M] | https://data.nhm.ac.uk [M] | none if confirmed |
| RAM Legacy (Ricard et al. 2012 [V]) | about 1,000 stocks [M] | CC BY 4.0 on Zenodo (v4.61) [S] | https://doi.org/10.5281/zenodo.7814638 [S] | none |

### Interfaces to Other Systems

| Model family | State | Inputs (forcings) | Outputs to other systems |
|---|---|---|---|
| Unstructured and structured populations | N_t, stage or size vector, kernel | temperature, precipitation (climate, meteorology); harvest; habitat quality (geography, ecosystems) | abundance, growth rate, extinction risk → biodiversity indicators, fisheries, disease host density |
| State-space population models | latent N_t, parameters | survey counts, effort (data library), covariates | filtered abundance with uncertainty → forecasts, EWS, management (kybernesis) |
| Communities and food webs | biomass vector, interaction matrix | body masses, temperature (metabolic scaling), nutrient supply (biogeochemistry, Part 5) | stability, secondary extinctions, flux of energy → ecosystem functions, carbon |
| Metapopulations and spread | occupancy per patch, density field | patch network and resistance (geography, urban science, connectivity), dispersal kernels | persistence, λ_M, invasion speed → planning of corridors, biosecurity |
| IBMs and movement | individual positions and states | habitat fields (land cover, hydraulics from civil engineering, temperature), human activity (urban science) | home ranges, resistance surfaces, encounter rates → connectivity, conflict, road mortality |
| SDMs, joint and integrated | intensity or occupancy surfaces | climate and land-cover fields, sampling effort, detection covariates | species pools, range maps → community assembly, scenarios, ecosystem services |
| Macroecology and scenarios | richness, abundance distribution, MSA, BII | land use, roads, nitrogen deposition, climate scenarios (SSPs) | indicators for policy (GBF), inputs to integrated assessment |
| Disease | S, I, R compartments per host, vectors | host density (populations), temperature (vectors), land use and contact (urban science) | R₀, incidence, spillover risk → planned epidemiology domain, health |
| Fisheries | biomass or numbers at age, catch | effort and catch records, ocean temperature and productivity (oceanography) | reference points, quotas, MSE outcomes → economics, policy |
| Eco-evolutionary | densities and trait means | selection pressures (urban heat, harvest, pollution) | trait trajectories feeding back to demography |
| EWS and EDM | embedded state, indicators | any long record | verdicts (kinesis `transitions`), forecasts, causal links |
| Urban animals and pollination | occupancy, visitation, mortality | street network, traffic, glass area (architecture), green space (urban science), land cover | pollination supply, roadkill, conflict risk → design of streets and buildings |

### Insufficiency in the Field

- **Density dependence from noise.** Analyses that ignore observation error manufacture density dependence. Evidence for regulation in the GPDD depends on how the uncertainty is treated [Knape and de Valpine 2012 [V]](https://doi.org/10.1111/j.1461-0248.2011.01702.x) {mem}. Regulation is weak in many series [Ziebarth, Abbott and Ives 2010 [V]](https://doi.org/10.1111/j.1461-0248.2009.01393.x) {mem}, and strongly supported in others [Brook and Bradshaw 2006, Ecology 87:1445–1451 [V]](https://doi.org/10.1890/0012-9658(2006)87[1445:soefdd]2.0.co;2) {mem}.
- **Biased indicators.**
  - The Living Planet Index is biased by random fluctuations [Buschke et al. 2021, Nat. Ecol. Evol. 5:1145–1152 [V]](https://doi.org/10.1038/s41559-021-01494-0) {mem}, and does not measure abundance [Puurtinen, Elo and Kotiaho 2022, Nature 601:E14–E15 [V]](https://doi.org/10.1038/s41586-021-03708-8) {mem}.
  - Global vertebrate declines are concentrated in a few extreme clusters [Leung et al. 2020, Nature 588:267–271 [V]](https://doi.org/10.1038/s41586-020-2920-6) {mem}.
- **"No net loss" disputes.**
  - Assemblage time series show turnover above expectation but no systematic loss of local richness [Dornelas et al. 2014, Science 344:296–299 [V]](https://doi.org/10.1126/science.1248484) {abs}; likewise for more than 16,000 vegetation plots [Vellend et al. 2013, PNAS 110:19456–19459 [V]](https://doi.org/10.1073/pnas.1312779110) {abs}.
  - These were criticised on grounds of site selection, baselines and power [Gonzalez et al. 2016, Ecology 97:1949–1960 [V]](https://doi.org/10.1890/15-1759.1) {mem}.
  - Meanwhile, North American bird abundance fell by billions of individuals [Rosenberg et al. 2019, Science 366:120–124 [V]](https://doi.org/10.1126/science.aaw1313) {abs}. Local richness and regional abundance are different quantities, and models must say which they predict.
- **Occurrence data are biased** in space, time and taxon [Boakes et al. 2010, PLoS Biol. 8:e1000385 [V]](https://doi.org/10.1371/journal.pbio.1000385); [Meyer et al. 2015, Nat. Commun. 6:8221 [V]](https://doi.org/10.1038/ncomms9221); [Hughes et al. 2021, Ecography 44:1259–1269 [V]](https://doi.org/10.1111/ecog.05926). SDMs that do not model effort inherit these biases (Section 13).
- **Transferability and validation.**
  - SDMs and pressure–response models are validated mostly in space, not in time. Forecasts of change are seldom tested (Urban et al. 2016 [V](https://doi.org/10.1126/science.aad8466); Norberg et al. 2019).
  - Early warning signals give false positives in field data (Section 20).
  - Complex forecasters lose to the random walk on short series (Ward et al. 2014).
- **Identifiability.** Natural mortality in fisheries, dispersal kernels' tails and transmission rates in disease are poorly identified, yet they decide the answers. Interaction strengths in food webs are rarely measured, so community-matrix results rest on assumptions [Novak et al. 2016, Annu. Rev. Ecol. Evol. Syst. 47:409 [V]](https://doi.org/10.1146/annurev-ecolsys-032416-010215) {mem}.
- **Transients.** Ecological systems spend long periods in transients that equilibrium analyses ignore [Hastings et al. 2018, Science 361:eaat6412 [V]](https://doi.org/10.1126/science.aat6412) {mem}.
- **Software and licences.** Most reference implementations are GPL R packages or restrictively licensed (cppEDM: non-commercial). An MIT infrastructure must reimplement from the papers and use these only to generate reference values (derived here).

*Counts of markers.* By a search of this file, excluding the definitions in the opening Remark and this note: 327 V markers, 13 S markers and 51 M markers. V attests the bibliographic record, not every figure quoted from it; figures quoted from memory carry {mem}.


## Part 5. Biogeochemistry, Soils, Water and Aquatic Ecosystems

*Remark.* Every DOI cited here (256) was resolved this session through Crossref's REST API, queried by DOI alone, and its authors, year, venue, volume and pages compared with the citation; a record that did not match was corrected or dropped. Software licences were read from each repository's LICENSE file, from CRAN's package pages or from the provider's page; dataset terms from the provider's page where so marked. [V] attests the bibliographic record (or the licence or terms page) checked this session; [S] a secondary source only; [M] memory, unverified. The content code after a claim says what the claim rests on: {abs} the abstract (often read from the Crossref record), {txt} the full text (none here), {mem} memory. A [V] with {mem} means the paper exists as cited but the specific number or statement was not checked in it. Formulas from memory are marked (eq. M), and conclusions reached here are marked "derived here". The Part's subject is water, soil and carbon in motion: the models a city, a catchment or a coast needs beneath the services, risks and allocations the infrastructure already computes.

#### 1. Soil Organic Matter Models Are Linear Compartment Systems, and the Microbial-Explicit Alternatives Add Nonlinearity That Data Barely Constrain

##### Takeaway

Every widely used soil carbon model of the last forty years, CENTURY and DayCent, RothC and Yasso among them, is a linear, donor-controlled compartment system dx/dt = B u(t) + ξ(t) A K x, whose rates are scaled by empirical functions of temperature, moisture and clay. Its steady state, its transit-time distribution and its response to a change of inputs have closed forms, which makes the family a natural first target for the infrastructure and an exact test bed. The microbial-explicit models (MIMICS, the Millennial model, and their kin) replace first-order decay by Michaelis–Menten uptake by living biomass and pools that are, in principle, measurable fractions. They change qualitative behaviour (steady states that do not scale with inputs, oscillations, priming), but their parameters are weakly identified by the data that exist, and the soil carbon of Earth system models still disagrees by a factor of several between models.

##### Cited Findings

- CENTURY represents soil organic matter as active, slow and passive pools plus structural and metabolic litter, each decaying at first order with a maximum rate scaled by monthly temperature and moisture and, for the active pool, by soil texture; it was built to explain organic matter levels across the Great Plains grasslands [Parton et al. 1987, Soil Sci. Soc. Am. J. 51:1173–1179 [V]](https://doi.org/10.2136/sssaj1987.03615995005100050015x) {abs}. Its maximum decay rates are about 7.3 yr⁻¹ for the active pool (reduced by the factor 1 − 0.75 T, with T the silt-plus-clay fraction), 0.2 yr⁻¹ for the slow pool and 0.0045 yr⁻¹ for the passive pool (eq. M) {mem}.
- DayCent is the daily version of CENTURY with a multilayer land-surface submodel for water and temperature, and trace-gas modules for N₂O, NOₓ and CH₄ [Parton et al. 1998, Global Planet. Change 19:35–48 [V]](https://doi.org/10.1016/S0921-8181(98)00040-X) {abs}. The code is distributed by Colorado State University on request and is not open source [M] {mem}.
- RothC-26.3 has five pools (decomposable and resistant plant material DPM and RPM, microbial biomass BIO, humified organic matter HUM, inert organic matter IOM), monthly steps, and a temperature modifier a = 47.9/(1 + exp(106/(T + 18.3))), a topsoil-moisture-deficit modifier b and a cover modifier c; each active pool decays as Y = Y₀ exp(−abckt) with k = 10, 0.3, 0.66 and 0.02 yr⁻¹, and the ratio of CO₂ to (BIO + HUM) formed is x = 1.67 (1.85 + 1.60 exp(−0.0786 %clay)) (eq. M) [Coleman and Jenkinson 1996, in *Evaluation of Soil Organic Matter Models*, Springer, 237–246 [V]](https://doi.org/10.1007/978-3-642-61094-3_17) {mem}. Its conceptual basis is set out in [Jenkinson 1990, Phil. Trans. R. Soc. B 329:361–368 [V]](https://doi.org/10.1098/rstb.1990.0177) {abs}.
- Yasso (and Yasso07, Yasso15) divides litter by chemical solubility into acid-, water- and ethanol-soluble and non-soluble fractions (AWEN) plus humus, with a climate function of temperature and annual precipitation, and was fitted to litterbag data across continents [Liski et al. 2005, Ecol. Model. 189:168–182 [V]](https://doi.org/10.1016/j.ecolmodel.2005.03.005) {abs}; [Tuomi et al. 2009, Ecol. Model. 220:3362–3371 [V]](https://doi.org/10.1016/j.ecolmodel.2009.05.016) {abs}. Its default rates (about 0.66, 4.3, 0.35, 0.22 and 0.0033 yr⁻¹ for A, W, E, N and H) and the climate factor exp(β₁T + β₂T²)(1 − exp(γP)) are quoted from memory (eq. M) {mem}.
- The whole first-order family is one mathematical object: dx/dt = B u(t) + ξ(t) A K x(t), with A a transfer matrix whose columns sum to at most one in absolute value and K diagonal; the representation unifies some thirty published models and gives steady states and transit times in closed form [Sierra and Müller 2015, Ecol. Monogr. 85:505–524 [V]](https://doi.org/10.1890/15-0361.1) {abs}. The R package SoilR implements it (GPL-3) [Sierra et al. 2012, Geosci. Model Dev. 5:1045–1060 [V]](https://doi.org/10.5194/gmd-5-1045-2012) {abs}. Linear autonomous compartmental systems are absorbing continuous-time Markov chains, which gives the age and transit-time distributions exactly, as phase-type laws [Metzler and Sierra 2018, Math. Geosci. 50:1–34 [V]](https://doi.org/10.1007/s11004-017-9690-1) {abs}.
- The same matrix form is the basis of the proposal to make Earth system models' soil carbon traceable, decomposing its uncertainty into inputs, baseline residence time and environmental scalars [Luo et al. 2016, Global Biogeochem. Cycles 30:40–56 [V]](https://doi.org/10.1002/2015GB005239) {abs}.
- MIMICS represents litter decomposition by two microbial functional types (r- and K-selected) with temperature-sensitive Michaelis–Menten kinetics, and stabilisation by physical protection scaled by clay; it reproduced the global litter-decomposition dataset better than a first-order model [Wieder et al. 2014, Biogeosciences 11:3899–3917 [V]](https://doi.org/10.5194/bg-11-3899-2014) {abs}.
- A global microbial model reproduced observed soil carbon stocks better than the conventional models of CMIP5 and projected very different responses to warming, depending on how carbon-use efficiency responds to temperature [Wieder, Bonan and Allison 2013, Nat. Clim. Change 3:909–912 [V]](https://doi.org/10.1038/nclimate1951) {abs}; the dependence of warming responses on microbial physiology was shown with a simpler model earlier [Allison, Wallenstein and Bradford 2010, Nat. Geosci. 3:336–340 [V]](https://doi.org/10.1038/ngeo846) {abs}.
- The Millennial model replaces conceptual pools by measurable ones (particulate organic matter, low-molecular-weight carbon, aggregate carbon, mineral-associated organic matter and microbial biomass), with Langmuir sorption [Abramoff et al. 2018, Biogeochemistry 137:51–71 [V]](https://doi.org/10.1007/s10533-017-0409-7) {abs}; its second version improved global predictions of stocks [Abramoff et al. 2022, Soil Biol. Biochem. 164:108466 [V]](https://doi.org/10.1016/j.soilbio.2021.108466) {abs}. The division of soil carbon into particulate and mineral-associated fractions, which behave differently and saturate differently, is argued as the basis for management [Cotrufo et al. 2019, Nat. Geosci. 12:989–994 [V]](https://doi.org/10.1038/s41561-019-0484-6) {abs}.
- The persistence of soil organic matter is now understood as an ecosystem property (protection, access, microbial and physical context) rather than an intrinsic molecular recalcitrance [Schmidt et al. 2011, Nature 478:49–56 [V]](https://doi.org/10.1038/nature10386) {abs}; "humus" as a distinct chemical class is contested [Lehmann and Kleber 2015, Nature 528:60–68 [V]](https://doi.org/10.1038/nature16069) {abs}. Both undercut the pool definitions of CENTURY and RothC while leaving their linear dynamics serviceable.
- The soil carbon of CMIP5's Earth system models ranged from about 510 to 3,040 Pg C globally, against about 1,260 Pg C in the Harmonized World Soil Database, and most of the spread came from inputs and from the temperature and moisture sensitivities of decomposition [Todd-Brown et al. 2013, Biogeosciences 10:1717–1736 [V]](https://doi.org/10.5194/bg-10-1717-2013) {abs}.
- Radiocarbon data imply that Earth system models underestimate the age of soil carbon by a factor of about six, and so overestimate the sequestration potential of soils by nearly 40% this century [He et al. 2016, Science 353:1419–1424 [V]](https://doi.org/10.1126/science.aad4273) {abs}.
- The temperature sensitivity of decomposition is the key parameter of the soil-climate feedback and is confounded in experiments by substrate supply, protection and moisture [Davidson and Janssens 2006, Nature 440:165–173 [V]](https://doi.org/10.1038/nature04514) {abs}. The Lloyd–Taylor law R = R₁₀ exp[E₀ (1/(T_ref − T₀) − 1/(T − T₀))], with E₀ = 308.56 K, T₀ = 227.13 K and T_ref = 283.15 K, was fitted to soil respiration across sites [Lloyd and Taylor 1994, Funct. Ecol. 8:315–323 [V]](https://doi.org/10.2307/2389824) {mem} (eq. M). The Dual Arrhenius and Michaelis–Menten model (DAMM) puts moisture into the kinetics through diffusion of substrate and oxygen [Davidson et al. 2012, Glob. Change Biol. 18:371–384 [V]](https://doi.org/10.1111/j.1365-2486.2011.02546.x) {abs}.
- A review of the kinetics of carbon and nitrogen mineralisation, from first-order to microbial models, across scales, gives the common stoichiometric constraints [Manzoni and Porporato 2009, Soil Biol. Biochem. 41:1355–1379 [V]](https://doi.org/10.1016/j.soilbio.2009.02.031) {abs}; the uncertainty of soil carbon feedbacks is argued to be one of process representation as much as of parameters [Bradford et al. 2016, Nat. Clim. Change 6:751–758 [V]](https://doi.org/10.1038/nclimate3071) {abs}. Soils hold about 1,500 Pg C in the top metre, the largest terrestrial pool [Scharlemann et al. 2014, Carbon Manag. 5:81–91 [V]](https://doi.org/10.4155/cmt.13.77) {abs}.

##### Inferences

- **The linear family should be written once, as a foundation object.** A donor-controlled linear compartment system with environmental scalars is a general structure that names no object in nature; its steady state x* = −(ξAK)⁻¹Bu, its mean transit time Σx*/Σu, and its age and transit-time laws as phase-type distributions belong in a foundation. physis's `statistical_mechanics` already holds phase-type first passage and master equations, and tyche holds lifetime laws; the natural home is kinesis (systems as objects of inference) with the phase-type law borrowed from physis. derived here.
- **CENTURY, RothC and Yasso then become declared parameter sets on that object**, in a new domain of soils (or a module `soils` of geography until a domain is warranted), each with its pools, transfer coefficients and scalar functions cited to the equations of its source. Each would be held to SoilR's implementation of the same model on a constructed forcing. derived here.
- **Microbial models need a nonlinear template.** MIMICS and Millennial are reaction networks with Michaelis–Menten and Langmuir terms; physis's `chemistry` (mass action, kinetics of any form with a stiff split step) and kinesis's templates are the right carriers, and the domain would declare each model as a network. Their identifiability should be reported with kinesis's tools for "what a record identifies", since the literature does not. derived here.
- **A closed-form test exists for the microbial family** (derived here): in the two-pool model dS/dt = I − V B S/(K + S) + mB, dB/dt = εV B S/(K + S) − mB, the steady state is S* = mK/(εV − m), independent of the input I, and B* = εI/((1 − ε)m). A first-order model's steady state is proportional to I. The contrast is the cleanest check that an implementation has the right structure.
- **Order:** the linear compartment object in kinesis; RothC (simplest, monthly, widely used in inventories) and Yasso (litter chemistry, used in forest inventories) as declared models; CENTURY's soil submodel; then MIMICS and Millennial. Radiocarbon as a tracer (an additional decaying state with known atmospheric history) is a cheap extension that tests ages. derived here.

##### Gaps

- The functional forms of the temperature and moisture scalars differ between every model, and no comparison isolates their effect from that of pool structure on a common forcing.
- Microbial models are rarely fitted with quantified identifiability; carbon-use efficiency and its temperature response are measured inconsistently across methods.
- Deep soil carbon (below 30 cm or 1 m), permafrost carbon and erosion-driven lateral fluxes are outside most of these models.
- The RothC and Yasso coefficients quoted above are from memory and must be checked against the models' manuals before use; DayCent's licence could not be verified.

#### 2. Nitrous Oxide Is Estimated by Emission Factors in Inventories and by "Hole-in-the-Pipe" Kinetics in Models, and Both Miss the Hot Spots and Hot Moments That Dominate It

##### Takeaway

Nitrogen enters soils by fixation, deposition, fertiliser and manure, and leaves by plant uptake, leaching of nitrate, volatilisation of ammonia and gaseous losses from nitrification and denitrification. N₂O, the third greenhouse gas and the largest remaining ozone-depleting emission, is a small and variable fraction of those gaseous losses. Inventories (the IPCC's Tier 1) multiply nitrogen inputs by an emission factor of about one per cent; process models (DayCent, DNDC) split losses through the "hole in the pipe" by functions of water-filled pore space, nitrate, labile carbon and temperature. Neither predicts the spatial and temporal concentration of emissions in wet patches and after rain or thaw, which carry most of the flux. For the infrastructure, nitrogen is a coupled stoichiometric extension of the carbon compartment system plus a small set of rate functions; the urban relevance is through fertilised green space, stormwater nitrate and wastewater (§16).

##### Cited Findings

- Global N₂O sources were estimated at about 17 Tg N yr⁻¹ for 2007–2016 by bottom-up methods, with anthropogenic emissions rising, led by agriculture through fertiliser and manure; the budget combines inventories, process models and atmospheric inversions [Tian et al. 2020, Nature 586:248–256 [V]](https://doi.org/10.1038/s41586-020-2780-0) {abs}.
- The controls of soil N₂O are understood qualitatively (nitrification, denitrification, nitrifier denitrification; oxygen, water-filled pore space, nitrate, labile carbon, pH, temperature) but their interaction at the scale of soil aggregates makes emissions episodic and spatially skewed, so that models and inventories are poorly constrained [Butterbach-Bahl et al. 2013, Phil. Trans. R. Soc. B 368:20130122 [V]](https://doi.org/10.1098/rstb.2013.0122) {abs}.
- A synthesis of 846 field measurements underlay the emission factors used in inventories; emissions rose with nitrogen applied and depended on crop, soil texture, drainage and climate [Bouwman, Boumans and Batjes 2002, Global Biogeochem. Cycles 16:1058 [V]](https://doi.org/10.1029/2001GB001811) {abs}. The IPCC's 2006 Tier 1 default is 0.01 kg N₂O–N per kg N applied; the 2019 Refinement disaggregates it by climate and nitrogen source [M] {mem}.
- The nitrification and denitrification submodels of CENTURY and DayCent express N₂O from nitrification as a fraction of the nitrification rate, itself a function of ammonium, water-filled pore space, temperature and pH, and denitrification from the lesser of nitrate and respiration limits times a function of water-filled pore space [Parton et al. 1996, Global Biogeochem. Cycles 10:401–412 [V]](https://doi.org/10.1029/96GB01455) {abs}; the ratio of N₂ to N₂O is modelled as a function of the nitrate-to-respiration ratio and water-filled pore space [Del Grosso et al. 2000, Global Biogeochem. Cycles 14:1045–1060 [V]](https://doi.org/10.1029/1999GB001225) {abs}.
- DNDC (DeNitrification–DeComposition) drives N₂O by rainfall events, with an anaerobic balloon that splits the soil into aerobic and anaerobic fractions by redox potential [Li, Frolking and Frolking 1992, J. Geophys. Res. 97:9759–9776 [V]](https://doi.org/10.1029/92JD00509) {abs}.
- Simplified denitrification models are mostly a potential rate multiplied by reduction functions of nitrate, water and temperature; the published forms differ widely and their parameters are rarely transferable [Heinen 2006, Geoderma 133:444–463 [V]](https://doi.org/10.1016/j.geoderma.2005.06.010) {abs}.
- Denitrification occurs across landscapes and waterscapes, concentrated in hot spots and hot moments, and is one of the least well constrained fluxes of the nitrogen cycle [Seitzinger et al. 2006, Ecol. Appl. 16:2064–2090 [V]](https://doi.org/10.1890/1051-0761(2006)016[2064:DALAWA]2.0.CO;2) {abs}.
- Human creation of reactive nitrogen exceeded natural terrestrial fixation by the 1990s, and the cascade of reactive nitrogen through air, soil and water couples agriculture to coastal eutrophication and N₂O [Galloway et al. 2004, Biogeochemistry 70:153–226 [V]](https://doi.org/10.1007/s10533-004-0370-0) {abs}.
- Coupling nitrogen to carbon in a land model strongly reduced its CO₂-fertilisation sink, since nitrogen limits the extra growth [Thornton et al. 2007, Global Biogeochem. Cycles 21:GB4018 [V]](https://doi.org/10.1029/2006GB002868) {abs}; global carbon–nitrogen interactions in land models remain a major source of spread in projected sinks [Zaehle 2013, Phil. Trans. R. Soc. B 368:20130125 [V]](https://doi.org/10.1098/rstb.2013.0125) {abs}.

##### Inferences

- **Nitrogen is stoichiometry on the carbon compartments.** Each soil pool carries a C:N ratio; mineralisation and immobilisation follow from decay and the microbial C:N, which is how CENTURY couples them. In the compartment object of §1, nitrogen is a second linear system driven by the first, with a nonlinear switch (immobilisation limited by mineral nitrogen). That switch makes the coupled system piecewise linear; kinesis's flows with events carry it. derived here.
- **The gaseous split is a set of rate functions of water-filled pore space, nitrate, labile carbon and temperature**, declared by each model and cited to its equations. They need the soil water state (§4, §5) at a daily step: N₂O cannot be modelled without the soil hydrology, which is why DayCent has a land-surface submodel. derived here.
- **An inventory module and a process module should be kept apart.** The industrial-ecology domain's `emissions` already carries activity × factor entries after the GPC; the Tier 1 N₂O factor and its 2019 disaggregation are an inventory's, to be declared there with their table and page, as `treatment.hpp` does for waste. A process model would live with soils. derived here.
- **Urban relevance:** fertilised lawns and sports fields, nitrate in stormwater and the N₂O of wastewater treatment (§16) are the city's nitrogen fluxes; a city's inventory currently takes them as factors.

##### Gaps

- No process model predicts field N₂O well at the daily scale; skill is modest even at annual scale, and the parameters of the water-filled pore space functions are site-specific.
- Nitrifier denitrification, chemodenitrification and the emissions from freeze–thaw are absent or crudely represented in most models.
- The Tier 1 values for 2006 and the 2019 Refinement are quoted from memory here and must be read from the IPCC tables before use.

#### 3. The Global Carbon Budget Is an Accounting Identity Closed by an Imbalance Term, Whose Land-Use Flux and Land and Ocean Sinks Come From Model Ensembles

##### Takeaway

The Global Carbon Budget is not one model but an identity, E_FOS + E_LUC = G_ATM + S_OCEAN + S_LAND + B_IM, each term estimated independently: fossil emissions from energy statistics, land-use emissions from bookkeeping models, the atmospheric growth from measured concentrations, the ocean sink from ocean biogeochemistry models and observation-based products of surface CO₂ fugacity, the land sink from dynamic global vegetation models, and the imbalance as the residual. For a city or a region the same identity is the template of a carbon account, and the global terms are the boundary within which a city's accounts sit. The infrastructure can hold the identity, the bookkeeping model and the reduced impulse-response models exactly; it should take the sinks from the published ensembles rather than reproduce the ensembles.

##### Cited Findings

- In the 2024 edition, for the year 2023: fossil emissions 10.1 ± 0.5 GtC yr⁻¹ (10.3 without the cement carbonation sink), land-use change emissions 1.0 ± 0.7 GtC yr⁻¹, atmospheric growth 5.9 ± 0.2 GtC yr⁻¹ (2.79 ppm yr⁻¹), ocean sink 2.9 ± 0.4 GtC yr⁻¹, land sink 2.3 ± 1.0 GtC yr⁻¹ and a near-zero imbalance (−0.02 GtC yr⁻¹); the atmosphere averaged 419.31 ppm. The budget names three persistent problems: the uncertainty of land-use emissions, low agreement on the northern extratropical land flux, and a discrepancy between methods on the mean ocean sink. Uncertainties are ±1σ. Data are at doi:10.18160/GCP-2024 [Friedlingstein et al. 2025, Earth Syst. Sci. Data 17:965–1039 [V]](https://doi.org/10.5194/essd-17-965-2025) {abs}; the methods are those of the 2023 edition updated [Friedlingstein et al. 2023, Earth Syst. Sci. Data 15:5301–5369 [V]](https://doi.org/10.5194/essd-15-5301-2023) {abs}.
- Land-use emissions come from bookkeeping models, which track the carbon of each land-use transition through response curves of vegetation and soil after clearing, harvest or abandonment: H&N [Houghton and Nassikas 2017, Global Biogeochem. Cycles 31:456–472 [V]](https://doi.org/10.1002/2016GB005546) {abs}, BLUE [Hansis et al. 2015, Global Biogeochem. Cycles 29:1230–1246 [V]](https://doi.org/10.1002/2014GB004997) {abs} and OSCAR [Gasser et al. 2020, Biogeosciences 17:4075–4101 [V]](https://doi.org/10.5194/bg-17-4075-2020) {abs}. They differ mainly in land-use data and in what counts as an anthropogenic flux; they are also the logic of a city's land-cover carbon account.
- The ocean sink from observation-based products interpolates measurements of surface fCO₂ (SOCAT) by neural networks or other methods and computes the flux as F = k K₀ (pCO₂,w − pCO₂,a) [Landschützer, Gruber and Bakker 2016, Global Biogeochem. Cycles 30:1396–1417 [V]](https://doi.org/10.1002/2015GB005359) {abs}; a harmonised ensemble of such products is SeaFlux [Fay et al. 2021, Earth Syst. Sci. Data 13:4693–4710 [V]](https://doi.org/10.5194/essd-13-4693-2021) {abs}. The climatology of surface pCO₂ preceded them [Takahashi et al. 2009, Deep-Sea Res. II 56:554–577 [V]](https://doi.org/10.1016/j.dsr2.2008.12.009) {abs}.
- The gas-transfer velocity is commonly k = 0.251 ⟨U₁₀²⟩ (Sc/660)^(−1/2) in cm h⁻¹ with U₁₀ in m s⁻¹ (eq. M) [Wanninkhof 2014, Limnol. Oceanogr. Methods 12:351–362 [V]](https://doi.org/10.4319/lom.2014.12.351) {mem}; the choice of k and the correction for the temperature of the skin layer change the flux by tens of per cent, and revised estimates were found consistent with the ocean's carbon inventory [Watson et al. 2020, Nat. Commun. 11:4422 [V]](https://doi.org/10.1038/s41467-020-18203-3) {abs}. The discrepancy between models and products is examined in [Hauck et al. 2020, Front. Mar. Sci. 7:571720 [V]](https://doi.org/10.3389/fmars.2020.571720) {abs}.
- An interior inventory from GLODAPv2 gave an oceanic uptake of anthropogenic CO₂ of 34 ± 4 Pg C between 1994 and 2007 [Gruber et al. 2019, Science 363:1193–1199 [V]](https://doi.org/10.1126/science.aau5153) {abs}.
- The response of atmospheric CO₂ to a pulse emission is well approximated by a sum of exponentials plus a constant; the multi-model fit used for greenhouse-gas metrics is IRF(t) = a₀ + Σᵢ aᵢ exp(−t/τᵢ) with a₀ = 0.2173, a = (0.2240, 0.2824, 0.2763) and τ = (394.4, 36.54, 4.304) years (eq. M) [Joos et al. 2013, Atmos. Chem. Phys. 13:2793–2825 [V]](https://doi.org/10.5194/acp-13-2793-2013) {mem}.
- Regional trends of land and ocean sinks from the ensembles of models used by the budget are documented for 1990–2009 in [Sitch et al. 2015, Biogeosciences 12:653–679 [V]](https://doi.org/10.5194/bg-12-653-2015) {abs}.

##### Inferences

- **The identity and its terms are data, not a model**: a module that reads the budget's tables (ICOS Carbon Portal, CC BY 4.0) and checks the identity year by year belongs in the data library with a fixture of a few decades, and the residual B_IM is its first check. derived here.
- **A bookkeeping model is a convolution** of transitions with response curves, which is a linear system with a known kernel: exactly computable, and the natural core of a city's land-cover carbon account (the ecology domain's `ecosystems` holds InVEST's static carbon pools; a bookkeeping model gives their dynamics after change). It belongs in the ecology domain beside `ecosystems`, its response curves declared. derived here.
- **The impulse response is a closed-form test** for any carbon cycle model the infrastructure builds and is what an urban carbon account needs to translate emissions into concentration and warming; it belongs in the climate domain beside `energy_balance`, with the coefficients read from the paper (not from memory). derived here.
- **The air–sea flux formula is the shared core** of the ocean sink, of lakes' gas exchange (§12) and of coastal carbon (§15): F = k K₀ ΔpCO₂, with K₀ from Weiss (1974) and k from a declared wind law; it belongs with the carbonate system (§14) in oceanography's planned `biogeochemistry`, and the air–sea bridge would own the transfer velocity. derived here.

##### Gaps

- The budget's imbalance is small on average but up to about 1 GtC yr⁻¹ year to year; the land sink is a model ensemble, not a measurement, and its northern extratropical partition disagrees with inversions.
- The ocean sink differs between models and observation-based products by roughly 0.5 GtC yr⁻¹ or more in recent years; the cause (models' circulation, products' sampling, skin effects) is open.
- Lateral fluxes (rivers carrying carbon to the sea, trade in food and wood) blur the land–ocean partition and matter for city accounts.
- The Joos coefficients and the Wanninkhof constant above are from memory and must be checked against the papers.

#### 4. Land-Surface Models Share One Set of Conservation Laws and Differ in Hundreds of Parameterisations, and Simple Empirical Benchmarks Still Beat Them on Turbulent Fluxes

##### Takeaway

A land-surface model closes the surface energy balance R_n = H + λE + G and the water balance ΔS = P − E − R at each grid cell and time step, with soil water moved by Richards' equation, heat by conduction, and vegetation exchanging carbon and water through stomata coupled to photosynthesis. Manabe's bucket (1969) holds the essence in one store; CLM, JULES and Noah-MP add layered soils, snow, canopy radiation, plant hydraulics, carbon and nitrogen cycles, crops, lakes and urban tiles, in tens to hundreds of thousands of lines of Fortran. Their structure is modular in name but rarely in code, and in controlled benchmarks they predict sensible heat flux worse than a linear regression on downward shortwave radiation. For the infrastructure, the right first object is the bucket and its exact properties, then a single column with Richards' equation and Penman–Monteith (§5), each held to analytic solutions, rather than any port of a full model.

##### Cited Findings

- Manabe's land surface was a single soil-moisture store of field capacity 15 cm: evaporation equal to potential evaporation times β = min(1, W/(0.75 W_fc)), and runoff whenever the store overflows (eq. M) [Manabe 1969, Mon. Weather Rev. 97:739–774 [V]](https://doi.org/10.1175/1520-0493(1969)097<0739:CATOC>2.3.CO;2) {mem}.
- The evolution of land-surface schemes from the bucket through biophysical (SiB, BATS) to biogeochemical and ecological generations is reviewed in [Pitman 2003, Int. J. Climatol. 23:479–510 [V]](https://doi.org/10.1002/joc.893) {abs}.
- The Community Land Model version 5 (in the CTSM code base) adds plant hydraulics, a revised nitrogen cycle, crops, dry surface layer resistance and a new snow scheme; its benchmarking showed improvements against many observations and that forcing uncertainty is comparable to the improvement between versions [Lawrence et al. 2019, J. Adv. Model. Earth Syst. 11:4245–4287 [V]](https://doi.org/10.1029/2018MS001583) {abs}. Code: github.com/ESCOMP/CTSM (licence: see §"Test Cases"; verified there).
- JULES, the Met Office land model, is described in two parts, energy and water fluxes [Best et al. 2011, Geosci. Model Dev. 4:677–699 [V]](https://doi.org/10.5194/gmd-4-677-2011) {abs} and carbon fluxes and vegetation dynamics [Clark et al. 2011, Geosci. Model Dev. 4:701–722 [V]](https://doi.org/10.5194/gmd-4-701-2011) {abs}. Its code is available under a Met Office licence after registration, not an open-source licence [S] {mem}.
- Noah-MP offers multiple options for each process (canopy resistance, runoff, soil moisture factor for stomata, snow, frozen soil), so that structural choices can be tested in one framework [Niu et al. 2011, J. Geophys. Res. 116:D12109 [V]](https://doi.org/10.1029/2010JD015139) {abs}; [Yang et al. 2011, J. Geophys. Res. 116:D12110 [V]](https://doi.org/10.1029/2010JD015140) {abs}.
- In the PLUMBER benchmark at 20 flux towers, state-of-the-art land models were outperformed for sensible heat by an instantaneous linear regression on downward shortwave radiation, and for latent heat by slightly more complex empirical models [Best et al. 2015, J. Hydrometeorol. 16:1425–1442 [V]](https://doi.org/10.1175/JHM-D-14-0158.1) {abs}; the second round extended the test to many more sites and models [Abramowitz et al. 2024, Biogeosciences 21:5517–5538 [V]](https://doi.org/10.5194/bg-21-5517-2024) {abs}.
- ILAMB scores land models against observations across variables and scales with a declared scoring system [Collier et al. 2018, J. Adv. Model. Earth Syst. 10:2731–2754 [V]](https://doi.org/10.1029/2018MS001354) {abs}.
- Hydrologic processes in Earth system models (lateral flow, groundwater, heterogeneity, human water use) lag behind hydrology's understanding, and a unified, modular representation is advocated [Clark et al. 2015, Water Resour. Res. 51:5929–5956 [V]](https://doi.org/10.1002/2015WR017096) {abs}; the growth of complexity in land models and the case for structures that admit testing are argued in [Fisher and Koven 2020, J. Adv. Model. Earth Syst. 12:e2018MS001453 [V]](https://doi.org/10.1029/2018MS001453) {abs}.
- Photosynthesis in nearly every land model is the biochemical model of the C₃ leaf, the minimum of Rubisco-limited and electron-transport-limited rates [Farquhar, von Caemmerer and Berry 1980, Planta 149:78–90 [V]](https://doi.org/10.1007/BF00386231) {abs}.
- Water in unsaturated soil follows Richards' equation, ∂θ/∂t = ∂/∂z [K(θ) (∂ψ/∂z + 1)] − S [Richards 1931, Physics 1:318–333 [V]](https://doi.org/10.1063/1.1745010) {mem}, closed by retention and conductivity curves: van Genuchten's S_e = [1 + (α|h|)ⁿ]^(−m), m = 1 − 1/n, with Mualem's K = K_s S_e^(1/2) [1 − (1 − S_e^(1/m))^m]² [van Genuchten 1980, Soil Sci. Soc. Am. J. 44:892–898 [V]](https://doi.org/10.2136/sssaj1980.03615995004400050002x) {abs}, or Clapp and Hornberger's power laws ψ = ψ_s (θ/θ_s)^(−b), K = K_s (θ/θ_s)^(2b+3) [Clapp and Hornberger 1978, Water Resour. Res. 14:601–604 [V]](https://doi.org/10.1029/WR014i004p00601) {mem}. Infiltration into a ponded surface has Green and Ampt's closed form [Green and Ampt 1911, J. Agric. Sci. 4:1–24 [V]](https://doi.org/10.1017/S0021859600001441) {mem}.
- The effect of vertically resolving soil biogeochemistry, and of alternative decomposition models, on the carbon dynamics of a land model was shown to be first-order [Koven et al. 2013, Biogeosciences 10:7109–7131 [V]](https://doi.org/10.5194/bg-10-7109-2013) {abs}.

##### Inferences

- **A land-surface column is a composition of balance laws that the infrastructure already partly holds.** physis's `continuum` has heat conduction as a balance law conservative to rounding, with the law kept apart from calx's θ-method; Richards' equation is a nonlinear diffusion of the same form (with a gravity term and a source), and the bucket is a single store with a threshold. What is missing is the soil-physics content (retention and conductivity laws, the surface energy balance, stomatal conductance), which names objects in nature and belongs to a domain. derived here.
- **Where:** a new domain `hydrology` (a bridge over geography and meteorology, as geography's README already names as a candidate bridge) would hold the column, the bucket and the catchment models of §6; soil physics could be its module or a field `soils` at height 0. Photosynthesis (Farquhar) belongs to physiology's planned `plants` or to ecology's `ecosystems`; the land model composes them. derived here.
- **Benchmarks first:** PLUMBER's lesson is that every land model the infrastructure writes should be scored against the empirical benchmarks (linear regression on shortwave; a cluster-plus-regression model) at FLUXNET sites before it is believed. tyche holds regression and kinesis holds "a forecaster with no law"; the benchmark is cheap. derived here.
- **Do not port CLM or JULES.** Their size, licences (JULES's is not open) and Fortran coupling would overwhelm the libraries' design. Where a full model is needed, the API should run it as an external engine and read its output with provenance, as the Earth Atlas runs Pangu-Weather. derived here.

##### Gaps

- Land models' sensible and latent heat are worse than simple empirical models at the hourly scale; why (energy-balance non-closure of the observations, parameter error, structural error) is unresolved.
- The soil-hydraulic parameters come from pedotransfer functions of texture whose uncertainty is large and rarely propagated.
- Urban tiles (CLM's urban model, JULES's MORUSES, Noah-MP's coupling to urban canopy models) are simple slab representations; their hydrology (sealed surfaces, drains) is crude.
- The bucket's numbers (15 cm, 0.75) and the licence of JULES are quoted from memory.

#### 5. Penman–Monteith Is the Physical Core of Evapotranspiration, and Priestley–Taylor and Budyko's Curve Are Its Energy-Limited and Long-Term Reductions

##### Takeaway

Evapotranspiration joins the energy and water balances and is the flux by which vegetation cools cities. Penman (1948) combined the energy balance with aerodynamic transfer to eliminate the surface temperature; Monteith (1965) added a surface (stomatal) resistance. The result, λE = [Δ(R_n − G) + ρ_a c_p D/r_a] / [Δ + γ(1 + r_s/r_a)], is exact under its linearisation of the saturation curve. Priestley and Taylor dropped the aerodynamic term and multiplied the equilibrium evaporation by α ≈ 1.26, valid for wet surfaces at large scale. Budyko's framework treats long-term mean evapotranspiration as a function of the aridity index alone, bounded by the energy and water limits, with one-parameter forms (Fu, Zhang) that InVEST, and so the infrastructure's ecology domain, already uses. Potential evapotranspiration formulae based on temperature alone overstate drying under warming.

##### Cited Findings

- Penman's combination equation for open water, bare soil and grass removed the need for surface temperature by linearising the saturation vapour pressure curve [Penman 1948, Proc. R. Soc. A 193:120–145 [V]](https://doi.org/10.1098/rspa.1948.0037) {mem}. Monteith's addition of a surface resistance (Monteith 1965, *Symp. Soc. Exp. Biol.* 19:205–234) gives the Penman–Monteith equation (eq. M) [M] {mem}.
- The FAO-56 reference evapotranspiration for a hypothetical grass (height 0.12 m, r_s = 70 s m⁻¹, albedo 0.23) at a daily step is ET₀ = [0.408 Δ (R_n − G) + γ (900/(T + 273)) u₂ (e_s − e_a)] / [Δ + γ(1 + 0.34 u₂)] in mm d⁻¹ (eq. M), with crop coefficients for other surfaces (Allen et al. 1998, FAO Irrigation and Drainage Paper 56) [M] {mem}. FAO-56 gives worked examples with intermediate values, which make exact fixtures.
- Priestley and Taylor found that over saturated surfaces at large scale, evaporation is about 1.26 times the equilibrium rate Δ/(Δ + γ)(R_n − G) [Priestley and Taylor 1972, Mon. Weather Rev. 100:81–92 [V]](https://doi.org/10.1175/1520-0493(1972)100<0081:OTAOSH>2.3.CO;2) {abs}.
- Hargreaves' temperature-based reference evapotranspiration, ET₀ = 0.0023 R_a (T + 17.8) √(T_max − T_min) with R_a in equivalent evaporation (eq. M), was fitted to lysimeter data [Hargreaves and Samani 1985, Appl. Eng. Agric. 1:96–99 [V]](https://doi.org/10.13031/2013.26773) {mem}.
- Budyko's curve (Budyko 1974, *Climate and Life*), E/P = {φ tanh(1/φ) [1 − exp(−φ)]}^(1/2) with φ = E_p/P (eq. M), tends to E = E_p when φ → 0 and to E = P when φ → ∞ [M] {mem}. Zhang's one-parameter form, fitted to more than 250 catchments, separates forested from grassed catchments by its parameter w [Zhang, Dawes and Walker 2001, Water Resour. Res. 37:701–708 [V]](https://doi.org/10.1029/2000WR900325) {abs}. Fu's form E/P = 1 + φ − (1 + φ^ω)^(1/ω) (Fu 1981, in Chinese) was derived analytically under assumptions on the partial derivatives, and shown equivalent to another form by [Yang et al. 2008, Water Resour. Res. 44:W03410 [V]](https://doi.org/10.1029/2007WR006135) {abs}. The ecology domain's `ecosystems` implements Fu's form with ω = Z·AWC/P + 1.25 after InVEST (read in `services.hpp` this session).
- The global land evapotranspiration trend declined after 1998 as moisture supply limited it in the Southern Hemisphere, estimated from flux towers upscaled by machine learning [Jung et al. 2010, Nature 467:951–954 [V]](https://doi.org/10.1038/nature09396) {abs}.
- Potential evapotranspiration formulae that depend on temperature, or that hold surface resistance fixed under rising CO₂, project continental drying that energy-based and model-consistent estimates do not show [Milly and Dunne 2016, Nat. Clim. Change 6:946–949 [V]](https://doi.org/10.1038/nclimate3046) {abs}.
- Global evapotranspiration products include GLEAM (Priestley–Taylor with a stress factor and interception) [Martens et al. 2017, Geosci. Model Dev. 10:1903–1925 [V]](https://doi.org/10.5194/gmd-10-1903-2017) {abs} and MODIS MOD16 (Penman–Monteith with resistances from remote sensing) [Mu, Zhao and Running 2011, Remote Sens. Environ. 115:1781–1800 [V]](https://doi.org/10.1016/j.rse.2011.02.019) {abs}.
- FLUXNET2015 holds over 1,500 site-years from 212 eddy-covariance sites, processed by the ONEFlux pipeline (gap-filling, partitioning of net ecosystem exchange into photosynthesis and respiration, uncertainty) [Pastorello et al. 2020, Sci. Data 7:225 [V]](https://doi.org/10.1038/s41597-020-0534-3) {abs}. Night-time partitioning follows [Reichstein et al. 2005, Glob. Change Biol. 11:1424–1439 [V]](https://doi.org/10.1111/j.1365-2486.2005.001002.x) {abs}. Eddy-covariance fluxes typically fail to close the energy balance by 10–30% [Wilson et al. 2002, Agric. For. Meteorol. 113:223–243 [V]](https://doi.org/10.1016/S0168-1923(02)00109-0) {abs}.

##### Inferences

- **Penman–Monteith, Priestley–Taylor and Hargreaves are closed-form functions** of declared meteorological inputs and need the saturation vapour pressure, its slope, the psychrometric constant and net radiation; they name a surface and belong to the proposed hydrology domain (or meteorology, which owns the atmosphere near the ground), with FAO-56's worked examples as fixtures. physis's `units` and the SI constants are already there. derived here.
- **The Budyko family is a closed-form test of every water-balance model**: a model's long-term E/P must lie under min(1, φ); Fu's form has the exact limits E/P → 0 at ω = 1 and E/P → min(1, φ) as ω → ∞ (derived here). The ecology domain's `ecosystems` already implements Fu; the general curve should move to the hydrology domain and `ecosystems` should call it, so that it is written once. derived here.
- **Net radiation and the Sun** are available: astronomy gives the Sun's position and the Earth Atlas computes insolation; what is missing is the clear-sky radiation and the long-wave terms (FAO-56's R_so and R_nl), which are part of the evapotranspiration module. derived here.
- **Urban evapotranspiration** (trees, lawns, green roofs) is the bridge from these formulae to design: the urban-science domain would compose them with surface fractions; the cooling by evaporation is a term in the urban energy balance. derived here.

##### Gaps

- The Budyko parameter ω (or w) carries everything the aridity index does not (seasonality, vegetation, soils, storage) and is fitted, not predicted; its controls are debated.
- Stomatal resistance under rising CO₂, drought and heat is uncertain, and so are the projections of evapotranspiration.
- Eddy-covariance non-closure biases every model calibrated to towers; how to correct it (by Bowen ratio or otherwise) is unresolved.
- Monteith (1965), Budyko (1974), Fu (1981) and FAO-56 are cited from memory; their equations should be checked against the originals before use.

#### 6. Conceptual Rainfall–Runoff Models Are Small Systems of Nonlinear Reservoirs Whose Structure Discharge Alone Cannot Determine, and Networks Trained on Large Samples Now Outperform Them

##### Takeaway

HBV, GR4J, TOPMODEL, the soil-water parts of SWAT and PRMS, VIC and mHM all route rain and snowmelt through a few stores (snow, soil moisture, fast and slow groundwater, a channel) whose outflows are nonlinear functions of storage; they differ in the functions and in how parameters are tied to the landscape. Each is a low-dimensional ordinary differential equation forced by precipitation and potential evaporation, solved on a daily step, usually by explicit operator splitting. Equifinality (many parameter sets and many structures fit the same hydrograph) is the field's central methodological fact, and modular frameworks (FUSE, MARRMoT, SUMMA) exist to test structures. Since 2019 one long short-term memory network trained on hundreds of basins outperforms basin-calibrated conceptual models in ungauged and gauged prediction. For the infrastructure, these models are the most valuable single gap in the dynamics of nature: they are small, exactly specifiable, well benchmarked on open data (CAMELS, Caravan), and they are what flood, drought and water supply in cities need.

##### Cited Findings

- HBV-96 couples a degree-day snow routine, a soil-moisture routine in which the fraction of rain recharging the response store is (SM/FC)^β and actual evaporation falls linearly below a threshold of soil moisture, and a response routine of an upper non-linear and a lower linear store with a triangular routing filter [Lindström et al. 1997, J. Hydrol. 201:272–288 [V]](https://doi.org/10.1016/S0022-1694(97)00041-3) {abs}. HBV-light, its teaching version, is freely distributed but closed-source [Seibert and Vis 2012, Hydrol. Earth Syst. Sci. 16:3315–3325 [V]](https://doi.org/10.5194/hess-16-3315-2012) {abs}.
- GR4J has four parameters (production store capacity X1, groundwater exchange X2, routing store capacity X3, unit-hydrograph time base X4), with closed-form daily updates: net rain into the production store P_s = X1 (1 − (S/X1)²) tanh(P_n/X1) / (1 + (S/X1) tanh(P_n/X1)), percolation S{1 − [1 + (4S/9X1)⁴]^(−1/4)}, 90% of effective rain through one unit hydrograph into the routing store and 10% through another directly, routing outflow R{1 − [1 + (R/X3)⁴]^(−1/4)} and exchange X2 (R/X3)^(7/2) (eq. M) [Perrin, Michel and Andréassian 2003, J. Hydrol. 279:275–289 [V]](https://doi.org/10.1016/S0022-1694(03)00225-7) {mem}. The GR family is implemented in the R package airGR (GPL-2, on CRAN), with example catchment data [Coron et al. 2017, Environ. Model. Softw. 94:166–171 [V]](https://doi.org/10.1016/j.envsoft.2017.05.002) {abs}.
- TOPMODEL distributes saturation deficit by the topographic index ln(a/tan β), assuming exponential decline of transmissivity with depth and quasi-steady saturated flow, so that local deficit is D_i = D̄ + m(γ − λ_i) and baseflow Q_b ∝ exp(−D̄/m) (eq. M) [Beven and Kirkby 1979, Hydrol. Sci. Bull. 24:43–69 [V]](https://doi.org/10.1080/02626667909491834) {abs}.
- SWAT is a semi-distributed, daily, basin-scale model of hydrology, sediment, nutrients and pesticides over hydrologic response units, with surface runoff by the SCS curve number Q = (P − I_a)²/(P − I_a + S), I_a = 0.2 S, S = 25.4 (1000/CN − 10) mm (eq. M) [Arnold et al. 1998, J. Am. Water Resour. Assoc. 34:73–89 [V]](https://doi.org/10.1111/j.1752-1688.1998.tb05961.x) {abs}. Its successor SWAT+ is distributed by Texas A&M and the USDA; its licence was not verified [M].
- VIC represents sub-grid variability of soil moisture capacity by a distribution (the variable infiltration capacity curve i = i_m [1 − (1 − A)^(1/b)]) and nonlinear baseflow (ARNO), and solves the energy balance [Liang et al. 1994, J. Geophys. Res. 99:14415–14428 [V]](https://doi.org/10.1029/94JD00483) {abs} (eq. M for the curve); version 5 restructured the code with a separate driver [Hamman et al. 2018, Geosci. Model Dev. 11:3481–3496 [V]](https://doi.org/10.5194/gmd-11-3481-2018) {abs}.
- PRMS-IV is the USGS's modular deterministic watershed model, distributed in the public domain [Markstrom et al. 2015, USGS Techniques and Methods 6-B7 [V]](https://doi.org/10.3133/tm6B7) {abs}.
- mHM's multiscale parameter regionalisation computes parameters at a fine scale from soil, land cover and terrain by transfer functions with global coefficients, then upscales them, so that fluxes are consistent across scales and parameters transfer to ungauged basins [Samaniego, Kumar and Attinger 2010, Water Resour. Res. 46:W05523 [V]](https://doi.org/10.1029/2008WR007327) {abs}; [Kumar, Samaniego and Attinger 2013, Water Resour. Res. 49:360–379 [V]](https://doi.org/10.1029/2012WR012195) {abs}.
- Model structures can be assembled from interchangeable components and compared: FUSE [Clark et al. 2008, Water Resour. Res. 44:W00B02 [V]](https://doi.org/10.1029/2007WR006735) {abs}; MARRMoT, 46 conceptual models in one toolbox [Knoben et al. 2019, Geosci. Model Dev. 12:2463–2480 [V]](https://doi.org/10.5194/gmd-12-2463-2019) {abs}; SUMMA, process-based with a choice of process representations and numerical methods [Clark et al. 2015, Water Resour. Res. 51:2498–2514 [V]](https://doi.org/10.1002/2015WR017198) {abs}; the history of the quest for physical realism is in [Clark et al. 2017, Hydrol. Earth Syst. Sci. 21:3427–3440 [V]](https://doi.org/10.5194/hess-21-3427-2017) {abs}.
- Many parameter sets and structures are equally acceptable given the data (equifinality) [Beven 2006, J. Hydrol. 320:18–36 [V]](https://doi.org/10.1016/j.jhydrol.2005.07.007) {abs}; getting right answers for the right reasons needs measurements beyond discharge [Kirchner 2006, Water Resour. Res. 42:W03S04 [V]](https://doi.org/10.1029/2005WR004362) {abs}. A catchment whose discharge depends on storage alone can be characterised by inverting the recession, dQ/dt = g(Q)(P − E − Q), "doing hydrology backward" [Kirchner 2009, Water Resour. Res. 45:W02429 [V]](https://doi.org/10.1029/2008WR006912) {abs}.
- Skill is measured by the Nash–Sutcliffe efficiency NSE = 1 − Σ(Q_s − Q_o)²/Σ(Q_o − Q̄_o)² [Nash and Sutcliffe 1970, J. Hydrol. 10:282–290 [V]](https://doi.org/10.1016/0022-1694(70)90255-6) {mem} and the Kling–Gupta efficiency KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²], which decomposes the error into correlation, variability and bias [Gupta et al. 2009, J. Hydrol. 377:80–91 [V]](https://doi.org/10.1016/j.jhydrol.2009.08.003) {abs}. A KGE of −0.41 corresponds to the mean-flow benchmark, not 0 as for NSE [Knoben, Freer and Woods 2019, Hydrol. Earth Syst. Sci. 23:4323–4331 [V]](https://doi.org/10.5194/hess-23-4323-2019) {abs}. Guidelines for "satisfactory" values are in [Moriasi et al. 2007, Trans. ASABE 50:885–900 [V]](https://doi.org/10.13031/2013.23153) {abs}.
- A single LSTM trained on 531 CAMELS basins with meteorological series and static attributes outperformed a set of benchmark hydrological models calibrated regionally and also those calibrated basin by basin [Kratzert et al. 2019, Hydrol. Earth Syst. Sci. 23:5089–5110 [V]](https://doi.org/10.5194/hess-23-5089-2019) {abs}. What hydrological science contributes in the age of such models is debated in [Nearing et al. 2021, Water Resour. Res. 57:e2020WR028091 [V]](https://doi.org/10.1029/2020WR028091) {abs}.
- Twenty-three unsolved problems of hydrology were set by a community process, among them scale, heterogeneity, the role of humans and prediction under change [Blöschl et al. 2019, Hydrol. Sci. J. 64:1141–1158 [V]](https://doi.org/10.1080/02626667.2019.1620507) {abs}.
- Integrated surface–subsurface models solve three-dimensional variably saturated flow with overland flow as a boundary condition (ParFlow) [Kollet and Maxwell 2006, Adv. Water Resour. 29:945–958 [V]](https://doi.org/10.1016/j.advwatres.2005.08.006) {abs}; their intercomparison on benchmark problems showed agreement on simple tilted-V and slab cases and divergence on heterogeneous ones [Maxwell et al. 2014, Water Resour. Res. 50:1531–1549 [V]](https://doi.org/10.1002/2013WR013725) {abs}.

##### Inferences

- **A catchment model is a declared system of stores and flux laws**, exactly the object kinesis's language was built for (change, structure, constraint; a flow with events for thresholds). HBV, GR4J and the TOPMODEL core can each be declared in a few dozen lines as kinesis declarations, run, fitted by kinesis's templates and Levenberg–Marquardt, and ranked "on a part kept aside". The domain would supply the flux laws with citations; kinesis supplies integration, fitting and identifiability. derived here.
- **Where:** a new domain `hydrology` (bridge, over geography and meteorology, at height 3, as geography's README proposes; it would declare kinesis) with modules `catchments` (conceptual models, MARRMoT's library as the target catalogue), `columns` (bucket, Richards, §4), `evaporation` (§5), `routing` and `groundwater` (§7), `snow` and `glaciers` (§8). Hydrology deserves a domain of its own (see "Insufficiency in the Infrastructure"). derived here.
- **Metrics and benchmarks are general** (NSE, KGE, the mean-flow benchmark, a persistence forecast) and belong to tyche's forecast comparison (which already holds Diebold–Mariano and the naive forecasts). derived here.
- **The LSTM is a baseline, not a domain model.** tyche's `learning` holds networks by backpropagation and Adam; a recurrent network on CAMELS would be the benchmark against which every declared model is reported, as PLUMBER's regressions are for land models. NeuralHydrology (BSD-3; verified in "Test Cases") is the reference implementation. derived here.
- **Order:** GR4J (four parameters, airGR as reference outputs on its example basin), HBV (with snow), TOPMODEL (needs geography's flow accumulation, which `hydrology.js` already computes), then the regionalisation of mHM, which needs SoilGrids. derived here.

##### Gaps

- Conceptual models extrapolate poorly under change (land use, climate), because calibrated parameters absorb structural error; the LSTM's extrapolation outside its training climate is also unproved.
- Discharge alone constrains at most a handful of parameters; tracers, storage (GRACE) and soil moisture constrain more but are rarely used together.
- Urban catchments (sealed surfaces, pipes, combined sewers) are poorly represented by these models; SWMM (§16) is the urban counterpart.
- The GR4J equations and the curve-number form above are from memory; airGR's code is the reference for implementation. SWAT+'s licence was not verified.

#### 7. River Routing Is a Kinematic or Diffusive Wave on a Network, and Groundwater Is Darcy's Law in a Conservation Equation, Both With Exact Solutions to Test Against

##### Takeaway

Runoff becomes river flow through routing: the linear reservoir and the Nash cascade, Muskingum's storage relation and its Muskingum–Cunge form (a finite-difference scheme whose numerical diffusion is matched to the physical diffusion of the diffusive wave), the kinematic wave of Lighthill and Whitham, and, where backwater and floodplains matter, the full Saint-Venant equations. Global routing models (the Lohmann unit-hydrograph model, RAPID's matrix Muskingum, mizuRoute, CaMa-Flood's local inertial floodplains) all work on a river network. Groundwater is the diffusion equation S_s ∂h/∂t = ∇·(K∇h) + W, which MODFLOW solves by finite volumes, with the Theis and Thiem solutions for wells and Dupuit's for unconfined flow as exact tests. The infrastructure holds much of the machinery already: kinematic waves on networks, Kirchhoff and conduit networks, flows on graphs, the D8 drainage network, and implicit integrators.

##### Cited Findings

- Flood waves in long rivers are kinematic waves, ∂A/∂t + ∂Q/∂x = q with Q = Q(A) [Lighthill and Whitham 1955, Proc. R. Soc. A 229:281–316 [V]](https://doi.org/10.1098/rspa.1955.0088) {abs}.
- Cunge showed that the Muskingum method, S = K[xI + (1 − x)O], is a finite-difference scheme for the kinematic wave whose numerical diffusion equals the physical diffusion of the diffusive wave when K = Δx/c and x = 1/2 − Q/(2BS₀cΔx) (eq. M) [Cunge 1969, J. Hydraul. Res. 7:205–230 [V]](https://doi.org/10.1080/00221686909500264) {mem}.
- A large-scale horizontal routing model convolves runoff with a within-cell unit hydrograph and a linearised Saint-Venant channel response, and is coupled to VIC [Lohmann et al. 1996, Tellus A 48:708–721 [V]](https://doi.org/10.3402/tellusa.v48i5.12200) {abs}.
- RAPID writes Muskingum routing on a vector river network (NHDPlus) as a matrix system solved in parallel [David et al. 2011, J. Hydrometeorol. 12:913–934 [V]](https://doi.org/10.1175/2011JHM1345.1) {abs}; mizuRoute offers impulse-response and kinematic-wave routing on vector or grid networks [Mizukami et al. 2016, Geosci. Model Dev. 9:2223–2238 [V]](https://doi.org/10.5194/gmd-9-2223-2016) {abs}; CaMa-Flood represents floodplain storage and solves a local inertial form of the momentum equation [Yamazaki et al. 2011, Water Resour. Res. 47:W04501 [V]](https://doi.org/10.1029/2010WR009726) {abs}.
- MODFLOW-2005 solves the three-dimensional groundwater-flow equation by block-centred finite differences with packages for wells, rivers, recharge and drains [Harbaugh 2005, USGS Techniques and Methods 6-A16 [V]](https://doi.org/10.3133/tm6A16) {abs}; MODFLOW 6 generalises it to unstructured grids, multiple coupled models and a new numerical core [Langevin et al. 2017, USGS Techniques and Methods 6-A55 [V]](https://doi.org/10.3133/tm6A55) {abs}. FloPy scripts MODFLOW from Python [Bakker et al. 2016, Groundwater 54:733–739 [V]](https://doi.org/10.1111/gwat.12413) {abs}. Both MODFLOW and FloPy are USGS software released in the public domain (licence files checked in "Test Cases").
- The Theis solution for drawdown by a well pumping at rate Q in a confined aquifer of transmissivity T and storativity S is s(r, t) = Q/(4πT) W(u), u = r²S/(4Tt), W(u) = E₁(u) the exponential integral (eq. M) [Theis 1935, Trans. Am. Geophys. Union 16:519–524 [V]](https://doi.org/10.1029/TR016i002p00519) {mem}.
- Global water-table depth is shallow over much of the land, which couples groundwater to land-surface fluxes [Fan, Li and Miguez-Macho 2013, Science 339:940–943 [V]](https://doi.org/10.1126/science.1229881) {abs}; modern groundwater (younger than 50 years) is a small fraction of total groundwater [Gleeson et al. 2016, Nat. Geosci. 9:161–167 [V]](https://doi.org/10.1038/ngeo2590) {abs}; pumping has already crossed environmental flow limits in many basins [de Graaf et al. 2019, Nature 574:90–94 [V]](https://doi.org/10.1038/s41586-019-1594-4) {abs}.

##### Inferences

- **Routing is mostly built.** physis's `continuum` holds kinematic waves on networks and transport on graphs; geography's `hydrology.js` (JavaScript) gives D8 flow directions, depressions filled by Priority-Flood and upstream area on the sphere; morphe holds the graphs. What is missing is (i) the channel geometry and hydraulic laws (Manning's equation, rating curves) as declared content, (ii) the Muskingum–Cunge scheme and the Nash cascade, (iii) the D8 network moved to C++ so that a catchment model can route on it. The scheme is general (physis's `discretisation`); the hydraulics belong to hydrology. derived here.
- **Groundwater is diffusion with sources** on a grid or an unstructured mesh: physis's θ-method on sparse systems (calx's conjugate gradients) and `discretisation`'s cochains give the numerical core; the content (aquifer properties, wells, rivers as head-dependent boundaries) belongs to a `groundwater` module of hydrology. Theis, Thiem and Dupuit give exact fixtures, and MODFLOW 6's example problems give published numerical ones (public domain). derived here.
- **Saint-Venant on networks** is needed for urban drainage (SWMM's dynamic wave, §16) and for floods; civil engineering's planned `drainage` names it. The general solver (shallow-water equations on a 1D network with junction conditions) belongs to physis's `continuum`; the urban content to civil engineering. derived here.
- **Order:** the Nash cascade and Muskingum–Cunge (needed by every catchment model), then Theis-tested 2D groundwater, then Saint-Venant on networks for drainage. derived here.

##### Gaps

- Global routing models lack reservoirs' operations and water abstractions in most configurations, which dominate flows in managed basins.
- Groundwater–surface water exchange and the parameters of aquifers (conductivity, storage) are poorly known at the scales of land models; global groundwater models are not calibrated against heads in most regions.
- Cunge's and Theis's formulae above are written from memory; MODFLOW's documentation and the papers should be checked before implementation.

#### 8. Snow and Glacier Melt Are Modelled Mostly by Temperature Indices, Which Work Because Temperature Proxies the Energy Balance and Fail Where It Does Not

##### Takeaway

Melt M = DDF · max(T − T₀, 0) with a degree-day factor of a few millimetres per kelvin per day is the core of HBV's, SWAT's and most global glacier models' melt; enhanced forms add a radiation term. The physical alternative is the snowpack energy balance, which needs radiation, turbulence and the snow's internal state, and which ESM-SnowMIP showed does not dominate simpler schemes. Glacier models add mass redistribution and geometry change through volume–area scaling or flowline dynamics (OGGM). For cities, snow and glaciers matter through water supply (snowmelt-fed rivers) and through the timing of spring floods; they belong with the catchment models, at the same daily step.

##### Cited Findings

- Temperature-index melt models work because air temperature correlates with the main energy-balance terms (long-wave radiation, sensible heat) and is easy to interpolate; their degree-day factors vary in space and time, with typical published ranges for snow and ice of a few to about twenty millimetres per kelvin per day [Hock 2003, J. Hydrol. 282:104–115 [V]](https://doi.org/10.1016/S0022-1694(03)00257-9) {abs}. A distributed temperature-index model adds a term proportional to potential clear-sky direct solar radiation, M = (MF + a I) T [Hock 1999, J. Glaciol. 45:101–111 [V]](https://doi.org/10.3189/S0022143000003087) {abs} (eq. M for the form); the enhanced temperature-index model uses M = TF·T + SRF (1 − α) G [Pellicciotti et al. 2005, J. Glaciol. 51:573–587 [V]](https://doi.org/10.3189/172756505781829124) {abs} (eq. M).
- A factorial snowpack model with switchable options for albedo, compaction, conductivity, liquid water and turbulent exchange (32 configurations) showed how structural choices spread results [Essery 2015, Geosci. Model Dev. 8:3867–3876 [V]](https://doi.org/10.5194/gmd-8-3867-2015) {abs}; ESM-SnowMIP set out the comparison of snow models in Earth system models [Krinner et al. 2018, Geosci. Model Dev. 11:5027–5049 [V]](https://doi.org/10.5194/gmd-11-5027-2018) {abs}.
- Glacier volume scales with area as V = c A^γ with γ ≈ 1.375 for valley glaciers, derived from the physics of glacier flow and mass balance [Bahr, Meier and Peckham 1997, J. Geophys. Res. 102:20355–20362 [V]](https://doi.org/10.1029/97JB01696) {abs}.
- OGGM, the Open Global Glacier Model, computes each of the world's glaciers on flowlines with a temperature-index mass balance and shallow-ice dynamics, calibrated to geodetic mass balances [Maussion et al. 2019, Geosci. Model Dev. 12:909–931 [V]](https://doi.org/10.5194/gmd-12-909-2019) {abs}; a global model of glacier change with frontal ablation was given by [Huss and Hock 2015, Front. Earth Sci. 3:54 [V]](https://doi.org/10.3389/feart.2015.00054) {abs}.
- Glaciers outside the ice sheets are projected to lose 26 ± 6% (+1.5 °C) to 41 ± 11% (+4 °C) of their 2015 mass by 2100, 90 ± 26 to 154 ± 44 mm of sea-level equivalent, with 49 ± 9 to 83 ± 7% of glaciers disappearing; mass loss is linear in the rise of temperature [Rounce et al. 2023, Science 379:78–83 [V]](https://doi.org/10.1126/science.abo1324) {abs}; the uncertainty of ensemble projections is partitioned among glacier models, climate models and scenarios in [Marzeion et al. 2020, Earth's Future 8:e2019EF001470 [V]](https://doi.org/10.1029/2019EF001470) {abs}. Glaciers lost mass at an accelerating rate in 2000–2019 [Hugonnet et al. 2021, Nature 592:726–731 [V]](https://doi.org/10.1038/s41586-021-03436-z) {abs}.
- About one-sixth of the world's population depends on glaciers and seasonal snowpack for water supply, which warming shifts earlier in the year [Barnett, Adam and Lettenmaier 2005, Nature 438:303–309 [V]](https://doi.org/10.1038/nature04141) {abs}.

##### Inferences

- **A degree-day snow store is three lines in a kinesis declaration** (accumulate below a threshold temperature, melt above, refreeze a fraction of liquid water), and HBV and GR4J's CemaNeige both use it; it belongs to hydrology's `snow`. derived here.
- **Glaciers** need a flowline model and a mass-balance model; the Randolph Glacier Inventory's outlines and OGGM's preprocessed data are the inputs. This is a later module (hydrology's `glaciers` or a cryosphere module of climate, which its README lists as "later"). For urban planning the glacier contribution to a city's water supply can be read from published projections rather than computed. derived here.
- **Energy-balance snow** reuses the land column of §4 (radiation, turbulence, conduction) and should come after it. derived here.

##### Gaps

- Degree-day factors are calibrated and not transferable in time; under warming, the proportion of melt from radiation changes and temperature-index models drift.
- Snow redistribution by wind, sublimation and the snow–vegetation interaction are poorly represented; snow water equivalent is poorly observed outside a few networks.
- Hugonnet et al.'s rates are not quoted here because the abstract was not read in full.

#### 9. The Universal Soil Loss Equation Is an Empirical Product of Factors for Long-Term Mean Sheet and Rill Erosion, and Its Use for Events, Gullies or Deposition Is Outside Its Validity

##### Takeaway

USLE and RUSLE give mean annual soil loss A = R K L S C P (t ha⁻¹ yr⁻¹) as a product of rainfall erosivity, soil erodibility, slope length and steepness, cover and practice factors, fitted to some ten thousand plot-years of the United States' runoff plots. They predict long-term means on hillslopes from which sediment is not redeposited, and nothing about gullies, deposition, sediment delivery to rivers or single events. WEPP solves the physics of detachment, transport and deposition on hillslope profiles day by day. Continental assessments use RUSLE on grids, which the infrastructure's ecology domain already implements after InVEST with McCool's slope factor. The step that is missing is the sediment budget: delivery ratios and routing to channels, which is what matters for reservoirs, coastal deltas and urban waterways.

##### Cited Findings

- USLE (Wischmeier and Smith 1978, *Agriculture Handbook* 537) and RUSLE (Renard et al. 1997, *Agriculture Handbook* 703) define A = R K L S C P with R the annual sum of storm EI₃₀ (kinetic energy times maximum 30-minute intensity), L = (λ/22.13)^m and empirical tables for K, C and P (eq. M) [M] {mem}.
- RUSLE's slope steepness factor is S = 10.8 sin θ + 0.03 for slopes under 9% and S = 16.8 sin θ − 0.50 at or above 9% [McCool et al. 1987, Trans. ASAE 30:1387–1396 [V]](https://doi.org/10.13031/2013.30576) {abs}; the ecology domain's `ecosystems` uses these forms (read in `services.hpp`).
- The USLE family predicts event soil loss poorly because it does not represent runoff explicitly; versions with runoff in the erosivity term (USLE-M) do better for events [Kinnell 2010, J. Hydrol. 385:384–397 [V]](https://doi.org/10.1016/j.jhydrol.2010.01.024) {abs}. The chances, challenges and limits of USLE-based modelling (validity only for sheet and rill erosion, long-term means, no deposition, uncertain factor maps) are reviewed in [Alewell et al. 2019, Int. Soil Water Conserv. Res. 7:203–225 [V]](https://doi.org/10.1016/j.iswcr.2019.05.004) {abs}.
- WEPP is a process-based, continuous-simulation model of hillslope and watershed erosion, with interrill detachment proportional to rainfall intensity and rill detachment proportional to excess shear stress reduced by sediment load relative to transport capacity [Nearing et al. 1989, Trans. ASAE 32:1587–1593 [V]](https://doi.org/10.13031/2013.31195) {abs}. It is USDA software [M].
- A European assessment with RUSLE on a 100 m grid estimated mean soil loss on erosion-prone land of about 2.5 t ha⁻¹ yr⁻¹ [Panagos et al. 2015, Environ. Sci. Policy 54:438–447 [V]](https://doi.org/10.1016/j.envsci.2015.08.012) {abs}; a global assessment with a RUSLE-based model attributed changes in erosion to land use change between 2001 and 2012 [Borrelli et al. 2017, Nat. Commun. 8:2013 [V]](https://doi.org/10.1038/s41467-017-02142-7) {abs}.
- Humans have increased sediment transport by rivers through soil erosion while reducing the flux reaching the coast by retention in reservoirs [Syvitski et al. 2005, Science 308:376–380 [V]](https://doi.org/10.1126/science.1109454) {abs}.

##### Inferences

- **RUSLE stays in `ecosystems`**, but its R factor should be computable from a rainfall record (the EI₃₀ sum with a declared kinetic-energy law), and its LS factor on a two-dimensional catchment needs upslope contributing area (Desmet and Govers' form), which geography's flow accumulation supplies. derived here.
- **A sediment budget module** (delivery ratio by connectivity, as InVEST's SDR model does; then routing of sediment on the river network) is the next piece, in the hydrology domain beside routing, with sediment as a conserved quantity on the network (physis's transport on graphs). derived here.
- **WEPP and event erosion are later**; they need the hillslope hydrology of §4–§6 at a sub-daily step. derived here.

##### Gaps

- USLE factors are calibrated on United States plots; their transfer to tropical, urban or construction sites (often the largest urban sediment source) is weakly validated.
- Gully, bank and landslide erosion and deposition are outside the USLE family and often dominate catchment sediment yields.
- The handbook equations are cited from memory; the handbooks are public United States government documents without DOIs.

#### 10. Landscape Evolution Rests on the Stream Power Law and Hillslope Diffusion, Whose Steady States Are Known in Closed Form and Whose Exponents Remain Contested

##### Takeaway

On geological time, terrain evolves by uplift, fluvial incision and hillslope transport: ∂z/∂t = U − K A^m S^n + D∇²z. The detachment-limited stream power law predicts steady-state channel slopes S = (U/K)^(1/n) A^(−m/n), concave profiles with θ = m/n ≈ 0.45, and knickpoints that migrate upstream at a speed K A^m when n = 1. Braun and Willett's implicit O(n) algorithm makes the equation cheap on large grids, and Landlab packages it with flow routing and many other components in Python under an MIT licence. For urban design this time scale matters little, but the same machinery (flow routing, accumulation, diffusion on a grid) is what drainage, erosion and flood models need, and the closed forms make it one of the best-tested pieces of earth-surface science.

##### Cited Findings

- Landlab is a Python toolkit for two-dimensional earth-surface models on regular and irregular grids, with components for flow routing, stream power, diffusion, overland flow, soil production and more [Hobley et al. 2017, Earth Surf. Dynam. 5:21–46 [V]](https://doi.org/10.5194/esurf-5-21-2017) {abs}; version 2 is described in [Barnhart et al. 2020, Earth Surf. Dynam. 8:379–397 [V]](https://doi.org/10.5194/esurf-8-379-2020) {abs}. terrainbento builds a family of landscape evolution models from Landlab components for multi-model comparison [Barnhart et al. 2019, Geosci. Model Dev. 12:1267–1297 [V]](https://doi.org/10.5194/gmd-12-1267-2019) {abs}.
- The stream power equation can be solved implicitly in O(n) operations by ordering nodes from base level upstream on the receiver tree [Braun and Willett 2013, Geomorphology 180–181:170–179 [V]](https://doi.org/10.1016/j.geomorph.2012.10.008) {abs}.
- The dynamics of the stream power model (response times, height limits of ranges, dependence on n) are derived in [Whipple and Tucker 1999, J. Geophys. Res. 104:17661–17674 [V]](https://doi.org/10.1029/1999JB900120) {abs}; the detachment-limited model of drainage basin evolution is [Howard 1994, Water Resour. Res. 30:2261–2285 [V]](https://doi.org/10.1029/94WR00757) {abs}. The evidence for the law, and what lies beyond it (thresholds, stochastic floods, sediment flux dependence), is reviewed in [Lague 2014, Earth Surf. Process. Landf. 39:38–61 [V]](https://doi.org/10.1002/esp.3462) {abs}, and landscape evolution modelling generally in [Tucker and Hancock 2010, Earth Surf. Process. Landf. 35:28–50 [V]](https://doi.org/10.1002/esp.1952) {abs}.
- The integral (χ) method transforms the steady-state profile into a straight line, z(x) = z_b + (U/(K A₀^m))^(1/n) χ with χ = ∫(A₀/A(x′))^(m/n) dx′, which lets m/n and steady state be tested from topography [Perron and Royden 2013, Earth Surf. Process. Landf. 38:570–576 [V]](https://doi.org/10.1002/esp.3302) {abs} (eq. M for the form).
- Hillslope diffusion approaches equilibrium on a time scale proportional to L²/D [Fernandes and Dietrich 1997, Water Resour. Res. 33:1307–1318 [V]](https://doi.org/10.1029/97WR00534) {abs}; the one-dimensional steady state of ∂z/∂t = U + D ∂²z/∂x² with z(±L) = 0 is the parabola z = U(L² − x²)/(2D) (derived here).
- Priority-Flood fills depressions in a digital elevation model optimally in O(n log n) (O(n) for integer elevations) and labels watersheds [Barnes, Lehman and Mulla 2014, Comput. Geosci. 62:117–127 [V]](https://doi.org/10.1016/j.cageo.2013.04.024) {abs}; geography's `hydrology.js` already implements it on the sphere.

##### Inferences

- **The pieces are general and partly built**: flow directions and accumulation (geography, JavaScript), the receiver tree and its topological order (morphe's graphs), implicit diffusion (physis, calx). The stream power law and hillslope diffusion name landforms and belong to geography's physical geography branch (a `geomorphology` module) or to the proposed hydrology domain; Braun and Willett's algorithm is the implementation, held to the steady-state slope–area law, the χ-linearity and the knickpoint speed. derived here.
- **This is "later" for the purpose of urban design**, but moving geography's drainage from JavaScript to C++ is "first", because routing, erosion and TOPMODEL all need it. derived here.

##### Gaps

- The exponents m and n, the erodibility K and its dependence on climate and lithology are poorly constrained; n is often found greater than one, which changes transient behaviour.
- Thresholds of incision, stochastic discharge, sediment cover and abrasion (tools and cover) make the simple law an approximation whose range is debated.

#### 11. Wetland and Peatland Methane Is the Largest Uncertainty in the Methane Budget, and Process Models Disagree Mainly Because Wetland Extent Is Uncertain

##### Takeaway

Methane from natural wetlands and inland waters is the largest and most uncertain natural source. Process models (Walter and Heimann's, CLM's CH4 module, LPJ-WHyMe and others) multiply a substrate supply by a temperature sensitivity and an anaerobic fraction set by the water table, oxidise part of the methane in the oxic zone, and transport the rest by diffusion, ebullition and plant aerenchyma. Their disagreement is dominated by the extent and dynamics of inundated area, not by kinetics. Peatlands are carbon stores built by the excess of production over slow anaerobic decay; drainage turns them into sources of CO₂, and rewetting into sources of methane and sinks of CO₂. For cities, wetlands enter through constructed wetlands, urban ponds and the protection of peri-urban peat.

##### Cited Findings

- For 2010–2019, inversions estimated global methane emissions at 575 Tg CH₄ yr⁻¹ (553–586), about 65% from direct anthropogenic sources; bottom-up estimates were 669 Tg CH₄ yr⁻¹ (512–849), 16% larger; combined wetland and inland-freshwater emissions averaged 248 [159–369] Tg CH₄ yr⁻¹ by bottom-up methods, with a potential double counting of about 23 Tg CH₄ yr⁻¹ estimated for the first time [Saunois et al. 2025, Earth Syst. Sci. Data 17:1873–1958 [V]](https://doi.org/10.5194/essd-17-1873-2025) {abs}. The previous edition named a global map of water-saturated and inundated emitting habitats, process models of inland-water emissions and local observations (FLUXNET-CH4) as priorities, and the natural sources, especially wetlands and other inland waters, as the largest source of uncertainty [Saunois et al. 2020, Earth Syst. Sci. Data 12:1561–1623 [V]](https://doi.org/10.5194/essd-12-1561-2020) {abs}.
- A process model of wetland methane computes production from substrate and temperature (a Q₁₀ law) below the water table, oxidation above it and three transport pathways, and was calibrated at five sites [Walter and Heimann 2000, Global Biogeochem. Cycles 14:745–765 [V]](https://doi.org/10.1029/1999GB001204) {abs}. CLM's methane module (CLM4Me) adds an aerenchyma-transport scheme and inundation [Riley et al. 2011, Biogeosciences 8:1925–1953 [V]](https://doi.org/10.5194/bg-8-1925-2011) {abs}.
- The WETCHIMP intercomparison found large disagreement among models in wetland extent and therefore in emissions, and weak agreement with observed inundation [Melton et al. 2013, Biogeosciences 10:753–788 [V]](https://doi.org/10.5194/bg-10-753-2013) {abs}.
- Methane fluxes show a consistent temperature dependence from microbes to ecosystems, with apparent activation energies higher than for respiration, implying a rising ratio of methane to CO₂ emissions under warming [Yvon-Durocher et al. 2014, Nature 507:488–491 [V]](https://doi.org/10.1038/nature13164) {abs}; wetland emissions are projected to grow in importance this century [Zhang et al. 2017, Proc. Natl Acad. Sci. USA 114:9647–9652 [V]](https://doi.org/10.1073/pnas.1618765114) {abs}.
- FLUXNET-CH4 gathers eddy-covariance methane flux data from wetlands and other ecosystems [Knox et al. 2019, Bull. Am. Meteorol. Soc. 100:2607–2632 [V]](https://doi.org/10.1175/BAMS-D-18-0268.1) {abs}; its first release described 81 sites [Delwiche et al. 2021, Earth Syst. Sci. Data 13:3607–3689 [V]](https://doi.org/10.5194/essd-13-3607-2021) {mem}.
- Peat accumulates where production exceeds decay; a bog's mass approaches p/α under constant production p and first-order catotelm decay α, the limit to peat bog growth [Clymo 1984, Phil. Trans. R. Soc. B 303:605–654 [V]](https://doi.org/10.1098/rstb.1984.0002) {abs} (eq. M for the form); the Holocene Peat Model couples net primary production, decomposition and water balance [Frolking et al. 2010, Earth Syst. Dynam. 1:1–21 [V]](https://doi.org/10.5194/esd-1-1-2010) {abs}. Northern peatlands accumulated their carbon since the Last Glacial Maximum [Yu et al. 2010, Geophys. Res. Lett. 37:L13402 [V]](https://doi.org/10.1029/2010GL043584) {abs}; experts judge the future of the peatland sink vulnerable to warming and drainage [Loisel et al. 2021, Nat. Clim. Change 11:70–77 [V]](https://doi.org/10.1038/s41558-020-00944-0) {abs}; rewetting drained peatlands is a large but underappreciated mitigation option [Leifeld and Menichetti 2018, Nat. Commun. 9:1071 [V]](https://doi.org/10.1038/s41467-018-03406-6) {abs}.

##### Inferences

- **A wetland methane model is a soil column (§4) with an anaerobic zone below the water table**, a production law (substrate × Q₁₀ or Arrhenius), Michaelis–Menten oxidation and three transport laws. physis's `chemistry` and kinesis's declarations carry the kinetics; the column's water table comes from hydrology. It belongs to a soils or wetlands module (hydrology or ecology). derived here.
- **The inventory side** is the industrial-ecology domain's: a city's emissions inventory (after the GPC) does not include natural wetlands, but land-use change of wetlands and peat does enter AFOLU accounts, where the IPCC's Wetlands Supplement factors would be declared. derived here.
- **Clymo's model** is a one-line closed-form test of any peat module. derived here.

##### Gaps

- Wetland and inundation extent, the double counting between wetlands and inland waters, and the response of methanogenesis to temperature and substrate are open; bottom-up and top-down budgets still differ by about 16%.
- Ebullition is episodic and poorly measured; plant-mediated transport differs by species.
- FLUXNET-CH4's site count is quoted from memory.

#### 12. Lake Models Couple One-Dimensional Thermal Stratification to Nutrient–Plankton Kinetics, and Shallow Lakes Have Alternative Stable States With Hysteresis in Phosphorus Loading

##### Takeaway

A lake is, to first order, a vertical column whose stratification is set by the surface heat budget and wind mixing, with nutrients, oxygen and plankton carried on it. GLM resolves the column in Lagrangian layers and couples to the AED water-quality library; Simstrat uses a k–ε closure; FLake a two-layer self-similar profile for weather prediction. PCLake represents shallow lakes as a zero-dimensional food web with macrophytes, and reproduces the clear-water and turbid states and the hysteresis between them that Scheffer's theory predicts. PROTECH models phytoplankton by functional traits. The minimal model of eutrophication, Carpenter's phosphorus model with sigmoidal recycling, has a fold bifurcation in closed form. For cities, lakes, ponds and reservoirs are where nutrients from catchments and stormwater end up; they are a high-priority, well-bounded target.

##### Cited Findings

- GLM 3.0 is a one-dimensional hydrodynamic model with Lagrangian layers that split and merge, a surface energy budget, mixing by available turbulent kinetic energy, inflows that insert at their neutral buoyancy, and coupling to the AED modules of water quality; it was built with the GLEON network for use with high-frequency sensor data [Hipsey et al. 2019, Geosci. Model Dev. 12:473–523 [V]](https://doi.org/10.5194/gmd-12-473-2019) {abs}. Its code is on GitHub under GPL-3 (licence file read this session: github.com/AquaticEcoDynamics/GLM).
- Simstrat applies a k–ε turbulence model with a parameterisation of internal seiches to enclosed basins [Goudsmit et al. 2002, J. Geophys. Res. 107:3230 [V]](https://doi.org/10.1029/2001JC000954) {abs}; its code is GPL-3 (github.com/Eawag-AppliedSystemAnalysis/Simstrat, read this session). LakeEnsemblR runs several one-dimensional lake models (FLake, GLM, GOTM, Simstrat, MyLake) from one configuration as an ensemble [Moore et al. 2021, Environ. Model. Softw. 143:105101 [V]](https://doi.org/10.1016/j.envsoft.2021.105101) {abs}.
- Stratification indices (Schmidt stability, Wedderburn and Lake numbers, thermocline depth) are computed from buoy profiles by Lake Analyzer and its R version rLakeAnalyzer (GPL ≥ 2 on CRAN, checked this session) [Read et al. 2011, Environ. Model. Softw. 26:1325–1336 [V]](https://doi.org/10.1016/j.envsoft.2011.05.006) {abs}.
- PCLake+ extends PCLake, a process-based model of the nutrient cycles and food web of shallow lakes with macrophytes, to stratified and non-stratified lakes worldwide [Janssen et al. 2019, Ecol. Model. 396:23–32 [V]](https://doi.org/10.1016/j.ecolmodel.2019.01.006) {abs}; PCLake estimates the critical phosphorus loads at which a lake turns turbid and, lower, at which it recovers, for different lake types [Janse et al. 2008, Limnologica 38:203–219 [V]](https://doi.org/10.1016/j.limno.2008.06.001) {abs}.
- PROTECH simulates phytoplankton populations by species with growth determined by morphology-derived traits, light and nutrients [Reynolds, Irish and Elliott 2001, Ecol. Model. 140:271–291 [V]](https://doi.org/10.1016/S0304-3800(01)00330-1) {abs}.
- Shallow lakes have alternative equilibria (clear with macrophytes, turbid with phytoplankton) over a range of nutrient levels, maintained by feedbacks among vegetation, turbidity and fish [Scheffer et al. 1993, Trends Ecol. Evol. 8:275–279 [V]](https://doi.org/10.1016/0169-5347(93)90254-M) {abs}; catastrophic shifts in lakes, coral reefs, forests and drylands share this structure [Scheffer et al. 2001, Nature 413:591–596 [V]](https://doi.org/10.1038/35098000) {abs}.
- Carpenter's model of lake phosphorus, dP/dt = L − sP + r Pᵠ/(mᵠ + Pᵠ), with recycling from sediments sigmoidal in P, has irreversible or hysteretic eutrophication for q ≥ 2 over a range of loadings L, and the optimal management of loading depends on that hysteresis [Carpenter, Ludwig and Brock 1999, Ecol. Appl. 9:751–771 [V]](https://doi.org/10.1890/1051-0761(1999)009[0751:MOEFLS]2.0.CO;2) {abs} (eq. M for the exact form). A whole-lake experiment detected early warnings (rising variance and autocorrelation) before a food-web regime shift [Carpenter et al. 2011, Science 332:1079–1082 [V]](https://doi.org/10.1126/science.1203672) {abs}.
- Phosphorus limits lake productivity because nitrogen deficits are made up by fixation, as a whole-lake experiment showed [Schindler 1977, Science 195:260–262 [V]](https://doi.org/10.1126/science.195.4275.260) {abs}. Vollenweider's loading relations (1975–1976, and OECD 1982) predict mean lake phosphorus from areal loading, flushing and depth, as P = L / (q_s (1 + √τ_w)) (eq. M) [M] {mem}.
- Lakes' summer surface water temperatures rose by a global mean of 0.34 °C per decade between 1985 and 2009, at rates set by combinations of climate and local characteristics rather than by location alone [O'Reilly et al. 2015, Geophys. Res. Lett. 42:10773–10781 [V]](https://doi.org/10.1002/2015GL066235) {abs}; climate change lengthens stratification, reduces ice cover and deepens anoxia [Woolway et al. 2020, Nat. Rev. Earth Environ. 1:388–403 [V]](https://doi.org/10.1038/s43017-020-0067-5) {abs}. Intense phytoplankton blooms increased in most of 71 large lakes since the 1980s [Ho, Michalak and Pahlevan 2019, Nature 574:667–670 [V]](https://doi.org/10.1038/s41586-019-1648-7) {abs}; summer heatwaves favour harmful cyanobacteria through stratification [Jöhnk et al. 2008, Glob. Change Biol. 14:495–512 [V]](https://doi.org/10.1111/j.1365-2486.2007.01510.x) {abs}.
- Lake ecosystem modelling is fragmented among dozens of models with little reuse of code; the community has called for modular frameworks and ensembles [Mooij et al. 2010, Aquat. Ecol. 44:633–667 [V]](https://doi.org/10.1007/s10452-010-9339-3) {abs}; [Janssen et al. 2015, Aquat. Ecol. 49:513–548 [V]](https://doi.org/10.1007/s10452-015-9544-1) {abs}.
- LAGOS-NE is a multi-scaled database of lake water quality and ecological context for thousands of lakes in the north-eastern United States [Soranno et al. 2017, GigaScience 6:gix101 [V]](https://doi.org/10.1093/gigascience/gix101) {abs}; GLEON is a grassroots network of lake observatories and scientists that shares high-frequency sensor data [Hanson et al. 2016, Inland Waters 6:543–554 [V]](https://doi.org/10.1080/iw-6.4.904) {abs}.

##### Inferences

- **Carpenter's model is the first lake object and a closed-form test**: its equilibria solve L − sP + rPᵠ/(mᵠ + Pᵠ) = 0, with two folds bounding the bistable range; the climate domain already holds folds in closed form and kinesis holds continuation and detectors of critical transitions, which were built to read exactly such records. It belongs in a freshwater module (ecology's `ecosystems` or a new `freshwater` module of ecology, or of the hydrology domain). derived here.
- **The one-dimensional column is general**: heat conduction with a source (physis's `continuum`), a turbulence closure (shared with the ocean's mixed layer, which oceanography holds only as a criterion) and layer splitting; the lake content (inflow insertion, ice, sediment fluxes) is the domain's. GLM's equations are a published specification to implement; its GPL licence forbids copying code into this MIT repository, so the implementation must be written from the paper and held to GLM's outputs as an external reference. derived here.
- **The plankton kinetics should be one library for lakes and oceans** (§13): NPZD networks, light limitation, nutrient uptake and grazing are the same mathematics, with FABM as the precedent of a framework coupling one biogeochemistry to many physical hosts. derived here.
- **Urban relevance**: urban ponds, reservoirs and stormwater basins are small lakes; their stratification, oxygen and blooms decide whether green infrastructure works (§16). derived here.

##### Gaps

- One-dimensional lake models have systematic errors in deep-water temperature and mixing timing; ensembles reduce but do not remove them.
- Model parameters for phytoplankton groups are poorly constrained and transferred between lakes by assumption; sediment phosphorus release (internal loading) is poorly predicted.
- Vollenweider's relation is quoted from memory.

#### 13. Marine Ecosystem Models Are Reaction Networks of Nutrients and Plankton Whose Behaviour Depends on Functional Forms That Data Do Not Fix

##### Takeaway

From the four-compartment NPZD model to PISCES's 24 tracers, COBALT's 33 and Darwin's hundreds of plankton types, ocean biogeochemistry models are systems of reaction equations (uptake by Monod or quota kinetics, light limitation, grazing by a functional response, mortality, remineralisation, sinking) advected and mixed by an ocean circulation. Their emergent behaviour, oscillation or stability, and even the sign of projected changes in primary production, depend on functional forms (the grazing response above all) that observations do not pin down. The physics host matters as much as the biology. For the infrastructure, an NPZD model on a mixed-layer column is a small, exact and instructive object; global models should be read from CMIP output rather than written.

##### Cited Findings

- Fasham, Ducklow and McKelvie's seven-compartment nitrogen-based model (phytoplankton, zooplankton, bacteria, nitrate, ammonium, dissolved and detrital organic nitrogen) in the oceanic mixed layer is the ancestor of most marine ecosystem models [Fasham, Ducklow and McKelvie 1990, J. Mar. Res. 48:591–639 [V]](https://doi.org/10.1357/002224090784984678) {abs}.
- The construction of NPZ models, their sensitivity to functional forms and their coupling to physics are reviewed in [Franks 2002, J. Oceanogr. 58:379–387 [V]](https://doi.org/10.1023/A:1015874028196) {abs}; a simple NPZ model with Ivlev grazing oscillates, and a grazing threshold or acclimation stabilises it [Franks, Wroblewski and Flierl 1986, Mar. Biol. 91:121–129 [V]](https://doi.org/10.1007/BF00397577) {abs}.
- Functional responses for zooplankton feeding on several resources differ widely and change the dynamics [Gentleman et al. 2003, Deep-Sea Res. II 50:2847–2875 [V]](https://doi.org/10.1016/j.dsr2.2003.07.001) {mem}; in a global model, changing the grazing formulation changed emergent properties such as the distribution of phytoplankton types [Anderson, Gentleman and Sinha 2010, Prog. Oceanogr. 87:201–213 [V]](https://doi.org/10.1016/j.pocean.2010.06.003) {mem}.
- PISCES-v2 has 24 prognostic tracers, two phytoplankton (diatoms and nanophytoplankton), two zooplankton (micro- and meso-), the cycles of C, N, P, Fe and Si and the carbonate chemistry, in a mixed Monod–quota formalism; it runs in NEMO regionally and globally [Aumont et al. 2015, Geosci. Model Dev. 8:2465–2513 [V]](https://doi.org/10.5194/gmd-8-2465-2015) {abs}. NEMO's licence (CeCILL) is from memory [M].
- The Darwin approach seeds an ocean model with many phytoplankton types with randomly assigned traits, and lets community structure and biogeography emerge; types analogous to *Prochlorococcus* emerged with realistic distributions [Follows et al. 2007, Science 315:1843–1846 [V]](https://doi.org/10.1126/science.1138544) {abs}. The Darwin code is in MITgcm's ecosystem, under an MIT licence (github.com/darwinproject/darwin3, read this session).
- GFDL's COBALTv2 in ESM4.1 is described in [Stock et al. 2020, J. Adv. Model. Earth Syst. 12:e2019MS002043 [V]](https://doi.org/10.1029/2019MS002043) {abs}; FABM couples one biogeochemical model to many physical hosts (GOTM, NEMO, GETM and others) through a common interface (GPL-2, github.com/fabm-model/fabm, read this session) [Bruggeman and Bolding 2014, Environ. Model. Softw. 61:249–265 [V]](https://doi.org/10.1016/j.envsoft.2014.04.002) {abs}.
- Nine Earth system models disagreed on the sign of change of global marine net primary production under RCP8.5, with low-latitude changes between −25% and +40% [Laufkötter et al. 2015, Biogeosciences 12:6955–6984 [V]](https://doi.org/10.5194/bg-12-6955-2015) {abs}. CMIP6 models project warming, acidification, deoxygenation and nutrient decline with large inter-model spread in primary production [Kwiatkowski et al. 2020, Biogeosciences 17:3439–3470 [V]](https://doi.org/10.5194/bg-17-3439-2020) {abs}; improvements from CMIP5 to CMIP6 are hard to attribute to particular updates [Séférian et al. 2020, Curr. Clim. Change Rep. 6:95–119 [V]](https://doi.org/10.1007/s40641-020-00160-0) {abs}.
- The ocean has lost more than 2% of its oxygen content since 1960 [Schmidtko, Stramma and Visbeck 2017, Nature 542:335–339 [V]](https://doi.org/10.1038/nature21399) {mem}; deoxygenation in the open ocean and in coastal waters, where eutrophication from cities and agriculture drives it, is reviewed in [Breitburg et al. 2018, Science 359:eaam7240 [V]](https://doi.org/10.1126/science.aam7240) {abs}.
- Satellite primary production is commonly estimated by the vertically generalised production model from chlorophyll, light and temperature [Behrenfeld and Falkowski 1997, Limnol. Oceanogr. 42:1–20 [V]](https://doi.org/10.4319/lo.1997.42.1.0001) {abs}. Fisheries and marine ecosystem models are compared under common climate forcing in FishMIP [Tittensor et al. 2018, Geosci. Model Dev. 11:1421–1442 [V]](https://doi.org/10.5194/gmd-11-1421-2018) {abs}.
- Argo's floats delivered two million temperature–salinity profiles in 1999–2019 [Wong et al. 2020, Front. Mar. Sci. 7:700 [V]](https://doi.org/10.3389/fmars.2020.00700) {abs}; Biogeochemical-Argo adds oxygen, nitrate, pH, chlorophyll, particles and light [Claustre, Johnson and Takeshita 2020, Annu. Rev. Mar. Sci. 12:23–48 [V]](https://doi.org/10.1146/annurev-marine-010419-010956) {abs}.

##### Inferences

- **An NPZD model is a reaction network with non-mass-action rates**: physis's `chemistry` (kinetics of any form, stiff split steps, exact Markov chains for small copy numbers) and kinesis's declarations, continuation, Floquet multipliers and Hopf points are exactly what is needed to show the oscillations and their suppression; the infrastructure can reproduce Franks et al.'s qualitative results exactly. The ecology domain's planned `communities` (Lotka–Volterra and consumer–resource models) is where general consumer–resource structure belongs; NPZD is its aquatic instance, and the oceanographic content (light in the water column, mixed-layer depth, sinking) belongs to oceanography's planned `biogeochemistry`. derived here.
- **A column host first**: oceanography's `physical` has the mixed layer by criterion and the column from HYCOM; a one-dimensional mixed-layer model (a k–ε or KPP closure, as in GOTM) is the host on which NPZD runs, shared with the lake column of §12. GOTM is GPL-2, so its equations, not its code, are what the infrastructure may take. derived here.
- **Global models as data**: CMIP6 ocean biogeochemistry (Ocean Biogeochemistry MIP output) is the source for coastal-city boundary conditions (temperature, oxygen, pH); the data library would read it, as it reads GFS or HYCOM. derived here.

##### Gaps

- Grazing functional forms, phytoplankton mortality and the parameters of most marine models are underconstrained; models with similar skill for the present diverge for the future.
- Coastal and shelf biogeochemistry (where cities discharge) is poorly resolved by global models and needs regional models with river inputs.
- Gentleman et al. (2003) and Anderson et al. (2010) are described from memory; the oxygen figure is from memory.

#### 14. The Carbonate System Is Equilibrium Algebra With Well-Tested Software, Whose Results Depend Mainly on the Choice of Dissociation Constants

##### Takeaway

Seawater's carbonate system is determined by two of its measurable parameters (dissolved inorganic carbon C_T, total alkalinity A_T, pH, fCO₂) plus temperature, salinity, pressure and nutrients, through the equilibria CO₂(aq) ⇌ HCO₃⁻ ⇌ CO₃²⁻ with constants K₀, K₁, K₂ and the borate, water, phosphate and silicate equilibria entering alkalinity. Solving for pH given C_T and A_T is a monotone root-finding problem with a unique root. Ten public packages agree to 0.2 µatm in pCO₂ when they use the same constants; differences between sets of constants are larger. Acidification follows: as C_T rises at constant A_T, pH and the carbonate saturation state fall, and the buffer (Revelle) factor rises. The carbonate system is exactly the kind of content the infrastructure does well: closed-form equilibria, an exact root, published check values.

##### Cited Findings

- Ten packages that compute ocean carbonate chemistry, run with the recommended constants on common inputs, agree within 0.2 µatm for pCO₂, 0.0002 for pH and 0.1 µmol kg⁻¹ for CO₃²⁻ in surface zonal means, a more than tenfold improvement over outdated versions; discrepancies derive largely from equilibrium constants, K₁ and K₂ dominating the sensitivity [Orr, Epitalon and Gattuso 2015, Biogeosciences 12:1483–1510 [V]](https://doi.org/10.5194/bg-12-1483-2015) {abs}.
- mocsy 2.0 computes all carbonate variables throughout the water column from C_T and A_T, solving the alkalinity–pH equation by the SolveSAPHE algorithm, safe under extreme conditions, and avoids common approximations (constant density, surface pressure) [Orr and Epitalon 2015, Geosci. Model Dev. 8:485–499 [V]](https://doi.org/10.5194/gmd-8-485-2015) {abs}. Its licence (MIT) is from memory [M].
- PyCO2SYS solves the marine carbonate system in Python from any pair of parameters, with uncertainty propagation, and is validated against CO2SYS for MATLAB [Humphreys et al. 2022, Geosci. Model Dev. 15:15–43 [V]](https://doi.org/10.5194/gmd-15-15-2022) {abs}. Its licence (GPL-3) is from memory [M]. The R package seacarb is GPL ≥ 2 on CRAN (checked this session).
- Uncertainty propagation for the carbonate system, with standard uncertainties of the constants, is routine in these packages after [Orr et al. 2018, Mar. Chem. 207:84–107 [V]](https://doi.org/10.1016/j.marchem.2018.10.006) {mem}.
- The constants K₁ and K₂ of Lueker, Dickson and Keeling are those recommended for surface seawater [Lueker, Dickson and Keeling 2000, Mar. Chem. 70:105–119 [V]](https://doi.org/10.1016/S0304-4203(00)00022-0) {abs}; CO₂ solubility K₀ is from [Weiss 1974, Mar. Chem. 2:203–215 [V]](https://doi.org/10.1016/0304-4203(74)90015-2) {abs}. The standard operating procedures and check values are in Dickson, Sabine and Christian (2007), *Guide to Best Practices for Ocean CO₂ Measurements*, PICES Special Publication 3 [M]; the theory in Zeebe and Wolf-Gladrow (2001), *CO₂ in Seawater: Equilibrium, Kinetics, Isotopes*, Elsevier [M].
- Buffer factors quantify how pCO₂, pH and CO₃²⁻ respond to changes in C_T and A_T; the ocean's buffer capacity is lowest where C_T approaches A_T [Egleston, Sabine and Morel 2010, Global Biogeochem. Cycles 24:GB1002 [V]](https://doi.org/10.1029/2008GB003407) {abs}.
- Ocean acidification (surface pH down by about 0.1 since pre-industrial times, roughly a 30% increase in [H⁺]) threatens calcifying organisms [Doney et al. 2009, Annu. Rev. Mar. Sci. 1:169–192 [V]](https://doi.org/10.1146/annurev.marine.010908.163834) {mem}; under high emissions, Southern Ocean surface waters were projected to become undersaturated in aragonite by 2050 [Orr et al. 2005, Nature 437:681–686 [V]](https://doi.org/10.1038/nature04095) {mem}.
- GLODAPv2 is an internally consistent bottle-data product of interior ocean carbon and related variables [Olsen et al. 2016, Earth Syst. Sci. Data 8:297–323 [V]](https://doi.org/10.5194/essd-8-297-2016) {abs}, updated annually (GLODAPv2.2023) [Lauvset et al. 2024, Earth Syst. Sci. Data 16:2047–2072 [V]](https://doi.org/10.5194/essd-16-2047-2024) {abs}; SOCAT is a quality-controlled synthesis of surface fCO₂ [Bakker et al. 2016, Earth Syst. Sci. Data 8:383–413 [V]](https://doi.org/10.5194/essd-8-383-2016) {abs}. Both projects' websites state CC BY 4.0 for their content (read this session); the data licence should be confirmed per product.

##### Inferences

- **The carbonate system is a closed algebraic module** that belongs to oceanography's planned `biogeochemistry` (the constants name seawater), with `seawater` (TEOS-10) beneath it for density and pressure; freshwater carbonate chemistry (lakes, rivers) uses different constants and belongs beside it. The root-finding (a bracketed monotone root, as SolveSAPHE is) is calx's Brent. derived here.
- **Fixtures exist**: Orr et al. (2015)'s common inputs and the ten packages' outputs; PyCO2SYS's own test suite; GLODAP bottles with measured C_T, A_T and pH (an over-determined check). derived here.
- **Licence caution**: PyCO2SYS (GPL-3, from memory) and seacarb (GPL) cannot be copied into an MIT library; the equations come from the papers and Dickson et al. (2007), and the packages serve as references for comparison only. derived here.

##### Gaps

- The constants at low salinity (estuaries, where many cities stand) and at high or low temperature are less certain; the choice of constants changes computed pCO₂ by several µatm.
- Organic alkalinity in coastal waters is unaccounted for in standard alkalinity definitions and biases calculations.
- The acidification figures and the licences of mocsy and PyCO2SYS are from memory.

#### 15. Coastal Wetlands Keep Pace With Sea Level by Biophysical Feedback, and Blue Carbon Is a Large Store but an Unreliable Removal

##### Takeaway

Mangroves, salt marshes and seagrass meadows bury carbon per unit area faster than terrestrial forests, by trapping sediment and keeping soils anoxic. Marsh models (Morris's marsh equilibrium model and its successors) make accretion a function of depth below high water through plant productivity, which gives a stable equilibrium elevation and a critical rate of sea-level rise above which a marsh drowns. Whether wetlands survive depends on sediment supply and on room to migrate landward, which coastal cities often take away. For urban design, the coast is where green infrastructure, flood defence and carbon accounting meet; the models are small, but the accounting of carbon removal by restoration is uncertain enough that it should be reported as a range, never as a credit.

##### Cited Findings

- Vegetated coastal habitats contribute far more per unit area to long-term carbon sequestration than terrestrial forests, despite a global area one to two orders of magnitude smaller, in part because they trap suspended matter during tidal inundation; they are being lost at critical rates [Mcleod et al. 2011, Front. Ecol. Environ. 9:552–560 [V]](https://doi.org/10.1890/110004) {abs}. Marine vegetation accounts for a large share of carbon burial in ocean sediments [Duarte, Middelburg and Caraco 2005, Biogeosciences 2:1–8 [V]](https://doi.org/10.5194/bg-2-1-2005) {abs}; seagrass soils are a globally significant carbon stock [Fourqurean et al. 2012, Nat. Geosci. 5:505–509 [V]](https://doi.org/10.1038/ngeo1477) {mem}.
- Morris's model makes marsh productivity a parabolic function of relative elevation below mean high water and accretion a function of productivity and sediment, which gives an equilibrium elevation that tracks sea level up to a critical rate [Morris et al. 2002, Ecology 83:2869–2877 [V]](https://doi.org/10.1890/0012-9658(2002)083[2869:ROCWTR]2.0.CO;2) {mem} (eq. M for the forms). Numerical models of marsh evolution are reviewed in [Fagherazzi et al. 2012, Rev. Geophys. 50:RG1002 [V]](https://doi.org/10.1029/2011RG000359) {abs}.
- Tidal wetlands are more resilient to sea-level rise than assumed where sediment and accommodation space allow, and human impacts (dams, embankments, coastal squeeze) are the main threat [Kirwan and Megonigal 2013, Nature 504:53–60 [V]](https://doi.org/10.1038/nature12856) {mem}; global coastal wetlands could even gain area by 2100 if room for landward migration is kept [Schuerch et al. 2018, Nature 561:231–234 [V]](https://doi.org/10.1038/s41586-018-0476-5) {mem}.
- The Global Mangrove Watch mapped mangrove extent for 2010 from radar and optical data [Bunting et al. 2018, Remote Sens. 10:1669 [V]](https://doi.org/10.3390/rs10101669) {abs}; mangrove canopy height relates globally to precipitation, temperature and cyclone frequency [Simard et al. 2019, Nat. Geosci. 12:40–45 [V]](https://doi.org/10.1038/s41561-018-0279-1) {abs}.
- Carbon removal by restoring coastal vegetation is uncertain and unreliable as a negative emission, because of variable and erroneous burial rates, lateral transport, emissions of CH₄ and N₂O, carbonate formation, losses to future change and the questionable cost-effectiveness [Williamson and Gattuso 2022, Front. Clim. 4:853666 [V]](https://doi.org/10.3389/fclim.2022.853666) {abs}; the open questions of blue carbon science are set out in [Macreadie et al. 2019, Nat. Commun. 10:3998 [V]](https://doi.org/10.1038/s41467-019-11693-w) {abs}.

##### Inferences

- **A marsh elevation model is a one-dimensional ODE** dz/dt = (q + kB(D))·D-dependent sediment term − dSLR/dt with B parabolic in depth D: its equilibrium and critical rate of sea-level rise are closed forms, a test for the infrastructure. It belongs in a `coasts` bridge (geography's README names it as a candidate joining geography and oceanography) or in ecology. derived here.
- **Blue carbon accounting** belongs with the bookkeeping model of §3 (stocks and burial rates by habitat as declared data with ranges), reported as intervals; the risk domains' credal approach (ADR 0149's library of damage functions as a credal set) is the right model for the spread of burial rates. derived here.
- **Mangroves and marshes as defence**: wave attenuation and surge reduction by vegetation is a hydraulic question (oceanography's waves, disaster-risk's hazard maps) to be composed in the API, not in ecology. derived here.

##### Gaps

- Burial rates vary by an order of magnitude within habitat types; the fate of eroded blue carbon, the CH₄ and N₂O offsets and carbonate formation in seagrass are poorly known.
- Marsh models need sediment supply, which is rarely measured and is falling behind dams.
- Morris's forms and the findings of Kirwan and Megonigal and of Schuerch et al. are from memory; the abstracts were not available.

#### 16. Urban Water and Biogeochemistry Have One Mature Engineering Model, SWMM, and a Science of Urban Streams and Soils That No Model Integrates

##### Takeaway

Cities alter every flux of this Part: sealed surfaces and pipes make runoff fast and large; fertilised lawns, pets, wastewater and road salt load nutrients and ions; compacted and sealed soils store less water but sometimes surprising amounts of carbon; heat and drainage change evapotranspiration. EPA's SWMM, in the public domain, is the engineering standard: subcatchments as nonlinear reservoirs with infiltration, low-impact development controls as layered storages, and links routed by kinematic or dynamic wave. Activated sludge models (ASM1 to ASM3) are the standard of wastewater treatment, with benchmark plants. The ecological science (urban stream syndrome, salinisation, the urban nutrient budget) is empirical, and no model joins SWMM's hydraulics to the receiving water's ecology and the soil's carbon. This is where the infrastructure can add something distinct, since its civil-engineering domain already holds EPANET-class network hydraulics.

##### Cited Findings

- SWMM (Storm Water Management Model, version 5) is a dynamic hydrology–hydraulics–water-quality model for single events or continuous simulation of runoff from primarily urban areas, written in C and released in the public domain (README of github.com/USEPA/Stormwater-Management-Model, read this session); an applications manual gives worked examples [Gironás et al. 2010, Environ. Model. Softw. 25:813–814 [V]](https://doi.org/10.1016/j.envsoft.2009.11.009) {mem}. Its reference manuals (Rossman and Huber 2016, EPA/600/R-15/162A, hydrology; Rossman 2017, hydraulics) define the subcatchment as a nonlinear reservoir, dd/dt = i − e − f − q with q = (W/A)(1.49/n)(d − d_s)^(5/3) S^(1/2) in US units, infiltration by Horton, Green–Ampt or curve number, and routing by steady flow, kinematic wave or the full dynamic wave (eq. M) [M] {mem}. PySWMM drives the engine from Python (BSD-2, read this session) [McDonnell et al. 2020, J. Open Source Softw. 5:2292 [V]](https://doi.org/10.21105/joss.02292) {abs}.
- Models for low-impact urban drainage were reviewed for their representation of source controls and found to need better treatment of infiltration, evapotranspiration and water quality [Elliott and Trowsdale 2007, Environ. Model. Softw. 22:394–405 [V]](https://doi.org/10.1016/j.envsoft.2005.12.005) {mem}. The terms SUDS, LID, BMPs, WSUD and green infrastructure overlap and their usage is traced in [Fletcher et al. 2015, Urban Water J. 12:525–542 [V]](https://doi.org/10.1080/1573062X.2014.916314) {abs}. Green roofs retain a substantial part of rainfall, depending on substrate depth, slope, season and event size, and can be sources of nutrients [Berndtsson 2010, Ecol. Eng. 36:351–360 [V]](https://doi.org/10.1016/j.ecoleng.2009.12.014) {mem}.
- A review of 100 watershed-scale studies found the cumulative effectiveness of networks of stormwater control measures better studied for peaks and volumes than for baseflow, recharge and evapotranspiration [Jefferson et al. 2017, Hydrol. Process. 31:4056–4080 [V]](https://doi.org/10.1002/hyp.11347) {abs}.
- The urban stream syndrome is the consistent degradation of streams draining urban land (flashier hydrographs, elevated nutrients and contaminants, altered channels, reduced biotic richness), driven mostly by stormwater delivered through pipes from impervious surfaces [Walsh et al. 2005, J. N. Am. Benthol. Soc. 24:706–723 [V]](https://doi.org/10.1899/04-028.1) {abs}.
- In urban watersheds, lawn fertilisation and pet waste supplied most nitrogen and phosphorus inputs; watersheds exported most phosphorus via stormwater while apparently retaining nitrogen [Hobbie et al. 2017, Proc. Natl Acad. Sci. USA 114:4177–4182 [V]](https://doi.org/10.1073/pnas.1618536114) {abs}. Road salt has increased the salinity of fresh water in the north-eastern United States [Kaushal et al. 2005, Proc. Natl Acad. Sci. USA 102:13517–13520 [V]](https://doi.org/10.1073/pnas.0506414102) {abs}, part of a continental freshwater salinisation syndrome [Kaushal et al. 2018, Proc. Natl Acad. Sci. USA 115:E574–E583 [V]](https://doi.org/10.1073/pnas.1711234115) {abs}.
- Urban soils are heterogeneous, compacted and often sealed, with altered temperature, moisture and contamination [Pouyat et al. 2010, in *Urban Ecosystem Ecology*, Agron. Monogr. 55:119–152 [V]](https://doi.org/10.2134/agronmonogr55.c7) {mem}; soils under urban green space can hold as much organic carbon as, or more than, regional agricultural soils [Edmondson et al. 2012, Sci. Rep. 2:963 [V]](https://doi.org/10.1038/srep00963) {mem}. Urban ecological systems join biophysical and social components [Pickett et al. 2001, Annu. Rev. Ecol. Syst. 32:127–157 [V]](https://doi.org/10.1146/annurev.ecolsys.32.081501.114012) {abs}; [Grimm et al. 2008, Science 319:756–760 [V]](https://doi.org/10.1126/science.1150195) {abs}.
- Activated sludge models ASM1, ASM2, ASM2d and ASM3 represent wastewater treatment as Monod-type reaction networks in a Petersen (stoichiometric) matrix (Henze et al. 2000, IWA Scientific and Technical Report 9, reissued with [Henze et al. 2015, Water Intell. Online 5 [V]](https://doi.org/10.2166/9781780402369)) {mem}; benchmark simulation models with fixed plant layouts and influent files make control strategies comparable [Jeppsson et al. 2007, Water Sci. Technol. 56(8):67–78 [V]](https://doi.org/10.2166/wst.2007.604) {abs}. N₂O from wastewater treatment ranges from negligible to a few per cent of the nitrogen load, mostly from ammonia oxidisers in aerated zones; plants with high nitrogen removal emit less [Law et al. 2012, Phil. Trans. R. Soc. B 367:1265–1277 [V]](https://doi.org/10.1098/rstb.2011.0317) {abs}.
- Threats to human water security and to river biodiversity coincide over much of the world, and the investment that relieves the first often worsens the second [Vörösmarty et al. 2010, Nature 467:555–561 [V]](https://doi.org/10.1038/nature09440) {mem}.

##### Inferences

- **SWMM is the first urban target and belongs to civil engineering's planned `drainage`**, as its README already says: physis's networks of conduits (Todini–Pilati) handle pressurised flow; free-surface flow needs the Saint-Venant equations on networks (§7) in physis's `continuum`; the subcatchment's nonlinear reservoir and the LID layers are small ODEs (kinesis). SWMM's engine is public domain, so its algorithms may be studied and its example files used as fixtures, and the C code itself is a reference implementation for comparison. derived here.
- **Green infrastructure as declared stores**: a green roof, a bioretention cell or a permeable pavement is a layered bucket (surface, soil, storage, drain) with evapotranspiration from §5; the same object serves SWMM's LID controls, an urban water balance and a design's hydrological score. It belongs in civil engineering (or the hydrology domain's urban module), composed in the API with the architecture domain's `shell` and the Design Studio. derived here.
- **Urban biogeochemistry**: a nutrient budget of an urban catchment (inputs from lawns, pets, deposition, wastewater; export by stormwater and sewers) is an accounting identity like the carbon budget; industrial ecology's `flows` (material flow analysis with reconciliation) is already the right tool, with phosphorus and nitrogen as substances. derived here.
- **Wastewater**: ASM1 is a well-specified reaction network (13 states, 8 processes) with a benchmark plant (BSM1); it belongs to civil engineering (a `wastewater` module) on physis's chemistry; its N₂O would join industrial ecology's inventory. derived here.
- **Urban soils**: a soil carbon model with urban inputs (clippings, mulch, compost, sealing) is the §1 compartment system with declared management; it belongs with soils. derived here.

##### Gaps

- SWMM's parameters (width, roughness, depression storage) are calibrated and transfer poorly; its water quality (build-up and wash-off) is empirical.
- Long-term performance of green infrastructure (clogging, vegetation change) and its evapotranspiration are poorly measured; network effects at the catchment scale are rarely shown.
- The biogeochemistry of urban soils and of urban streams (hyporheic exchange in buried and piped streams) lacks process models.
- SWMM's nonlinear-reservoir equation and the ASM report are cited from memory; the EPA manuals have no DOIs.

#### 17. The Open Records of Soils, Water and the Ocean Are Rich, but Their Licences Range From Public Domain to No Redistribution, and None Is Yet in the Data Library

##### Takeaway

Every model family above has an open record to be held to: flux towers (FLUXNET2015), catchments (CAMELS, Caravan, GRDC, NWIS), soils (SoilGrids, WoSIS, HWSD), the carbon budget's tables, surface and interior ocean carbon (SOCAT, GLODAP), floats (Argo), climatologies (World Ocean Atlas), and lakes (LAGOS-NE, GLEON's sensor data). The data library holds none of them; it holds HYCOM's column, ERA5 through Open-Meteo, ETOPO 2022 and the JRC's flood maps. Licences differ: several are CC BY 4.0, United States federal data are public domain, HWSD v2 is (from memory) non-commercial, and GRDC's general policy forbids redistribution. Data stay in `data/cache/` and are never committed, so even restrictive terms permit use, but fixtures committed to `tests/fixtures/` must be from redistributable sources.

##### Cited Findings

- CAMELS gives attributes for 671 catchments in the contiguous United States minimally affected by human activities, complementing daily forcing and streamflow [Addor et al. 2017, Hydrol. Earth Syst. Sci. 21:5293–5313 [V]](https://doi.org/10.5194/hess-21-5293-2017) {abs}; the forcing and streamflow were assembled with benchmark model runs in [Newman et al. 2015, Hydrol. Earth Syst. Sci. 19:209–223 [V]](https://doi.org/10.5194/hess-19-209-2015) {abs}. Caravan standardises seven large-sample datasets into forcing, streamflow and attributes for 6,830 catchments, with code to extend it in the cloud [Kratzert et al. 2023, Sci. Data 10:61 [V]](https://doi.org/10.1038/s41597-023-01975-w) {abs}. MOPEX was the earlier large-sample basis [Duan et al. 2006, J. Hydrol. 320:3–17 [V]](https://doi.org/10.1016/j.jhydrol.2005.07.031) {abs}.
- GRDC's general data policy restricts use to non-commercial purposes and does not let users redistribute; provider-specific licences may permit more (GRDC data policy page, read this session) [V].
- SoilGrids 2.0 maps soil properties at 250 m with quantified uncertainty [Poggio et al. 2021, SOIL 7:217–240 [V]](https://doi.org/10.5194/soil-7-217-2021) {abs}, under CC BY 4.0 (ISRIC page, read this session) [V]; its predecessor is [Hengl et al. 2017, PLoS ONE 12:e0169748 [V]](https://doi.org/10.1371/journal.pone.0169748) {abs}. WoSIS provides the standardised profiles behind it [Batjes, Ribeiro and van Oostrum 2020, Earth Syst. Sci. Data 12:299–320 [V]](https://doi.org/10.5194/essd-12-299-2020) {abs}.
- ERA5 [Hersbach et al. 2020, Q. J. R. Meteorol. Soc. 146:1999–2049 [V]](https://doi.org/10.1002/qj.3803) {abs} and ERA5-Land, a 9 km land reanalysis [Muñoz-Sabater et al. 2021, Earth Syst. Sci. Data 13:4349–4383 [V]](https://doi.org/10.5194/essd-13-4349-2021) {abs}, are the default forcings of land and catchment models; HydroSHEDS [Lehner, Verdin and Jarvis 2008, Eos 89:93–94 [V]](https://doi.org/10.1029/2008EO100001) {abs}, HydroATLAS [Linke et al. 2019, Sci. Data 6:283 [V]](https://doi.org/10.1038/s41597-019-0300-6) {abs} and HydroLAKES [Messager et al. 2016, Nat. Commun. 7:13603 [V]](https://doi.org/10.1038/ncomms13603) {abs} give river networks, basin attributes and 1.4 million lakes.
- FLUXNET-CH4 Version 1.0 is the first open global dataset of eddy-covariance methane fluxes [Delwiche et al. 2021, Earth Syst. Sci. Data 13:3607–3689 [V]](https://doi.org/10.5194/essd-13-3607-2021) {abs}.

| Dataset | What and how large | Licence or terms | Access | Record |
|---|---|---|---|---|
| FLUXNET2015 | 212 sites, >1,500 site-years, half-hourly to yearly; a site is tens to hundreds of MB | CC BY 4.0 (from memory; earlier Tier 2 terms were restrictive) | fluxnet.org/data/fluxnet2015-dataset/ | [V] paper; licence [M] |
| ONEFlux | processing code | BSD-style (LBNL), licence file read | github.com/fluxnet/ONEFlux | [V] |
| CAMELS (US) | 671 catchments, daily, ~1–3 GB in all | public, via NCAR (terms not verified) | ral.ucar.edu or gdex.ucar.edu | [V] paper; licence [M] |
| Caravan | 6,830 catchments, daily | CC BY 4.0 for the dataset (from memory); constituents keep their own terms | Zenodo | [V] paper; licence [M] |
| GRDC | >10,000 stations (from memory) | general policy non-commercial, no redistribution | grdc.bafg.de | [V] terms page |
| USGS NWIS | United States gauges, daily and instantaneous | public domain (US federal) | waterdata.usgs.gov | [M] |
| SoilGrids 2.0 | global 250 m soil properties, six depths | CC BY 4.0 | soilgrids.org | [V] |
| WoSIS | standardised soil profiles | mostly CC BY 4.0, some restricted (from memory) | isric.org | [V] paper; licence [M] |
| HWSD v2.0 | global soil map, ~1 km | FAO/IIASA; CC BY-NC-SA 3.0 IGO (from memory): non-commercial | fao.org soils portal | [M]; licence problem |
| Global Carbon Budget | annual global and national tables | CC BY 4.0 (from memory), doi:10.18160/GCP-2024 | ICOS Carbon Portal | [V] DOI; licence [M] |
| SOCAT | surface fCO₂, ~10⁷ measurements (from memory) | website CC BY 4.0 (read) | socat.info | [V] website |
| GLODAPv2.2023 | interior bottle data, ~1.4 million samples (from memory) | website CC BY 4.0 (read) | glodap.info | [V] website |
| Argo (and BGC-Argo) | more than two million profiles (from memory) | free and unrestricted (Argo data policy, from memory) | argo.ucsd.edu; doi:10.17882/42182 | [V] paper; terms [M] |
| World Ocean Atlas 2023 | 1°/0.25° climatologies of T, S, O₂, nutrients | NOAA, public domain (from memory) | ncei.noaa.gov | [M] |
| LAGOS-NE | thousands of US lakes, water quality and context | EDI, CC BY 4.0 (from memory) | portal.edirepository.org | [V] paper; licence [M] |
| GLEON | high-frequency buoy data from many lakes | per-site data policies, much via EDI | gleon.org | [V] paper; terms [M] |

##### Inferences

- **First readers** (data library, `data/products/`): a CAMELS/Caravan basin reader, a FLUXNET2015 site reader, a SoilGrids point and tile reader, and the Global Carbon Budget's tables, each with its licence kept with the record (as the data library already does for GBIF-like mixed licences). derived here.
- **GRDC and HWSD** may be used in the cache but must not supply committed fixtures; a check in the data library should refuse to write such records into `tests/fixtures/`. derived here.

##### Gaps

- The licences marked "from memory" must be read from each provider before a reader is written.
- Station networks are sparse where cities grow fastest (Africa, South Asia); urban gauges and urban flux towers are few.

### Insufficiency in the Infrastructure

##### What Exists

The infrastructure has pieces of this Part, scattered across many places, and no model of water, soil or carbon in motion:

- `domains/ecology/ecosystems/` computes InVEST's four services on a grid of land cover. Water yield uses Fu's Budyko curve with ω = Z·AWC/P + 1.25, and soil loss uses RUSLE's R·K·LS·C·P with McCool's slope factor. Both are steady and annual, with no store, no routing and no time.
- `domains/geography/js/hydrology.js` holds D8 flow directions, Priority-Flood filling and watersheds in provisional JavaScript.
- `domains/civil-engineering/water/` solves pressurised networks (EPANET). Its `drainage` (SWMM) is planned.
- `domains/oceanography/water/` presumes the upper ocean's density and current. Its `seawater` and `biogeochemistry` are planned.
- `domains/industrial-ecology/` holds the GPC inventory (`emissions`) and what waste emits by the IPCC's methods (`waste`/`treatment.hpp`), but no wastewater treatment process model.
- In `domains/climate/`, the C++ energy balance and overturning (ADR 0135) exist. ADR 0195 added the modules `geochem_sphere` and `landscape`, which contain a stiff atmospheric chemistry, but no carbon cycle, no ocean carbonate system and no impulse response.
- `foundations/physis/continuum/` holds heat conduction, kinematic waves on networks, transport on graphs, capillarity, two-layer flow and convection: the kinematic wave is there, Saint-Venant is not.
- `foundations/kinesis/balance/` runs and learns balance laws of a density on a graph of cells. `densities/` holds a Markov generator on a grid. `catalogue/` holds thirty models, none of them biogeochemical.
- The API's `hydro_criticality.hpp` (ADR 0201) and `urban_water_opt.hpp` (ADR 0203) compose urban water criticality and optimisation without any hydrological model beneath them.
- The data library holds HYCOM's ocean column (`data/products/ocean_column.py`), Open-Meteo's hourly ERA5-based weather, ETOPO 2022, terrain tiles and the JRC's flood maps (`freetown_flood.py`, `damage_functions.py`). It holds no streamflow, flux-tower, soil, carbon or ocean-chemistry record.

##### What Is Missing

| What exists (path) | What is missing | Priority | Where it belongs |
|---|---|---|---|
| — | **A hydrology domain**, a bridge over geography and meteorology (and later geophysics for groundwater). Proposed modules: `catchments` (GR4J, HBV, TOPMODEL, the SCS curve number; KGE and NSE), `columns` (Richards, Green–Ampt, the bucket), `evaporation` (Penman–Monteith with FAO-56, Priestley–Taylor, Hargreaves, Budyko), `routing` (Muskingum–Cunge, kinematic and diffusive waves), `groundwater` (Theis, Thiem, a finite-volume Darcy solver, MODFLOW 6 inputs read), `snow` (degree-day, enhanced temperature index), `glaciers` (volume–area scaling, mass balance) | first | new domain `domains/hydrology`, declaring physis, kinesis, tyche, heuresis |
| `domains/ecology/ecosystems/services.hpp` (`fu_budyko`) | Budyko and Fu as functions of hydrology's `evaporation`, called by `ecosystems` | next (with the domain) | hydrology; ecology then declares hydrology (both at heights where this is acyclic) |
| `domains/geography/js/hydrology.js` (D8, Priority-Flood) | D8 and D∞, flow accumulation, the χ transform, Strahler order in C++ | first | geography (C++) or physis `computational_geometry` for the general parts on grids |
| `foundations/physis/continuum/kinematic_waves.hpp` | Saint-Venant on networks of channels (diffusive and dynamic waves, Preissmann), and the shallow-water equations on a 2-D mesh for floods | next | physis `continuum` |
| — | **A soils module** of compartment models: RothC, Yasso (AWEN), CENTURY/DayCent's pools, MIMICS and Millennial's microbial forms, with Lloyd–Taylor and Q10 modifiers, and nitrogen with N₂O by hole-in-the-pipe and the IPCC's Tier 1 | first (RothC, Yasso); next (microbial, N) | a new field `domains/soils`, or a module of ecology; this Part prefers a field at height 0 on physis and kinesis, since agriculture, climate and urban science will all use it |
| `foundations/kinesis/` (no compartment object) | A linear compartment system dx/dt = Bu + ξ(t)AKx, with steady state, transit time and age as phase-type laws (Metzler–Sierra), and its stochastic and nonlinear generalisations | first | kinesis (general; names no object in nature); physis's phase-type first passage is related and can be reused |
| — | A bookkeeping model of emissions from land-use change (Houghton's response curves), and the global budget's identity with its imbalance | next | ecology (land) and climate (budget) |
| `domains/climate/` (energy balance, overturning) | Joos's impulse-response function and a box model of carbon (atmosphere, mixed layer, deep ocean, land) | next | climate |
| `domains/oceanography/` (`seawater`, `biogeochemistry` planned) | TEOS-10 for seawater; the carbonate system (constants of Lueker, Dickson; solvers after SolveSAPHE; Revelle factor; Ω for aragonite and calcite); air–sea flux by Wanninkhof's k | next | oceanography `seawater` and `biogeochemistry`; the air–sea bridge for fluxes |
| — | An NPZD model and a mixed-layer column (k-ε or KPP, after GOTM) shared by lakes and the ocean | next | the turbulence closures in physis `continuum`; NPZD in oceanography's `biogeochemistry`, with lakes calling it |
| — | **Lakes**: Carpenter's phosphorus model with its folds, Vollenweider's loading, a one-dimensional thermal column (after GLM, Simstrat), and the Schmidt stability | first (Carpenter, closed form); later (column) | hydrology (`lakes`) or a freshwater module; Carpenter's model can be checked by kinesis's `transitions` |
| — | Landscape evolution by stream power and hillslope diffusion (after Landlab, fastscape) with the χ method | later | geophysics (or geography's physical branch), on physis |
| — | Wetlands and peat: Clymo's model, methane by Walter–Heimann-like production, oxidation and transport | later | ecology or the coasts bridge |
| — | **A coasts bridge** (marsh accretion after Morris, mangroves and seagrass as blue carbon stocks) | later | `domains/coasts`, a bridge over geography, oceanography and ecology, as geography's README already names |
| `domains/civil-engineering/` (`drainage` planned) | SWMM's runoff (nonlinear reservoir), infiltration (Horton, Green–Ampt, curve number) and dynamic routing; green roofs and sustainable drainage as low-impact development controls; SWMM's `.inp` read | first | civil-engineering `drainage` |
| `domains/industrial-ecology/waste/` | Wastewater treatment by ASM1 (with the BSM1 benchmark), nutrients and N₂O from treatment | later | civil-engineering `wastewater`, with emissions carried into industrial ecology's inventory as `treatment.hpp` already does for solid waste |
| `foundations/tyche/` | Skill scores of hydrology (NSE, KGE and its decomposition, the Gupta benchmark of −0.41), GLUE-like sensitivity, and split-sample tests | first | tyche `testing` or `time_series` (KGE is general) |
| `data/products/` | Readers for CAMELS and Caravan basins, a FLUXNET2015 site, SoilGrids, the Global Carbon Budget tables, GLODAP and SOCAT, USGS NWIS | first (CAMELS, FLUXNET, SoilGrids); next (GCB, GLODAP, NWIS) | data library |

##### Whether Hydrology Deserves a Domain

Yes. A domain's place is decided by what names an object in nature: catchments, rivers, aquifers, snowpacks and glaciers are such objects, and they are named by none of the existing domains.

- **No existing domain owns them.** Geography holds only D8 in JavaScript. Meteorology holds the atmosphere, civil engineering holds pipes, and ecology holds Budyko only as one service among four.
- **Water is needed across the infrastructure.** Disaster risk reads flood maps that it cannot produce. Urban science's criticality and optimisation of urban water (ADR 0201, ADR 0203) have no runoff beneath them. Ecology and climate need soil moisture and evapotranspiration.
- **The order permits a bridge.** Hydrology should be a bridge at height 3, over geography (height 2) and meteorology (height 2); tides and air–sea are at height 3 as well. Ecology (height 5) and climate (height 4) can then declare it, and urban risk management (height 2) cannot. That last point argues for keeping the general solvers (Saint-Venant, Richards, Darcy) in physis. Then urban science, civil engineering and disaster risk can each compose what they need without standing above hydrology.
- **Change discipline.** CLAUDE.md §6.5 requires that the user agree before a domain is added. This Part only recommends.

##### Duplication and Placement Problems Noticed

- **ADR 0195's climate modules duplicate foundations.** `geochem_sphere` and `landscape` carry their own SplitMix64 and xoshiro256** generators, a Rosenbrock integrator, a spherical Laplacian and continuation of folds and Hopf points. These are calx's `random` and `integrators`, physis's discretisation and its continuation (decision 0022), and kinesis's `transitions`. This is contrary to "reuse before writing" (§2.1).
- **ADR 0201 and 0203 compose urban water without hydrology.** Once hydrology exists, their state should come from its models, not from declared series.
- **`ecosystems` computes Budyko and RUSLE in place.** When hydrology and an erosion module exist, these should move down so that ecology uses them, as the foundations rule asks.

### Test Cases and Small Records

##### Closed Forms and Published Benchmark Values

Each of these can be held exactly or to a published table by a check on calx's `verification`.

| Case | What is checked | Source |
|---|---|---|
| Linear soil compartment model | x* = −(ξAK)⁻¹Bu; mean transit time = Σx*/Σu; age and transit-time densities as phase-type laws, their means against the matrix formulas | [Sierra and Müller 2015, Ecol. Monogr. 85:505–524 [V]](https://doi.org/10.1890/15-0361.1); [Metzler and Sierra 2018, Math. Geosci. 50:1–34 [V]](https://doi.org/10.1007/s11004-017-9690-1) |
| Microbial soil model (two pools) | S* = mK/(εV − m), independent of input; B* = εI/((1 − ε)m); the damped oscillation about it | derived here (§1), after [Allison, Wallenstein and Bradford 2010, Nat. Geosci. 3:336–340 [V]](https://doi.org/10.1038/ngeo846) |
| RothC | a 1,000-year spin-up to equilibrium under constant input; the published rate constants (DPM 10, RPM 0.3, BIO 0.66, HUM 0.02 yr⁻¹, eq. M) | Coleman and Jenkinson's manual (no DOI; [M]) |
| FAO-56 | ET₀ worked examples (the manual's Examples 17–18, daily and hourly), to 0.1 mm d⁻¹ | [Allen et al. 1998, FAO Irrigation and Drainage Paper 56 [M]] (no DOI) |
| Priestley–Taylor | α = 1.26 over saturated surfaces; the equilibrium evaporation ΔR_n/(Δ + γ) | [Priestley and Taylor 1972, Mon. Weather Rev. 100:81–92 [V]](https://doi.org/10.1175/1520-0493(1972)100<0081:OTAOSH>2.3.CO;2) |
| Budyko and Fu | limits E/P → 0 as φ → 0 and E/P → 1 as φ → ∞; in Fu's form E/P = 1 + φ − (1 + φ^ω)^(1/ω), E/P = 0 at ω = 1 for every φ and E/P → min(1, φ) as ω → ∞ | derived here (§5); [Zhang, Dawes and Walker 2001, Water Resour. Res. 37:701–708 [V]](https://doi.org/10.1029/2000WR900325) |
| Theis well | drawdown s = Q/(4πT)·E₁(u), u = r²S/(4Tt); the published table of W(u); Cooper–Jacob's approximation for u < 0.01 | [Theis 1935, Trans. AGU 16:519–524 [V]](https://doi.org/10.1029/TR016i002p00519) |
| Thiem well | s₁ − s₂ = Q/(2πT)·ln(r₂/r₁) at steady state | (eq. M) |
| GR4J | the four equations, with airGR's example basin as a regression against its published run | [Perrin, Michel and Andréassian 2003, J. Hydrol. 279:275–289 [V]](https://doi.org/10.1016/S0022-1694(03)00225-7) |
| KGE | the mean-flow benchmark KGE = 1 − √2 ≈ −0.41 | [Knoben, Freer and Woods 2019, Hydrol. Earth Syst. Sci. 23:4323–4331 [V]](https://doi.org/10.5194/hess-23-4323-2019) |
| Muskingum–Cunge | a triangular hydrograph routed through a uniform reach against the kinematic wave's analytic shift and the diffusive wave's attenuation | (eq. M) |
| Degree-day melt | M = DDF·max(T − T₀, 0); a snowpack's disappearance date under a constant temperature | (eq. M) |
| Glacier volume–area | V = cA^γ with γ = 1.375 | [Bahr, Meier and Peckham 1997, J. Geophys. Res. 102:20355–20362 [V]](https://doi.org/10.1029/97JB01696) |
| Stream power | the steady profile S = (U/K)^(1/n) A^(−m/n); elevation linear in χ; the hillslope parabola z = U(L² − x²)/(2D) | derived here (§10); [Perron and Royden 2013, Earth Surf. Process. Landf. 38:570–576 [V]](https://doi.org/10.1002/esp.3302) |
| Clymo's peat | accumulation to M* = p/α; M(t) = (p/α)(1 − e^(−αt)) | [Clymo 1984, Phil. Trans. R. Soc. B 303:605–654 [V]](https://doi.org/10.1098/rstb.1984.0002) |
| Carpenter's lake | dP/dt = L − sP + rP^q/(m^q + P^q): the folds as L varies, the hysteresis loop, the return rate at each equilibrium | [Carpenter, Ludwig and Brock 1999, Ecol. Appl. 9:751–771 [V]](https://doi.org/10.1890/1051-0761(1999)009[0751:MOEFLS]2.0.CO;2) |
| NPZ | equilibria and the Hopf point of a three-box model with Ivlev or Holling grazing | (eq. M), after [Franks 2002, J. Oceanogr. 58:379–387 [V]](https://doi.org/10.1023/A:1015874028196) |
| Carbonate system | Orr et al.'s test inputs (A_T, C_T, S, T, P, nutrients) and the agreement bands (0.2 µatm, 0.0002 pH, 0.1 µmol kg⁻¹ CO₃²⁻) | [Orr et al. 2015, Biogeosciences 12:1483–1510 [V]](https://doi.org/10.5194/bg-12-1483-2015) |
| Joos's impulse response | the published coefficients and time-scales for the airborne fraction of a pulse | [Joos et al. 2013, Atmos. Chem. Phys. 13:2793–2825 [V]](https://doi.org/10.5194/acp-13-2793-2013) |
| Global carbon budget | the identity E_FOS + E_LUC = G_ATM + S_OCEAN + S_LAND + B_IM, with 2023's values (10.1, 1.0, 5.9, 2.9, 2.3, −0.02 GtC yr⁻¹) | [Friedlingstein et al. 2025, Earth Syst. Sci. Data 17:965–1039 [V]](https://doi.org/10.5194/essd-17-965-2025) |
| BSM1 | the open-loop steady state and the performance indices of the Benchmark Simulation Model No. 1 | [Gernaey et al. 2014, IWA Scientific and Technical Report 23 [M]] (DOI not verified) |

##### Small Open Records for Fixtures

| Record | Size | Licence or terms | URL | Fixture? |
|---|---|---|---|---|
| airGR's `L0123001` (a French basin, daily) | a few hundred kB | ships with airGR (GPL-2); the data's own terms are not stated | cran.r-project.org/package=airGR | no: the data's terms are unclear (licence problem) |
| One CAMELS basin (forcing, streamflow, attributes) | about 1 MB | NCAR distribution; US federal streamflow is public domain [M] | ral.ucar.edu (CAMELS) | yes, after the licence is read |
| One Caravan basin | about 1 MB | CC BY 4.0 for the dataset [M]; constituent licences vary | zenodo.org (Caravan) | yes, if the basin's source permits |
| One USGS NWIS gauge | kB to MB | public domain (US federal) [M] | waterdata.usgs.gov | yes |
| MODFLOW 6 examples | small text inputs | public domain (USGS) [V] | github.com/MODFLOW-ORG/modflow6-examples | yes |
| SWMM `Example1.inp` | a few kB | public domain (EPA) [V] | github.com/USEPA/Stormwater-Management-Model | yes |
| One FLUXNET2015 site (FULLSET, daily) | 1–20 MB | CC BY 4.0 [M] | fluxnet.org | yes, after the licence is read |
| A GLODAP cruise or a few hundred bottles | about 100 kB | CC BY 4.0 (website) [V] | glodap.info | yes |
| SOCAT, one cruise | about 100 kB | CC BY 4.0 (website) [V] | socat.info | yes |
| Global Carbon Budget global table | about 50 kB | CC BY 4.0 [M]; doi:10.18160/GCP-2024 | globalcarbonbudget.org | yes, after the licence is read |
| SoilGrids, one profile point | about 10 kB | CC BY 4.0 [V] | soilgrids.org | yes |
| HWSD v2.0 | about 100 MB | FAO/IIASA, CC BY-NC-SA 3.0 IGO [M] | fao.org | no: non-commercial (licence problem) |
| GRDC station series | kB | non-commercial, no redistribution [V] | grdc.bafg.de | no (licence problem) |
| Argo, one float's profiles | about 1 MB | free, unrestricted [M]; doi:10.17882/42182 | argo.ucsd.edu | yes |
| World Ocean Atlas, one 1° column | kB | NOAA, public domain [M] | ncei.noaa.gov | yes |
| LAGOS-NE, one lake's records | kB | EDI, CC BY 4.0 [M] | portal.edirepository.org | yes, after the licence is read |
| North Temperate Lakes LTER, Lake Mendota buoy | MB | EDI, CC BY 4.0 [M] | portal.edirepository.org | yes, after the licence is read |
| BSM1 influent files | about 1 MB | IWA task group distribution; terms not verified [M] | — | not until terms are read |

### Interfaces to Other Systems

Each family is given as state, inputs (forcings and parameters) and outputs, so that a composition (a work, the API or kybernesis's loop) can see what it must supply and what it receives. Units are SI unless the community's convention is stated.

| Family | State | Inputs (forcings) | Outputs | Couples to |
|---|---|---|---|---|
| Soil carbon (RothC, Yasso, CENTURY) | carbon per pool (kg C m⁻²); for CENTURY also N, P, S per pool | litter and manure inputs by quality; soil temperature, moisture or monthly climate; clay; cover; tillage | CO₂ efflux (heterotrophic respiration); SOC stock; transit time and age | land surface (temperature, moisture); vegetation (litter); agriculture; climate (CO₂) |
| Microbial soil models (MIMICS, Millennial) | substrate pools, microbial biomass, mineral-associated and particulate C | as above, plus mineralogy and pH | as above; priming, sensitivity to warming | as above |
| Nitrogen and N₂O | mineral N (NH₄⁺, NO₃⁻), organic N | N inputs (fertiliser, deposition, fixation, manure); WFPS; temperature; pH | N₂O, NO, N₂, NH₃ emissions; leaching of NO₃⁻ | catchments (leaching), atmosphere, industrial ecology's inventory |
| Global carbon budget and bookkeeping | stocks by reservoir; land-use areas by class and vintage | fossil emissions; land-use transitions; atmospheric CO₂; ocean and land models' sinks | E_LUC, S_LAND, S_OCEAN, B_IM; airborne fraction | climate; economics (emissions); ecology (land use) |
| Land surface (bucket, CLM, JULES, Noah-MP) | soil moisture and temperature by layer; snow; canopy water; vegetation C and N | shortwave and longwave radiation, air temperature, humidity, wind, pressure, precipitation (sub-daily); CO₂; land cover; soil texture | sensible and latent heat, runoff, soil moisture, GPP, NEE, albedo, skin temperature | meteorology (as lower boundary); hydrology (runoff); urban canopy models |
| Evapotranspiration (Penman–Monteith, Priestley–Taylor, Budyko) | none (diagnostic) or a store for Budyko-type water balance | net radiation, ground heat flux, temperature, vapour pressure deficit, wind, resistances; or long-term P and E_p | actual and reference ET; E/P | catchments; land surface; urban heat (cooling by vegetation) |
| Conceptual catchments (GR4J, HBV, TOPMODEL) and LSTM | store levels (production, routing, snow, soil); or LSTM cell state | daily (or hourly) P, T, PET; static attributes for LSTM | discharge at the outlet; ET; store levels | routing; flood risk; water supply; disaster risk |
| Distributed and macro-scale (VIC, mHM, PCR-GLOBWB, SWAT) | gridded or HRU stores, including groundwater and reservoirs | gridded meteorology; soils, land cover, topography; management (SWAT) | gridded runoff, discharge, ET, recharge; nutrients and sediment (SWAT) | routing; water quality; agriculture |
| Routing (Muskingum–Cunge, mizuRoute, CaMa-Flood) | discharge and storage per reach; floodplain depth | lateral inflow per reach; network topology and geometry | discharge, water level, inundated area | flood maps (disaster risk); lakes; coasts |
| Groundwater (Theis, MODFLOW) | hydraulic head per cell | recharge, pumping, boundary heads and fluxes; conductivity, storage | heads, drawdown, baseflow exchange with rivers | catchments (recharge, baseflow); water supply; land subsidence |
| Snow and glaciers (degree-day, ETI, OGGM) | snow water equivalent; glacier volume and area | temperature, precipitation (and shortwave for ETI); glacier outlines and topography | melt, runoff, mass balance, sea-level contribution | catchments; climate; sea level (oceanography) |
| Erosion (RUSLE, WEPP) | none (RUSLE, annual) or soil and rill states (WEPP) | rainfall erosivity or storm events; soil erodibility; slope and length; cover; practice | soil loss per area and year; sediment yield with a delivery ratio | land use; reservoirs (siltation); ecosystem services |
| Landscape evolution (stream power, Landlab) | elevation on a grid or mesh | uplift rate; erodibility; precipitation; diffusivity | elevation, drainage area, χ, sediment flux | geophysics (tectonics); geography (relief) |
| Wetlands, peat, methane | water-table depth; peat mass; labile carbon; CH₄ in pore water | water table or a hydrological model; soil temperature; NPP; vegetation (aerenchyma) | CH₄ emissions by diffusion, ebullition and plant transport; peat accumulation | land surface; climate (CH₄ budget); coasts |
| Lakes (Carpenter, GLM, PCLake) | P in water (and sediment); temperature profile; phytoplankton, zooplankton, macrophytes | nutrient loads; meteorology (radiation, wind, air temperature); inflows and outflows; morphometry | P concentration, chlorophyll, stratification, anoxia, ice; regime | catchments (loads, inflows); urban water; climate |
| Marine NPZD, PISCES, Darwin | nutrients, phytoplankton and zooplankton groups, detritus, DIC, alkalinity, O₂ | ocean physics (temperature, mixing, light, advection); atmospheric deposition; riverine inputs | primary production, export, air–sea CO₂ and O₂ fluxes, oxygen minimum zones | oceanography's physics; air–sea; fisheries (ecology) |
| Carbonate system (CO2SYS, mocsy) | none (equilibrium) | two of A_T, C_T, pH, pCO₂ (or fCO₂); temperature, salinity, pressure; nutrients | all the others; Ω_aragonite and Ω_calcite; Revelle factor | marine models; air–sea flux; reefs and shellfish |
| Coast (marsh accretion, blue carbon) | marsh elevation relative to sea level; biomass; organic and mineral sediment | rate of sea-level rise; tidal range; suspended sediment; productivity | accretion, drowning threshold, carbon burial | tides; oceanography; disaster risk (coastal defence) |
| Urban drainage (SWMM, LID) | depth on subcatchments; storage in LID units; flows and heads in pipes | rainfall hyetographs; impervious fraction; soils; pipe network | runoff, pipe flows, surcharge and flooding at nodes, pollutant loads | civil engineering's networks; urban science; disaster risk; lakes and rivers downstream |
| Wastewater (ASM1) | concentrations of soluble and particulate components per reactor | influent flow and composition; aeration; recycles | effluent quality; sludge; energy; N₂O | industrial ecology's inventory; rivers (loads) |

*Remark.* Two interface rules follow from the families above. First, a store's state must be carried between calls (kybernesis's wires to the next turn, or the API's session), since most of these models are stateful and their spin-up is long; this is unlike InVEST's steady services, which the infrastructure has so far composed. Second, the forcing set of a land or catchment model (radiation, temperature, humidity, wind, pressure, precipitation) is the same for all of them, so one forcing record type in the data library, ERA5-Land or station data in a declared form, serves every family. derived here.

### Insufficiency in the Field

Each point refers to the section whose cited findings support it. Where a point goes beyond those findings (ISIMIP's lake sector, the disagreement of interpolated pCO₂ in the Southern Ocean, the range of blue carbon stocks), it is from memory [M] {mem}.

##### Soils and Carbon

- **Spread in soil carbon projections.** Earth system models disagree on the present stock of soil carbon and on its response to warming by factors larger than the change itself (§1). Microbial models change the qualitative behaviour: the input-independent steady state derived in §1 is an example. They are not yet constrained well enough to replace first-order models. Radiocarbon is the strongest single constraint, and it is used by few models.
- **The land sink is a residual.** In the global carbon budget, S_LAND has the largest uncertainty after E_LUC (±1.0 against ±0.7 GtC yr⁻¹ in 2023), and the budget imbalance B_IM absorbs what the components miss (§3). Bookkeeping estimates of E_LUC disagree with dynamic global vegetation models by definitions as much as by processes.
- **Nitrous oxide.** Emission factors are lognormal with ranges of an order of magnitude. Hot spots and hot moments dominate fluxes measured by chambers, and the process models disagree on the response to fertiliser (§2).

##### Land Surface and Catchments

- **Land models lose to regressions.** In PLUMBER and its successors, land-surface models are beaten, for sensible heat especially, by simple empirical regressions on the same forcing (§4). Their structure, not their parameters, is the problem, and it is not known which structure is right.
- **Machine learning has overtaken conceptual models on gauged catchments**, the LSTM on CAMELS above all (§6). It does not conserve mass without a constraint, it extrapolates poorly to climates outside its training, and it says little about the process. The two traditions are not yet joined.
- **Equifinality and ungauged basins** remain (§6): many parameter sets fit a record equally, and prediction where there is no gauge relies on regionalisation, whose skill falls with distance and dissimilarity.
- **Human interventions** (reservoirs, abstraction, irrigation, urban drainage) are represented crudely in global models and are where most rivers now are.
- **Energy-balance closure** of eddy covariance (10–30% missing) biases every evaluation of evapotranspiration against flux towers (§5).

##### Snow, Erosion and Landscapes

- **Degree-day factors vary in space and season** and absorb processes (radiation, wind redistribution) that they do not represent (§8). Glacier projections still partition much of their uncertainty to the glacier models themselves.
- **RUSLE outside its domain.** RUSLE is applied globally far beyond the plots of the United States from which it was derived, and its predictions disagree with measured sediment yields by large factors (§9).
- **Stream power's exponents are not universal.** The m/n ratio and n are debated, and erosion thresholds and stochastic discharge change the steady state (§10).

##### Wetlands and Lakes

- **The methane gap.** Bottom-up estimates exceed top-down ones by about 100 Tg CH₄ yr⁻¹ (669 against 575 in the 2025 budget), mostly from inland waters and wetlands counted twice or extrapolated from few sites (§11).
- **Lakes.** Regime shifts in lakes are well established in theory and in a few whole-lake experiments (Carpenter, Scheffer). Predicting a particular lake's threshold from data remains unreliable. Lake models are many, calibrated site by site, and rarely compared in ensembles, though ISIMIP's lake sector has begun (§12).

##### The Ocean

- **Marine biogeochemical models disagree** in the sign of projected change in low-latitude productivity (−25% to +40%), driven by differences in nutrient limitation and grazing (§13).
- **Carbonate chemistry is sound** to within its constants' uncertainty (§14). The surface ocean's coverage is uneven in space and season, and machine-learned interpolations disagree in the Southern Ocean.

##### Coasts and Cities

- **Blue carbon** stocks and burial rates are uncertain by factors of two to ten. Their permanence under sea-level rise depends on sediment supply, which is falling (§15).
- **Urban hydrology and biogeochemistry are data-poor.** There are few urban gauges and flux towers, and impervious connectivity is rarely mapped. Lawns, pets and wastewater dominate nutrient budgets, yet household behaviour is unmodelled. SWMM and its kin are calibrated per catchment and rarely validated out of sample (§16).

##### Across the Part

- **Benchmarks are uneven.** Hydrology has KGE, CAMELS and large-sample studies. Land surface has PLUMBER and ILAMB, and the carbonate system has Orr et al. Soil carbon, lakes, methane and urban drainage lack agreed benchmarks of comparable reach.
- **Coupling is mostly one-way.** Catchment models do not feed land-surface models. Groundwater rarely feeds back to the atmosphere, and lakes are absent from most climate models. Urban drainage is separate from rivers downstream. The interfaces above are therefore more often drawn than implemented.


## Part 6. Empirical Dynamics from Records: Reconstruction and the Coupling of Substructures

*Remark.* Every bibliographic record cited below was checked in this session (2026-12-04) unless it is marked otherwise. Works with a DOI were matched through the Crossref REST API (title, authors, year, venue, volume, pages) and, where a DOI was in doubt, resolved at doi.org. Works without a DOI were checked on the publisher's own page (JMLR, PMLR, NeurIPS proceedings) or on arXiv. Abstracts were read through Europe PMC, Crossref and Semantic Scholar where these hold them, and full texts through Europe PMC where the article is open. Software licences were read from the licence files in each project's repository. The markers attest the bibliographic record, not the claim:

- **[V]** verified this session against a primary record;
- **[S]** confirmed only from a secondary source;
- **[M]** from memory and unverified (no DOI is given for these).

After each claim a content code says how the claim itself was obtained: **{txt}** read in the full text this session, **{abs}** read in the abstract this session, **{mem}** from memory. A formula written from memory is flagged "(eq. M)". A statement derived in this Part is marked "derived here". This Part is the empirical counterpart of Parts 1–5: it asks what a record of a natural system identifies of its dynamics and of the coupling between its subsystems, and what the infrastructure would need in order to answer that honestly. It serves the idea record `development/ideas/2026-12-04-nature-from-reconstructed-trajectories.md` (called "the idea record" below) and the framework of substructures being built in kinesis.

#### 1. Delay Embedding Gives a Chart up to Diffeomorphism, Under Hypotheses That Natural Records Violate

##### Takeaway

The embedding theorems say that, for generic systems and observation functions, delay coordinates of a scalar or multivariate record give a one-to-one image of a compact invariant set, so that a reconstruction is a chart of the attractor defined up to a diffeomorphism. They require determinism (or, in Stark's extensions, a forcing whose sequence is either itself deterministic or fixed in a realisation), compactness, no noise, and an infinite record. None of these holds for a 30-point annual series of a fish stock or a forest plot. The theorems therefore license the *form* of the reconstruction and the class of claims that may be made about it (invariants of the diffeomorphism class), while the choice of embedding and every statement about a particular record must be judged empirically, by out-of-sample skill and by explicit nulls. The practical literature has moved from uniform embeddings chosen by heuristics (false nearest neighbours, Cao's statistics, the first minimum of mutual information) to non-uniform and multivariate embeddings chosen by a declared objective.

##### Cited Findings

- Delay coordinates were proposed as a means to recover the geometry of an attractor from a single observed series {mem}. [Packard et al. 1980, Phys. Rev. Lett. 45:712–716 [V]](https://doi.org/10.1103/physrevlett.45.712)
- Takens's theorem: for a compact manifold $M$ of dimension $d$, for a generic pair of a $C^2$ diffeomorphism $\varphi$ and a $C^2$ observation $y$, the map $x \mapsto (y(x), y(\varphi(x)), \dots, y(\varphi^{2d}(x)))$ is an embedding (eq. M) {mem}. [Takens 1981, Lect. Notes Math. 898:366–381 [V]](https://doi.org/10.1007/bfb0091924)
- Sauer, Yorke and Casdagli replaced genericity (residual sets) by prevalence and manifolds by compact sets of upper box-counting dimension $d_B$: almost every smooth map into $\mathbb{R}^m$ with $m > 2 d_B$ is one-to-one on the set, and the delay-coordinate map is one-to-one for almost every observation provided the periodic orbits of low period are few and have distinct eigenvalues (eq. M) {mem}. [Sauer, Yorke and Casdagli 1991, J. Stat. Phys. 65:579–616 [V]](https://doi.org/10.1007/bf01053745)
- For systems forced by another deterministic system, generic delay maps embed the skew product of the forced and the forcing state, so that the forcing's state is part of what is reconstructed {mem}. [Stark 1999, J. Nonlinear Sci. 9:255–332 [V]](https://doi.org/10.1007/s003329900072)
- For stochastically forced systems, the delay map is an embedding for generic dynamics and observation and for almost every forcing realisation; the embedding depends on the realisation of the noise {mem}. [Stark et al. 2003, J. Nonlinear Sci. 13:519–577 [V]](https://doi.org/10.1007/s00332-003-0534-4)
- Three proofs extend Takens's theorem to reconstructions built from several observed variables and their lags (Takens's theorem being the special case of one variable), and argue that multivariate embeddings give "information leverage" for short, parallel natural records {abs}. [Deyle and Sugihara 2011, PLoS ONE 6:e18295 [V]](https://doi.org/10.1371/journal.pone.0018295)
- Embedding results extend to infinite-dimensional systems with finite-dimensional attractors, with conditions on the box-counting dimension and the thickness exponent, and a Hölder-continuous inverse {mem}. [Hunt and Kaloshin 1999, Nonlinearity 12:1263–1275 [V]](https://doi.org/10.1088/0951-7715/12/5/303); [Robinson 2005, Nonlinearity 18:2135–2143 [V]](https://doi.org/10.1088/0951-7715/18/5/013)
- With observational noise the reconstruction amplifies noise in directions depending on the delay and dimension; there is no noise-free optimal embedding, only trade-offs between distortion and estimation error {mem}. [Casdagli et al. 1991, Physica D 51:52–98 [V]](https://doi.org/10.1016/0167-2789(91)90222-u)
- The delay is commonly chosen at the first minimum of the average mutual information between $x_t$ and $x_{t+\tau}$ {mem}. [Fraser and Swinney 1986, Phys. Rev. A 33:1134–1140 [V]](https://doi.org/10.1103/physreva.33.1134)
- The dimension is commonly chosen as the smallest $m$ at which the fraction of false nearest neighbours vanishes, or at which Cao's statistic $E_1(m)$ saturates; both are heuristics that test the unfolding of neighbourhoods, not injectivity, and both assume a long, low-noise record {mem}. [Kennel, Brown and Abarbanel 1992, Phys. Rev. A 45:3403–3411 [V]](https://doi.org/10.1103/physreva.45.3403); [Cao 1997, Physica D 110:43–50 [V]](https://doi.org/10.1016/s0167-2789(97)00118-8)
- Temporally close points are spurious neighbours; a window of excluded neighbours (the "Theiler window") is needed in any nearest-neighbour estimate on a reconstruction {mem}. [Theiler 1986, Phys. Rev. A 34:2427–2432 [V]](https://doi.org/10.1103/physreva.34.2427)
- A unified approach chooses delays and variables one at a time by a statistic of continuity and of undersampling, giving non-uniform embeddings {mem}; PECUZAL automates the choice for univariate and multivariate records by a continuity statistic and an L-statistic of the reconstruction's quality {mem}. [Pecora et al. 2007, Chaos 17:013110 [V]](https://doi.org/10.1063/1.2430294); [Kraemer et al. 2021, New J. Phys. 23:033017 [V]](https://doi.org/10.1088/1367-2630/abe336)
- Embedding chosen as a modelling problem: the delays that minimise the description length of a predictive model, which need not be uniform {mem}. [Judd and Mees 1998, Physica D 120:273–286 [V]](https://doi.org/10.1016/s0167-2789(98)00089-x); [Small and Tse 2004, Physica D 194:283–296 [V]](https://doi.org/10.1016/j.physd.2004.03.006)
- Embeddings of too low a dimension, which fail the theorems, can still forecast as well as or better than "correct" ones on short noisy records, and their topology can be explored with persistent homology {mem}. [Garland, Bradley and Meiss 2016, Physica D 334:49–59 [V]](https://doi.org/10.1016/j.physd.2016.03.006)

##### Inferences

- A reconstruction is a chart with provenance. Its definition (variables, lags, uniform or not, dimension, Theiler window, the segments it was built from) is part of the object, and every statistic computed on it must say whether it is an invariant of the diffeomorphism class (dimension, Lyapunov exponents, the conjugacy class of a symbolic dynamics, recurrence quantities computed with a fixed fraction of neighbours rather than a fixed radius) or a chart-relative quantity (distances, Jacobian entries, a recurrence threshold in absolute units). This is the same discipline as kinesis's `transitions`, which already declares a chart for each state space.
- Under stochastic forcing the embedding depends on the noise realisation (Stark et al. 2003), so two sites' reconstructions are not charts of one object unless their forcing is the same; pooling sites (dewdrop regression, §3) is a declared hypothesis of exchangeable dynamics, to be tested, not a free gain in sample size (derived here).
- The choice of embedding is part of the structure search. The kinesis framework's family "regions of a delay embedding" should include non-uniform lags and multivariate coordinates, chosen on discovery data by held-out skill, with the embedding itself counted among the degrees of freedom when significance is assessed at confirmation (derived here).
- False nearest neighbours and Cao's statistics belong in the toolbox as diagnostics, reported with the record length and noise level at which they were validated, not as tests.

##### Gaps

- No embedding theorem covers short, noisy, seasonal, non-stationary records; the finite-sample theory of reconstruction (how many points, for what noise, for which statistic) is fragmentary.
- Irregular sampling breaks the delay vector itself; methods that reconstruct from irregular samples exist in ecology (Johnson and Munch's framework for missing or irregular samples, [Johnson and Munch 2022, Ecol. Model. 468:109948 [V]](https://doi.org/10.1016/j.ecolmodel.2022.109948) {mem}) but have no theorem behind them.
- In the infrastructure, delay embedding is written twice (`klimax::psr::takens_embed` and `multivariate_takens_embed`; `ploke::topalg::takens_embed`, used by `ploke::topologize`), neither selects non-uniform lags, and neither carries the chart's provenance into its results.

#### 2. Event Series Can Be Reconstructed Through Intervals and Metrics, but the Theorems Cover Only Mechanisms That Integrate to a Threshold

##### Takeaway

The route from discrete events to $\mathbb{R}^m$ has three branches. (i) Vectors of successive inter-event intervals embed the generating system when events arise by integrating a function of the state to a threshold (integrate-and-fire); for events triggered by a threshold crossing of the state itself the guarantee is weaker and fails for some systems. (ii) Distances between windows of events (Victor–Purpura, van Rossum, and for marked events Suzuki, Hirata and Aihara) give a metric space whose recurrence structure can be read without coordinates, or embedded by multidimensional scaling. (iii) A point-process model (a conditional intensity, a Hawkes process) gives a likelihood, a Granger-type notion of coupling and a held-out score, at the price of a parametric form. For natural systems the integrate-and-fire branch is more relevant than it first appears: thermal time accumulating to a threshold drives phenology, and fuel accumulating to a threshold conditions fire, so dates of budburst or of fires are interval records of an integrated state (derived here, as a hypothesis to test, not a theorem).

##### Cited Findings

- For an integrate-and-fire mechanism driven by an observation of a deterministic system, vectors of successive interspike intervals embed the attractor for generic systems and observations, so that dynamics can be reconstructed from event times alone {mem}. [Sauer 1994, Phys. Rev. Lett. 72:3811–3814 [V]](https://doi.org/10.1103/physrevlett.72.3811)
- The correlation dimension of the attractor can be recovered from interspike intervals {mem}. [Castro and Sauer 1997, Phys. Rev. E 55:287–290 [V]](https://doi.org/10.1103/physreve.55.287)
- Interval attractors from chaotically driven neuron models reproduce the driving dynamics for integrate-and-fire encoders, while threshold-crossing encoders and noise can destroy the correspondence {mem}. [Racicot and Longtin 1997, Physica D 104:184–204 [V]](https://doi.org/10.1016/s0167-2789(97)00296-0)
- Threshold-crossing intervals reconstruct dynamical and geometrical properties of chaotic attractors under conditions, with possibilities and limitations studied for threshold-crossing encoders {mem}. [Janson et al. 1998, Phys. Rev. E 58:R4–R7 [V]](https://doi.org/10.1103/physreve.58.r4); [Pavlov et al. 2000, Phys. Rev. E 61:5033–5044 [V]](https://doi.org/10.1103/physreve.61.5033)
- Sequences of time intervals can be embedded like ordinary series, with the caveats that the interval sequence is not uniformly sampled in the system's time {mem}. [Hegger and Kantz 1997, Europhys. Lett. 38:267–272 [V]](https://doi.org/10.1209/epl/i1997-00236-0)
- The Victor–Purpura distance between spike trains is an edit distance: a unit cost to insert or delete a spike and a cost $q|\Delta t|$ to move one, so that $1/q$ sets the temporal resolution (eq. M) {mem}. [Victor and Purpura 1997, Network 8:127–164 [V]](https://doi.org/10.1088/0954-898x_8_2_003)
- The van Rossum distance convolves each train with a causal exponential kernel and takes the $L^2$ distance between the filtered functions (eq. M) {mem}. [van Rossum 2001, Neural Comput. 13:751–763 [V]](https://doi.org/10.1162/089976601300014321)
- A distance for marked point processes extends the edit-distance idea to events carrying marks, so that recurrence plots can be built from irregular marked records (exchange tick data in the original), with serial dependence tested against random-shuffle surrogates {abs}. [Suzuki, Hirata and Aihara 2010, Int. J. Bifurc. Chaos 20:3699–3708 [V]](https://doi.org/10.1142/s0218127410027970)
- Recurrence plots display the times at which a trajectory returns near a past state; their quantification (recurrence rate, determinism, laminarity) is reviewed with its dependence on the threshold {mem}. [Eckmann, Kamphorst and Ruelle 1987, Europhys. Lett. 4:973–977 [V]](https://doi.org/10.1209/0295-5075/4/9/004); [Marwan et al. 2007, Phys. Rep. 438:237–329 [V]](https://doi.org/10.1016/j.physrep.2006.11.001)
- Recurrence plots of two series can reveal a hidden common cause, since a common driver imposes shared recurrences {mem}. [Hirata and Aihara 2010, Phys. Rev. E 81:016203 [V]](https://doi.org/10.1103/physreve.81.016203)
- Mutually exciting point processes (Hawkes) give a parametric model of coupling between event streams, whose excitation kernels define a graph {mem}; graphical models for multivariate Hawkes processes with non-parametric link functions make the graph a Granger-type object {mem}; a Granger causality measure for point-process models of spiking ensembles uses likelihood ratios of conditional intensity models {mem}. [Hawkes 1971, Biometrika 58:83–90 [V]](https://doi.org/10.1093/biomet/58.1.83); [Eichler, Dahlhaus and Dueck 2017, J. Time Ser. Anal. 38:225–242 [V]](https://doi.org/10.1111/jtsa.12213); [Kim et al. 2011, PLoS Comput. Biol. 7:e1001110 [V]](https://doi.org/10.1371/journal.pcbi.1001110)

##### Inferences

- Three event routes should be kept apart in the infrastructure, each with its own claim: intervals (an embedding, valid under an integrate-to-threshold mechanism declared by the caller); event metrics (a metric space, with recurrence statistics as the only invariants claimed); point-process models (a likelihood, with coupling as a ratio of held-out likelihoods). syntaxis's foams, which read events as productions of a grammar priced prequentially (ADR 0168), are a fourth route: a stochastic grammar is a point-process model on a combinatorial state space, and its held-out code length is directly comparable to a Hawkes model's held-out log-likelihood on the same events (derived here).
- Phenology is the natural test case for the interval route: degree-day models are integrate-and-fire encoders of temperature, so Sauer's theorem applies to the encoder in its idealised form, and a record of budburst dates can be checked against the temperature record that drove it (derived here).
- Binning events into counts per window turns an event record into an ordinary series and loses timing; it should be offered, but with the bin width declared as part of the chart and its effect on detected coupling reported, since coarse temporal aggregation creates contemporaneous dependence (Runge et al. 2019, §7).

##### Gaps

- No theorem covers events triggered stochastically (a fire needs fuel and an ignition), events from several interacting sources, or marked events in general; the Suzuki–Hirata–Aihara distance is a construction, not an embedding theorem.
- The infrastructure has no event metrics (Victor–Purpura, van Rossum, the marked distance), no recurrence analysis on metric spaces (only `klimax::psr::compute_rqa`, on a delay embedding with Euclidean distances), and no Hawkes process.
- Comparing the event routes on one record (an embedding of intervals, a metric recurrence, a Hawkes model, a foam's grammar) has not been done in the literature found here.

#### 3. Empirical Dynamic Modelling Forecasts and Maps State-Dependent Interactions, and Its Jacobians Are Chart-Relative

##### Takeaway

Empirical dynamic modelling (EDM) is a family of nearest-neighbour and locally weighted regressions on reconstructions. Simplex projection forecasts from the $E+1$ nearest neighbours; the S-map fits a linear map with weights $\exp(-\theta d/\bar d)$, so that $\theta = 0$ is a global autoregression and a rise of skill with $\theta$ indicates state dependence. The coefficients of the S-map in coordinates that are observed variables estimate a local Jacobian, read as time-varying interaction strengths; Ushio et al. (2018) built a fluctuating interaction network of a fish community from them, and later work regularised the S-map and scaled it to hundreds of species. Multiview embedding averages forecasts over many embeddings; dewdrop regression and its successors pool short replicate series. EDM's strength is honest out-of-sample forecasting. Its weakness, for this infrastructure's purposes, is that the Jacobians and the "local stability" read from their eigenvalues are chart-relative quantities whose invariance has not been stated: off-diagonal sign patterns survive coordinate-wise monotone rescaling of the observed variables, while the eigenvalues of a one-step Jacobian at a point that is not fixed do not (derived here, §17).

##### Cited Findings

- Simplex projection: forecasts from the nearest neighbours of an $E$-dimensional delay vector; skill that falls with the forecast horizon indicates chaos, skill that does not indicates noise or a linear stochastic process (measurement error and chaos were told apart in this way on measles and plankton series) {mem}. [Sugihara and May 1990, Nature 344:734–741 [V]](https://doi.org/10.1038/344734a0)
- Local linear prediction on reconstructions, the forerunner of the S-map {mem}. [Casdagli 1989, Physica D 35:335–356 [V]](https://doi.org/10.1016/0167-2789(89)90074-2)
- The S-map: a locally weighted linear map whose weights decay with distance at a rate $\theta$; improvement of skill as $\theta$ rises from 0 is evidence of nonlinearity (state dependence) {mem}. [Sugihara 1994, Phil. Trans. R. Soc. A 348:477–495 [V]](https://doi.org/10.1098/rsta.1994.0106)
- Biological series of the North Pacific were found nonlinear by S-map analysis while physical series were linear stochastic, distinguishing amplification by ecological dynamics from environmental fluctuation {mem}. [Hsieh et al. 2005, Nature 435:336–340 [V]](https://doi.org/10.1038/nature03553)
- Short replicate series can be combined into one library for nonlinear analysis, the basis of "dewdrop regression" {mem}. [Hsieh, Anderson and Sugihara 2008, Am. Nat. 171:71–80 [V]](https://doi.org/10.1086/524202)
- S-map coefficients in multivariate embeddings track and forecast changing interactions in a marine mesocosm and in limnological field data from Sparkling Lake {abs}. [Deyle et al. 2016, Proc. R. Soc. B 283:20152258 [V]](https://doi.org/10.1098/rspb.2015.2258)
- A 12-year fortnightly record of a fish community in Maizuru Bay: among 15 dominant species, 14 interspecific interactions identified; interaction strengths and even types change with time; a time-varying stability measure from local Lyapunov stability of the S-map Jacobian shows seasonal patterns, with weak interactions and higher diversity in summer associated with higher stability {abs}. An author correction was published in 2022 [V], whose content was not read here. [Ushio et al. 2018, Nature 554:360–363 [V]](https://doi.org/10.1038/nature25504); [Ushio et al. 2022, Nature 605:E9 [V]](https://doi.org/10.1038/s41586-022-04810-1)
- The S-map is sensitive to process noise; regularised S-maps (ridge, lasso, elastic net) improve inference of Jacobian coefficients and forecasts across noise levels in three population models {abs}. [Cenci, Sugihara and Saavedra 2019, Methods Ecol. Evol. 10:650–660 [V]](https://doi.org/10.1111/2041-210x.13150)
- S-map Jacobians give a non-parametric estimate of the structural stability of non-equilibrium community dynamics {mem}. [Cenci and Saavedra 2019, Nat. Ecol. Evol. 3:912–918 [V]](https://doi.org/10.1038/s41559-019-0879-1)
- "Multiview distance regularised S-map" reconstructs interaction Jacobian networks of hundreds of species from limited data; estimates agreed with theoretical expectations in simulated communities and identified important species in a natural bacterial community {abs}. [Chang et al. 2021, Ecol. Lett. 24:2763–2774 [V]](https://doi.org/10.1111/ele.13897)
- Multiview embedding reconstructs dynamics from many combinations of variables and lags and combines the viewpoints into one forecast; it improved forecasts for simulated ecosystems and a mesocosm, especially for short noisy series {abs}. The ranking of views by in-sample skill and the averaging of the best $\sqrt{m}$ of $m$ views are as recalled from the paper's methods {mem}. [Ye and Sugihara 2016, Science 353:922–925 [V]](https://doi.org/10.1126/science.aag0863)
- EDM forecasts of recruitment for nine Fraser River sockeye salmon stocks were more accurate than contemporary parametric (Ricker-type) models, and improved when environmental variables were added, unlike the parametric models; the paper warns of "mirage correlations" in nonlinear systems {abs}. [Ye et al. 2015, Proc. Natl Acad. Sci. 112:E1569–E1576 [V]](https://doi.org/10.1073/pnas.1417063112)
- "Scenario exploration": perturbing an environmental coordinate of a multivariate embedding and reading the change in the forecast gave the effect of temperature on Pacific sardine recruitment {mem}. [Deyle et al. 2013, Proc. Natl Acad. Sci. 110:6430–6435 [V]](https://doi.org/10.1073/pnas.1215506110)
- Reviews of EDM: algorithms now allow missing data, unequal sampling and combining short series; multivariate extensions widen mechanistic questions; classical univariate approaches can need long series and limit generalisation to non-analogue futures {abs}. [Munch, Rogers and Sugihara 2023, Methods Ecol. Evol. 14:732–745 [V]](https://doi.org/10.1111/2041-210x.13983); [Munch et al. 2020, ICES J. Mar. Sci. 77:1463–1479 [V]](https://doi.org/10.1093/icesjms/fsz209); [Chang, Ushio and Hsieh 2017, Ecol. Res. 32:785–796 [V]](https://doi.org/10.1007/s11284-017-1469-9)
- Hierarchical delay embedding over 17 blue crab populations gives a "dynamic correlation" measuring similarity of intrinsic dynamics independently of correlated abundance: dynamics were broadly similar though abundances fluctuated largely independently {abs}. [Rogers and Munch 2020, Proc. Natl Acad. Sci. 117:479–485 [V]](https://doi.org/10.1073/pnas.1910964117)
- Applying several chaos-detection methods (after simulation testing) to 172 population series found evidence of chaos in more than 30%, against fewer than 10% by one-dimensional parametric models; Lyapunov exponents scaled as the −1/6 power of body mass among chaotic populations {abs}. [Rogers, Johnson and Munch 2022, Nat. Ecol. Evol. 6:1105–1111 [V]](https://doi.org/10.1038/s41559-022-01787-y)
- Complex dynamics may limit prediction in marine fisheries {mem}. [Glaser et al. 2014, Fish Fish. 15:616–633 [V]](https://doi.org/10.1111/faf.12037)
- EDM has been applied to forecasting coastal algal blooms and recruitment of menhaden {mem}. [McGowan et al. 2017, Ecology 98:1419–1433 [V]](https://doi.org/10.1002/ecy.1804); [Deyle et al. 2018, Fish Fish. 19:769–781 [V]](https://doi.org/10.1111/faf.12287)

##### Inferences

- Simplex projection, the S-map with its $\theta$ curve, the regularised S-map and multiview embedding are the minimal EDM kernel the infrastructure lacks. They are generic methods on records and belong in a foundation (kinesis's `induction` is the natural home, beside the next-generation reservoir forecaster it already holds), not in a domain.
- The S-map's Jacobian should be returned with its chart and with the class of transformations under which each of its read-outs is invariant: off-diagonal signs and supports under coordinate-wise strictly increasing transformations of the observed variables (§17), Lyapunov exponents from products along the orbit under any diffeomorphism with bounded derivatives, entries under nothing beyond diagonal rescaling with a common factor (derived here).
- "Local stability" from the dominant eigenvalue of a one-step S-map Jacobian is not invariant even under a logarithmic transformation of one variable, since $J' = D_h(F(x))\,J\,D_h(x)^{-1}$ with the two diagonal factors evaluated at different points (derived here, §17). A product of Jacobians over a window, normalised by the window's length, approaches a local Lyapunov exponent whose chart dependence decays like $1/\text{window}$; that is the defensible read-out (derived here).
- Dewdrop pooling, multispatial CCM and hierarchical delay embedding are the answer to "many places, few years", which is the shape of urban and ecological records. The infrastructure's `kinesis::scales` already holds hierarchies of units; the pooled embedding is the natural reconstruction on a hierarchy, with exchangeability declared and tested by the dynamic correlation of Rogers and Munch (derived here).

##### Gaps

- The choice of $E$ and $\theta$ by leave-one-out in-sample skill leaks information when neighbours in time are correlated; blocked held-out choice with a gap (§9) is not standard in EDM software.
- Uncertainty of S-map Jacobians is rarely reported; collinearity of embedding coordinates makes their entries poorly identified even when forecasts are good.
- Multiview embedding's ranking by in-sample skill over $\binom{nL}{E}$ views is a selection with no correction; its overfitting has not been quantified against a held-out benchmark.
- No EDM method states the transformation class under which its outputs are invariant.

#### 4. Convergent Cross Mapping Detects Coupling Only When Its Failure Modes Are Excluded by Explicit Nulls

##### Takeaway

Convergent cross mapping (CCM) rests on a sound idea: if $X$ drives $Y$, then $Y$'s reconstruction contains the information of $X$'s state, so that $X$ can be estimated from neighbours on $M_Y$, and the estimate improves as the library densifies. Its failure modes are now well documented. Strong unidirectional forcing produces generalised synchrony, in which the response is a function of the driver and cross mapping succeeds in both directions. Shared periodic forcing (seasonality) makes independent oscillators cross-map each other. Process noise, short records and a fixed embedding degrade it. The direction it reports can depend on parameters in ways that contradict intuition. And it is pairwise, so common drivers and indirect paths appear as edges. The remedies are: the cross-map lag (true causation peaks at a negative lag); nulls that preserve the confounder (seasonal surrogates, twin surrogates); conditioning (partial cross mapping); spatial replication for short series (multispatial CCM). The theory has a clear ceiling: in a purely deterministic system state-space reconstruction recovers at best the transitive closure of the interaction graph. A recent comparison found linear Granger causality and CCM performing similarly on ecological test systems.

##### Cited Findings

- CCM: a method based on nonlinear state space reconstruction that distinguishes causality from correlation in nonseparable, weakly connected systems, illustrated on models and on the sardine–anchovy–temperature problem {abs}. [Sugihara et al. 2012, Science 338:496–500 [V]](https://doi.org/10.1126/science.1227079)
- With explicit time lags, CCM distinguishes synchrony induced by strong unidirectional forcing from bidirectional causality: "this approach should detect a negative lag for cross mapping in the true causal direction (the response variable is better at predicting the past values of the driving variable rather than future values) and a positive lag in the other direction"; indirect links in a chain peak at larger negative lags and lower skill; tested on models, a predator–prey experiment, the Vostok ice core and Southern California Bight series {txt}. [Ye et al. 2015, Sci. Rep. 5:14750 [V]](https://doi.org/10.1038/srep14750)
- Generalised synchronisation: in directionally coupled chaotic systems the response becomes a function of the driver, which is the mechanism behind bidirectional cross-map skill under strong forcing {mem}. [Rulkov et al. 1995, Phys. Rev. E 51:980–994 [V]](https://doi.org/10.1103/physreve.51.980); [Pecora and Carroll 1990, Phys. Rev. Lett. 64:821–824 [V]](https://doi.org/10.1103/physrevlett.64.821)
- The CCM direction does not in general agree with intuitive driving and depends on system parameters (in a resistor–inductor circuit either voltage or current is "the driver" depending on the source's frequency); a modification, pairwise asymmetric inference, is proposed {abs}. [McCracken and Weigel 2014, Phys. Rev. E 90:062903 [V]](https://doi.org/10.1103/physreve.90.062903)
- "The original method of CCM is extremely sensitive to periodic fluctuations, inferring interactions between independent strains that oscillate with similar frequencies"; the sensitivity vanishes with alternative criteria, but CCM remains sensitive to high process noise and changes to the attractor {abs}. [Cobey and Baskerville 2016, PLoS ONE 11:e0169050 [V]](https://doi.org/10.1371/journal.pone.0169050)
- Applied as published, CCM finds that influenza "drives" absolute humidity, an implausible direction attributed to shared seasonality; the reply argues for seasonal surrogates as the appropriate null {mem}. [Baskerville and Cobey 2017, Proc. Natl Acad. Sci. 114:E2270–E2271 [V]](https://doi.org/10.1073/pnas.1700369114); [Sugihara, Deyle and Ye 2017, Proc. Natl Acad. Sci. 114:E2272–E2274 [V]](https://doi.org/10.1073/pnas.1700998114)
- Global environmental drivers of influenza were tested by CCM against surrogates that preserve the seasonal cycle {mem}. [Deyle et al. 2016, Proc. Natl Acad. Sci. 113:13081–13086 [V]](https://doi.org/10.1073/pnas.1607747113)
- Noise and external influence degrade CCM's performance in simulation {mem}. [Mønster et al. 2017, Future Gener. Comput. Syst. 73:52–62 [V]](https://doi.org/10.1016/j.future.2016.12.009)
- Multispatial CCM combines CCM with dewdrop regression and detects causal relationships "with as few as five sequential observations" when series are replicated in space {abs}. [Clark et al. 2015, Ecology 96:1174–1181 [V]](https://doi.org/10.1890/14-1479.1)
- Cross-map smoothness detects causality from very short series by measuring the smoothness of the cross map {abs}. [Ma, Aihara and Chen 2014, Sci. Rep. 4:7464 [V]](https://doi.org/10.1038/srep07464)
- Partial cross mapping combines reconstruction, mutual cross mapping and partial correlation to remove indirect causal influences {abs}. [Leng et al. 2020, Nat. Commun. 11:2632 [V]](https://doi.org/10.1038/s41467-020-16238-0)
- Topological causality: the expansions of mappings between delay reconstructions reflect directed coupling strengths and their dependence on the state, giving time-resolved causality indices {abs}. [Harnack et al. 2017, Phys. Rev. Lett. 119:098301 [V]](https://doi.org/10.1103/physrevlett.119.098301)
- "The transitive closure of the interaction graph is the best outcome that can be obtained from state space reconstructions in a purely deterministic system"; continuity detection is discussed alongside CCM {abs}. [Cummins, Gedeon and Spendlove 2015, SIAM J. Appl. Dyn. Syst. 14:335–381 [V]](https://doi.org/10.1137/130946344)
- Linear Granger causality and CCM uncovered interactions with "surprisingly similar performance" for predator–prey cycles, two-species chaotic or stochastic competition, and 10- and 20-species networks; no correspondence was found between the degree of nonlinearity and which method performed best {abs}. [Barraquand et al. 2021, Theor. Ecol. 14:87–105 [V]](https://doi.org/10.1007/s12080-020-00482-7)
- Disputed applications illustrate the stakes: CCM evidence that galactic cosmic rays drive interannual temperature variation was questioned in a reply in the same journal {mem}; CCM on the Vostok record was read as evidence of feedback between temperature and greenhouse gases {mem}. [Tsonis et al. 2015, Proc. Natl Acad. Sci. 112:3253–3256 [V]](https://doi.org/10.1073/pnas.1420291112); [Luo et al. 2015, Proc. Natl Acad. Sci. 112:E4638–E4639 [V]](https://doi.org/10.1073/pnas.1510571112); [van Nes et al. 2015, Nat. Clim. Change 5:445–448 [V]](https://doi.org/10.1038/nclimate2568)

##### Inferences

- The idea record's list of deficiencies in `klimax::psr::compute_ccm_pair` is confirmed by reading the header: convergence is declared by fixed thresholds (`rho_max_lib > 0.25`, a rise above 0.05, and `rho_max_lib >= rho_mid - 0.05`), the default embedding is $E = 3$, $\tau = 1$ for every pair, and there is no lag scan and no surrogate null. Each of these is a documented failure mode above.
- A defensible CCM in the infrastructure needs, at minimum: an embedding chosen per target by held-out simplex skill; the cross-map skill as a function of lag $\ell \in [-L, L]$ with the optimum's sign reported; a null distribution of the convergence statistic $\rho(L_{\max}) - \rho(L_{\min})$ and of $\rho(L_{\max})$ under surrogates that preserve each series' autocorrelation and the shared seasonal cycle (seasonal shifts, twin surrogates, §12); and a verdict of coupled, not coupled or undecidable in the style of kinesis's `transitions` (derived here).
- Since CCM recovers at best the transitive closure (Cummins et al. 2015), a CCM graph should be reported as an ancestral relation, not as direct edges, unless a conditioning step (partial cross mapping, or a conditional-independence test in the style of PCMCI) has been applied (derived here).
- Barraquand et al. (2021) make linear Granger causality the baseline every nonlinear method must beat on the same record; the infrastructure's `tyche::time_series::var` can provide it once a Granger test on the fitted VAR is written (derived here).

##### Gaps

- No finite-sample theory of the convergence statistic exists; "convergence" is judged visually or by ad hoc thresholds in most applications.
- The interaction between generalised synchrony, seasonality and the lag test is not settled when forcing and seasonality coexist.
- CCM for more than two variables (conditional cross mapping) has several proposals and no agreed form.

#### 5. Transfer Entropy Is a Conditional Mutual Information Whose Estimation, Not Its Definition, Is the Hard Part

##### Takeaway

Transfer entropy $T_{X \to Y} = I(Y_{t+1}; X_t^{(l)} \mid Y_t^{(k)})$ measures how much the source's past reduces uncertainty about the target's next value beyond the target's own past. For Gaussian processes it equals half the log-ratio of the residual variances of the restricted and full autoregressions, so it is linear Granger causality; more generally it is the expected log-likelihood ratio of two predictive models, and $2N\hat T$ is asymptotically $\chi^2$ for finite-state Markov chains. Its estimation from continuous records is the hard part: plug-in histograms are biased upward by roughly the number of cells over the sample size; the Kraskov–Stögbauer–Grassberger (KSG) nearest-neighbour estimator and its conditional form (Frenzel–Pompe) are the standard for continuous data, with bias that depends on dimension and dependence strength; ordinal (symbolic) estimators trade amplitude information for invariance and robustness. Significance must come from surrogates or local permutations, because the null distribution of any estimator depends on the autocorrelation of the series. Two critiques bound its interpretation: TE can be nonzero without information flow and zero with influence, because it conflates unique and synergistic contributions; and under coarse sampling or unobserved variables it can be spurious.

##### Cited Findings

- Transfer entropy defined as the deviation from the generalised Markov property $p(y_{t+1}\mid y_t^{(k)}, x_t^{(l)}) = p(y_{t+1}\mid y_t^{(k)})$, measured by a Kullback–Leibler divergence (eq. M) {mem}. [Schreiber 2000, Phys. Rev. Lett. 85:461–464 [V]](https://doi.org/10.1103/physrevlett.85.461)
- For Gaussian variables Granger causality and transfer entropy are entirely equivalent (TE is half the Granger log-ratio of residual variances in nats, eq. M) {abs}. [Barnett, Barrett and Seth 2009, Phys. Rev. Lett. 103:238701 [V]](https://doi.org/10.1103/physrevlett.103.238701)
- For a broad class of predictive models the log-likelihood ratio statistic for zero transfer entropy is a consistent estimator of the transfer entropy itself; for finite Markov chains no explicit model is needed; an asymptotic $\chi^2$ distribution holds in general {abs}. [Barnett and Bossomaier 2012, Phys. Rev. Lett. 109:138105 [V]](https://doi.org/10.1103/physrevlett.109.138105)
- The KSG estimator of mutual information uses distances to the $k$-th neighbour in the joint space and neighbour counts in the marginal spaces, with digamma corrections; an erratum followed {mem}. [Kraskov, Stögbauer and Grassberger 2004, Phys. Rev. E 69:066138 [V]](https://doi.org/10.1103/physreve.69.066138); [erratum 2011, Phys. Rev. E 83:019903 [V]](https://doi.org/10.1103/physreve.83.019903)
- The conditional (partial) mutual information has a KSG-type estimator, which estimates transfer entropy directly {mem}; conditional mutual information infers the direction of coupling {mem}. [Frenzel and Pompe 2007, Phys. Rev. Lett. 99:204101 [V]](https://doi.org/10.1103/physrevlett.99.204101); [Vejmelka and Paluš 2008, Phys. Rev. E 77:026214 [V]](https://doi.org/10.1103/physreve.77.026214)
- Fixed-$k$ nearest-neighbour estimators (Kozachenko–Leonenko, KSG) are consistent, with their bias analysed {mem}. [Gao, Oh and Viswanath 2018, IEEE Trans. Inf. Theory 64:5629–5661 [V]](https://doi.org/10.1109/tit.2018.2807481)
- No unbiased estimator of entropy exists for discrete distributions; the plug-in estimator is biased downward for entropy and upward for mutual information, by roughly the number of cells over twice the sample size (eq. M) {mem}. [Paninski 2003, Neural Comput. 15:1191–1253 [V]](https://doi.org/10.1162/089976603321780272)
- KSG estimates can be given error bars and bias control by subsampling {mem}. [Holmes and Nemenman 2019, Phys. Rev. E 100:022404 [V]](https://doi.org/10.1103/physreve.100.022404)
- Symbolic transfer entropy replaces values by ordinal patterns (the rank order of $m$ successive values) and is robust to noise and monotone distortions {mem}; ordinal patterns originate in permutation entropy {mem}. [Staniek and Lehnertz 2008, Phys. Rev. Lett. 100:158101 [V]](https://doi.org/10.1103/physrevlett.100.158101); [Bandt and Pompe 2002, Phys. Rev. Lett. 88:174102 [V]](https://doi.org/10.1103/physrevlett.88.174102)
- Local (pointwise) transfer entropy, $\log p(y_{t+1}\mid y_t^{(k)}, x_t^{(l)}) / p(y_{t+1}\mid y_t^{(k)})$ at each time and place, produces spatiotemporal profiles of information transfer and identifies gliders and domain walls in cellular automata as the dominant transfer agents {abs}. [Lizier, Prokopenko and Zomaya 2008, Phys. Rev. E 77:026110 [V]](https://doi.org/10.1103/physreve.77.026110)
- Multivariate TE decomposes in a graphical model into finite-dimensional contributions conditioned on parents, estimated by a modified PC algorithm "with a very low estimation dimension" {abs}. [Runge et al. 2012, Phys. Rev. Lett. 108:258701 [V]](https://doi.org/10.1103/physrevlett.108.258701)
- A conditional-independence test from the nearest-neighbour CMI estimator with a local permutation scheme (shuffling the source among neighbours in the conditioning space) {mem}. [Runge 2018, PMLR 84:938–947 [V]](https://proceedings.mlr.press/v84/runge18a.html)
- Transfer entropy and causation entropy "do not, in fact, quantify the flow of information. At one and the same time they can overestimate flow or underestimate influence"; dyadic measures miss polyadic dependencies {abs}. [James, Barnett and Crutchfield 2016, Phys. Rev. Lett. 116:238701 [V]](https://doi.org/10.1103/physrevlett.116.238701)
- Spurious causalities with transfer entropy arise from unobserved variables and coarse sampling {mem}. [Smirnov 2013, Phys. Rev. E 87:042917 [V]](https://doi.org/10.1103/physreve.87.042917)

##### Inferences

- Barnett and Bossomaier's result is what makes the kinesis framework's held-out objective coherent: the held-out difference in log-loss between a predictor of $B$'s structure from its own past and one that adds $A$'s structure is an out-of-sample estimate of a transfer entropy between symbolisations, and on finite alphabets it needs no model beyond smoothed counts (derived here).
- The framework will estimate information on small alphabets from short records, where plug-in bias is of the order of $(|A|-1)(|B|-1)\cdot|\text{past}|/(2T\ln 2)$ bits for independent symbols (eq. M, after Paninski 2003); the held-out estimate is the remedy, since its expectation under independence is non-positive rather than positive, provided probabilities are smoothed (Krichevsky–Trofimov or the hierarchical Dirichlet backoff syntaxis already holds) so that no held-out symbol has zero probability (derived here).
- The infrastructure holds no estimator of mutual information for continuous data at all: tyche's `probability/information.hpp` computes entropy and relative entropy of given laws and kernels, and nothing in the foundations implements KSG, Frenzel–Pompe, ordinal patterns or a local permutation test (searched this session). These are general methods and belong in tyche.
- Local transfer entropy is the natural read-out for "when and where" coupling acts in a city or an ecosystem, and it is free once a held-out predictor exists: it is the pointwise log-ratio of the two predictors' probabilities (derived here).

##### Gaps

- KSG estimators have no finite-sample guarantees for dependent data; their null distributions under autocorrelation require surrogates whose validity is itself conditional.
- Choosing $k$ and $l$ (the histories) is a model-selection problem usually solved in-sample; non-uniform embedding (§9) is the principled answer but adds selection to be accounted for.
- Interpreting TE as flow is disputed (James et al. 2016); a decomposition that separates unique from synergistic transfer has no agreed estimator (§6).

#### 6. Multivariate Information Measures Separate Direct From Indirect and Unique From Synergistic Transfer Only Under Axioms That Are Not Agreed

##### Takeaway

Pairwise transfer entropy confounds direct, indirect and common-cause dependence. Three families of remedy exist. Causation entropy conditions the transfer from a set of sources on all other candidate sources, and optimal causation entropation (oCSE) selects the minimal set of parents of each target by a forward discovery stage and a backward removal stage, which is consistent under a Markov and faithfulness assumption. Partial information decomposition (PID) splits the information that several sources carry about a target into redundant, unique and synergistic parts; the lattice is agreed, the redundancy function is not, and the candidate measures give different answers on simple gates. Predictive information, the mutual information between a process's past and its future, measures how much structure a single process has, and its divergence with the length of the past classifies processes. For the kinesis framework, which looks for a structure of $A$ that informs a structure of $B$ beyond $B$'s past, these results say two things: conditioning on the other candidate drivers is necessary before an edge is read as direct, and a pair of structures that is informative only jointly (synergy) is invisible to any pairwise search.

##### Cited Findings

- Causation entropy, $C_{J \to I \mid K} = H(I_{t+1}\mid K_t) - H(I_{t+1}\mid K_t, J_t)$ (eq. M), generalises transfer entropy to condition on any set; for synchronisation in networks of coupled oscillators it identifies the network structure where pairwise TE does not {mem}. [Sun and Bollt 2014, Physica D 267:49–57 [V]](https://doi.org/10.1016/j.physd.2013.07.001)
- The direct parents of a node are the minimal set of nodes that maximises causation entropy; oCSE finds them by aggregative discovery and progressive removal, with a permutation test at each step, and is shown to be more accurate than conditioning on everything or on nothing for finite records {abs}. [Sun, Taylor and Bollt 2015, SIAM J. Appl. Dyn. Syst. 14:73–106 [V]](https://doi.org/10.1137/140956166)
- Causation entropy identifies indirect influences, dominance of neighbours and anticipatory coupling in examples {mem}. [Cafaro, Lord, Sun and Bollt 2015, Chaos 25:043106 [V]](https://doi.org/10.1063/1.4916902)
- Partial information decomposition: the information that sources carry about a target is decomposed on a lattice of redundancies; the original redundancy measure $I_{\min}$ is proposed {mem}. [Williams and Beer 2010, arXiv:1004.2515 [V]](https://arxiv.org/abs/1004.2515)
- A unique-information measure defined by optimising over distributions with the same source–target marginals (the "BROJA" measure) {mem}. [Bertschinger et al. 2014, Entropy 16:2161–2183 [V]](https://doi.org/10.3390/e16042161)
- Information-theoretic measures of influence based on causal interventions, distinct from observational TE {mem}; a postulate-based quantification of causal influence that TE fails in examples {mem}. [Ay and Polani 2008, Adv. Complex Syst. 11:17–41 [V]](https://doi.org/10.1142/s0219525908001465); [Janzing et al. 2013, Ann. Stat. 41:2324–2358 [V]](https://doi.org/10.1214/13-aos1145)
- Causal emergence: effective information can peak at a macroscopic description (a coarse-graining of states), so the scale at which a system is described affects measured causal structure {abs}. [Hoel, Albantakis and Tononi 2013, Proc. Natl Acad. Sci. 110:19790–19795 [V]](https://doi.org/10.1073/pnas.1314922110)
- A framework for causal emergence in multivariate data, built on integrated information decomposition and giving criteria computable from data {abs}. [Rosas et al. 2020, PLoS Comput. Biol. 16:e1008289 [V]](https://doi.org/10.1371/journal.pcbi.1008289)
- Predictive information $I_{\text{pred}}(T)$, the mutual information between a past of length $T$ and the entire future, is subextensive; its growth (finite, logarithmic, power-law) classifies the complexity of processes and is the unique measure of complexity satisfying stated conditions {mem}. [Bialek, Nemenman and Tishby 2001, Neural Comput. 13:2409–2463 [V]](https://doi.org/10.1162/089976601753195969)

##### Inferences

- The kinesis framework's objective, held-out $I(\sigma_A(\text{past}_A); \sigma_B(B_{t+\ell}) \mid \sigma_B(\text{past}_B))$, is a transfer entropy between symbolisations; to be read as a direct coupling it must also condition on the structures of other candidate drivers, as oCSE does. Without that, a common driver $C$ of $A$ and $B$ produces a positive objective for $A \to B$ whenever $A$ is a better proxy of $C$'s past than $B$'s own past is (derived here). `kinesis::substructure` admits one declared condition per hypothesis and its checks show the effect (a spurious gain of 0.667 bits falling to 0.004 when the common driver is the condition); conditions found by search, as oCSE finds them, are listed there as not built.
- A greedy pairwise search cannot find synergistic couplings: for $B_{t+1} = A_t \oplus C_t$ with independent uniform bits, $I(A_t; B_{t+1}) = I(C_t; B_{t+1}) = 0$ while $I(A_t, C_t; B_{t+1}) = 1$ bit, so every single-source objective is zero (the standard XOR example, derived here). The framework should therefore allow pairs of sources in its genotype, at a declared cost in the count of hypotheses (§17).
- Hoel et al.'s causal emergence implies that the information carried by a coarsening need not decrease monotonically when the target is coarsened; it supports the correction in §17 that only the source side is monotone.
- PID should not be offered as a verdict until the redundancy function is declared by the caller, in the manner kybernesis declares its standards; offering several declared measures side by side, as a credal set of decompositions, matches the infrastructure's practice (derived here).

##### Gaps

- No PID measure is agreed; for more than two sources the lattice grows super-exponentially and estimation from short records is unsolved.
- oCSE's consistency is asymptotic; its behaviour on records of tens of points, typical of ecology, is not characterised.
- The relation between predictive information of a symbolised process and the predictive information of the underlying process under coarse-graining is only bounded (it cannot increase), not computed.

#### 7. Causal Discovery From Time Series Is Consistent Only Under Stationarity, Faithfulness, Sufficiency and the Right Sampling, and Each Fails in Earth Records

##### Takeaway

Granger's test asks whether a variable's past improves the prediction of another beyond the other's own past and the conditioning set; it is linear and conditional on the variables included. The PC-type algorithms for time series (PCMCI, PCMCI+, LPCMCI) remove the conditioning-set problem by first selecting a small set of candidate parents for each variable and then testing momentary conditional independence, which controls false positives under autocorrelation better than full conditioning and keeps power higher than Granger tests on all variables. They differ in what they admit: PCMCI assumes no contemporaneous links and causal sufficiency; PCMCI+ adds contemporaneous links; LPCMCI admits latent confounders and returns a partial ancestral graph. Regime-PCMCI and CD-NOD handle nonstationarity by regimes or by a domain index. Liang–Kleeman information flow gives a closed-form rate for linear systems. LiNGAM and VARLiNGAM identify contemporaneous direction from non-Gaussian noise. Every method's guarantees rest on stationarity, faithfulness, causal sufficiency (or a declared latent structure) and on sampling that resolves the causal time scale; time aggregation and subsampling create spurious contemporaneous links and can reverse lagged ones. There is a deeper limit: conditional-independence testing has no uniformly valid test with power against all alternatives, so every test embodies a restriction of the hypothesis class.

##### Cited Findings

- Granger causality: a variable causes another if its past improves the prediction of the other beyond the information otherwise available {mem}; Geweke's measures of linear dependence and feedback decompose it by frequency and into instantaneous parts {mem}. [Granger 1969, Econometrica 37:424–438 [V]](https://doi.org/10.2307/1912791); [Geweke 1982, J. Am. Stat. Assoc. 77:304–313 [V]](https://doi.org/10.1080/01621459.1982.10477803)
- PCMCI: condition selection by an adapted PC algorithm followed by the momentary conditional independence test; it detects causal links with high power in large-scale datasets while controlling false positives under strong autocorrelation {mem}. [Runge et al. 2019, Sci. Adv. 5:eaau4996 [V]](https://doi.org/10.1126/sciadv.aau4996)
- Causal network reconstruction from time series is reviewed with its assumptions (stationarity, causal sufficiency, faithfulness, the Markov condition) and their violations {abs}. [Runge 2018, Chaos 28:075310 [V]](https://doi.org/10.1063/1.5025050)
- PCMCI+ extends PCMCI to contemporaneous links, with orientation phases and conservative rules {mem}. [Runge 2020, PMLR 124:1388–1397 [V]](https://proceedings.mlr.press/v124/runge20a.html)
- LPCMCI handles latent confounders, returning partial ancestral graphs, with improved recall over FCI-type methods in autocorrelated data {mem}. [Gerhardus and Runge 2020, Advances in Neural Information Processing Systems 33 [V]](https://proceedings.neurips.cc/paper_files/paper/2020/hash/94e70705efae423efda1088614128d0b-Abstract.html)
- Regime-PCMCI learns regime-dependent causal graphs and the assignment of time points to regimes {abs}. [Saggioro et al. 2020, Chaos 30:113115 [V]](https://doi.org/10.1063/5.0020538)
- Causal discovery from heterogeneous or nonstationary data (CD-NOD) uses a surrogate index of domain or time to find changing modules and identify directions {mem}. [Huang et al. 2020, J. Mach. Learn. Res. 21(89):1–53 [V]](https://jmlr.org/papers/v21/19-232.html)
- The PC algorithm is consistent for high-dimensional sparse DAGs under stated conditions {mem}; strong faithfulness fails for a non-negligible fraction of distributions, so uniform consistency is out of reach {mem}. [Kalisch and Bühlmann 2007, J. Mach. Learn. Res. 8(22):613–636 [V]](https://jmlr.org/papers/v8/kalisch07a.html); [Uhler et al. 2013, Ann. Stat. 41:436–463 [V]](https://doi.org/10.1214/12-aos1080)
- No conditional-independence test is uniformly valid and has power against any alternative when the conditioning variable is continuous; restrictions on the null are necessary, and the generalised covariance measure is proposed {abs}. [Shah and Peters 2020, Ann. Stat. 48:1514–1538 [V]](https://doi.org/10.1214/19-aos1857)
- LiNGAM identifies a linear acyclic causal model from non-Gaussian errors {mem}; its time-series form (VARLiNGAM) identifies contemporaneous and lagged effects {mem}. [Shimizu et al. 2006, J. Mach. Learn. Res. 7(72):2003–2030 [V]](https://jmlr.org/papers/v7/shimizu06a.html); [Hyvärinen et al. 2010, J. Mach. Learn. Res. 11(56):1709–1731 [V]](https://jmlr.org/papers/v11/hyvarinen10a.html)
- Information flow between components of a dynamical system has a closed form, asymmetric by construction {mem}; for linear systems it is estimated from the covariance of the series and their time derivatives, with an estimator of significance {abs}. [Liang and Kleeman 2005, Phys. Rev. Lett. 95:244101 [V]](https://doi.org/10.1103/physrevlett.95.244101); [Liang 2014, Phys. Rev. E 90:052150 [V]](https://doi.org/10.1103/physreve.90.052150)
- An intercomparison on the CauseMe platform found that time aggregation, subsampling and nonlinearity degrade every method, and that performance depends strongly on the class of problem {txt, partial}. [Runge et al. 2019, Nat. Commun. 10:2553 [V]](https://doi.org/10.1038/s41467-019-10105-3)
- Many short time series (for instance, one per individual or site) can be pooled for causal discovery by amortising a model across samples {mem}. [Löwe et al. 2022, PMLR 177:509–525 [V]](https://proceedings.mlr.press/v177/lowe22a.html)
- A review of causal inference for the Earth system lists the methods, the questions they answer and their assumptions {abs}. [Runge et al. 2023, Nat. Rev. Earth Environ. 4:487–505 [V]](https://doi.org/10.1038/s43017-023-00431-y)

##### Inferences

- The infrastructure holds the pieces for a PCMCI-type method but not the method: peira's `graphs` decides d-separation and adjustment sets on a declared graph; tyche's `var` fits VARs; tyche's `testing` controls error rates. Nothing performs condition selection followed by a momentary conditional-independence test on a record. It belongs in peira (causal graphs are peira's) with its conditional-independence tests in tyche (derived here).
- Shah and Peters (2020) make explicit what the kinesis framework does implicitly: by restricting the source to a symbol from a declared finite family, it restricts the alternative so that a valid test with power exists; the restriction should be declared in each verdict, because a "not coupled" verdict means "not coupled through any structure in the family" (derived here).
- The framework's search over lags $\ell$ should report the lag profile, not only the best lag, since Runge et al. (2019, Nat. Commun.) show that aggregation moves information between lags; a coupling whose information sits at lag zero in daily data is not identified as directed (derived here).

##### Gaps

- Faithfulness, sufficiency and stationarity cannot be tested from the record alone; methods report graphs conditional on them.
- Mixed sampling rates (a monthly ecological count beside an hourly weather record) and irregular sampling have no standard treatment in PCMCI-type methods.
- Causal discovery on event records (point processes) beside continuous series has no unified method (§2).

#### 8. Partitions of a Reconstructed State Space Are Judged by What They Preserve, and Only Generating Partitions Preserve Everything

##### Takeaway

A symbolisation maps a trajectory to a word over a finite alphabet. A generating partition makes this map injective almost everywhere, so the symbolic process carries the full Kolmogorov–Sinai entropy; for two-dimensional maps generating partitions can be built through homoclinic tangencies or periodic orbits, and from data they can be estimated by aligning the partition with unstable periodic orbits or by minimising the inconsistency between the symbolic and the original neighbourhoods. A misplaced partition, even slightly, loses entropy and can create spurious structure. Ordinal patterns are a different route: they are invariant under strictly increasing transformations of each variable and need no partition boundaries, and for piecewise monotone interval maps the permutation entropy equals the metric entropy. Ulam's method, the transfer operator projected on a box partition, converges for one-dimensional expanding maps and underlies set-oriented methods for invariant measures and almost-invariant sets; in molecular dynamics the same idea, under the name Markov state models, is judged by a variational principle (VAC, VAMP) whose scores can be cross-validated. The lesson for the kinesis framework is that a family of partitions should be judged by a held-out score with a declared target, which is exactly what the Markov-state-model literature found necessary after in-sample scores overfitted.

##### Cited Findings

- Generating partitions for two-dimensional maps are constructed by connecting homoclinic tangencies {mem}. [Grassberger and Kantz 1985, Phys. Lett. A 113:235–238 [V]](https://doi.org/10.1016/0375-9601(85)90016-7)
- Generating partitions can be estimated from unstable periodic orbits {mem}. [Davidchack, Lai, Bollt and Dhamala 2000, Phys. Rev. E 61:1353–1356 [V]](https://doi.org/10.1103/physreve.61.1353)
- A misplaced partition degrades the symbolic dynamics and can make the symbolic description misleading about the underlying system {mem}. [Bollt, Stanford, Lai and Życzkowski 2000, Phys. Rev. Lett. 85:3524–3527 [V]](https://doi.org/10.1103/physrevlett.85.3524); [Bollt et al. 2001, Physica D 154:259–286 [V]](https://doi.org/10.1016/s0167-2789(01)00242-1)
- Generating partitions can be estimated from observed time series by requiring that symbolic neighbours be neighbours in the reconstruction (minimising false neighbours of the symbolisation) {abs}. [Kennel and Buhl 2003, Phys. Rev. Lett. 91:084102 [V]](https://doi.org/10.1103/physrevlett.91.084102); [Buhl and Kennel 2005, Phys. Rev. E 71:046213 [V]](https://doi.org/10.1103/physreve.71.046213)
- Generating partitions estimated from data via tessellations adapted to the dynamics {mem}. [Hirata, Judd and Kilminster 2004, Phys. Rev. E 70:016215 [V]](https://doi.org/10.1103/physreve.70.016215)
- Permutation entropy is defined from the frequencies of ordinal patterns of order $m$ {mem}; for piecewise monotone interval maps it equals the Kolmogorov–Sinai entropy {mem}; ordinal methods are surveyed in a monograph {mem}. [Bandt and Pompe 2002, Phys. Rev. Lett. 88:174102 [V]](https://doi.org/10.1103/physrevlett.88.174102); [Bandt, Keller and Pompe 2002, Nonlinearity 15:1595–1602 [V]](https://doi.org/10.1088/0951-7715/15/5/312); [Amigó 2010, Permutation Complexity in Dynamical Systems, Springer [V]](https://doi.org/10.1007/978-3-642-04084-9)
- Ulam's method, the projection of the Perron–Frobenius operator on a partition into intervals, was proposed as a conjecture {mem} and proved to converge for expanding piecewise $C^2$ interval maps {mem}. [Ulam 1960, A Collection of Mathematical Problems, Interscience [M]]; [Li 1976, J. Approx. Theory 17:177–186 [V]](https://doi.org/10.1016/0021-9045(76)90037-x)
- Set-oriented methods approximate invariant measures and almost-invariant sets by subdivision of boxes {mem}; almost-invariant and finite-time coherent sets are found from transfer operators {mem}. [Dellnitz and Junge 1999, SIAM J. Numer. Anal. 36:491–515 [V]](https://doi.org/10.1137/s0036142996313002); [Froyland and Padberg 2009, Physica D 238:1507–1523 [V]](https://doi.org/10.1016/j.physd.2009.03.002)
- Data-driven approximations of transfer operators and Koopman operators (EDMD and its kernel forms) are reviewed {mem}. [Klus et al. 2018, J. Nonlinear Sci. 28:985–1010 [V]](https://doi.org/10.1007/s00332-017-9437-7); [Williams, Kevrekidis and Rowley 2015, J. Nonlinear Sci. 25:1307–1346 [V]](https://doi.org/10.1007/s00332-015-9258-5)
- Markov state models: theory and validation of discretised dynamics, the choice of lag and the Chapman–Kolmogorov test {mem}. [Prinz et al. 2011, J. Chem. Phys. 134:174105 [V]](https://doi.org/10.1063/1.3565032)
- A variational principle for conformational dynamics (VAC) gives an objective for the choice of basis or partition {mem}; its generalisation to non-reversible processes (VAMP) {mem}; VAMPnets learn the partition end to end {mem}. [Noé and Nüske 2013, Multiscale Model. Simul. 11:635–655 [V]](https://doi.org/10.1137/110858616); [Wu and Noé 2020, J. Nonlinear Sci. 30:23–66 [V]](https://doi.org/10.1007/s00332-019-09567-y); [Mardt et al. 2018, Nat. Commun. 9:5 [V]](https://doi.org/10.1038/s41467-017-02388-1)
- Variational scores of Markov state models must be cross-validated: overfitting with many states makes the in-sample score violate the variational bound, and the generalised matrix Rayleigh quotient on held-out data selects the number of states and the featurisation {abs}. [McGibbon and Pande 2015, J. Chem. Phys. 142:124105 [V]](https://doi.org/10.1063/1.4916292)

##### Inferences

- The infrastructure has three Ulam constructions and none on data at scale: kinesis's `analysis` builds the transfer operator on a declared system; `ploke::topologize::build_ulam_partition` builds one on an embedded record but caps the grid at `kMaxEmpiricalUlamBins = 16` cells per axis with fixed uniform, quantile or principal-axis strategies; klimax has none. None estimates a generating partition, none scores a partition on held-out data (read this session).
- McGibbon and Pande's result is the precedent the kinesis framework most needs: a partition chosen by in-sample information always prefers more cells; the held-out objective should be the default, and a VAMP-type score is a second objective for the self-predictive structure of each system on its own (derived here).
- Ordinal patterns should be one of the framework's declared families: they are chart-invariant under strictly increasing coordinate maps (unlike value partitions), need no boundaries, and their alphabet $m!$ is fixed in advance, which simplifies the count of hypotheses (derived here).

##### Gaps

- Generating partitions are not known to exist constructively beyond low-dimensional maps; from noisy records only approximations exist, without guarantees.
- For flows sampled at a finite step, the relation between the partition, the sampling step and the entropy rate captured is only heuristic.
- Ordinal patterns lose amplitude, which is often the ecologically meaningful quantity (a threshold of abundance); mixed families (ordinal plus one threshold) have no theory.

#### 9. The Substructure Framework Has Close Precedents in the Information Bottleneck, Causal-State Reconstruction and Prequential Scoring, but None Couples Systems Under Held-Out Control

##### Takeaway

The kinesis framework searches over structure maps $\sigma_A, \sigma_B$ from declared families, coarsened over the lattice of set partitions, for the pair whose held-out information about $B$'s future beyond $B$'s past is greatest, with circular or seasonal-shift nulls and a protocol of discovery and confirmation; it was built during this survey as `kinesis::substructure` (kinesis's decision 0010, ADR 0212), and its design already follows several of the precedents below. Each element has a precedent. The information bottleneck compresses a source into a partition that keeps information about a relevant variable, and its agglomerative form climbs the partition lattice from fine to coarse, merging the pair of cells that loses least information; the deterministic variant yields hard partitions. Predictive and multivariate bottlenecks apply the same idea to the past and future of one process, or to several. Causal-state reconstruction (CSSR, ε-machines) finds the coarsest partition of pasts that is sufficient for the future, and its transducer form (ε-transducers) finds the coarsest partition of joint input–output pasts that is sufficient for the output's future: precisely a structure of $A$ that informs $B$. Optimal symbolic partitions for transfer entropy and prediction have been sought in time-series analysis, and non-uniform embedding chooses the past components that carry information about a target. What none of these supplies is the held-out control: they choose partitions in-sample, with permutation tests at best. The prequential principle and the variational precedent of §8 supply it; blocked cross-validation with a gap keeps the held-out part independent enough of the training part.

##### Cited Findings

- The information bottleneck: compress $X$ into $T$ maximising $I(T;Y) - \beta^{-1} I(T;X)$ (eq. M) {mem}. [Tishby, Pereira and Bialek 1999/2000, arXiv:physics/0004057 [V]](https://arxiv.org/abs/physics/0004057)
- The agglomerative information bottleneck merges, at each step, the two clusters whose merger loses least information about the relevant variable, producing a hierarchy of hard partitions {mem}. [Slonim and Tishby 1999, Advances in Neural Information Processing Systems 12 [V]](https://proceedings.neurips.cc/paper_files/paper/1999/hash/be3e9d3f7d70537357c67bb3f4086846-Abstract.html)
- The deterministic information bottleneck replaces the compression term $I(T;X)$ by $H(T)$ and yields hard, deterministic clusterings, more efficient in compression {abs}. [Strouse and Schwab 2017, Neural Comput. 29:1611–1630 [V]](https://doi.org/10.1162/neco_a_00961)
- The multivariate information bottleneck compresses several variables with respect to several relevant ones by Bayesian networks of compression and relevance {mem}. [Slonim, Friedman and Tishby 2006, Neural Comput. 18:1739–1789 [V]](https://doi.org/10.1162/neco.2006.18.8.1739)
- Optimal causal inference: the predictive bottleneck applied to a process's past and future recovers the causal states in the limit of no compression, and gives a hierarchy of approximate models at finite $\beta$ {abs}. [Still, Crutchfield and Ellison 2010, Chaos 20:037111 [V]](https://doi.org/10.1063/1.3489885)
- Past–future information bottleneck for dynamical systems, Gaussian case in closed form {mem}. [Creutzig, Globerson and Tishby 2009, Phys. Rev. E 79:041925 [V]](https://doi.org/10.1103/physreve.79.041925)
- Causal states: equivalence classes of pasts with the same conditional future, the minimal sufficient statistic of the past for the future; ε-machines are their automaton {mem}. [Crutchfield and Young 1989, Phys. Rev. Lett. 63:105–108 [V]](https://doi.org/10.1103/physrevlett.63.105); [Shalizi and Crutchfield 2001, J. Stat. Phys. 104:817–879 [V]](https://doi.org/10.1023/a:1010388907793)
- CSSR reconstructs causal states from a discrete series by splitting histories by a significance test, consistent as the series lengthens {mem}. [Shalizi and Klinkner 2004, arXiv:cs/0406011 [V]](https://arxiv.org/abs/cs/0406011)
- Local causal states for spatiotemporal fields (light cones as pasts) give automatic filters of coherent structures {mem}. [Shalizi et al. 2006, Phys. Rev. E 73:036104 [V]](https://doi.org/10.1103/physreve.73.036104); [Rupe and Crutchfield 2018, Chaos 28:075312 [V]](https://doi.org/10.1063/1.5021130)
- ε-transducers: the minimal, optimally predictive models of input–output processes, the causal states of a joint past for the output's future {abs}. [Barnett and Crutchfield 2015, J. Stat. Phys. 161:404–451 [V]](https://doi.org/10.1007/s10955-015-1327-5)
- Between order and chaos: a review of computational mechanics and the statistical complexity of processes {mem}. [Crutchfield 2012, Nat. Phys. 8:17–24 [V]](https://doi.org/10.1038/nphys2190)
- Non-uniform embedding selects, by a greedy search on conditional mutual information, the past components of the driver and the target that inform the target, and gives a direct measure of coupling {abs}. [Vlachos and Kugiumtzis 2010, Phys. Rev. E 82:016207 [V]](https://doi.org/10.1103/physreve.82.016207); [Faes, Nollo and Porta 2011, Phys. Rev. E 83:051112 [V]](https://doi.org/10.1103/physreve.83.051112); [Kugiumtzis 2013, Phys. Rev. E 87:062918 [V]](https://doi.org/10.1103/physreve.87.062918)
- Greedy selection of parents with hierarchical statistical tests, controlling the family-wise error rate, scales multivariate transfer entropy to networks of about 100 nodes {abs}. [Novelli et al. 2019, Netw. Neurosci. 3:827–847 [V]](https://doi.org/10.1162/netn_a_00092)
- The prequential principle: a forecasting system is judged by its sequential predictions of the data as they arrive {mem}; minimum description length chooses models by the length of the code they give the data {mem}. [Dawid 1984, J. R. Stat. Soc. A 147:278 ff. [V]](https://doi.org/10.2307/2981683); [Rissanen 1978, Automatica 14:465–471 [V]](https://doi.org/10.1016/0005-1098(78)90005-5)
- Cross-validation for dependent data leaves out a block with a gap ($h$-block, $hv$-block) so that training and test are nearly independent {mem}; for purely autoregressive models standard $K$-fold cross-validation is valid when residuals are uncorrelated {mem}. [Burman, Chow and Nolan 1994, Biometrika 81:351–358 [V]](https://doi.org/10.1093/biomet/81.2.351); [Racine 2000, J. Econom. 99:39–61 [V]](https://doi.org/10.1016/s0304-4076(00)00030-0); [Bergmeir, Hyndman and Koo 2018, Comput. Stat. Data Anal. 120:70–83 [V]](https://doi.org/10.1016/j.csda.2017.11.003)

##### Inferences

- The framework's coupling of two structure maps is an ε-transducer problem restricted to declared families: Barnett and Crutchfield's causal states of the joint past are the coarsest partition sufficient for $B$'s future; the framework searches a smaller space and asks a weaker question (is some coarsening of $A$ informative beyond $B$'s own past) (derived here).
- The agglomerative bottleneck answers the idea record's pruning question correctly. Since $I(f(S_A); B_{+} \mid P_B) \le I(S_A; B_{+} \mid P_B)$ for any coarsening $f$ of the source (§17), a search should start from the finest admissible partition of the source and merge, stopping a branch once the information falls below a threshold; every descendant of a pruned node is no better. Pruning from the coarse end, as the record proposes, is invalid (derived here). `kinesis::substructure`'s agglomerative path follows the valid direction, from the hypothesis's source alphabet down to two blocks, and chooses the level by held-out gain.
- The held-out objective should be computed prequentially or by blocked folds with a gap of at least the longest lag plus the embedding window, so that no test point's past overlaps a training point's future; with seasonal records the folds should be whole years (derived here).
- Shalizi and Klinkner's splitting test and Novelli et al.'s hierarchical tests are in-sample; combined with a confirmation part used once (tyche's online control), they would give the framework its confirmation stage (derived here).

##### Gaps

- No information-bottleneck method has a held-out or prequential objective with finite-sample guarantees; the trade-off parameter is chosen in-sample.
- ε-transducers from short, noisy, real-valued records have no estimator in practice.
- The interaction between partition search and the choice of lag (both selected on the same data) has no correction for selection beyond splitting the record.

#### 10. Combinatorial Search Over Structures Finds Good Models Only When the Selection It Performs Is Paid For

##### Takeaway

Searching a discrete space of structures (embeddings, partitions, graphs) by greedy steps, genetic algorithms, simulated annealing or Markov chain Monte Carlo is standard, and each has a principled objective in the literature: description length for embeddings and model terms (Judd and Mees 1998; Small and Tse 2004; Rissanen 1978; §1, §9), posterior probability for graphs, held-out loss for predictors. Two lessons recur. First, a search inflates its best score: the maximum of many noisy estimates is biased upward by an amount that grows with the logarithm of the number of effectively distinct candidates, so the best structure's in-sample score is not evidence. Second, MCMC over structures (graphs, orders, partitions) gives a posterior over structures rather than one winner, and with it a calibrated uncertainty about each edge; order-space samplers mix better than structure-space samplers. The kinesis framework's ask–tell search over heuresis's algorithms is sound as an engine, but its outputs must be treated as hypotheses selected on the discovery part, with their inflation removed by a null run of the whole search and by the validation and confirmation parts.

##### Cited Findings

- MCMC over graphical models (MC³) samples structures by local moves {mem}; sampling over orders of variables mixes better {mem}. [Madigan, York and Allard 1995, Int. Stat. Rev. 63:215 ff. [V]](https://doi.org/10.2307/1403615); [Friedman and Koller 2003, Mach. Learn. 50:95–125 [V]](https://doi.org/10.1023/a:1020249912095)
- Split–merge Markov chain samplers move between partitions of a set efficiently for mixture models {mem}. [Jain and Neal 2004, J. Comput. Graph. Stat. 13:158–182 [V]](https://doi.org/10.1198/1061860043001)
- Data reuse after selection invalidates naive tests; the reusable holdout answers adaptively chosen questions with a guarantee by adding noise to comparisons with the holdout {mem}. [Dwork et al. 2015, Science 349:636–638 [V]](https://doi.org/10.1126/science.aaa9375)

##### Inferences

- For $K$ effectively independent candidates whose estimated information under the null is approximately normal with standard deviation $s$, the expected best null score is about $s\sqrt{2\ln K}$ (eq. M, the Gaussian extreme-value approximation); with $K = 10^6$ this is $5.3s$, so a discovery score must be compared to the null distribution of the search's maximum, obtained by running the same search on surrogate records, not to the null of one candidate (derived here).
- The effective number of candidates is far smaller than the nominal count, because coarsenings of one partition are strongly correlated; the null run of the whole search measures the inflation without having to count (derived here).
- MCMC over the partition lattice (split–merge moves) is a natural addition to the framework's search algorithms: it would report how much of the posterior mass supports each coupling, a measure of the robustness of a discovery to the choice of partition (derived here).
- heuresis's `evolution` already has archives that admit by a judge and retire with reasons, and tyche's `testing` already has Thresholdout; the needs domain (ADR 0125) composes them into exactly this protocol. The kinesis framework should reuse that composition rather than write a new one (derived here, from CLAUDE.md §1 and §3.1).

##### Gaps

- No theory bounds the selection inflation for searches over the partition lattice with dependent data.
- The framework's genotype (a structure map, a coarsening, a lag, a pair of systems) mixes discrete spaces; geometric operators for such products exist in heuresis's `spaces`, but their efficiency on information objectives is unstudied.

#### 11. Topological Methods Recover Robust Features of Dynamics From Data, With Rigour Only Where an Outer Approximation of the Map Is Available

##### Takeaway

Two topological programmes apply to records. Persistent homology of point clouds (embedded records, sliding windows) detects loops and voids that persist across scales; it detects periodicity and quasiperiodicity in sliding-window embeddings, and witness complexes resolve the homology of attractors below the embedding thresholds of Takens's theorem. Conley–Morse theory decomposes the global dynamics into Morse sets (recurrent pieces) ordered by a poset of connections and assigns each a Conley index; computed on an outer approximation of a map on a grid (a multivalued map), it gives rigorous statements about the true dynamics, and databases of Morse graphs over parameter space summarise global dynamics combinatorially. From data, rigour requires a bound on the map's error; without one, Morse decompositions from data are heuristic but robust. Topological statements are chart-invariant (they survive any homeomorphism), so they are the right kind of output for reconstructed systems, but they are coarse and say little about coupling between systems.

##### Cited Findings

- Persistence of sliding-window embeddings quantifies periodicity in time series, with stability results {mem}. [Perea and Harer 2015, Found. Comput. Math. 15:799–838 [V]](https://doi.org/10.1007/s10208-014-9206-z)
- Witness complexes on delay reconstructions of low dimension resolve the homology of the attractor, even below the dimensions the embedding theorems require {abs}. [Garland, Bradley and Meiss 2016, Physica D 334:49–59 [V]](https://doi.org/10.1016/j.physd.2016.03.006)
- Topology of attractors can be computed from time series data {mem}. [Muldoon, MacKay, Huke and Broomhead 1993, Physica D 65:1–16 [V]](https://doi.org/10.1016/0167-2789(92)00026-u)
- Construction of symbolic dynamics from experimental time series by computational topology (Conley index from data) {mem}. [Mischaikow, Mrozek, Reiss and Szymczak 1999, Phys. Rev. Lett. 82:1144–1147 [V]](https://doi.org/10.1103/physrevlett.82.1144)
- A database schema for the analysis of global dynamics of multiparameter systems: rigorous outer approximations, Morse decompositions and Conley indices over a grid of parameters, demonstrated on a Leslie population model {abs}. [Arai et al. 2009, SIAM J. Appl. Dyn. Syst. 8:757–789 [V]](https://doi.org/10.1137/080734935)
- Combinatorial outer approximations and their computation of Morse decompositions {mem}. [Kalies, Mischaikow and VanderVorst 2005, Found. Comput. Math. 5:409–449 [V]](https://doi.org/10.1007/s10208-004-0163-9)
- Combinatorial-topological framework for the analysis of global dynamics, with software {mem}. [Bush et al. 2012, Chaos 22:047508 [V]](https://doi.org/10.1063/1.4767672)

##### Inferences

- ploke already holds a Conley–Morse decomposition (`ploke::topalg::conley_morse_decomposition`, returning Morse sets, their poset, attractors, saddles and repellers, Conley Betti numbers and a manifest of what was lost), applied by `topologize` to an Ulam partition of an embedded record of at most 16 cells per axis and 36 points for Rips complexes (read this session). This is the infrastructure's only Conley–Morse code; what it lacks is an outer approximation with a declared error, so its decompositions from data are heuristic and should say so in their manifest (derived here).
- For coupling, topology offers one test that information measures do not: whether the Morse graph of $B$'s reconstruction changes when conditioned on a region of $A$'s. This is untested in the literature as far as this survey found, and is chart-invariant by construction (derived here; a research question, not a recommendation).

##### Gaps

- No method attaches rigour to Morse decompositions from noisy finite records without an assumed bound on the map's error.
- Persistent homology of embedded records is sensitive to sampling density and noise; its null distributions (when is a loop significant) are under-developed for dependent data.

#### 12. A Surrogate Null Tests Only the Hypothesis It Preserves, and Seasonal Nulls Have a Resolution Floor Set by the Number of Seasons

##### Takeaway

Every surrogate method destroys some structure and preserves other structure, and the test it gives is of the null that the preserved structure alone produces the statistic. Random shuffles test independence and are almost always rejected by autocorrelated records. Phase randomisation and the iterated amplitude-adjusted Fourier transform (IAAFT) preserve the power spectrum and the marginal distribution, testing a stationary linear Gaussian process observed through a monotone function; they are biased for strongly periodic or nonstationary series. Twin surrogates preserve the recurrence structure of a deterministic system and test independence between two systems while keeping each one's dynamics. Circular time shifts of one series against the other preserve both series' full dynamics and destroy only their alignment; seasonal shifts (shifts by whole years) preserve the alignment of seasonal cycles. Both have a resolution floor: with $n$ distinct admissible shifts the smallest attainable $p$-value is $1/(n+1)$, so a 30-year monthly record admits at most 29 nontrivial seasonal shifts and cannot reach $p < 0.033$ by seasonal shifts alone. Seasonal surrogates that resample anomalies around the seasonal cycle are an alternative with a finer floor but a stronger assumption.

##### Cited Findings

- Surrogate data testing for nonlinearity: phase-randomised and amplitude-adjusted surrogates as constrained realisations of a null {mem}. [Theiler et al. 1992, Physica D 58:77–94 [V]](https://doi.org/10.1016/0167-2789(92)90102-s)
- Iterated amplitude-adjusted Fourier transform (IAAFT) surrogates match spectrum and distribution by iteration {mem}; surrogate time series reviewed {mem}. [Schreiber and Schmitz 1996, Phys. Rev. Lett. 77:635–638 [V]](https://doi.org/10.1103/physrevlett.77.635); [Schreiber and Schmitz 2000, Physica D 142:346–382 [V]](https://doi.org/10.1016/s0167-2789(00)00043-9)
- Twin surrogates: realisations of the same deterministic system obtained by exchanging recurrent "twin" points, used to test synchronisation and coupling {mem}; applied to test phase synchronisation in coupled systems {mem}. [Thiel et al. 2006, Europhys. Lett. 75:535–541 [V]](https://doi.org/10.1209/epl/i2006-10147-0); [Romano et al. 2009, Chaos 19:015108 [V]](https://doi.org/10.1063/1.3072784)
- Surrogate data for hypothesis testing of physical systems are reviewed, with a guide to which surrogate tests which null {mem}. [Lancaster et al. 2018, Phys. Rep. 748:1–60 [V]](https://doi.org/10.1016/j.physrep.2018.06.001)
- Bivariate surrogate techniques: the necessity, strengths and caveats of testing interdependence with surrogates {mem}. [Andrzejak et al. 2003, Phys. Rev. E 68:066202 [V]](https://doi.org/10.1103/physreve.68.066202)
- Seasonal surrogates (preserving the seasonal cycle) as the appropriate null for CCM between seasonal series {mem}. [Deyle et al. 2016, Proc. Natl Acad. Sci. 113:13081–13086 [V]](https://doi.org/10.1073/pnas.1607747113); [Sugihara, Deyle and Ye 2017, Proc. Natl Acad. Sci. 114:E2272–E2274 [V]](https://doi.org/10.1073/pnas.1700998114)
- Hypothesis tests of directed dependence must account for autocorrelation in both series; corrected tests for linear Gaussian processes {abs}. [Cliff et al. 2021, Phys. Rev. Res. 3:013145 [V]](https://doi.org/10.1103/physrevresearch.3.013145)

##### Inferences

- With a record of $T$ samples and a period $P$, seasonal shifts by multiples of $P$ give $\lfloor T/P \rfloor - 1$ nontrivial alignments, and the smallest attainable $p$-value is $1/\lfloor T/P\rfloor$; for 30 years of monthly data $1/30 \approx 0.033$. A coupling cannot be confirmed at $\alpha = 0.01$ by seasonal shifts on such a record, whatever its strength (derived here).
- Circular shifts by arbitrary offsets give finer resolution but misalign the seasons. Whether that makes them anti-conservative depends on refitting: a statistic computed with a fixed predictor loses its seasonal skill under a shift and the null is anti-conservative, the failure documented for CCM in §4; a statistic refitted on each shifted record regains it, because a shifted periodic source still stands in a fixed phase relation to the target. The checks of `kinesis::substructure` found exactly this: a shared periodic forcing gave a held-out gain of 0.127 bits that refitted circular shifts did not call influence ($p = 0.37$), nor seasonal shifts ($p = 0.86$) (read this session in its README, §3.5). Neither null keeps a common driver that is not periodic; that must be named as a condition (derived here).
- Under circular shifts the wrap-around joins the record's end to its start; for trending or nonstationary series this creates a discontinuity in the surrogate that is absent from the original, biasing the null; the framework should detrend or declare the trend as part of the null (derived here).
- `klimax::psr` holds multivariate IAAFT and block time-reversed surrogates; tyche's `spectral` holds phase and red-noise surrogates. Twin surrogates and seasonal or circular shift nulls are nowhere in the infrastructure (searched this session). They belong in tyche beside the existing surrogates, and klimax's IAAFT should move there to be shared (derived here).
- Since each null tests a different hypothesis, a verdict of coupling should name the strongest null it survived: shuffle (independence), IAAFT (linear Gaussian), twin (independent deterministic dynamics), seasonal shift (shared season only). A coupling that survives IAAFT but not seasonal shifts is seasonal co-variation, and the verdict should say so (derived here).

##### Gaps

- Twin surrogates require choosing a recurrence threshold, and their validity for noisy short records is not established.
- No surrogate method preserves both nonstationarity and the dynamics of each system while destroying only coupling; time-varying null models are an open problem.
- Shift nulls for event records (point processes with marks) are under-developed; jittering events within windows is one proposal.

#### 13. Guarantees for Coupling Detection Are Asymptotic and Conditional, and Multiple Testing Over a Search Must Be Controlled Across Its Stages

##### Takeaway

The guarantees available are of three kinds. Consistency: CSSR, KSG estimators, PC-type algorithms and oCSE converge to the truth as the record lengthens, under Markov, stationarity, faithfulness and mixing conditions; none bounds the error at a given length. Asymptotic distributions: the likelihood-ratio form of transfer entropy is asymptotically $\chi^2$ for finite Markov chains, and Granger statistics are asymptotically $F$ or $\chi^2$ for linear models; both are anti-conservative for short, autocorrelated records unless corrected. Impossibility: no conditional-independence test is uniformly valid with power against all alternatives (Shah and Peters 2020), and strong faithfulness fails often (Uhler et al. 2013). For a search that proposes many couplings, family-wise or false-discovery control must cover all of them; when hypotheses arrive over time (a search proposing as it goes), online rules (LOND, LORD, e-LOND) control the false discovery rate at each step, and the reusable holdout allows a validation part to be consulted adaptively. These tools exist in tyche and are composed in the needs domain; the kinesis framework needs them, not new ones.

##### Cited Findings

- False discovery rate controlled by the step-up procedure {mem}. [Benjamini and Hochberg 1995, J. R. Stat. Soc. B 57:289–300 [V]](https://doi.org/10.1111/j.2517-6161.1995.tb02031.x)
- Online rules control the false discovery rate and the false discovery exceedance when hypotheses are tested one at a time in an order not fixed in advance {mem}. [Javanmard and Montanari 2018, Ann. Stat. 46:526–554 [V]](https://doi.org/10.1214/17-aos1559)
- The reusable holdout preserves validity in adaptive data analysis {mem}. [Dwork et al. 2015, Science 349:636–638 [V]](https://doi.org/10.1126/science.aaa9375)
- The impossibility of uniformly valid CI tests (Shah and Peters 2020, §7), the asymptotic $\chi^2$ of the TE likelihood ratio (Barnett and Bossomaier 2012, §5), hierarchical family-wise tests over parents (Novelli et al. 2019, §9) and the consistency of CSSR and high-dimensional PC (Shalizi and Klinkner 2004, §9; Kalisch and Bühlmann 2007, §7) are cited where they first appear.

##### Inferences

- `kinesis::substructure` uses two parts (discovery with blocked folds, confirmation read once) and Holm's adjustment over the hypotheses confirmed together. A three-stage protocol would map onto tools the infrastructure already has: discovery by heuresis's search on the discovery part with a null run of the whole search; validation through tyche's Thresholdout; confirmation of each admitted coupling once, in order, by e-LOND on a part never seen by the search, each test sealed in archeion's journal. This is the protocol of ADR 0125 transposed from needs to couplings (derived here).
- Parts must be blocks of time with gaps (§9), not random subsets, and with seasonal records whole years; a record of 30 years split three ways leaves 10 years per part and a seasonal-shift floor of $1/10$ per part, so confirmation by seasonal shifts is impossible at conventional levels. The framework should either use a null with a finer floor on the confirmation part (a fitted seasonal model, declared) or report "undecidable" (derived here).
- A coupling verdict should be three-valued in the manner of kinesis's `transitions`. `kinesis::substructure` already returns *influence*, *not detected* and *undecidable* (fewer than $n_{\min}$ visits of a source block, or fewer than 19 shifts, which is exactly the floor $p \ge 1/20$); its *not detected* is not yet conditioned on power against a declared alternative strength, which `transitions` requires before it says *no signal* (derived here).

##### Gaps

- No finite-sample error bound exists for information estimates on dependent records of the lengths typical in ecology (tens to hundreds of points).
- Power calculations for coupling detection against a declared effect size have no standard form outside linear models.
- Splitting a short record three ways may leave too little for any stage; methods that share information across stages with guarantees (e-processes, data fission) are not yet adapted to time series.

#### 14. Scaling Reconstruction Methods Is a Matter of Nearest-Neighbour Search and Incremental Estimation, Both Mature Outside the Field

##### Takeaway

Simplex, S-map, CCM, KSG estimators, recurrence analysis and twin surrogates all reduce to nearest-neighbour queries in an embedding; naive implementations are quadratic in the record length, and for CCM the cost multiplies by the number of library sizes and random libraries. Exact $k$-d trees serve the low dimensions of typical embeddings; approximate methods (randomised trees, hierarchical navigable small-world graphs, product quantisation on GPUs) serve large records and high dimensions with controlled recall. Streaming estimation (incremental counts for symbolic estimators, sliding windows for local measures) makes the held-out and prequential objectives cheap on finite alphabets. The infrastructure has no nearest-neighbour index of any kind.

##### Cited Findings

- Scalable nearest-neighbour algorithms for high-dimensional data (randomised $k$-d forests, priority search $k$-means trees), with automatic configuration {mem}. [Muja and Lowe 2014, IEEE Trans. Pattern Anal. Mach. Intell. 36:2227–2240 [V]](https://doi.org/10.1109/tpami.2014.2321376)
- Hierarchical navigable small-world graphs for approximate nearest neighbours {mem}. [Malkov and Yashunin 2020, IEEE Trans. Pattern Anal. Mach. Intell. 42:824–836 [V]](https://doi.org/10.1109/tpami.2018.2889473)
- Billion-scale similarity search on GPUs {mem}. [Johnson, Douze and Jégou 2021, IEEE Trans. Big Data 7:535–547 [V]](https://doi.org/10.1109/tbdata.2019.2921572)

##### Inferences

- An exact $k$-d tree with Theiler exclusion (neighbours within a window of the query time removed) is the single shared primitive for simplex, S-map, CCM, KSG, FNN, recurrence plots and twin surrogates; it is a general method that belongs in calx (or morphe, beside its other combinatorial structures) and would remove the quadratic loops now in `klimax::psr` (derived here).
- For the kinesis framework's symbolic families, the held-out objective needs only counts of (source symbol, target past, target future) on the training part and log-probabilities on the test part; this is linear in the record and in the number of candidates, so the search's cost is dominated by the number of candidates, not by estimation (derived here).

##### Gaps

- Approximate neighbours change estimator bias in ways not analysed for KSG or CCM.
- Incremental updates of S-map weights and of IAAFT surrogates for streaming records have no standard algorithms.

#### 15. The Reference Software Is Mature but Mostly Non-Commercial or Copyleft, So It Can Supply Fixtures and Not Implementations

##### Takeaway

Every method in this Part has a reference implementation, and most are actively maintained. Their licences matter more than their quality here: the infrastructure is MIT-licensed and may place only licence-compatible libraries behind its interfaces (CLAUDE.md §7). The EDM family's Python and C++ implementations carry a University of California San Diego licence for educational, research and non-profit use, commercial use needing permission; the causal-discovery and information-transfer toolkits most used in Earth science and neuroscience (Tigramite, IDTxl, JIDT) are under the GNU GPL version 3. None of these can sit behind an MIT interface. They can be run outside the repository to generate reference values for checks, as the infrastructure already does with statsmodels, pyshtools and others, with each fixture's source and retrieval date recorded. The permissively licensed tools (causal-learn, lingam, dit, ripser, hnswlib, faiss, CMGDB, rEDM) can in principle be borrowed, but most are Python or R and the core is C++.

##### Cited Findings

| Software | What it holds | Language | Licence (read from the project's licence file this session) |
|---|---|---|---|
| pyEDM, cppEDM | simplex, S-map, CCM, multiview, embedding | Python, C++ | UCSD licence: educational, research and non-profit use; commercial use needs permission [V] |
| rEDM | the same in R (version 2.0.2) | R over C++ | BSD 2-clause plus a licence file [V] |
| Tigramite | PCMCI, PCMCI+, LPCMCI, Regime-PCMCI, CI tests incl. CMIknn | Python | GPL-3.0 [V] |
| IDTxl | multivariate TE network inference, PID, active information storage | Python | GPL-3.0 [V] |
| JIDT | TE, MI, active information storage; KSG, kernel, Gaussian, discrete estimators | Java | GPL-3 [V] |
| causal-learn | PC, FCI, GES, CD-NOD, LiNGAM family | Python | MIT [V] |
| lingam | LiNGAM, VARLiNGAM | Python | MIT [V] |
| dit | discrete information theory, many PID measures | Python | BSD 3-clause [V] |
| Associations.jl (formerly CausalityTools.jl) | TE, CCM, many estimators and surrogates | Julia | MIT [V] |
| CMGDB | Conley–Morse graphs on grids | Python over C++ | MIT [V] |
| ripser.py | persistent homology of point clouds | Python over C++ | MIT [V] |
| giotto-tda | topological data analysis pipelines | Python | AGPL [V] |
| pyunicorn | recurrence networks, recurrence analysis | Python | BSD-style [V] |
| hnswlib | approximate nearest neighbours by HNSW | C++ | Apache-2.0 [V] |
| faiss | similarity search on CPU and GPU | C++ | MIT [V] |

- JIDT and its estimators are described in [Lizier 2014, Front. Robot. AI 1:11 [V]](https://doi.org/10.3389/frobt.2014.00011) {mem}; IDTxl in [Wollstadt et al. 2019, J. Open Source Softw. 4:1081 [V]](https://doi.org/10.21105/joss.01081) {mem}; TISEAN in [Hegger, Kantz and Schreiber 1999, Chaos 9:413–435 [V]](https://doi.org/10.1063/1.166424) {mem}, its licence not read this session; DynamicalSystems.jl in [Datseris 2018, J. Open Source Softw. 3:598 [V]](https://doi.org/10.21105/joss.00598) {mem}, its licence not read this session.
- The CauseMe platform (causeme.net) offers benchmark problems with hidden ground truth and ranks submitted methods {txt, partial}. [Runge et al. 2019, Nat. Commun. 10:2553 [V]](https://doi.org/10.1038/s41467-019-10105-3)
- CHomP, the computational homology project's software, computes homology and Conley indices of cubical sets [M].

##### Inferences

- The infrastructure must write its own estimators (KSG and Frenzel–Pompe CMI, simplex and S-map, PCMCI's condition selection and MCI test, twin surrogates), which CLAUDE.md §7 permits where the method is how it is learnt or where control is needed (reproducible streams, declared precision); the GPL and UCSD tools then serve as the reference against which the checks are held, run in the data library's model environment and never imported (derived here).
- `kinesis::substructure`'s README lists a comparison with PCMCI and CCM on records with a known graph as not built; Tigramite and pyEDM are the natural references for it, with fixtures kept under `tests/fixtures/` (derived here).

##### Gaps

- No implementation in any language offers the combination the kinesis module attempts: a search over symbolisations with held-out scoring, a null run of the whole search and three-valued verdicts.
- Reference implementations disagree in defaults (embedding choice, exclusion windows, library sampling) that change results; few report them in their outputs.

#### 16. Applications in Ecology and the Earth System Show What Records Can Support: Nonlinearity and Fluctuating Interactions Are Common, Identification Is Rare

##### Takeaway

The literature's strongest empirical findings are about the existence of state dependence, not about mechanisms. Long plankton and fish records show nonlinear, often chaotic dynamics; chaos is more common in natural populations than earlier surveys allowed; fisheries records show state dependence that limits prediction; interaction strengths estimated by S-maps fluctuate in time with the community's state, and fluctuation goes with diversity. Causal-discovery methods in climate science recover known teleconnections, compare models with observations by their causal "fingerprints", and propose drivers of Arctic change. Disputed applications (temperature and greenhouse gases in ice cores, cosmic rays and temperature, influenza and humidity) are where nulls and conditioning decided the outcome. A record of tens to a few hundred points per variable supports the existence of nonlinearity and of some coupling at a coarse level; it rarely supports a direct, signed, mechanistic coupling between named variables.

##### Cited Findings

- Chaos in a long-term experiment with a plankton community, eight years in a laboratory mesocosm {mem}. [Benincà et al. 2008, Nature 451:822–825 [V]](https://doi.org/10.1038/nature06512)
- Fluctuating interaction network and time-varying stability of a natural fish community (Maizuru Bay); a correction was later published {abs, §3}. [Ushio et al. 2018, Nature 554:360–363 [V]](https://doi.org/10.1038/nature25504); [correction 2022, Nature 605:E9 [V]](https://doi.org/10.1038/s41586-022-04810-1)
- EDM identified different responses of mosquito subpopulations to environmental variables {mem}. [Grziwotz et al. 2018, Sci. Rep. 8:16768 [V]](https://doi.org/10.1038/s41598-018-34972-w)
- The ecological applications of §3 belong here too: nonlinearity of North Pacific biological series (Hsieh et al. 2005), chaos in more than 30% of 172 population series (Rogers, Johnson and Munch 2022), limits to prediction in fisheries (Glaser et al. 2014), sardine recruitment and temperature (Deyle et al. 2013), Fraser River sockeye forecasts (Ye et al. 2015, PNAS), algal blooms and menhaden (McGowan et al. 2017; Deyle et al. 2018), interaction networks and structural stability from S-maps (Chang et al. 2021; Cenci and Saavedra 2019), and dynamic correlation across crab populations (Rogers and Munch 2020).
- A nonparametric spectral Granger causality approach to causality and persistence in ecological systems {mem}. [Detto et al. 2012, Am. Nat. 179:524–535 [V]](https://doi.org/10.1086/664628)
- Causal discovery for climate research with graphical models {mem}; causal effect networks for Arctic drivers of midlatitude winter circulation {mem}. [Ebert-Uphoff and Deng 2012, J. Clim. 25:5648–5665 [V]](https://doi.org/10.1175/jcli-d-11-00387.1); [Kretschmer et al. 2016, J. Clim. 29:4069–4081 [V]](https://doi.org/10.1175/jcli-d-15-0654.1)
- Causal networks for climate model evaluation, "causal fingerprints" compared between models and reanalysis {abs}. [Nowack et al. 2020, Nat. Commun. 11:1415 [V]](https://doi.org/10.1038/s41467-020-15195-y)
- Causal links between Arctic sea ice and its potential drivers by the rate of information transfer (Liang–Kleeman) {mem}. [Docquier et al. 2022, Geophys. Res. Lett. 49:e2021GL095892 [V]](https://doi.org/10.1029/2021gl095892)
- Causal networks of biosphere–atmosphere interactions from eddy-covariance and NDVI records, addressing periodicity and heteroscedasticity {abs}. [Krich et al. 2020, Biogeosciences 17:1033–1061 [V]](https://doi.org/10.5194/bg-17-1033-2020)

##### Inferences

- The applications divide by what they claim. Claims of nonlinearity, state dependence and forecast skill are well supported by held-out forecasts; claims of named, signed, direct coupling depend on assumptions the records cannot test. The kinesis framework's verdict "σ_A at t helps predict σ_B at t + ℓ beyond the target's past and the condition" is pitched at the supportable level, which is its strength (derived here).
- Pooling across sites (dewdrop regression, multispatial CCM, Rogers and Munch's hidden similarities) is how short ecological records gain power, and it is a declared hypothesis of exchangeability between sites (§1); the kinesis module does not pool, and a pooled form needs the declaration (derived here).

##### Gaps

- Few applications report held-out confirmation on data not used for discovery; most report in-sample significance against one null.
- Mixed-frequency, irregular and event records (phenology, fires, outbreaks) beside continuous climate series are rarely analysed together.

#### 17. Corrections to the Idea Record

##### Takeaway

All sixteen references of the idea record, cited there from memory, are correct as cited (author, year, venue, subject); each is now verified with its DOI in §§1–9. The corrections concern omissions and four mathematical statements. The record's own later note already states that transfer entropy is monotone under coarsening the source and not the target; the corrections below go further on the direction of pruning and on what the held-out objective allows.

##### Cited Findings

- **References.** All sixteen are correct as cited, each [V] in §§1–9: Takens 1981; Sauer, Yorke and Casdagli 1991; Deyle and Sugihara 2011; Sugihara and May 1990; Sugihara et al. 2012; Ye et al. 2015; Ye and Sugihara 2016; Ushio et al. 2018 (corrected 2022, Nature 605:E9); Benincà et al. 2008; Hsieh, Anderson and Sugihara 2008; Kennel et al. 1992; Cao 1997; Runge et al. 2019; Stark 1999; Sauer 1994; Suzuki et al. 2010.
- **Inexact or incomplete.** (i) Stark 1999 covers deterministic forcing; stochastic forcing needs Stark et al. 2003 (J. Nonlinear Sci. 13:519–577), where the embedding depends on the noise realisation, which the record omits (§1). (ii) False nearest neighbours and Cao's method are heuristics for choosing a dimension, not tests with a level; `klimax::psr::select_dim_cao_fnn` uses fixed thresholds (0.1, 0.05) (§1). (iii) Sauer, Yorke and Casdagli's theorem needs $m > 2\,\overline{\dim}_B$ (upper box-counting dimension) and conditions on periodic orbits of low period, both stated loosely in the record (§1). (iv) Multiview embedding's averaging of the top $\sqrt{N}$ views is stated from memory here too {mem} (§3).

##### Inferences

- **The bound $N_k \le T/n_{\min}$** is correct for the cells of one partition (derived here). It does not bound the number of hypotheses a search can distinguish, because a search ranges over many partitions: for a family of cells (sets of states) of VC dimension $d$, the number of distinct subsets of the $T$ points that it cuts out is at most $\sum_{i \le d}\binom{T}{i} \le (eT/d)^d$ (Sauer–Shelah, eq. M), which is the relevant count for selection. `kinesis::substructure` applies the bound per hypothesis, as a feasibility check, which is the correct use (derived here).
- **The data-processing inequality and pruning.** $I(f(X); g(Y)) \le I(X;Y)$ holds, so dependence found at a coarse pair persists under refinement, as the record says. But this licenses no pruning from the coarse end: dependence absent at a coarse pair may be present at a refinement. Example: $X$ uniform on $\{0,1,2,3\}$, $Y = X \bmod 2$, $f(X) = \lfloor X/2 \rfloor$; then $I(f(X); Y) = 0$ and $I(X; Y) = 1$ bit (derived here). The valid bound runs the other way: a node bounds all its coarsenings from above, so a branch and bound must start fine and prune coarsenings, as the agglomerative bottleneck does (§9). Among coarsenings, the two-block indicator partitions $\{S, S^c\}$ are complete at the population level: $I(X;Y) > 0$ if and only if some indicator of $X$ and some indicator of $Y$ are dependent (derived here); a screen should therefore start at two-block partitions, not at the one-block partition, which carries no information.
- **Conditional measures.** For any coarsening $f$ of the source, $I(f(X); Y \mid Z) \le I(X; Y \mid Z)$ (chain rule, derived here; Proposition 1 of `kinesis::substructure`). Coarsening the target can increase it: with $X_t = Y_t$ and full $Y_t$ in the conditioning set, transfer entropy is zero; conditioning only on a coarsening $g(Y_t)$ leaves part of $X_t$ unknown, and the transfer becomes positive whenever $g(Y_{t+1})$ depends on what $g$ forgets of $Y_t$ (derived here; Proposition 2 of the module gives an explicit example). The record's caveat that conditional measures are "not monotone" is therefore half right, as its later note says.
- **The held-out objective is monotone in neither argument.** The plug-in transfer entropy always prefers the finest source partition (Proposition 1), so it cannot choose a coarsening; the held-out gain can, because it pays for fine alphabets on the test part, and for the same reason it carries no monotonicity at all. The lattice gives a path (agglomerative, ordered by plug-in loss) along which the held-out gain is scored level by level; it gives no bound on the held-out gain (derived here).
- **Jacobians.** The record's $J' = Dh\,J\,Dh^{-1}$ holds only at fixed points (and, for products along a periodic orbit, at its points). For a map $F$ and a chart change $h$, $DF'(h(x)) = Dh(F(x))\,DF(x)\,Dh(x)^{-1}$: the two factors are evaluated at different points, so local eigenvalues away from fixed points are not invariant. For a flow $\dot x = f(x)$ the transformed Jacobian is $Dh\,Df\,Dh^{-1} + D^2h[f]\,Dh^{-1}$, with an extra term wherever $f \ne 0$. What is invariant: the Lyapunov spectrum (under bounded $Dh$ and $Dh^{-1}$); eigenvalues at fixed points and Floquet multipliers; and, under coordinate-wise strictly increasing transformations of the observed variables ($Dh$ diagonal and positive), the signs and supports of off-diagonal entries, not their magnitudes (derived here; used in §3).
- **Counts of hypotheses.** $2^{\sum_{i\ne j} N_i N_j}$, with $\sum_{i \ne j} N_i N_j = (\sum_i N_i)^2 - \sum_i N_i^2$, is correct for subsets of directed pairs of substructures at one lag with fixed partitions. It omits: a factor for $L$ lags (the exponent multiplied by $L$); self-couplings ($+\sum N_i^2$ in the exponent, if a substructure may drive its own system's other substructures); and the choice of partitions (Bell numbers per system). The higher-order count $2^{\prod_k (N_k+1)}$ omits the target: subsets of (joint source configuration, target substructure) pairs number about $2^{\prod_k (N_k+1)\cdot\sum_j N_j}$ (derived here). The bound $\min(2^{n^2}, T)$ on sign-pattern regions of a Jacobian field should be $\min(3^{n^2}, T)$ if zero entries are distinguished (derived here).
- **Seasonal nulls.** The record names seasonal surrogates as missing. Seasonal shifts on a record of $Y$ seasons have a floor $p \ge 1/Y$ (§12), so a 30-year record cannot confirm at $\alpha < 0.033$ by seasonal shifts alone; the module's rule of at least 19 shifts makes this explicit.

##### Gaps

- Whether the held-out gain admits any useful bound over the lattice (for instance in expectation under a Dirichlet prior) is open.

### 18. Insufficiency in the Infrastructure

##### Takeaway

Reconstruction is written twice, and coupling twice in different spirits (klimax's CCM, `kinesis::substructure`). `klimax::psr` and `ploke::topalg` each hold a delay embedding, `klimax` also holds AMI, Cao–FNN, RQA, Rosenstein's exponent, CCM, multivariate IAAFT and block surrogates on its own FFT and random numbers; `ploke::topologize` builds a small Ulam partition and a Conley–Morse decomposition on embedded records; `kinesis::substructure` (built during this survey) searches symbolisations for held-out transfer of information with a two-part protocol. The missing pieces are general estimators (continuous CMI, nearest neighbours), the EDM family, causal discovery on records, and the nulls that keep each system's dynamics. Reconstruction should be owned by kinesis, whose subject is what a record identifies of a system; klimax and ploke should call it. That is a move of code between foundations and needs the author's agreement (CLAUDE.md §6.5).

##### Cited Findings

- Read this session: `foundations/klimax/psr/include/klimax/psr.hpp`; `foundations/ploke/topalg/include/ploke/topalg/topological_algebra.hpp`; `foundations/ploke/topologize/include/ploke/topologize/topologize.hpp`; `foundations/kinesis/substructure/README.md` and `api/cpp/science/substructure.hpp` (present); the READMEs of kinesis's `induction`, `analysis`, `transitions` and `coupling`; tyche's `probability/information.hpp`, `time_series/var.hpp` and `time_series/spectral.hpp`. No estimator of continuous mutual information, nearest-neighbour index, S-map, PCMCI or twin surrogate was found in any foundation.

##### Inferences

| What exists (path) | What is missing | Priority | Where it belongs |
|---|---|---|---|
| `klimax/psr/include/klimax/psr.hpp`: `takens_embed`, `multivariate_takens_embed`, `select_lag_ami`, `select_dim_cao_fnn`; `ploke/topalg/.../topological_algebra.hpp`: `takens_embed` | one embedding for the infrastructure; dimension and lag chosen by held-out simplex skill; non-uniform embedding; Theiler exclusion as a parameter | first | kinesis (a reconstruction module), called by klimax and ploke |
| none | an exact $k$-d tree with exclusion windows; approximate neighbours later | first | calx or morphe |
| `tyche/probability/information.hpp`: entropy, relative entropy, coarsening | KSG mutual information, Frenzel–Pompe CMI, ordinal estimators, local permutation CI test | first | tyche |
| `klimax::psr::compute_ccm_pair`, `compute_ccm_matrix` (fixed $E=3$, $\tau=1$, fixed thresholds, no lag scan, no null) | CCM with per-target embedding, lag profile, surrogate nulls, three-valued verdict; partial cross mapping | second | kinesis |
| none | simplex and S-map (regularised), Jacobian fields with their chart and invariance class, multiview, dewdrop pooling | first | kinesis `induction` |
| `peira` d-separation, adjustment sets; `tyche/time_series/var.hpp` (no Granger test) | Granger test on a VAR; PCMCI condition selection and MCI; PCMCI+ and LPCMCI later | second | peira, with CI tests in tyche |
| `klimax` multivariate IAAFT, block time-reversed; `tyche/time_series/spectral.hpp` phase and red-noise surrogates; `kinesis::substructure` circular and seasonal shifts inside its confirmation | twin surrogates; shift nulls as a shared function; IAAFT moved to tyche | second | tyche |
| `ploke::topologize::build_ulam_partition` (at most 16 cells per axis); `kinesis` `analysis` transfer operator on declared systems | Ulam and Markov-state models on records with held-out (VAMP-type) scores; generating partitions estimated | third | kinesis |
| `ploke::topalg::conley_morse_decomposition` | outer approximations with a declared error, so decompositions from data say what is rigorous | third | ploke |
| `kinesis::substructure` (four families, agglomerative path, held-out gain, circular and seasonal nulls, Holm, three verdicts) | joint sources (synergy), conditions found by search, continuous-state estimator, null run of the whole search, power-conditioned *not detected*, pooling across sites, topological and event families | second | kinesis |
| none | event-series metrics (Victor–Purpura, van Rossum), ISI embedding, Hawkes processes and point-process Granger tests | third | kinesis (events) and tyche (Hawkes) |
| `tyche` online FDR, Thresholdout; `heuresis` ask–tell; `archeion` sealed journal; the needs domain's three-part protocol | a validation stage for coupling searches reusing the needs protocol | second | the API's composition |

- `klimax` writes its own FFT, linear solver and random numbers instead of calx's, against the principle of reuse (CLAUDE.md §2.1) (read this session).

##### Gaps

- No benchmark records with known coupling are held in any `tests/fixtures/` of the infrastructure.

### 19. Test Cases and Small Records

##### Takeaway

A coupling method should be held to systems whose coupling is known, at record lengths typical of nature, before any natural record.

##### Cited Findings

- **Small open records** (each to be fetched by the data library with its licence and recorded): Veilleux's *Didinium*–*Paramecium* series [Veilleux 1979, J. Anim. Ecol. 48:787 ff. [V]](https://doi.org/10.2307/4195); Nicholson's blowflies [Nicholson 1954 [M]], analysed by [Gurney, Blythe and Nisbet 1980, Nature 287:17–21 [V]](https://doi.org/10.1038/287017a0); the lynx and hare fur returns [Elton and Nicholson 1942, J. Anim. Ecol. 11:215 ff. [V]](https://doi.org/10.2307/1358); *Tribolium* chaos [Costantino et al. 1997, Science 275:389–391 [V]](https://doi.org/10.1126/science.275.5298.389); rotifer–algae chemostats [Fussmann et al. 2000, Science 290:1358–1360 [V]](https://doi.org/10.1126/science.290.5495.1358) and [Becks et al. 2005, Nature 435:1226–1229 [V]](https://doi.org/10.1038/nature03627); a 10-year plankton predator–prey experiment [Blasius et al. 2020, Nature 577:226–230 [V]](https://doi.org/10.1038/s41586-019-1857-0); the Baltic mesocosm (Benincà et al. 2008); the Maizuru fish community (Ushio et al. 2018); the Vostok temperature and CO₂ record (van Nes et al. 2015; Ye et al. 2015); FLUXNET towers (Krich et al. 2020); ENSO indices with regional rainfall.

##### Inferences

- **Systems with known coupling** (derived here, from the cited sources): two coupled logistic maps with unidirectional or bidirectional coupling and a strength that passes through generalised synchrony (Sugihara et al. 2012; Ye et al. 2015); a chain of three or four logistic maps for indirect links and cross-map lags (Ye et al. 2015); Lorenz driving Lorenz or Rössler through one variable (Pecora and Carroll 1990), with exact conditional exponents already in `kinesis::coupling`'s checks; two independent oscillators sharing a seasonal forcing, the negative control (Cobey and Baskerville 2016; `kinesis::substructure`'s §3.5); a common driver of two children; XOR synergy (§6); Lorenz-96 rings of varying size [M]; linear VAR processes with known graphs, contemporaneous links, latent confounders, aggregation and subsampling (Runge et al. 2019, Nat. Commun.); the CauseMe problems with hidden truth.
- **Process models from Parts 1–5** give couplings known by construction at the scales of nature: a forest gap model driven by a weather generator, a nutrient–phytoplankton–zooplankton model forced by mixing, a soil carbon model driven by temperature and moisture. Records from them, subsampled to annual or monthly steps and observed with error, are the fairest test of what a natural record of that length can identify.

##### Gaps

- Natural records with independently known coupling are almost non-existent; experiments (chemostats, mesocosms) are the closest, and they are short.

### 20. Insufficiency in the Field

##### Takeaway

The field can say whether a record shows nonlinearity and coarse, predictive coupling; it cannot yet say, with finite-sample guarantees, which direct, signed couplings a short natural record identifies.

##### Cited Findings

- The findings are those of §§1–16, cited there.

##### Inferences

- **No finite-sample theory.** Convergence of cross mapping, KSG bias under dependence, the power of PCMCI-type tests and the selection inflation of searches over symbolisations have no finite-sample guarantees at the lengths of ecological records (§§4, 5, 10, 13).
- **Stochastic forcing undermines the chart.** Embedding under stochastic forcing depends on the realisation (Stark et al. 2003), yet pooled and multispatial methods assume one attractor across sites (§1, §16).
- **Nulls test narrow hypotheses.** No surrogate keeps nonstationarity and each system's dynamics while destroying only coupling; seasonal nulls have a floor fixed by the number of seasons (§12).
- **Pairwise methods dominate.** Synergistic couplings are invisible to them, and PID has no agreed measure (§6).
- **Held-out control is rare.** Information-bottleneck, causal-state and causal-discovery methods choose structures in-sample; the Markov-state-model community's adoption of cross-validated variational scores (McGibbon and Pande 2015) has not reached coupling detection (§§8, 9).
- **Chart-relativity is ignored in interpretation.** S-map Jacobian entries in delay coordinates are routinely read as interaction strengths, though only fixed-point eigenvalues, Lyapunov spectra and, for monotone coordinate changes, signs are invariant (§3, §17).
- **Mixed records.** Event, irregular and mixed-frequency records beside continuous series lack unified methods (§§2, 7).
- **Benchmarks are synthetic.** CauseMe and model systems are the standard; natural benchmarks with known coupling are few and short (§19).

##### Gaps

- Each item above is a gap of the field; the infrastructure's own gaps are in §18.
