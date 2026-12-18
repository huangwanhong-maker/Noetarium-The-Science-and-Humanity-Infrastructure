// Optional Melbourne validation protocol for validate_trees.py.
// One row per grid centre followed by street and park (total, marked) pairs.
#pragma once

#include <geography/scan/scan.hpp>

#include <array>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

inline int tree_grid() {
  using namespace geography::scan;
  std::vector<Point> points;
  std::array<Binary, 2> strata;
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream row(line);
    Point p{};
    if (!(row >> p.x >> p.y)) throw std::invalid_argument("tree grid: expected spatial coordinates");
    points.push_back(p);
    for (auto& b : strata) {
      std::int64_t n, y;
      if (!(row >> n >> y)) throw std::invalid_argument("tree grid: expected unit and mark counts");
      b.units.push_back(n);
      b.marked.push_back(y);
    }
    std::string extra;
    if (row >> extra) throw std::invalid_argument("tree grid: extra fields");
  }
  if (std::cin.bad()) throw std::runtime_error("tree grid: input error");
  auto areas = Windows::discs(points, std::array{0., 250., 500., 1000.});
  auto out = bernoulli(areas, strata, {Direction::high, 999, 23911});
  const auto& best = out.strongest();
  std::cout << std::setprecision(17) << out.windows.size() << ' ' << best.log_ratio << ' ' << best.observed << ' '
            << best.expected << ' ' << *best.adjusted_p << '\n';
  for (auto k : best.sites)
    std::cout << k << ' ';
  std::cout << '\n';
  for (double v : out.null_maxima)
    std::cout << v << '\n';
  return 0;
}
