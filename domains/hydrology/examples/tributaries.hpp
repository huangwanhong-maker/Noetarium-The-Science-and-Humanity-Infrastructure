// Synthetic tributaries for the two-regime illustration in river_oxygen.md.
#pragma once
#include <hydrology/river_treatment.hpp>
#include <array>

namespace cases {
using namespace hydrology::oxygen;
inline Scenario season(bool warm) {
  Scenario s{{{{}, {{warm ? 4. : 1.2, {8.9, 1.8, .6}}, {.4, {6, 87, 12}}}, {9, .81, .43, .16, -.12}, 1., 17.},
              {{}, {{warm ? 1.7 : 3.2, {8.7, 2, .8}}, {.25, {7., 64, 25}}}, {9, .57, .32, .29, -.16}, 1.4, 10},
              {{0, 1}, {{.35, {6, 75, 21}}}, {9, .54, .36, .2, -.07}, 4.2, 56}},
             6.};
  if (warm) {
    s.reaches[0].rates = {8.2, .89, .55, .22, -.16};
    s.reaches[1].rates = {8.2, .64, .43, .34, -.20};
    s.reaches[2].rates = {8.2, .7, .47, .26, -.12};
  }
  return s;
}
inline const std::array options{Control{0, 1, .9, .7, 17.}, Control{1, 1, .8, .8, 10.}, Control{2, 0, .92, .91, 11.}};
} // namespace cases
