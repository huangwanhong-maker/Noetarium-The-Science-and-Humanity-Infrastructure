#include <geography/altimetry/coverage.hpp>
#include <geography/altimetry/storage.hpp>
#include <calx/verification/check.hpp>
#include <string_view>

namespace {
using namespace geography::altimetry;
using calx::verification::Suite;
constexpr double inf = std::numeric_limits<double>::infinity();
constexpr double nan_value = std::numeric_limits<double>::quiet_NaN();
template <class F> void rejects(Suite& s, std::string_view label, F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    s.require(label, true);
    return;
  } catch (const std::overflow_error&) {
    s.require(label, true);
    return;
  }
  s.require(label, false);
}
Pair pair(std::int64_t time, int track, double diff, double sd = 1) { return {{time, track, diff, sd, 3, .1}, time, 0}; }

void screening(Suite& s) {
  std::vector<Match> m;
  for (int i = 12; i > 0; --i)
    m.push_back({pair(i, 1, 2), {0, 0, 0, 0}});
  m[0].pair.gauge_time += 3600;
  m[1].flags.quality = 1;
  m[2].flags.crossover = 1;
  m[3].flags.ice = -999;
  m[4].flags.partial = 1;
  m[5].pair.gauge_time += 3601;
  m[6].pair.lake.height_sd = 0;
  m[7].pair.stage = nan_value;
  m[8].pair = m[9].pair;
  m[8].pair.stage = 1;
  const auto q = screen(m);
  s.require("paired conflicts removed entirely", q.count(Status::duplicate) == 2);
  s.require("parallel status array", q.status.size() == m.size());
  s.require("sort valid matches", q.selected.size() == 3 && q.selected[0].lake.time == 1);
  s.require("inclusive pairing tolerance", q.status[0] == Status::kept && q.status[5] == Status::time_gap);
  s.require("suspect excluded by default", q.status[1] == Status::quality);
  s.require("crossover quality", q.status[2] == Status::crossover);
  s.require("unknown ice excluded", q.status[3] == Status::ice);
  s.require("partial coverage excluded", q.status[4] == Status::partial);
  s.require("missing stage and zero uncertainty", q.count(Status::invalid) == 2);
  auto relaxed = screen(m, {3601, true, true});
  s.require("level-only relaxation", relaxed.selected.size() == 6);
  m[1].flags.quality = 2;
  m[4].flags.partial = -999;
  s.require("fail closed on unsupported flags", screen(m, {3601, true, true}).selected.size() == 4);
  m[9].pair.lake.track = 2;
  s.require("different repeat tracks have distinct keys", screen(m).count(Status::duplicate) == 0);
  rejects(s, "negative time tolerance", [&] { screen(m, {-1}); });
}

void offsets(Suite& s) {
  const std::vector<Pair> data{pair(1, 1, 1), pair(2, 1, 3), pair(3, 2, 5), pair(4, 2, 7)};
  auto fit = calibrate(data, {0, 1, inf});
  s.check("Gaussian shared offset", fit.offset - 4, 1.e-14);
  s.check("shrink first track", fit.bias(1) - 8. / 3, 1.e-14);
  s.check("shrink second track", fit.bias(2) - 16. / 3, 1.e-14);
  s.check("unseen track falls back to global", fit.bias(3) - 4, 1.e-14);
  s.check("posterior common variance", fit.variance - .75, 1.e-14);
  s.check("track conditional variance", fit.effect(1).variance - 1. / 3, 1.e-14);
  s.check("single track variance", fit.covariance(1, 1) - 5. / 12, 1.e-14);
  s.check("pooled-track cross covariance", fit.covariance(1, 2) - 1. / 12, 1.e-14);
  s.check("unseen repeat covariance", fit.covariance(9, 9) - 1.75, 1.e-14);
  s.check("distinct unseen tracks", fit.covariance(8, 9) - .75, 1.e-14);
  s.check("seen and unseen share datum", fit.covariance(1, 9) - .25, 1.e-14);
  auto a = pair(5, 1, 6), b = pair(6, 1, 4), c = pair(7, 2, 5), d = pair(8, 3, 5);
  auto z = predict(fit, a.lake);
  s.check("corrected local stage", z.stage - 10. / 3, 1.e-14);
  s.check("conditional prediction scatter", z.sd - std::sqrt(17. / 12), 1.e-14);
  s.check("same-track datum cancels", difference_sd(fit, a.lake, b.lake) - std::sqrt(2.), 1.e-14);
  s.check("two tracks", difference_sd(fit, a.lake, c.lake) - std::sqrt(8. / 3), 1.e-14);
  s.check("unknown track uncertainty", difference_sd(fit, a.lake, d.lake) - std::sqrt(11. / 3), 1.e-14);
  s.check("repeated unseen track", difference_sd(fit, d.lake, pair(9, 3, 1).lake) - std::sqrt(2.), 1.e-14);
  auto pooled = calibrate(data, {0, 0, inf});
  s.check("no track effects gives simple mean", pooled.bias(2) - 4, 0);
  s.check("no track effects shared covariance", pooled.covariance(1, 2) - .25, 1.e-14);
  auto precise = std::array{pair(1, 1, 1), pair(2, 2, 4)};
  precise.back().gauge_time += 86400;
  auto shifted = calibrate(precise, {0, 0, inf, 1});
  s.check("time mismatch downweights calibration", shifted.offset - 2, 1.e-14);
  s.require("gauge-side latest date retained", shifted.last_time == 86402);
  s.check("annual gauge timing model in days", predict(shifted, pair(90000, 1, 2).lake, 86400).sd - std::sqrt(8. / 3),
          1.e-14);
  auto val = evaluate(pooled, std::array{a, b, d}, 1);
  s.require("validation support", val.observations == 3 && val.unseen == 1 && val.covered == 2);
  s.check("later RMSE", val.rmse - std::sqrt(5. / 3), 1.e-14);
  s.check("later MAE", val.mae - 1, 1.e-14);
  s.check("later signed bias", val.bias - 1, 1.e-14);
  rejects(s, "empty calibration", [] { calibrate({}, {0, 1, 1}); });
  rejects(s, "reused match", [&] { calibrate(std::array{a, a}, {0, 0, 1}); });
  rejects(s, "bad scatter", [&] { calibrate(data, {-1, 0, 1}); });
  rejects(s, "bad track prior", [&] { calibrate(data, {0, inf, 1}); });
  rejects(s, "zero clipping", [&] { calibrate(data, {0, 0, 0}); });
  rejects(s, "nonfinite timing", [&] { calibrate(data, {0, 0, 1, nan_value}); });
  rejects(s, "invalid pair", [] { calibrate(std::array{pair(1, 1, inf)}, {0, 1, 1}); });
  rejects(s, "no same-time holdout", [&] { predict(fit, data.back().lake); });
  rejects(s, "account for later gauge date", [&] { predict(shifted, a.lake); });
  rejects(s, "no negative mismatch", [&] { predict(fit, a.lake, -1); });
  rejects(s, "no paired self difference", [&] { difference_sd(fit, a.lake, a.lake); });
  rejects(s, "duplicate validation", [&] { evaluate(fit, std::array{a, a}); });
  rejects(s, "validation gauge leakage", [&] {
    auto r = a;
    r.gauge_time = 4;
    evaluate(fit, std::array{r});
  });
  rejects(s, "zero validation width", [&] { evaluate(fit, std::array{a}, 0); });
  rejects(s, "invalid repeat track", [&] { fit.effect(-1); });
}

void robust(Suite& s) {
  const auto data = std::array{pair(1, 1, 2.1, .3), pair(2, 1, 1.8, .1), pair(3, 2, 1.6, .2),
                               pair(4, 2, 2.3, .4), pair(5, 2, 9, .25),  pair(6, 3, 1.3, .35)};
  auto m = calibrate(data, {.12, .35, 1.5});
  // SciPy root on the full Huber score vector and NumPy inverse of
  // the augmented, reweighted Gram matrix.
  s.check("joint robust intercept", m.offset - 1.7785152083930145, 1.e-13);
  s.check("robust first-track effect", m.effect(1).shift - .06743043749072426, 1.e-13);
  s.check("robust second-track effect", m.effect(2).shift - .15854532591769616, 1.e-13);
  s.check("robust third-track effect", m.effect(3).shift + .2259757634084204, 1.e-13);
  s.check("robust covariance of common offset", m.variance - .058719074635016424, 1.e-13);
  s.check("robust marginal covariance", m.covariance(1, 1) - .01816303363470481, 1.e-13);
  s.check("robust off-diagonal covariance", m.covariance(1, 2) - .002016367845080476, 1.e-13);
  s.require("one clipped measurement", m.clipped == 1);
  auto rev = data;
  std::reverse(rev.begin(), rev.end());
  s.check("order invariance", calibrate(rev, {.12, .35, 1.5}).offset - m.offset, 1.e-14);
  for (auto& p : rev)
    p.stage += 1.e6;
  auto step = calibrate(rev, {.12, .35, 1.5});
  s.check("local datum shift", step.bias(1) + 1.e6 - m.bias(1), 3.e-10);
  auto outlier = std::array{pair(1, 1, 1), pair(2, 1, 1), pair(3, 1, 1), pair(4, 1, 1), pair(5, 1, 1.e100)};
  s.check("bounded influence at extreme magnitude", calibrate(outlier, {0, 0, 1}).offset - 1.25, 1.e-13);
  s.check("vanishing track variance", calibrate(data, {.12, 1.e-20, 1.5}).offset - calibrate(data, {.12, 0, 1.5}).offset,
          1.e-13);
  rejects(s, "unidentified clipped plateau", [] { calibrate(std::array{pair(1, 1, -3), pair(2, 1, 3)}, {0, 0, 1}); });
  const auto scores = std::array{LakeScores{1, 1, 3}, LakeScores{4, 2, 1}, LakeScores{2, 4, 2}};
  auto lakes = compare(scores, Weight::lake), passes = compare(scores);
  s.require("lake count of gains", lakes.improved == 2);
  s.check("lake target", lakes.candidate - std::sqrt(14. / 3), 1.e-14);
  s.check("observation target", passes.candidate - std::sqrt(3.), 1.e-14);
  s.check("lake delete-one SE", lakes.jackknife_se - 1.2926176572214276, 1.e-14);
  s.check("observation target lake delete-one SE", passes.jackknife_se - .6870303529561841, 1.e-14);
  s.check("paired difference sign", passes.difference - (std::sqrt(3.) - std::sqrt(7.)), 1.e-14);
  rejects(s, "single lake", [&] { compare(std::span(scores).first(1)); });
  rejects(s, "missing observations", [&] {
    auto x = scores;
    x.back().observations = 0;
    compare(x);
  });
  rejects(s, "invalid paired RMS", [&] {
    auto x = scores;
    x.back().baseline_rmse = -1;
    compare(x);
  });
}

void endpoints(Suite& s) {
  auto a = two_point(1, 4, 1, 4), b = two_point(1, 4, 1, 4, Shape::linear_radius);
  s.check("linear area integrates trapezoid", a.estimate.volume - 7.5, 0);
  s.check("linear radius integrates frustum", b.estimate.volume - 7, 0);
  s.check("negative drawdown", two_point(4, 1, 4, 1).estimate.volume + 7.5, 0);
  s.check("prism independent of shape", two_point(2, 5, 4, 4, Shape::linear_radius).estimate.volume - 12, 0);
  s.require("ordered increasing and decreasing", a.ordered && two_point(3, 2, 5, 1).ordered);
  s.require("area mismatch diagnostic", !two_point(1, 2, 9, 2).ordered && !two_point(2, 2, 1, 4).ordered);
  std::array<double, 4> z{};
  std::vector<std::vector<double>> common{{1, 1, 0, 0}};
  s.check("datum uncertainty cancels", a.estimate.standard_error(z, common), 0);
  common = {{.2, -.2, 0, 0}, {0, 0, .1, .1}};
  s.check("signed independent modes", a.estimate.standard_error(z, common) - std::hypot(1., .3), 1.e-14);
  s.check("independent endpoint errors", a.estimate.standard_error(std::array{.2, .1, .4, .3}) - std::sqrt(.875), 1.e-14);
  s.check("frustum area derivative A0", b.estimate.gradient[2] - 2, 1.e-14);
  s.check("frustum area derivative A1", b.estimate.gradient[3] - 1.25, 1.e-14);
  rejects(s, "invalid geometry", [] { two_point(0, 1, -1, 2); });
  rejects(s, "nonfinite elevation", [] { two_point(0, inf, 1, 2); });
  rejects(s, "unknown shape", [] { two_point(1, 2, 1, 2, static_cast<Shape>(99)); });
  rejects(s, "overflowing storage", [] { two_point(0, 1.e200, 1.e200, 1.e200); });
  rejects(s, "missing SDs", [&] { a.estimate.standard_error({}); });
  rejects(s, "negative input scale", [&] { a.estimate.standard_error(std::array{1., 1., 1., -1.}); });
  rejects(s, "bad factor length", [&] { a.estimate.standard_error(z, std::array{std::vector<double>{0, 1}}); });
  rejects(s, "nonfinite factor", [&] {
    common[1][0] = inf;
    a.estimate.standard_error(z, common);
  });
}

void curves(Suite& s) {
  // Deliberately unordered levels. The interior violation pools to (5/4+1)/1.25.
  auto data = std::array{Survey{2, 1, 1}, Survey{0, 1, 1}, Survey{3, 9, 1}, Survey{1, 5, 2}};
  Hypsometry curve(data);
  const auto& points = curve.knots();
  s.require("isotonic block count", curve.pools() == 3 && points.size() == 4);
  s.check("pool weighted by precision", points[1].area - 1.8, 1.e-14);
  s.check("interpolated area", curve.area(2.25) - 3.6, 1.e-14);
  s.check("clipped segment on plateau", curve.change(1.2, 1.7).estimate.volume - .9, 1.e-14);
  auto all = curve.change(0, 3), rev = curve.change(3, 0);
  s.check("integrated volume", all.estimate.volume - 8.6, 1.e-14);
  s.check("sharp lower shape limit", all.lower - 4.6, 1.e-14);
  s.check("sharp upper shape limit", all.upper - 12.6, 1.e-14);
  s.check("volume reverses sign", all.estimate.volume + rev.estimate.volume, 1.e-14);
  s.check("lower bound reverses to upper", all.lower + rev.upper, 1.e-14);
  s.check("prefix total", points.back().volume - all.estimate.volume, 1.e-14);
  s.check("inverse start", curve.height(0), 0);
  s.check("inverse end", curve.height(points.back().volume) - 3, 0);
  s.check("inverse plateau", curve.height(2.3) - 1.5, 1.e-14);
  s.check("zero-width change", curve.change(2., 2.).estimate.volume, 0);
  double roundtrip = 0;
  for (int i = 0; i <= 300; ++i) {
    const auto h = .01 * i;
    roundtrip = std::max(roundtrip, std::abs(curve.height(curve.change(0, h).estimate.volume) - h));
  }
  s.check("height inversion over all segments", roundtrip, 1.e-13);
  s.check("change additive across a split",
          curve.change(.2, 1.7).estimate.volume + curve.change(1.7, 2.6).estimate.volume -
              curve.change(.2, 2.6).estimate.volume,
          1.e-13);
  auto original = curve.change(2.7, .3).estimate;
  double worst = 0;
  for (std::size_t j = 0; j < original.gradient.size(); ++j) {
    auto perturb = [&](double step) {
      auto shifted = data;
      if (j >= 2 && j < 6) shifted[j - 2].area += step;
      if (j >= 6)
        for (auto& p : shifted)
          if (p.height == j - 6) p.height += step;
      return Hypsometry(shifted).change(2.7 + (j == 0 ? step : 0), .3 + (j == 1 ? step : 0)).estimate.volume;
    };
    const auto fd = (perturb(1.e-5) - perturb(-1.e-5)) / 2.e-5;
    worst = std::max(worst, std::abs(fd - original.gradient[j]));
  }
  s.check("reversed cropped integral all Jacobian columns", worst, 2.e-9);
  std::vector<double> zero(original.gradient.size());
  std::vector<std::vector<double>> mode{{1, 1, 0, 0, 0, 0, 1, 1, 1, 1}};
  s.check("datum translation including knot coordinates", original.standard_error(zero, mode), 1.e-14);
  s.check("pool derivative respects raw observation order", all.estimate.gradient[2] - 1.6, 1.e-14);
  s.check("pool precision ratio", all.estimate.gradient[2] - 4 * all.estimate.gradient[5], 1.e-14);
  Hypsometry tied(std::array{Survey{1, 5, 2}, Survey{0, 1, 1}, Survey{1, 2, 1}, Survey{2, 4, 1}});
  s.require("fixed level groups before monotonicity", tied.knots().size() == 3 && tied.pools() == 3);
  s.check("duplicate weighted average", tied.area(1) - 2.6, 1.e-14);
  s.check("duplicate knot shares one translation", tied.change(0, 2).estimate.gradient.size() - 9., 0);
  rejects(s, "left extrapolation", [&] { curve.area(-.01); });
  rejects(s, "right extrapolation", [&] { curve.change(0, 3.001); });
  rejects(s, "volume beyond support", [&] { curve.height(9); });
  rejects(s, "one level", [] { Hypsometry bad(std::array{Survey{0, 1, 1}, Survey{0, 3, 1}}); });
  rejects(s, "one observation", [] { Hypsometry bad(std::array{Survey{0, 1, 1}}); });
  rejects(s, "invalid height", [&] {
    auto a = data;
    a[0].height = nan_value;
    Hypsometry bad(a);
  });
  rejects(s, "zero area uncertainty", [&] {
    auto a = data;
    a[0].area_sd = 0;
    Hypsometry bad(a);
  });
}

void exhaust(Suite& s) {
  // Independent max-min characterization over all 3^6 increasing,
  // decreasing and tied response patterns with unequal precisions.
  double worst = 0;
  for (int pattern = 0; pattern < 729; ++pattern) {
    int code = pattern;
    std::vector<Survey> rows;
    for (int j = 0; j < 6; ++j) {
      rows.push_back({double(j), double(code % 3 + 1), double(j % 3 + 1)});
      code /= 3;
    }
    Hypsometry fit(rows);
    for (int j = 0; j < 6; ++j) {
      double lower = 0;
      for (int a = 0; a <= j; ++a) {
        double upper = inf;
        for (int b = j; b < 6; ++b) {
          double sum = 0, weight = 0;
          for (int k = a; k <= b; ++k) {
            auto w = 1. / std::pow(rows[k].area_sd, 2);
            sum += w * rows[k].area;
            weight += w;
          }
          upper = std::min(upper, sum / weight);
        }
        lower = std::max(lower, upper);
      }
      worst = std::max(worst, std::abs(lower - fit.area(j)));
    }
  }
  s.check("weighted isotonic global solution", worst, 1.e-13);
}

void intervals(Suite& s) {
  const std::array flat{Reading{0, 0, 0}, Reading{2, 0, 0}};
  Envelope e(flat, 1);
  auto bounds = e.summarize(.5);
  s.check("duration", bounds.duration - 2, 0);
  s.check("max gap", bounds.max_gap - 2, 0);
  s.check("lower cone envelope", e.at(1).low + 1, 1.e-14);
  s.check("upper cone envelope", e.at(1).high - 1, 1.e-14);
  s.check("triangle average lower", bounds.average.low + .5, 1.e-14);
  s.check("triangle average upper", bounds.average.high - .5, 1.e-14);
  s.check("fewest days at or below", bounds.days_at_or_below.low - 1, 1.e-14);
  s.check("most days at or below", bounds.days_at_or_below.high - 2, 1.e-14);
  s.check("zero duration isolated contact", e.summarize(-1).days_at_or_below.high, 0);
  s.check("flat path counts equality", Envelope(flat, 0).summarize(0).days_at_or_below.low - 2, 0);
  const std::array varying{Reading{0, 0, 1}, Reading{1, -100, 100}, Reading{5, 5, 6}};
  const auto min = minimum_rate(varying);
  s.require("nonadjacent limiting pair", min.first == 0 && min.second == 2);
  s.check("tight finite slope", min.rate - .8, 1.e-15);
  Envelope tight(varying, min.rate);
  s.check("forward propagation of hard endpoints", tight.at(1).high - 1.8, 1.e-14);
  s.check("backward propagation of hard endpoints", tight.at(1).low - 1.8, 1.e-14);
  s.check("interpolated constrained path", tight.at(3).low - 3.4, 1.e-14);
  s.check("mean of unique path", tight.summarize(3).average.low - 3., 1.e-14);
  s.check("time below on sloping path", tight.summarize(3).days_at_or_below.high - 2.5, 1.e-14);
  const std::array compatible{Reading{0, 1, 4}, Reading{1, 2, 5}, Reading{2, 3, 6}};
  Envelope constant(compatible, 0);
  s.check("flat common intersection lower", constant.at(0).low - 3, 0);
  s.check("flat common intersection upper", constant.at(2).high - 4, 0);
  s.check("flat average retained", constant.summarize(3).average.high - 4, 0);
  s.check("intersecting bands need no variation", minimum_rate(compatible).rate, 0);
  std::vector<Reading> field;
  for (int i = 0; i < 100; ++i) {
    auto t = .01 * i * i + .015 * i;
    auto h = 5 + std::sin(.7 * t);
    field.push_back({t, h - .03 * (i % 5), h + .04 * (i % 3)});
  }
  Envelope many(field, .9);
  double worst = 0;
  for (int i = 0; i < 1000; ++i) {
    double t = field.back().day * (i / 1000.);
    double lower = -inf, upper = inf;
    for (auto row : field) {
      auto d = .9 * std::abs(row.day - t);
      lower = std::max(lower, row.low - d);
      upper = std::min(upper, row.high + d);
    }
    auto x = many.at(t);
    worst = std::max({worst, std::abs(x.low - lower), std::abs(x.high - upper)});
  }
  s.check("irregular schedule matches direct all-cone intersection", worst, 2.e-14);
  rejects(s, "rate inconsistent at distance two", [&] { Envelope bad(varying, .75); });
  rejects(s, "negative rate", [&] { Envelope bad(varying, -1); });
  rejects(s, "missing threshold", [&] { e.summarize(nan_value); });
  rejects(s, "no extrapolation before coverage", [&] { e.at(-1); });
  rejects(s, "no extrapolation after coverage", [&] { e.at(3); });
  rejects(s, "invalid bands", [&] {
    auto y = flat;
    y[1].low = 2;
    minimum_rate(y);
  });
  rejects(s, "duplicate time", [&] {
    auto y = flat;
    y[1].day = 0;
    minimum_rate(y);
  });
  rejects(s, "short sequence", [&] { minimum_rate(std::span(flat).first(1)); });
  rejects(s, "infinite day", [&] {
    auto y = flat;
    y[1].day = inf;
    minimum_rate(y);
  });
}
} // namespace

int main() {
  Suite s;
  screening(s);
  offsets(s);
  robust(s);
  endpoints(s);
  curves(s);
  exhaust(s);
  intervals(s);
  return s.done();
}
