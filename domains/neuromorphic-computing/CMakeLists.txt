# The neuromorphic-computing bridge's C++ (ADR 0216, proposed): spiking networks carried from their meaning in neuroscience's snn
# to machines of the computer-engineering domain; a bridge at height 1 over neuroscience and computer-engineering.
# Header-only; each module a target neuromorphic_computing::<module>:
#   networks    a network as data (populations of LIF neurons with delta synapses, every synapse explicit, a Poisson drive, the
#               time step), Brunel's network, its reference run in snn (L0) and the statistics a deployment is compared by
#   deployment  lowering to the machine's fixed point with every rounding reported, mapping by calx's partitioner and quadratic
#               assignment, the image written and admitted, the squares L0 ≈ L1 = L2

cmake_minimum_required(VERSION 3.20)
project(neuromorphic_computing LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(NEUROMORPHIC_COMPUTING_TOP_LEVEL ON)
else()
  set(NEUROMORPHIC_COMPUTING_TOP_LEVEL OFF)
endif()
option(NEUROMORPHIC_COMPUTING_CHECKS "Build the neuromorphic-computing bridge's checks" ${NEUROMORPHIC_COMPUTING_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
if(NOT TARGET calx::simulation)
  if(EXISTS ${SCIENCE_ROOT}/foundations/calx/CMakeLists.txt)
    add_subdirectory(${SCIENCE_ROOT}/foundations/calx ${CMAKE_BINARY_DIR}/calx)
  else()
    message(FATAL_ERROR "the neuromorphic-computing bridge needs the foundations: build it inside Noetarium")
  endif()
endif()
if(NOT TARGET morphe::formal)
  add_subdirectory(${SCIENCE_ROOT}/foundations/morphe ${CMAKE_BINARY_DIR}/morphe)
endif()
if(NOT TARGET physis::dynamics)
  add_subdirectory(${SCIENCE_ROOT}/foundations/physis ${CMAKE_BINARY_DIR}/physis)
endif()
if(NOT TARGET symploke::jsonld)
  add_subdirectory(${SCIENCE_ROOT}/foundations/symploke ${CMAKE_BINARY_DIR}/symploke)
endif()
if(NOT TARGET neuroscience::snn)
  add_subdirectory(${SCIENCE_ROOT}/domains/neuroscience ${CMAKE_BINARY_DIR}/neuroscience)
endif()
if(NOT TARGET computer_engineering::description)
  add_subdirectory(${SCIENCE_ROOT}/domains/computer-engineering ${CMAKE_BINARY_DIR}/computer-engineering)
endif()

if(NEUROMORPHIC_COMPUTING_CHECKS)
  enable_testing()
endif()

function(neuromorphic_computing_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES" ${ARGN})
  add_library(neuromorphic_computing_${name} INTERFACE)
  add_library(neuromorphic_computing::${name} ALIAS neuromorphic_computing_${name})
  target_include_directories(neuromorphic_computing_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(neuromorphic_computing_${name} INTERFACE cxx_std_20)
  target_link_libraries(neuromorphic_computing_${name} INTERFACE ${ARG_LIBRARIES})
  if(NEUROMORPHIC_COMPUTING_CHECKS)
    calx_add_check(check_neuromorphic_computing_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES neuromorphic_computing::${name} calx::random)
  endif()
endfunction()

neuromorphic_computing_module(networks LIBRARIES neuroscience::snn calx::random)
neuromorphic_computing_module(deployment LIBRARIES neuromorphic_computing::networks computer_engineering::description computer_engineering::neuromorphic calx::optimisation)
