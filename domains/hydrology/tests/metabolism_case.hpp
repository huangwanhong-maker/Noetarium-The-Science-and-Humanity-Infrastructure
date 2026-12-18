#pragma once
#include "oxygen_checks.hpp"
#include <hydrology/stream_metabolism.hpp>

namespace {
using namespace hydrology::metabolism;
inline Window example() {
  return {8.5,
          {{.07, .48, 0, 18, 8.31},
           {.10, .47, 40, 18, 8.18},
           {.125, .45, 370, 19, 8.25},
           {.15, .45, 850, 22, 9.02},
           {.17, .41, 690, 23, 9.46},
           {.12, .5, 160, 22, 9.01},
           {.15, .5, 0, 20, {}},
           {.115, .52, 0, 19, 8.48}}};
}
inline constexpr Noise noise{.08, .35, .1};
inline constexpr Metabolism parameters{2.5, 2.8, 3};
} // namespace
