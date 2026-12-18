// Independent epochs after the HIRES upgrade. Calibrate only the new
// offset on its first five visits, then hold both offset and orbit fixed.
#include <astronomy/radial_velocity/diagnostics.hpp>
#include <astronomy/radial_velocity/refine.hpp>
#include <array>
#include <iomanip>
#include <iostream>

using namespace astronomy::radial_velocity;

namespace {
struct Score {
  double offset, rmse, scatter;
};

Score score(const std::vector<Orbit>& terms, const std::vector<Datum>& later, double epoch, double jitter) {
  double sw = 0, residual = 0;
  Vector errors;
  for (Index i = 0; i < later.size(); ++i) {
    auto d = later[i];
    double z = d.value;
    for (auto o : terms)
      z -= velocity(o, d.time - epoch);
    if (i < 5) {
      auto w = 1 / (d.sigma * d.sigma + jitter * jitter);
      sw += w;
      residual += w * z;
    } else
      errors.push_back(z - residual / sw);
  }
  auto mu = std::accumulate(errors.begin(), errors.end(), 0.) / errors.size();
  double mse = 0, variance = 0;
  for (auto x : errors) {
    mse += x * x;
    variance += (x - mu) * (x - mu);
  }
  return {residual / sw, std::sqrt(mse / errors.size()), std::sqrt(variance / errors.size())};
}

void report(const Series& series, const std::vector<Datum>& later, bool eccentric) {
  Grid grid{.005, .05, 2048, eccentric ? Vector{0, .35, .65} : Vector{0}, 12};
  auto scan_result = scan(series, grid);
  if (scan_result.peaks.size() < 5) throw std::runtime_error("expected five grid maxima");
  std::optional<Fit> best;
  for (Index i = 0; i < 5; ++i) {
    auto seed = scan_result.peaks[i].shape;
    auto result = refine(series, std::array{Start{seed, .005, .05, eccentric ? .9 : 0.}});
    if (!result.converged) throw std::runtime_error("local fit did not converge");
    if (!best || result.fit.chi2 < best->chi2) best = std::move(result.fit);
  }
  auto p = best->orbits.front();
  auto cov = local_covariance(series, best->orbits).value();
  auto test = score(best->orbits, later, series.model().epoch, series.model().channels[0].jitter);
  std::cout << (eccentric ? "eccentric" : "circular") << ' ' << scan_result.templates << ' '
            << scan_result.peaks[0].shape.period << ' ' << p.shape.period << ' ' << p.shape.eccentricity << ' '
            << p.amplitude << ' ' << p.omega << ' ' << p.shape.mean << ' ' << best->coefficients[0] << ' '
            << best->coefficients[1] << ' ' << best->chi2 << ' ' << std::sqrt(cov(4, 4)) << ' ' << test.offset << ' '
            << test.rmse << ' ' << test.scatter << '\n';
}
} // namespace

int main() {
  try {
    std::vector<Datum> early, later;
    Datum d;
    while (std::cin >> d.time >> d.value >> d.sigma >> d.channel) {
      if (!(d.sigma > 0 && d.channel <= 2 && std::isfinite(d.time + d.value + d.sigma)))
        throw std::runtime_error("invalid input");
      (d.channel == 2 ? later : early).push_back(d);
    }
    if (!std::cin.eof() || early.size() != 138 || later.size() != 54)
      throw std::runtime_error("expected HD 3651 tables via tests/observations.py");
    std::sort(later.begin(), later.end(), [](auto a, auto b) { return a.time < b.time; });
    for (auto x : early)
      if (!(x.time < later.front().time)) throw std::runtime_error("epochs overlap");
    std::cout << std::setprecision(14);
    for (double jitter : {3., 5.}) {
      Model model;
      model.epoch = 2450000;
      model.channels = {{true, jitter}, {true, jitter}};
      Series series(early, model);
      auto baseline = score({}, later, model.epoch, jitter);
      std::cout << "jitter " << jitter << " offsets_only " << series.fit().chi2 << " rmse " << baseline.rmse << " scatter "
                << baseline.scatter << '\n';
      report(series, later, false);
      report(series, later, true);
    }
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
