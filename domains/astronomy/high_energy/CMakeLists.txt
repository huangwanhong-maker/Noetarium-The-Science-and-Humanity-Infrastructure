add_library(astronomy_high_energy INTERFACE)
add_library(astronomy::high_energy ALIAS astronomy_high_energy)
target_include_directories(astronomy_high_energy INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(astronomy_high_energy INTERFACE cxx_std_20)
target_link_libraries(astronomy_high_energy INTERFACE calx::quadrature calx::linalg)

if(ASTRONOMY_CHECKS)
  foreach(topic counts response inference)
    calx_add_check(check_astronomy_high_energy_${topic} SOURCES tests/check_${topic}.cpp LIBRARIES astronomy::high_energy)
  endforeach()
endif()

add_executable(example_astronomy_crab EXCLUDE_FROM_ALL examples/crab.cpp)
target_link_libraries(example_astronomy_crab PRIVATE astronomy::high_energy)
