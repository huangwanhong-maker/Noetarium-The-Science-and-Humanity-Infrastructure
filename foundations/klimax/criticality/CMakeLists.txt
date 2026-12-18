# Geography only needs this Calx-dependent module, without the dynamical
# reconstruction dependencies of the full Klimax project.
if(NOT TARGET calx::optimisation)
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../calx ${CMAKE_CURRENT_BINARY_DIR}/calx)
endif()
add_library(klimax_criticality INTERFACE)
add_library(klimax::criticality ALIAS klimax_criticality)
target_include_directories(klimax_criticality INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(klimax_criticality INTERFACE cxx_std_20)
target_link_libraries(klimax_criticality INTERFACE calx::optimisation)
