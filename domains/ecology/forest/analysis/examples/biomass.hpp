// Synthetic plot data shared by the worked example and checks. Each tile is
// 50 m by 50 m. Four single returns per cell with a flat canopy simplify H95.
#pragma once

#include <ecology/forest/calibration.hpp>

#include <string>
#include <vector>

namespace forest_example {

inline ecology::forest::LidarPredictors tile(double height_m, unsigned high_pulses) {
  using namespace ecology::forest;
  std::vector<LaserReturn> cloud;
  for (unsigned i = 0; i < 100; ++i) {
    const double x = (i % 5) * 10. + (i / 25) + 1, y = ((i / 5) % 5) * 10. + 5;
    cloud.push_back({i, 1, 1, x, y, 100 + (i < high_pulses ? height_m : 0), 100});
  }
  return lidar_predictors(lidar_metrics({0, 0, 10, 5, 5}, cloud));
}

inline std::vector<ecology::forest::BiomassPlot> calibration() {
  return {{"a1", 1, tile(7, 25), 10},  {"a2", 1, tile(10, 40), 22},  {"a3", 1, tile(15, 50), 39},
          {"a4", 1, tile(20, 75), 86}, {"b1", 2, tile(9, 30), 11},   {"b2", 2, tile(16, 60), 38},
          {"b3", 2, tile(21, 55), 52}, {"b4", 2, tile(24, 80), 91},  {"c1", 3, tile(10, 25), 19},
          {"c2", 3, tile(17, 60), 64}, {"c3", 3, tile(22, 65), 100}, {"c4", 3, tile(26, 85), 167},
          {"d1", 4, tile(8, 45), 14},  {"d2", 4, tile(11, 50), 28},  {"d3", 4, tile(14, 45), 37},
          {"d4", 4, tile(25, 70), 100}};
}

inline std::vector<ecology::forest::BiomassPlot> external() {
  return {
      {"e1", 5, tile(11, 45), 24}, {"e2", 5, tile(13, 60), 39}, {"e3", 5, tile(30, 85), 182}, {"e4", 5, tile(6, 20), 4}};
}
} // namespace forest_example
