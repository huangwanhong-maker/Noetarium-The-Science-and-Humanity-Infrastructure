cmake_minimum_required(VERSION 3.20)
project(astronomy_figures LANGUAGES CXX)
add_subdirectory(../../navigation navigation)
function(gallery_example name source library)
  add_executable(figure_${name} ${source})
  target_link_libraries(figure_${name} PRIVATE ${library})
endfunction()

gallery_example(resonance resonance.cpp astronomy::celestial_dynamics)
