# domains: The Sciences, One Library Each

*Status: draft.* The knowledge of the infrastructure, organised by subject ([ADR 0026](../development/decisions/0026-domains-as-libraries.md)).

## 1. Purpose

A domain holds one science's objects and their models: the planets and their ephemerides, the ocean column, the plates and their motion, the climates of the Earth. It is a library: pure, tested, and usable on its own.

The foundations below it hold laws and methods that name no object in nature; the applications and research above it are organised by purpose and draw on as many domains as they need. The test of placement is simple: content that names a thing in nature belongs to a domain.

## 2. The Order of the Domains

Let D be the set of domains, and let d → e mean that domain d may depend on domain e, as d's `module.json` declares. The reflexive and transitive closure ≤ of → is a partial order on D; the checker in [`development/tools/`](../development/tools/) verifies that → has no cycle, so that ≤ is antisymmetric.

- **A domain's library is its down-set.** ↓d = { e ∈ D : e ≤ d } is all that d needs, together with the foundations it declares; d builds and passes its tests with ↓d alone.
- **Every domain is integrative to some degree.** How integrative is its height: the length of the longest chain beneath it. Metrology has height 0; climate, with chains climate → meteorology → geodesy → metrology, has height 4.
- **A bridge is a domain with several fields beneath it.** Tides stand on astronomy, oceanography, geodesy and meteorology. "Bridge" is a label in `module.json`, not a separate kind of thing.
- **Works compose domains.** An application or a study uses a set S of domains, and so needs the order ideal ↓S = ⋃_{d∈S} ↓d. Two works may share domains freely: the domains are covered by the works, not partitioned among them.

```
height 0   metrology · neuroscience · history · genomics · economics · robotics · architecture · communities ·
           molecular-science · anatomy · physical-computing · demography · sociology · civil-engineering · musicology · philosophy · law · policy ·
           needs · risk-management · linguistics · computer-engineering · optimization
height 1   geodesy · evolution · chemistry · cell-biology · urban-science · medical-imaging · markets · industrial-ecology · diplomacy · allocation ·
           neuromorphic-computing
height 2   astronomy · geophysics · geography · oceanography · meteorology ·
           microbiology · physiology · developmental-biology · social-provision · urban-risk-management
height 3   astrochemistry · tides · navigation · air-sea · planetary-science · disaster-risk · hydrology · air-quality
height 4   climate                                                       (bridge)
height 5   ecology · climate-risk
```

*Remark.* A domain may live in a repository of its own and be attached here as a git submodule (the graduation rule of ADR 0026); neuroscience is the first ([ADR 0028](../development/decisions/0028-neuroscience-and-the-brain-atlas.md)). The order and the checks do not see the difference.

## 3. Index

The [environment and resilience survey](../docs/environment-and-resilience.md) connects observation, exposure, ecosystems, infrastructure and decisions across the domains below.

| Domain | Kind | Scope | May depend on | Status |
|---|---|---|---|---|
| [metrology](metrology/) | field | Time scales, reference frames, Earth orientation, `astronomical_constants` (exact IAU 2012/2015 nominals, WGS84/GRS80 ellipsoids, curvature & authalic radii) (ADR 0289) | — | draft |
| [neuroscience](neuroscience/) | field | The brain: reference spaces, parcellations and maps, the head and its electrodes; later surfaces, connectivity, neurons, signals (a submodule) | — | draft |
| [history](history/) | field | Records of histories by a codebook; chronology and calendars; the history complex, its topology and its signed ties as a ℤ₂ field, their spin foam computed exactly on physis; the history as a field theory (ADR 0041, 0042); and since ADR 0110 historical objects of every kind with their dependence: `objects` (kinds in an order, relations typed by kinds, emergences with premises in roles, every statement with its source, grade and standing) and `dependence` (cones, the frontier of problems, support, comparison cases, the four questions), their schema verified by kategoria | — | draft |
| [genomics](genomics/) | field | Genomes and their sequences: alphabets, formats and genetic codes; alignment as a semiring sum and its fast schedules; indexes and sketches; k-mers and assembly; mapping and variants; HMMs and annotation; multiple alignment; expression; simulation with its truth (ADR 0043) | — | draft |
| [economics](economics/) | field | Value carried between positions and through time: transfer networks, circulation, production, spacetime, places, growth, macro, trade, regimes, policy, labour, fiscal, capture, tourism, recovery, regional, ledger, selection, diversification, distribution, equilibrium, synthetic, commuting, adoption, cutoffs, and `prices` (Afriat WARP/GARP/CCEI, Cobb–Douglas Slutsky duality, Walras' Law; ADR 0291) | — | draft |
| [robotics](robotics/) | field | Systems that sense and act: vehicles on a sphere at two fidelities and the translation between them, following waypoints, surveys (a lawnmower, the least known place next), sensors' mounts and noise (ADR 0054) | — | draft |
| [architecture](architecture/) | field | Buildings: their form, plans and districts as cell complexes, the frontage at which a building meets its street, the rules that bound them, their environment (ADR 0060); a building as a person draws it, its rooms, its brief and its siting rule by rule (ADR 0095), what stands in its rooms (ADR 0096), and its shell: its roof, its faces, and the sun, the sky and the daylight at its glass (ADR 0097) | — | draft |
| [anatomy](anatomy/) | field | The structures of the body: frames (LPS, RAS), FMA parts & systems, BodyParts3D measures & sections, seed knowledge base (ADR 0066), vascular trees (ADR 0070), and `histology` (Delesse–Weibel stereology, Krogh tissue-cylinder radial $\mathrm{O}_2$ diffusion PDE, Weibel pulmonary barrier diffusing capacity) (ADR 0290) | — | draft |
| [physical-computing](physical-computing/) | field | Computation by the dynamics of matter: substrates held as computers, in fourteen families; tasks carried onto them by a pipeline after calx's and TVM's, each family's simulator its first backend; the cost of a verified result in energy and materials (ADR 0076) | — | draft |
| [demography](demography/) | field | Populations by age: life table, fertility, projection, health (ADR 0085), `mortality`, `decomposition`, `migration` (ADR 0287), and `households` (UN headship projection, OECD/sqrt equivalence subadditivity; ADR 0292) | — | draft |
| [sociology](sociology/) | field | Groups, institutions, networks and the organisation of everyday life: `time`, a day as a composition of activities in Aitchison's geometry, and `relations`, ties among people (ADR 0104) | — | draft |
| [civil-engineering](civil-engineering/) | field | Structures, hydraulics and transport as engineered systems: `water` (EPANET hydraulics, resilience, criticality; ADR 0107), overflow management, and `structures` (2D Direct Stiffness Method trusses, Clapeyron work–energy, Euler–Bernoulli beams & column buckling; ADR 0288) | — | draft |
| [risk-management](risk-management/) | field | Risk as the service a system may lose and how its loss is met: `criticality` (components under a hazard's scenarios, each failed and hardened: criticality, risk, Birnbaum's importance, RAW, RRW, Fussell–Vesely), `financing` (instruments as layers of a loss with declared costs, strategies compared, the cheapest tower, parametric cover and its basis risk) (ADR 0129) | — | draft |
| [musicology](musicology/) | field | Music: `pitch`, `tuning`, `rhythm`, `harmony` (Plomp–Levelt roughness, Tonnetz 2-complex & 5-limit comma holonomy, Tymoczko orbifold), `counterpoint` (Fux first-species & Artin braids), and `form` (section taxonomy, SSM, Foote novelty, entropy) (ADR 0111, ADR 0283, ADR 0292) | — | draft |
| [philosophy](philosophy/) | field | Knowledge, reasoning, values and aesthetics: `arguments` (IBIS maps on apodeixis), `values` (Bench-Capon VAF & objective/subjective acceptance), `aesthetics` (non-scalar Pareto frontiers, exact discrete Helmholtz–Hodge decomposition, quotient tower residue, cross-judge alignment), and `logic` (exact propositional satisfiability/entailment/MUS & ASPIC+ attack induction onto `apodeixis::argumentation`) (ADR 0111, ADR 0112, ADR 0283, ADR 0290) | — | draft |
| [law](law/) | field | Legal systems: `facts` (a fact's kind on five axes, in three registers), `proof`, `sources` (treaties, custom, ranking), `norms` (rules applied to facts through apodeixis), `exhibits` (holdings with custody offered as evidence), the schema of facts as categories (ADR 0113), `precedent` (Horty's reason model) and `proceedings` (a docket as a sealed journal under declared rules) (ADR 0115), `schemes` (a body of law stated clause by clause), `authority` (whose reading binds a forum) and `issues` (the plan of proof) (ADR 0121), `theories` (theories of the case in space and time) (ADR 0127), `doctrine` (theories of the law: readings and ratios judged by fit and justification, searched for and tested) (ADR 0133) | — | draft |
| [policy](policy/) | field | Evidence-based policy making: `change` (theories of change, the weakest link and the strongest path, gaps, support factors, Wright's rule), `evidence` (studies pooled by peira and graded by tekmerion), `transfer` (will it work here, and the effect to expect), `options` (a net present value normal in the effect, the value of knowing which is best), `adoption` (adopt, reject or study first) (ADR 0114), scenario discovery and robust appraisal | — | draft |
| [needs](needs/) | field | Needs, stated as gaps by Bradshaw's four standards and searched for by evolution: `groups` (tables of units, groups as conjunctions of conditions), `language` (statements of need in a grammar read by morphe), `evidence` (three parts of the data; the gap by design or binomial reading; stability; causal support on a declared graph; a simulation of seeking; rules by forward chaining; standing by argumentation), `search` (generators without a language model, operators, heuresis's evolution with every stage's strategy chosen, admission through a reusable holdout, confirmation in order by an online procedure, each test sealed) (ADR 0125) | — | draft |
| [linguistics](linguistics/) | field | Language in place and relation (ADR 0215, proposed): `core`, `materials`, `glossing`, `languages`, `corpus`, `protocols`, `landscape`, `vitality`, `shift`, `dynamics`, `linked`, and `phonetics` (Mel/Bark scales, uniform vocal-tract formants, Fant resonator, Vowel Space Area; ADR 0293) | — | draft |
| [computer-engineering](computer-engineering/) | field | Computing machines as data, simulated event by event with their energy (ADR 0216, proposed): `arithmetic` (fixed point bit-exact, held to morphe's rationals; the machine's own generators), `energy` (actions and power states priced by coefficients with intervals, grades and sources; the energy of a run with exact bounds and pushforwards), `interconnect` (meshes, XY routing, multicast trees, deadlock decided; routers at the level of transactions), `neuromorphic` (neuron programs; images and admission; the functional machine and the machine of transactions, agreeing spike for spike), `description` (`noetarium.machine/1`, `noetarium.energy-table/1`, reference-1); cycles, register transfer and calibration planned | — (calx, morphe, symploke) | draft |
| [optimization](optimization/) | field | Structured multi-objective optimization problem formulations (ADR 0270): core `problem` (objective orientation, Pareto dominance on heuresis, antichain checks, utopia-knee selection); subdomain `event-scheduling/` (context separation `StaticContext × RuntimeState → ExecutionContext`, dual centered + event-distributed `.define_cost` and `.define_proposal` control, non-monotone tag protection, `ExactParetoDPSolver`, `ExhaustiveTreeSolver`, and `OpenEvolutionaryScheduler` NSGA-II for dynamically expanding queues); sub-subdomain `event-scheduling/travel-route/` (multi-modal MOTSP with gateway catchments $\mathcal{G}(A)$, 24h regime horizon scanning, and the 7-attribute sufficient Pareto interface $\Phi(S)$) | — (calx, heuresis) | draft |
| [markets](markets/) | bridge | Markets for goods and services: buyers, offers and the kernel between them; demand, structure, trade areas, sizing, Huff space, market foam/valuation/money/procedure (ADR 0092, ADR 0099), and `competition` (HHI merger $\Delta\mathrm{HHI}$, Elzinga–Hogarty LIFO/LOFI, SSNIP Critical Loss, Farrell–Shapiro UPP, Cournot oligopoly; ADR 0293) | economics, demography | draft |
| [diplomacy](diplomacy/) | bridge | Multilateral relations among parties of every kind: `relations` (an undertaking as typed ties in time, each present, absent or not observed under declared designs; decisions with their authorities, evidence, those affected and venues; relational positions; its diagnostics, succession by morphe's blocks among them) and `partnerships` (commitments screened by declared criteria, their state as amended, contributions, a ledger of values compared as scales permit, each party's benefit as a dual verdict, the modes of failure) (ADR 0132); `rules`, `negotiation`, `events`, `mandates`, `reviews` and `institutions`, the affairs by which an undertaking changes (ADR 0134) | law, policy | draft |
| [communities](communities/) | field | Communities and their orders (ADR 0167): `presets` (six constitutions as data, the first league and its charter among them, each admitted by thesmos), `circulation` (gates, provision by need, a market in tokens, the mediation profile); the subdomain `human-ai/` for the society of human and AI communities: `lending` (an agent lent under a mandate; receiving capacity) and `jar` (circulation under scarcity, the user's hypothesis of dissolution put to a construction); since ADR 0173 presets of every order (twelve, an organisation, a foundation, a treaty organisation, the platform league and the completion among them), `registries` (listings verified against a community's own profile and a witnessed head, search across registries), `organisations` (a treaty organisation's accounts from its record) and `trajectories` (facts about conduct recognised, contribution over provenance, measures of power as declared mechanisms), `federation` and `claims` on the new acts. draft; on thesmos, with tekmerion, nomos and tyche |
| [allocation](allocation/) | field | What is allocated when there is not enough, to whom first, what and how much, and by what procedure: `rounds` (a round as declared stages applied in turn to what remains, each with its principle and source; what each receives with its reasons; who was reached first), `verdicts` (a round against its alternatives under declared principles at once: the undominated options, the pivots, the flips, what is at stake), `procedure` (its record in archeion's sealed journal, appeals heard for everyone, lotteries from committed seeds, the rules of procedural justice decided), `incidence` (capitalisation, re-spending and LM3, the return to generators, floor and ceiling, targeting), `evolution` (heterogeneous allocation searched by evolution: resources whose types kategoria verifies, heuresis's spaces and orders of grants, evaluators by tiers of evidence, the search sealed; ADR 0137), `evaluators` (economic evaluators of allocations whose order matters; ADR 0139); `seasons` planned (ADR 0136) | economics | draft |
| [neuromorphic-computing](neuromorphic-computing/) | bridge | Spiking networks deployed onto machines (ADR 0216, proposed): `networks` (a network as data, Brunel's network, its run in snn and the statistics of comparison), `deployment` (lowering with every rounding reported, partitioning by the connectivity metric, placement by quadratic assignment, XY multicast tables, admission, the squares L1 = L2 and L0 ≈ L1) | neuroscience, computer-engineering (calx, morphe, physis, symploke) | draft |
| [medical-imaging](medical-imaging/) | field | Images of the body and the structures reconstructed from them: DICOM series in the patient frame; the modalities' physics and forward models (CT, TOF-MRA); vessels reconstructed from one image and integrated across several, arteries told from veins (ADR 0070). Its methods on images are eikon's | anatomy | draft |
| [molecular-science](molecular-science/) | field | Graphs and syntax, molecular geometry, force fields and dynamics, electronic energies, sampling, thermochemistry, reaction mechanisms ([ADR 0257](../development/decisions/0257-molecular-motion-and-chemical-energies.md)), and `biopolymers` ($SE(3)$ backbone dihedrals, Ramachandran basins, Plaxco Contact Order, Zhang–Skolnick TM-score; ADR 0292) | — | draft |
| [geodesy](geodesy/) | field | The figure of the Earth, normal gravity, geodesics, projections, geoid, `rotation` (Euler, Chandler, LOD, lunisolar precession; ADR 0290), and `reference_systems` (7/14-parameter Helmert ITRF2020$\to$ITRF2014 & exact inverse; ADR 0291) | metrology | draft |
| [evolution](evolution/) | field | Phylogeny (distances, trees, likelihood, parsimony, the bootstrap, dating), population genetics (the coalescent, Wright–Fisher, diversity, linkage, structure), selection (dN/dS, McDonald–Kreitman) (ADR 0043) | genomics | draft |
| [chemistry](chemistry/) | field | Liquid–vapour equilibrium, solution speciation, solubility, electrochemical energies and diffusion currents | molecular-science | draft |
| [cell-biology](cell-biology/) | field | The cell as a system: `regulation`, `signalling`, `metabolism` (live ADR 0279 UTP $\to$ 5'-expansion bridge), `membranes` (Hodgkin–Huxley), `cycle` (Tyson–Novák), and `mechanics` (Marko–Siggia WLC, Euler filament buckling, Brownian-ratchet molecular motors) (ADR 0061, ADR 0284, ADR 0288) | genomics, molecular-science | draft |
| [urban-science](urban-science/) | bridge | Streets as open systems, after the user's Street Oceanography: holdings and terrain, its dominance order and the departure from mixing; the effective terrain in time from declared hours; rhythm on the calendars' lattice; response to forcing; the affinity and catalysis of uses; kinematic streets, person-time, transit and circulation; the classification of segments (ADR 0060); a city's buildings and streets as one network of volumes and interfaces, and its events as a 2-complex (ADR 0067); a street's section along its length, between the faces that stand on it (ADR 0098), urban heat, radiant exposure and shade | architecture | draft |
| [astronomy](astronomy/) | field | Ephemerides, astrometry, celestial and stellar dynamics, compact objects, gravitational waves, cosmology and [survey observables](astronomy/theory/methods-survey.md) | metrology, geodesy | draft |
| [geophysics](geophysics/) | field | The solid Earth: plate motion, earthquake mechanisms, structure, ground, WMM, and `gravity` (WGS84 Somigliana normal gravity, free-air/Bouguer reductions, Airy–Heiskanen crustal isostasy; ADR 0286) | geodesy | draft |
| [geography](geography/) | field | All branches: physical geography, cartography and GIS, remote sensing, human geography | geodesy | draft |
| [oceanography](oceanography/) | field | Physical, chemical and geological oceanography: `water`, `reef_heat`, `seawater` (UNESCO EOS-80, potential temperature, SOFAR sound speed), `biogeochemistry` (Roy–Mucci carbonate speciation, Revelle buffer, Martin pump; ADR 0286), and `seafloor` (Parsons–Sclater half-space $\sqrt{t}$ & cooling-plate subsidence; ADR 0290) | geodesy | draft |
| [meteorology](meteorology/) | field | Atmospheric science: U.S. Standard Atmosphere 1976 (`atmosphere`), `moist` thermodynamics & CAPE/CIN, `boundary_layer` Ekman spirals & Richardson stability, `radiation_budget` (Planck/Schwarzschild/$N$-layer/Myhre), and `chemistry` (Chapman $\mathrm{O}_3$, Leighton $\mathrm{NO}_x\text{--}\mathrm{O}_3$ PSS, JPL-19 $\mathrm{CH}_4\text{--}\mathrm{OH}$ lifetime) (ADR 0007, ADR 0285, ADR 0289, ADR 0291) | geodesy | draft |
| [microbiology](microbiology/) | field | Bacteria, archaea and viruses: `growth`, `genomes` (Heaps pangenome, Tettelin core decay, Jaccard/Sørensen, 95% ANI; ADR 0292), `communities` (Aitchison geometry, Hill diversity, cross-feeding), `phages` ($\lambda$ switch on `cell-biology`, CRISPR), `infection` (Nowak–May, Regoes MSW) (ADR 0061, ADR 0284) | genomics, evolution, cell-biology | draft |
| [physiology](physiology/) | field | Organisms as regulated systems: `circulation` (Fåhræus–Lindqvist, exact Poiseuille–Kirchhoff flow & Murray's Law directly on `anatomy::vessels`, Windkessel, PWV), `respiration` (alveolar, Hill/Adair Bohr shift, Fick, Henderson–Hasselbalch), `regulation` (Bergman IVGTT, baroreflex, Kleiber allometry), `plants` (Farquhar–Ball–Berry $C_3$ photosynthesis, SPAC hydraulics) (ADR 0061, ADR 0070, ADR 0284) | anatomy, cell-biology, neuroscience | draft |
| [industrial-ecology](industrial-ecology/) | field | A society's material and energy stocks and flows: dynamic stocks, MFA, LCA, EEIO, accounts, buildings (ADR 0106), `energy` (First-Law chains, Carnot, Gouy–Stodola exergy, furnace vs. heat-pump $\psi$; ADR 0288), and `circularity` (Ellen MacArthur MCI, geometric recycling retention, downcycling cascades; ADR 0289) | economics | draft |
| [social-provision](social-provision/) | bridge | How what sustains life reaches people: households (equivalence scales, unpaid work, time poverty) and care (need, supply, the gap, a change of need split exactly), outside markets as well as through them (ADR 0105) | economics, markets, demography, sociology | draft |
| [urban-risk-management](urban-risk-management/) | bridge | The risks of a city's systems: `lifelines` (roads as links of a system whose service is reaching care; every link's closure answered at once by the forest of shortest paths; criticality and risk; redundancy by link-disjoint paths), `response` (coverage by stations, backup coverage, where to add stations over a hazard's scenarios) (ADR 0129), water service during joint outages and repair scheduling | civil-engineering, risk-management, urban-science | draft |
| [developmental-biology](developmental-biology/) | field | How an organism forms: `patterning` (Gierer–Meinhardt Turing morphogenesis), `clocks` (Lewis delayed-autoinhibition segmentation clock), `fate` (Waddington bistable landscape on `cell-biology::regulation`), tissues, growth, deformation, bilateral symmetry, trajectory & outlines (ADR 0061, ADR 0286) | cell-biology | draft |
| [astrochemistry](astrochemistry/) | bridge | Molecular level populations, radiative transfer and microwave background illumination | molecular-science, astronomy | draft |
| [tides](tides/) | bridge | Harmonic tide prediction, current ellipses, skew surges and high-water exposure | astronomy, geodesy, oceanography, meteorology | draft |
| [navigation](navigation/) | bridge | Frames, SGP4/TEME orbits, attitude/air data (ADR 0049), orbital transfers & cislunar tours (ADR 0254), and `charts` (great-circle Haversine/slerp, Mercator Gudermannian isometric latitude, constant-bearing rhumb lines; ADR 0289) | astronomy, geodesy, geography | draft |
| [planetary-science](planetary-science/) | bridge | The planets and moons as worlds: magnetism, surfaces (ADR 0052), `interiors` (two-layer MoIF, core inversion, hydrostatics, Kelvin–Love $k_2$, Io tidal heating), and `atmospheres` (radiative equilibrium, Eddington two-stream gray greenhouse, scale height, Jeans escape; ADR 0287) | astronomy, geophysics, meteorology | draft |
| [disaster-risk](disaster-risk/) | field | What a natural hazard does to a city and getting its people to safety: `disruption`, `evacuation`, `vulnerability` (ADR 0129), and `warning` (Voight accelerating-creep failure law & Fukuzono inverse-velocity OLS early warning; ADR 0288) | urban-risk-management | draft |
| [hydrology](hydrology/) | bridge | Catchments, rivers, soil-water buckets, kinematic-wave channel routing, Carpenter's lake phosphorus folds, hydrological skill scores (NSE/KGE), stormwater retention and pollutant budgets, reservoir operations and shortage recovery | geography, meteorology | draft |
| [air-quality](air-quality/) | bridge | Atmospheric photostationary NOx-O3 and Chapman boxes, urban street-canyon chemistry-ventilation boxes (Damkohler regime on street geometry), credal health burden envelopes, monitoring networks and population exposure with spatial uncertainty | meteorology, urban-science, demography, industrial-ecology | draft |
| [air-sea](air-sea/) | bridge | Exchange of momentum, heat, water and gases at the sea surface (`fluxes`: COARE 3.5, Weiss/Wanninkhof $\mathrm{CO}_2$) and surface gravity waves (`waves`: exact finite-depth dispersion, JONSWAP/PM spectra, Stokes drift, Langmuir number) (ADR 0007, ADR 0284) | meteorology, oceanography | draft |
| [climate](climate/) | bridge | The coupled system (`coupled` on `air-sea::fluxes`), energy balance, overturning, two-layer, `variability` (Jin ENSO), `orbital_forcing` (Berger / 800-kyr Milankovitch), `cryosphere` (Nye parabolic & Vialov Glen-$n=3$ ice sheets, Stefan sea ice, eustatic SLE), climatic zones, folds, extremes, adjustment, drought, moisture and humid heat (ADR 0135, ADR 0285, ADR 0291) | meteorology, oceanography, geography, astronomy, air-sea | draft |
| [ecology](ecology/) | field | Taxonomy, diversity, populations, communities, forests, soils, habitat connectivity, ecosystem services, dynamic occupancy, physical accounts, conservation portfolios, `fisheries` (Schaefer MSY, Beverton–Holt & Ricker chaos), and `behaviour` (Charnov Marginal Value Theorem, Hawk–Dove ESS; ADR 0286) | geography, climate, evolution | draft |
| [climate-risk](climate-risk/) | bridge | Moving and compound hazards, design-life risk, annual and event losses, service interruptions and staged adaptation pathways (ADR 0129) | risk-management, climate | draft |

Future domains join the same order, each beside or above the domains it stands on. The root README lists all fifty-eight, with what each would stand on and its priority ([§4.4](../README.md#44-the-domains)), and the disciplines held as modules of them ([§4.5](../README.md#45-disciplines-held-as-modules)). Neuroscience, the first beyond the Earth and the sky, stands beside metrology; history, the first of the humanities, beside both ([ADR 0041](../development/decisions/0041-the-history-domain.md)); genomics, the first of the life sciences' molecular half, beside them, and evolution above it ([ADR 0043](../development/decisions/0043-the-genome-infrastructure.md)); robotics, the first of engineering, beside them on the foundations alone until mechanical and electrical engineering are founded ([ADR 0054](../development/decisions/0054-bodies-dynamics-and-knowledge.md)); urban science, streets as open systems, beside them on the foundations alone until it declares geography and economics ([ADR 0060](../development/decisions/0060-streets-as-open-systems.md)); and architecture, buildings, beside it, a domain of its own on which urban science will stand (ADR 0060 §2.8); and anatomy, the structures of the body, beside them on the foundations alone, founded for the Body Atlas ([ADR 0066](../development/decisions/0066-the-anatomy-domain-and-the-body-atlas.md)); and medical imaging above anatomy, its methods on images in the foundation eikon, founded for Fabrica ([ADR 0070](../development/decisions/0070-structures-reconstructed-from-images.md)); and physical computing, computation by the dynamics of matter, beside them on the foundations alone, planned at the user's request ([ADR 0076](../development/decisions/0076-physical-computing.md)). The rest of the domains of life were placed together, planned, at the user's request ([ADR 0061](../development/decisions/0061-the-domains-of-life.md)): molecular science beside genomics; cell biology above both; microbiology, physiology and developmental biology above cell biology; and ecology above evolution and climate, the highest in the order.

## 4. The Contract of a Domain

Each domain directory holds:

| Path | Content |
|---|---|
| `README.md` | Purpose, status, scope by module, dependencies, references and open questions |
| `module.json` | `name`; `kind` (`field` or `bridge`); `status`; `depends`, the domains it may use; `foundations`, the foundation libraries it may use |
| `js/` | Provisional JavaScript, until the C++ exists (ADR 0003, 0011). `js/index.js` is the public interface; nothing outside the domain imports anything else. |
| `tests/` | Its checks, run by `node domains/<name>/tests/run-tests.mjs`, with their reference values in `tests/fixtures/`, each with its source and retrieval date |
| `theory/` | Its notes (§5) |
| later | The C++: headers, sources and their tests, after [architecture §6](../docs/architecture.md) |

The rules:

- **Pure.** A domain has no network access, no instrument I/O, no user interface and no hidden global state, and reads only files whose paths it is given. Data reach it through `data/` and an application.
- **Through interfaces.** A domain imports another domain, or a foundation, only through its public interface, and only if its `module.json` declares it.
- **Tests stay within the down-set.** A domain's tests import what the domain may import, the shared harness (`development/tools/checks.mjs`) and Node's built-in modules. A check that needs two domains that do not stand on each other, or an application's code, belongs to that application.
- **Real data are optional.** Checks against the data library's products are skipped, and say so, when a product is missing.

All the rules are checked by `node development/tools/check-dependencies.mjs`, and all the checks run by `node development/tools/run-tests.mjs`.

## 5. Notes

A domain's notes are expositions, derivations and proofs, written to be understood. Notes on mathematics, numerics and general physics live in the foundation that implements them.

Notes are written in Markdown with LaTeX mathematics; the format is provisional. Each note begins with front matter:

```yaml
---
title: The Equilibrium Tide
status: draft              # planned | seed | draft | stable | deprecated
implemented-by:            # code that implements results from this note
  - domains/tides/js/potential.js
references: [Pugh2014]     # keys in docs/references.bib
---
```

When writing a note:

- state the hypotheses;
- separate definitions from results;
- number equations, so that code can cite them;
- follow the glossary.

## 6. Reference Models and Systems

Mature, open models and systems show how physics, data and observation are combined in practice.

- **Ocean:** the models MITgcm, MOM6, NEMO, ROMS, FESOM and Oceananigans.jl, and the ECCO state estimate.
- **Meteorology and the coupled system:** WRF, MPAS and ICON; the Earth-system models CESM and E3SM; the ERA5 reanalysis; and machine-learning weather models such as GraphCast and ECMWF's AIFS.
- **Geography:**
  - PROJ and GDAL (permissive licences), which may be linked;
  - QGIS and GRASS GIS (GPL), which we study but do not link.

We study these systems, reimplement their algorithms in this framework where useful, and validate against them.

- Reimplementing an algorithm is always allowed.
- Copying code requires a compatible licence.

See also the [idea on learning from ocean models](../development/ideas/2026-10-21-learning-from-ocean-models.md).
