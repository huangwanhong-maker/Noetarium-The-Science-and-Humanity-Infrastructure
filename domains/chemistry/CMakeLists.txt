cmake_minimum_required(VERSION 3.20)
project(chemistry LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(CHEMISTRY_TOP_LEVEL ON)
else()
  set(CHEMISTRY_TOP_LEVEL OFF)
endif()
option(CHEMISTRY_CHECKS "Test the bulk chemistry modules" ${CHEMISTRY_TOP_LEVEL})

if(NOT TARGET molecular_science::thermochemistry)
  add_subdirectory(../molecular-science molecular-science)
endif()
if(CHEMISTRY_CHECKS)
  enable_testing()
endif()

function(chemistry_module name)
  add_library(chemistry_${name} INTERFACE)
  add_library(chemistry::${name} ALIAS chemistry_${name})
  target_include_directories(chemistry_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(chemistry_${name} INTERFACE cxx_std_20)
  target_link_libraries(chemistry_${name} INTERFACE ${ARGN})
  if(CHEMISTRY_CHECKS)
    calx_add_check(check_chemistry_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES chemistry::${name})
    target_compile_definitions(check_chemistry_${name} PRIVATE CHEMISTRY_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/${name}/tests/fixtures")
  endif()
endfunction()

chemistry_module(solutions physis::units)
chemistry_module(electrochemistry chemistry::solutions physis::units)
chemistry_module(phases physis::units calx::solvers)

option(CHEMISTRY_FIGURES "Build numerical gallery experiments" OFF)
if(CHEMISTRY_FIGURES)
  add_executable(chemistry_figures figures/experiment.cpp)
  target_link_libraries(chemistry_figures PRIVATE chemistry::electrochemistry chemistry::phases
    molecular_science::mechanics molecular_science::dynamics molecular_science::sampling
    molecular_science::thermochemistry molecular_science::electronic)
endif()

option(CHEMISTRY_TOOLS "Build the XYZ energy calculator" ${CHEMISTRY_TOP_LEVEL})
if(CHEMISTRY_TOOLS)
  add_executable(chemistry_energy tools/energy.cpp)
  target_link_libraries(chemistry_energy PRIVATE molecular_science::quantum_dynamics molecular_science::open_shell
    molecular_science::mechanics molecular_science::thermochemistry)
endif()
