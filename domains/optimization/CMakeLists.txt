# The optimization domain's C++ (ADR 0270): structured multi-objective optimization problem
# formulations, the `event-scheduling` subdomain, and its `travel-route` sub-subdomain.
# Header-only; targets:
#   optimization::problem                              Core multi-objective specs, Pareto dominance, utopia/knee analysis
#   optimization::event_scheduling                     Domain-agnostic discrete-event scheduling, decentralized costs, exact Pareto DP & exhaustive tree oracle
#   optimization::event_scheduling_travel_route        Spatial-temporal multi-modal travel route scheduling (MOTSP), gateway catchments G(A), 24h horizon scan, Phi(S)
#
# Field at height 0 on the foundations alone (module.json): calx (verification, random) and heuresis
# (multiobjective Pareto dominance), with morphe, physis and tyche added as heuresis requires.

cmake_minimum_required(VERSION 3.20)
project(optimization LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(OPTIMIZATION_TOP_LEVEL ON)
else()
  set(OPTIMIZATION_TOP_LEVEL OFF)
endif()
option(OPTIMIZATION_CHECKS "Build the optimization domain's checks" ${OPTIMIZATION_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
function(optimization_sibling directory target)
  if(NOT TARGET ${target})
    if(EXISTS ${SCIENCE_ROOT}/foundations/${directory}/CMakeLists.txt)
      add_subdirectory(${SCIENCE_ROOT}/foundations/${directory} ${CMAKE_CURRENT_BINARY_DIR}/${directory})
    else()
      message(FATAL_ERROR "the optimization domain needs the foundation ${directory}: build it inside Noetarium")
    endif()
  endif()
endfunction()
optimization_sibling(calx calx::verification)
optimization_sibling(morphe morphe::formal)
optimization_sibling(physis physis::units)
optimization_sibling(tyche tyche::probability)
optimization_sibling(heuresis heuresis::multiobjective)

if(NOT TARGET geodesy::geodesic)
  if(EXISTS ${SCIENCE_ROOT}/domains/geodesy/CMakeLists.txt)
    set(GEODESY_CHECKS OFF CACHE BOOL "" FORCE)
    add_subdirectory(${SCIENCE_ROOT}/domains/geodesy ${CMAKE_CURRENT_BINARY_DIR}/geodesy)
  else()
    message(FATAL_ERROR "the optimization travel-route sub-subdomain needs domains/geodesy inside Noetarium")
  endif()
endif()

if(OPTIMIZATION_CHECKS)
  enable_testing()
endif()

# Level 1 (Domain Core): optimization::problem
add_library(optimization_problem INTERFACE)
add_library(optimization::problem ALIAS optimization_problem)
target_include_directories(optimization_problem INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/problem/include)
target_compile_features(optimization_problem INTERFACE cxx_std_20)
target_link_libraries(optimization_problem INTERFACE heuresis::multiobjective)
if(OPTIMIZATION_CHECKS)
  calx_add_check(check_optimization_problem
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/problem/tests/check_problem.cpp
    LIBRARIES optimization::problem calx::random)
endif()

# Level 2 (Subdomain): optimization::event_scheduling
add_library(optimization_event_scheduling INTERFACE)
add_library(optimization::event_scheduling ALIAS optimization_event_scheduling)
target_include_directories(optimization_event_scheduling INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/event-scheduling/include)
target_compile_features(optimization_event_scheduling INTERFACE cxx_std_20)
target_link_libraries(optimization_event_scheduling INTERFACE optimization::problem calx::random)
if(OPTIMIZATION_CHECKS)
  calx_add_check(check_optimization_event_scheduling
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/event-scheduling/tests/check_event_scheduling.cpp
    LIBRARIES optimization::event_scheduling calx::random)
endif()

# Level 3 (Sub-subdomain): optimization::event_scheduling_travel_route
add_library(optimization_event_scheduling_travel_route INTERFACE)
add_library(optimization::event_scheduling_travel_route ALIAS optimization_event_scheduling_travel_route)
target_include_directories(optimization_event_scheduling_travel_route INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}/event-scheduling/travel-route/include)
target_compile_features(optimization_event_scheduling_travel_route INTERFACE cxx_std_20)
target_link_libraries(optimization_event_scheduling_travel_route INTERFACE optimization::event_scheduling geodesy::geodesic)
if(OPTIMIZATION_CHECKS)
  calx_add_check(check_optimization_travel_route
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/event-scheduling/travel-route/tests/check_travel_route.cpp
    LIBRARIES optimization::event_scheduling_travel_route calx::random)
endif()
