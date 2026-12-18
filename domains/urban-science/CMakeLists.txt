# The urban-science domain's C++: streets as open systems, after the user's Street Oceanography (ADR 0060).
# Header-only; each module a target urban::<module>:
#   street          the street system: holdings, uses and declared hours; terrain, its contractions and its
#                   dominance order; the length of the terrain and the compression ratio; the departure from
#                   mixing and its scales; the effective terrain in time; the visits of kinds of people;
#   rhythm          calendars as angles and the lattice of their combinations; records of counts in UTC and
#                   civil time; spectra against the integration null, lines read on the lattice, harmonic
#                   constants, selectivity, the civil share of the clock, bicoherence, the paper's Figure 1;
#   response        susceptibility to irregular and dated forcings; the comparison across a repeating alteration;
#   affinity        co-location of uses against free and terrain-stratified nulls; catalysis in space and time
#                   (the bridal store and the ring store); the spacing of clusters;
#   flow            the crowd as a kinematic wave under a rule that opens a carriageway; person-time; movement
#                   among places, its transit times and its circulation;
#   classification  the plane of compression and selectivity, and Clark and Evans's test;
#   landscape       a district as a regular cell complex with its geometry, stores and schema, the lane through a
#                   block as rewrites; the landscape running as a hybrid process on its strata, with its record,
#                   causal order and registry of events; its event skeleton composed from five parts and solved
#                   exactly; resources and what they conserve (ADR 0062);
#   maintenance     the deterioration of surfaces through classes of condition, fitted to their ratings at their
#                   ages; each surface a POMDP, the city their sum under a budget, planned by the Lagrangian bound
#                   (ADR 0071);
#   syntax          the street network as a geometric graph and the blocks as a 2-complex, for syntaxis's grammars; the configuration
#                   of streets (Space Syntax's integration and choice) on morphe's centralities
#                   (ADR 0083);
#   events          the record of a city's events; its event complex and refinement on morphe's worldline
#                   complexes, their cut at a date and their homology; a district's volumes and interfaces, its
#                   buildings (architecture) and its street and junction spaces joined as one network (ADR 0067);
#   section         a street's section along its length, between the faces that stand on it: width, enclosure, sky, strips, the sun on
#                   its footpaths and how high each building may rise (ADR 0098).
#
# The domain stands on architecture and the foundations (module.json; a bridge since ADR 0067): calx (signal,
# linalg, random), morphe (topology, formal), physis (continuum, statistical_mechanics, chemistry, discretisation,
# computational_geometry) and tyche (time_series, regression, spatial). Inside Noetarium they are
# the sibling domain and foundations, added here when no larger project has added them.

cmake_minimum_required(VERSION 3.20)
project(urban_science LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(URBAN_SCIENCE_TOP_LEVEL ON)
else()
  set(URBAN_SCIENCE_TOP_LEVEL OFF)
endif()
option(URBAN_SCIENCE_CHECKS "Build the urban-science domain's checks" ${URBAN_SCIENCE_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
if(NOT TARGET calx::verification)
  if(EXISTS ${SCIENCE_ROOT}/foundations/calx/CMakeLists.txt)
    add_subdirectory(${SCIENCE_ROOT}/foundations/calx ${CMAKE_CURRENT_BINARY_DIR}/calx)
  else()
    message(FATAL_ERROR "the urban-science domain needs the foundations: build it inside Noetarium")
  endif()
endif()
if(NOT TARGET morphe::topology)
  add_subdirectory(${SCIENCE_ROOT}/foundations/morphe ${CMAKE_CURRENT_BINARY_DIR}/morphe)
endif()
if(NOT TARGET physis::statistical_mechanics)
  add_subdirectory(${SCIENCE_ROOT}/foundations/physis ${CMAKE_CURRENT_BINARY_DIR}/physis)
endif()
if(NOT TARGET tyche::time_series)
  add_subdirectory(${SCIENCE_ROOT}/foundations/tyche ${CMAKE_CURRENT_BINARY_DIR}/tyche)
endif()
# nomos's agents (ADR 0071) carry the domain's agent-based models: walkers, households, owners and occupiers.
if(NOT TARGET nomos::agents)
  add_subdirectory(${SCIENCE_ROOT}/foundations/nomos ${CMAKE_CURRENT_BINARY_DIR}/nomos)
endif()
# The domain stands on architecture (module.json; ADR 0067): its buildings are volumes of the city's event spacetime.
if(NOT TARGET architecture::space)
  add_subdirectory(${SCIENCE_ROOT}/domains/architecture ${CMAKE_CURRENT_BINARY_DIR}/architecture)
endif()
# syntaxis (ADR 0083): the grammars of geometry and topology, which read street networks and blocks.
if(NOT TARGET syntaxis::simplicial)
  add_subdirectory(${SCIENCE_ROOT}/foundations/syntaxis ${CMAKE_CURRENT_BINARY_DIR}/syntaxis)
endif()
# peira (ADR 0087): what a change to the streets does, with its spillovers (interference).
if(NOT TARGET peira::interference)
  add_subdirectory(${SCIENCE_ROOT}/foundations/peira ${CMAKE_CURRENT_BINARY_DIR}/peira)
endif()
if(URBAN_SCIENCE_CHECKS)
  enable_testing()
endif()

function(urban_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES" ${ARGN})
  add_library(urban_${name} INTERFACE)
  add_library(urban::${name} ALIAS urban_${name})
  target_include_directories(urban_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(urban_${name} INTERFACE cxx_std_20)
  target_link_libraries(urban_${name} INTERFACE ${ARG_LIBRARIES})
  if(URBAN_SCIENCE_CHECKS)
    calx_add_check(check_urban_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES urban::${name})
  endif()
endfunction()

urban_module(street LIBRARIES physis::statistical_mechanics calx::linalg calx::random)
urban_module(rhythm LIBRARIES tyche::time_series calx::signal calx::random)
urban_module(response LIBRARIES urban::rhythm tyche::regression calx::random)
urban_module(affinity LIBRARIES tyche::spatial tyche::time_series physis::statistical_mechanics physis::chemistry calx::linalg)
urban_module(flow LIBRARIES urban::rhythm tyche::probability physis::continuum physis::statistical_mechanics physis::discretisation morphe::topology calx::linalg)
urban_module(classification LIBRARIES tyche::spatial)
urban_module(landscape LIBRARIES morphe::topology morphe::combinatorics morphe::formal physis::statistical_mechanics physis::dynamics physis::discretisation physis::computational_geometry physis::chemistry calx::linalg calx::random)
urban_module(events LIBRARIES urban::landscape architecture::space morphe::topology physis::computational_geometry physis::statistical_mechanics syntaxis::foams calx::random)
urban_module(maintenance LIBRARIES tyche::decision tyche::processes calx::random)
urban_module(movement LIBRARIES urban::flow urban::rhythm urban::response urban::events nomos::agents tyche::decision tyche::spatial calx::random)
urban_module(segregation LIBRARIES physis::statistical_mechanics nomos::measurement nomos::games morphe::combinatorics calx::linalg)
urban_module(housing LIBRARIES nomos::agents tyche::decision tyche::regression calx::random)
urban_module(occupancy LIBRARIES urban::events urban::affinity nomos::agents tyche::decision tyche::processes physis::statistical_mechanics calx::random)
urban_module(exposure LIBRARIES calx::verification)
urban_module(access LIBRARIES morphe::combinatorics nomos::measurement calx::verification)
urban_module(transit LIBRARIES urban::access calx::random)
urban_module(journeys LIBRARIES urban::access morphe::combinatorics)
urban_module(reliability LIBRARIES calx::random)
urban_module(bikeshare LIBRARIES calx::linalg tyche::processes)
urban_module(services LIBRARIES urban::access calx::linalg morphe::combinatorics nomos::measurement)
urban_module(openspace LIBRARIES urban::transit)
urban_module(shelter LIBRARIES peira::surveys)
urban_module(visitors LIBRARIES nomos::measurement)
urban_module(rentals LIBRARIES calx::verification)
urban_module(usage LIBRARIES calx::verification)
urban_module(syntax LIBRARIES urban::access morphe::combinatorics calx::scheduler syntaxis::induction syntaxis::derivation syntaxis::parsing syntaxis::stochastic syntaxis::simplicial)
urban_module(interventions LIBRARIES urban::access peira::interference calx::random)
urban_module(demand LIBRARIES tyche::spatial tyche::regression nomos::econometrics peira::design calx::random)
urban_module(luti LIBRARIES urban::housing nomos::interaction nomos::games calx::random)
urban_module(section LIBRARIES architecture::environment architecture::rules physis::computational_geometry)
urban_module(thermal LIBRARIES urban::section physis::radiation)
urban_module(heat_routes LIBRARIES urban::access urban::thermal morphe::combinatorics)
if(URBAN_SCIENCE_CHECKS)
  target_link_libraries(check_urban_reliability PRIVATE urban::transit)
  add_executable(example_urban_utrecht EXCLUDE_FROM_ALL reliability/examples/utrecht.cpp)
  target_link_libraries(example_urban_utrecht PRIVATE urban::reliability)
  add_executable(example_urban_dublin EXCLUDE_FROM_ALL bikeshare/examples/dublin.cpp)
  target_link_libraries(example_urban_dublin PRIVATE urban::bikeshare)
  add_executable(example_urban_rhode_island EXCLUDE_FROM_ALL segregation/examples/rhode_island.cpp)
  target_link_libraries(example_urban_rhode_island PRIVATE urban::segregation)
  foreach(topic assignment bounds change)
    calx_add_check(check_urban_segregation_${topic} SOURCES segregation/tests/check_${topic}.cpp LIBRARIES urban::segregation)
  endforeach()
  add_executable(example_urban_valencia EXCLUDE_FROM_ALL heat_routes/examples/valencia.cpp)
  target_link_libraries(example_urban_valencia PRIVATE urban::heat_routes)
  foreach(topic shade access)
    calx_add_check(check_urban_heat_routes_${topic} SOURCES heat_routes/tests/check_${topic}.cpp LIBRARIES urban::heat_routes)
  endforeach()
  target_compile_definitions(check_urban_maintenance PRIVATE URBAN_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/maintenance/tests/fixtures")
endif()
