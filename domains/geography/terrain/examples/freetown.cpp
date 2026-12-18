// Drainage comparison at fixed released elevation samples. The caller
// supplies one decoded tile. Heights and centre distances are in metres.
#include <geography/terrain/transport.hpp>
#include <iomanip>
#include <iostream>
#include <numbers>

int main() {
  using namespace geography::terrain;
  constexpr double radius = 6371008.8, pi = std::numbers::pi;
  constexpr Cell width = 256;
  constexpr double world = 8192. * width, dlon = 2 * pi / world;
  auto y = [](double row) { return pi - (3902. * width + row) * dlon; };
  const double spacing = radius * dlon / std::cosh(y(width / 2));
  Field z(width * width), area(z.size());
  for (Cell i = 0; i < z.size(); ++i) {
    if (!(std::cin >> z[i])) return 2;
    const auto row = i / width;
    if (z[i] > 0) area[i] = radius * radius * dlon * (std::tanh(y(row)) - std::tanh(y(row + 1)));
  }
  Surface land({width, width, spacing, spacing, Neighbours::sides_and_corners}, z);
  std::vector<Cell> outlets;
  Mask low(z.size());
  for (Cell i = 0; i < z.size(); ++i) {
    low[i] = z[i] <= 0;
    if (land.boundary(i) || low[i]) outlets.push_back(i);
  }
  Connection map(land, outlets);
  std::cout << std::setprecision(17);
  // Common conditioned heights so each method sees identical terrain.
  Field level(z.size());
  for (Cell i = 0; i < z.size(); ++i)
    level[i] = map.level(i);
  for (auto rule : {Rule{Method::steepest}, Rule{Method::angular}, Rule{Method::multiple}, Rule{Method::multiple, 4},
                    Rule{Method::multiple, 1.1, Plateau::split}}) {
    Routing flow(map, rule);
    auto flux = transport(flow, area);
    Mask channel(z.size());
    for (Cell i = 0; i < z.size(); ++i)
      channel[i] = flux.through[i] >= 250000.;
    auto passage = first_hit(flow, channel, level);
    auto destinations = first_hit(flow, low, level);
    for (Cell i = 0; i < z.size(); ++i) {
      const auto& hit = passage[i];
      const auto& arrival = hit.conditional.value_or(Arrival{});
      std::cout << level[i] << " " << flow.flat_rank(i) << " " << flux.through[i] << " " << destinations[i].probability
                << " " << hit.probability << " " << arrival.distance << " "
                << (hit.conditional ? level[i] - arrival.target : 0) << "\n";
    }
  }
}
