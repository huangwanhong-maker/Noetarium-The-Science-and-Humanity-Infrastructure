# The microbiology domain's C++: bacterial growth laws, compositional microbiomes, phage-host dynamics, and within-host infection (ADR 0061, ADR 0284).
# Header-only; each module a target microbiology::<module>:
#   growth        Monod chemostat washout & optimal productivity, Scott-Hwa proteome allocation laws, Balaban persistence, exact Ma-Sandri-Sarkar Luria-Delbruck distribution
#   communities   Aitchison simplex geometry (closure, perturbation, powering, CLR, orthonormal Helmert ILR), Hill diversity, MacArthur-Marsland cross-feeding
#   phages        Levin-Stewart-Chao bacteria-phage chemostat dynamics, MOI-dependent phage lambda CI-Cro switch on cell_biology::regulation, CRISPR escape threshold
#   infection     Nowak-May within-host T-I-V viral dynamics & eradication efficacy threshold, Regoes Hill pharmacodynamics & Mutant Selection Window [MSC, MPC]

cmake_minimum_required(VERSION 3.20)
project(microbiology LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(MICROBIOLOGY_TOP_LEVEL ON)
else()
  set(MICROBIOLOGY_TOP_LEVEL OFF)
endif()
option(MICROBIOLOGY_CHECKS "Build the microbiology domain's checks" ${MICROBIOLOGY_TOP_LEVEL})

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
    message(FATAL_ERROR "the microbiology domain needs calx: build it inside Noetarium")
  endif()
endif()

if(MICROBIOLOGY_CHECKS)
  enable_testing()
endif()

function(microbiology_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES;INCLUDES" ${ARGN})
  add_library(microbiology_${name} INTERFACE)
  add_library(microbiology::${name} ALIAS microbiology_${name})
  target_include_directories(microbiology_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include ${ARG_INCLUDES})
  target_compile_features(microbiology_${name} INTERFACE cxx_std_20)
  target_link_libraries(microbiology_${name} INTERFACE ${ARG_LIBRARIES})
  if(MICROBIOLOGY_CHECKS)
    calx_add_check(check_microbiology_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES microbiology::${name})
  endif()
endfunction()

microbiology_module(growth)
microbiology_module(communities)
microbiology_module(phages INCLUDES ${SCIENCE_ROOT}/domains/cell-biology/regulation/include)
microbiology_module(infection)
microbiology_module(genomes)
