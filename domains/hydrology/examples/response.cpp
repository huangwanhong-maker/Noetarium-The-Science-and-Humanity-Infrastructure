// Compare pure travel time, a cascade and a nonparametric response.
// The source and output here are mean discharges over five seconds.
#include <hydrology/response_fit.hpp>

#include <array>
#include <iomanip>
#include <iostream>

using namespace hydrology::response;
namespace {
constexpr std::size_t points = 120, count = 48;
constexpr double dt = 5;
double loss(const Kernel& k, const Experiment& train) {
  auto q = route(k, train.source, points);
  double s = 0;
  for (auto m : train.readings)
    s += std::pow(m.value - q.received[m.first], 2);
  return s;
}
} // namespace

int main() {
  std::array<Experiment, 3> tests;
  for (auto& event : tests) {
    for (std::size_t i = 0; i < points; ++i) {
      double x, y;
      if (!(std::cin >> x >> y) || !std::isfinite(y)) return 1;
      event.source.push_back(x);
      event.readings.push_back({i, i + 1, y});
    }
  }
  auto& train = tests[1];
  double energy = std::inner_product(train.source.begin(), train.source.end(), train.source.begin(), 0.);
  double smooth = .05 * energy;
  Identification inverse(std::span<const Experiment>(&train, 1), count, smooth);
  auto& fit = inverse.estimate();
  Kernel direct{{1}}, shift = direct, nash;
  double travel = 0, shape = 0, scale = 0, lag_error = loss(direct, train), best = std::numeric_limits<double>::infinity();
  for (std::size_t j = 0; j < count; ++j) {
    auto k = delay(count, dt, j * dt);
    auto s = loss(k, train);
    if (s < lag_error) {
      travel = j * dt;
      shift = k;
      lag_error = s;
    }
  }
  for (int a = 1; a <= 4; ++a)
    for (int b = 1; b <= 30; ++b) {
      auto k = cascade(points, dt, a, b * dt);
      auto s = loss(k, train);
      if (s < best) {
        shape = a;
        scale = b * dt;
        nash = k;
        best = s;
      }
    }
  std::cout << std::setprecision(17) << travel << ' ' << shape << ' ' << scale << ' ' << smooth << ' ' << fit.rank << ' '
            << fit.gap << ' ' << fit.weighted_error << ' ' << fit.penalty << '\n';
  for (auto v : fit.kernel.fraction)
    std::cout << v << ' ';
  std::cout << '\n';
  // How far can a common discharge offset move before an active bin changes?
  auto bias = inverse.response(Vector(points, 1.));
  std::cout << bias.lower << ' ' << bias.upper;
  for (auto v : bias.derivative)
    std::cout << ' ' << v;
  std::cout << '\n';
  for (auto k : {direct, shift, nash, fit.kernel})
    for (auto& event : tests) {
      auto q = route(k, event.source, points);
      std::cout << q.after_window * dt << ' ' << q.unresolved * dt;
      for (double x : q.received)
        std::cout << ' ' << x;
      std::cout << '\n';
    }
}
