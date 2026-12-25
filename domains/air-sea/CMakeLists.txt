# The air-sea bridge's C++: turbulent momentum/heat/freshwater/CO2 fluxes and surface gravity waves (ADR 0007, ADR 0284).
# Header-only; each module a target air_sea::<module>:
#   fluxes    COARE 3.5 Monin-Obukhov iterative bulk fluxes, Weiss (1974) CO2 solubility, Wanninkhof (2014) CO2 gas exchange
#   waves     exact finite-depth linear dispersion solver, group velocity & shoaling, JONSWAP / Pierson-Moskowitz spectra, Stokes drift

cmake_minimum_required(VERSION 3.20)
project(air_sea LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(AIR_SEA_TOP_LEVEL ON)
else()
  set(AIR_SEA_TOP_LEVEL OFF)
endif()
option(AIR_SEA_CHECKS "Build the air-sea domain's checks" ${AIR_SEA_TOP_LEVEL})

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
    message(FATAL_ERROR "the air-sea domain needs calx: build it inside Noetarium")
  endif()
endif()

if(AIR_SEA_CHECKS)
  enable_testing()
endif()

function(air_sea_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES" ${ARGN})
  add_library(air_sea_${name} INTERFACE)
  add_library(air_sea::${name} ALIAS air_sea_${name})
  target_include_directories(air_sea_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(air_sea_${name} INTERFACE cxx_std_20)
  target_link_libraries(air_sea_${name} INTERFACE ${ARG_LIBRARIES})
  if(AIR_SEA_CHECKS)
    calx_add_check(check_air_sea_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES air_sea::${name})
  endif()
endfunction()

air_sea_module(fluxes)
air_sea_module(waves)
