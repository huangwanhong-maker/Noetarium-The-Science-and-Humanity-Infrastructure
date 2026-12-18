#include <klimax/triggering/calibration.hpp>
#include <klimax/triggering/evidence.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <string_view>

namespace {
using namespace klimax::triggering;
using calx::random::Stream;
using calx::verification::Suite;

template <class E = std::invalid_argument, class F> void rejects(Suite& suite, std::string_view name, F f) {
  bool caught = false;
  try {
    f();
  } catch (const E&) {
    caught = true;
  }
  suite.require(name, caught);
}

void sampling(Suite& s) {
  const Window w(0, 2);
  const Kernel k(1);
  Stream rng(9523, 0, 0, 0);
  // Empty initial state. Integrated exact renewal response under a
  // constant immigrant intensity, including the critical limit.
  for (double n : {0., 0.6, 1., 1.2}) {
    const double expected = n == 1 ? 4 : 2 / (1 - n) + n * std::expm1(-2 * (1 - n)) / ((1 - n) * (1 - n));
    double total = 0;
    constexpr int repetitions = 24000;
    for (int i = 0; i < repetitions; ++i)
      total += simulate(w, k, {n, {1}}, rng).times().size();
    s.check("finite-window cluster mean", total / repetitions - expected, n < 1 ? .06 : .13);
  }
  double descendants = 0;
  constexpr int repetitions = 30000;
  for (int i = 0; i < repetitions; ++i)
    descendants += simulate(w, k, {.8, {0}}, rng, {-0.3}).times().size();
  s.check("conditional offspring after known parent",
          descendants / repetitions - .8 * std::exp(-.3) * (1 - std::exp(-.4)) / .2, .038);
  const Window blocks(0, {{4, 0, {0, .4, 1}}, {6, 1}, {9, 0}});
  const Catalogue data(blocks, {.2, .3, 5.9, 6.1, 6.2, 6.9}, {-1, -.5});
  bool preserved = true;
  double cdf = 0;
  for (int i = 0; i < 5000; ++i) {
    const auto random = conditional_null(data, rng);
    const auto& times = random.times();
    preserved &= random.past() == data.past() && times.size() == 6 && times[1] < 4 && times[2] >= 4 && times[2] < 6 &&
                 times[3] >= 6;
    for (std::size_t j = 0; j < 2; ++j)
      cdf += std::log1p(times[j] / .4) / std::log(11.);
  }
  s.require("null preserves segment counts and history", preserved);
  s.check("conditional Omori positions are uniform in exposure", cdf / 10000 - .5, .01);

  const Kernel mix({{1, .05}, {2, .7}});
  const Model truth{.63, {.9}};
  auto a = Stream(431, 0, 0, 1), b = a;
  auto synthetic = simulate(Window(0, 4000), mix, truth, a);
  auto repeat = simulate(Window(0, 4000), mix, truth, b);
  s.require("reproducible cluster draws", synthetic.times() == repeat.times());
  const Likelihood l(synthetic, mix);
  const auto f = l.fit();
  s.check("mixture mass recovery", f.model.mass - truth.mass, .045);
  s.check("immigration recovery", f.model.rates[0] - truth.rates[0], .085);
  const auto trace = l.evaluate(truth);
  s.check("integrated gap empirical distribution", *trace.exponential_distance(), .025);
  s.check("compensation at fitted mixture", l.evaluate(f.model).compensator / synthetic.times().size() - 1, 1e-10);
  s.check("interior optimum score", f.score / l.exposure(), 4e-11);
}

void alternatives(Suite& s) {
  // A prescribed one-unit high-rate interval with regularly spaced
  // arrivals. A constant baseline misreads this pulse as excitation.
  Values times;
  for (int i = 0; i < 5; i++)
    times.push_back(5. + 10 * i);
  for (int i = 0; i < 100; i++)
    times.push_back(50 + (i + 0.5) / 100.);
  for (int i = 0; i < 5; i++)
    times.push_back(55. + 10 * i);
  const Catalogue flat(Window(0, 100), times);
  const Catalogue forced(Window(0, {{50, 0}, {51, 1}, {100, 0}}), times);
  const std::vector<Kernel> menu{Kernel(.01), Kernel(.1), Kernel(.5), Kernel(2)};
  auto a = Stream(731, 3, 7, 1), b = a;
  const auto naive = calibrate(flat, menu, 99, a);
  const auto adjusted = calibrate(forced, menu, 99, b);
  s.require("external pulse mimics near-unit branching", naive.observed.best.model.mass > .8);
  s.require("prespecified forcing explains pulse", adjusted.observed.best.model.mass < .05);
  s.check("naive null false signal on pulse", naive.probability() - .01, 1e-15);
  s.require("count conditioning controls pulse", adjusted.probability() > .2);
  s.require("add-one correction retains positive probability", naive.probability() > 0);
  // Reusing an identical uniform stream makes the shape-search inclusion
  // test pointwise, independently of Monte Carlo calibration precision.
  auto c = Stream(531, 3, 1, 5), d = c;
  auto full = calibrate(flat, menu, 23, c);
  auto single = calibrate(flat, std::span(menu).first(1), 23, d);
  bool dominates = full.observed.statistic() >= single.observed.statistic();
  for (std::size_t i = 0; i < 23; i++)
    dominates &= full.null_statistics[i] >= single.null_statistics[i];
  s.require("search repeated on the same null paths", dominates);
  const auto ties = calibrate(Catalogue(Window(0, 1), {}), menu, 8, c);
  s.require("likelihood ties count against rejection", ties.exceedances == 8 && ties.probability() == 1);
}

void evidence(Suite& s) {
  const Window w(0, {{3, 0}, {5, 1, {0, 1, 1}}, {9, 0}});
  const Catalogue data(w, {.3, .9, 1., 1.02, 3.2, 4.8, 6, 6.1, 7.9}, {-.2});
  const std::array<Alternative, 2> fixed{{{Kernel(.1), {.5, {.6, 1}}, 3}, {Kernel(1), {.2, {.8, .4}}, 1}}};
  const auto e = Evidence(data, fixed);
  s.require("one look per event plus silence", e.path().size() == data.times().size() + 1 && e.terminal().time == 9);
  const auto f = Likelihood(data, fixed[0].kernel), g = Likelihood(data, fixed[1].kernel);
  const double first = f.evaluate(fixed[0].model).log_likelihood;
  const double second = g.evaluate(fixed[1].model).log_likelihood;
  s.check("mixture of whole path densities",
          e.terminal().log_predictive - std::log(.75 * std::exp(first) + .25 * std::exp(second)), 1e-13);
  s.check("last null denominator profiles correct exposure", e.terminal().log_poisson - f.poisson_log_likelihood(), 1e-13);

  // Fit each prefix independently with explicit constant and log exposures.
  double discrepancy = 0;
  for (std::size_t i = 0; i < data.times().size(); i++) {
    const auto t = data.times()[i];
    const double area0 = std::min(3., t) + std::max(t - 5., 0.);
    const double area1 = t <= 3 ? 0. : std::log((std::min(t, 5.) + 1) / 4);
    double a = 0, b = 0, log_shape = 0;
    for (std::size_t j = 0; j <= i; j++) {
      const auto x = data.times()[j];
      if (x < 3 || x >= 5)
        ++a;
      else {
        ++b;
        log_shape -= std::log1p(x);
      }
    }
    const double poisson = a * (std::log(a / area0) - 1) + (b ? b * (std::log(b / area1) - 1) : 0) + log_shape;
    discrepancy = std::max(discrepancy, std::abs(e.path()[i].log_poisson - poisson));
  }
  s.check("prefix Poisson supremum by direct grouping", discrepancy, 1e-13);
  auto plus = data.times();
  plus.push_back(8.3);
  plus.push_back(8.4);
  auto later = Evidence(Catalogue(w, plus, data.past()), fixed);
  bool causal = true;
  for (std::size_t i = 0; i < data.times().size(); i++)
    causal &= later.path()[i].log_e() == e.path()[i].log_e();
  s.require("future events leave all earlier readings alone", causal);
  const auto shapes = std::array{Kernel(.01), Kernel(.1), Kernel(1)};
  const auto bands = e.confidence(shapes, .1);
  bool contains = true;
  double residual = 0;
  const double cut = e.terminal().log_predictive - std::log(10.);
  for (const auto& component : bands) {
    const auto likelihood = Likelihood(data, shapes[component.kernel]);
    const auto optimum = likelihood.fit();
    const auto& interval = component.interval;
    contains &= interval.lower <= optimum.model.mass && optimum.model.mass <= *interval.upper;
    residual = std::max(residual, std::abs(likelihood.profile(*interval.upper).log_likelihood - cut));
    if (interval.lower > 0)
      residual = std::max(residual, std::abs(likelihood.profile(interval.lower).log_likelihood - cut));
  }
  s.require("support components retain the corresponding maxima", contains && !bands.empty());
  s.check("likelihood inversion at held-out threshold", residual, 1e-10);
  const auto silent = Evidence(Catalogue(Window(0, 2), {}), std::array{Alternative{Kernel(1), {.1, {.5}}}});
  s.require("empty window cannot identify feedback",
            !silent.confidence(std::array{Kernel(1)}, .05).front().interval.upper && !silent.first_crossing(.05));
  s.check("silence contributes to fixed-path likelihood", silent.terminal().log_e() + 1, 1e-15);

  // A fixed alternative can produce strong evidence on a sufficiently
  // sharp cluster. The true generating null intensity is not used in
  // the test. The empirical check supplements the pathwise inequality.
  const std::array signal{Alternative{Kernel(.025), {.85, {.3}}}};
  const auto burst = Evidence(Catalogue(Window(0, 20), {5., 10., 10.005, 10.01, 10.015, 10.019, 10.022, 10.025}), signal);
  s.require("first threshold crossing precedes end", burst.first_crossing(.05).value_or(21) < 20);
  int hits = 0;
  Stream rng(193, 5, 0, 0);
  for (int i = 0; i < 500; i++) {
    auto events = simulate(Window(0, 20), Kernel(1), Model{0, {.7}}, rng);
    if (Evidence(events, signal).first_crossing(.05)) ++hits;
  }
  s.require("Poisson control on fixed repeated looks", hits <= 40);
}

void misuse(Suite& s) {
  const Catalogue data(Window(0, 1), {.1, .2});
  Stream rng(7, 0, 0, 0);
  rejects(s, "empty shape set", [&] { select(data, {}); });
  rejects(s, "invalid repetition count", [&] { calibrate(data, std::array{Kernel(1)}, 0, rng); });
  rejects(s, "invalid simulation amplitude", [&] { simulate(data.window(), Kernel(1), Model{1, {-1}}, rng); });
  rejects<std::length_error>(s, "finite event budget",
                             [&] { simulate(data.window(), Kernel(1), Model{2, {1e6}}, rng, {}, 3); });
  rejects(s, "no numerator models", [&] { Evidence bad(data, {}); });
  const Alternative model{Kernel(1), {.7, {1}}};
  rejects(s, "invalid weight", [&] {
    auto a = model;
    a.weight = 0;
    Evidence bad(data, std::array{a});
  });
  rejects(s, "vanishing numerator baseline", [&] {
    auto a = model;
    a.model.rates[0] = 0;
    Evidence bad(data, std::array{a});
  });
  rejects<std::domain_error>(s, "unexposed initial event",
                             [&] { Evidence bad(Catalogue(Window(0, 2), {0}), std::array{model}); });
  const Evidence e(data, std::array{model});
  rejects(s, "invalid probability", [&] { e.first_crossing(1); });
  rejects(s, "missing confidence-set shapes", [&] { e.confidence({}, .1); });
}
} // namespace

int main() {
  Suite s;
  sampling(s);
  alternatives(s);
  evidence(s);
  misuse(s);
  return s.done();
}
