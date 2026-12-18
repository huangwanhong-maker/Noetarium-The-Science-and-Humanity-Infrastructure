#include <air_quality/monitoring.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace air_quality::monitoring;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

void mapping(Suite& s) {
  const Covariance c{4, 1.2, .6, .3};
  std::vector<Reading> stations{{{0, 0, {.5}}, 12, .2, 0}, {{1, 0, {.8}}, 16, .3, 1},   {{0, 1, {.15}}, 10, .1, 0},
                                {{1, 1, {.6}}, 14, .4, 1}, {{.6, .3, {.9}}, 14, .2, 2}, {{2, 0, {.7}}, 17, .5, 2}};
  const std::array cells{Cell{{.2, .4, {.1}}, 100}, Cell{{.8, .9, {.3}}, 200}, Cell{{1.5, .7, {.45}}, 300}};
  const Site addition{.5, .5, {.9}};
  const Surface map(stations, c);
  const auto area = map.population(cells, 13);
  s.check("augmented system mean", area.average.mean - 11.808242698628531, 1e-11);
  s.check("augmented system variance", area.average.variance - 1.866600437261234, 1e-11);
  s.check("expected population above threshold", area.expected_above - 174.29403076280408, 1e-9);
  s.check("population total", area.population - 600, 0);
  const double gain = map.gain(cells, addition, .15);
  s.check("augmented system candidate gain", gain - .007136172568532953, 1e-11);
  s.require("noisy instrument less informative", map.gain(cells, addition, 9) < gain);
  double mean = 0, variance = 0, diag = 0;
  for (const auto& a : cells) {
    const auto pred = map.predict(a.at);
    mean += a.population * pred.mean / 600;
    diag += a.population * a.population * pred.variance / 360000.;
    for (const auto& b : cells) {
      s.check("symmetric error covariance", map.covariance(a.at, b.at) - map.covariance(b.at, a.at), 1e-13);
      variance += a.population * b.population * map.covariance(a.at, b.at) / 360000.;
    }
  }
  s.check("area average", area.average.mean - mean, 1e-12);
  s.check("area quadratic form", area.average.variance - variance, 1e-12);
  s.require("diagonal shortcut can understate uncertainty", diag < variance);
  const auto validation = validate_blocks(stations, c);
  s.require("held-out groups", validation.folds == 3);
  double sum = 0;
  for (const auto& row : stations) {
    auto train = stations;
    std::erase_if(train, [&](const auto& item) { return row.block == item.block; });
    const auto error = Surface(train, c).predict(row.at).mean - row.value;
    sum += error * error;
  }
  s.check("no same-block training", validation.kriging_rmse - std::sqrt(sum / stations.size()), 1e-13);
  for (double reading : {0., 20.}) {
    auto extended = stations;
    extended.push_back({addition, reading, .15, 3});
    const auto next = Surface(extended, c).population(cells, 13);
    s.check("candidate gain checked by refitting", area.average.variance - next.average.variance - gain, 1e-12);
  }
  for (auto& r : stations)
    r.value = 7 + 4 * r.at.predictors[0];
  const Surface linear(stations, c);
  s.check("affine intercept", linear.coefficients()[0] - 7, 1e-12);
  s.check("affine slope", linear.coefficients()[1] - 4, 1e-12);
  s.check("drift reproduction", linear.predict(addition).mean - 10.6, 1e-12);
  for (auto& r : stations)
    r.at.predictors = {1.};
  s.require("reject redundant covariate", rejects([&] { Surface degenerate(stations, c); }));
  s.require("reject empty population", rejects([&] { map.population({}, 13); }));
  s.require("reject invalid candidate noise", rejects([&] { map.gain(cells, addition, -1); }));
  s.require("reject missing covariates", rejects([&] { map.predict({0, 0, {}}); }));
}

void limits(Suite& s) {
  const Covariance c{2., 1., 1.};
  const Reading one{{0, 0, {}}, 9, 0, 0}, two{{1, 0, {}}, 4, 0, 1};
  const Surface constant(std::array{one}, c);
  s.check("exact sample at the threshold", constant.population(std::array{Cell{one.at, 10}}, 9).expected_above, 0);
  s.check("collocated exact instrument adds nothing", constant.gain(std::array{Cell{two.at, 1}}, one.at, 0), 0);
  s.check("ordinary kriging at one station", constant.predict(two.at).mean - 9, 1e-13);
  s.check("ordinary kriging prediction variance", constant.predict(two.at).variance - 4 * (1 - std::exp(-1.)), 1e-12);
  const Surface exact(std::array{one, two}, c);
  s.check("noiseless reading recovered", exact.predict(one.at).mean - 9, 1e-12);
  s.check("noiseless observation variance", exact.predict(two.at).variance, 1e-12);
  s.check("IDW midpoint", inverse_distance(std::array{one, two}, {.5, 0, {}}) - 6.5, 1e-13);
  s.check("IDW coincident average", inverse_distance(std::array{one, Reading{one.at, 11, .1, 0}, two}, one.at) - 10,
          1e-13);
  s.require("reject duplicate exact station", rejects([&] { Surface invalid(std::array{one, one}, c); }));
  s.require("reject single block", rejects([&] { validate_blocks(std::array{one}, c); }));
  s.require("reject invalid correlation lengths", rejects([&] { Surface invalid(std::array{one}, Covariance{2, 0, 1}); }));
}
} // namespace
int main() {
  Suite s;
  mapping(s);
  limits(s);
  return s.done();
}
