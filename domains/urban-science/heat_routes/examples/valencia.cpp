// Numeric street and prism tables are prepared by valencia.py.
// Each undirected segment becomes two links with reversed spatial bands.
#include <urban/heat_routes/shade.hpp>
#include <iomanip>
#include <iostream>

namespace {
using namespace urban::heat_routes;
template <class T> T take() {
  T value;
  if (!(std::cin >> value)) throw std::invalid_argument("incomplete Valencia input");
  return value;
}
Point point() { return {take<double>(), take<double>()}; }
Line line() {
  Line v(take<std::size_t>());
  for (auto& p : v)
    p = point();
  return v;
}
} // namespace

int main() {
  const auto vertices = line();
  const auto edges = take<std::size_t>();
  std::vector<Link> links;
  for (std::size_t j = 0; j < edges; ++j)
    links.push_back({take<std::size_t>(), take<std::size_t>(), take<Second>(), {}});
  std::vector<Block> blocks(take<std::size_t>());
  for (auto& b : blocks) {
    b.height = take<double>();
    b.footprint = line();
    b.holes.resize(take<std::size_t>());
    for (auto& r : b.holes)
      r = line();
  }
  const ShadeMap shade(std::move(blocks), 1.1);
  std::vector<Sun> solar(take<std::size_t>());
  for (auto& s : solar)
    s = {take<double>(), take<double>()};
  std::cout << std::setprecision(17);
  for (std::size_t j = 0; j < edges; ++j) {
    auto& a = links[j];
    Link back{a.to, a.from, a.seconds, {}};
    const Line path{vertices.at(a.from), vertices.at(a.to)};
    std::cout << "segment " << j;
    for (auto sun : solar) {
      auto v = shade.snapshot(path, sun);
      std::cout << " " << v.integrate(0, a.seconds);
      back.profiles.push_back(v.reversed());
      a.profiles.push_back(std::move(v));
    }
    std::cout << "\n";
    links.push_back(std::move(back));
  }
  const Network graph(vertices.size(), std::move(links));
  const auto queries = take<std::size_t>();
  for (std::size_t i = 0; i < queries; ++i) {
    const Request r{take<std::size_t>(), {take<std::size_t>()}, 0, take<Second>()};
    const auto f = graph.frontier(r);
    const auto m = select(f);
    const auto& chosen = f.walks[m.index];
    std::cout << "walk " << i << " " << f.walks.size() << " " << f.generated << " " << f.walks.front().elapsed << " "
              << chosen.elapsed << " " << m.score;
    for (auto v : m.clairvoyant)
      std::cout << " " << v;
    for (auto v : chosen.exposure)
      std::cout << " " << v;
    double baseline = std::numeric_limits<double>::infinity();
    for (const auto& w : f.walks) {
      if (w.elapsed > f.walks.front().elapsed) break;
      baseline = std::min(baseline, *std::max_element(w.exposure.begin(), w.exposure.end()));
    }
    std::cout << " " << baseline;
    for (auto e : chosen.links)
      std::cout << " " << e;
    std::cout << "\n";
  }
}
