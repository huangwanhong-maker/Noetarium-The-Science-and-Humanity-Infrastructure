#pragma once
#include "test.hpp"
#include <astronomy/radial_velocity/profile.hpp>

// Synthetic velocities, indicator observations and finite integrations.
inline Model joint() {
  return {2, {{true, .5, 1.4, -.3}, {true, .3, 1.1, .5}, {false, .15, -.25, .12}}, {4.3, 5, .83}, true};
}
inline std::vector<Datum> data() {
  return {{0, 2, .6, 0, .1},  {.1, 4, .2, 2, 0},  {.9, 8, .7, 1, .12}, {1.1, -1, .4, 0, .03},
          {1.9, 4, .8, 1, 0}, {2.1, 2, .3, 2, 0}, {3., 9, .5, 0, .3},  {4.1, 6, .8, 1, .15},
          {5.3, 3, .3, 2, 0}, {7., 1, .7, 0, 0},  {8., 2, .4, 1, .4}};
}
inline constexpr Shape signal{3.7, .4, .52};
inline constexpr std::array shapes{signal};
inline constexpr std::array future{Datum{.3, 1, .5, 1, .2}, Datum{3.9, 3, .2, 2, 0}, Datum{8.4, -2, .5, 0, .25}};
