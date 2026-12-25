# The Science Infrastructures: the C++ of the foundations and the domains, in their order
# (docs/mathematics.md §10; ADR 0035).
#
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build -j
#   ctest --test-dir build --output-on-failure
#
# Each library is also a CMake project of its own; the runner of the checks
# (development/tools/run-tests.mjs) builds each one separately.

cmake_minimum_required(VERSION 3.20)
project(the_science_infrastructures LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SCIENCE_CHECKS "Build the checks of every library" ON)
set(CALX_CHECKS ${SCIENCE_CHECKS})
set(MORPHE_CHECKS ${SCIENCE_CHECKS})
set(PHYSIS_CHECKS ${SCIENCE_CHECKS})
set(TYCHE_CHECKS ${SCIENCE_CHECKS})
set(PEIRA_CHECKS ${SCIENCE_CHECKS})
set(NOMOS_CHECKS ${SCIENCE_CHECKS})
set(EIKON_CHECKS ${SCIENCE_CHECKS})
set(HEURESIS_CHECKS ${SCIENCE_CHECKS})
set(SYNTAXIS_CHECKS ${SCIENCE_CHECKS})
set(KATEGORIA_CHECKS ${SCIENCE_CHECKS})
set(KINESIS_CHECKS ${SCIENCE_CHECKS})
set(APODEIXIS_CHECKS ${SCIENCE_CHECKS})
set(TEKMERION_CHECKS ${SCIENCE_CHECKS})
set(ARCHEION_CHECKS ${SCIENCE_CHECKS})
set(PHAINEIN_CHECKS ${SCIENCE_CHECKS})
set(PLOKE_CHECKS ${SCIENCE_CHECKS})
set(KLIMAX_CHECKS ${SCIENCE_CHECKS})
set(LAW_CHECKS ${SCIENCE_CHECKS})
set(LEGISLATION_CHECKS ${SCIENCE_CHECKS})
set(NEUROSCIENCE_CHECKS ${SCIENCE_CHECKS})
set(METROLOGY_CHECKS ${SCIENCE_CHECKS})
set(GEODESY_CHECKS ${SCIENCE_CHECKS})
set(GEOGRAPHY_CHECKS ${SCIENCE_CHECKS})
set(MOLECULAR_SCIENCE_CHECKS ${SCIENCE_CHECKS})
set(CHEMISTRY_CHECKS ${SCIENCE_CHECKS})
set(ASTROCHEMISTRY_CHECKS ${SCIENCE_CHECKS})
set(ASTRONOMY_CHECKS ${SCIENCE_CHECKS})
set(GEOPHYSICS_CHECKS ${SCIENCE_CHECKS})
set(METEOROLOGY_CHECKS ${SCIENCE_CHECKS})
foreach(module CLIMATE ECOLOGY OCEANOGRAPHY TIDES SOCIAL_PROVISION HYDROLOGY AIR_QUALITY CIVIL_ENGINEERING RISK_MANAGEMENT URBAN_RISK_MANAGEMENT DISASTER_RISK CLIMATE_RISK)
  set(${module}_CHECKS ${SCIENCE_CHECKS})
endforeach()
set(NAVIGATION_CHECKS ${SCIENCE_CHECKS})
set(HISTORY_CHECKS ${SCIENCE_CHECKS})
set(GENOMICS_CHECKS ${SCIENCE_CHECKS})
set(CELL_BIOLOGY_CHECKS ${SCIENCE_CHECKS})
set(MICROBIOLOGY_CHECKS ${SCIENCE_CHECKS})
set(PHYSIOLOGY_CHECKS ${SCIENCE_CHECKS})
set(AIR_SEA_CHECKS ${SCIENCE_CHECKS})
set(MUSICOLOGY_CHECKS ${SCIENCE_CHECKS})
set(PHILOSOPHY_CHECKS ${SCIENCE_CHECKS})
set(EVOLUTION_CHECKS ${SCIENCE_CHECKS})
set(DEVELOPMENTAL_BIOLOGY_CHECKS ${SCIENCE_CHECKS})
set(ECONOMICS_CHECKS ${SCIENCE_CHECKS})
set(INDUSTRIAL_ECOLOGY_CHECKS ${SCIENCE_CHECKS})
set(DEMOGRAPHY_CHECKS ${SCIENCE_CHECKS})
set(MARKETS_CHECKS ${SCIENCE_CHECKS})
set(LINGUISTICS_CHECKS ${SCIENCE_CHECKS})
set(POLICY_CHECKS ${SCIENCE_CHECKS})
set(PLANETARY_SCIENCE_CHECKS ${SCIENCE_CHECKS})
set(URBAN_SCIENCE_CHECKS ${SCIENCE_CHECKS})
set(ARCHITECTURE_CHECKS ${SCIENCE_CHECKS})
set(ANATOMY_CHECKS ${SCIENCE_CHECKS})
set(MEDICAL_IMAGING_CHECKS ${SCIENCE_CHECKS})
set(PHYSICAL_COMPUTING_CHECKS ${SCIENCE_CHECKS})
set(COMPUTER_ENGINEERING_CHECKS ${SCIENCE_CHECKS})
set(NEUROMORPHIC_COMPUTING_CHECKS ${SCIENCE_CHECKS})
set(OPTIMIZATION_CHECKS ${SCIENCE_CHECKS})
if(SCIENCE_CHECKS)
  enable_testing()
endif()

# The foundations: calx and morphe stand alone; physis uses both; tyche (inference) uses the three,
# peira (designs and the mechanisms of observation) uses the four (ADR 0082); nomos (the methods of the social
# sciences) uses tyche (ADR 0048); eikon (images) uses calx, morphe and physis (ADR 0070); heuresis (search) uses
# calx, morphe, physis and tyche (ADR 0073); syntaxis (grammars of geometry and topology) uses calx, morphe and physis
# (ADR 0083).
add_subdirectory(foundations/calx)
add_subdirectory(foundations/morphe)
add_subdirectory(foundations/physis)
add_subdirectory(foundations/tyche)
add_subdirectory(foundations/peira)
add_subdirectory(foundations/nomos)
add_subdirectory(foundations/eikon)
add_subdirectory(foundations/heuresis)
add_subdirectory(foundations/syntaxis)
# kategoria (categories computed with, claims answered with evidence) uses morphe, and calx for its checks (ADR 0100).
add_subdirectory(foundations/kategoria)
# kinesis (dynamical systems declared, run and recovered from records) uses calx, morphe, physis and tyche (ADR 0103).
add_subdirectory(foundations/kinesis)
# apodeixis (logic, verification, derivation under interpretation) uses morphe and calx; tekmerion (evidence and its
# interpretation) uses apodeixis, peira, nomos, tyche, physis, morphe and calx (ADR 0112, ADR 0116).
add_subdirectory(foundations/apodeixis)
add_subdirectory(foundations/tekmerion)
# archeion (archives: fixity, arrangement, provenance, custody, retention, access) uses apodeixis, morphe and calx (ADR 0113).
add_subdirectory(foundations/archeion)
# phainein (GR manifestational intermediate representation, representation-theory layer, optional adapters/compilers,
# model-free system markers, and generativity reconstruction / value-attractor oracle tomography) uses calx, morphe,
# physis, tyche, syntaxis, apodeixis and archeion (ADR 0188).
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/foundations/phainein/CMakeLists.txt)
  add_subdirectory(foundations/phainein)
endif()
# ploke (topological algebra, operator-algebraic dynamics, topologizing dynamical systems, and dynamical triangulation)
# uses calx, morphe, physis, tyche, kinesis and phainein (ADR 0191).
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/foundations/ploke/CMakeLists.txt)
  add_subdirectory(foundations/ploke)
endif()
# klimax (multi-scale renormalization group, smooth-manifold relational equilibration, graded symbolic Fock spaces,
# coupled dual-layer/reflexive norm dynamics, and empirical norm induction) uses calx (ADR 0193).
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/foundations/klimax/CMakeLists.txt)
  add_subdirectory(foundations/klimax)
endif()
# zetesis (case-oriented inquiry: sets of cases, QCA, the coding of qualitative data, concepts, case selection, process
# tracing) uses apodeixis, tekmerion, nomos, tyche, morphe and through them peira, physis and calx (ADR 0117).
add_subdirectory(foundations/zetesis)
# symploke (linked data: RDF's terms and documents, a store, SPARQL's core, entailment, SHACL, isomorphism) uses morphe,
# apodeixis and calx (ADR 0118).
add_subdirectory(foundations/symploke)
# kybernesis (steering a system known through evidence: the architecture of the loop declared as data and verified, methods
# admitted to its blocks, the loop run) uses kategoria, tekmerion, tyche, apodeixis and morphe, and through them peira, nomos,
# heuresis, kinesis, physis and calx (ADR 0130).
add_subdirectory(foundations/kybernesis)
# thesmos (institutions computed with: acts of declared force, mandates whose chains only narrow, commitments, constitutions as
# data admitted by form, units of count, the chronicle and its fold, the facets of a norm) uses archeion, symploke, morphe,
# apodeixis, calx, and kategoria in its checks (ADR 0167). Until its repository is published a clone may lack it.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/foundations/thesmos/CMakeLists.txt)
  add_subdirectory(foundations/thesmos)
endif()
# hermeneia (space-agnostic semantic spaces, contextual syntax-tree meta-reasoning, auditable interpretation packages,
# and Lean 4 verification bridge) uses calx, morphe, kategoria, apodeixis and archeion (ADR 0185).
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/foundations/hermeneia/CMakeLists.txt)
  add_subdirectory(foundations/hermeneia)
endif()

# The domains with C++, in the order of the domains.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/domains/neuroscience/CMakeLists.txt)
  add_subdirectory(domains/neuroscience)
endif()
add_subdirectory(domains/metrology)
add_subdirectory(domains/history)
add_subdirectory(domains/economics)
add_subdirectory(domains/industrial-ecology)
add_subdirectory(domains/robotics)
add_subdirectory(domains/architecture)
add_subdirectory(domains/anatomy)
add_subdirectory(domains/medical-imaging)
add_subdirectory(domains/physical-computing)
add_subdirectory(domains/demography)
add_subdirectory(domains/markets)
# sociology (ADR 0104): time and relations; social provision (ADR 0105), a bridge over economics, markets, demography and sociology.
# musicology and philosophy (ADR 0111): pitch and tuning; arguments and their maps. Each on calx and morphe alone.
add_subdirectory(domains/musicology)
add_subdirectory(domains/philosophy)
# law (ADR 0113): facts and their registers, proof, sources, norms and exhibits, on apodeixis, tekmerion, archeion and kategoria.
add_subdirectory(domains/law)
# policy (ADR 0114): evidence-based policy making, on tekmerion, peira, nomos, tyche and apodeixis.
add_subdirectory(domains/policy)
# diplomacy (ADR 0132): multilateral relations among parties of every kind, a bridge over law and policy, on kybernesis, archeion,
# nomos, tyche, apodeixis and morphe.
add_subdirectory(domains/diplomacy)
# legislation (ADR 0185): multilingual treaty interpretation (UNCLOS/VCLT) and legislative drafting impact analysis,
# a height-1 bridge over law and policy on hermeneia, kategoria, apodeixis and archeion.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/domains/legislation/CMakeLists.txt)
  add_subdirectory(domains/legislation)
endif()
# needs (ADR 0125): the evolutionary exploration and validation of needs, on heuresis, tyche, peira, nomos, apodeixis and archeion.
add_subdirectory(domains/needs)
add_subdirectory(domains/sociology)
add_subdirectory(domains/social-provision)
# allocation (ADR 0136): who first, what and how much, and by what procedure, at height 1 on economics, with nomos, apodeixis and archeion.
add_subdirectory(domains/allocation)
# communities (ADR 0167): communities and their orders, with the society of human and AI communities as a subdomain, on thesmos.
if(TARGET thesmos::chronicle)
  add_subdirectory(domains/communities)
endif()
add_subdirectory(domains/urban-science)
add_subdirectory(domains/genomics)
# Molecular graphs, energies and trajectories, then bulk chemical observables.
add_subdirectory(domains/molecular-science)
add_subdirectory(domains/chemistry)
# linguistics (ADR 0215): language in place and relation, a generative relational corpus with declared languages, on calx, morphe,
# physis, tyche, peira, nomos, apodeixis, kategoria, archeion and symploke.
if(TARGET nomos::relational)
  add_subdirectory(domains/linguistics)
endif()
# computer-engineering (ADR 0216): machines described as data and simulated event by event with their energy, on calx, morphe and
# symploke; neuromorphic-computing, a bridge over neuroscience and computer-engineering, deploys spiking networks onto them.
add_subdirectory(domains/computer-engineering)
if(TARGET neuroscience::snn)
  add_subdirectory(domains/neuromorphic-computing)
endif()
add_subdirectory(domains/geodesy)
# optimization (ADR 0270): structured multi-objective optimization problems, event-scheduling subdomain (dual centered +
# event-distributed cost/proposal/pruning triad, EventSchedule, exact Pareto DP, open-system evolutionary GA), and
# travel-route sub-subdomain associated with geodesy & GIS SpaceTime (ADR 0079).
add_subdirectory(domains/optimization)
add_subdirectory(domains/geography)
add_subdirectory(domains/evolution)
# cell-biology (ADR 0061, ADR 0284): gene regulation, signalling, metabolic FBA + ADR 0279 bridge, membranes, cell cycle.
add_subdirectory(domains/cell-biology)
# microbiology (ADR 0061, ADR 0284): growth laws, Aitchison microbiome geometry & cross-feeding, phage-host & lambda switch, within-host infection.
add_subdirectory(domains/microbiology)
# physiology (ADR 0061, ADR 0070, ADR 0284): vascular hemodynamics on anatomy::vessels, respiration, homeostasis, C3 plant hydraulics.
add_subdirectory(domains/physiology)
# ecology (ADR 0101): taxonomy, biodiversity, populations, the forest and connectivity, on the foundations.
add_subdirectory(domains/ecology)
add_subdirectory(domains/developmental-biology)
add_subdirectory(domains/astronomy)
add_subdirectory(domains/astrochemistry)
foreach(domain geophysics meteorology oceanography)
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/domains/${domain}/CMakeLists.txt)
    add_subdirectory(domains/${domain})
  endif()
endforeach()
add_subdirectory(domains/tides)
# air-sea (ADR 0007, ADR 0284): COARE 3.5 bulk turbulent fluxes, Weiss/Wanninkhof CO2 gas exchange, finite-depth dispersion & JONSWAP waves.
add_subdirectory(domains/air-sea)
add_subdirectory(domains/navigation)
add_subdirectory(domains/planetary-science)
# climate (ADR 0135): the energy balance with its ice-albedo feedback and the overturning in two boxes, the first models of the
# domain with folds in nature, read in its checks by kinesis's detectors of critical transitions.
add_subdirectory(domains/climate)
# Water, monitoring and adaptation build on the same climate and risk targets.
foreach(domain hydrology air-quality civil-engineering risk-management urban-risk-management disaster-risk climate-risk)
  add_subdirectory(domains/${domain})
endforeach()
