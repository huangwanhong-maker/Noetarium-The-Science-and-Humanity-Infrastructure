# Cell sheets, morphometrics and botanical growth.
cmake_minimum_required(VERSION 3.20)
project(developmental_biology LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(DEVELOPMENTAL_BIOLOGY_TOP_LEVEL ON)
else()
  set(DEVELOPMENTAL_BIOLOGY_TOP_LEVEL OFF)
endif()
option(DEVELOPMENTAL_BIOLOGY_CHECKS "Build developmental biology checks" ${DEVELOPMENTAL_BIOLOGY_TOP_LEVEL})
set(SCIENCE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
if(NOT TARGET calx::verification)
  add_subdirectory(${SCIENCE_ROOT}/foundations/calx ${CMAKE_CURRENT_BINARY_DIR}/calx)
endif()
if(NOT TARGET physis::computational_geometry)
  add_subdirectory(${SCIENCE_ROOT}/foundations/physis ${CMAKE_CURRENT_BINARY_DIR}/physis)
endif()
if(DEVELOPMENTAL_BIOLOGY_CHECKS)
  enable_testing()
endif()

function(developmental_biology_module name)
  add_library(developmental_biology_${name} INTERFACE)
  add_library(developmental_biology::${name} ALIAS developmental_biology_${name})
  target_include_directories(developmental_biology_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(developmental_biology_${name} INTERFACE cxx_std_20)
  target_link_libraries(developmental_biology_${name} INTERFACE ${ARGN})
  if(DEVELOPMENTAL_BIOLOGY_CHECKS)
    calx_add_check(check_developmental_biology_${name} SOURCES ${name}/tests/check_${name}.cpp
                   LIBRARIES developmental_biology::${name})
  endif()
endfunction()

developmental_biology_module(tissues physis::computational_geometry)
developmental_biology_module(growth calx::linalg)
developmental_biology_module(botany morphe::algebra physis::geometry)
if(DEVELOPMENTAL_BIOLOGY_CHECKS)
  calx_add_check(check_developmental_biology_deformation SOURCES growth/tests/check_deformation.cpp
                 LIBRARIES developmental_biology::growth)
  calx_add_check(check_developmental_biology_bilateral SOURCES growth/tests/check_bilateral.cpp
                 LIBRARIES developmental_biology::growth)
  calx_add_check(check_developmental_biology_trajectory SOURCES growth/tests/check_trajectory.cpp
                 LIBRARIES developmental_biology::growth)
  calx_add_check(check_developmental_biology_outlines SOURCES growth/tests/check_outlines.cpp
                 LIBRARIES developmental_biology::growth)
endif()
