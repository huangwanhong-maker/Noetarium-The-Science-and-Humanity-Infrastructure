# The physiology domain's C++: organisms as regulated systems (ADR 0061, ADR 0070, ADR 0284).
# Header-only; each module a target physiology::<module>:
#   circulation     Pries-Secomb Fahraeus-Lindqvist viscosity, exact Poiseuille-Hagen flow/pressure/shear solver directly on
#                   anatomy::vessels::Tree, Murray's Law optimality verification, 3-element arterial Windkessel, Moens-Korteweg PWV
#   respiration     alveolar gas equation, Hill & 4-site Adair-Klotz cooperative Hb-O2 binding with Bohr shift, Fick budget, Henderson-Hasselbalch
#   regulation      Bergman (1979) glucose-insulin minimal model (IVGTT), baroreflex feedback gain, Kleiber / WBE M^(3/4) scaling
#   plants          Farquhar-von Caemmerer-Berry (1980) C3 photosynthesis, Ball-Berry stomatal coupling, SPAC xylem hydraulics

cmake_minimum_required(VERSION 3.20)
project(physiology LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(PHYSIOLOGY_TOP_LEVEL ON)
else()
  set(PHYSIOLOGY_TOP_LEVEL OFF)
endif()
option(PHYSIOLOGY_CHECKS "Build the physiology domain's checks" ${PHYSIOLOGY_TOP_LEVEL})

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
    message(FATAL_ERROR "the physiology domain needs the foundations: build it inside Noetarium")
  endif()
endif()

if(PHYSIOLOGY_CHECKS)
  enable_testing()
endif()

function(physiology_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES;INCLUDES" ${ARGN})
  add_library(physiology_${name} INTERFACE)
  add_library(physiology::${name} ALIAS physiology_${name})
  target_include_directories(physiology_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include ${ARG_INCLUDES})
  target_compile_features(physiology_${name} INTERFACE cxx_std_20)
  target_link_libraries(physiology_${name} INTERFACE ${ARG_LIBRARIES})
  if(PHYSIOLOGY_CHECKS)
    calx_add_check(check_physiology_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES physiology::${name})
  endif()
endfunction()

physiology_module(circulation
  LIBRARIES calx::optimisation
  INCLUDES ${SCIENCE_ROOT}/domains/anatomy/vessels/include)
physiology_module(respiration)
physiology_module(regulation)
physiology_module(plants)
