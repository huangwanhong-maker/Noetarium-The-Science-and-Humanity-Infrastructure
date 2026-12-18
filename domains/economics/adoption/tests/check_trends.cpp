#include "fixture.hpp"
#include <economics/adoption/trends.hpp>

namespace {
using Box = std::vector<Interval>;

void witness(Suite& checks, const Series& gap, const Box& pre, const Box& post, const Series& coefficients, Departures d,
             double effect, bool upper) {
  auto p = pre.size();
  bool ok = gap.size() == p + post.size() + 1 && std::abs(gap[p]) < 1e-12;
  double largest = 0;
  for (std::size_t i = 0; i < p; ++i) {
    largest = std::max(largest, std::abs(gap[i] - gap[i + 1]));
    ok = ok && gap[i] >= pre[i].lower - 1e-12 && gap[i] <= pre[i].upper + 1e-12;
  }
  for (std::size_t i = 2; i < gap.size(); ++i)
    if (d.curvature) ok = ok && std::abs(gap[i] - 2 * gap[i - 1] + gap[i - 2]) <= *d.curvature + 1e-12;
  double value = 0;
  for (std::size_t i = 0; i < post.size(); ++i) {
    auto c = coefficients[i];
    if (d.relative) ok = ok && std::abs(gap[p + i + 1] - gap[p + i]) <= *d.relative * largest + 1e-12;
    double contrast = ((c > 0) == upper) ? post[i].upper : post[i].lower;
    value += c * (contrast - gap[p + i + 1]);
  }
  checks.require("path satisfies all restrictions", ok);
  checks.check("path achieves endpoint", value - effect, 1e-13);
}
} // namespace

int main() {
  Suite checks;
  Box pre{{-.14, -.08}, {-.08, -.04}, {-.055, -.02}};
  Box post{{.09, .13}, {.06, .14}, {.1, .17}};
  Series coef{.6, -.3, .7};
  std::array d{Departures{.03, {}}, Departures{{}, .6}, Departures{.03, .6}, Departures{.015, .8}};
  std::array truth{Interval{-.1505, .254}, Interval{-.044, .305}, Interval{-.0125, .2365}, Interval{-.02, .1955}};
  for (std::size_t i = 0; i < d.size(); ++i) {
    auto r = trend_bounds(pre, post, d[i], coef).value();
    checks.check("HiGHS alternative slope program lower", r.effect.lower - truth[i].lower, 2e-13);
    checks.check("HiGHS alternative slope program upper", r.effect.upper - truth[i].upper, 2e-13);
    checks.require("signed pre slope branches",
                   r.branches == (d[i].relative ? 6 : 1) && r.feasible <= r.branches && r.feasible > 0);
    witness(checks, r.lower_gap, pre, post, coef, d[i], r.effect.lower, false);
    witness(checks, r.upper_gap, pre, post, coef, d[i], r.effect.upper, true);
  }
  for (double unit : {1e-14, 1e12}) {
    auto a = pre, b = post;
    for (auto* obs : {&a, &b})
      for (auto& cell : *obs) {
        cell.lower *= unit;
        cell.upper *= unit;
      }
    auto rescaled = trend_bounds(a, b, {.03 * unit, .6}, coef).value();
    checks.check("rescaled lower projection", rescaled.effect.lower / unit - truth[2].lower, 1e-13);
    checks.check("rescaled upper projection", rescaled.effect.upper / unit - truth[2].upper, 1e-13);
  }
  Box line{{-.4, -.4}, {-.2, -.2}};
  Box observed{{.3, .3}, {.6, .6}};
  auto exact = trend_bounds(line, observed, {0., {}});
  checks.check("linear untreated extrapolation", exact->effect.lower - .15, 1e-13);
  checks.check("exact pre trend point identification", exact->effect.upper - .15, 1e-13);
  auto curved = trend_bounds(line, observed, {.05, {}});
  checks.check("curvature radius with two post outcomes", curved->effect.upper - .25, 1e-13);
  checks.check("curvature lower", curved->effect.lower - .05, 1e-13);
  auto relative = trend_bounds(line, observed, {{}, .5});
  checks.check("relative magnitude upper", relative->effect.upper - .60, 1e-13);
  checks.check("relative magnitude lower", relative->effect.lower - .30, 1e-13);
  auto negative = trend_bounds(Box{{.4, .4}, {.2, .2}}, observed, {{}, .5});
  checks.check("opposite pre slope sign", negative->effect.lower - relative->effect.lower, 1e-13);
  auto zero = trend_bounds(line, observed, {{}, 0.});
  checks.check("zero relative bound enforces post parallel trends", zero->effect.lower - .45, 1e-13);
  checks.require("incompatible absolute and relative assumptions", !trend_bounds(line, observed, {0., .5}));
  checks.require("incompatible pre observations", !trend_bounds(Box{{.3, .3}, {.1, .1}}, observed, {.05, {}}));

  auto study = event_study(fixture(), {-3, 1});
  auto b = simultaneous(study);
  auto exactpath = point_projection(study, {.2, .4});
  auto interval = band_projection(b, {.2, .4});
  checks.require("joint projection carries uncertainty",
                 interval->effect.lower < exactpath->effect.lower && interval->effect.upper > exactpath->effect.upper);
  auto did = band_projection(b, {{}, 0.});
  checks.check("box mean upper under parallel trends",
               did->effect.upper - (b.simultaneous[2].upper + b.simultaneous[3].upper) / 2, 1e-14);
  b.times[0] = -4;
  checks.require("gapped path rejected", rejects([&] { band_projection(b, d[0]); }));
  checks.require("composition changes rejected",
                 rejects([&] { point_projection(event_study(fixture(), {-3, 1, false}), d[2]); }));
  checks.require("no pre contrast rejected", rejects([&] { trend_bounds({}, post, d[1]); }));
  checks.require("empty assumptions rejected", rejects([&] { trend_bounds(pre, post, {}); }));
  checks.require("negative assumptions rejected", rejects([&] { trend_bounds(pre, post, {-.1, .2}); }));
  checks.require("nonfinite assumptions rejected", rejects([&] { trend_bounds(pre, post, {NAN, .2}); }));
  checks.require("invalid observation rejected", rejects([&] { trend_bounds(pre, Box{{1, 0}}, d[0]); }));
  checks.require("null coefficient vector rejected", rejects([&] { trend_bounds(pre, post, d[0], Series(3)); }));
  checks.require("dense problem budget", rejects<std::length_error>([&] { trend_bounds(pre, post, {.1, .2, 5}); }));
  return checks.done();
}
