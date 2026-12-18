#include <urban/bikeshare/planning.hpp>
#include <urban/bikeshare/shortage.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <functional>

namespace {
using namespace urban::bikeshare;
using calx::verification::Suite;

template <class Error = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const Error&) {
    return true;
  }
  return false;
}

Curve curve(std::size_t c, Rates r, double t = 1, double f = 0) { return forecast(c, std::array{period(t, r, f)}); }

void binary(Suite& tests) {
  const double h = 2.7, p = 2.1, r = 5.4;
  auto c = curve(1, {p, r}, h);
  for (std::size_t i = 0; i <= 1; ++i) {
    auto o = c.start[i];
    double steady = p / (p + r), offset = (1 - i) - steady;
    double empty = steady + offset * std::exp(-(p + r) * h);
    double time = h * steady + offset * (1 - std::exp(-(p + r) * h)) / (p + r);
    tests.check(i ? "binary endpoint, full start" : "binary endpoint, empty start",
                std::abs(o.empty - empty) + std::abs(o.full + empty - 1), 1e-13);
    tests.check(i ? "binary occupation, full start" : "binary occupation, empty start",
                std::abs(o.empty_hours - time) + std::abs(o.full_hours + time - h), 1e-13);
    tests.check(i ? "binary denials, full start" : "binary denials, empty start",
                std::abs(o.lost_pickups - p * time) + std::abs(o.lost_returns - r * (h - time)), 1e-12);
  }
  // With one dock and equal request intensities, the rejection intensity
  // is constant at every instant, regardless of current occupancy.
  auto x = curve(1, {3, 3}, h).start[0];
  tests.check("state-independent rate of rejection", std::abs(x.lost() - 3 * h), 1e-12);
  tests.check("combined rejection count has Poisson variance", std::abs(x.variance() - 3 * h), 1e-12);
  tests.check("at least one rejection", std::abs(x.any_denial + std::exp(-3 * h) - 1), 1e-13);
  tests.require("denial and endpoint are different events", x.any_denial > x.empty && x.any_denial > x.full);
  auto inactive = curve(3, {0, 0}, 4);
  auto a = inactive.start.front(), b = inactive.start.back();
  tests.require("idle period retains endpoint law", a.empty == 1 && b.full == 1 && inactive.start[2].stock == 2);
  tests.require("idle occupation without denials",
                a.empty_hours == 4 && b.full_hours == 4 && b.any_denial == 0 && a.lost() == 0);
}

void one_direction(Suite& tests) {
  const auto pickups = curve(8, {6, 0}, 1.7, 1);
  const auto returns = curve(8, {0, 6}, 1.7, 1);
  double max_mean = 0, max_var = 0, max_probability = 0;
  for (std::size_t i = 0; i <= 8; ++i) {
    double weight = std::exp(-3.4), m = 0, v = 0, p = 0;
    for (int k = 0; k < 120; ++k) {
      const double lost = std::max(3. * k - i, 0.);
      m += weight * lost;
      v += weight * lost * lost;
      if (lost > 0) p += weight;
      weight *= 3.4 / (k + 1);
    }
    const auto& a = pickups.start[i];
    const auto& b = returns.start[8 - i];
    max_mean = std::max(max_mean, std::abs(m - a.lost_pickups) + std::abs(m - b.lost_returns));
    max_var = std::max(max_var, std::abs(v - m * m - a.variance()) + std::abs(v - m * m - b.variance()));
    max_probability = std::max(max_probability, std::abs(p - a.any_denial) + std::abs(p - b.any_denial));
  }
  tests.check("partial service in batches against Poisson series", max_mean, 1e-12);
  tests.check("second moments against Poisson series", max_var, 1e-11);
  tests.check("one-sided event probabilities", max_probability, 1e-12);
  auto singles = curve(8, {6, 0}, 1.7);
  tests.check("preserve mean in group-size perturbation", std::abs(pickups.attempted.pickups - singles.attempted.pickups),
              1e-14);
  tests.require("larger batches can increase expected loss", pickups.start[8].lost() > singles.start[8].lost());
  auto tiny = curve(2, {1e-16, 0}, 1).start[0];
  tests.check("rare denials calculated directly", std::abs(tiny.any_denial / 1e-16 - 1), 1e-12);
}

Matrix generator(std::size_t c, Rates r) {
  Matrix q(c + 1);
  for (std::size_t i = 0; i <= c; ++i) {
    if (i) {
      q(i, i - 1) = r.pickups;
      q(i, i) -= r.pickups;
    }
    if (i < c) {
      q(i, i + 1) = r.returns;
      q(i, i) -= r.returns;
    }
  }
  return q;
}

void chronology(Suite& tests) {
  const Period early = period(.75, {6, 1}), late = period(1.25, {1, 8}, .4, 4);
  const auto c = forecast(12, std::array{early, late});
  const auto reverse = forecast(12, std::array{late, early});
  const auto q = generator(12, {6, 1});
  auto a = transition(12, early), b = transition(12, late), law = a * b;
  double diff = 0, mass = 0, stock = 0, conservation = 0, bound = 0;
  for (std::size_t i = 0; i <= 12; ++i) {
    auto ref = tyche::processes::transition_row(q, i, .75);
    double sum = 0, expected = 0;
    for (std::size_t j = 0; j <= 12; ++j) {
      diff = std::max(diff, std::abs(a(i, j) - ref[j]));
      sum += law(i, j);
      expected += j * law(i, j);
    }
    const auto& f = c.start[i];
    mass = std::max(mass, std::abs(1 - sum));
    stock = std::max(stock, std::abs(expected - f.stock) + std::abs(law(i, 0) - f.empty) + std::abs(law(i, 12) - f.full));
    double change = c.attempted.returns - f.lost_returns - c.attempted.pickups + f.lost_pickups;
    conservation = std::max(conservation, std::abs(f.stock - i - change));
    bound = std::max(bound, std::abs(f.covariance) - std::sqrt(f.variance_pickups * f.variance_returns));
  }
  tests.check("ordinary chain endpoint law against Tyche", diff, 1e-13);
  tests.check("probability conserved", mass, 1e-13);
  tests.check("backward rewards against chronological transition product", stock, 1e-12);
  tests.check("only served requests change inventory", conservation, 1e-12);
  tests.check("joint count covariance is positive semidefinite", bound, 1e-13);
  tests.require("period order matters", c.start[6].stock > reverse.start[6].stock + 2);
  auto large = curve(6, {120, 80}, 1, .2);
  auto split = forecast(6, std::vector<Period>(16, period(1. / 16, {120, 80}, .2)));
  auto long_law = transition(6, period(1, {120, 80}, .2));
  tests.check("subdivision preserves forecast variance", std::abs(large.start[1].variance() - split.start[1].variance()),
              1e-10);
  tests.check("scaling and squaring on long intervals", std::abs(large.start[3].empty - long_law(3, 0)), 1e-12);
  auto idle_first = forecast(12, std::array{period(.5, {}), early});
  auto active_first = forecast(12, std::array{early, period(.5, {})});
  tests.check("idle suffix occupation follows active period",
              std::abs(idle_first.start[0].empty_hours - active_first.start[0].empty_hours - .5 * (1 - a(0, 0))), 1e-12);
}

void tails(Suite& tests) {
  // Starting empty with pickup-only groups, every attempted request is lost.
  auto lost = shortage(3, 0, std::array{period(1, {6, 0}, 1, 3)}, 17);
  double p = std::exp(-2.), excess = 0, remaining = .1, integral = 0;
  Series exact(18);
  Series atoms;
  for (int i = 0; i < 90; ++i) {
    exact[std::min(3 * i, 17)] += p;
    excess += std::max(0, 3 * i - 17) * p;
    atoms.push_back(p);
    p *= 2. / (i + 1);
  }
  for (std::size_t i = atoms.size(); i-- > 0 && remaining > 0;) {
    auto used = std::min(remaining, atoms[i]);
    integral += 3 * i * used;
    remaining -= used;
  }
  double diff = 0;
  for (std::size_t i = 0; i < exact.size(); ++i)
    diff += std::abs(exact[i] - lost.mass[i]);
  tests.check("batch count law with truncated support", diff, 1e-13);
  tests.check("overflow keeps exact excess moment", std::abs(lost.excess - excess), 1e-13);
  tests.check("expected shortfall splits a probability atom",
              std::abs(lost.expected_shortfall(.9).value() - integral / .1), 1e-12);
  tests.require("unresolved tail returns no estimate", !lost.expected_shortfall(.99999));
  auto schedule = std::array{period(.75, {8, 4}), period(.5, {}), period(1.7, {12, 18}, .3, 4)};
  auto profile = forecast(8, schedule);
  for (std::size_t i = 0; i <= 8; ++i) {
    auto law = shortage(8, i, schedule, 5);
    diff += std::abs(law.mean() - profile.start[i].lost()) + std::abs(law.mass[0] - 1 + profile.start[i].any_denial) +
            std::abs(std::accumulate(law.mass.begin(), law.mass.end(), 0.) - 1);
  }
  tests.check("forward capped count law and backward moments agree", diff, 1e-12);
  Belief b{3, 0, {{{2, 1}, .4}, {{1, 6}, .6}}};
  auto mixed = shortage(b, 2, 1, 12, .5);
  tests.check("posterior mixture retained in shortage distribution",
              std::abs(mixed.mean() - service(b, 1, .5).start[2].lost()), 1e-12);
  tests.require("opening stock checked", rejects([&] { shortage(3, 4, schedule, 1); }));
  tests.require("positive cap required", rejects([&] { shortage(3, 1, schedule, 0); }));
  tests.require("shortfall level checked", rejects([&] { lost.expected_shortfall(1); }));
}

void learning(Suite& tests) {
  const std::vector<Observation> rows{{1, 0, .2, 4}, {2, 3, .5, 1}, {0, 0, .2, 2}, {1, 1, .5, 5}};
  const std::vector<Hypothesis> grid{{{0, 0}, 2}, {{2, 3}, 4}, {{7, 2}, 1}};
  auto h = calibrate(4, rows, grid);
  using tyche::processes::panel_log_likelihood;
  auto evaluate = [](const Series& p) { return generator(4, {p[0], p[1]}); };
  double l1 = panel_log_likelihood(evaluate, {2, 3}, rows), l2 = panel_log_likelihood(evaluate, {7, 2}, rows);
  double total = 4 * std::exp(l1) + std::exp(l2);
  tests.check("weighted panel evidence against Tyche", std::abs(h.log_evidence - std::log(total / 7)), 1e-12);
  tests.check("posterior mass and prior normalization", std::abs(h.posterior[2].mass - std::exp(l2) / total), 1e-12);
  tests.require("impossible hypothesis has no mass", h.posterior[0].mass == 0);
  tests.require("belief concentration", h.effective_support > 1 && h.effective_support < 2);
  auto noisy = calibrate(4, rows, grid, 1);
  tests.require("contamination protects against impossible reports", noisy.posterior[0].mass > 0);
  std::array<Observation, 1> same{{{1, 1, 1}}};
  auto quiet = calibrate(4, same, std::array{grid[0]}, std::log(2.));
  auto law = predictive(quiet, 1);
  tests.check("half reset kernels", std::abs(law(2, 2) - .6) + std::abs(law(3, 1) - .1), 1e-13);
  tests.require("no truck shocks included in demand forecasts", service(quiet, 1).start[2].stock == 2);
  auto b = service(h, 1.5);
  tests.check("mean requests integrated over beliefs", std::abs(b.attempted.returns - 1.5 * h.mean.returns), 1e-12);
  auto mixture_test = mixture(std::array{curve(1, {}), curve(1, {4, 0})}, std::array{2., 2.});
  tests.check("between-scenario variance retained", std::abs(mixture_test.start[0].variance() - 6), 1e-12);
  Matrix m(2);
  m.a = {.75, .25, .5, .5};
  auto score_test = score(m, std::array<Observation, 2>{{{0, 1, 1, 2}, {1, 1, 1, 1}}});
  tests.check("binary ranked score equals Brier", std::abs(score_test.ranked - (2 * .75 * .75 + .25) / 3), 1e-13);
  tests.check("both boundary events on binary support", std::abs(score_test.empty_brier - score_test.full_brier), 1e-13);
  tests.check("ranked score for persistence", std::abs(score_test.persistence_ranked - 2. / 3), 1e-13);
  tests.check("weighted logarithmic score", std::abs(score_test.log_loss - std::log(32.) / 3), 1e-13);
  tests.require("unseen event receives infinite log loss",
                std::isinf(score(Matrix::identity(2), std::array<Observation, 1>{{{1, 0, 1}}}).log_loss));
}

void optimization(Suite& tests) {
  const std::vector<Station> stations{{4, {curve(4, {.2, 2}), curve(4, {3, .4}, 1, .9)}, 1.8},
                                      {0, {curve(3, {4, 1}), curve(3, {1, .3})}},
                                      {1, {curve(4, {2, .1}), curve(4, {2, 5}, 1, .8)}, .75},
                                      {2, {curve(3, {.1, 5}), curve(3, {2, 2})}}};
  const Series weights{3, 1};
  double objective = 0, coverage = 0;
  bool conserved = true, limits = true, found = true;
  for (std::size_t budget = 0; budget <= 6; ++budget) {
    struct Candidate {
      double floor, cost;
    };
    std::vector<Candidate> all;
    std::function<void(std::size_t, int, int, double, double)> search = [&](std::size_t j, int added, int taken,
                                                                            double floor, double loss) {
      if (j == stations.size()) {
        if (added == taken && static_cast<std::size_t>(added) <= budget) all.push_back({floor, loss});
        return;
      }
      const auto& s = stations[j];
      for (std::size_t i = 0; i < s.scenarios.front().start.size(); ++i) {
        double level = floor, total = loss;
        for (std::size_t k = 0; k < weights.size(); ++k) {
          const auto& c = s.scenarios[k];
          const auto& x = c.start[i];
          total += weights[k] / 4 * s.priority * (x.lost_pickups + x.lost_returns);
          level = std::min({level, 1 - x.lost_pickups / c.attempted.pickups, 1 - x.lost_returns / c.attempted.returns});
        }
        int delta = static_cast<int>(i) - static_cast<int>(s.initial);
        search(j + 1, added + std::max(delta, 0), taken + std::max(-delta, 0), level, total);
      }
    };
    search(0, 0, 0, 1, 0);
    double best = 0;
    for (auto x : all)
      best = std::max(best, x.floor);
    for (auto goal : {Goal::least_loss, Goal::max_min})
      for (double lower : {0., .1, .25, .5, .8}) {
        auto out = rebalance(stations, weights, {budget, goal, lower});
        coverage = std::max(coverage, std::abs(best - out.attainable_fill));
        if (bool(out.plan) != (lower <= best)) found = false;
        if (!out.plan) continue;
        auto& p = *out.plan;
        double bound = goal == Goal::max_min ? best : lower;
        double least = std::numeric_limits<double>::infinity();
        for (auto x : all)
          if (x.floor >= bound) least = std::min(least, x.cost);
        objective = std::max(objective, std::abs(least - p.expected_cost));
        std::size_t total = 0, changes = 0;
        for (std::size_t j = 0; j < stations.size(); ++j) {
          total += p.targets[j];
          if (p.targets[j] > stations[j].initial) changes += p.targets[j] - stations[j].initial;
        }
        conserved &= total == 7 && changes == p.moved && changes <= budget;
        limits &= p.minimum_fill + 1e-13 >= bound;
      }
  }
  tests.check("weighted cost and second-stage tie break against full enumeration", objective, 1e-12);
  tests.check("max-min directional fill against full enumeration", coverage, 1e-13);
  tests.require("hard floor infeasibility reported", found);
  tests.require("fleet and movement conserved", conserved);
  tests.require("all attained service floors respected", limits);
  std::array<Station, 2> idle{{{0, {curve(2, {})}}, {2, {curve(2, {})}}}};
  auto untouched = rebalance(idle, Series{1}, {std::numeric_limits<std::size_t>::max()});
  tests.require("idle directions unconstrained, ties choose no move",
                untouched.plan->minimum_fill == 1 && untouched.plan->moved == 0);
  std::array<Station, 2> pair{{{0, {curve(3, {4, 0})}}, {3, {curve(3, {0, 4})}}}};
  auto moved = rebalance(pair, Series{1}, {2}).plan.value();
  tests.require("move from return-heavy to pickup-heavy", moved.targets == std::vector<std::size_t>{2, 1});
  pair[0].change_limit = 1;
  tests.require("station-level change limit restricts transfers", rebalance(pair, Series{1}, {3}).plan->moved == 1);
  pair[1].change_limit = 0;
  tests.require("supply chain disruption keeps fleet at home", rebalance(pair, Series{1}, {3}).plan->moved == 0);
  tests.check("zero-demand direction contributes no lost requests",
              std::abs(moved.expected_cost - pair[0].scenarios[0].start[2].lost_pickups -
                       pair[1].scenarios[0].start[1].lost_returns),
              1e-13);
}

void failures(Suite& tests) {
  tests.require("invalid capacity", rejects([] { curve(0, {1, 2}); }));
  tests.require("capacity overflow", rejects([] { curve(std::numeric_limits<std::size_t>::max(), {}); }));
  tests.require("invalid duration", rejects([] { curve(4, {}, 0); }));
  tests.require("invalid rates", rejects([] { curve(3, {-1, 1}); }) && rejects([] { curve(1, {0, NAN}); }));
  tests.require("empty schedule", rejects([] { forecast(4, {}); }));
  tests.require("invalid burst share", rejects([] { period(1, {}, 2); }));
  tests.require("empty group", rejects([] { transition(2, Period{1, {{0, {1, 2}}}}); }));
  tests.require("unsupported horizon", rejects([] { curve(1, {1e7, 1}); }));
  tests.require("incompatible capacities", rejects([] { mixture(std::array{curve(2, {}), curve(3, {})}, Series{1, 1}); }));
  tests.require("zero mixture mass", rejects([] { mixture(std::array{curve(2, {})}, Series{0}); }));
  auto malformed = curve(1, {});
  malformed.start[1].stock = NAN;
  tests.require("mixtures require finite forecasts", rejects([&] { mixture(std::array{malformed}, Series{1}); }));
  auto short_curve = curve(2, {3, 2}, .3);
  auto split_curve = forecast(2, std::array{period(.1, {3, 2}), period(.2, {3, 2})});
  tests.check(
      "equivalent decimal horizons mix",
      std::abs(mixture(std::array{short_curve, split_curve}, Series{1, 1}).start[1].lost() - short_curve.start[1].lost()),
      1e-13);
  std::vector<Observation> rows{{0, 1, 1}};
  std::vector<Hypothesis> grid{{{0, 0}, 1}};
  tests.require("empty panel", rejects([&] { calibrate(2, {}, grid); }));
  tests.require("impossible observations", rejects<std::domain_error>([&] { calibrate(2, rows, grid); }));
  tests.require("invalid nuisance intensity", rejects([&] { calibrate(2, rows, grid, -1); }));
  tests.require("invalid prior", rejects([&] { calibrate(2, rows, std::array<Hypothesis, 1>{{{{1, 1}, NAN}}}); }));
  tests.require("posterior mass checked", rejects([&] { predictive(Belief{1, 0, {}}, 1); }));
  tests.require("bad observed state",
                rejects([&] { score(Matrix::identity(2), std::array<Observation, 1>{{{1, 2, 1}}}); }));
  tests.require("prediction must be stochastic", rejects([&] { score(Matrix(3), rows); }));
  tests.require("forecast horizon mismatch",
                rejects([&] { score(Matrix::identity(2), std::array<Observation, 2>{{{1, 1, 1}, {0, 0, 2}}}); }));
  std::array<Station, 1> station{{{1, {curve(2, {1, 2})}}}};
  tests.require("minimum fill is a fraction", rejects([&] { rebalance(station, Series{1}, {0, Goal::least_loss, 1.1}); }));
  tests.require("one mass per scenario", rejects([&] { rebalance(station, Series{1, 1}, {1}); }));
  station[0].initial = 3;
  tests.require("stock checked", rejects([&] { rebalance(station, Series{1}, {1}); }));
  station[0].initial = 1;
  station[0].scenarios[0].start[0].lost_returns = 4;
  tests.require("no more denials than attempts", rejects([&] { rebalance(station, Series{1}, {1}); }));
}
} // namespace

int main() {
  Suite checks;
  binary(checks);
  one_direction(checks);
  chronology(checks);
  tails(checks);
  learning(checks);
  optimization(checks);
  failures(checks);
  return checks.done();
}
