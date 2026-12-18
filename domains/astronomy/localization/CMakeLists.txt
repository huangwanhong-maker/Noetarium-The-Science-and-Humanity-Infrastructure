add_library(astronomy_localization INTERFACE)
add_library(astronomy::localization ALIAS astronomy_localization)
target_include_directories(astronomy_localization INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(astronomy_localization INTERFACE cxx_std_20)
target_link_libraries(astronomy_localization INTERFACE astronomy::large_scale_structure calx::quadrature)

if(ASTRONOMY_CHECKS)
  foreach(topic coverage posterior followup)
    calx_add_check(check_astronomy_localization_${topic} SOURCES tests/check_${topic}.cpp LIBRARIES astronomy::localization)
  endforeach()
endif()

add_executable(example_astronomy_gw170817 EXCLUDE_FROM_ALL examples/gw170817.cpp)
target_link_libraries(example_astronomy_gw170817 PRIVATE astronomy::localization)
