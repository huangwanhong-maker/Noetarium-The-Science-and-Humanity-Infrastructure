add_library(ecology_forest_allometry INTERFACE)
add_library(ecology::forest_allometry ALIAS ecology_forest_allometry)
target_include_directories(ecology_forest_allometry INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(ecology_forest_allometry INTERFACE cxx_std_20)
target_link_libraries(ecology_forest_allometry INTERFACE ecology::forest tyche::mixed calx::linalg)
if(ECOLOGY_CHECKS)
  calx_add_check(check_ecology_forest_allometry SOURCES tests/check_allometry.cpp
                 LIBRARIES ecology::forest_allometry calx::random)
endif()
