// Consume the projected grid prepared by street.py. One output row per
// five-second interval. Coordinates increase east and south in the grid.
#include <hydrology/inundation/storm.hpp>
#include <array>
#include <cstdlib>
#include <iomanip>
#include <iostream>

using namespace hydrology::inundation;

int main() {
  std::size_t rows, cols;
  double dx, n, opening;
  if (!(std::cin >> rows >> cols >> dx >> n >> opening) || rows > 1000 || cols > 1000 || !(opening >= 0 && opening <= 1))
    return 1;
  auto count = rows * cols;
  std::vector<double> elevation(count);
  std::vector<Ground> ground(count, Ground{n});
  Interval rain{5, std::vector<Input>(count)};
  std::array<std::vector<std::size_t>, 2> squares;
  for (std::size_t i = 0; i < count; ++i) {
    int pot;
    if (!(std::cin >> elevation[i] >> rain.street[i].rainfall_mm_h >> pot) || pot < 0 || pot > 2) return 2;
    if (pot != 0) squares[pot - 1].push_back(i);
    rain.street[i].concentration_kg_m3 = 1; // check a uniform, conservative label
  }
  geography::terrain::Surface surface({rows, cols, dx, dx}, elevation);
  std::vector<sheet::Boundary> exits;
  for (std::size_t j = 0; j < cols; ++j)
    exits.push_back({j, sheet::Side::north, sheet::Kind::outfall});
  std::vector<Store> stores;
  std::vector<Inlet> inlets;
  for (std::size_t j = 0; j < squares.size(); ++j) {
    if (squares[j].empty()) return 3;
    // Free drainage through a 30 by 30 cm square. Split the total
    // effective aperture and weir length uniformly across its cells.
    stores.push_back({0., 1., 0., 0., unlimited});
    for (auto i : squares[j]) {
      double fraction = opening / squares[j].size();
      inlets.push_back({i, j, elevation[i], .6 * .09 * fraction, unlimited, 1.7 * 1.2 * fraction, true});
    }
  }
  District d(surface, ground, stores, inlets, exits);
  Options opt{.25, .003, 200000, {}};
  for (int k = 0; k < 6; ++k) {
    std::size_t cell;
    if (!(std::cin >> cell)) return 4;
    opt.gauges.push_back(cell);
  }
  std::vector<Interval> weather(60, rain);
  weather.resize(120, Interval{5});
  auto r = d.simulate(d.dry(), weather, opt);
  std::cout << std::setprecision(17);
  for (const auto& block : r.series) {
    std::cout << block.end_s << ' ' << block.rain.water << ' ' << block.remaining.water << ' ' << block.boundary.out.water;
    for (auto a : block.drainage.outlet)
      std::cout << ' ' << a.water;
    for (auto g : block.gauges)
      std::cout << ' ' << g.h;
    std::cout << ' ' << block.steps << '\n';
  }
  std::cerr << "steps " << r.steps << " volume and tag residual " << r.residual.water << " " << r.residual.tracer << '\n';
  return std::abs(r.residual.water) < 1e-11 && std::abs(r.residual.tracer) < 1e-11 ? 0 : 5;
}
