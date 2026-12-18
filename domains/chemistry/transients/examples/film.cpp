// Global analysis of the two perovskite matrices prepared by check_film.py.
#include <chemistry/transients/clusters.hpp>
#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace chemistry::transients;
struct Film {
  std::vector<Trace> channels, held, calibration, training;
};
bool omitted(double t) { return (t >= 1.2 && t <= 1.6) || (t >= 330 && t <= 630) || t >= 5030; }
bool sparse(int i) {
  constexpr std::array slots{1, 10, 18, 19, 20, 22, 25, 29, 39, 47, 55, 65, 66, 73, 85, 96};
  return std::find(slots.begin(), slots.end(), i) != slots.end();
}

Film read() {
  Film sample;
  for (int k = 0; k < 12; ++k) {
    Trace trace{(695. + 10 * k - 750) / 60., {}};
    Trace measured = trace;
    const bool excluded = k == 3 || k == 9;
    for (int i = 0; i < 108; ++i) {
      Point p;
      std::cin >> p.time >> p.signal;
      trace.points.push_back(p);
      if (excluded ? sparse(i) : !omitted(p.time)) measured.points.push_back(p);
    }
    if (excluded) {
      sample.held.push_back(std::move(trace));
      sample.calibration.push_back(std::move(measured));
    } else {
      sample.channels.push_back(std::move(trace));
      sample.training.push_back(std::move(measured));
    }
  }
  return sample;
}

std::vector<Variable> variables(const Model& m) {
  std::vector<Variable> vars;
  const auto n = m.lifetimes.size();
  for (std::size_t i = 0; i < n; ++i)
    vars.push_back({i, .015, 100000});
  vars.push_back({n, .015, .7});
  vars.push_back({n + 1, -.6, .6});
  vars.push_back({n + 2, -.6, .6});
  return vars;
}

Fit solve(const Film& sample, int count, bool scatter) {
  std::vector<double> tau = count == 3 ? std::vector<double>{.4, 40, 3000} : std::vector<double>{.4, 6, 130, 3000};
  Model model{tau, .12, {0, 0}, false, scatter, true};
  return fit(sample.training, model, variables(model));
}

void report(int id, const Film& sample, const Fit& solution) {
  const auto& p = solution.profile;
  const double missing = std::numeric_limits<double>::quiet_NaN();
  std::cout << "fit " << id << ' ' << solution.converged << ' ' << solution.rank << ' ' << solution.at_limit.size() << ' '
            << solution.degrees_of_freedom << ' ' << p.sum_squares;
  for (auto x : parameters(p.model))
    std::cout << ' ' << x;
  for (std::size_t i = 0; i < solution.varied.size(); ++i)
    std::cout << ' ' << (solution.covariance ? std::sqrt((*solution.covariance)(i, i)) : missing);
  std::cout << '\n';
  if (!solution.varied.empty()) {
    std::vector<std::size_t> delay_blocks;
    for (auto& trace : sample.training)
      for (std::size_t i = 0; i < trace.points.size(); ++i)
        delay_blocks.push_back(i);
    auto robust = clustered(solution, delay_blocks).value();
    std::cout << "blocks " << id << ' ' << robust.groups << ' ' << robust.rank;
    for (double x : robust.covariance.a)
      std::cout << ' ' << x;
    std::cout << '\n';
  }
  for (std::size_t b = 0; b < sample.channels.size(); ++b) {
    std::cout << "band " << id << ' ' << b;
    for (auto x : p.bands[b].amplitudes)
      std::cout << ' ' << x;
    std::cout << '\n';
    for (auto x : sample.channels[b].points) {
      auto forecast = predict(solution, b, x.time);
      std::cout << "time " << id << ' ' << b << ' ' << x.time << ' ' << forecast.mean << ' '
                << forecast.standard_error.value_or(missing) << '\n';
    }
  }
  // Calibrate only the amplitudes on 16 points per withheld band.
  // All shared parameters remain fixed.
  auto sparse_fit = project(sample.calibration, p.model);
  for (std::size_t b = 0; b < sample.held.size(); ++b) {
    auto& trace = sample.held[b];
    std::cout << "sparse " << id << ' ' << b;
    for (auto x : trace.points)
      std::cout << ' ' << evaluate(p.model, trace.coordinate, x.time, sparse_fit.bands[b].amplitudes);
    std::cout << '\n';
  }
}
} // namespace

int main() {
  std::cin.exceptions(std::ios::failbit | std::ios::badbit);
  std::cout << std::setprecision(17);
  const auto high = read();
  report(0, high, solve(high, 3, false));
  auto reference = solve(high, 4, false);
  report(1, high, reference);
  report(2, high, solve(high, 4, true));
  auto& model = reference.profile.model;
  constexpr std::array grid{1500., 2500., 4000., 6000., 10000.};
  auto results = sweep(high.training, model, variables(model), 3, grid);
  for (std::size_t j = 0; j < grid.size(); ++j) {
    const auto& trial = results[j].value();
    std::cout << "profile " << grid[j] << ' ' << trial.profile.sum_squares << ' ' << trial.converged << ' '
              << trial.at_limit.size() << '\n';
  }

  std::vector<std::size_t> labels;
  for (auto& trace : high.training)
    for (std::size_t i = 0; i < trace.points.size(); ++i)
      labels.push_back(i);
  auto deletions = jackknife(high.training, model, variables(model), labels);
  for (auto& deletion : deletions.deletions) {
    std::cout << "delete " << deletion.label;
    if (deletion.shift)
      for (double x : *deletion.shift)
        std::cout << ' ' << x;
    std::cout << '\n';
  }
  std::cout << "jackknife 1 " << deletions.rank;
  if (deletions.covariance)
    for (double x : deletions.covariance->a)
      std::cout << ' ' << x;
  std::cout << '\n';

  const auto low = read();
  report(3, low, solve(low, 3, false));
  report(4, low, solve(low, 4, false));
  report(5, low, solve(low, 4, true));
  report(6, low, fit(low.training, model, {}));
}
