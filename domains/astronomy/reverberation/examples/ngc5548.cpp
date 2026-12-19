#include <astronomy/reverberation/delays.hpp>
#include <iomanip>
#include <iostream>
#include <map>

namespace {
using namespace astronomy::reverberation;

std::vector<Candidate> hypothesis(int variant) {
  std::vector<Candidate> grid;
  auto add = [&](double lag, double width) { grid.push_back({{90., 1.4, {{Box{}}, {Box{lag, width, .65}}}}}); };
  if (variant == 0)
    add(0, 0);
  else
    for (int lag = 3; lag <= (variant == 4 ? 75 : 39); lag += 2)
      add(lag, variant == 1 ? 0 : 6);
  return grid;
}

void print(const Vector& values) {
  for (double x : values)
    std::cout << ' ' << x;
  std::cout << '\n';
}

void evaluate(int season, int variant, std::vector<Reading> data, std::size_t n) {
  if (variant == 3) {
    std::map<double, std::size_t> group;
    for (auto& r : data) {
      auto& e = r.epoch;
      e.group = group.try_emplace(e.time, group.size() + 1).first->second;
      e.noise *= std::sqrt(.5);
      e.loading = e.noise;
    }
  }
  std::span<const Reading> rows(data);
  auto grid = hypothesis(variant);
  auto result = assess(grid, rows.first(n), rows.subspan(n));
  auto key = [&](const char* metric) { std::cout << metric << ' ' << season << ' ' << variant; };
  key("density");
  print({result.training.log_density, result.log_score, result.updated.log_density});
  key("before");
  print(result.training.probability);
  key("after");
  print(result.updated.probability);
  key("prediction");
  print(result.moments.mean);
  key("covariance");
  print(result.moments.covariance.a);
}
} // namespace

int main() try {
  std::cout << std::setprecision(17);
  for (int season = 1; season <= 13; ++season) {
    std::size_t cont, line;
    if (!(std::cin >> cont >> line) || cont == 0 || line < 4 || cont > 300 || line > 300)
      throw std::invalid_argument("invalid season length");
    std::vector<Reading> data(cont + line);
    for (std::size_t i = 0; i < data.size(); ++i) {
      auto& r = data[i];
      if (!(std::cin >> r.epoch.time >> r.value >> r.epoch.noise))
        throw std::invalid_argument("expected time, flux and error");
      r.epoch.band = i >= cont;
    }
    for (int variant = 0; variant < 5; ++variant)
      evaluate(season, variant, data, cont + 3 * line / 4);
  }
  std::cin >> std::ws;
  return std::cin.eof() ? 0 : 1;
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
