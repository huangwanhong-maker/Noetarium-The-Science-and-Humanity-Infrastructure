// A fixed split by solar date. tests/stream_observations.py reads the
// public USGS archives, checks time steps and supplies one site-year.
#include <hydrology/metabolism_fit.hpp>
#include <hydrology/oxygen_monitor.hpp>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>

namespace {
using namespace hydrology::metabolism;
using Sample = std::array<double, 4>; // DO, temperature, depth, light
struct Record {
  std::array<Sample, 96> values;
  Window window(double pressure) const {
    Window w{values.front()[0], {}};
    for (std::size_t j = 1; j < values.size(); ++j) {
      auto midpoint = [&](std::size_t i) { return std::midpoint(values[j - 1][i], values[j][i]); };
      w.intervals.push_back({1. / 96, midpoint(2), midpoint(3), midpoint(1), values[j][0], pressure});
    }
    return w;
  }
};

void evaluate(const std::vector<Record>& train, const std::vector<Record>& holdout, double process_sd, double pressure) {
  const Noise noise{.05, process_sd, .05};
  std::vector<Window> training;
  std::array<double, 95> climatology{};
  for (const auto& day : train) {
    training.push_back(day.window(pressure));
    for (std::size_t j = 0; j < 95; ++j)
      climatology[j] += day.values[j + 1][0] / train.size();
  }
  std::vector<double> grid;
  for (int step = 0; step <= 60; ++step)
    grid.push_back(step * .5);
  const auto fit = profile(training, grid, noise);
  for (const auto& trial : fit.trials) {
    const auto m = trial.fits[0].rates;
    std::cout << m.k600 << ' ' << m.production << ' ' << m.respiration << ' ' << trial.negative_log_likelihood << '\n';
  }

  const auto m = fit.best().fits[0].rates;
  std::array<double, 4> squared{};
  double bias = 0, covered = 0;
  for (const auto& day : holdout) {
    const auto w = day.window(pressure);
    const auto y = forecast(w, m, noise);
    for (std::size_t j = 0; j < 95; ++j) {
      const auto& z = y.states[j];
      const double saturation = hydrology::oxygen::saturation_mg_l(w.intervals[j].celsius, pressure);
      const std::array predictions{z.predicted.mean, w.initial_mg_l, climatology[j], saturation};
      const double truth = day.values[j + 1][0];
      bias += predictions[0] - truth;
      if (std::abs(predictions[0] - truth) <= 1.6448536269514722 * std::sqrt(z.measurement_variance)) ++covered;
      for (std::size_t k = 0; k < squared.size(); ++k)
        squared[k] += std::pow(predictions[k] - truth, 2);
    }
  }
  const double n = 95. * holdout.size();
  std::cout << m.k600;
  for (auto x : squared)
    std::cout << ' ' << std::sqrt(x / n);
  std::cout << ' ' << bias / n << ' ' << covered / n << '\n';
}

// A separate exercise with later training dates reserved for calibration.
void coverage(const std::vector<Record>& train, const std::vector<Record>& holdout) {
  constexpr double limit = 7, step = 1. / 96;
  const Noise noise{.05, .7, .05};
  std::vector<Window> fitting, calibration;
  for (std::size_t i = 0; i < train.size(); ++i)
    (i < 3 * train.size() / 5 ? fitting : calibration).push_back(train[i].window(101.325));
  std::vector<double> grid;
  for (int j = 0; j <= 60; ++j)
    grid.push_back(.5 * j);
  const auto rates = profile(fitting, grid, noise).best().fits[0].rates;
  const auto c = calibrate(calibration, rates, noise, .9);
  double width = 0, covered = 0, actual = 0, hours_error = 0, hours_width = 0;
  for (const auto& day : holdout) {
    const auto b = band(c, day.window(101.325)).value();
    std::vector<Reading> readings;
    bool inside = true;
    for (std::size_t i = 0; i < 95; ++i) {
      const double y = day.values[i + 1][0];
      readings.push_back({b.center[i].time_days, y});
      const double lo = *b.lower[i].mg_l, hi = *b.upper[i].mg_l;
      inside = inside && y >= lo && y <= hi;
      width += hi - lo;
    }
    if (inside) ++covered;
    const auto hours = [](const auto& x) { return 24 * exposure(x, limit, step).below_days; };
    const double observed = hours(readings);
    actual += observed;
    hours_error += std::abs(observed - hours(b.center));
    hours_width += hours(b.lower) - hours(b.upper);
  }
  const double n = holdout.size();
  std::cout << rates.k600 << ' ' << *c.multiplier << ' ' << covered / n << ' ' << width / (95 * n) << ' ' << actual / n
            << ' ' << hours_error / n << ' ' << hours_width / n << '\n';
}
} // namespace

int main() {
  std::cout << std::setprecision(16);
  std::vector<Record> train, holdout;
  int sample;
  while (std::cin >> sample) {
    if (sample != 0 && sample != 1) throw std::invalid_argument("expected zero for training or one for holdout");
    auto& day = (sample == 0 ? train : holdout).emplace_back();
    for (auto& row : day.values)
      for (auto& x : row)
        if (!(std::cin >> x) || !std::isfinite(x) || x < 0) throw std::invalid_argument("invalid day");
  }
  if (!std::cin.eof() || train.empty() || holdout.empty()) throw std::invalid_argument("expected two nonempty periods");
  evaluate(train, holdout, .7, 101.325);
  evaluate(train, holdout, .35, 101.325);
  coverage(train, holdout);
}
