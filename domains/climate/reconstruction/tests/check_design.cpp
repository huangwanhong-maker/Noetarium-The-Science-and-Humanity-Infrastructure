#include <climate/reconstruction/network.hpp>
#include <climate/reconstruction/skill.hpp>
#include <calx/verification/check.hpp>
#include <random>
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

void scenarios(Suite& s) {
  // Independent standardized targets. Each of the first two sensors
  // reports one target. The third, less noisy sensor sees both.
  const auto a = Rectangular::from_rows({{1, -1, 0}, {1 / std::sqrt(3.), 1 / std::sqrt(3.), -2 / std::sqrt(3.)}});
  Rectangular b(3, 3);
  for (size_t j = 0; j < 3; ++j) {
    b(0, j) = a(0, j);
    b(1, j) = a(1, j);
    b(2, j) = a(0, j) + a(1, j);
  }
  const Trajectories t{a, b, {}, 0};
  Matrix error = .1 * Matrix::identity(3);
  NetworkCase base(t, error, {1, 1});
  s.check("trace", base.prior() - 2, 1e-14);
  Design design({base}, {1, 1, 1});
  const auto result = design.solve(2);
  s.require("greedy selects sum", std::count(result.greedy.sensors.begin(), result.greedy.sensors.end(), 2) == 1);
  s.require("two direct readings", result.best.sensors == std::vector<size_t>{0, 1});
  s.require("greedy is strictly suboptimal", result.best.loss + .03 < result.greedy.loss);
  s.check("two direct measurements", result.best.loss - 2. / 11, 1e-14);
  s.check("one combined reading", design.evaluate({2}).loss - 1 - 1. / 21, 1e-14);
  s.require("subset count", result.exhaustive && result.evaluated == 7);
  auto stop = design.solve(2, 1);
  s.require("stopped early", !stop.exhaustive && stop.lower <= result.best.loss && stop.best.loss >= result.best.loss);
  s.check("all observable lower bound", stop.lower - design.evaluate({0, 1, 2}).loss, 1e-14);
  s.require("exact cap", design.solve(2, 7).exhaustive);
  s.require("unaffordable", design.solve(0).best.sensors.empty());
  // A nonlinear interaction of outages: the worst-case objective
  // improves only if both candidates are installed.
  NetworkCase east(t, error, {1, 1}, {true, false, false});
  NetworkCase west(t, error, {1, 1}, {false, true, false});
  const Design robust({east, west}, {2, 3, 1}, Objective::worst);
  const auto protect = robust.solve(5);
  s.require("no improvement from single worst-case purchase", protect.greedy.sensors.empty());
  s.check("hedged loss", protect.best.loss - 1 - 1. / 11, 1e-14);
  s.require("all available funds", protect.best.spent == 5);
  s.require("save money at exact ties", robust.solve(4).best.spent == 0);
  const Design expected({east, west}, {2, 3, 1}, Objective::mean, {1, 3});
  auto route = expected.solve(3);
  s.require("more probable outage", route.best.sensors == std::vector<size_t>{1});
  s.check("weighted episode", route.best.loss - (2 + 3 * (1 + 1. / 11)) / 4, 1e-14);
  const uint64_t big = std::numeric_limits<uint64_t>::max();
  const auto price = Design({base}, {big, big, big}).solve(big);
  s.require("no integer wrap", price.evaluated == 4 && price.best.spent == big);
  reject(s, "no weights", [&] { NetworkCase x(t, error, {0, 0}); });
  reject(s, "no case", [&] { Design x({}, {1, 2, 3}); });
  reject(s, "bad cost", [&] { Design x({base}, {1, 0, 2}); });
  reject(s, "missing cost", [&] { Design x({base}, {1, 2}); });
  reject(s, "invalid subset", [&] { design.evaluate({1, 1}); });
  reject(s, "invalid sensor", [&] { design.evaluate({3}); });
  reject(s, "no case mass", [&] { Design x({base}, {1, 2, 3}, Objective::mean, {0}); });
  reject(s, "outage size", [&] { NetworkCase x(t, error, {1, 1}, {false}); });
  reject(s, "bad errors", [&] { NetworkCase x(t, Matrix(3), {1, 1}); });
}

void cross_check(Suite& s) {
  std::mt19937 rng(9922);
  std::normal_distribution<double> draw;
  // All subsets against *member-space* square-root updates, including
  // nonstationary availability and correlated measurement errors.
  size_t checked = 0;
  double worst = 0, worstGain = 0;
  for (size_t n : {3, 7, 11}) {
    Trajectories t{Rectangular(3, n), Rectangular(6, n), {}, 0};
    for (double& z : t.targets.a)
      z = draw(rng);
    for (double& z : t.predictions.a)
      z = draw(rng);
    Matrix r(6);
    std::vector<bool> available{true, true, false, true, true, true};
    std::vector<std::optional<double>> readings;
    for (size_t i = 0; i < 6; ++i) {
      for (size_t j = 0; j < 6; ++j)
        r(i, j) = .5 * std::pow(.8, std::abs(int(i) - int(j)));
      if (available[i])
        readings.push_back(draw(rng));
      else
        readings.push_back(std::nullopt);
    }
    Vector weights{.2, 1, 2};
    NetworkCase scenario(t, r, weights, available, 1.5);
    Design design({scenario}, {1, 2, 1, 3, 1, 2});
    Vector byBudget(11, std::numeric_limits<double>::infinity());
    for (unsigned mask = 0; mask < 64; ++mask) {
      std::vector<size_t> sel;
      for (unsigned j = 0; j < 6; ++j)
        if (mask & (1u << j)) sel.push_back(j);
      const auto result = design.evaluate(sel);
      const auto sensors = reports(t, r, readings, sel);
      auto fit = tyche::assimilation::EnsembleTransform(n, {&sensors, 1}, 1.5);
      const auto f = moments(fit.apply(t.targets));
      const auto g = scenario.gain(sel);
      auto anchors = moments(t.predictions), means = moments(t.targets);
      for (size_t k = 0; k < 3; ++k) {
        double mu = means[k].mean;
        for (size_t j = 0; j < 6; ++j) {
          if (!available[j] && g(k, j) != 0) throw std::logic_error("failed station affects gain");
          mu += g(k, j) * (sensors.observed[j] - anchors[j].mean);
        }
        worstGain = std::max(worstGain, std::abs(mu - f[k].mean));
      }
      double direct = 0;
      for (size_t k = 0; k < 3; ++k)
        direct += weights[k] * f[k].variance;
      worst = std::max(worst, std::abs(direct - result.loss));
      for (size_t j = result.spent; j < byBudget.size(); ++j)
        byBudget[j] = std::min(byBudget[j], direct);
      ++checked;
    }
    for (size_t i = 0; i < byBudget.size(); ++i) {
      const auto result = design.solve(i);
      s.check("optimal trace for every budget", result.best.loss - byBudget[i], 1e-11);
      s.require("feasible and complete", result.exhaustive && result.best.spent <= i);
    }
  }
  s.require("all forecast scenarios", checked == 192);
  s.check("gain applied to observed innovations", worstGain, 1e-10);
  // Perfectly correlated measurement errors cancel for a difference.
  const auto g = Rectangular::from_rows({{1, -1}, {1, 1}});
  auto v = replay_error(g, Vector{1, 1}, Vector{3, 2}, Vector{2, 1}, Rectangular::from_rows({{2}, {2}}));
  s.check("cancelled common error", v[0].expected(), 0);
  s.check("summed common error", v[1].expected() - 41, 0);
  s.check("noiseless component", v[1].noiseless - 25, 0);
  s.check("noise component", v[1].measurement - 16, 0);
  s.check("observation and member space agree", worst, 1e-11);
}
} // namespace
int main() {
  Suite s;
  scenarios(s);
  cross_check(s);
  return s.done();
}
