# The legislation domain's C++: treaty interpretation, multilingual authentication, and legislative/protocol drafting
# impact analysis (ADR 0185). Header-only C++20; each module is a target legislation::<module>:
#   treaties  multilingual treaty sites (VCLT Arts. 31-33), rival doctrinal interpretation packages, normative subsumption
#             on maritime feature profiles (UNCLOS Art. 121(3)), sheaf gluing & Čech H¹ obstructions, procedural evidence
#             noncommutativity & coarsest stable refinement, joint realisable archives, epistemic procedural trajectories,
#             and Lean 4 obligation emission
#   drafting  versioned legislative/treaty amendment proposals and multi-dimensional impact analysis (normative standing
#             diffs, disturbed interpretive assumptions, legacy record sufficiency & H/~ schema impact, multilingual sheaf
#             gluing shifts, stakeholder voice trajectory diffs, and policy::change causal chain appraisal)
#   scrutiny  a law and its variants read under declared strategies of emergence (readings, then regimes of conduct), measured into
#             declared spaces and compared only as their algebra licenses; loopholes by counterfactual closing (ADR 0211)
#   humanitarian  pure C++20 humanitarian-law, survival-margin, epistemic-bias, compound-harm 2-complex, regional-historical
#                 meta-legislation, and Paper 4E urban empathy field formalism with §3.6 Care-Ethics Firewall (ADR 0196)
#
# Height-1 bridge over domains `law` and `policy` (module.json), standing on the pure C++20 foundations.

cmake_minimum_required(VERSION 3.20)
project(legislation VERSION 0.1.0 LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(LEGISLATION_TOP_LEVEL ON)
else()
  set(LEGISLATION_TOP_LEVEL OFF)
endif()
option(LEGISLATION_CHECKS "Build the legislation domain's checks" ${LEGISLATION_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

function(legislation_foundation directory target)
  if(NOT TARGET ${target})
    if(EXISTS ${SCIENCE_ROOT}/foundations/${directory}/CMakeLists.txt)
      add_subdirectory(${SCIENCE_ROOT}/foundations/${directory} ${CMAKE_BINARY_DIR}/foundations_${directory})
    else()
      message(FATAL_ERROR "domains/legislation needs foundation ${directory}: build inside Noetarium")
    endif()
  endif()
endfunction()

function(legislation_domain directory target)
  if(NOT TARGET ${target})
    if(EXISTS ${SCIENCE_ROOT}/domains/${directory}/CMakeLists.txt)
      add_subdirectory(${SCIENCE_ROOT}/domains/${directory} ${CMAKE_BINARY_DIR}/domains_${directory})
    else()
      message(FATAL_ERROR "domains/legislation needs domain ${directory}: build inside Noetarium")
    endif()
  endif()
endfunction()

legislation_foundation(calx calx::verification)
legislation_foundation(morphe morphe::combinatorics)
legislation_foundation(apodeixis apodeixis::lean)
legislation_foundation(kategoria kategoria::lean)
legislation_foundation(archeion archeion::fixity)
legislation_foundation(hermeneia hermeneia::lean_bridge)
legislation_foundation(nomos nomos::games)
legislation_domain(law law::norms)
legislation_domain(policy policy::change)

if(LEGISLATION_CHECKS)
  enable_testing()
endif()

function(legislation_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES;CHECK_LIBRARIES" ${ARGN})
  add_library(legislation_${name} INTERFACE)
  add_library(legislation::${name} ALIAS legislation_${name})
  target_include_directories(legislation_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(legislation_${name} INTERFACE cxx_std_20)
  target_link_libraries(legislation_${name} INTERFACE ${ARG_LIBRARIES})
  if(LEGISLATION_CHECKS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/tests/check_${name}.cpp)
    calx_add_check(check_legislation_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES legislation::${name} ${ARG_CHECK_LIBRARIES})
  endif()
endfunction()

legislation_module(treaties LIBRARIES law::norms law::sources law::facts hermeneia::lean_bridge hermeneia::reasoner)
legislation_module(drafting LIBRARIES legislation::treaties policy::change)
legislation_module(humanitarian)
legislation_module(scrutiny LIBRARIES hermeneia::evaluation nomos::games apodeixis::interpretation archeion::fixity)
