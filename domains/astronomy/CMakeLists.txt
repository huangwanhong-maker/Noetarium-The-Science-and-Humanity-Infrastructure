# Astronomy's header-only C++20 modules each export an astronomy::<module> target.
# See README.md for the inventory, dependencies and data products. Checks report
# skipped comparisons when the relevant kernels, tables or catalogues are absent.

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

# nuclear: the light nuclides, the reactions among them by REACLIB's rates, and networks of them.
add_library(astronomy_nuclear INTERFACE)
add_library(astronomy::nuclear ALIAS astronomy_nuclear)
target_include_directories(astronomy_nuclear INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/nuclear/include)
target_compile_features(astronomy_nuclear INTERFACE cxx_std_20)
target_link_libraries(astronomy_nuclear INTERFACE physis::chemistry physis::thermodynamics physis::units calx::linalg)

# The evolution and opacity headers use the reaction network, mixing length and tabulated opacities.
target_link_libraries(astronomy_stars INTERFACE astronomy::nuclear physis::continuum calx::approximation calx::quadrature
                      calx::linalg calx::scheduler calx::solvers)

# cosmology: what our universe holds and how it expanded; recombination; the waves of light and matter; matter's
# spectrum, its haloes and its clumping; the spectra of the microwave background and its lensing.
add_library(astronomy_cosmology INTERFACE)
add_library(astronomy::cosmology ALIAS astronomy_cosmology)
target_include_directories(astronomy_cosmology INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cosmology/include)
target_compile_features(astronomy_cosmology INTERFACE cxx_std_20)
target_link_libraries(astronomy_cosmology INTERFACE astronomy::nuclear physis::gravitation physis::computational_geometry physis::thermodynamics physis::radiation calx::approximation calx::integrators calx::linalg calx::quadrature calx::scheduler calx::solvers calx::special_functions)

# gravitational_waves: the detectors and what each hears, and two black holes becoming one.
add_library(astronomy_gravitational_waves INTERFACE)
add_library(astronomy::gravitational_waves ALIAS astronomy_gravitational_waves)
target_include_directories(astronomy_gravitational_waves INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/gravitational_waves/include)
target_compile_features(astronomy_gravitational_waves INTERFACE cxx_std_20)
target_link_libraries(astronomy_gravitational_waves INTERFACE physis::gravitation calx::linalg)

# From observations to dynamical models, on the existing mechanics and cosmology libraries.
foreach(module astrometry celestial_dynamics stellar_dynamics large_scale_structure)
  add_library(astronomy_${module} INTERFACE)
  add_library(astronomy::${module} ALIAS astronomy_${module})
  target_include_directories(astronomy_${module} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${module}/include)
  target_compile_features(astronomy_${module} INTERFACE cxx_std_20)
endforeach()
target_link_libraries(astronomy_astrometry INTERFACE astronomy::transits physis::mechanics calx::optimisation calx::linalg calx::quadrature calx::solvers)
target_link_libraries(astronomy_celestial_dynamics INTERFACE physis::mechanics physis::gravitation
                      calx::transforms calx::solvers calx::differentiation)
target_link_libraries(astronomy_stellar_dynamics INTERFACE physis::gravitation calx::quadrature calx::integrators)
target_link_libraries(astronomy_large_scale_structure INTERFACE astronomy::cosmology)

if(ASTRONOMY_CHECKS)
  foreach(module astrometry celestial_dynamics stellar_dynamics large_scale_structure)
    calx_add_check(check_astronomy_${module} SOURCES ${module}/tests/check_${module}.cpp LIBRARIES astronomy::${module})
  endforeach()
  calx_add_check(check_astronomy_hierarchical SOURCES celestial_dynamics/tests/check_hierarchical.cpp LIBRARIES astronomy::celestial_dynamics)
  calx_add_check(check_astronomy_clusters SOURCES stellar_dynamics/tests/check_clusters.cpp LIBRARIES astronomy::stellar_dynamics calx::random)
  calx_add_check(check_astronomy_tomography SOURCES large_scale_structure/tests/check_tomography.cpp LIBRARIES astronomy::large_scale_structure)
  calx_add_check(check_astronomy_space_motion SOURCES astrometry/tests/check_space_motion.cpp LIBRARIES astronomy::astrometry)
  calx_add_check(check_astronomy_imaging SOURCES astrometry/tests/check_imaging.cpp LIBRARIES astronomy::astrometry)
  calx_add_check(check_astronomy_joint_orbit SOURCES astrometry/tests/check_joint_orbit.cpp LIBRARIES astronomy::astrometry)
  calx_add_check(check_astronomy_followup SOURCES astrometry/tests/check_followup.cpp LIBRARIES astronomy::astrometry)
  foreach(check populations encounters)
    calx_add_check(check_astronomy_${check} SOURCES stellar_dynamics/tests/check_${check}.cpp LIBRARIES astronomy::stellar_dynamics calx::random)
  endforeach()
  foreach(check tracks binaries)
    calx_add_check(check_astronomy_stars_${check} SOURCES stars/tests/check_${check}.cpp LIBRARIES astronomy::stars)
    target_compile_definitions(check_astronomy_stars_${check} PRIVATE STARS_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/stars/tests/fixtures" SCIENCE_DATA="${CMAKE_CURRENT_SOURCE_DIR}/../../data/cache")
  endforeach()
  foreach(check survey joint_lensing)
    calx_add_check(check_astronomy_${check} SOURCES large_scale_structure/tests/check_${check}.cpp LIBRARIES astronomy::large_scale_structure)
    target_compile_definitions(check_astronomy_${check} PRIVATE LSS_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/large_scale_structure/tests/fixtures")
  endforeach()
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
  foreach(check evolution pulsations)
    calx_add_check(check_astronomy_stars_${check} SOURCES stars/tests/check_${check}.cpp LIBRARIES astronomy::stars)
    target_compile_definitions(check_astronomy_stars_${check} PRIVATE SCIENCE_DATA="${CMAKE_CURRENT_SOURCE_DIR}/../../data/cache")
  endforeach()
  calx_add_check(check_astronomy_black_holes_shadows SOURCES black_holes/tests/check_shadows.cpp LIBRARIES astronomy::black_holes)
  calx_add_check(check_astronomy_gravitational_waves SOURCES gravitational_waves/tests/check_gravitational_waves.cpp LIBRARIES astronomy::gravitational_waves tyche::time_series calx::quadrature)
  calx_add_check(check_astronomy_gravitational_waves_network SOURCES gravitational_waves/tests/check_network.cpp LIBRARIES astronomy::gravitational_waves)
  target_compile_definitions(check_astronomy_gravitational_waves PRIVATE SCIENCE_DATA="${CMAKE_CURRENT_SOURCE_DIR}/../../data/cache")
  calx_add_check(check_astronomy_nuclear SOURCES nuclear/tests/check_nuclear.cpp LIBRARIES astronomy::nuclear calx::integrators)
  foreach(check contents inference nucleosynthesis recombination perturbations simulation structure microwave_background)
    calx_add_check(check_astronomy_cosmology_${check} SOURCES cosmology/tests/check_${check}.cpp LIBRARIES astronomy::cosmology tyche::bayes)
    target_compile_definitions(check_astronomy_cosmology_${check} PRIVATE COSMOLOGY_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/cosmology/tests/fixtures" SCIENCE_DATA="${CMAKE_CURRENT_SOURCE_DIR}/../../data/cache")
  endforeach()
endif()
