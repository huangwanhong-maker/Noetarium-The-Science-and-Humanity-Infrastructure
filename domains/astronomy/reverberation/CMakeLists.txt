add_library(astronomy_reverberation INTERFACE)
add_library(astronomy::reverberation ALIAS astronomy_reverberation)
target_include_directories(astronomy_reverberation INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(astronomy_reverberation INTERFACE cxx_std_20)
target_link_libraries(astronomy_reverberation INTERFACE calx::linalg)

if(ASTRONOMY_CHECKS)
  foreach(topic response condition delays)
    calx_add_check(check_astronomy_reverberation_${topic} SOURCES tests/check_${topic}.cpp LIBRARIES astronomy::reverberation)
  endforeach()
endif()

add_executable(example_astronomy_ngc5548 EXCLUDE_FROM_ALL examples/ngc5548.cpp)
target_link_libraries(example_astronomy_ngc5548 PRIVATE astronomy::reverberation)
