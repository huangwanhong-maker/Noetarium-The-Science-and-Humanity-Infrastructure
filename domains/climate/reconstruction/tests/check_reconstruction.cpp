#include <climate/reconstruction/skill.hpp>
#include <calx/verification/check.hpp>
#include <functional>

namespace {
using namespace climate::reconstruction;
using calx::verification::Suite;
void reject(Suite& s, const char* why, std::function<void()> f) {
  try {
    f();
    s.require(why, false);
  } catch (const std::invalid_argument&) {
    s.require(why, true);
  }
}

void windows(Suite& s) {
  Rectangular archive(84, 3);
  for (size_t t = 0; t < 84; ++t)
    for (size_t i = 0; i < 3; ++i)
      archive(t, i) = t + 100 * i;
  const std::vector<Signal> stations{{{1, 0, .5}, {1, -2, .5}}, {{2}}};
  const std::vector<Signal> targets{{{0, 1}}, {{0, -1, 1}, {0, 1, -1}}};
  archive(24, 2) = NAN;
  auto tr = seasonal(archive, 0, 61, 0, targets, stations);
  s.require("only aligned complete trajectories", tr.anchors == std::vector<size_t>{12, 36, 48});
  s.require("lead lag and missing exclusions", tr.omitted == 3);
  for (size_t j = 0; j < tr.anchors.size(); ++j) {
    double t = tr.anchors[j];
    s.check("mean of two readings", tr.predictions(0, j) - 99 - t, 0);
    s.check("future target", tr.targets(0, j) - t - 1, 0);
    s.check("signed contrast", tr.targets(1, j) + 2, 0);
    s.check("second sensor", tr.predictions(1, j) - 200 - t, 0);
  }
  auto now = sample(archive, 60, targets, 0, 61);
  s.require("future readings inaccessible", !now.at(0) && !now.at(1));
  auto check = sample(archive, 60, targets, 0, 62);
  s.require("truth supplied separately", check[0] == 61. && check[1] == -2.);
  auto values = sample(archive, 24, stations, 0, 61);
  s.require("preserve partially missing reports", values[0] == 123. && !values[1]);
  const auto r = Matrix::identity(2);
  const std::vector<size_t> both{1, 0}, some{1}, duplicate{1, 1};
  const auto sensors = reports(tr, r, values, both);
  s.require("masked at readout", sensors.reliability == Vector{1, 0} && sensors.observed[0] == 123.);
  const auto none = reports(tr, r, values, some);
  s.require("station selection", none.reliability == Vector{0, 0});
  auto fit = tyche::assimilation::EnsembleTransform(3, {&sensors, 1});
  const auto predicted = moments(fit.apply(tr.targets));
  s.check("past reading and future target", predicted[0].mean - 33. + 8. * 336 / 337, 1e-12);
  s.check("target variance", predicted[0].variance - 336. / 337, 1e-12);
  s.check("deterministic contrast", predicted[1].variance, 1e-20);
  // Changing every value beyond the train/issue boundary has no effect.
  for (size_t i = 61; i < 84; ++i)
    for (size_t j = 0; j < 3; ++j)
      archive(i, j) = 1e8;
  auto repeat = seasonal(archive, 0, 61, 0, targets, stations);
  s.require("held-out data cannot affect training",
            tr.predictions.a == repeat.predictions.a && tr.targets.a == repeat.targets.a);
  reject(s, "too few trajectories", [&] { seasonal(archive, 0, 35, 0, targets, stations); });
  reject(s, "invalid phase", [&] { seasonal(archive, 0, 50, 12, targets, stations); });
  reject(s, "invalid anchor", [&] { sample(archive, 60, stations, 0, 60); });
  reject(s, "duplicate sensor", [&] { reports(tr, r, values, duplicate); });
  reject(s, "unknown column", [&] { sample(archive, 0, std::vector<Signal>{{{3}}}, 0, 20); });
  reject(s, "invalid coefficient", [&] { sample(archive, 0, std::vector<Signal>{{{0, 0, NAN}}}, 0, 20); });
  auto extreme = sample(archive, 30, std::vector<Signal>{{{1, std::numeric_limits<int>::min()}}}, 0, 80);
  s.require("extreme negative month is outside", !extreme[0]);
  archive(48, 1) = INFINITY;
  reject(s, "infinite input", [&] { seasonal(archive, 0, 61, 0, targets, stations); });
}

void scoring(Suite& s) {
  const auto f = moments(Rectangular::from_rows({{1e13, 1e13 + 1, 1e13 + 2}}));
  s.check("large level", f[0].mean - (1e13 + 1), 0);
  s.check("small spread", f[0].variance - 1, 0);
  s.check("point forecast", gaussian_crps({5, 0}, 8) - 3, 0);
  s.check("Gaussian median", gaussian_crps({0, 1}, 0) - .233694977255109, 1e-14);
  // Independent numerical integral of squared error of the CDF.
  for (double y : {-2., 0., 1., 3.}) {
    double integral = 0;
    for (int i = -100000; i < 100000; ++i) {
      const double z = (i + .5) * .0001;
      const double e = .5 * std::erfc(-z / std::numbers::sqrt2) - (z >= y);
      integral += e * e * .0001;
    }
    s.check("integrated CDF score", gaussian_crps({0, 1}, y) - integral, 1e-9);
  }
  Verification v(1.);
  v.add({2, 1}, {5, 0}, 1., 3.);
  v.add({2, 1}, {4, 0}, 0.);
  v.add({}, {}, std::nullopt);
  v.add({}, {}, 1e6, 0);
  auto ev = v.result();
  s.require("paired support", ev.forecast.count == 2 && ev.forecast.weight == 4);
  s.check("mean signed error", ev.forecast.bias - 1.25, 0);
  s.check("root mean square", ev.forecast.rmse - std::sqrt(1.75), 1e-14);
  s.check("normal band", ev.forecast.coverage - .75, 0);
  s.check("typical spread", ev.forecast.spread - 1, 0);
  s.check("mean squared skill", ev.mse_skill.value() - (1 - 1.75 / 16), 1e-14);
  s.check("CRPS skill", ev.crps_skill.value() - (1 - ev.forecast.crps / 4), 1e-14);
  reject(s, "negative variance", [&] { v.add({}, {0, -1}, 1.); });
  s.require("failed baseline did not update trial", v.result().forecast.count == 2);
  reject(s, "no data", [] { Verification().result(); });
  reject(s, "negative weight", [&] { v.add({}, {}, 2., -1); });
  Verification exact;
  exact.add({1, 1}, {1, 0}, 1.);
  s.require("zero reference losses", !exact.result().mse_skill && !exact.result().crps_skill);
}
} // namespace
int main() {
  Suite s;
  windows(s);
  scoring(s);
  return s.done();
}
