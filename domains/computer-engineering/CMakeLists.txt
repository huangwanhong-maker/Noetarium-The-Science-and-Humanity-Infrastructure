# The computer-engineering domain's C++: machines described as data, simulated event by event with their energy, and carried
# toward hardware (ADR 0216, proposed), a field at height 0 on the foundations; neuromorphic machines first.
# Header-only; each module a target computer_engineering::<module>:
#   arithmetic    fixed-point formats (sQm.n, uQm.n), rounding (truncation, nearest-even, stochastic) and overflow (wrap, saturate)
#                 bit-exact on raw integers, held to morphe's exact rationals; linear-feedback shift registers and counter-based
#                 generators, the machine's own randomness
#   energy        actions and coefficient tables with their sources, grades and intervals; power states; the energy of a run as a
#                 measure on its counted actions and residence times, linear in the coefficients, with exact bounds, and its
#                 pushforwards onto any grouping of components
#   interconnect  meshes, dimension-order routing, multicast trees, channel dependency graphs and deadlock freedom (decided by
#                 morphe's acyclicity), packets, routers and links at the level of transactions on calx's discrete-event kernel
#   neuromorphic  neuron programs (a fixed-point language read by morphe's BNF reader, interpreted bit-exactly, priced by their
#                 operations), synapse rows and accumulators, the core at the level of arithmetic (L1) and of transactions (L2),
#                 the timestep and its barrier, the machine assembled on calx::simulation
#   description   the machine description: kinds, the mesh, clocks, technology and tables, the reference machine reference-1;
#                 noetarium.machine/1 written and read, and admitted by its claims

cmake_minimum_required(VERSION 3.20)
project(computer_engineering LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(COMPUTER_ENGINEERING_TOP_LEVEL ON)
else()
  set(COMPUTER_ENGINEERING_TOP_LEVEL OFF)
endif()
option(COMPUTER_ENGINEERING_CHECKS "Build the computer-engineering domain's checks" ${COMPUTER_ENGINEERING_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
function(computer_engineering_foundation directory target)
  if(NOT TARGET ${target})
    if(EXISTS ${SCIENCE_ROOT}/foundations/${directory}/CMakeLists.txt)
      add_subdirectory(${SCIENCE_ROOT}/foundations/${directory} ${CMAKE_BINARY_DIR}/${directory})
    else()
      message(FATAL_ERROR "the computer-engineering domain needs the foundation ${directory}: build it inside Noetarium")
    endif()
  endif()
endfunction()
computer_engineering_foundation(calx calx::simulation)
computer_engineering_foundation(morphe morphe::formal)
computer_engineering_foundation(symploke symploke::jsonld)

if(COMPUTER_ENGINEERING_CHECKS)
  enable_testing()
endif()

function(computer_engineering_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES;CHECK_LIBRARIES" ${ARGN})
  add_library(computer_engineering_${name} INTERFACE)
  add_library(computer_engineering::${name} ALIAS computer_engineering_${name})
  target_include_directories(computer_engineering_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(computer_engineering_${name} INTERFACE cxx_std_20)
  target_link_libraries(computer_engineering_${name} INTERFACE ${ARG_LIBRARIES})
  if(COMPUTER_ENGINEERING_CHECKS)
    calx_add_check(check_computer_engineering_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES computer_engineering::${name} calx::random ${ARG_CHECK_LIBRARIES})
    target_compile_definitions(check_computer_engineering_${name} PRIVATE COMPUTER_ENGINEERING_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
  endif()
endfunction()

computer_engineering_module(arithmetic CHECK_LIBRARIES morphe::arithmetic)
computer_engineering_module(energy)
computer_engineering_module(interconnect LIBRARIES computer_engineering::energy calx::simulation morphe::combinatorics)
computer_engineering_module(neuromorphic LIBRARIES computer_engineering::arithmetic computer_engineering::energy computer_engineering::interconnect morphe::formal calx::simulation)
computer_engineering_module(description LIBRARIES computer_engineering::neuromorphic symploke::jsonld)
