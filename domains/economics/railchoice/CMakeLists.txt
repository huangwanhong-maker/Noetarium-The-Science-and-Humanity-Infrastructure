add_library(economics_railchoice INTERFACE)
add_library(economics::railchoice ALIAS economics_railchoice)
target_include_directories(economics_railchoice INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(economics_railchoice INTERFACE cxx_std_20)
target_link_libraries(economics_railchoice INTERFACE calx::linalg)

add_executable(example_economics_swiss_routes EXCLUDE_FROM_ALL examples/swiss.cpp)
target_link_libraries(example_economics_swiss_routes PRIVATE economics::railchoice)

if(ECONOMICS_CHECKS)
  foreach(topic panel mixture service)
    calx_add_check(check_economics_railchoice_${topic} SOURCES tests/check_${topic}.cpp LIBRARIES economics::railchoice)
  endforeach()
endif()
