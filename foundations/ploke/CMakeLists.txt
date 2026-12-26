# ploke: πλοκή (weaving, braiding, intertwining) — Topological Algebra, Operator-Algebraic
# Dynamics, Topologizing Dynamical Systems, and Dynamical Triangulation for Classical and
# Quantum Systems (ADR 0191).
#
# Header-only C++20, strictly pure (zero file/network/stdout I/O inside headers).
# Every module is a target ploke::<module>.

cmake_minimum_required(VERSION 3.20)
project(ploke VERSION 0.1.0 LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(PLOKE_TOP_LEVEL ON)
else()
  set(PLOKE_TOP_LEVEL OFF)
endif()
option(PLOKE_CHECKS "Build ploke's checks" ${PLOKE_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

function(ploke_sibling directory target)
  if(NOT TARGET ${target})
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../${directory}/CMakeLists.txt)
      add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../${directory} ${CMAKE_BINARY_DIR}/${directory})
    else()
      message(FATAL_ERROR "ploke needs ${directory}: build it inside the infrastructure (foundations/${directory}).")
    endif()
  endif()
endfunction()

ploke_sibling(calx calx::linalg)
ploke_sibling(morphe morphe::topology)
ploke_sibling(physis physis::quantum)
ploke_sibling(tyche tyche::descriptive)
ploke_sibling(kinesis kinesis::systems)
ploke_sibling(phainein phainein::rep)

if(PLOKE_CHECKS)
  enable_testing()
endif()

# ploke_module(<name> [LIBRARIES ...] [OPTIONAL_LIBRARIES ...] [CHECK_LIBRARIES ...]):
# Conditionally registers ploke::<name> only when <name>/include exists, so modules can be
# developed and verified independently and auto-enable seamlessly as sibling directories appear.
function(ploke_module name)
  if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
    return()
  endif()
  cmake_parse_arguments(ARG "" "" "LIBRARIES;OPTIONAL_LIBRARIES;CHECK_LIBRARIES" ${ARGN})
  add_library(ploke_${name} INTERFACE)
  add_library(ploke::${name} ALIAS ploke_${name})
  target_include_directories(ploke_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(ploke_${name} INTERFACE cxx_std_20)
  target_link_libraries(ploke_${name} INTERFACE ${ARG_LIBRARIES})
  foreach(opt_lib ${ARG_OPTIONAL_LIBRARIES})
    if(TARGET ${opt_lib})
      target_link_libraries(ploke_${name} INTERFACE ${opt_lib})
    endif()
  endforeach()
  if(PLOKE_CHECKS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/tests/check_${name}.cpp)
    calx_add_check(check_ploke_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES ploke::${name} ${ARG_CHECK_LIBRARIES})
  endif()
endfunction()

ploke_module(opalg
  LIBRARIES physis::quantum calx::linalg calx::random phainein::rep)

ploke_module(topalg
  LIBRARIES morphe::topology morphe::algebra morphe::combinatorics morphe::arithmetic
            kinesis::braids kinesis::reconstruction physis::quantum physis::symmetry calx::linalg calx::random
            phainein::ir phainein::rep)

ploke_module(topologize
  LIBRARIES ploke::opalg ploke::topalg
            morphe::topology morphe::algebra calx::linalg calx::random
            physis::dynamics physis::quantum
            tyche::descriptive tyche::probability tyche::time_series tyche::networks
            kinesis::systems kinesis::analysis kinesis::braids kinesis::transitions
            phainein::ir phainein::rep phainein::markers phainein::compile)

ploke_module(triangulate
  LIBRARIES ploke::opalg ploke::topalg
            morphe::topology morphe::algebra morphe::combinatorics
            calx::linalg calx::random calx::optimisation
            physis::quantum physis::symmetry physis::dynamics physis::geometry physis::computational_geometry
            physis::discretisation physis::quantum_gravity physis::gauge
            tyche::descriptive tyche::probability
            kinesis::systems kinesis::analysis
            phainein::ir phainein::rep phainein::field)

ploke_module(criticality)

ploke_module(multilayer
  LIBRARIES calx::linalg)

ploke_module(lean_field
  LIBRARIES calx::linalg morphe::topology)

ploke_module(sheaf_gauge
  LIBRARIES calx::linalg morphe::topology)

ploke_module(higher_gauge
  LIBRARIES ploke::sheaf_gauge)

ploke_module(dowker_multiplex
  LIBRARIES ploke::sheaf_gauge calx::linalg morphe::topology)

ploke_module(discrete_ricci)

ploke_module(tropical_geometry)

ploke_module(persistent_hodge)

ploke_module(tensor_networks)

ploke_module(symplectic_integrators)

ploke_module(topological_dirac_sync)

ploke_module(quantum_walks_spectral_zeta)

ploke_module(rough_path_signatures)

ploke_module(non_hermitian_skin)

ploke_module(gromov_hyperbolicity_gw)

ploke_module(arithmetic_tensor_probes)

ploke_module(yamabe_bochner_geometry)

ploke_module(multilateral_clearing_operators)

ploke_module(sheaf_diffusion_dynamics)

ploke_module(bethe_kikuchi_variational)

ploke_module(effective_resistance_braess)

ploke_module(hyperbolic_city_embedding)

ploke_module(hodge_potential_mobility)

ploke_module(cotranscriptional_dual_field)

ploke_module(lagrangian_dAlembert_mobility)

ploke_module(tour_scaling_heaps_zipf)

ploke_module(directed_sheaf_laplacian)

ploke_module(tropical_lcp_lemke)

ploke_module(graphon_mean_field_games)

ploke_module(discrete_exterior_calculus)

ploke_module(eisenberg_noe_lattice)

ploke_module(contact_thermodynamics)

ploke_module(cluster_algebra_positivity)

ploke_module(zigzag_persistence_modules)

ploke_module(berry_phase_ssh_band)

ploke_module(hodge_magnetic_helmholtz)

ploke_module(spectral_sis_epidemic_control)

ploke_module(tropical_bellman_minplus)

ploke_module(discrete_morse_forman)

ploke_module(tropical_eigen_maxplus_sync)

ploke_module(graph_cut_maxflow_mincut)

ploke_module(cellular_automata_conservation)
ploke_module(laplacian_kirchhoff_spanning)
ploke_module(pagerank_perron_frobenius)
ploke_module(voronoi_power_laguerre)
ploke_module(menger_connectivity_paths)
ploke_module(kuramoto_spectral_sync)
ploke_module(cyclic_holonomy_geometric_phase)
ploke_module(game_sheaf_nash_cohomology)
ploke_module(branching_fusion_morphogenesis)
ploke_module(spectral_heat_kernel_signature)
ploke_module(spectral_cheeger_expander)
ploke_module(kramers_kronig_causal_response)
ploke_module(leontief_perron_frobenius)
ploke_module(discrete_noether_lagrangian)

if(PLOKE_CHECKS AND TARGET ploke::lean_field AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/lean_field/tests/check_bv_dirac_invariants.cpp)
  calx_add_check(check_ploke_bv_dirac_invariants
    SOURCES lean_field/tests/check_bv_dirac_invariants.cpp
    LIBRARIES ploke::lean_field)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(check_ploke_bv_dirac_invariants PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endif()

if(PLOKE_CHECKS AND TARGET ploke::lean_field AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/lean_field/tests/check_physical_proof_engines.cpp)
  calx_add_check(check_ploke_physical_proof_engines
    SOURCES lean_field/tests/check_physical_proof_engines.cpp
    LIBRARIES ploke::lean_field)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(check_ploke_physical_proof_engines PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endif()

if(PLOKE_CHECKS AND TARGET ploke::lean_field AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/lean_field/tests/check_bv_deformation_moduli.cpp)
  calx_add_check(check_ploke_bv_deformation_moduli
    SOURCES lean_field/tests/check_bv_deformation_moduli.cpp
    LIBRARIES ploke::lean_field)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(check_ploke_bv_deformation_moduli PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endif()
