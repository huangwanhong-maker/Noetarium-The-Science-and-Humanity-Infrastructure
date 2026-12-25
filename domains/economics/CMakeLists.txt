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
endif()
