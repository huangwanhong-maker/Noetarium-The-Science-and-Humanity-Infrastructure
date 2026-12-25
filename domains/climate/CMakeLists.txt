# The climate domain's C++: the planet's energy balance with its ice–albedo feedback (energy_balance) and the overturning of an
# ocean basin in two boxes (overturning), the first models of the domain with folds in nature (ADR 0135). Header-only; each
# module a target climate::<module>. The classification of climates is provisional JavaScript (js/).
#
# The domain uses calx and physis, and kinesis (with morphe and tyche beneath it) in its checks, which read the models'
# records with kinesis's detectors of critical transitions. Inside Noetarium they are the sibling foundations, added here
# when no larger project has added them.

cmake_minimum_required(VERSION 3.20)
project(climate LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(CLIMATE_TOP_LEVEL ON)
else()
  set(CLIMATE_TOP_LEVEL OFF)
endif()
option(CLIMATE_CHECKS "Build the climate domain's checks" ${CLIMATE_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_FOUNDATIONS ${CMAKE_CURRENT_SOURCE_DIR}/../../foundations)
foreach(pair "calx;calx::verification" "morphe;morphe::topology" "physis;physis::dynamics" "tyche;tyche::probability" "kinesis;kinesis::kernel" "klimax;klimax::memory")
  list(GET pair 0 library)
  list(GET pair 1 target)
  if(NOT TARGET ${target})
    if(EXISTS ${SCIENCE_FOUNDATIONS}/${library}/CMakeLists.txt)
      add_subdirectory(${SCIENCE_FOUNDATIONS}/${library} ${CMAKE_CURRENT_BINARY_DIR}/${library})
    else()
      message(FATAL_ERROR "the climate domain needs ${library}: build it inside Noetarium")
    endif()
  endif()
endforeach()
if(CLIMATE_CHECKS)
  enable_testing()
endif()

foreach(module energy_balance overturning)
  add_library(climate_${module} INTERFACE)
  add_library(climate::${module} ALIAS climate_${module})
  target_include_directories(climate_${module} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${module}/include)
  target_compile_features(climate_${module} INTERFACE cxx_std_20)
  if(CLIMATE_CHECKS)
    calx_add_check(check_climate_${module} SOURCES ${module}/tests/check_${module}.cpp LIBRARIES climate::${module} kinesis::transitions)
  endif()
endforeach()

# Wave 2 climate modules (ADR 0195): potential/thermodynamic landscape, spherical geochem PDE &
# Turing patterns, multiscale climate memory & criticality masking, spatial/spectral/network RG,
# and weather/climate ensemble predictability & renormalized subgrid closure.
function(climate_add_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES" ${ARGN})
  add_library(climate_${name} INTERFACE)
  add_library(climate::${name} ALIAS climate_${name})
  target_include_directories(climate_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(climate_${name} INTERFACE cxx_std_20)
  if(ARG_LIBRARIES)
    target_link_libraries(climate_${name} INTERFACE ${ARG_LIBRARIES})
  endif()
  if(CLIMATE_CHECKS)
    calx_add_check(check_climate_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES climate::${name})
  endif()
endfunction()

climate_add_module(landscape)
climate_add_module(geochem_sphere)
climate_add_module(memory_lag LIBRARIES klimax::memory)
climate_add_module(renormalization LIBRARIES klimax::rg)
climate_add_module(predictability LIBRARIES calx::linalg calx::transforms)

# Wave 3 climate modules (ADR 0197): coupled tipping cascades & snowball loops,
# rate-induced tipping (R-tipping), optimal fingerprinting & AR(1) ToE attribution,
# and socio-ecological adaptation-lag dynamics with Neutrality Declaration s3.6 guardrail.
climate_add_module(cascades LIBRARIES klimax::cycles)
climate_add_module(rtipping)
climate_add_module(attribution)
climate_add_module(adaptation)
climate_add_module(two_layer)

# Daily station extremes, empirical adjustment and seasonal precipitation deficits.
climate_add_module(extremes)
climate_add_module(adjustment)
climate_add_module(drought LIBRARIES calx::special_functions tyche::probability)
climate_add_module(event_risk LIBRARIES calx::linalg calx::optimisation calx::random calx::special_functions)
climate_add_module(footprints LIBRARIES tyche::descriptive calx::random)
climate_add_module(reconstruction LIBRARIES tyche::assimilation)
climate_add_module(moisture LIBRARIES calx::linalg)
climate_add_module(humid_heat)

# Coupled ocean-atmosphere carbon/energy (standing on air_sea::fluxes), Jin (1997) ENSO recharge-discharge
# variability, and Berger (1978) / Berger-Loutre (1991) 800-kyr Milankovitch orbital forcing (ADR 0285).
if(NOT TARGET air_sea::fluxes)
  add_library(air_sea_fluxes_ext INTERFACE)
  target_include_directories(air_sea_fluxes_ext INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/../air-sea/fluxes/include)
  add_library(air_sea::fluxes ALIAS air_sea_fluxes_ext)
endif()
climate_add_module(coupled LIBRARIES air_sea::fluxes)
climate_add_module(variability)
climate_add_module(orbital_forcing)
climate_add_module(cryosphere)
if(CLIMATE_CHECKS)
  add_executable(example_climate_ghent EXCLUDE_FROM_ALL humid_heat/examples/ghent.cpp)
  target_link_libraries(example_climate_ghent PRIVATE climate::humid_heat)
  add_executable(example_climate_arctic EXCLUDE_FROM_ALL moisture/examples/arctic.cpp)
  target_link_libraries(example_climate_arctic PRIVATE climate::moisture)
  add_executable(example_climate_pacific EXCLUDE_FROM_ALL reconstruction/examples/pacific.cpp)
  target_link_libraries(example_climate_pacific PRIVATE climate::reconstruction)
  calx_add_check(check_climate_network SOURCES reconstruction/tests/check_design.cpp LIBRARIES climate::reconstruction)
endif()
if(CLIMATE_CHECKS)
  add_executable(example_climate_footprints EXCLUDE_FROM_ALL footprints/examples/contiguous.cpp)
  target_link_libraries(example_climate_footprints PRIVATE climate::footprints)
endif()
