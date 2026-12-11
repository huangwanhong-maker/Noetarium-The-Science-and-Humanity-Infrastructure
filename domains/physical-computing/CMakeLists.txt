# The physical-computing domain's C++: computation by the dynamics of matter (ADR 0076). Header-only; each
# module a target physical_computing::<module>, in the pipeline's order:
#   tasks      what is computed, substrate-neutral (tasks/);
#   schedule   when inputs are applied and states read (schedule/);
#   computer   the commuting square, its tolerance, the cost of a verified result and the materials' marks, and the
#              wall-plug account with its advantage ratio and crossover (computer/);
#   runtime    the backend interface, provenance, and programs driven on backends (runtime/);
# and one module for each family of substrates, its simulators (substrates/<family>/; ADR 0076, ADR 0218):
#   fluids, chemical, molecular, photonics, probabilistic, analogue (analogue-electronics/), living,
#   learning (learning-networks/), spintronics, memristive, thermal, geophysical, plasma, infrastructure, quantum,
#   mechanical, soft_matter (soft-matter/) and language. Each family's README says what it holds.
# The intermediate representation (ir/) is optional and future, and has no code.
#
# The domain stands on the foundations alone (module.json): calx, morphe, physis, tyche and kinesis, the sibling
# foundations inside The Science Infrastructures, added here when no larger project has added them.

cmake_minimum_required(VERSION 3.20)
project(physical_computing LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(PHYSICAL_COMPUTING_TOP_LEVEL ON)
else()
  set(PHYSICAL_COMPUTING_TOP_LEVEL OFF)
endif()
option(PHYSICAL_COMPUTING_CHECKS "Build the physical-computing domain's checks" ${PHYSICAL_COMPUTING_TOP_LEVEL})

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
    message(FATAL_ERROR "the physical-computing domain needs its foundations: build it inside The Science Infrastructures")
  endif()
endif()
if(NOT TARGET morphe::topology)
  add_subdirectory(${SCIENCE_ROOT}/foundations/morphe ${CMAKE_CURRENT_BINARY_DIR}/morphe)
endif()
if(NOT TARGET physis::dynamics)
  add_subdirectory(${SCIENCE_ROOT}/foundations/physis ${CMAKE_CURRENT_BINARY_DIR}/physis)
endif()
if(NOT TARGET tyche::regression)
  add_subdirectory(${SCIENCE_ROOT}/foundations/tyche ${CMAKE_CURRENT_BINARY_DIR}/tyche)
endif()
if(NOT TARGET kinesis::braids)
  add_subdirectory(${SCIENCE_ROOT}/foundations/kinesis ${CMAKE_CURRENT_BINARY_DIR}/kinesis)
endif()
if(PHYSICAL_COMPUTING_CHECKS)
  enable_testing()
endif()

# A module: its headers under <dir>/include, its checks <dir>/tests/check_<name>.cpp for each name in CHECKS.
function(physical_computing_module name)
  cmake_parse_arguments(ARG "" "DIR" "LIBRARIES;CHECKS" ${ARGN})
  if(NOT ARG_DIR)
    set(ARG_DIR ${name})
  endif()
  add_library(physical_computing_${name} INTERFACE)
  add_library(physical_computing::${name} ALIAS physical_computing_${name})
  target_include_directories(physical_computing_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${ARG_DIR}/include)
  target_compile_features(physical_computing_${name} INTERFACE cxx_std_20)
  target_link_libraries(physical_computing_${name} INTERFACE ${ARG_LIBRARIES})
  if(PHYSICAL_COMPUTING_CHECKS)
    foreach(check ${ARG_CHECKS})
      calx_add_check(check_physical_computing_${check} SOURCES ${ARG_DIR}/tests/check_${check}.cpp LIBRARIES physical_computing::${name})
    endforeach()
  endif()
endfunction()

physical_computing_module(tasks)
physical_computing_module(schedule)
physical_computing_module(computer LIBRARIES physical_computing::tasks physis::statistical_mechanics physis::units calx::random calx::linalg calx::optimisation calx::solvers CHECKS computer wallplug overheads hardware)
if(PHYSICAL_COMPUTING_CHECKS)
  # The synthesis of the monograph's chapters 70, 72 and 73 (ADR 0218), whose checks also read physis's delay
  # equations, quadrature and tyche's tests.
  foreach(check atlas hybrid drift)
    calx_add_check(check_physical_computing_${check} SOURCES computer/tests/check_${check}.cpp
      LIBRARIES physical_computing::computer physis::dynamics calx::quadrature tyche::probability tyche::testing)
  endforeach()
endif()
physical_computing_module(runtime LIBRARIES physical_computing::computer physical_computing::schedule CHECKS runtime)
physical_computing_module(fluids DIR substrates/fluids
  LIBRARIES physical_computing::runtime physis::continuum physis::dynamics physis::discretisation physis::statistical_mechanics physis::units calx::random calx::optimisation calx::solvers calx::linalg calx::transforms calx::quadrature tyche::learning
  CHECKS tank convection_cell rotating_tank faraday walkers capillary foam bubble_logic phillips
    programmable_tank geography_compiler dujiangyan sediment_memory eco_valves electron_fluid superfluid
    coanda channel_reservoir droplet_window thermohaline rossby_observer porous solitons)
physical_computing_module(chemical DIR substrates/chemical
  LIBRARIES physical_computing::runtime physis::chemistry physis::dynamics physis::statistical_mechanics physis::units calx::solvers calx::linalg calx::random morphe::arithmetic tyche::learning
  CHECKS oregonator bz_array programs electrochemical
    vacuum wave_gates bz_reservoir coevolution thermochemical compartments context_gated early_warning language_energy field_control hierarchical energy_audit)
physical_computing_module(molecular DIR substrates/molecular
  LIBRARIES physical_computing::runtime physis::chemistry physis::dynamics calx::linalg morphe::arithmetic
  CHECKS strand_displacement seesaw pen vibrational assembly_history)
physical_computing_module(photonics DIR substrates/photonics
  LIBRARIES physical_computing::runtime physis::optics physis::dynamics calx::linalg calx::random calx::solvers calx::transforms tyche::learning
  CHECKS mesh delay_reservoir coherent_ising kerr_comb diffractive conversion_wall)
physical_computing_module(probabilistic DIR substrates/probabilistic
  LIBRARIES physical_computing::runtime physis::statistical_mechanics calx::linalg calx::random tyche::bayes
  CHECKS pbits thermodynamic_algebra boltzmann_learning)
physical_computing_module(analogue DIR substrates/analogue-electronics
  LIBRARIES physical_computing::runtime physis::dynamics physis::statistical_mechanics physis::chemistry calx::linalg calx::random tyche::learning
  CHECKS analogue_computer oscillator_ising chaotic_reservoir reservoir_lorenz)
physical_computing_module(living DIR substrates/living
  LIBRARIES physical_computing::runtime physis::chemistry physis::statistical_mechanics physis::discretisation physis::dynamics morphe::combinatorics calx::linalg calx::optimisation calx::solvers calx::random tyche::learning
  CHECKS physarum stomata microcosm mycelium
    cell_energy toggle_switch repressilator gene_logic bursting quorum escape bioelectric biosensor)
physical_computing_module(learning DIR substrates/learning-networks
  LIBRARIES physical_computing::runtime physis::discretisation calx::linalg calx::random
  CHECKS coupled_learning flow_learning spring_learning)
physical_computing_module(spintronics DIR substrates/spintronics
  LIBRARIES physical_computing::runtime physis::electromagnetism physis::units physis::statistical_mechanics calx::linalg calx::random calx::quadrature calx::solvers tyche::learning
  CHECKS spin_torque_oscillator macrospin stochastic_junction magnonic skyrmion_track)
physical_computing_module(memristive DIR substrates/memristive
  LIBRARIES physical_computing::runtime physis::discretisation physis::units calx::random calx::quadrature calx::solvers
  CHECKS memristor crossbar ionic_memristor mott_oscillator)
physical_computing_module(thermal DIR substrates/thermal
  LIBRARIES physical_computing::runtime physis::continuum physis::statistical_mechanics physis::units calx::linalg calx::random calx::quadrature calx::solvers calx::integrators calx::optimisation tyche::learning
  CHECKS thermal_diode thermal_transistor phase_change_cell heat_waves radiative_switch thermal_bounds waste_heat_reservoir)
physical_computing_module(geophysical DIR substrates/geophysical
  LIBRARIES physical_computing::runtime physis::continuum physis::dynamics calx::transforms calx::linalg calx::random calx::optimisation calx::solvers tyche::learning
  CHECKS seismic_reservoir weathering observer)
physical_computing_module(plasma DIR substrates/plasma
  LIBRARIES physical_computing::runtime physis::continuum physis::dynamics calx::random calx::solvers
  CHECKS tearing_mode alfven_waveguide)
physical_computing_module(infrastructure DIR substrates/infrastructure
  LIBRARIES physical_computing::runtime physis::dynamics calx::linalg calx::random tyche::learning
  CHECKS power_grid urban_fabric)
physical_computing_module(quantum DIR substrates/quantum
  LIBRARIES physical_computing::runtime physis::quantum physis::units calx::linalg calx::random calx::optimisation tyche::learning
  CHECKS ising_reservoir gate_processor rydberg cryogenics)
physical_computing_module(mechanical DIR substrates/mechanical
  LIBRARIES physical_computing::runtime physical_computing::computer physis::mechanics physis::statistical_mechanics physis::dynamics calx::linalg calx::random calx::transforms tyche::learning
  CHECKS hysterons snap_latch stochastic_resonance transition_waves phononic elastic_reservoir metronomes fatigue)
physical_computing_module(soft_matter DIR substrates/soft-matter
  LIBRARIES physical_computing::runtime physis::continuum kinesis::braids morphe::algebra calx::linalg calx::random
  CHECKS liquid_crystal_cell active_nematic hydrogel)
physical_computing_module(language DIR substrates/language
  LIBRARIES physical_computing::runtime physical_computing::computer physis::discretisation physis::dynamics physis::geometry
            physis::statistical_mechanics morphe::topology calx::linalg calx::quadrature calx::random
  CHECKS fock grammar concept_complexes belief_diffusion framing_holonomy social_tipping semantic_energy)
