#include <klimax/triggering/likelihood.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <limits>
#include <string_view>

namespace {
using namespace klimax::triggering;
using calx::verification::Suite;
constexpr auto bad = std::numeric_limits<double>::quiet_NaN();
template <class E = std::invalid_argument, class F> void rejects(Suite& suite, std::string_view name, F f) {
  bool caught = false;
  try {
    f();
  } catch (const E&) {
    caught = true;
  }
  suite.require(name, caught);
}

void forcing(Suite& s) {
  double error = 0;
  for (double p : {0., 0.4, 0.999999999999, 1., 1.000000000001, 2., 8.}) {
    const Forcing f{-1, 3, p};
    for (double u : {0.001, 0.2, 0.5, 0.99}) {
      const double q = f.quantile(0, 100, u);
      error = std::max(error, std::abs(f.integral(0, q) / f.integral(0, 100) - u));
    }
  }
  s.check("inverse integrated forcing including logarithmic limit", error, 2e-14);
  const Forcing f{0, 2, 1};
  s.check("modified Omori integral", f.integral(1, 7) - 2 * std::log(3.), 1e-14);
  s.check("forcing normalization", f.value(2) - 0.5, 2e-16);
  const auto w = Window(0, {{1, 0}, {3, 1, f}, {5, 0}});
  s.check("nonadjacent strata pool exposure", w.areas()[0] - 3, 0);
  s.check("partial segment sum", w.integral(Values{4, 2}, 0.5, 4) - 6 - 4 * std::log(5. / 3), 2e-15);
  s.check("empty exposure interval", w.integral(Values{4, 2}, 5, 5), 0);
  s.require("half-open boundary", w.segment(1) == 1 && w.segment(3) == 2 && w.segment(0) == 0);
  const Likelihood l(Catalogue(w, {.2, 1., 2., 4.9}), Kernel(1));
  auto p = l.profile(0);
  s.check("Poisson amplitude pooled over segments", p.model.rates[0] - 2. / 3, 1e-14);
  s.check("Poisson decay amplitude", p.model.rates[1] - 1 / std::log(5. / 3), 1e-14);
  s.check("independent null normalization", l.evaluate(p.model).compensator - 4, 2e-14);
  s.check("Poisson reference agrees with evaluation", p.log_likelihood - l.evaluate(p.model).log_likelihood, 2e-14);
}

void analytic(Suite& s) {
  const Kernel k(.1);
  // A late, tightly spaced pair has a closed-form maximum above one.
  const double a = 9.95, b = 9.99, T = 10;
  const Likelihood l(Catalogue(Window(0, T), {a, b}), k);
  const double B = -std::expm1(-(T - a) / .1) - std::expm1(-(T - b) / .1);
  const double z = T * 10 * std::exp(-(b - a) / .1);
  const double expected_mass = 1 / B - 1 / (z - B);
  const auto optimum = l.fit();
  s.check("right edge of both offspring exposures", l.exposure() - B, 3e-15);
  s.check("analytic pair branching mass", optimum.model.mass - expected_mass, 2e-10);
  s.check("analytic pair baseline", optimum.model.rates[0] - z / (z - B) / T, 3e-11);
  s.require("finite-window maximum may exceed one", optimum.model.mass > 2);
  const auto eval = l.evaluate(optimum.model);
  s.check("MLE integrated intensity equals event count", eval.compensator - 2, 4e-11);
  s.check("first event without preceding history", eval.trigger_probability[0], 0);
  s.check("second event responsibility", eval.trigger_probability[1] - expected_mass * B, 4e-11);
  s.check("event intensity has no own jump", eval.intensity[0] - optimum.model.rates[0], 1e-15);
  s.check("terminal silence retained", eval.integrated_gaps[0] + eval.integrated_gaps[1] + eval.terminal - 2, 4e-11);
  s.check("profile versus chronological log likelihood", eval.log_likelihood - optimum.log_likelihood, 2e-14);
  s.check("profile derivative at optimum", optimum.score, 2e-12);
  const auto band = l.support(.1);
  s.check("lower support inversion", 2 * (optimum.gain - l.profile(band.lower).gain) - .1, 1e-12);
  s.check("upper support inversion", 2 * (optimum.gain - l.profile(*band.upper).gain) - .1, 1e-12);
  s.check("wide support includes zero", l.support(100).lower, 0);
  const double h = 1e-4;
  const auto hi = l.profile(expected_mass + h), lo = l.profile(expected_mass - h);
  s.check("profile curvature from score derivative", optimum.information + (hi.score - lo.score) / (2 * h), 3e-9);

  const Likelihood edge(Catalogue(Window(0, 1), {0.001}, {-.01}), k);
  const auto boundary = edge.fit();
  s.check("preceding triggers can explain entire fitted intensity", boundary.model.rates.front(), 0);
  s.check("boundary maximum", boundary.model.mass * edge.exposure() - 1, 6e-12);
  s.check("history is never scored as an event",
          edge.exposure() - std::exp(-.1) * (1 - std::exp(-10)) - (1 - std::exp(-9.99)), 1e-14);
  const Likelihood alone(Catalogue(Window(0, 8), {2}), k);
  s.check("isolated event has zero MLE mass", alone.fit().model.mass, 0);
  const Likelihood empty(Catalogue(Window(0, 2), {}), k);
  s.require("no exposure conveys no information",
            !empty.support(1).upper && !empty.evaluate({1, {0}}).exponential_distance());
  const Likelihood quiet(Catalogue(Window(0, 2), {}, {-.1}), k);
  s.check("silence after observed history", quiet.profile(2).log_likelihood + 2 * quiet.exposure(), 1e-14);
  s.check("silence bounds mass", *quiet.support(2).upper * quiet.exposure() - 1, 1e-14);
  const Likelihood almost(Catalogue(Window(0, 1), {std::nextafter(1., 0.)}), Kernel(10));
  s.check("tail mass below ordinary exp resolution", almost.exposure() * 10 / (1 - std::nextafter(1., 0.)) - 1, 3e-16);
}

void mixture(Suite& s) {
  const Kernel k({{3, 1}, {3, 2}});
  s.check("kernel weights describe mass", k.modes().front().weight - .5, 0);
  s.check("supercritical growth pole", k.pole(2) - 1 / std::sqrt(2.), 1e-15);
  s.check("critical pole", k.pole(1), 0);
  s.check("subcritical relaxation pole", k.pole(.5) - (-2.25 + std::sqrt(2.25 * 2.25 - 4)) / 4, 1e-15);
  const double above = std::nextafter(1., 2.);
  s.check("resolved pole a single representable step from criticality", k.pole(above) / (above - 1) - 2. / 3, 4e-15);
  s.check("single exponential pole", Kernel(4).pole(.8) + .05, 2e-16);

  const Values past{-3, -1}, times{0.2, 0.7, 1.8, 1.9, 2.3, 2.4, 2.41, 2.5, 3.8, 3.9};
  const Model model{.65, {.14}};
  const auto w = Window(0, 4);
  const auto l = Likelihood(Catalogue(w, times, past), k);
  const auto x = l.evaluate(model);
  const Likelihood left(Catalogue(Window(0, 2), Values(times.begin(), times.begin() + 4), past), k);
  Values middle = past;
  middle.insert(middle.end(), times.begin(), times.begin() + 4);
  const Likelihood right(Catalogue(Window(2, 4), Values(times.begin() + 4, times.end()), middle), k);
  const auto xl = left.evaluate(model), xr = right.evaluate(model);
  s.check("splitting a conditional log likelihood", xl.log_likelihood + xr.log_likelihood - x.log_likelihood, 1e-13);
  s.check("split state retains survival", xl.compensator + xr.compensator - x.compensator, 2e-14);
  s.check("gap spanning cutoff", xl.terminal + xr.integrated_gaps.front() - x.integrated_gaps[4], 2e-14);
  s.check("compensator from independent parent integrals", x.compensator - (.14 * 4 + .65 * l.exposure()), 1e-14);
  double discrepancy = 0;
  Values all = past;
  for (std::size_t i = 0; i < times.size(); i++) {
    double expected = .14;
    for (double t : all)
      expected += .65 * (.5 * std::exp(t - times[i]) + .25 * std::exp((t - times[i]) / 2));
    discrepancy = std::max(discrepancy, std::abs(x.intensity[i] - expected));
    all.push_back(times[i]);
  }
  s.check("direct parent sum", discrepancy, 2e-14);
  auto scaled = [](Values v) {
    for (auto& t : v)
      t = 24 * t + 500;
    return v;
  };
  const auto other = Likelihood(Catalogue(Window(500, 596), scaled(times), scaled(past)), Kernel({{1, 24}, {1, 48}}));
  const auto p = l.fit(), q = other.fit();
  s.check("time units preserve mass", p.model.mass - q.model.mass, 2e-11);
  s.check("time units preserve likelihood ratios", p.gain - q.gain, 2e-11);
  s.check("change of density units", q.log_likelihood + times.size() * std::log(24.) - p.log_likelihood, 2e-11);
}

void misuse(Suite& s) {
  const Window w(0, 10);
  rejects(s, "invalid onset", [] { Window x(0, {{5, 0, {1, 1, 1}}}); });
  rejects(s, "invalid forcing scale", [] { Forcing{0, 0, 1}.value(1); });
  rejects(s, "invalid exponent", [] { Forcing{0, 1, -1}.value(1); });
  rejects(s, "invalid quantile", [] { Forcing{}.quantile(0, 1, 1); });
  rejects(s, "missing group", [] { Window x(0, {{1, 1}, {2, 1}}); });
  rejects(s, "decreasing endpoint", [] { Window x(0, {{1}, {.5}}); });
  rejects<std::out_of_range>(s, "out of window", [&] { w.segment(10); });
  rejects(s, "reject ties", [&] { Catalogue x(w, {3, 3}); });
  rejects(s, "reject unsorted history", [&] { Catalogue x(w, {2}, {-1, -2}); });
  rejects(s, "history must strictly precede start", [&] { Catalogue x(w, {2}, {0}); });
  rejects(s, "NaN event", [&] { Catalogue x(w, {bad}); });
  rejects(s, "nonpositive scale", [] { Kernel x(0); });
  rejects(s, "invalid mixture", [] { Kernel x({{2, 1}, {0, 2}}); });
  rejects(s, "zero branching has no descendant pole", [] { Kernel(1).pole(0); });
  const Likelihood l(Catalogue(w, {.5, 1}), Kernel(1));
  rejects(s, "invalid mass", [&] { l.profile(-.1); });
  rejects(s, "negative support drop", [&] { l.support(-1); });
  rejects(s, "amplitude size", [&] { l.evaluate({1, {}}); });
  rejects(s, "negative amplitude", [&] { l.evaluate({1, {-1}}); });
  rejects<std::domain_error>(s, "zero event intensity", [&] { l.evaluate({1, {0}}); });
}
} // namespace

int main() {
  Suite s;
  forcing(s);
  analytic(s);
  mixture(s);
  misuse(s);
  return s.done();
}
