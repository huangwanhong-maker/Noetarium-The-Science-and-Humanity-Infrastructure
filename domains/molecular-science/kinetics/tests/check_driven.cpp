#include <molecular_science/kinetics/driven.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <string>

using namespace molecular_science::kinetics;

// Enumerate complete words, recording each passage between opposite basins.
// Includes windows with several crossings in both directions.
static void compare(calx::verification::Suite& s, const Vector& initial, const std::vector<Matrix>& p, const Vector& dt,
                    const Basins& basins) {
  auto actual = finite_window(initial, p, dt, basins);
  const std::size_t n = initial.size(), steps = p.size();
  std::vector<Matrix> traffic(steps, Matrix(n));
  std::vector<Vector> marginal(steps + 1, Vector(n)), inside = marginal, last = marginal, future = marginal;
  Vector departures(steps + 1), arrivals(steps + 1);
  double total = 0, elapsed = 0;
  auto in = [](const Group& q, std::size_t x) { return std::find(q.begin(), q.end(), x) != q.end(); };
  std::size_t words = 1;
  for (std::size_t t = 0; t <= steps; ++t)
    words *= n;
  for (std::size_t code = 0; code < words; ++code) {
    Group word(steps + 1);
    auto k = code;
    for (auto& x : word) {
      x = k % n;
      k /= n;
    }
    double w = initial[word.front()];
    for (std::size_t t = 0; t < steps; ++t)
      w *= p[t](word[t], word[t + 1]);
    if (!w) continue;
    std::optional<std::size_t> first;
    for (std::size_t t = 0; t <= steps; ++t) {
      auto x = word[t];
      marginal[t][x] += w;
      for (std::size_t u = t; u <= steps; ++u) {
        if (in(basins.source, word[u])) break;
        if (in(basins.target, word[u])) {
          future[t][x] += w;
          break;
        }
      }
      if (in(basins.source, x)) first = t;
      if (in(basins.target, x) && first) {
        total += w;
        departures[*first] += w;
        arrivals[t] += w;
        for (std::size_t j = *first; j < t; ++j) {
          if (j > *first) inside[j][word[j]] += w;
          traffic[j](word[j], word[j + 1]) += w;
          elapsed += dt[j] * w;
        }
        first.reset();
      }
      if (first) last[t][x] += w;
    }
  }
  auto close = [&](std::string tag, double a, double b) { s.check(tag, a - b, 2.e-12); };
  close("completed count", actual.completions, total);
  if (total)
    close("weighted duration", actual.duration.value(), elapsed / total);
  else
    s.require("no duration", !actual.duration);
  for (std::size_t t = 0; t <= steps; ++t) {
    const auto& r = actual.epochs[t];
    close("departure", r.starts, departures[t]);
    close("arrival", r.arrivals, arrivals[t]);
    if (t < steps) close("edge traffic", calx::linalg::norm1(actual.traffic[t] - traffic[t]), 0);
    for (std::size_t i = 0; i < n; ++i) {
      close("marginal", r.marginal[i], marginal[t][i]);
      close("successful occupancy", r.reactive[i], inside[t][i]);
      close("source history", r.source_mass[i], last[t][i]);
      if (marginal[t][i]) close("future", r.forward[i], future[t][i] / marginal[t][i]);
    }
  }
}

int main() {
  calx::verification::Suite s;
  Matrix a(4), b(4), c(4);
  a.a = {.8, .2, 0, 0, .3, .1, .6, 0, .1, .2, .3, .4, 0, .4, .6, 0};
  b.a = {.2, .1, .4, .3, .5, .5, 0, 0, 0, .1, .4, .5, .25, .25, .25, .25};
  c.a = {0, .2, .8, 0, 0, .9, .1, 0, .7, 0, 0, .3, 0, 0, 0, 1};
  compare(s, {.1, .2, .3, .4}, {a, b, c, b, a}, {.4, 1, 2, .3, 3}, {{0}, {3}});
  compare(s, {0, 1, 0, 0}, {c, b, a, c}, {.5, .4, .3, .2}, {{0, 2}, {1}});
  compare(s, {0, 0, 1, 0}, {b, c, a}, {.5, .5, .5}, {{2}, {0, 3}});
  compare(s, {1, 0, 0, 0}, {a}, {.6}, {{0}, {3}});

  Matrix flip(2);
  flip.a = {0, 1, 1, 0};
  const Basins pair{{0}, {1}};
  std::array kernels{flip, flip, flip};
  auto r = finite_window({1, 0}, kernels, std::array{.25, 8., .5}, pair);
  s.check("several crossings", r.completions - 2., 0.);
  s.check("exclude intervening wait", *r.duration - .375, 0.);
  auto reject = [&](std::string tag, auto f) {
    try {
      f();
      s.require(tag, false);
    } catch (const std::invalid_argument&) {
      s.require(tag, true);
    }
  };
  reject("bad initial", [&] { finite_window({.7, .4}, kernels, Vector(3, 1.), pair); });
  reject("empty schedule", [&] { finite_window({1., 0.}, {}, {}, pair); });
  reject("missing time", [&] { finite_window({1., 0.}, kernels, Vector(2, 1.), pair); });
  reject("negative time", [&] { finite_window({1., 0.}, kernels, Vector(3, -1.), pair); });
  reject("kernel size", [&] { finite_window({1., 0., 0.}, kernels, Vector(3, 1.), pair); });
  kernels[0](0, 0) = .1;
  reject("kernel normalization", [&] { finite_window({1., 0.}, kernels, Vector(3, 1.), pair); });
  return s.done();
}
