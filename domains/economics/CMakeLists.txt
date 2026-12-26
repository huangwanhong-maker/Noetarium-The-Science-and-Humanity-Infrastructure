# The economics domain's C++: value carried between positions (transfer), its circulation and
# stocks (circulation), production as a circular flow (production), the spacetime complex of a
# record of transactions (spacetime), the faces a map gives a network of places (places), growth
# and the short run (growth, macro), and the partners and gravity of trade (trade).
# Header-only; each module a target economics::<module>.
#
# The domain uses morphe (complexes, the worldline construction), physis (cochains and the Hodge
# decomposition, the spherical Delaunay triangulation), calx (linear algebra, integrators and solvers,
# the report of its checks), tyche (regression) and nomos (measures of concentration and
# specialisation, Poisson regression with absorbed effects). Inside The
# Science Infrastructures they are the sibling foundations, added here when no larger project has
# added them.

cmake_minimum_required(VERSION 3.20)
project(economics LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(ECONOMICS_TOP_LEVEL ON)
else()
  set(ECONOMICS_TOP_LEVEL OFF)
endif()
option(ECONOMICS_CHECKS "Build the economics domain's checks" ${ECONOMICS_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_FOUNDATIONS ${CMAKE_CURRENT_SOURCE_DIR}/../../foundations)
if(NOT TARGET calx::verification)
  if(EXISTS ${SCIENCE_FOUNDATIONS}/calx/CMakeLists.txt)
    add_subdirectory(${SCIENCE_FOUNDATIONS}/calx ${CMAKE_CURRENT_BINARY_DIR}/calx)
  else()
    message(FATAL_ERROR "the economics domain needs calx, morphe and physis: build it inside Noetarium")
  endif()
endif()
if(NOT TARGET morphe::topology)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/morphe ${CMAKE_CURRENT_BINARY_DIR}/morphe)
endif()
if(NOT TARGET physis::discretisation)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/physis ${CMAKE_CURRENT_BINARY_DIR}/physis)
endif()
if(NOT TARGET tyche::regression)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/tyche ${CMAKE_CURRENT_BINARY_DIR}/tyche)
endif()
if(NOT TARGET peira::surveys)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/peira ${CMAKE_CURRENT_BINARY_DIR}/peira)
endif()
if(NOT TARGET nomos::measurement)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/nomos ${CMAKE_CURRENT_BINARY_DIR}/nomos)
endif()
if(NOT TARGET phainein::rosetta)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/phainein ${CMAKE_CURRENT_BINARY_DIR}/phainein)
endif()
if(NOT TARGET ploke::sheaf_gauge)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/ploke ${CMAKE_CURRENT_BINARY_DIR}/ploke)
endif()
if(NOT TARGET klimax::stochastic_thermo)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/klimax ${CMAKE_CURRENT_BINARY_DIR}/klimax)
endif()
if(NOT TARGET hermeneia::open_games)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/hermeneia ${CMAKE_CURRENT_BINARY_DIR}/hermeneia)
endif()

if(ECONOMICS_CHECKS)
  enable_testing()
endif()

# transfer: transfer networks, their holonomies, loop deficits, circuits, prices and retention.
add_library(economics_transfer INTERFACE)
add_library(economics::transfer ALIAS economics_transfer)
target_include_directories(economics_transfer INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/transfer/include)
target_compile_features(economics_transfer INTERFACE cxx_std_20)
target_link_libraries(economics_transfer INTERFACE physis::discretisation morphe::topology morphe::combinatorics)

# circulation: the Hodge decomposition of flows, the pairing of flows and transports, balances by
# kind, and stocks under a stochastic rule.
add_library(economics_circulation INTERFACE)
add_library(economics::circulation ALIAS economics_circulation)
target_include_directories(economics_circulation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/circulation/include)
target_link_libraries(economics_circulation INTERFACE economics::transfer calx::linalg)

# production: input-output tables, the Leontief model and its dual, the circulation of deliveries.
add_library(economics_production INTERFACE)
add_library(economics::production ALIAS economics_production)
target_include_directories(economics_production INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/production/include)
target_link_libraries(economics_production INTERFACE economics::circulation calx::linalg)

# spacetime: the spacetime complex of a record of transactions (morphe's worldline complex), its
# transports, curvature and reach.
add_library(economics_spacetime INTERFACE)
add_library(economics::spacetime ALIAS economics_spacetime)
target_include_directories(economics_spacetime INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/spacetime/include)
target_link_libraries(economics_spacetime INTERFACE economics::transfer morphe::topology)

# places: places on the sphere, and the faces their spherical Delaunay triangulation gives a network.
add_library(economics_places INTERFACE)
add_library(economics::places ALIAS economics_places)
target_include_directories(economics_places INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/places/include)
target_link_libraries(economics_places INTERFACE economics::transfer physis::computational_geometry)

# growth: the Solow–Swan model (Cobb–Douglas and CES), growth accounting and the perpetual inventory.
add_library(economics_growth INTERFACE)
add_library(economics::growth ALIAS economics_growth)
target_include_directories(economics_growth INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/growth/include)
target_link_libraries(economics_growth INTERFACE calx::integrators calx::solvers)

# macro: the IS–LM model of the short run, its multipliers and aggregate demand.
add_library(economics_macro INTERFACE)
add_library(economics::macro ALIAS economics_macro)
target_include_directories(economics_macro INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/macro/include)
target_compile_features(economics_macro INTERFACE cxx_std_20)

# trade: the partners of trade (concentration, intensity, two-way trade) and its gravity (PPML).
add_library(economics_trade INTERFACE)
add_library(economics::trade ALIAS economics_trade)
target_include_directories(economics_trade INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/trade/include)
target_link_libraries(economics_trade INTERFACE nomos::measurement nomos::econometrics tyche::regression physis::computational_geometry calx::linalg)

# regimes: the business cycle perceived from growth, a hidden Markov model fitted to many economies (ADR 0074).
add_library(economics_regimes INTERFACE)
add_library(economics::regimes ALIAS economics_regimes)
target_include_directories(economics_regimes INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/regimes/include)
target_link_libraries(economics_regimes INTERFACE tyche::processes)

# policy: decisions on the perceived regime, a policymaker's POMDP, a fund under a budget, a budget on support.
add_library(economics_policy INTERFACE)
add_library(economics::policy ALIAS economics_policy)
target_include_directories(economics_policy INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/policy/include)
target_link_libraries(economics_policy INTERFACE economics::regimes tyche::decision tyche::processes)

# labour: flows between employment, unemployment and inactivity, their steady state, spells, and which flow made a change (ADR 0104).
add_library(economics_labour INTERFACE)
add_library(economics::labour ALIAS economics_labour)
target_include_directories(economics_labour INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/labour/include)
target_link_libraries(economics_labour INTERFACE nomos::games calx::linalg)

# fiscal: a local or regional government's finances: accounts through a declared chart, ratios against declared thresholds, the
# years ahead with its loans, debt capacity, debt dynamics and their fan, capacity and effort (ADR 0145).
add_library(economics_fiscal INTERFACE)
add_library(economics::fiscal ALIAS economics_fiscal)
target_include_directories(economics_fiscal INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/fiscal/include)
target_compile_features(economics_fiscal INTERFACE cxx_std_20)
target_link_libraries(economics_fiscal INTERFACE calx::random)

# capture: land value capture and land readjustment: the uplift against a counterfactual, levies, development rights, tax increment,
# developer obligations, land readjustment and replotting, cost recovery and capture kept apart, double charges named (ADR 0146).
add_library(economics_capture INTERFACE)
add_library(economics::capture ALIAS economics_capture)
target_include_directories(economics_capture INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/capture/include)
target_compile_features(economics_capture INTERFACE cxx_std_20)
target_link_libraries(economics_capture INTERFACE calx::optimisation calx::linalg)

# tourism: what visitors' spending becomes through the domestic input-output table (direct and total value added, imported inputs,
# taxes, leakage), and what a levy on nights raises and who bears it under declared elasticities (ADR 0157).
add_library(economics_tourism INTERFACE)
add_library(economics::tourism ALIAS economics_tourism)
target_include_directories(economics_tourism INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/tourism/include)
target_compile_features(economics_tourism INTERFACE cxx_std_20)
target_link_libraries(economics_tourism INTERFACE economics::production calx::optimisation calx::solvers)

# recovery: indirect losses over a recovery by the static and dynamic inoperability input-output models, each sector's resilience from
# a declared recovery time, losses with the interdependencies and alone (ADR 0158).
add_library(economics_recovery INTERFACE)
add_library(economics::recovery ALIAS economics_recovery)
target_include_directories(economics_recovery INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/recovery/include)
target_compile_features(economics_recovery INTERFACE cxx_std_20)
target_link_libraries(economics_recovery INTERFACE economics::production calx::linalg)

# regional: a region's own input-output table from its country's by location quotients (SLQ, CILQ, FLQ, AFLQ), its purchases from
# the rest of the country, households' local shares (ADR 0159).
add_library(economics_regional INTERFACE)
add_library(economics::regional ALIAS economics_regional)
target_include_directories(economics_regional INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/regional/include)
target_compile_features(economics_regional INTERFACE cxx_std_20)
target_link_libraries(economics_regional INTERFACE economics::production calx::linalg)

# ledger: balance sheets and postings checked at every step, an economy of agents whose payments are posted, and what a run
# says about circulation: money followed from where it entered, the walk of money, velocity, circulation, concentration (ADR 0139).
add_library(economics_ledger INTERFACE)
add_library(economics::ledger ALIAS economics_ledger)
target_include_directories(economics_ledger INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/ledger/include)
target_link_libraries(economics_ledger INTERFACE economics::circulation nomos::agents nomos::measurement tyche::networks)

# selection: the decompositions of aggregate productivity growth among firms (Baily, Hulten and Campbell; Griliches and Regev; Foster,
# Haltiwanger and Krizan; Melitz and Polanec's dynamic Olley-Pakes; Price's equation over the survivors), each composed on tyche's census
# record (ADR 0165).
add_library(economics_selection INTERFACE)
add_library(economics::selection ALIAS economics_selection)
target_include_directories(economics_selection INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/selection/include)
target_compile_features(economics_selection INTERFACE cxx_std_20)
target_link_libraries(economics_selection INTERFACE tyche::census)

# diversification: the structure of regional economies and how it changed (shift-share, related and unrelated variety, relatedness and
# its test of entries, economic complexity), composed on nomos's structure (ADR 0166).
add_library(economics_diversification INTERFACE)
add_library(economics::diversification ALIAS economics_diversification)
target_include_directories(economics_diversification INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/diversification/include)
target_compile_features(economics_diversification INTERFACE cxx_std_20)
target_link_libraries(economics_diversification INTERFACE nomos::measurement tyche::testing)

# Person-weighted welfare, opportunity, changes and scenario risk from household surveys.
add_library(economics_distribution INTERFACE)
add_library(economics::distribution ALIAS economics_distribution)
target_include_directories(economics_distribution INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/distribution/include)
target_compile_features(economics_distribution INTERFACE cxx_std_20)
target_link_libraries(economics_distribution INTERFACE nomos::measurement nomos::games peira::surveys)

# Multi-sector trade counterfactuals, local incidence and physical pressure changes.
add_library(economics_equilibrium INTERFACE)
add_library(economics::equilibrium ALIAS economics_equilibrium)
target_include_directories(economics_equilibrium INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/equilibrium/include)
target_compile_features(economics_equilibrium INTERFACE cxx_std_20)
target_link_libraries(economics_equilibrium INTERFACE economics::production calx::solvers nomos::games)

# Common-date policy evaluation with balanced panels.
add_library(economics_synthetic INTERFACE)
add_library(economics::synthetic ALIAS economics_synthetic)
target_include_directories(economics_synthetic INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/synthetic/include)
target_compile_features(economics_synthetic INTERFACE cxx_std_20)
target_link_libraries(economics_synthetic INTERFACE calx::linalg calx::optimisation)

# Residence and workplace choice with labour and housing market clearing.
add_library(economics_commuting INTERFACE)
add_library(economics::commuting ALIAS economics_commuting)
target_include_directories(economics_commuting INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/commuting/include)
target_compile_features(economics_commuting INTERFACE cxx_std_20)
target_link_libraries(economics_commuting INTERFACE calx::linalg calx::solvers calx::quadrature)

# Heterogeneous policy timing, conditional comparisons and trend sensitivity.
add_library(economics_adoption INTERFACE)
add_library(economics::adoption ALIAS economics_adoption)
target_include_directories(economics_adoption INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/adoption/include)
target_compile_features(economics_adoption INTERFACE cxx_std_20)
target_link_libraries(economics_adoption INTERFACE tyche::regression calx::random calx::optimisation)

add_library(economics_cutoffs INTERFACE)
add_library(economics::cutoffs ALIAS economics_cutoffs)
target_include_directories(economics_cutoffs INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cutoffs/include)
target_compile_features(economics_cutoffs INTERFACE cxx_std_20)
target_link_libraries(economics_cutoffs INTERFACE peira::quasi calx::linalg calx::random tyche::probability)

# prices: Afriat revealed preference (WARP/GARP/CCEI), exact Cobb-Douglas duality & Slutsky matrix, Walras' Law (ADR 0291).
add_library(economics_prices INTERFACE)
add_library(economics::prices ALIAS economics_prices)
target_include_directories(economics_prices INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/prices/include)
target_compile_features(economics_prices INTERFACE cxx_std_20)

# nonabelian_gauge: GL^+(k, R) multi-commodity lattice gauge theory, Wilson loops, Hodge-Schnakenberg value circulation & Rosetta lift.
add_library(economics_nonabelian_gauge INTERFACE)
add_library(economics::nonabelian_gauge ALIAS economics_nonabelian_gauge)
target_include_directories(economics_nonabelian_gauge INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/nonabelian_gauge/include)
target_compile_features(economics_nonabelian_gauge INTERFACE cxx_std_20)
target_link_libraries(economics_nonabelian_gauge INTERFACE economics::circulation ploke::sheaf_gauge klimax::stochastic_thermo phainein::rosetta)

# generative_wealth: coupled Ginzburg-Landau scalar-gauge value economy, C-O survival firewall, embedded verifier & stratified R_wealth.
add_library(economics_generative_wealth INTERFACE)
add_library(economics::generative_wealth ALIAS economics_generative_wealth)
target_include_directories(economics_generative_wealth INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/generative_wealth/include)
target_compile_features(economics_generative_wealth INTERFACE cxx_std_20)
target_link_libraries(economics_generative_wealth INTERFACE phainein::field phainein::rosetta)

# multiscale_value: Input-Output Laplacian RG (IO-LRG), dual-place clearing ATF & generative surplus vs extractive rent.
add_library(economics_multiscale_value INTERFACE)
add_library(economics::multiscale_value ALIAS economics_multiscale_value)
target_include_directories(economics_multiscale_value INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/multiscale_value/include)
target_compile_features(economics_multiscale_value INTERFACE cxx_std_20)
target_link_libraries(economics_multiscale_value INTERFACE klimax::rg ploke::sheaf_gauge)

# power_mediation: power partial orders, value-mediation chokepoints, unweighed care-labor accounting & circulatory alignment.
add_library(economics_power_mediation INTERFACE)
add_library(economics::power_mediation ALIAS economics_power_mediation)
target_include_directories(economics_power_mediation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/power_mediation/include)
target_compile_features(economics_power_mediation INTERFACE cxx_std_20)

# optimal_transport_spatial: Sinkhorn spatial commuting & Kantorovich land-rent duality + compositional Open-Game supply chains.
add_library(economics_optimal_transport_spatial INTERFACE)
add_library(economics::optimal_transport_spatial ALIAS economics_optimal_transport_spatial)
target_include_directories(economics_optimal_transport_spatial INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/optimal_transport_spatial/include)
target_compile_features(economics_optimal_transport_spatial INTERFACE cxx_std_20)
target_link_libraries(economics_optimal_transport_spatial INTERFACE klimax::optimal_transport hermeneia::open_games)

# financial_curvature: Ollivier/Forman-Ricci systemic interbank curvature, soft-matter value vortices & Keldysh market FDT.
add_library(economics_financial_curvature INTERFACE)
add_library(economics::financial_curvature ALIAS economics_financial_curvature)
target_include_directories(economics_financial_curvature INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/financial_curvature/include)
target_compile_features(economics_financial_curvature INTERFACE cxx_std_20)
target_link_libraries(economics_financial_curvature INTERFACE ploke::discrete_ricci phainein::keldysh_gft)

# tropical_auctions: Baldwin-Klemperer product-mix tropical demand hypersurfaces, Walrasian clearing & EWL quantum cooperation.
add_library(economics_tropical_auctions INTERFACE)
add_library(economics::tropical_auctions ALIAS economics_tropical_auctions)
target_include_directories(economics_tropical_auctions INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/tropical_auctions/include)
target_compile_features(economics_tropical_auctions INTERFACE cxx_std_20)
target_link_libraries(economics_tropical_auctions INTERFACE ploke::tropical_geometry hermeneia::causal_quantum_games)

# metriplectic_macro: GENERIC macro-thermal business cycles, Port-Hamiltonian fiscal-monetary passivity & persistent correlation crashes.
add_library(economics_metriplectic_macro INTERFACE)
add_library(economics::metriplectic_macro ALIAS economics_metriplectic_macro)
target_include_directories(economics_metriplectic_macro INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/metriplectic_macro/include)
target_compile_features(economics_metriplectic_macro INTERFACE cxx_std_20)
target_link_libraries(economics_metriplectic_macro INTERFACE klimax::metriplectic_phs ploke::persistent_hodge)

# active_inference_markets: Amari information geometry, active-inference trading beliefs & operadic VCG allocation.
add_library(economics_active_inference_markets INTERFACE)
add_library(economics::active_inference_markets ALIAS economics_active_inference_markets)
target_include_directories(economics_active_inference_markets INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/active_inference_markets/include)
target_compile_features(economics_active_inference_markets INTERFACE cxx_std_20)
target_link_libraries(economics_active_inference_markets INTERFACE phainein::information_geometry hermeneia::operadic_social_choice)

# tensor_network_contagion: 1D Ising transfer-matrix credit contagion, MPS entanglement area laws & DARE macro-prudential LQR.
add_library(economics_tensor_network_contagion INTERFACE)
add_library(economics::tensor_network_contagion ALIAS economics_tensor_network_contagion)
target_include_directories(economics_tensor_network_contagion INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/tensor_network_contagion/include)
target_compile_features(economics_tensor_network_contagion INTERFACE cxx_std_20)
target_link_libraries(economics_tensor_network_contagion INTERFACE ploke::tensor_networks klimax::stochastic_control)

# symplectic_cycles: Symplectic Goodwin wage-employment cycles, macro cusp-catastrophe hysteresis & Wilson-Kadanoff scaling.
add_library(economics_symplectic_cycles INTERFACE)
add_library(economics::symplectic_cycles ALIAS economics_symplectic_cycles)
target_include_directories(economics_symplectic_cycles INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/symplectic_cycles/include)
target_compile_features(economics_symplectic_cycles INTERFACE cxx_std_20)
target_link_libraries(economics_symplectic_cycles INTERFACE ploke::symplectic_integrators klimax::nonlinear_rg_criticality)

# topos_institutions: Heyting-topos multi-jurisdiction regulatory logic, Lawvere-Tierney harmonization & institutional bisimulation.
add_library(economics_topos_institutions INTERFACE)
add_library(economics::topos_institutions ALIAS economics_topos_institutions)
target_include_directories(economics_topos_institutions INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/topos_institutions/include)
target_compile_features(economics_topos_institutions INTERFACE cxx_std_20)
target_link_libraries(economics_topos_institutions INTERFACE hermeneia::sheaf_logic_topos phainein::coalgebra_bisimulation)

# cybernetic_pricing: Compositional optic dynamic pricing, algorithmic collusion & capability fitness-complexity.
add_library(economics_cybernetic_pricing INTERFACE)
add_library(economics::cybernetic_pricing ALIAS economics_cybernetic_pricing)
target_include_directories(economics_cybernetic_pricing INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cybernetic_pricing/include)
target_compile_features(economics_cybernetic_pricing INTERFACE cxx_std_20)
target_link_libraries(economics_cybernetic_pricing INTERFACE hermeneia::categorical_cybernetics phainein::fitness_complexity)

# housekeeping_markets: Geometric excess-housekeeping payment thermodynamics, speed limits & interbank Dirac sync.
add_library(economics_housekeeping_markets INTERFACE)
add_library(economics::housekeeping_markets ALIAS economics_housekeeping_markets)
target_include_directories(economics_housekeeping_markets INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/housekeeping_markets/include)
target_compile_features(economics_housekeeping_markets INTERFACE cxx_std_20)
target_link_libraries(economics_housekeeping_markets INTERFACE klimax::geometric_excess_housekeeping ploke::topological_dirac_sync)

# aumann_sheaf_markets: Aumann common-knowledge no-trade agreement, sheaf H^0/H^1 consensus & Koopman EDMD.
add_library(economics_aumann_sheaf_markets INTERFACE)
add_library(economics::aumann_sheaf_markets ALIAS economics_aumann_sheaf_markets)
target_include_directories(economics_aumann_sheaf_markets INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/aumann_sheaf_markets/include)
target_compile_features(economics_aumann_sheaf_markets INTERFACE cxx_std_20)
target_link_libraries(economics_aumann_sheaf_markets INTERFACE hermeneia::sheaf_cohomology_games klimax::koopman_edmd)

# ramanujan_financial_expanders: Ihara graph zeta, Ramanujan optimal interbank expanders & Rissanen MDL.
add_library(economics_ramanujan_financial_expanders INTERFACE)
add_library(economics::ramanujan_financial_expanders ALIAS economics_ramanujan_financial_expanders)
target_include_directories(economics_ramanujan_financial_expanders INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/ramanujan_financial_expanders/include)
target_compile_features(economics_ramanujan_financial_expanders INTERFACE cxx_std_20)
target_link_libraries(economics_ramanujan_financial_expanders INTERFACE ploke::quantum_walks_spectral_zeta phainein::algorithmic_kolmogorov_mdl)

# signature_rmt_markets: Rough-path lead-lag market signatures, Marchenko-Pastur bulk & BBP systemic spikes.
add_library(economics_signature_rmt_markets INTERFACE)
add_library(economics::signature_rmt_markets ALIAS economics_signature_rmt_markets)
target_include_directories(economics_signature_rmt_markets INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/signature_rmt_markets/include)
target_compile_features(economics_signature_rmt_markets INTERFACE cxx_std_20)
target_link_libraries(economics_signature_rmt_markets INTERFACE ploke::rough_path_signatures phainein::free_probability_rmt)

# lorentzian_auctions: Lorentzian polynomial Gross-Substitutes auctions & Cole-Hopf order-book liquidity shocks.
add_library(economics_lorentzian_auctions INTERFACE)
add_library(economics::lorentzian_auctions ALIAS economics_lorentzian_auctions)
target_include_directories(economics_lorentzian_auctions INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/lorentzian_auctions/include)
target_compile_features(economics_lorentzian_auctions INTERFACE cxx_std_20)
target_link_libraries(economics_lorentzian_auctions INTERFACE hermeneia::lorentzian_matroids klimax::cole_hopf_kpz)

# non_hermitian_supply_chains: Hatano-Nelson asymmetric skin localization, PT-EP & Graph Schrodinger Bridge liquidity.
add_library(economics_non_hermitian_supply_chains INTERFACE)
add_library(economics::non_hermitian_supply_chains ALIAS economics_non_hermitian_supply_chains)
target_include_directories(economics_non_hermitian_supply_chains INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/non_hermitian_supply_chains/include)
target_compile_features(economics_non_hermitian_supply_chains INTERFACE cxx_std_20)
target_link_libraries(economics_non_hermitian_supply_chains INTERFACE ploke::non_hermitian_skin klimax::schrodinger_bridges)

# simplicial_systemic_contagion: Higher-order 2-simplex explosive crisis, Condorcet w_1 topology & GW vulnerability.
add_library(economics_simplicial_systemic_contagion INTERFACE)
add_library(economics::simplicial_systemic_contagion ALIAS economics_simplicial_systemic_contagion)
target_include_directories(economics_simplicial_systemic_contagion INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/simplicial_systemic_contagion/include)
target_compile_features(economics_simplicial_systemic_contagion INTERFACE cxx_std_20)
target_link_libraries(economics_simplicial_systemic_contagion INTERFACE hermeneia::nonorientable_simplicial ploke::gromov_hyperbolicity_gw)

# gift_generative_diplomacy: Huang Fading Test (g -> 0), commodification crowding-out hysteresis & anti-cloning firewall.
add_library(economics_gift_generative_diplomacy INTERFACE)
add_library(economics::gift_generative_diplomacy ALIAS economics_gift_generative_diplomacy)
target_include_directories(economics_gift_generative_diplomacy INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/gift_generative_diplomacy/include)
target_compile_features(economics_gift_generative_diplomacy INTERFACE cxx_std_20)
target_link_libraries(economics_gift_generative_diplomacy INTERFACE klimax::scaffolding_helix hermeneia::standing_judgment_poset)

# four_formalism_market_tomography: Boolean Mobius 2-simplex, 4-quadrature FX holonomy, rank-1 spectral probe & mod-210 ATF.
add_library(economics_four_formalism_market_tomography INTERFACE)
add_library(economics::four_formalism_market_tomography ALIAS economics_four_formalism_market_tomography)
target_include_directories(economics_four_formalism_market_tomography INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/four_formalism_market_tomography/include)
target_compile_features(economics_four_formalism_market_tomography INTERFACE cxx_std_20)
target_link_libraries(economics_four_formalism_market_tomography INTERFACE phainein::universality_tomography ploke::arithmetic_tensor_probes)

# crn_production_cycles: Feinberg deficiency-zero complex-balanced production, Schlogl autocatalysis & catalytic majorization.
add_library(economics_crn_production_cycles INTERFACE)
add_library(economics::crn_production_cycles ALIAS economics_crn_production_cycles)
target_include_directories(economics_crn_production_cycles INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/crn_production_cycles/include)
target_compile_features(economics_crn_production_cycles INTERFACE cxx_std_20)
target_link_libraries(economics_crn_production_cycles INTERFACE klimax::crn_deficiency_thermo phainein::catalytic_resource_petz)

# hodge_optimistic_markets: Candogan Potential-Harmonic game Hodge decomposition, symplectic/OGDA saddles & Bochner risk gaps.
add_library(economics_hodge_optimistic_markets INTERFACE)
add_library(economics::hodge_optimistic_markets ALIAS economics_hodge_optimistic_markets)
target_include_directories(economics_hodge_optimistic_markets INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/hodge_optimistic_markets/include)
target_compile_features(economics_hodge_optimistic_markets INTERFACE cxx_std_20)
target_link_libraries(economics_hodge_optimistic_markets INTERFACE hermeneia::game_hodge_optimistic ploke::yamabe_bochner_geometry)

# neutrality_clearing_deterrence: Dynamical neutrality stability, NESS dissipation floor, Leontief deterrence & Gramian asymmetry.
add_library(economics_neutrality_clearing_deterrence INTERFACE)
add_library(economics::neutrality_clearing_deterrence ALIAS economics_neutrality_clearing_deterrence)
target_include_directories(economics_neutrality_clearing_deterrence INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/neutrality_clearing_deterrence/include)
target_compile_features(economics_neutrality_clearing_deterrence INTERFACE cxx_std_20)
target_link_libraries(economics_neutrality_clearing_deterrence INTERFACE phainein::neutrality_dynamical_stability ploke::multilateral_clearing_operators)

# behavioral_credit_injustice: Compositional bilateral-credit deadlock, cycle clearing, procedural noncommutativity & escape T*.
add_library(economics_behavioral_credit_injustice INTERFACE)
add_library(economics::behavioral_credit_injustice ALIAS economics_behavioral_credit_injustice)
target_include_directories(economics_behavioral_credit_injustice INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/behavioral_credit_injustice/include)
target_compile_features(economics_behavioral_credit_injustice INTERFACE cxx_std_20)
target_link_libraries(economics_behavioral_credit_injustice INTERFACE hermeneia::behavioral_injustice_taxonomy ploke::multilateral_clearing_operators)

# hjbi_ambiguity_stabilization: Risk-sensitive HJBI macro-financial stabilization under Knightian ambiguity & Hopf-Cole liquidity control.
add_library(economics_hjbi_ambiguity_stabilization INTERFACE)
add_library(economics::hjbi_ambiguity_stabilization ALIAS economics_hjbi_ambiguity_stabilization)
target_include_directories(economics_hjbi_ambiguity_stabilization INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/hjbi_ambiguity_stabilization/include)
target_compile_features(economics_hjbi_ambiguity_stabilization INTERFACE cxx_std_20)
target_link_libraries(economics_hjbi_ambiguity_stabilization INTERFACE klimax::hjbi_stochastic_duality)

# bethe_trade_blocs: Kesten-Stigum trade-bloc detectability phase transitions & hub-robust Bethe-Hessian clustering.
add_library(economics_bethe_trade_blocs INTERFACE)
add_library(economics::bethe_trade_blocs ALIAS economics_bethe_trade_blocs)
target_include_directories(economics_bethe_trade_blocs INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/bethe_trade_blocs/include)
target_compile_features(economics_bethe_trade_blocs INTERFACE cxx_std_20)
target_link_libraries(economics_bethe_trade_blocs INTERFACE phainein::graphon_bethe_hessian)

# kikuchi_credit_loops: Exact Bethe-Peierls tree contagion vs Chertkov-Chernyak loop-series clearing cycles.
add_library(economics_kikuchi_credit_loops INTERFACE)
add_library(economics::kikuchi_credit_loops ALIAS economics_kikuchi_credit_loops)
target_include_directories(economics_kikuchi_credit_loops INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/kikuchi_credit_loops/include)
target_compile_features(economics_kikuchi_credit_loops INTERFACE cxx_std_20)
target_link_libraries(economics_kikuchi_credit_loops INTERFACE ploke::bethe_kikuchi_variational)

# myerson_land_auctions: Revenue equivalence, Bulow-Klemperer dominance & GCM Myerson ironing of developer bids.
add_library(economics_myerson_land_auctions INTERFACE)
add_library(economics::myerson_land_auctions ALIAS economics_myerson_land_auctions)
target_include_directories(economics_myerson_land_auctions INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/myerson_land_auctions/include)
target_compile_features(economics_myerson_land_auctions INTERFACE cxx_std_20)
target_link_libraries(economics_myerson_land_auctions INTERFACE hermeneia::myerson_ironing_duality)

# cvar_tail_coherence: Systemic banking VaR subadditivity failure vs Artzner-coherent Rockafellar-Uryasev CVaR.
add_library(economics_cvar_tail_coherence INTERFACE)
add_library(economics::cvar_tail_coherence ALIAS economics_cvar_tail_coherence)
target_include_directories(economics_cvar_tail_coherence INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cvar_tail_coherence/include)
target_compile_features(economics_cvar_tail_coherence INTERFACE cxx_std_20)
target_link_libraries(economics_cvar_tail_coherence INTERFACE phainein::coherent_cvar_duality)

# matching_lattice_markets: Knuth-Conway distributive stable-matching lattice & Rural Hospitals invariance.
add_library(economics_matching_lattice_markets INTERFACE)
add_library(economics::matching_lattice_markets ALIAS economics_matching_lattice_markets)
target_include_directories(economics_matching_lattice_markets INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/matching_lattice_markets/include)
target_compile_features(economics_matching_lattice_markets INTERFACE cxx_std_20)
target_link_libraries(economics_matching_lattice_markets INTERFACE hermeneia::stable_matching_lattice)

# financial_second_law_impact: Financial Second Law no-arbitrage price impact & Almgren-Chriss execution.
add_library(economics_financial_second_law_impact INTERFACE)
add_library(economics::financial_second_law_impact ALIAS economics_financial_second_law_impact)
target_include_directories(economics_financial_second_law_impact INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/financial_second_law_impact/include)
target_compile_features(economics_financial_second_law_impact INTERFACE cxx_std_20)
target_link_libraries(economics_financial_second_law_impact INTERFACE klimax::price_impact_second_law)

# bop_hypergraph_systemic_risk: Global BoP spectral stability margin & syndication hypergraph Laplacian.
add_library(economics_bop_hypergraph_systemic_risk INTERFACE)
add_library(economics::bop_hypergraph_systemic_risk ALIAS economics_bop_hypergraph_systemic_risk)
target_include_directories(economics_bop_hypergraph_systemic_risk INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/bop_hypergraph_systemic_risk/include)
target_compile_features(economics_bop_hypergraph_systemic_risk INTERFACE cxx_std_20)
target_link_libraries(economics_bop_hypergraph_systemic_risk INTERFACE phainein::hypergraph_spectral_stability)

# onsager_macro_reciprocity: Onsager-Casimir macroeconomic reciprocity & Prigogine min-EP.
add_library(economics_onsager_macro_reciprocity INTERFACE)
add_library(economics::onsager_macro_reciprocity ALIAS economics_onsager_macro_reciprocity)
target_include_directories(economics_onsager_macro_reciprocity INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/onsager_macro_reciprocity/include)
target_compile_features(economics_onsager_macro_reciprocity INTERFACE cxx_std_20)
target_link_libraries(economics_onsager_macro_reciprocity INTERFACE klimax::fluctuation_dissipation_onsager)

# martingale_pricing_ftap: Complete/incomplete asset pricing FTAP I & II & Doob optional stopping.
add_library(economics_martingale_pricing_ftap INTERFACE)
add_library(economics::martingale_pricing_ftap ALIAS economics_martingale_pricing_ftap)
target_include_directories(economics_martingale_pricing_ftap INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/martingale_pricing_ftap/include)
target_compile_features(economics_martingale_pricing_ftap INTERFACE cxx_std_20)
target_link_libraries(economics_martingale_pricing_ftap INTERFACE phainein::martingale_doob_optional)

# embodied_market_participation: P1-P4 embodied optimization participation vs external GA.
add_library(economics_embodied_market_participation INTERFACE)
add_library(economics::embodied_market_participation ALIAS economics_embodied_market_participation)
target_include_directories(economics_embodied_market_participation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/embodied_market_participation/include)
target_compile_features(economics_embodied_market_participation INTERFACE cxx_std_20)
target_link_libraries(economics_embodied_market_participation INTERFACE hermeneia::embodied_participation_interfaces)

# metapopulation_innovation_arenas: Metapopulation coupling window & kinetic SNR arenas.
add_library(economics_metapopulation_innovation_arenas INTERFACE)
add_library(economics::metapopulation_innovation_arenas ALIAS economics_metapopulation_innovation_arenas)
target_include_directories(economics_metapopulation_innovation_arenas INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/metapopulation_innovation_arenas/include)
target_compile_features(economics_metapopulation_innovation_arenas INTERFACE cxx_std_20)
target_link_libraries(economics_metapopulation_innovation_arenas INTERFACE phainein::metapopulation_coupling_window)

# ai_alignment_incentive_markets: Bergemann-Koh-Morris one-sided alignment mechanism design.
add_library(economics_ai_alignment_incentive_markets INTERFACE)
add_library(economics::ai_alignment_incentive_markets ALIAS economics_ai_alignment_incentive_markets)
target_include_directories(economics_ai_alignment_incentive_markets INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/ai_alignment_incentive_markets/include)
target_compile_features(economics_ai_alignment_incentive_markets INTERFACE cxx_std_20)
target_link_libraries(economics_ai_alignment_incentive_markets INTERFACE hermeneia::alignment_capability_mechanism)

# information_leakage_auctions: Hafner-Pycia-Zeng leakage-proof auctions.
add_library(economics_information_leakage_auctions INTERFACE)
add_library(economics::information_leakage_auctions ALIAS economics_information_leakage_auctions)
target_include_directories(economics_information_leakage_auctions INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/information_leakage_auctions/include)
target_compile_features(economics_information_leakage_auctions INTERFACE cxx_std_20)
target_link_libraries(economics_information_leakage_auctions INTERFACE phainein::leakage_proof_mechanisms)

# yard_sale_wealth_condensation: Bouchaud-Mezard / Boghosian wealth condensation & Pareto tails.
add_library(economics_yard_sale_wealth_condensation INTERFACE)
add_library(economics::yard_sale_wealth_condensation ALIAS economics_yard_sale_wealth_condensation)
target_include_directories(economics_yard_sale_wealth_condensation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/yard_sale_wealth_condensation/include)
target_compile_features(economics_yard_sale_wealth_condensation INTERFACE cxx_std_20)
target_link_libraries(economics_yard_sale_wealth_condensation INTERFACE klimax::nonequilibrium_wealth_condensation)

# fenchel_rockafellar_market_clearing: Categorical convex duality & Fenchel-Rockafellar clearing.
add_library(economics_fenchel_rockafellar_market_clearing INTERFACE)
add_library(economics::fenchel_rockafellar_market_clearing ALIAS economics_fenchel_rockafellar_market_clearing)
target_include_directories(economics_fenchel_rockafellar_market_clearing INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/fenchel_rockafellar_market_clearing/include)
target_compile_features(economics_fenchel_rockafellar_market_clearing INTERFACE cxx_std_20)
target_link_libraries(economics_fenchel_rockafellar_market_clearing INTERFACE hermeneia::categorical_convex_duality)

# robust_option_mot_bounds: Model-free Martingale Optimal Transport option bounds.
add_library(economics_robust_option_mot_bounds INTERFACE)
add_library(economics::robust_option_mot_bounds ALIAS economics_robust_option_mot_bounds)
target_include_directories(economics_robust_option_mot_bounds INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/robust_option_mot_bounds/include)
target_compile_features(economics_robust_option_mot_bounds INTERFACE cxx_std_20)
target_link_libraries(economics_robust_option_mot_bounds INTERFACE phainein::martingale_optimal_transport)

# information_design_stress_tests: Kamenica-Gentzkow Bayesian persuasion stress tests.
add_library(economics_information_design_stress_tests INTERFACE)
add_library(economics::information_design_stress_tests ALIAS economics_information_design_stress_tests)
target_include_directories(economics_information_design_stress_tests INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/information_design_stress_tests/include)
target_compile_features(economics_information_design_stress_tests INTERFACE cxx_std_20)
target_link_libraries(economics_information_design_stress_tests INTERFACE hermeneia::bayesian_persuasion_kamenica)

# tropical_bimatrix_nash_equilibria: Bimatrix LCP & Lemke-Howson odd index parity.
add_library(economics_tropical_bimatrix_nash_equilibria INTERFACE)
add_library(economics::tropical_bimatrix_nash_equilibria ALIAS economics_tropical_bimatrix_nash_equilibria)
target_include_directories(economics_tropical_bimatrix_nash_equilibria INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/tropical_bimatrix_nash_equilibria/include)
target_compile_features(economics_tropical_bimatrix_nash_equilibria INTERFACE cxx_std_20)
target_link_libraries(economics_tropical_bimatrix_nash_equilibria INTERFACE ploke::tropical_lcp_lemke)

# hamiltonian_ramsey_turnpike: Pontryagin symplectic saddle-path Ramsey turnpike.
add_library(economics_hamiltonian_ramsey_turnpike INTERFACE)
add_library(economics::hamiltonian_ramsey_turnpike ALIAS economics_hamiltonian_ramsey_turnpike)
target_include_directories(economics_hamiltonian_ramsey_turnpike INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/hamiltonian_ramsey_turnpike/include)
target_compile_features(economics_hamiltonian_ramsey_turnpike INTERFACE cxx_std_20)
target_link_libraries(economics_hamiltonian_ramsey_turnpike INTERFACE klimax::symplectic_pontryagin_control)

# rare_crisis_escape_rates: Freidlin-Wentzell quasipotential & Kramers escape.
add_library(economics_rare_crisis_escape_rates INTERFACE)
add_library(economics::rare_crisis_escape_rates ALIAS economics_rare_crisis_escape_rates)
target_include_directories(economics_rare_crisis_escape_rates INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/rare_crisis_escape_rates/include)
target_compile_features(economics_rare_crisis_escape_rates INTERFACE cxx_std_20)
target_link_libraries(economics_rare_crisis_escape_rates INTERFACE klimax::freidlin_wentzell_quasipotential)

# cramer_sanov_tail_risk: Cramer Legendre rate, Sanov KL & Chernoff tail bounds.
add_library(economics_cramer_sanov_tail_risk INTERFACE)
add_library(economics::cramer_sanov_tail_risk ALIAS economics_cramer_sanov_tail_risk)
target_include_directories(economics_cramer_sanov_tail_risk INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cramer_sanov_tail_risk/include)
target_compile_features(economics_cramer_sanov_tail_risk INTERFACE cxx_std_20)
target_link_libraries(economics_cramer_sanov_tail_risk INTERFACE phainein::large_deviations_cramer)

# fokker_planck_heterogeneous_agents: Scharfetter-Gummel HACT wealth Fokker-Planck PDE.
add_library(economics_fokker_planck_heterogeneous_agents INTERFACE)
add_library(economics::fokker_planck_heterogeneous_agents ALIAS economics_fokker_planck_heterogeneous_agents)
target_include_directories(economics_fokker_planck_heterogeneous_agents INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/fokker_planck_heterogeneous_agents/include)
target_compile_features(economics_fokker_planck_heterogeneous_agents INTERFACE cxx_std_20)
target_link_libraries(economics_fokker_planck_heterogeneous_agents INTERFACE klimax::fokker_planck_scharfetter)

# weighted_voting_governance_power: Shapley-Shubik & Banzhaf weighted governance power.
add_library(economics_weighted_voting_governance_power INTERFACE)
add_library(economics::weighted_voting_governance_power ALIAS economics_weighted_voting_governance_power)
target_include_directories(economics_weighted_voting_governance_power INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/weighted_voting_governance_power/include)
target_compile_features(economics_weighted_voting_governance_power INTERFACE cxx_std_20)
target_link_libraries(economics_weighted_voting_governance_power INTERFACE hermeneia::shapley_shubik_banzhaf_power)

# ergodicity_kelly_growth: Non-ergodic multiplicative gamble ruin & exact Kelly optimal leverage.
add_library(economics_ergodicity_kelly_growth INTERFACE)
add_library(economics::ergodicity_kelly_growth ALIAS economics_ergodicity_kelly_growth)
target_include_directories(economics_ergodicity_kelly_growth INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/ergodicity_kelly_growth/include)
target_compile_features(economics_ergodicity_kelly_growth INTERFACE cxx_std_20)
target_link_libraries(economics_ergodicity_kelly_growth INTERFACE klimax::ergodicity_time_average)

# linear_vs_optimal_contracts: Algorithmic limited-liability contract design & linear approximation gap.
add_library(economics_linear_vs_optimal_contracts INTERFACE)
add_library(economics::linear_vs_optimal_contracts ALIAS economics_linear_vs_optimal_contracts)
target_include_directories(economics_linear_vs_optimal_contracts INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/linear_vs_optimal_contracts/include)
target_compile_features(economics_linear_vs_optimal_contracts INTERFACE cxx_std_20)
target_link_libraries(economics_linear_vs_optimal_contracts INTERFACE hermeneia::algorithmic_contract_design)

# interbank_clearing_lattice: Eisenberg-Noe complete-lattice interbank clearing & contagion multiplier.
add_library(economics_interbank_clearing_lattice INTERFACE)
add_library(economics::interbank_clearing_lattice ALIAS economics_interbank_clearing_lattice)
target_include_directories(economics_interbank_clearing_lattice INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/interbank_clearing_lattice/include)
target_compile_features(economics_interbank_clearing_lattice INTERFACE cxx_std_20)
target_link_libraries(economics_interbank_clearing_lattice INTERFACE ploke::eisenberg_noe_lattice)

# malaney_weinstein_price_gauge: Malaney-Weinstein Divisia price-index gauge curvature & holonomy.
add_library(economics_malaney_weinstein_price_gauge INTERFACE)
add_library(economics::malaney_weinstein_price_gauge ALIAS economics_malaney_weinstein_price_gauge)
target_include_directories(economics_malaney_weinstein_price_gauge INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/malaney_weinstein_price_gauge/include)
target_compile_features(economics_malaney_weinstein_price_gauge INTERFACE cxx_std_20)
target_link_libraries(economics_malaney_weinstein_price_gauge INTERFACE phainein::divisia_gauge_curvature)

# hawkes_orderbook_branching: Self-exciting Hawkes orderbook branching & super-Poisson Fano factor.
add_library(economics_hawkes_orderbook_branching INTERFACE)
add_library(economics::hawkes_orderbook_branching ALIAS economics_hawkes_orderbook_branching)
target_include_directories(economics_hawkes_orderbook_branching INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/hawkes_orderbook_branching/include)
target_compile_features(economics_hawkes_orderbook_branching INTERFACE cxx_std_20)
target_link_libraries(economics_hawkes_orderbook_branching INTERFACE phainein::hawkes_self_exciting)

# total_positivity_supply_flows: Type A2 cluster algebra pentagon periodicity & LGV total positivity.
add_library(economics_total_positivity_supply_flows INTERFACE)
add_library(economics::total_positivity_supply_flows ALIAS economics_total_positivity_supply_flows)
target_include_directories(economics_total_positivity_supply_flows INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/total_positivity_supply_flows/include)
target_compile_features(economics_total_positivity_supply_flows INTERFACE cxx_std_20)
target_link_libraries(economics_total_positivity_supply_flows INTERFACE ploke::cluster_algebra_positivity)

# algebraic_walrasian_multiplicity: Debreu-Dierker index theorem & cubic Walrasian cusp bifurcation.
add_library(economics_algebraic_walrasian_multiplicity INTERFACE)
add_library(economics::algebraic_walrasian_multiplicity ALIAS economics_algebraic_walrasian_multiplicity)
target_include_directories(economics_algebraic_walrasian_multiplicity INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/algebraic_walrasian_multiplicity/include)
target_compile_features(economics_algebraic_walrasian_multiplicity INTERFACE cxx_std_20)
target_link_libraries(economics_algebraic_walrasian_multiplicity INTERFACE hermeneia::bezout_nash_algebraic)

# rough_heston_microstructure: Fractional Volterra rough volatility & power-law ATM skew explosion.
add_library(economics_rough_heston_microstructure INTERFACE)
add_library(economics::rough_heston_microstructure ALIAS economics_rough_heston_microstructure)
target_include_directories(economics_rough_heston_microstructure INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/rough_heston_microstructure/include)
target_compile_features(economics_rough_heston_microstructure INTERFACE cxx_std_20)
target_link_libraries(economics_rough_heston_microstructure INTERFACE klimax::rough_volatility_volterra)

# cover_universal_rebalancing: Cover universal portfolio & Shannon's Demon volatility pumping.
add_library(economics_cover_universal_rebalancing INTERFACE)
add_library(economics::cover_universal_rebalancing ALIAS economics_cover_universal_rebalancing)
target_include_directories(economics_cover_universal_rebalancing INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cover_universal_rebalancing/include)
target_compile_features(economics_cover_universal_rebalancing INTERFACE cxx_std_20)
target_link_libraries(economics_cover_universal_rebalancing INTERFACE phainein::universal_portfolio_cover)

# noncommutative_quantum_risk_ot: 1-qubit trace distance, Uhlmann fidelity & Fuchs-van de Graaf bounds.
add_library(economics_noncommutative_quantum_risk_ot INTERFACE)
add_library(economics::noncommutative_quantum_risk_ot ALIAS economics_noncommutative_quantum_risk_ot)
target_include_directories(economics_noncommutative_quantum_risk_ot INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/noncommutative_quantum_risk_ot/include)
target_compile_features(economics_noncommutative_quantum_risk_ot INTERFACE cxx_std_20)
target_link_libraries(economics_noncommutative_quantum_risk_ot INTERFACE phainein::quantum_wasserstein_ot)

# ausubel_clinching_budget_auctions: Dobzinski-Lavi-Nisan budget-constrained clinching vs VCG failure.
add_library(economics_ausubel_clinching_budget_auctions INTERFACE)
add_library(economics::ausubel_clinching_budget_auctions ALIAS economics_ausubel_clinching_budget_auctions)
target_include_directories(economics_ausubel_clinching_budget_auctions INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/ausubel_clinching_budget_auctions/include)
target_compile_features(economics_ausubel_clinching_budget_auctions INTERFACE cxx_std_20)
target_link_libraries(economics_ausubel_clinching_budget_auctions INTERFACE hermeneia::budget_constrained_clincher)

# rational_inattention_capacity: Blahut-Arimoto discrete channel capacity & Gaussian water-filling.
add_library(economics_rational_inattention_capacity INTERFACE)
add_library(economics::rational_inattention_capacity ALIAS economics_rational_inattention_capacity)
target_include_directories(economics_rational_inattention_capacity INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/rational_inattention_capacity/include)
target_compile_features(economics_rational_inattention_capacity INTERFACE cxx_std_20)
target_link_libraries(economics_rational_inattention_capacity INTERFACE phainein::blahut_arimoto_capacity)

# herding_curie_weiss_magnetization: Curie-Weiss mean-field Ising herding & pitchfork symmetry breaking.
add_library(economics_herding_curie_weiss_magnetization INTERFACE)
add_library(economics::herding_curie_weiss_magnetization ALIAS economics_herding_curie_weiss_magnetization)
target_include_directories(economics_herding_curie_weiss_magnetization INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/herding_curie_weiss_magnetization/include)
target_compile_features(economics_herding_curie_weiss_magnetization INTERFACE cxx_std_20)
target_link_libraries(economics_herding_curie_weiss_magnetization INTERFACE klimax::curie_weiss_mean_field)

# differentiated_oligopoly_duality: Singh-Vives Cournot-Bertrand duality & substitutes/complements reversal.
add_library(economics_differentiated_oligopoly_duality INTERFACE)
add_library(economics::differentiated_oligopoly_duality ALIAS economics_differentiated_oligopoly_duality)
target_include_directories(economics_differentiated_oligopoly_duality INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/differentiated_oligopoly_duality/include)
target_compile_features(economics_differentiated_oligopoly_duality INTERFACE cxx_std_20)
target_link_libraries(economics_differentiated_oligopoly_duality INTERFACE hermeneia::cournot_bertrand_duality)

# sato_noether_growth_invariants: Sato Lie-symmetry & Weitzman Hamiltonian Green-NNP conservation.
add_library(economics_sato_noether_growth_invariants INTERFACE)
add_library(economics::sato_noether_growth_invariants ALIAS economics_sato_noether_growth_invariants)
target_include_directories(economics_sato_noether_growth_invariants INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/sato_noether_growth_invariants/include)
target_compile_features(economics_sato_noether_growth_invariants INTERFACE cxx_std_20)
target_link_libraries(economics_sato_noether_growth_invariants INTERFACE klimax::noether_growth_conservation)

# bilateral_trade_impossibility: Myerson-Satterthwaite impossibility & Chatterjee-Samuelson second-best.
add_library(economics_bilateral_trade_impossibility INTERFACE)
add_library(economics::bilateral_trade_impossibility ALIAS economics_bilateral_trade_impossibility)
target_include_directories(economics_bilateral_trade_impossibility INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/bilateral_trade_impossibility/include)
target_compile_features(economics_bilateral_trade_impossibility INTERFACE cxx_std_20)
target_link_libraries(economics_bilateral_trade_impossibility INTERFACE hermeneia::myerson_satterthwaite_trade)

# first_passage_default_barrier: Inverse Gaussian first-passage structural default barrier.
add_library(economics_first_passage_default_barrier INTERFACE)
add_library(economics::first_passage_default_barrier ALIAS economics_first_passage_default_barrier)
target_include_directories(economics_first_passage_default_barrier INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/first_passage_default_barrier/include)
target_compile_features(economics_first_passage_default_barrier INTERFACE cxx_std_20)
target_link_libraries(economics_first_passage_default_barrier INTERFACE klimax::kramers_moyal_fpt)

# renyi_tail_risk_aggregation: Renyi alpha-divergence stressed tail-risk aggregation.
add_library(economics_renyi_tail_risk_aggregation INTERFACE)
add_library(economics::renyi_tail_risk_aggregation ALIAS economics_renyi_tail_risk_aggregation)
target_include_directories(economics_renyi_tail_risk_aggregation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/renyi_tail_risk_aggregation/include)
target_compile_features(economics_renyi_tail_risk_aggregation INTERFACE cxx_std_20)
target_link_libraries(economics_renyi_tail_risk_aggregation INTERFACE phainein::renyi_divergence_sandwiched)

# kinetic_wealth_boltzmann_h: Discrete Boltzmann collision H-theorem & Gibbs wealth relaxation.
add_library(economics_kinetic_wealth_boltzmann_h INTERFACE)
add_library(economics::kinetic_wealth_boltzmann_h ALIAS economics_kinetic_wealth_boltzmann_h)
target_include_directories(economics_kinetic_wealth_boltzmann_h INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/kinetic_wealth_boltzmann_h/include)
target_compile_features(economics_kinetic_wealth_boltzmann_h INTERFACE cxx_std_20)
target_link_libraries(economics_kinetic_wealth_boltzmann_h INTERFACE klimax::boltzmann_kinetic_h_theorem)

# rubinstein_subgame_bargaining: Rubinstein alternating-offers SPE & BRW asymmetric Nash limit.
add_library(economics_rubinstein_subgame_bargaining INTERFACE)
add_library(economics::rubinstein_subgame_bargaining ALIAS economics_rubinstein_subgame_bargaining)
target_include_directories(economics_rubinstein_subgame_bargaining INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/rubinstein_subgame_bargaining/include)
target_compile_features(economics_rubinstein_subgame_bargaining INTERFACE cxx_std_20)
target_link_libraries(economics_rubinstein_subgame_bargaining INTERFACE hermeneia::rubinstein_alternating_bargaining)

# stochastic_resonance_policy_signal: Benzi-McNamara-Wiesenfeld optimal policy noise resonance.
add_library(economics_stochastic_resonance_policy_signal INTERFACE)
add_library(economics::stochastic_resonance_policy_signal ALIAS economics_stochastic_resonance_policy_signal)
target_include_directories(economics_stochastic_resonance_policy_signal INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/stochastic_resonance_policy_signal/include)
target_compile_features(economics_stochastic_resonance_policy_signal INTERFACE cxx_std_20)
target_link_libraries(economics_stochastic_resonance_policy_signal INTERFACE klimax::stochastic_resonance_kramers)

# hedge_regret_zero_sum_nash: Freund-Schapire Hedge MWU minimax zero-sum Nash learning.
add_library(economics_hedge_regret_zero_sum_nash INTERFACE)
add_library(economics::hedge_regret_zero_sum_nash ALIAS economics_hedge_regret_zero_sum_nash)
target_include_directories(economics_hedge_regret_zero_sum_nash INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/hedge_regret_zero_sum_nash/include)
target_compile_features(economics_hedge_regret_zero_sum_nash INTERFACE cxx_std_20)
target_link_libraries(economics_hedge_regret_zero_sum_nash INTERFACE phainein::matrix_multiplicative_weights)

# spence_labor_credential_signaling: Spence signaling & Cho-Kreps Intuitive Criterion refinement.
add_library(economics_spence_labor_credential_signaling INTERFACE)
add_library(economics::spence_labor_credential_signaling ALIAS economics_spence_labor_credential_signaling)
target_include_directories(economics_spence_labor_credential_signaling INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/spence_labor_credential_signaling/include)
target_compile_features(economics_spence_labor_credential_signaling INTERFACE cxx_std_20)
target_link_libraries(economics_spence_labor_credential_signaling INTERFACE hermeneia::spence_signaling_separating)

# irreversible_transition_cost_bounds: Jarzynski-Crooks thermodynamic length geodesic bounds.
add_library(economics_irreversible_transition_cost_bounds INTERFACE)
add_library(economics::irreversible_transition_cost_bounds ALIAS economics_irreversible_transition_cost_bounds)
target_include_directories(economics_irreversible_transition_cost_bounds INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/irreversible_transition_cost_bounds/include)
target_compile_features(economics_irreversible_transition_cost_bounds INTERFACE cxx_std_20)
target_link_libraries(economics_irreversible_transition_cost_bounds INTERFACE klimax::jarzynski_crooks_work_bounds)

# vasicek_yield_curve_spectral: Vasicek affine term structure from Ornstein-Uhlenbeck spectral gap.
add_library(economics_vasicek_yield_curve_spectral INTERFACE)
add_library(economics::vasicek_yield_curve_spectral ALIAS economics_vasicek_yield_curve_spectral)
target_include_directories(economics_vasicek_yield_curve_spectral INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/vasicek_yield_curve_spectral/include)
target_compile_features(economics_vasicek_yield_curve_spectral INTERFACE cxx_std_20)
target_link_libraries(economics_vasicek_yield_curve_spectral INTERFACE klimax::ornstein_uhlenbeck_spectral)

# kalman_macro_nowcasting_riccati: Steady-state Kalman macro nowcasting & DARE signal extraction.
add_library(economics_kalman_macro_nowcasting_riccati INTERFACE)
add_library(economics::kalman_macro_nowcasting_riccati ALIAS economics_kalman_macro_nowcasting_riccati)
target_include_directories(economics_kalman_macro_nowcasting_riccati INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/kalman_macro_nowcasting_riccati/include)
target_compile_features(economics_kalman_macro_nowcasting_riccati INTERFACE cxx_std_20)
target_link_libraries(economics_kalman_macro_nowcasting_riccati INTERFACE phainein::kalman_riccati_steady)

# adverse_selection_lemons_collapse: Akerlof adverse-selection unraveling & lemons market collapse.
add_library(economics_adverse_selection_lemons_collapse INTERFACE)
add_library(economics::adverse_selection_lemons_collapse ALIAS economics_adverse_selection_lemons_collapse)
target_include_directories(economics_adverse_selection_lemons_collapse INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/adverse_selection_lemons_collapse/include)
target_compile_features(economics_adverse_selection_lemons_collapse INTERFACE cxx_std_20)
target_link_libraries(economics_adverse_selection_lemons_collapse INTERFACE hermeneia::akerlof_lemons_unraveling)

# goodwin_growth_cycle_invariant: Goodwin class-struggle growth cycle & Lotka-Volterra first integral.
add_library(economics_goodwin_growth_cycle_invariant INTERFACE)
add_library(economics::goodwin_growth_cycle_invariant ALIAS economics_goodwin_growth_cycle_invariant)
target_include_directories(economics_goodwin_growth_cycle_invariant INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/goodwin_growth_cycle_invariant/include)
target_compile_features(economics_goodwin_growth_cycle_invariant INTERFACE cxx_std_20)
target_link_libraries(economics_goodwin_growth_cycle_invariant INTERFACE klimax::lotka_volterra_hamiltonian)

# blackwell_information_dominance: Blackwell garbling informativeness order & decision-value dominance.
add_library(economics_blackwell_information_dominance INTERFACE)
add_library(economics::blackwell_information_dominance ALIAS economics_blackwell_information_dominance)
target_include_directories(economics_blackwell_information_dominance INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/blackwell_information_dominance/include)
target_compile_features(economics_blackwell_information_dominance INTERFACE cxx_std_20)
target_link_libraries(economics_blackwell_information_dominance INTERFACE phainein::blackwell_garbling_order)

# kaldor_hopf_business_cycle: Kaldor endogenous business-cycle Hopf bifurcation from Brusselator dynamics.
add_library(economics_kaldor_hopf_business_cycle INTERFACE)
add_library(economics::kaldor_hopf_business_cycle ALIAS economics_kaldor_hopf_business_cycle)
target_include_directories(economics_kaldor_hopf_business_cycle INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/kaldor_hopf_business_cycle/include)
target_compile_features(economics_kaldor_hopf_business_cycle INTERFACE cxx_std_20)
target_link_libraries(economics_kaldor_hopf_business_cycle INTERFACE klimax::brusselator_hopf_bifurcation)

# value_of_side_information_kelly: Kelly-Shannon exact mutual-information value of side information.
add_library(economics_value_of_side_information_kelly INTERFACE)
add_library(economics::value_of_side_information_kelly ALIAS economics_value_of_side_information_kelly)
target_include_directories(economics_value_of_side_information_kelly INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/value_of_side_information_kelly/include)
target_compile_features(economics_value_of_side_information_kelly INTERFACE cxx_std_20)
target_link_libraries(economics_value_of_side_information_kelly INTERFACE phainein::kelly_shannon_side_info)

# markowitz_two_fund_separation: Markowitz efficient frontier, GMV, Tangency & Two-Fund Separation.
add_library(economics_markowitz_two_fund_separation INTERFACE)
add_library(economics::markowitz_two_fund_separation ALIAS economics_markowitz_two_fund_separation)
target_include_directories(economics_markowitz_two_fund_separation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/markowitz_two_fund_separation/include)
target_compile_features(economics_markowitz_two_fund_separation INTERFACE cxx_std_20)
target_link_libraries(economics_markowitz_two_fund_separation INTERFACE phainein::markowitz_efficient_frontier)

# black_scholes_greeks_pde: Feynman-Kac Black-Scholes PDE exact Greeks & Put-Call parity.
add_library(economics_black_scholes_greeks_pde INTERFACE)
add_library(economics::black_scholes_greeks_pde ALIAS economics_black_scholes_greeks_pde)
target_include_directories(economics_black_scholes_greeks_pde INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/black_scholes_greeks_pde/include)
target_compile_features(economics_black_scholes_greeks_pde INTERFACE cxx_std_20)
target_link_libraries(economics_black_scholes_greeks_pde INTERFACE klimax::feynman_kac_black_scholes)

# distributional_js_regime_distance: Jensen-Shannon bounded Hilbertian metric & TV sandwich.
add_library(economics_distributional_js_regime_distance INTERFACE)
add_library(economics::distributional_js_regime_distance ALIAS economics_distributional_js_regime_distance)
target_include_directories(economics_distributional_js_regime_distance INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/distributional_js_regime_distance/include)
target_compile_features(economics_distributional_js_regime_distance INTERFACE cxx_std_20)
target_link_libraries(economics_distributional_js_regime_distance INTERFACE phainein::jensen_shannon_metric)

# abiotic_escape_counterflow: Sagawa-Ueda energy-information counter-flow & causal steering leverage.
add_library(economics_abiotic_escape_counterflow INTERFACE)
add_library(economics::abiotic_escape_counterflow ALIAS economics_abiotic_escape_counterflow)
target_include_directories(economics_abiotic_escape_counterflow INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/abiotic_escape_counterflow/include)
target_compile_features(economics_abiotic_escape_counterflow INTERFACE cxx_std_20)
target_link_libraries(economics_abiotic_escape_counterflow INTERFACE phainein::energy_info_counterflow)

# sheaf_nash_obstruction: Game-sheaf Laplacian determinant & H^1 cyclic Nash obstruction.
add_library(economics_sheaf_nash_obstruction INTERFACE)
add_library(economics::sheaf_nash_obstruction ALIAS economics_sheaf_nash_obstruction)
target_include_directories(economics_sheaf_nash_obstruction INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/sheaf_nash_obstruction/include)
target_compile_features(economics_sheaf_nash_obstruction INTERFACE cxx_std_20)
target_link_libraries(economics_sheaf_nash_obstruction INTERFACE ploke::game_sheaf_nash_cohomology)

# hedonic_labor_housing_ot: Galichon hedonic optimal transport & Becker assortative matching duals.
add_library(economics_hedonic_labor_housing_ot INTERFACE)
add_library(economics::hedonic_labor_housing_ot ALIAS economics_hedonic_labor_housing_ot)
target_include_directories(economics_hedonic_labor_housing_ot INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/hedonic_labor_housing_ot/include)
target_compile_features(economics_hedonic_labor_housing_ot INTERFACE cxx_std_20)
target_link_libraries(economics_hedonic_labor_housing_ot INTERFACE phainein::galichon_hedonic_matching_ot)

# finite_time_policy_jump_ot: Schmiedl-Seifert finite-time OT endpoint jump shortcuts.
add_library(economics_finite_time_policy_jump_ot INTERFACE)
add_library(economics::finite_time_policy_jump_ot ALIAS economics_finite_time_policy_jump_ot)
target_include_directories(economics_finite_time_policy_jump_ot INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/finite_time_policy_jump_ot/include)
target_compile_features(economics_finite_time_policy_jump_ot INTERFACE cxx_std_20)
target_link_libraries(economics_finite_time_policy_jump_ot INTERFACE klimax::schmiedl_seifert_jump_ot)

# evolutionary_ess_market_shares: Maynard Smith ESS & Shahshahani KL Lyapunov replicator dynamics.
add_library(economics_evolutionary_ess_market_shares INTERFACE)
add_library(economics::evolutionary_ess_market_shares ALIAS economics_evolutionary_ess_market_shares)
target_include_directories(economics_evolutionary_ess_market_shares INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/evolutionary_ess_market_shares/include)
target_compile_features(economics_evolutionary_ess_market_shares INTERFACE cxx_std_20)
target_link_libraries(economics_evolutionary_ess_market_shares INTERFACE hermeneia::replicator_ess_evolution)

# f_divergence_ambiguity_pricing: Csiszar f-divergence Legendre duals & Hansen-Sargent ambiguity.
add_library(economics_f_divergence_ambiguity_pricing INTERFACE)
add_library(economics::f_divergence_ambiguity_pricing ALIAS economics_f_divergence_ambiguity_pricing)
target_include_directories(economics_f_divergence_ambiguity_pricing INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/f_divergence_ambiguity_pricing/include)
target_compile_features(economics_f_divergence_ambiguity_pricing INTERFACE cxx_std_20)
target_link_libraries(economics_f_divergence_ambiguity_pricing INTERFACE phainein::f_divergence_variational_dual)

# tullock_rent_seeking_dissipation: Symmetric & asymmetric all-pay Tullock contest dissipation.
add_library(economics_tullock_rent_seeking_dissipation INTERFACE)
add_library(economics::tullock_rent_seeking_dissipation ALIAS economics_tullock_rent_seeking_dissipation)
target_include_directories(economics_tullock_rent_seeking_dissipation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/tullock_rent_seeking_dissipation/include)
target_compile_features(economics_tullock_rent_seeking_dissipation INTERFACE cxx_std_20)
target_link_libraries(economics_tullock_rent_seeking_dissipation INTERFACE hermeneia::all_pay_tullock_contest)

# james_stein_portfolio_shrinkage: Exact James-Stein shrinkage SURE & global MSE dominance.
add_library(economics_james_stein_portfolio_shrinkage INTERFACE)
add_library(economics::james_stein_portfolio_shrinkage ALIAS economics_james_stein_portfolio_shrinkage)
target_include_directories(economics_james_stein_portfolio_shrinkage INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/james_stein_portfolio_shrinkage/include)
target_compile_features(economics_james_stein_portfolio_shrinkage INTERFACE cxx_std_20)
target_link_libraries(economics_james_stein_portfolio_shrinkage INTERFACE phainein::stein_shrinkage_james_stein)

# auction_revenue_equivalence: Myerson Revenue Equivalence across 1st-price, Vickrey, and all-pay auctions.
add_library(economics_auction_revenue_equivalence INTERFACE)
add_library(economics::auction_revenue_equivalence ALIAS economics_auction_revenue_equivalence)
target_include_directories(economics_auction_revenue_equivalence INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/auction_revenue_equivalence/include)
target_compile_features(economics_auction_revenue_equivalence INTERFACE cxx_std_20)
target_link_libraries(economics_auction_revenue_equivalence INTERFACE hermeneia::vickrey_revenue_equivalence)

# ramsey_saddle_path_capital: Ramsey-Cass-Koopmans optimal growth Modified Golden Rule & saddle path.
add_library(economics_ramsey_saddle_path_capital INTERFACE)
add_library(economics::ramsey_saddle_path_capital ALIAS economics_ramsey_saddle_path_capital)
target_include_directories(economics_ramsey_saddle_path_capital INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/ramsey_saddle_path_capital/include)
target_compile_features(economics_ramsey_saddle_path_capital INTERFACE cxx_std_20)
target_link_libraries(economics_ramsey_saddle_path_capital INTERFACE klimax::ramsey_cass_koopmans_saddle)

# fisher_efficiency_macro_est: Fisher-Rao Poincare geodesic & Cramer-Rao lower bound efficiency.
add_library(economics_fisher_efficiency_macro_est INTERFACE)
add_library(economics::fisher_efficiency_macro_est ALIAS economics_fisher_efficiency_macro_est)
target_include_directories(economics_fisher_efficiency_macro_est INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/fisher_efficiency_macro_est/include)
target_compile_features(economics_fisher_efficiency_macro_est INTERFACE cxx_std_20)
target_link_libraries(economics_fisher_efficiency_macro_est INTERFACE phainein::fisher_rao_cramer_rao_bound)

# gaussian_rate_distortion_pricing: Shannon Gaussian reverse water-filling Rate-Distortion pricing.
add_library(economics_gaussian_rate_distortion_pricing INTERFACE)
add_library(economics::gaussian_rate_distortion_pricing ALIAS economics_gaussian_rate_distortion_pricing)
target_include_directories(economics_gaussian_rate_distortion_pricing INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/gaussian_rate_distortion_pricing/include)
target_compile_features(economics_gaussian_rate_distortion_pricing INTERFACE cxx_std_20)
target_link_libraries(economics_gaussian_rate_distortion_pricing INTERFACE phainein::rate_distortion_gaussian_waterfill)

# merton_consumption_portfolio: Merton continuous-time CRRA ICAPM HJB portfolio/consumption control.
add_library(economics_merton_consumption_portfolio INTERFACE)
add_library(economics::merton_consumption_portfolio ALIAS economics_merton_consumption_portfolio)
target_include_directories(economics_merton_consumption_portfolio INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/merton_consumption_portfolio/include)
target_compile_features(economics_merton_consumption_portfolio INTERFACE cxx_std_20)
target_link_libraries(economics_merton_consumption_portfolio INTERFACE klimax::merton_icapm_hjb)

# causal_macro_impulse_response: Kramers-Kronig causal macro impulse dispersion and f-sum rule.
add_library(economics_causal_macro_impulse_response INTERFACE)
add_library(economics::causal_macro_impulse_response ALIAS economics_causal_macro_impulse_response)
target_include_directories(economics_causal_macro_impulse_response INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/causal_macro_impulse_response/include)
target_compile_features(economics_causal_macro_impulse_response INTERFACE cxx_std_20)
target_link_libraries(economics_causal_macro_impulse_response INTERFACE ploke::kramers_kronig_causal_response)

# nonconvex_market_convexification: Shapley-Folkman-Starr nonconvex market clearing bound.
add_library(economics_nonconvex_market_convexification INTERFACE)
add_library(economics::nonconvex_market_convexification ALIAS economics_nonconvex_market_convexification)
target_include_directories(economics_nonconvex_market_convexification INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/nonconvex_market_convexification/include)
target_compile_features(economics_nonconvex_market_convexification INTERFACE cxx_std_20)
target_link_libraries(economics_nonconvex_market_convexification INTERFACE hermeneia::shapley_folkman_convexification)

# certainty_equivalent_crra: Arrow-Pratt CRRA household risk aversion and certainty-equivalent pricing.
add_library(economics_certainty_equivalent_crra INTERFACE)
add_library(economics::certainty_equivalent_crra ALIAS economics_certainty_equivalent_crra)
target_include_directories(economics_certainty_equivalent_crra INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/certainty_equivalent_crra/include)
target_compile_features(economics_certainty_equivalent_crra INTERFACE cxx_std_20)
target_link_libraries(economics_certainty_equivalent_crra INTERFACE phainein::arrow_pratt_risk_aversion)

# logit_gibbs_discrete_choice: Gibbs-Helmholtz logit partition and log-sum consumer surplus.
add_library(economics_logit_gibbs_discrete_choice INTERFACE)
add_library(economics::logit_gibbs_discrete_choice ALIAS economics_logit_gibbs_discrete_choice)
target_include_directories(economics_logit_gibbs_discrete_choice INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/logit_gibbs_discrete_choice/include)
target_compile_features(economics_logit_gibbs_discrete_choice INTERFACE cxx_std_20)
target_link_libraries(economics_logit_gibbs_discrete_choice INTERFACE klimax::gibbs_helmholtz_partition)

# leontief_input_output_multiplier: Perron-Frobenius Hawkins-Simon Leontief input-output inverse.
add_library(economics_leontief_input_output_multiplier INTERFACE)
add_library(economics::leontief_input_output_multiplier ALIAS economics_leontief_input_output_multiplier)
target_include_directories(economics_leontief_input_output_multiplier INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/leontief_input_output_multiplier/include)
target_compile_features(economics_leontief_input_output_multiplier INTERFACE cxx_std_20)
target_link_libraries(economics_leontief_input_output_multiplier INTERFACE ploke::leontief_perron_frobenius)

add_subdirectory(targeting)
add_subdirectory(principal)
add_subdirectory(railchoice)

if(ECONOMICS_CHECKS)
  add_executable(example_economics_cutoffs EXCLUDE_FROM_ALL cutoffs/examples/evaluation.cpp)
  target_link_libraries(example_economics_cutoffs PRIVATE economics::cutoffs)
  calx_add_check(check_economics_cutoffs SOURCES cutoffs/tests/check_cutoffs.cpp LIBRARIES economics::cutoffs)

  add_executable(example_economics_counties EXCLUDE_FROM_ALL adoption/examples/counties.cpp)
  target_link_libraries(example_economics_counties PRIVATE economics::adoption)
  foreach(topic group_time events inference trends)
    calx_add_check(check_economics_adoption_${topic} SOURCES adoption/tests/check_${topic}.cpp LIBRARIES economics::adoption)
  endforeach()
  target_link_libraries(check_economics_adoption_events PRIVATE peira::quasi)
  add_executable(example_economics_commuting EXCLUDE_FROM_ALL commuting/examples/new_york.cpp)
  target_link_libraries(example_economics_commuting PRIVATE economics::commuting)
  foreach(topic choice markets incidence attribution)
    calx_add_check(check_economics_commuting_${topic} SOURCES commuting/tests/check_${topic}.cpp LIBRARIES economics::commuting)
  endforeach()
  add_executable(example_economics_california EXCLUDE_FROM_ALL synthetic/examples/california.cpp)
  target_link_libraries(example_economics_california PRIVATE economics::synthetic)
  foreach(topic sdid augmented inference sensitivity)
    calx_add_check(check_economics_synthetic_${topic} SOURCES synthetic/tests/check_${topic}.cpp LIBRARIES economics::synthetic)
  endforeach()
  target_link_libraries(check_economics_synthetic_sdid PRIVATE peira::quasi)
  target_link_libraries(check_economics_synthetic_augmented PRIVATE peira::quasi)
  add_executable(example_economics_equilibrium EXCLUDE_FROM_ALL equilibrium/examples/public.cpp)
  target_link_libraries(example_economics_equilibrium PRIVATE economics::equilibrium)
  foreach(topic benchmark markets response pressure exposure)
    calx_add_check(check_economics_equilibrium_${topic} SOURCES equilibrium/tests/check_${topic}.cpp LIBRARIES economics::equilibrium)
  endforeach()
  foreach(topic welfare change opportunity vulnerability)
    calx_add_check(check_economics_distribution_${topic} SOURCES distribution/tests/check_${topic}.cpp LIBRARIES economics::distribution)
  endforeach()
  calx_add_check(check_economics_diversification SOURCES diversification/tests/check_diversification.cpp LIBRARIES economics::diversification calx::random)
  calx_add_check(check_economics_selection SOURCES selection/tests/check_selection.cpp LIBRARIES economics::selection morphe::arithmetic calx::random)
  calx_add_check(check_economics_ledger SOURCES ledger/tests/check_ledger.cpp LIBRARIES economics::ledger calx::random)
  calx_add_check(check_economics_calibrate SOURCES ledger/tests/check_calibrate.cpp LIBRARIES economics::ledger)
  calx_add_check(check_economics_fiscal SOURCES fiscal/tests/check_fiscal.cpp LIBRARIES economics::fiscal)
  calx_add_check(check_economics_project SOURCES fiscal/tests/check_project.cpp LIBRARIES economics::fiscal calx::random)
  calx_add_check(check_economics_capture SOURCES capture/tests/check_capture.cpp LIBRARIES economics::capture)
  calx_add_check(check_economics_tourism SOURCES tourism/tests/check_tourism.cpp LIBRARIES economics::tourism)
  calx_add_check(check_economics_recovery SOURCES recovery/tests/check_inoperability.cpp LIBRARIES economics::recovery)
  calx_add_check(check_economics_regional SOURCES regional/tests/check_regional.cpp LIBRARIES economics::regional economics::tourism)
  calx_add_check(check_economics_labour SOURCES labour/tests/check_labour.cpp LIBRARIES economics::labour)
  calx_add_check(check_economics_policy SOURCES policy/tests/check_policy.cpp LIBRARIES economics::policy economics::regimes calx::random)
  calx_add_check(check_economics_growth SOURCES growth/tests/check_growth.cpp LIBRARIES economics::growth economics::macro)
  calx_add_check(check_economics_places SOURCES places/tests/check_places.cpp LIBRARIES economics::places economics::circulation calx::random)
  calx_add_check(check_economics_transfer SOURCES transfer/tests/check_transfer.cpp LIBRARIES economics::transfer calx::random)
  calx_add_check(check_economics_circulation SOURCES circulation/tests/check_circulation.cpp LIBRARIES economics::circulation calx::random)
  calx_add_check(check_economics_production SOURCES production/tests/check_production.cpp LIBRARIES economics::production)
  calx_add_check(check_economics_trade SOURCES trade/tests/check_trade.cpp LIBRARIES economics::trade economics::circulation calx::random)
  calx_add_check(check_economics_gravity SOURCES trade/tests/check_gravity.cpp LIBRARIES economics::trade calx::random)
  calx_add_check(check_economics_spacetime SOURCES spacetime/tests/check_spacetime.cpp LIBRARIES economics::spacetime economics::circulation calx::random)
  calx_add_check(check_economics_prices SOURCES prices/tests/check_prices.cpp LIBRARIES economics::prices)
  calx_add_check(check_economics_nonabelian_gauge SOURCES nonabelian_gauge/tests/check_nonabelian_gauge.cpp LIBRARIES economics::nonabelian_gauge)
  calx_add_check(check_economics_generative_wealth SOURCES generative_wealth/tests/check_generative_wealth.cpp LIBRARIES economics::generative_wealth)
  calx_add_check(check_economics_multiscale_value SOURCES multiscale_value/tests/check_multiscale_value.cpp LIBRARIES economics::multiscale_value)
  calx_add_check(check_economics_power_mediation SOURCES power_mediation/tests/check_power_mediation.cpp LIBRARIES economics::power_mediation)
  calx_add_check(check_economics_optimal_transport_spatial SOURCES optimal_transport_spatial/tests/check_optimal_transport_spatial.cpp LIBRARIES economics::optimal_transport_spatial)
  calx_add_check(check_economics_financial_curvature SOURCES financial_curvature/tests/check_financial_curvature.cpp LIBRARIES economics::financial_curvature)
  calx_add_check(check_economics_tropical_auctions SOURCES tropical_auctions/tests/check_tropical_auctions.cpp LIBRARIES economics::tropical_auctions)
  calx_add_check(check_economics_metriplectic_macro SOURCES metriplectic_macro/tests/check_metriplectic_macro.cpp LIBRARIES economics::metriplectic_macro)
  calx_add_check(check_economics_active_inference_markets SOURCES active_inference_markets/tests/check_active_inference_markets.cpp LIBRARIES economics::active_inference_markets)
  calx_add_check(check_economics_tensor_network_contagion SOURCES tensor_network_contagion/tests/check_tensor_network_contagion.cpp LIBRARIES economics::tensor_network_contagion)
  calx_add_check(check_economics_symplectic_cycles SOURCES symplectic_cycles/tests/check_symplectic_cycles.cpp LIBRARIES economics::symplectic_cycles)
  calx_add_check(check_economics_topos_institutions SOURCES topos_institutions/tests/check_topos_institutions.cpp LIBRARIES economics::topos_institutions)
  calx_add_check(check_economics_cybernetic_pricing SOURCES cybernetic_pricing/tests/check_cybernetic_pricing.cpp LIBRARIES economics::cybernetic_pricing)
  calx_add_check(check_economics_housekeeping_markets SOURCES housekeeping_markets/tests/check_housekeeping_markets.cpp LIBRARIES economics::housekeeping_markets)
  calx_add_check(check_economics_aumann_sheaf_markets SOURCES aumann_sheaf_markets/tests/check_aumann_sheaf_markets.cpp LIBRARIES economics::aumann_sheaf_markets)
  calx_add_check(check_economics_ramanujan_financial_expanders SOURCES ramanujan_financial_expanders/tests/check_ramanujan_financial_expanders.cpp LIBRARIES economics::ramanujan_financial_expanders)
  calx_add_check(check_economics_signature_rmt_markets SOURCES signature_rmt_markets/tests/check_signature_rmt_markets.cpp LIBRARIES economics::signature_rmt_markets)
  calx_add_check(check_economics_lorentzian_auctions SOURCES lorentzian_auctions/tests/check_lorentzian_auctions.cpp LIBRARIES economics::lorentzian_auctions)
  calx_add_check(check_economics_non_hermitian_supply_chains SOURCES non_hermitian_supply_chains/tests/check_non_hermitian_supply_chains.cpp LIBRARIES economics::non_hermitian_supply_chains)
  calx_add_check(check_economics_simplicial_systemic_contagion SOURCES simplicial_systemic_contagion/tests/check_simplicial_systemic_contagion.cpp LIBRARIES economics::simplicial_systemic_contagion)
  calx_add_check(check_economics_gift_generative_diplomacy SOURCES gift_generative_diplomacy/tests/check_gift_generative_diplomacy.cpp LIBRARIES economics::gift_generative_diplomacy)
  calx_add_check(check_economics_four_formalism_market_tomography SOURCES four_formalism_market_tomography/tests/check_four_formalism_market_tomography.cpp LIBRARIES economics::four_formalism_market_tomography)
  calx_add_check(check_economics_crn_production_cycles SOURCES crn_production_cycles/tests/check_crn_production_cycles.cpp LIBRARIES economics::crn_production_cycles)
  calx_add_check(check_economics_hodge_optimistic_markets SOURCES hodge_optimistic_markets/tests/check_hodge_optimistic_markets.cpp LIBRARIES economics::hodge_optimistic_markets)
  calx_add_check(check_economics_neutrality_clearing_deterrence SOURCES neutrality_clearing_deterrence/tests/check_neutrality_clearing_deterrence.cpp LIBRARIES economics::neutrality_clearing_deterrence)
  calx_add_check(check_economics_behavioral_credit_injustice SOURCES behavioral_credit_injustice/tests/check_behavioral_credit_injustice.cpp LIBRARIES economics::behavioral_credit_injustice)
  calx_add_check(check_economics_hjbi_ambiguity_stabilization SOURCES hjbi_ambiguity_stabilization/tests/check_hjbi_ambiguity_stabilization.cpp LIBRARIES economics::hjbi_ambiguity_stabilization)
  calx_add_check(check_economics_bethe_trade_blocs SOURCES bethe_trade_blocs/tests/check_bethe_trade_blocs.cpp LIBRARIES economics::bethe_trade_blocs)
  calx_add_check(check_economics_kikuchi_credit_loops SOURCES kikuchi_credit_loops/tests/check_kikuchi_credit_loops.cpp LIBRARIES economics::kikuchi_credit_loops)
  calx_add_check(check_economics_myerson_land_auctions SOURCES myerson_land_auctions/tests/check_myerson_land_auctions.cpp LIBRARIES economics::myerson_land_auctions)
  calx_add_check(check_economics_cvar_tail_coherence SOURCES cvar_tail_coherence/tests/check_cvar_tail_coherence.cpp LIBRARIES economics::cvar_tail_coherence)
  calx_add_check(check_economics_matching_lattice_markets SOURCES matching_lattice_markets/tests/check_matching_lattice_markets.cpp LIBRARIES economics::matching_lattice_markets)
  calx_add_check(check_economics_financial_second_law_impact SOURCES financial_second_law_impact/tests/check_financial_second_law_impact.cpp LIBRARIES economics::financial_second_law_impact)
  calx_add_check(check_economics_bop_hypergraph_systemic_risk SOURCES bop_hypergraph_systemic_risk/tests/check_bop_hypergraph_systemic_risk.cpp LIBRARIES economics::bop_hypergraph_systemic_risk)
  calx_add_check(check_economics_onsager_macro_reciprocity SOURCES onsager_macro_reciprocity/tests/check_onsager_macro_reciprocity.cpp LIBRARIES economics::onsager_macro_reciprocity)
  calx_add_check(check_economics_martingale_pricing_ftap SOURCES martingale_pricing_ftap/tests/check_martingale_pricing_ftap.cpp LIBRARIES economics::martingale_pricing_ftap)
  calx_add_check(check_economics_embodied_market_participation SOURCES embodied_market_participation/tests/check_embodied_market_participation.cpp LIBRARIES economics::embodied_market_participation)
  calx_add_check(check_economics_metapopulation_innovation_arenas SOURCES metapopulation_innovation_arenas/tests/check_metapopulation_innovation_arenas.cpp LIBRARIES economics::metapopulation_innovation_arenas)
  calx_add_check(check_economics_ai_alignment_incentive_markets SOURCES ai_alignment_incentive_markets/tests/check_ai_alignment_incentive_markets.cpp LIBRARIES economics::ai_alignment_incentive_markets)
  calx_add_check(check_economics_information_leakage_auctions SOURCES information_leakage_auctions/tests/check_information_leakage_auctions.cpp LIBRARIES economics::information_leakage_auctions)
  calx_add_check(check_economics_yard_sale_wealth_condensation SOURCES yard_sale_wealth_condensation/tests/check_yard_sale_wealth_condensation.cpp LIBRARIES economics::yard_sale_wealth_condensation)
  calx_add_check(check_economics_fenchel_rockafellar_market_clearing SOURCES fenchel_rockafellar_market_clearing/tests/check_fenchel_rockafellar_market_clearing.cpp LIBRARIES economics::fenchel_rockafellar_market_clearing)
  calx_add_check(check_economics_robust_option_mot_bounds SOURCES robust_option_mot_bounds/tests/check_robust_option_mot_bounds.cpp LIBRARIES economics::robust_option_mot_bounds)
  calx_add_check(check_economics_information_design_stress_tests SOURCES information_design_stress_tests/tests/check_information_design_stress_tests.cpp LIBRARIES economics::information_design_stress_tests)
  calx_add_check(check_economics_tropical_bimatrix_nash_equilibria SOURCES tropical_bimatrix_nash_equilibria/tests/check_tropical_bimatrix_nash_equilibria.cpp LIBRARIES economics::tropical_bimatrix_nash_equilibria)
  calx_add_check(check_economics_hamiltonian_ramsey_turnpike SOURCES hamiltonian_ramsey_turnpike/tests/check_hamiltonian_ramsey_turnpike.cpp LIBRARIES economics::hamiltonian_ramsey_turnpike)
  calx_add_check(check_economics_rare_crisis_escape_rates SOURCES rare_crisis_escape_rates/tests/check_rare_crisis_escape_rates.cpp LIBRARIES economics::rare_crisis_escape_rates)
  calx_add_check(check_economics_cramer_sanov_tail_risk SOURCES cramer_sanov_tail_risk/tests/check_cramer_sanov_tail_risk.cpp LIBRARIES economics::cramer_sanov_tail_risk)
  calx_add_check(check_economics_fokker_planck_heterogeneous_agents SOURCES fokker_planck_heterogeneous_agents/tests/check_fokker_planck_heterogeneous_agents.cpp LIBRARIES economics::fokker_planck_heterogeneous_agents)
  calx_add_check(check_economics_weighted_voting_governance_power SOURCES weighted_voting_governance_power/tests/check_weighted_voting_governance_power.cpp LIBRARIES economics::weighted_voting_governance_power)
  calx_add_check(check_economics_ergodicity_kelly_growth SOURCES ergodicity_kelly_growth/tests/check_ergodicity_kelly_growth.cpp LIBRARIES economics::ergodicity_kelly_growth)
  calx_add_check(check_economics_linear_vs_optimal_contracts SOURCES linear_vs_optimal_contracts/tests/check_linear_vs_optimal_contracts.cpp LIBRARIES economics::linear_vs_optimal_contracts)
  calx_add_check(check_economics_interbank_clearing_lattice SOURCES interbank_clearing_lattice/tests/check_interbank_clearing_lattice.cpp LIBRARIES economics::interbank_clearing_lattice)
  calx_add_check(check_economics_malaney_weinstein_price_gauge SOURCES malaney_weinstein_price_gauge/tests/check_malaney_weinstein_price_gauge.cpp LIBRARIES economics::malaney_weinstein_price_gauge)
  calx_add_check(check_economics_hawkes_orderbook_branching SOURCES hawkes_orderbook_branching/tests/check_hawkes_orderbook_branching.cpp LIBRARIES economics::hawkes_orderbook_branching)
  calx_add_check(check_economics_total_positivity_supply_flows SOURCES total_positivity_supply_flows/tests/check_total_positivity_supply_flows.cpp LIBRARIES economics::total_positivity_supply_flows)
  calx_add_check(check_economics_algebraic_walrasian_multiplicity SOURCES algebraic_walrasian_multiplicity/tests/check_algebraic_walrasian_multiplicity.cpp LIBRARIES economics::algebraic_walrasian_multiplicity)
  calx_add_check(check_economics_rough_heston_microstructure SOURCES rough_heston_microstructure/tests/check_rough_heston_microstructure.cpp LIBRARIES economics::rough_heston_microstructure)
  calx_add_check(check_economics_cover_universal_rebalancing SOURCES cover_universal_rebalancing/tests/check_cover_universal_rebalancing.cpp LIBRARIES economics::cover_universal_rebalancing)
  calx_add_check(check_economics_noncommutative_quantum_risk_ot SOURCES noncommutative_quantum_risk_ot/tests/check_noncommutative_quantum_risk_ot.cpp LIBRARIES economics::noncommutative_quantum_risk_ot)
  calx_add_check(check_economics_ausubel_clinching_budget_auctions SOURCES ausubel_clinching_budget_auctions/tests/check_ausubel_clinching_budget_auctions.cpp LIBRARIES economics::ausubel_clinching_budget_auctions)
  calx_add_check(check_economics_rational_inattention_capacity SOURCES rational_inattention_capacity/tests/check_rational_inattention_capacity.cpp LIBRARIES economics::rational_inattention_capacity)
  calx_add_check(check_economics_herding_curie_weiss_magnetization SOURCES herding_curie_weiss_magnetization/tests/check_herding_curie_weiss_magnetization.cpp LIBRARIES economics::herding_curie_weiss_magnetization)
  calx_add_check(check_economics_differentiated_oligopoly_duality SOURCES differentiated_oligopoly_duality/tests/check_differentiated_oligopoly_duality.cpp LIBRARIES economics::differentiated_oligopoly_duality)
  calx_add_check(check_economics_sato_noether_growth_invariants SOURCES sato_noether_growth_invariants/tests/check_sato_noether_growth_invariants.cpp LIBRARIES economics::sato_noether_growth_invariants)
  calx_add_check(check_economics_bilateral_trade_impossibility SOURCES bilateral_trade_impossibility/tests/check_bilateral_trade_impossibility.cpp LIBRARIES economics::bilateral_trade_impossibility)
  calx_add_check(check_economics_first_passage_default_barrier SOURCES first_passage_default_barrier/tests/check_first_passage_default_barrier.cpp LIBRARIES economics::first_passage_default_barrier)
  calx_add_check(check_economics_renyi_tail_risk_aggregation SOURCES renyi_tail_risk_aggregation/tests/check_renyi_tail_risk_aggregation.cpp LIBRARIES economics::renyi_tail_risk_aggregation)
  calx_add_check(check_economics_kinetic_wealth_boltzmann_h SOURCES kinetic_wealth_boltzmann_h/tests/check_kinetic_wealth_boltzmann_h.cpp LIBRARIES economics::kinetic_wealth_boltzmann_h)
  calx_add_check(check_economics_rubinstein_subgame_bargaining SOURCES rubinstein_subgame_bargaining/tests/check_rubinstein_subgame_bargaining.cpp LIBRARIES economics::rubinstein_subgame_bargaining)
  calx_add_check(check_economics_stochastic_resonance_policy_signal SOURCES stochastic_resonance_policy_signal/tests/check_stochastic_resonance_policy_signal.cpp LIBRARIES economics::stochastic_resonance_policy_signal)
  calx_add_check(check_economics_hedge_regret_zero_sum_nash SOURCES hedge_regret_zero_sum_nash/tests/check_hedge_regret_zero_sum_nash.cpp LIBRARIES economics::hedge_regret_zero_sum_nash)
  calx_add_check(check_economics_spence_labor_credential_signaling SOURCES spence_labor_credential_signaling/tests/check_spence_labor_credential_signaling.cpp LIBRARIES economics::spence_labor_credential_signaling)
  calx_add_check(check_economics_irreversible_transition_cost_bounds SOURCES irreversible_transition_cost_bounds/tests/check_irreversible_transition_cost_bounds.cpp LIBRARIES economics::irreversible_transition_cost_bounds)
  calx_add_check(check_economics_vasicek_yield_curve_spectral SOURCES vasicek_yield_curve_spectral/tests/check_vasicek_yield_curve_spectral.cpp LIBRARIES economics::vasicek_yield_curve_spectral)
  calx_add_check(check_economics_kalman_macro_nowcasting_riccati SOURCES kalman_macro_nowcasting_riccati/tests/check_kalman_macro_nowcasting_riccati.cpp LIBRARIES economics::kalman_macro_nowcasting_riccati)
  calx_add_check(check_economics_adverse_selection_lemons_collapse SOURCES adverse_selection_lemons_collapse/tests/check_adverse_selection_lemons_collapse.cpp LIBRARIES economics::adverse_selection_lemons_collapse)
  calx_add_check(check_economics_goodwin_growth_cycle_invariant SOURCES goodwin_growth_cycle_invariant/tests/check_goodwin_growth_cycle_invariant.cpp LIBRARIES economics::goodwin_growth_cycle_invariant)
  calx_add_check(check_economics_blackwell_information_dominance SOURCES blackwell_information_dominance/tests/check_blackwell_information_dominance.cpp LIBRARIES economics::blackwell_information_dominance)
  calx_add_check(check_economics_kaldor_hopf_business_cycle SOURCES kaldor_hopf_business_cycle/tests/check_kaldor_hopf_business_cycle.cpp LIBRARIES economics::kaldor_hopf_business_cycle)
  calx_add_check(check_economics_value_of_side_information_kelly SOURCES value_of_side_information_kelly/tests/check_value_of_side_information_kelly.cpp LIBRARIES economics::value_of_side_information_kelly)
  calx_add_check(check_economics_markowitz_two_fund_separation SOURCES markowitz_two_fund_separation/tests/check_markowitz_two_fund_separation.cpp LIBRARIES economics::markowitz_two_fund_separation)
  calx_add_check(check_economics_black_scholes_greeks_pde SOURCES black_scholes_greeks_pde/tests/check_black_scholes_greeks_pde.cpp LIBRARIES economics::black_scholes_greeks_pde)
  calx_add_check(check_economics_distributional_js_regime_distance SOURCES distributional_js_regime_distance/tests/check_distributional_js_regime_distance.cpp LIBRARIES economics::distributional_js_regime_distance)
  calx_add_check(check_economics_abiotic_escape_counterflow SOURCES abiotic_escape_counterflow/tests/check_abiotic_escape_counterflow.cpp LIBRARIES economics::abiotic_escape_counterflow)
  calx_add_check(check_economics_sheaf_nash_obstruction SOURCES sheaf_nash_obstruction/tests/check_sheaf_nash_obstruction.cpp LIBRARIES economics::sheaf_nash_obstruction)
  calx_add_check(check_economics_hedonic_labor_housing_ot SOURCES hedonic_labor_housing_ot/tests/check_hedonic_labor_housing_ot.cpp LIBRARIES economics::hedonic_labor_housing_ot)
  calx_add_check(check_economics_finite_time_policy_jump_ot SOURCES finite_time_policy_jump_ot/tests/check_finite_time_policy_jump_ot.cpp LIBRARIES economics::finite_time_policy_jump_ot)
  calx_add_check(check_economics_evolutionary_ess_market_shares SOURCES evolutionary_ess_market_shares/tests/check_evolutionary_ess_market_shares.cpp LIBRARIES economics::evolutionary_ess_market_shares)
  calx_add_check(check_economics_f_divergence_ambiguity_pricing SOURCES f_divergence_ambiguity_pricing/tests/check_f_divergence_ambiguity_pricing.cpp LIBRARIES economics::f_divergence_ambiguity_pricing)
  calx_add_check(check_economics_tullock_rent_seeking_dissipation SOURCES tullock_rent_seeking_dissipation/tests/check_tullock_rent_seeking_dissipation.cpp LIBRARIES economics::tullock_rent_seeking_dissipation)
  calx_add_check(check_economics_james_stein_portfolio_shrinkage SOURCES james_stein_portfolio_shrinkage/tests/check_james_stein_portfolio_shrinkage.cpp LIBRARIES economics::james_stein_portfolio_shrinkage)
  calx_add_check(check_economics_auction_revenue_equivalence SOURCES auction_revenue_equivalence/tests/check_auction_revenue_equivalence.cpp LIBRARIES economics::auction_revenue_equivalence)
  calx_add_check(check_economics_ramsey_saddle_path_capital SOURCES ramsey_saddle_path_capital/tests/check_ramsey_saddle_path_capital.cpp LIBRARIES economics::ramsey_saddle_path_capital)
  calx_add_check(check_economics_fisher_efficiency_macro_est SOURCES fisher_efficiency_macro_est/tests/check_fisher_efficiency_macro_est.cpp LIBRARIES economics::fisher_efficiency_macro_est)
  calx_add_check(check_economics_gaussian_rate_distortion_pricing SOURCES gaussian_rate_distortion_pricing/tests/check_gaussian_rate_distortion_pricing.cpp LIBRARIES economics::gaussian_rate_distortion_pricing)
  calx_add_check(check_economics_merton_consumption_portfolio SOURCES merton_consumption_portfolio/tests/check_merton_consumption_portfolio.cpp LIBRARIES economics::merton_consumption_portfolio)
  calx_add_check(check_economics_causal_macro_impulse_response SOURCES causal_macro_impulse_response/tests/check_causal_macro_impulse_response.cpp LIBRARIES economics::causal_macro_impulse_response)
  calx_add_check(check_economics_nonconvex_market_convexification SOURCES nonconvex_market_convexification/tests/check_nonconvex_market_convexification.cpp LIBRARIES economics::nonconvex_market_convexification)
  calx_add_check(check_economics_certainty_equivalent_crra SOURCES certainty_equivalent_crra/tests/check_certainty_equivalent_crra.cpp LIBRARIES economics::certainty_equivalent_crra)
  calx_add_check(check_economics_logit_gibbs_discrete_choice SOURCES logit_gibbs_discrete_choice/tests/check_logit_gibbs_discrete_choice.cpp LIBRARIES economics::logit_gibbs_discrete_choice)
  calx_add_check(check_economics_leontief_input_output_multiplier SOURCES leontief_input_output_multiplier/tests/check_leontief_input_output_multiplier.cpp LIBRARIES economics::leontief_input_output_multiplier)
endif()
