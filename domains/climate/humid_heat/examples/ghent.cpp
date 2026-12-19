// Read two campaigns from check_ghent.py in day-major order.
// Output row-level estimates, fixed-marginal diagnostics and exact
// permutation distributions, including simultaneous changes at both sites.
#include <climate/humid_heat/frequency.hpp>
#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace climate::humid_heat;
using Panel = std::vector<Air>;
constexpr int slots = 36;
constexpr int days = 7;
constexpr Tolerance tolerance{.4, 4., 100.};
constexpr std::array<Threshold, 6> cuts{{{17}, {18}, {18.5}, {19}, {19.5}, {18, 29}}};

Air station(int period, int site, double p) {
  double t, h, g, active, shortwave;
  std::cin >> t >> h >> g >> active >> shortwave;
  const Air a{t, h, p};
  const State x = evaluate(a);
  const Bounds range = envelope(a, tolerance);
  std::cout << "station " << period << ' ' << site << ' ' << t << ' ' << h << ' ' << g << ' ' << x.wet << ' '
            << x.vapour_pressure << ' ' << range.lower << ' ' << range.upper << ' ';
  if (active == -999)
    std::cout << "nan nan nan";
  else
    std::cout << active << ' ' << evaluate(at_fixed_vapour(a, active)).wet << ' ' << evaluate({active, h, p}).wet;
  std::cout << ' ' << shortwave << ' ' << p << '\n';
  return a;
}

void histogram(std::size_t index, int site, int coordinate, const BlockDistribution& dist) {
  std::cout << "blocks " << index << ' ' << site << ' ' << coordinate << ' ' << dist.observed << ' ' << dist.mean << ' '
            << dist.variance << ' ' << dist.first;
  for (auto x : dist.counts)
    std::cout << ' ' << x;
  std::cout << '\n';
}
void clocks(std::size_t index, int site, int coordinate, const ClockDistribution& dist) {
  std::cout << "clock " << index << ' ' << site << ' ' << coordinate << ' ' << dist.observed << ' ' << dist.mean << ' '
            << dist.variance << ' ' << dist.first;
  for (auto x : dist.probability)
    std::cout << ' ' << x;
  std::cout << '\n';
}
void matching(std::size_t index, int site, int coordinate, const Panel& a, Threshold c, Moisture m) {
  auto free = pairings(a, c, m);
  std::size_t lo = 0, hi = 0;
  double mu = 0, var = 0;
  for (int t = 0; t < slots; t++) {
    std::array<Air, days> group;
    for (int d = 0; d < days; d++)
      group[d] = a[d * slots + t];
    auto moment = pairings(group, c, m);
    lo += moment.least;
    hi += moment.most;
    mu += moment.mean;
    var += moment.variance;
  }
  std::cout << "pair " << index << ' ' << site << ' ' << coordinate << ' ' << free.least << ' ' << free.most << ' '
            << free.mean << ' ' << free.variance << ' ' << lo << ' ' << hi << ' ' << mu << ' ' << var << '\n';
  histogram(index, site, coordinate, block_pairings(a, days, c, m));
  clocks(index, site, coordinate, clock_pairings(a, days, c, m));
}
void run() {
  for (int period : {0, 1}) {
    std::array<Panel, 2> panel;
    for (int i = 0; i < slots * (period == 0 ? 6 : days); i++) {
      int trial, day, time;
      double p;
      std::cin >> trial >> day >> time >> p;
      if (trial != period || day != i / slots || time != 40 + i % slots)
        throw std::invalid_argument("wrong order or missing time");
      for (int site : {1, 2})
        panel[site - 1].push_back(station(period, site, p));
      auto d = contrast(panel[0].back(), panel[1].back());
      std::cout << "contrast " << period << ' ' << d.difference << ' ' << d.temperature << ' ' << d.humidity << ' '
                << d.temperature_at_fixed_vapour << ' ' << d.vapour << '\n';
    }
    if (period == 0) continue;
    for (std::size_t index = 0; index < cuts.size(); index++) {
      const auto c = cuts[index];
      for (int site : {1, 2}) {
        auto count = frequency(panel[site - 1], c, tolerance);
        std::cout << "frequency " << index << ' ' << site << ' ' << count.certain << ' ' << count.observed << ' '
                  << count.possible << '\n';
      }
      for (int coordinate : {0, 1}) {
        const auto m = coordinate == 0 ? Moisture::relative_humidity : Moisture::vapour_pressure;
        for (int site : {1, 2})
          matching(index, site, coordinate, panel[site - 1], c, m);
        histogram(index, 0, coordinate, block_pairings(panel[1], days, c, m, panel[0]));
        clocks(index, 0, coordinate, clock_pairings(panel[1], days, c, m, panel[0]));
      }
    }
  }
  std::cin >> std::ws;
  if (!std::cin.eof()) throw std::invalid_argument("trailing records");
}
} // namespace

int main() {
  try {
    std::cout << std::setprecision(17);
    std::cin.exceptions(std::ios::failbit | std::ios::badbit);
    run();
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
