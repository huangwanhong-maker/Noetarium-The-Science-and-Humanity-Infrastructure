# The molecular-science domain's C++: molecules as graphs, and as words of simplices.
# Header-only; each module a target molecular_science::<module>:
#   graphs          atoms, bonds and valence; SMILES read and written; Kekulé forms, a canonical one among them; a key that the
#                   placing of a ring's double bonds does not change; formulae
#   syntax          a molecule as a stacked word of syntaxis (atoms as apexes of cones over vertices, edges and triangles; bonds and
#                   virtual edges), the alphabet and the capacity that make a word a molecule, and the word read back
#
# The domain stands on the foundations alone (module.json): morphe (canonical labellings, blocks, elimination orders), syntaxis
# (stacked words and their grammar) and calx (verification, random streams). Inside Noetarium they are the sibling foundations,
# added here when no larger project has added them.

cmake_minimum_required(VERSION 3.20)
project(molecular_science LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(MOLECULAR_SCIENCE_TOP_LEVEL ON)
else()
  set(MOLECULAR_SCIENCE_TOP_LEVEL OFF)
endif()
option(MOLECULAR_SCIENCE_CHECKS "Build the molecular-science domain's checks" ${MOLECULAR_SCIENCE_TOP_LEVEL})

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
    message(FATAL_ERROR "the molecular-science domain needs the foundations: build it inside Noetarium")
  endif()
endif()
if(NOT TARGET morphe::combinatorics)
  add_subdirectory(${SCIENCE_ROOT}/foundations/morphe ${CMAKE_CURRENT_BINARY_DIR}/morphe)
endif()
if(NOT TARGET physis::computational_geometry)
  add_subdirectory(${SCIENCE_ROOT}/foundations/physis ${CMAKE_CURRENT_BINARY_DIR}/physis)
endif()
if(NOT TARGET syntaxis::stacked)
  add_subdirectory(${SCIENCE_ROOT}/foundations/syntaxis ${CMAKE_CURRENT_BINARY_DIR}/syntaxis)
endif()

if(MOLECULAR_SCIENCE_CHECKS)
  enable_testing()
endif()

function(molecular_science_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES" ${ARGN})
  add_library(molecular_science_${name} INTERFACE)
  add_library(molecular_science::${name} ALIAS molecular_science_${name})
  target_include_directories(molecular_science_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(molecular_science_${name} INTERFACE cxx_std_20)
  target_link_libraries(molecular_science_${name} INTERFACE ${ARG_LIBRARIES})
  if(MOLECULAR_SCIENCE_CHECKS)
    calx_add_check(check_molecular_science_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES molecular_science::${name})
    target_compile_definitions(check_molecular_science_${name} PRIVATE MOLECULAR_SCIENCE_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/${name}/tests/fixtures"
                               MOLECULAR_SCIENCE_DOMAIN="${CMAKE_CURRENT_SOURCE_DIR}")
  endif()
endfunction()

molecular_science_module(graphs LIBRARIES morphe::combinatorics)
molecular_science_module(syntax LIBRARIES molecular_science::graphs syntaxis::stacked calx::random)

molecular_science_module(geometry LIBRARIES molecular_science::graphs calx::linalg calx::optimisation)
molecular_science_module(dynamics LIBRARIES molecular_science::geometry calx::integrators)
molecular_science_module(mechanics LIBRARIES molecular_science::geometry)
molecular_science_module(sampling LIBRARIES molecular_science::geometry)
molecular_science_module(electronic LIBRARIES calx::linalg molecular_science::graphs)
molecular_science_module(thermochemistry LIBRARIES physis::units calx::optimisation)
molecular_science_module(dft LIBRARIES molecular_science::electronic calx::quadrature)
molecular_science_module(learned LIBRARIES molecular_science::geometry calx::linalg)
molecular_science_module(quantum_dynamics LIBRARIES molecular_science::dft molecular_science::dynamics)
molecular_science_module(pathways LIBRARIES molecular_science::geometry)
