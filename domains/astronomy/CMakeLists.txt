# The astronomy domain's C++: the JPL ephemerides and binary orientation kernels (ephemerides),
# the rotation of the bodies, the IAU models and the Moon's DE440 frames (rotation), and planets that
# cross the discs of their stars, looked for in light curves (transits, ADR 0249), the grey surface of a star
# and what is left of stars, white dwarfs and neutron stars (stars, ADR 0251), and the shadows of black holes
# (black_holes, ADR 0251).
# Header-only; each module a target astronomy::<module>.
#
# The domain uses physis (rotations and rigid motions, physis::geometry), tyche (the search for periodic
# dips, the running median, intervals), physis's gravitation, thermodynamics and radiation (stars, black_holes)
# and calx (quadrature, random streams, the report of its checks); it
# may use metrology and geodesy beneath it. Its checks read the kernels from the infrastructure's data
# cache (jpl-de440s, naif-lunar-frames) and skip what is missing.

cmake_minimum_required(VERSION 3.20)
project(astronomy LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(ASTRONOMY_TOP_LEVEL ON)
else()
  set(ASTRONOMY_TOP_LEVEL OFF)
endif()
option(ASTRONOMY_CHECKS "Build the astronomy domain's checks" ${ASTRONOMY_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_FOUNDATIONS ${CMAKE_CURRENT_SOURCE_DIR}/../../foundations)
if(NOT TARGET calx::verification)
  if(EXISTS ${SCIENCE_FOUNDATIONS}/calx/CMakeLists.txt)
    add_subdirectory(${SCIENCE_FOUNDATIONS}/calx ${CMAKE_CURRENT_BINARY_DIR}/calx)
  else()
    message(FATAL_ERROR "the astronomy domain needs calx and physis: build it inside Noetarium")
  endif()
endif()
if(NOT TARGET morphe::topology)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/morphe ${CMAKE_CURRENT_BINARY_DIR}/morphe)
endif()
if(NOT TARGET physis::geometry)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/physis ${CMAKE_CURRENT_BINARY_DIR}/physis)
endif()
if(NOT TARGET tyche::time_series)
  add_subdirectory(${SCIENCE_FOUNDATIONS}/tyche ${CMAKE_CURRENT_BINARY_DIR}/tyche)
endif()
if(ASTRONOMY_CHECKS)
  enable_testing()
endif()

# ephemerides: DAF files, SPK ephemerides (types 2 and 3), binary PCK orientation (type 2), bodies.
add_library(astronomy_ephemerides INTERFACE)
add_library(astronomy::ephemerides ALIAS astronomy_ephemerides)
target_include_directories(astronomy_ephemerides INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/ephemerides/include)
target_compile_features(astronomy_ephemerides INTERFACE cxx_std_20)
target_link_libraries(astronomy_ephemerides INTERFACE physis::geometry)

# rotation: the IAU rotation models of the Sun, the Moon and the planets; the Moon's DE440 frames.
add_library(astronomy_rotation INTERFACE)
add_library(astronomy::rotation ALIAS astronomy_rotation)
target_include_directories(astronomy_rotation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/rotation/include)
target_link_libraries(astronomy_rotation INTERFACE astronomy::ephemerides physis::geometry)

# transits: the geometry and the light of a transit; light curves flattened; the search for planets, what a
# signal must pass, and what the search misses, measured by planets put in.
add_library(astronomy_transits INTERFACE)
add_library(astronomy::transits ALIAS astronomy_transits)
target_include_directories(astronomy_transits INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/transits/include)
target_compile_features(astronomy_transits INTERFACE cxx_std_20)
target_link_libraries(astronomy_transits INTERFACE tyche::time_series tyche::probability calx::quadrature calx::random calx::scheduler)

# stars: the grey surface of a star and its limb; what is left of stars, held up by degenerate matter: white
# dwarfs, and neutron stars on the piecewise polytropes of Read et al. (2009).
add_library(astronomy_stars INTERFACE)
add_library(astronomy::stars ALIAS astronomy_stars)
target_include_directories(astronomy_stars INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/stars/include)
target_compile_features(astronomy_stars INTERFACE cxx_std_20)
target_link_libraries(astronomy_stars INTERFACE physis::gravitation physis::thermodynamics physis::radiation)

# black_holes: the shadows of Kerr black holes on the sky, and the two that have been imaged.
add_library(astronomy_black_holes INTERFACE)
add_library(astronomy::black_holes ALIAS astronomy_black_holes)
target_include_directories(astronomy_black_holes INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/black_holes/include)
target_compile_features(astronomy_black_holes INTERFACE cxx_std_20)
target_link_libraries(astronomy_black_holes INTERFACE physis::gravitation)

if(ASTRONOMY_CHECKS)
  calx_add_check(check_astronomy_ephemerides SOURCES ephemerides/tests/check_ephemerides.cpp LIBRARIES astronomy::rotation)
  target_compile_definitions(check_astronomy_ephemerides PRIVATE ASTRONOMY_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
  foreach(check light light_curve search injection)
    calx_add_check(check_astronomy_transits_${check} SOURCES transits/tests/check_${check}.cpp LIBRARIES astronomy::transits)
    target_compile_definitions(check_astronomy_transits_${check} PRIVATE TRANSITS_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/transits/tests/fixtures" SCIENCE_DATA="${CMAKE_CURRENT_SOURCE_DIR}/../../data/cache")
  endforeach()
  foreach(check white_dwarfs neutron_stars)
    calx_add_check(check_astronomy_stars_${check} SOURCES stars/tests/check_${check}.cpp LIBRARIES astronomy::stars)
    target_compile_definitions(check_astronomy_stars_${check} PRIVATE STARS_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/stars/tests/fixtures")
  endforeach()
  calx_add_check(check_astronomy_stars_atmospheres SOURCES stars/tests/check_atmospheres.cpp LIBRARIES astronomy::stars astronomy::transits)
  calx_add_check(check_astronomy_black_holes_shadows SOURCES black_holes/tests/check_shadows.cpp LIBRARIES astronomy::black_holes)
endif()
