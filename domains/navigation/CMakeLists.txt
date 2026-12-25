# The navigation bridge's C++: the catalogue of frames of the Solar System (frames), joining
# astronomy's ephemerides and rotations, metrology's time scales and Earth orientation, and
# geodesy's figure of the Earth in one frame graph. Header-only; each module a target
# navigation::<module>.
#
# The bridge stands on astronomy, geodesy and geography (and through them metrology), and uses
# physis and calx. Its checks read the kernels and the Earth orientation from the infrastructure's
# data cache (jpl-de440s, naif-lunar-frames, iers-eop) and skip what is missing.

cmake_minimum_required(VERSION 3.20)
project(navigation LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(NAVIGATION_TOP_LEVEL ON)
else()
  set(NAVIGATION_TOP_LEVEL OFF)
endif()
option(NAVIGATION_CHECKS "Build the navigation bridge's checks" ${NAVIGATION_TOP_LEVEL})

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
    message(FATAL_ERROR "the navigation bridge needs calx and physis: build it inside Noetarium")
  endif()
endif()
if(NOT TARGET morphe::topology)
  add_subdirectory(${SCIENCE_ROOT}/foundations/morphe ${CMAKE_CURRENT_BINARY_DIR}/morphe)
endif()
if(NOT TARGET physis::geometry)
  add_subdirectory(${SCIENCE_ROOT}/foundations/physis ${CMAKE_CURRENT_BINARY_DIR}/physis)
endif()
if(NOT TARGET tyche::probability)
  add_subdirectory(${SCIENCE_ROOT}/foundations/tyche ${CMAKE_CURRENT_BINARY_DIR}/tyche)
endif()
if(NOT TARGET heuresis::search)
  add_subdirectory(${SCIENCE_ROOT}/foundations/heuresis ${CMAKE_CURRENT_BINARY_DIR}/heuresis)
endif()
# The domains beneath, in their order, when no larger project has added them.
if(NOT TARGET metrology::frames)
  add_subdirectory(${SCIENCE_ROOT}/domains/metrology ${CMAKE_CURRENT_BINARY_DIR}/metrology)
endif()
if(NOT TARGET geodesy::figure)
  add_subdirectory(${SCIENCE_ROOT}/domains/geodesy ${CMAKE_CURRENT_BINARY_DIR}/geodesy)
endif()
if(NOT TARGET astronomy::rotation)
  add_subdirectory(${SCIENCE_ROOT}/domains/astronomy ${CMAKE_CURRENT_BINARY_DIR}/astronomy)
endif()
if(NAVIGATION_CHECKS)
  enable_testing()
endif()

# orbits: two-line element sets, the SGP4/SDP4 propagator and the TEME frame.
add_library(navigation_orbits INTERFACE)
add_library(navigation::orbits ALIAS navigation_orbits)
target_include_directories(navigation_orbits INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/orbits/include)
target_compile_features(navigation_orbits INTERFACE cxx_std_20)
target_link_libraries(navigation_orbits INTERFACE metrology::frames metrology::time physis::geometry)

# frames: the catalogue of the Solar System's frames (and the Galaxy's), places on the Earth and the Moon,
# and addresses: the language of points of spacetime, read and answered in any frame and chart.
add_library(navigation_frames INTERFACE)
add_library(navigation::frames ALIAS navigation_frames)
target_include_directories(navigation_frames INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/frames/include)
target_compile_features(navigation_frames INTERFACE cxx_std_20)
target_link_libraries(navigation_frames INTERFACE metrology::frames geodesy::figure geodesy::projection astronomy::rotation physis::mechanics navigation::orbits)

if(NAVIGATION_CHECKS)
  calx_add_check(check_navigation_sgp4 SOURCES orbits/tests/check_sgp4.cpp LIBRARIES navigation::orbits)
  target_compile_definitions(check_navigation_sgp4 PRIVATE NAVIGATION_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
  calx_add_check(check_navigation_catalogue SOURCES frames/tests/check_catalogue.cpp LIBRARIES navigation::frames)
  calx_add_check(check_navigation_stellar_orbit SOURCES frames/tests/check_stellar_orbit.cpp
                 LIBRARIES navigation::frames astronomy::astrometry astronomy::stellar_dynamics)
  target_compile_definitions(check_navigation_catalogue PRIVATE NAVIGATION_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
  calx_add_check(check_navigation_address SOURCES frames/tests/check_address.cpp LIBRARIES navigation::frames)
  target_compile_definitions(check_navigation_address PRIVATE NAVIGATION_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
                             NAVIGATION_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
endif()

# vehicle: a vehicle's frames: the aerospace Euler angles, body rates, ground speed, track and flight
# path, air data, the body frame on the Earth.
add_library(navigation_vehicle INTERFACE)
add_library(navigation::vehicle ALIAS navigation_vehicle)
target_include_directories(navigation_vehicle INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/vehicle/include)
target_compile_features(navigation_vehicle INTERFACE cxx_std_20)
target_link_libraries(navigation_vehicle INTERFACE geodesy::figure physis::geometry)

if(NAVIGATION_CHECKS)
  calx_add_check(check_navigation_vehicle SOURCES vehicle/tests/check_attitude.cpp LIBRARIES navigation::vehicle calx::random)
endif()

# satellites: orbits about the Earth designed, moved under what acts on them, seen from the ground, met by others and found from
# tracking (ADR 0254).
add_library(navigation_satellites INTERFACE)
add_library(navigation::satellites ALIAS navigation_satellites)
target_include_directories(navigation_satellites INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/satellites/include)
target_compile_features(navigation_satellites INTERFACE cxx_std_20)
target_link_libraries(navigation_satellites INTERFACE navigation::frames geodesy::figure astronomy::ephemerides physis::mechanics physis::gravitation physis::dynamics
                      tyche::probability tyche::assimilation calx::differentiation calx::linalg calx::optimisation calx::solvers)

if(NAVIGATION_CHECKS)
  calx_add_check(check_navigation_short_arc SOURCES satellites/tests/check_short_arc.cpp LIBRARIES navigation::satellites)
  target_compile_definitions(check_navigation_short_arc PRIVATE NAVIGATION_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
  calx_add_check(check_navigation_satellites SOURCES satellites/tests/check_satellites.cpp LIBRARIES navigation::satellites navigation::orbits calx::random)
  target_compile_definitions(check_navigation_satellites PRIVATE NAVIGATION_ROOT="${CMAKE_CURRENT_SOURCE_DIR}" NAVIGATION_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
endif()

# interplanetary: transfers between the planets on their own ephemeris, porkchops, and tours by flybys with their search (ADR 0254).
add_library(navigation_interplanetary INTERFACE)
add_library(navigation::interplanetary ALIAS navigation_interplanetary)
target_include_directories(navigation_interplanetary INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/interplanetary/include)
target_compile_features(navigation_interplanetary INTERFACE cxx_std_20)
target_link_libraries(navigation_interplanetary INTERFACE astronomy::ephemerides physis::mechanics physis::geometry physis::gravitation heuresis::search heuresis::strategies)

if(NAVIGATION_CHECKS)
  calx_add_check(check_navigation_encounter SOURCES interplanetary/tests/check_encounter.cpp LIBRARIES navigation::interplanetary)
  target_compile_definitions(check_navigation_encounter PRIVATE NAVIGATION_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
  calx_add_check(check_navigation_interplanetary SOURCES interplanetary/tests/check_interplanetary.cpp LIBRARIES navigation::interplanetary metrology::time calx::solvers)
  calx_add_check(check_navigation_low_thrust SOURCES interplanetary/tests/check_low_thrust.cpp LIBRARIES navigation::interplanetary metrology::time)
  target_compile_definitions(check_navigation_low_thrust PRIVATE NAVIGATION_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_definitions(check_navigation_interplanetary PRIVATE NAVIGATION_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# cislunar: motion among the Earth, the Moon, the Sun and the planets as they are, and the restricted problem's orbits carried into it (ADR 0254).
add_library(navigation_cislunar INTERFACE)
add_library(navigation::cislunar ALIAS navigation_cislunar)
target_include_directories(navigation_cislunar INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cislunar/include)
target_compile_features(navigation_cislunar INTERFACE cxx_std_20)
target_link_libraries(navigation_cislunar INTERFACE astronomy::ephemerides physis::dynamics physis::mechanics calx::solvers calx::linalg)

if(NAVIGATION_CHECKS)
  calx_add_check(check_navigation_stationkeeping SOURCES cislunar/tests/check_stationkeeping.cpp LIBRARIES navigation::cislunar)
  calx_add_check(check_navigation_constrained SOURCES cislunar/tests/check_constrained.cpp LIBRARIES navigation::cislunar)
  calx_add_check(check_navigation_cislunar SOURCES cislunar/tests/check_cislunar.cpp LIBRARIES navigation::cislunar navigation::interplanetary metrology::time)
  target_compile_definitions(check_navigation_cislunar PRIVATE NAVIGATION_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# charts: great-circle orthodromes, Mercator Gudermannian latitude, and constant-bearing rhumb lines (ADR 0289).
add_library(navigation_charts INTERFACE)
add_library(navigation::charts ALIAS navigation_charts)
target_include_directories(navigation_charts INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/charts/include)
target_compile_features(navigation_charts INTERFACE cxx_std_20)

if(NAVIGATION_CHECKS)
  calx_add_check(check_navigation_charts SOURCES charts/tests/check_charts.cpp LIBRARIES navigation::charts)
endif()
