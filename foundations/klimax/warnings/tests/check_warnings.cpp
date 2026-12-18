#include <klimax/warnings/online.hpp>
#include <calx/verification/check.hpp>
#include <functional>
namespace {
using namespace klimax::warnings;
using calx::verification::Suite;

void bad(Suite& s, const char* msg, std::function<void()> f) {
  try {
    f();
    s.require(msg, false);
  } catch (const std::invalid_argument&) {
    s.require(msg, true);
  }
}

void profile(Suite& s) {
  // y = 3 + 2x + (1,-2,1), with residual perpendicular to both columns.
  Regression fit(2, .1);
  fit.append(Row{1, -1}, 2);
  s.require("one row insufficient", !fit.estimate() && !fit.full_rank());
  s.require("uninformative before rank", fit.compatible(30).contains(1e10));
  fit.append(Row{1, 0}, 1);
  fit.append(Row{1, 1}, 6);
  s.check("slope", *fit.estimate() - 2, 1e-14);
  s.check("orthogonal residual", fit.rss() - 6, 1e-14);
  const Real tau = 2 * std::numbers::pi_v<Real>;
  s.check("profiled variance", fit.maximum() + 1.5L * (std::log(2 * tau) + 1), 1e-14);
  s.check("slope projected to band", fit.maximum({-1, 0}) + 1.5L * (std::log(14 * tau / 3) + 1), 1e-14);
  s.check("band containing estimate", fit.maximum({0, 3}) - fit.maximum(), 0);
  const auto interval = fit.compatible(fit.maximum({3, 3}));
  s.check("left endpoint", interval.low - 1, 1e-13);
  s.check("right endpoint", interval.high - 3, 1e-13);
  s.require("incompatible with any slope", fit.compatible(fit.maximum() + .1).empty());
  s.require("very large interval", fit.compatible(-1e10).contains(1e10));
  Regression tight(1, 2);
  tight.append(Row{1}, 4);
  s.check("known floor", tight.maximum({3, 3}) + .5L * std::log(4 * tau) + .125L, 1e-14);
  auto inside = tight.compatible(tight.maximum({3, 3}));
  s.check("floor segment", inside.high - 5, 1e-14);
  auto wide = tight.compatible(tight.maximum({0, 0}));
  s.check("free segment", wide.high - 8, 1e-14);
  s.check("life at boundary", tight.compatible(tight.maximum({6, 6})).low - 2, 1e-14);
  for (size_t n = 1; n <= 5; ++n) {
    Regression x(n, .3L);
    for (size_t i = 1; i <= 30; ++i) {
      Row cells(n);
      for (size_t j = 0; j < n; ++j)
        cells[j] = std::cos(.33L * i * (j + 1));
      x.append(cells, std::sin(Real(i)));
    }
    for (const Real threshold : {.1L, 2.L, 10.L, 200.L}) {
      const auto cutoff = x.maximum() - threshold;
      const auto set = x.compatible(cutoff);
      s.check("lower profile contour", x.maximum({set.low, set.low}) - cutoff, 1e-10);
      s.check("upper profile contour", x.maximum({set.high, set.high}) - cutoff, 1e-10);
    }
  }
  bad(s, "no predictors", [] { Regression(0, 1); });
  bad(s, "bad floor", [] { Regression(1, 0); });
  bad(s, "invalid slope limits", [&] { fit.maximum({2, 1}); });
  bad(s, "missing predictor", [&] { fit.append(Row{1}, 1); });
  bad(s, "nonfinite response", [&] { fit.append(Row{1, 1}, NAN); });
  s.require("failed append rolls back", fit.count() == 3);
}

void forecast(Suite& s) {
  Predictor a({{3}, {4}, 2, 6, .5L});
  auto t = a.forecast(Row{2});
  s.check("prior predictive mean", t.mean - 6, 1e-14);
  s.check("prior scale", t.scale - std::sqrt(6.L), 1e-14);
  s.check("prior df", t.degrees - 4, 0);
  s.check("Student(4) density at zero", std::exp(t.log_density(6)) * t.scale - 3.L / 8, 1e-14);
  a.append(Row{2}, 10);
  t = a.forecast(Row{2});
  s.check("ridge posterior", t.mean - 8, 1e-14);
  s.check("posterior variance parameter", t.scale * t.scale - 6, 1e-14);
  s.check("posterior df", t.degrees - 5, 0);
  a.append(Row{1}, 0);
  t = a.forecast(Row{1});
  s.check("fractional count", a.effective_mass() - 1.5, 1e-14);
  s.check("undiscounted ridge", t.mean - 22.L / 7, 1e-14);
  s.check("fractional df", t.degrees - 5.5, 1e-14);
  bad(s, "zero prior", [] { Predictor p({{0}, {0}}); });
  bad(s, "invalid discount", [] { Predictor p({{0}, {1}, 2, 1, 0}); });
  bad(s, "nonfinite predictor", [&] { a.forecast(Row{INFINITY}); });
  bad(s, "bad observation", [&] { a.append(Row{1}, NAN); });
  s.check("discount did not advance", a.effective_mass() - 1.5, 0);
}
} // namespace
int main() {
  Suite s;
  profile(s);
  forecast(s);
  return s.done();
}
