# phainein: manifestation — the GR Manifestational IR, Representation Theory,
# Optional Compilation/Adapters, Dynamical Markers, Generativity, and Urban Field Theory.
#
# Header-only C++20, strictly pure (zero file/network/stdout I/O inside headers).
# Every module is a target phainein::<module>.

cmake_minimum_required(VERSION 3.20)
project(phainein VERSION 0.1.0 LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(PHAINEIN_TOP_LEVEL ON)
else()
  set(PHAINEIN_TOP_LEVEL OFF)
endif()
option(PHAINEIN_CHECKS "Build phainein's checks" ${PHAINEIN_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

function(phainein_sibling directory target)
  if(NOT TARGET ${target})
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../${directory}/CMakeLists.txt)
      add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../${directory} ${CMAKE_BINARY_DIR}/${directory})
    else()
      message(FATAL_ERROR "phainein needs ${directory}: build it inside the infrastructure (foundations/${directory}).")
    endif()
  endif()
endfunction()

phainein_sibling(calx calx::linalg)
phainein_sibling(morphe morphe::topology)
phainein_sibling(physis physis::gauge)
phainein_sibling(tyche tyche::descriptive)
phainein_sibling(syntaxis syntaxis::foams)
phainein_sibling(apodeixis apodeixis::kernel)
phainein_sibling(archeion archeion::fixity)

if(PHAINEIN_CHECKS)
  enable_testing()
endif()

function(phainein_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES;CHECK_LIBRARIES" ${ARGN})
  add_library(phainein_${name} INTERFACE)
  add_library(phainein::${name} ALIAS phainein_${name})
  target_include_directories(phainein_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(phainein_${name} INTERFACE cxx_std_20)
  target_link_libraries(phainein_${name} INTERFACE ${ARG_LIBRARIES})
  if(PHAINEIN_CHECKS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/tests/check_${name}.cpp)
    calx_add_check(check_phainein_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES phainein::${name} ${ARG_CHECK_LIBRARIES})
  endif()
endfunction()

phainein_module(ir LIBRARIES morphe::topology archeion::fixity)
phainein_module(rep LIBRARIES phainein::ir physis::gauge calx::linalg calx::random)
phainein_module(compile LIBRARIES phainein::rep syntaxis::foams)
phainein_module(markers LIBRARIES calx::linalg tyche::descriptive)
phainein_module(generativity LIBRARIES phainein::markers calx::linalg calx::random)
phainein_module(field LIBRARIES phainein::rep calx::random)
