# The cell-biology domain's C++: the cell as a regulated, signalling, metabolic, excitable, dividing system (ADR 0061, ADR 0284).
# Header-only; each module a target cell_biology::<module>:
#   regulation      Thomas's signed circuit rules, Gardner toggle switch, Elowitz repressilator, exact telegraph bursting + SSA, Boolean attractors
#   signalling      Goldbeter-Koshland ultrasensitivity, Huang-Ferrell 3-tier MAPK cascade, Barkai-Leibler perfect adaptation, Milo FFL motifs
#   metabolism      stoichiometric conservation laws ker(S^T), two-phase Simplex Flux Balance Analysis (FBA), core bioenergetics, and ADR 0279 UTP->5'-expansion bridge
#   membranes       exact Nernst & Goldman-Hodgkin-Katz potentials, Boyle-van 't Hoff osmosis, Hodgkin-Huxley (1952) biophysical action potential
#   cycle           Tyson-Novák eukaryotic CDK1-APC/C mitotic oscillator with DNA-damage checkpoint arrest, Sizer/Adder/Timer size homeostasis

cmake_minimum_required(VERSION 3.20)
project(cell_biology LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(CELL_BIOLOGY_TOP_LEVEL ON)
else()
  set(CELL_BIOLOGY_TOP_LEVEL OFF)
endif()
option(CELL_BIOLOGY_CHECKS "Build the cell-biology domain's checks" ${CELL_BIOLOGY_TOP_LEVEL})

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
    message(FATAL_ERROR "the cell-biology domain needs the foundations: build it inside Noetarium")
  endif()
endif()

if(CELL_BIOLOGY_CHECKS)
  enable_testing()
endif()

function(cell_biology_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES;INCLUDES" ${ARGN})
  add_library(cell_biology_${name} INTERFACE)
  add_library(cell_biology::${name} ALIAS cell_biology_${name})
  target_include_directories(cell_biology_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include ${ARG_INCLUDES})
  target_compile_features(cell_biology_${name} INTERFACE cxx_std_20)
  target_link_libraries(cell_biology_${name} INTERFACE ${ARG_LIBRARIES})
  if(CELL_BIOLOGY_CHECKS)
    calx_add_check(check_cell_biology_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES cell_biology::${name})
  endif()
endfunction()

cell_biology_module(regulation)
cell_biology_module(signalling)
cell_biology_module(metabolism INCLUDES ${SCIENCE_ROOT}/domains/genomics/regulation/include)
cell_biology_module(membranes)
cell_biology_module(cycle)
cell_biology_module(mechanics)
