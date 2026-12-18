// Read a Terrarium tile decoded by melbourne.py. Emit levels and
// summaries for both definitions of adjacency.
#include <geography/terrain/bottlenecks.hpp>
#include <iomanip>
#include <iostream>
#include <numbers>

int main() {
  using namespace geography::terrain;
  constexpr Cell width = 256;
  constexpr double pi = std::numbers::pi, radius = 6371008.8;
  constexpr double world = 8192. * width;
  auto sine = [](Cell row) { return std::tanh(std::numbers::pi * (1. - 2. * (5027. * width + row) / world)); };
  Field dem(width * width), area(dem.size());
  for (Cell i = 0; i < dem.size(); ++i) {
    if (!(std::cin >> dem[i])) return 2;
    area[i] = radius * radius * 2 * pi / world * (sine(i / width) - sine(i / width + 1));
  }
  std::cout << std::setprecision(17);
  for (auto mode : {Neighbours::sides, Neighbours::sides_and_corners}) {
    Surface land({width, width, 1, 1, mode}, dem);
    std::vector<Cell> seeds;
    for (Cell i : land.perimeter())
      if (land.height(i) <= 0) seeds.push_back(i);
    Connection map(land, seeds);
    Curve all(land, area), reachable(map, area);
    const int degree = mode == Neighbours::sides ? 4 : 8;
    std::cout << degree << " levels";
    for (Cell i = 0; i < land.size(); ++i)
      std::cout << " " << map.level(i);
    std::cout << "\n";
    for (double h : {-1., 0., .5, 1., 2., 3., 4., 5., 6., 7., 8., 10.}) {
      auto e = all.at(h), c = reachable.at(h);
      std::cout << degree << " curve " << h << " " << e.cells << " " << e.area << " " << e.volume << " " << c.cells << " "
                << c.area << " " << c.volume << "\n";
    }
    for (double h : {1., 3., 5.}) {
      auto cuts = bottlenecks(map, h, area);
      auto max = std::max_element(cuts.loss.begin(), cuts.loss.end(), [](auto x, auto y) { return x.weight < y.weight; });
      std::cout << degree << " closure " << h << " " << std::distance(cuts.loss.begin(), max) << " " << max->cells << " "
                << max->weight << " " << cuts.connected.weight << " " << cuts.bridges.size() << "\n";
    }
    Field low = dem, high = dem;
    for (Cell i = 0; i < land.size(); ++i) {
      low[i] -= 1;
      high[i] += 1;
    }
    auto x = bounds(Surface(land.layout(), low), Surface(land.layout(), high), seeds, 2, 2);
    for (bool upper : {false, true}) {
      const auto& present = upper ? x.possible : x.certain;
      const auto& depth = upper ? x.max_depth : x.min_depth;
      double a = 0, v = 0;
      for (Cell i = 0; i < land.size(); ++i) {
        a += area[i] * present[i];
        v += area[i] * depth[i];
      }
      std::cout << degree << " bound " << upper << " " << a << " " << v << "\n";
    }
  }
}
