#include <hydrology/response.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <limits>

using namespace hydrology::response;

namespace {
double sum(const Vector& x) { return std::accumulate(x.begin(), x.end(), 0.); }
double dot(const Vector& x, const Vector& y) { return std::inner_product(x.begin(), x.end(), y.begin(), 0.); }
double diff(const Vector& x, const Vector& y) { return calx::verification::max_difference(x, y); }
} // namespace

int main() {
  calx::verification::Suite s;
  auto fixed = delay(5, 2., 4.5);
  s.check("subinterval translation", diff(fixed.fraction, {0, 0, .75, .25, 0}), 0);
  s.check("partial translation beyond support", delay(3, 2., 4.5).tail - .25, 0);
  s.check("delayed beyond support", delay(1, 2., 4.5).tail - 1., 0);
  auto mixed = route(fixed, Vector{2, 1, 5});
  s.check("full convolution", diff(mixed.received, {0, 0, 1.5, 1.25, 4., 1.25, 0}), 0);
  s.check("complete support", mixed.after_window + mixed.unresolved, 0);
  auto cut = route(Kernel{{.15, .35, .45}, .05}, Vector{1, 2, 3, 4}, 3);
  s.check("window truncation", diff(cut.received, {.15, .65, 1.60}), 2e-15);
  s.check("separate unresolved fraction", cut.unresolved - .5, 2e-15);
  s.check("known late volume", cut.after_window - 7.10, 2e-15);
  s.check("conservation", sum(cut.received) + cut.after_window + cut.unresolved - 10, 2e-15);
  // Single exponential at unit step. Its integrated first bin and all
  // following geometric weights have a direct elementary expression.
  for (double t : {.025, 1., 12.}) {
    auto r = cascade(80, 1., 1., t);
    double decline = std::exp(-1. / t), resident = -t * std::expm1(-1. / t);
    s.check("fraction exported in first bin", r.fraction[0] - (1 - resident), 2e-14);
    double err = 0;
    for (std::size_t j = 1; j < 80; ++j)
      err = std::max(err, std::abs(r.fraction[j] - resident * (1 - decline) * std::pow(decline, j - 1)));
    s.check("following geometric weights", err, 7e-14);
    s.check("late water", r.tail - resident * std::pow(decline, 79), 3e-15);
    s.check("bin probabilities", sum(r.fraction) + r.tail - 1, 2e-14);
  }
  auto tail = cascade(50, 1, 1, 1);
  s.check("tail beyond ordinary CDF resolution", tail.tail / (std::exp(-49.) * (-std::expm1(-1.))) - 1, 2e-12);
  s.require("tiny last bin is positive", tail.fraction.back() > 0);
  // Averaging two possible fine substeps of the input reproduces a
  // coarse uniform pulse. Every output interval spans two fine bins.
  for (double a : {.5, 1., 2.5, 8.}) {
    auto coarse = cascade(60, 2., a, 4., 3.25), fine = cascade(120, 1., a, 4., 3.25);
    auto routed = route(fine, Vector{.5, .5});
    double err = 0;
    for (std::size_t j = 0; j < 60; ++j)
      err = std::max(err, std::abs(coarse.fraction[j] - routed.received[2 * j] - routed.received[2 * j + 1]));
    s.check("uniform pulse aggregation", err, 1e-13);
    s.check("aggregate tail", coarse.tail - routed.unresolved - routed.received[120], 2e-14);
    auto all = cascade(400, 1., a, 4., 3.25);
    double moment = 0;
    for (std::size_t j = 0; j < all.fraction.size(); ++j)
      moment += j * all.fraction[j];
    s.check("Nash and translation first moment", moment - (4 * a + 3.25), 2e-11);
  }
  const Kernel k{{.25, .4, .35}};
  const Vector volume{.8, 1.2, 4, .3, 1.7}, loss{1., -.3, .7, -1.8};
  auto g = pullback(k, volume, loss);
  auto objective = [&](const Kernel& filter, const Vector& x) {
    return dot(route(filter, x, loss.size()).received, loss);
  };
  s.check("source adjoint identity", dot(volume, g.source) - objective(k, volume), 3e-15);
  s.check("kernel adjoint identity", dot(k.fraction, g.fraction) - objective(k, volume), 3e-15);
  for (std::size_t j = 0; j < volume.size(); ++j) {
    auto high = volume, low = volume;
    high[j] += .1;
    low[j] -= .1;
    s.check("source perturbation", (objective(k, high) - objective(k, low)) / .2 - g.source[j], 1e-14);
  }
  auto shift = k;
  shift.fraction[1] -= .1;
  shift.fraction[0] += .1;
  s.check("unit-sum kernel perturbation",
          (objective(shift, volume) - objective(k, volume)) / .1 - g.fraction[0] + g.fraction[1], 2e-14);
  auto bad = [&](const char* name, auto f) {
    bool caught = false;
    try {
      f();
    } catch (const std::invalid_argument&) {
      caught = true;
    }
    s.require(name, caught);
  };
  bad("empty support", [] { Kernel{}.validate(); });
  bad("missing probability", [] { Kernel{{.2, .7}}.validate(); });
  bad("negative mass", [] { Kernel{{1.2, -.2}}.validate(); });
  bad("negative delay", [] { delay(3, 1, -1); });
  bad("invalid time scale", [] { cascade(3, .1, .5, 0); });
  bad("invalid cascade", [] { cascade(3, .1, -.5, 1); });
  bad("missing source", [] { route({{1}}, {}); });
  bad("negative source", [] { route({{1}}, Vector{1, -1}); });
  bad("bad score", [] { pullback({{1}}, Vector{1}, Vector{std::numeric_limits<double>::quiet_NaN()}); });
  return s.done();
}
