# klimax: κλῖμαξ (ladder, scale, gradation) — Multi-Scale Renormalization Group,
# Smooth-Manifold Relational Equilibration, Graded Symbolic Fock Spaces, Coupled
# Dual-Layer & Reflexive Norm Dynamics, and Empirical Norm Induction (ADR 0193).
#
# Header-only C++20, strictly pure (zero file/network/stdout I/O inside headers).
# Every module is a target klimax::<module>.

cmake_minimum_required(VERSION 3.20)
project(klimax VERSION 0.1.0 LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(KLIMAX_TOP_LEVEL ON)
else()
  set(KLIMAX_TOP_LEVEL OFF)
endif()
option(KLIMAX_CHECKS "Build klimax's checks" ${KLIMAX_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

function(klimax_sibling directory target)
  if(NOT TARGET ${target})
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../${directory}/CMakeLists.txt)
      add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../${directory} ${CMAKE_BINARY_DIR}/${directory})
    else()
      message(FATAL_ERROR "klimax needs ${directory}: build it inside the infrastructure (foundations/${directory}).")
    endif()
  endif()
endfunction()

klimax_sibling(calx calx::linalg)
klimax_sibling(kinesis kinesis::reconstruction)

if(KLIMAX_CHECKS)
  enable_testing()
endif()

# klimax_module(<name> [LIBRARIES ...] [OPTIONAL_LIBRARIES ...] [CHECK_LIBRARIES ...]):
# Conditionally registers klimax::<name> only when <name>/include exists, so modules can be
# developed and verified independently and auto-enable seamlessly as sibling directories appear.
function(klimax_module name)
  if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
    return()
  endif()
  cmake_parse_arguments(ARG "" "" "LIBRARIES;OPTIONAL_LIBRARIES;CHECK_LIBRARIES" ${ARGN})
  add_library(klimax_${name} INTERFACE)
  add_library(klimax::${name} ALIAS klimax_${name})
  target_include_directories(klimax_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(klimax_${name} INTERFACE cxx_std_20)
  target_link_libraries(klimax_${name} INTERFACE ${ARG_LIBRARIES})
  foreach(opt_lib ${ARG_OPTIONAL_LIBRARIES})
    if(TARGET ${opt_lib})
      target_link_libraries(klimax_${name} INTERFACE ${opt_lib})
    endif()
  endforeach()
  if(KLIMAX_CHECKS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/tests/check_${name}.cpp)
    calx_add_check(check_klimax_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES klimax::${name} ${ARG_CHECK_LIBRARIES})
  endif()
endfunction()

klimax_module(rg
  LIBRARIES calx::linalg)

klimax_module(manifold
  LIBRARIES calx::linalg)

klimax_module(fock)

if(NOT TARGET klimax::criticality)
  add_subdirectory(criticality)
endif()
if(KLIMAX_CHECKS)
  calx_add_check(check_klimax_criticality SOURCES criticality/tests/check_criticality.cpp LIBRARIES klimax::criticality)
  calx_add_check(check_klimax_reversal SOURCES criticality/tests/check_reversal.cpp LIBRARIES klimax::criticality)
  calx_add_check(check_klimax_bursts SOURCES criticality/tests/check_bursts.cpp LIBRARIES klimax::criticality calx::random)
  calx_add_check(check_klimax_absorbing SOURCES criticality/tests/check_absorbing.cpp LIBRARIES klimax::criticality)
  calx_add_check(check_klimax_percolation SOURCES criticality/tests/check_percolation.cpp LIBRARIES klimax::criticality calx::random)
  calx_add_check(check_klimax_relaxation SOURCES criticality/tests/check_relaxation.cpp LIBRARIES klimax::criticality)
endif()

klimax_module(passages)
if(KLIMAX_CHECKS)
  foreach(topic excursions conditioned)
    calx_add_check(check_klimax_${topic} SOURCES passages/tests/check_${topic}.cpp LIBRARIES klimax::passages)
  endforeach()
  add_executable(example_klimax_pacific EXCLUDE_FROM_ALL passages/examples/pacific.cpp)
  target_link_libraries(example_klimax_pacific PRIVATE klimax::passages)
endif()

klimax_module(triggering CHECK_LIBRARIES calx::random)
if(KLIMAX_CHECKS)
  calx_add_check(check_klimax_triggering_calibration SOURCES triggering/tests/check_calibration.cpp LIBRARIES klimax::triggering calx::random)
  add_executable(example_klimax_triggering EXCLUDE_FROM_ALL triggering/examples/ridgecrest.cpp)
  target_link_libraries(example_klimax_triggering PRIVATE klimax::triggering calx::random)
endif()

klimax_module(warnings)
if(KLIMAX_CHECKS)
  add_executable(example_klimax_response EXCLUDE_FROM_ALL warnings/examples/response.cpp)
  target_link_libraries(example_klimax_response PRIVATE klimax::warnings calx::random)
  add_executable(example_klimax_pressure EXCLUDE_FROM_ALL warnings/examples/pressure.cpp)
  target_link_libraries(example_klimax_pressure PRIVATE klimax::warnings)
  foreach(topic IN ITEMS evidence episodes)
    calx_add_check(check_klimax_${topic} SOURCES warnings/tests/check_${topic}.cpp LIBRARIES klimax::warnings)
  endforeach()
endif()

klimax_module(zeros LIBRARIES klimax::criticality)
if(KLIMAX_CHECKS)
  foreach(topic IN ITEMS contour cumulants lee_yang)
    calx_add_check(check_klimax_zeros_${topic} SOURCES zeros/tests/check_${topic}.cpp LIBRARIES klimax::zeros)
  endforeach()
  calx_add_check(check_klimax_zeros_sampling SOURCES zeros/tests/check_sampling.cpp LIBRARIES klimax::zeros calx::random)
  add_executable(example_klimax_zeros EXCLUDE_FROM_ALL zeros/examples/ising.cpp)
  target_link_libraries(example_klimax_zeros PRIVATE klimax::zeros)
endif()

klimax_module(fluctuations
  LIBRARIES kinesis::transitions calx::linalg)
if(KLIMAX_CHECKS)
  calx_add_check(check_klimax_indicators SOURCES fluctuations/tests/check_indicators.cpp LIBRARIES klimax::fluctuations)
  calx_add_check(check_klimax_inference SOURCES fluctuations/tests/check_inference.cpp LIBRARIES klimax::fluctuations)
  calx_add_check(check_klimax_exposure SOURCES fluctuations/tests/check_exposure.cpp LIBRARIES klimax::fluctuations)
endif()

klimax_module(normflow)

klimax_module(induce
  LIBRARIES calx::linalg)

klimax_module(registers)

klimax_module(memory
  LIBRARIES calx::linalg)

klimax_module(cycles)

klimax_module(psr
  LIBRARIES kinesis::reconstruction klimax::cycles)

klimax_module(probing
  LIBRARIES calx::linalg)

klimax_module(stochastic_thermo
  LIBRARIES calx::linalg)

klimax_module(horizon_entrenchment)

klimax_module(optimal_transport)

klimax_module(metriplectic_phs)

klimax_module(stochastic_control)

klimax_module(nonlinear_rg_criticality)

klimax_module(geometric_excess_housekeeping)

klimax_module(koopman_edmd)

klimax_module(cole_hopf_kpz)

klimax_module(schrodinger_bridges)

klimax_module(scaffolding_helix)

klimax_module(crn_deficiency_thermo)

klimax_module(three_register_norms)

klimax_module(hjbi_stochastic_duality)

klimax_module(active_matter_fluctuation)

klimax_module(snell_real_options)

klimax_module(price_impact_second_law)

klimax_module(fluctuation_dissipation_onsager)

klimax_module(stabilizer_dissipative_relay)

klimax_module(nonequilibrium_wealth_condensation)

klimax_module(unbalanced_sinkhorn_hellinger)

klimax_module(pdmp_propagation_chaos)

klimax_module(symplectic_pontryagin_control)

klimax_module(freidlin_wentzell_quasipotential)

klimax_module(fokker_planck_scharfetter)

klimax_module(ergodicity_time_average)

klimax_module(tasep_matrix_product)

klimax_module(rough_volatility_volterra)

klimax_module(fisher_kpp_traveling_wave)

klimax_module(curie_weiss_mean_field)

klimax_module(noether_growth_conservation)

klimax_module(kramers_moyal_fpt)

klimax_module(boltzmann_kinetic_h_theorem)

klimax_module(stochastic_resonance_kramers)

klimax_module(jarzynski_crooks_work_bounds)

klimax_module(ornstein_uhlenbeck_spectral)

klimax_module(lotka_volterra_hamiltonian)

klimax_module(brusselator_hopf_bifurcation)

klimax_module(swift_hohenberg_pattern)

klimax_module(feynman_kac_black_scholes)

klimax_module(constitutive_reentry_helix)

klimax_module(schmiedl_seifert_jump_ot)

klimax_module(turing_reaction_diffusion)

klimax_module(krugman_core_periphery)

klimax_module(buckingham_pi_similitude)

klimax_module(ramsey_cass_koopmans_saddle)

klimax_module(landau_ginzburg_phase_order)

klimax_module(merton_icapm_hjb)

klimax_module(fourier_green_heat_kernel)

klimax_module(gibrat_kesten_zipf_tail)

klimax_module(gibbs_helmholtz_partition)
