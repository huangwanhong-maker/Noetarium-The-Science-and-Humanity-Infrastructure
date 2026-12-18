#include <climate_risk/support_design.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <random>
namespace {
using namespace climate_risk::index_support;
using calx::verification::Suite;
template <class F> bool invalid(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
void examples(Suite& s) {
  // One trigger, a single ambiguous yield, minimax between two
  // endpoints. The two lines meet at 0.6.
  Panel p{{1, {{1, {.2, .8}, {1}}}}};
  Terms t{1, 1, .5};
  auto m = fit(std::array{p}, t);
  s.check("balance endpoints", m.weights[0] - .6, 1e-9);
  s.check("gap", m.risk - .2, 1e-10);
  s.check("dual", m.lower_bound - .2, 1e-10);
  s.require("closed", m.converged);
  auto early = fit(std::array{p}, t, 1);
  s.require("bounded even if interrupted",
            !early.converged && early.solves == 1 && early.risk >= .2 - 1e-10 && early.lower_bound <= .2 + 1e-10);
  auto zero = fit(std::array{p}, {0, 1, .5});
  s.check("zero expected budget", zero.risk - .8, 1e-10);
  auto limited = fit(std::array{p}, {1, .4, .5});
  s.check("annual limit", limited.risk - .4, 1e-10);

  Panel a{{1, {{1, {1, 1}, {1, 0}}}}, {3, {{1, {.2, .2}, {0, 1}}}}};
  auto tail = fit(std::array{a}, {.1, .9, 1, .25, 1});
  s.check("worst season weight", tail.weights[0] - .4, 1e-10);
  s.check("worst season burden", tail.risk - .6, 1e-10);
  auto risk = support_plane(a, {1, 1, 1, .4, .5}, Vector{.5, .25});
  s.check("fractional tail mixture", risk.at(Vector{.5, .25}) - (.5 * (.25 + .625) + .05 * (.75 + .375)) / 2, 1e-10);
  auto alternative = a;
  for (auto& year : alternative)
    std::swap(year.districts[0].signals[0], year.districts[0].signals[1]);
  auto both = fit(std::array{a, alternative}, {.3, 1, .5, .2, 1});
  s.check("robust choice", both.weights[0] - .3, 1e-10);
  s.check("symmetric alternative", both.weights[1] - .3, 1e-10);
  s.check("risk across scenarios", both.risk - .7, 1e-10);
  s.require("no dictionary", invalid([&] { fit(std::array{a, p}, t); }));
  s.require("no scenarios", invalid([&] { fit({}, t); }));
  s.require("bad tolerance", invalid([&] { fit(std::array{p}, t, 1, 0); }));
  s.require("bad tail", invalid([&] { fit(std::array{p}, {1, 1, 1, -.5, 1}); }));
  s.require("bad penalty", invalid([&] { fit(std::array{p}, {1, 1, -1}); }));
  s.require("bad slope dimension", invalid([&] { risk.at(Vector{1}); }));
}

// An independent risk calculation for three equiprobable years and a
// half-mass tail. Enumerate two-dimensional rules on a 0.01 mesh.
// Rounding down a feasible rule retains feasibility and changes loss
// by at most .02, since the derivative in each coordinate is <= 1.
void grids(Suite& s) {
  std::mt19937 rng(75);
  auto random = [&] { return double(rng() % 101) / 100; };
  for (int run = 0; run < 32; ++run) {
    Terms t{.1 + .4 * random(), .2 + .6 * random(), random(), .5, random()};
    std::array<Panel, 2> panels;
    for (auto& scenario : panels) {
      for (int k = 0; k < 3; ++k) {
        Season year{1, {}};
        for (int i = 0; i < 3; ++i) {
          double a = random(), b = random();
          year.districts.push_back({1, {std::min(a, b), std::max(a, b)}, {random(), random()}});
        }
        scenario.push_back(year);
      }
    }
    auto evaluate = [&](double x, double y) {
      double worst = 0;
      for (const auto& scenario : panels) {
        double budget = 0;
        std::array<double, 3> loss{};
        for (int k = 0; k < 3; ++k) {
          double annual = 0;
          for (const auto& d : scenario[k].districts) {
            auto pay = x * d.signals[0] + y * d.signals[1];
            annual += pay / 3;
            loss[k] += std::max(d.need.upper - pay, t.excess_cost * (pay - d.need.lower)) / 3;
          }
          budget += annual / 3;
          if (annual > t.annual_limit + 1e-10) return 2.;
        }
        if (budget > t.mean_budget + 1e-10 || x + y > 1 + 1e-10) return 2.;
        std::sort(loss.begin(), loss.end());
        worst = std::max(worst, ((1 - t.tail_weight) * loss[0] + loss[1] + (1 + t.tail_weight) * loss[2]) / 3);
      }
      return worst;
    };
    const auto f = fit(panels, t);
    s.require("converges", f.converged && f.risk >= f.lower_bound - 1e-10);
    const auto x = f.weights[0], y = f.weights[1];
    s.check("feasible", f.risk - evaluate(x, y), 1e-9);
    auto plane = support_plane(panels[0], t, f.weights);
    double grid = 2;
    for (int i = 0; i <= 100; ++i)
      for (int j = 0; j <= 100 - i; ++j)
        grid = std::min(grid, evaluate(.01 * i, .01 * j));
    s.require("bracket", grid + .000001 >= f.risk && grid - .020001 <= f.lower_bound);
    double violation = 0;
    for (int i = 0; i < 30; ++i) {
      Vector w{random(), random()};
      violation = std::max(violation, plane.at(w) - support_plane(panels[0], t, w).at(w));
    }
    s.check("supporting plane", violation, 1e-12);
  }
}
} // namespace
int main() {
  Suite s;
  examples(s);
  grids(s);
  return s.done();
}
