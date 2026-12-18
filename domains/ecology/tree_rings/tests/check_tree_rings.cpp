#include <ecology/tree_rings/recovery.hpp>
#include <ecology/tree_rings/memory.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <string_view>

namespace {
using namespace ecology::tree_rings;
using calx::verification::Suite;
constexpr double inf = std::numeric_limits<double>::infinity();
constexpr int imax = std::numeric_limits<int>::max();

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

void geometry(Suite& s) {
  const auto pi = std::numbers::pi;
  auto areas = basal_area_increment(std::array{1., 0., 2.}, 10);
  s.check("innermost annulus", areas[0] - 15 * pi, 1.e-14);
  s.check("zero radial increment", areas[1], 0);
  s.check("outermost annulus", areas[2] - 36 * pi, 2.e-14);
  s.check("area conservation", std::accumulate(areas.begin(), areas.end(), 0.) - 51 * pi, 3.e-14);
  auto gap = basal_area_increment(std::array{1., missing, 2.}, 10);
  s.require("outside-in missing support", std::isnan(gap.front()) && std::isnan(gap[1]) && gap[2] == areas[2]);
  s.check("annulus stable below radius ULP", basal_area_increment(std::array{1.e-12}, 1.e12)[0] - 2 * pi, 2.e-15);
  s.check("pith reached with decimal rounding", basal_area_increment(std::array{.1, .2}, .3)[0] - pi * .01, 1.e-16);
  rejects(s, "negative width", [] { basal_area_increment(std::array{-.1}, 1); });
  rejects(s, "infinite radius", [] { basal_area_increment(std::array{.1}, inf); });
  rejects(s, "impossible radius including pre-gap width", [] { basal_area_increment(std::array{3., missing, 1.}, 3); });
  rejects(s, "area overflow", [] { basal_area_increment(std::array{1.e200}, 1.e201); });
}

void curves(Suite& s) {
  const auto q = detrend(std::array{1.5, 1., missing, .9, 3.4, 0., .1, .8, 1.9, 1.3}, 8.);
  // Independent dense NumPy solve on W + (2 sin(pi/8))^-4 diff(I,2)' diff(I,2).
  s.check("smoother left endpoint", q.fitted[0] - 1.3461954573632078, 2.e-13);
  s.check("unobserved trend", q.fitted[2] - 1.3692927829707777, 2.e-13);
  s.require("fitted trend never replaces missing growth", std::isnan(q.index[2]));
  s.check("gap adjacent standardized growth", q.index[3] - .9 / 1.399081675220545, 2.e-13);
  s.check("zero index observed", q.index[5], 0);
  s.check("smoother right endpoint", q.fitted[9] - 1.4283701735852812, 2.e-13);
  const auto affine = detrend(std::array{missing, 2., missing, missing, 5., missing}, 20.);
  s.check("affine trend across missing interior", affine.fitted[3] - 4, 1.e-10);
  s.check("affine trend predicted at missing edge", affine.fitted[5] - 6, 1.e-10);
  std::vector<double> wave(100001);
  for (std::size_t i = 0; i < wave.size(); ++i)
    wave[i] = 3 + std::cos(2 * std::numbers::pi * (i % 40) / 40);
  auto long_curve = detrend(wave, 40);
  s.check("half amplitude at cutoff on long annual grid", long_curve.fitted[50000] - 3.5, 2.e-11);
  s.check("trough at cutoff on long annual grid", long_curve.fitted[50020] - 2.5, 2.e-11);
  rejects(s, "smoother requires two dates", [] { detrend(std::array{missing, 1., missing}, 3); });
  rejects(s, "invalid cutoff", [] { detrend(std::array{1., 1., 1.}, 1); });
  rejects(s, "unresolved penalty", [] { detrend(std::array{1., 1., 1.}, 1.e9); });
  rejects(s, "division by nonpositive trend", [] { detrend(std::array{0., 0., 0.}, 4); });
}

void panel(Suite& s) {
  std::vector<Core> cores = {{"A", "N", 2000, {2, 0, 4, missing}},    {"A", "S", 2001, {4, 8, 10}},
                             {"B", "N", 1999, {missing, 4, 6, 8, 6}}, {"C", "S", 2002, {0, 5}},
                             {"D", "S", 2000, {0, 0, 1, 2}},          {"E", "S", 1900, {8}}};
  auto stand = collect(cores, {2000, 2004});
  s.require("core identity nested within tree", stand.trees.size() == 4);
  s.require("date alignment, duplicate-core weighting and observed zero", stand.trees.front().growth[0] == 2 &&
                                                                              stand.trees.front().growth[1] == 2 &&
                                                                              stand.trees.front().growth[3] == 10);
  auto c = chronology(stand, 2);
  s.require("depth counts trees", c.depth == std::vector<std::size_t>{3, 3, 4, 4, 0});
  s.check("equal tree weights", c.mean[2] - 3.75, 0);
  s.require("calendar gap", std::isnan(c.mean.back()) && std::isnan(c.biweight.back()));
  s.require("minimum depth applied to both summaries",
            std::isnan(chronology(stand, 4).biweight.front()) && std::isnan(chronology(stand, 4).mean.front()));
  auto scaled = relative(stand, {2000, 2001}, 2);
  s.require("zero denominator and short baseline excluded", scaled.trees.size() == 2 && scaled.trees[1].id == "B");
  s.check("baseline freeze", scaled.trees[0].growth[3] - 5, 0);
  s.check("separate tree denominators", scaled.trees[1].growth[3] - 1.2, 1.e-15);
  auto robust = chronology({{0, 1}, {{"a", {1, 1}}, {"b", {2, 1}}, {"c", {3, 1}}, {"d", {1.e8, 1.e8}}, {"e", {2, 2}}}});
  s.check("biweight redescending influence", robust.biweight[0] - 2, 1.e-15);
  s.check("zero MAD median", robust.biweight[1] - 1, 0);
  rejects(s, "reversed interval", [] { Years{4, 3}.size(); });
  rejects(s, "calendar subtraction overflow", [] { Years{std::numeric_limits<int>::min(), imax}.size(); });
  rejects(s, "core year overflow", [] { collect(std::array{Core{"a", "n", imax, {1, 2}}}, {imax, imax}); });
  rejects(s, "duplicate core", [&] {
    auto d = cores;
    d.push_back(cores[0]);
    collect(d, stand.years);
  });
  rejects(s, "all samples out of range", [&] { collect(cores, {1790, 1791}); });
  rejects(s, "negative amplitude", [&] {
    auto a = stand;
    a.trees[0].growth[1] = -.01;
    chronology(a);
  });
  rejects(s, "misaligned vector", [&] {
    auto a = stand;
    a.trees[0].growth.pop_back();
    chronology(a);
  });
  rejects(s, "duplicate tree", [&] {
    auto a = stand;
    a.trees[1].id = "A";
    chronology(a);
  });
  rejects(s, "outside baseline", [&] { relative(stand, {1999, 2000}, 1); });
  rejects(s, "no qualifying trees", [&] { relative(stand, stand.years, 5); });
  rejects(s, "impossible minimum", [&] { relative(stand, stand.years, 6); });
  rejects(s, "zero depth", [&] { chronology(stand, 0); });
}

void synchrony(Suite& s) {
  Stand x{{1, 4},
          {{"a", {1, 3, 1, 3}}, {"b", {1, 2, 1, 2}}, {"c", {1, 1, 3, 3}}, {"d", {1, missing, 1, 2}}, {"e", {1, 1, 1, 1}}}};
  auto diag = signal(x, x.years);
  s.require("balanced nonconstant panel", diag.trees == 3 && diag.constants == 1);
  s.check("pairwise mean rbar", diag.rbar - 1. / 3, 1.e-15);
  s.check("conventional EPS", diag.eps - .6, 1.e-15);
  x.trees.resize(2);
  x.trees.back().growth = {4, 2, 4, 2};
  s.require("anticorrelation has no EPS", signal(x, x.years).rbar == -1 && std::isnan(signal(x, x.years).eps));
  x.trees.resize(1);
  s.require("single tree has no rbar", std::isnan(signal(x, x.years).rbar));
  rejects(s, "short signal", [&] { signal(x, {2, 3}); });
  Stand panel{{-5, 49}, {{"a", {}}, {"b", {}}, {"c", {}}}};
  auto f = [](int i) { return double((i * i * i + 13 * i + 2) % 31); };
  for (int i = 0; i < 55; ++i) {
    panel.trees[0].growth.push_back(1.e6 * f(i + 2));
    panel.trees[1].growth.push_back(f(i));
    panel.trees[2].growth.push_back(2 * f(i));
  }
  auto age = crossdate(panel, "a", panel.years, 3);
  s.require("fixed overlap for all shifts", age.pairs == 48 && age.correlation.size() == 7);
  s.check("annual offset +2", age.correlation[5] - 1, 1.e-14);
  s.require("focal high amplitude excluded from master", age.correlation[3] < .7);
  panel.trees[1].growth[18] = missing;
  auto gap = crossdate(panel, "a", panel.years, 3);
  s.require("one missing master year removes two increments and lag neighbors", gap.pairs == 40);
  s.check("correlation with master gap", gap.correlation[5] - 1, 1.e-14);
  s.require("short support suppresses all correlations",
            std::isnan(crossdate(panel, "a", panel.years, 3, 2, 41).correlation[5]));
  std::fill(panel.trees[0].growth.begin(), panel.trees[0].growth.end(), 3.);
  s.require("constant target unidentified", std::isnan(crossdate(panel, "a", panel.years, 1).correlation.front()));
  rejects(s, "unknown focal series", [&] { crossdate(panel, "z", panel.years, 1); });
  rejects(s, "invalid lag radius", [&] { crossdate(panel, "a", panel.years, imax); });
  rejects(s, "invalid lag window", [&] { crossdate(panel, "a", {-6, 9}, 2); });
}

void disturbances(Suite& s) {
  auto spells = low_spells({imax - 8, imax}, std::array{-3., -2., 1., -1., -4., missing, -3., 1., -3.}, -2);
  s.require("inclusive event threshold", spells.size() == 4 && spells[0].years.last == imax - 7);
  s.require("left edge censored", spells[0].left_censored && !spells[0].right_censored);
  s.require("gaps do not bridge spells", spells[1].right_censored && spells[2].left_censored);
  s.require("max year right edge", spells[3].years.last == imax && spells[3].right_censored);
  rejects(s, "infinite stress", [] { low_spells({0, 1}, std::array{1., inf}, 1); });
  rejects(s, "bad stress calendar", [] { low_spells({0, 1}, std::array{1.}, 1); });
  Stand panel{{1, 10},
              {{"a", {1, 2, 3, 1, 0, 2, 4, 3, 0, 1}},
               {"b", {2, 2, 2, 0, 0, missing, 2, 1, 3, 3}},
               {"c", {2, 2, 2, 0, 0, 2, 3, 4, 1, 1}},
               {"d", {0, 0, 0, 0, 0, 1, 2, 3, 4, 5}},
               {"e", {1, 1, 1, 1, missing, 1, 2, 3, 4, 5}}}};
  auto event = episode(panel, {4, 5});
  s.require("eligible and excluded counts", event.trees.size() == 3 && event.zero_base == 1 && event.incomplete == 1);
  s.require("complete post windows counted", event.post_complete == 2);
  auto a = event.trees[0];
  s.check("pre-event mean", a.pre - 2, 0);
  s.check("multi-year event average", a.event - .5, 0);
  s.check("fixed post mean", a.post - 3, 0);
  s.check("resistance", a.resistance - .25, 0);
  s.check("recovery", a.recovery - 6, 0);
  s.check("resilience", a.resilience - 1.5, 0);
  s.check("relative resilience", a.relative_resilience - 1.25, 0);
  s.require("completion inclusive, persistence after subsequent decline", a.confirmed == 2 && a.possible == 2);
  s.require("intermittent missing and run bounds", event.trees[1].possible == 2 && event.trees[1].confirmed == 5);
  s.require("missing post window", std::isnan(event.trees[1].resilience));
  s.require("observed zero event has no recovery ratio",
            std::isnan(event.trees[2].recovery) && event.trees[2].resilience == 1.5);
  s.require("exactly two observed in first year", event.by_lag.front().observed == 2);
  s.check("lower recovery share", event.by_lag[1].lower - 2. / 3, 1.e-14);
  s.check("upper recovery share", event.by_lag[1].upper - 1, 0);
  s.check("subsequent recovery narrows interval", event.by_lag.back().upper - event.by_lag.back().lower, 0);
  auto censored = episode(panel, {4, 5}, {}, 6);
  s.require("competing disturbance censors later data", censored.post_complete == 0 && censored.by_lag[1].observed == 0);
  s.require("all unconfirmed by early cutoff", censored.by_lag.back().lower == 0 && censored.by_lag.back().upper == 1);
  auto ending = episode(panel, {10, 10});
  s.require("study end at event", ending.by_lag[0].possible == 0 && ending.by_lag.back().possible == ending.trees.size());
  auto zero = episode({{1, 5}, {{"a", {0, 0, 0, 1, 1}}}}, {4, 4});
  s.require("undefined proportion with no eligible trees", std::isnan(zero.by_lag.back().lower));
  auto band = simultaneous(event, 2, 1000, .95, 717);
  s.require("same complete tree panel at all coordinates", band.trees == 2);
  s.check("whole-path mean", band.mean[0] - .125, 0);
  s.check("whole-path standard error", band.standard_error[2] - .25, 0);
  s.check("max statistic has known support", band.half_width - .25, 0);
  s.require("seed reproducibility",
            simultaneous(event, 0, 37, .62, 717).half_width == simultaneous(event, 0, 37, .62, 717).half_width);
  rejects(s, "negative recovery window", [&] { episode(panel, {4, 5}, {3, -2, 5, 1, .9}); });
  rejects(s, "insufficient prewindow", [&] { episode(panel, {3, 5}); });
  rejects(s, "zero threshold", [&] { episode(panel, {4, 5}, {3, 3, 5, 2, 0}); });
  rejects(s, "followup ends inside event", [&] { episode(panel, {4, 5}, {}, 4); });
  rejects(s, "post exceeds horizon", [&] { episode(panel, {4, 5}, {3, 3, 2, 1, 1.}); });
  rejects(s, "sustain exceeds horizon", [&] { episode(panel, {4, 5}, {3, 3, 4, 5, 1.}); });
  rejects(s, "bootstrap outside event", [&] { simultaneous(event, 6, 20, .95, 1); });
  rejects(s, "bootstrap empty panel", [&] { simultaneous(censored, 5, 20, .95, 1); });
  rejects(s, "invalid coverage", [&] { simultaneous(event, 5, 20, 1., 1); });
  rejects(s, "duplicate tree trajectories", [&] {
    auto d = event;
    d.trees[0].tree = "b";
    simultaneous(d, 1, 20, .95, 1);
  });
}

void exhaust(Suite& s) {
  // 3^5 observation masks and values, all run lengths, enumerate every
  // binary completion independently of the extremal-run recurrence.
  bool sharp = true;
  for (int pattern = 0; pattern < 243; ++pattern) {
    std::vector<double> x{1, .1};
    int digits = pattern;
    for (int j = 0; j < 5; ++j) {
      x.push_back(digits % 3 == 2 ? missing : digits % 3);
      digits /= 3;
    }
    for (int length = 1; length <= 5; ++length) {
      const auto result = episode({{1, 7}, {{"oak", x}}}, {2, 2}, {1, 1, 5, length, 1});
      for (int lag = 1; lag <= 5; ++lag) {
        bool some = false, every = true;
        for (int bits = 0; bits < 32; ++bits) {
          bool hit = false;
          for (int end = length; end <= lag; ++end) {
            bool all = true;
            for (int t = end - length; t < end; ++t)
              all &= std::isnan(x[2 + t]) ? bool(bits & (1 << t)) : x[2 + t] >= 1;
            hit |= all;
          }
          every &= hit;
          some |= hit;
        }
        sharp &= result.by_lag[lag - 1].lower == every && result.by_lag[lag - 1].upper == some;
      }
    }
  }
  s.require("sharp recovery bounds for all five-year paths and horizons", sharp);
}

Annual gappy() {
  Annual a{{1900, 1951}, {}, {}};
  for (int i = 0; i < 52; ++i) {
    a.growth.push_back((i * i * 5 + i * 12) % 31 / 5. + .2);
    const int u = i * 17 + 13;
    a.climate.push_back((u * u + 3 * i) % 43 - 21);
  }
  a.growth[12] = a.growth[13] = missing;
  a.climate[7] = a.climate[27] = missing;
  return a;
}

void paired(Suite& s) {
  auto a = gappy();
  auto model = fit_memory(a, {1903, 1939}, 2, 4);
  constexpr Years window{1940, 1945};
  std::vector<double> reference(a.climate.begin() + 40, a.climate.begin() + 46);
  auto same = contrast(model, a, window, reference);
  s.check("identical climate gives zero uncertainty of contrast", same.back().difference.cumulative_error, 0);
  s.check("identical gives zero cumulative difference", same.back().difference.cumulative, 0);
  reference[0] += 1.25;
  reference[1] -= 2;
  reference[4] += 3;
  auto p = contrast(model, a, window, reference);
  auto h = pulse(model, 5);
  s.check("superposition across multiple perturbations",
          p[5].difference.total - (-1.25 * h[5].total + 2 * h[4].total - 3 * h[1].total), 1.e-14);
  s.check("signed scenario residual", p[0].residual + p[0].actual_driver_fit - a.growth[40], 1.e-14);
  s.check("difference closure", p[4].actual_driver_fit - p[4].reference_driver_fit - p[4].difference.total, 1.e-14);
  // Numerical differentiation of cumulative contrast vs joint delta method.
  std::vector<double> d(model.coefficients.size());
  for (std::size_t i = 0; i < d.size(); ++i) {
    auto plus = model, minus = model;
    plus.coefficients[i] += 1.e-5;
    minus.coefficients[i] -= 1.e-5;
    d[i] = (contrast(plus, a, window, reference).back().difference.cumulative -
            contrast(minus, a, window, reference).back().difference.cumulative) /
           2.e-5;
  }
  double variance = 0;
  for (std::size_t i = 0; i < d.size(); ++i)
    for (std::size_t j = 0; j < d.size(); ++j)
      variance += d[i] * d[j] * model.covariance(i, j);
  s.check("shared coefficients and recursive covariance", p.back().difference.cumulative_error - std::sqrt(variance),
          1.e-9);
  a.growth[40] = missing;
  a.growth[41] = 999.;
  auto q = contrast(model, a, window, reference);
  s.require("response gap never feeds into projection",
            std::isnan(q[0].residual) && q[5].actual_driver_fit == p[5].actual_driver_fit);
  s.check("conditional reference ignores later response", q[5].reference_driver_fit - p[5].reference_driver_fit, 0);
  {
    auto high = a;
    high.climate[40] = 1.e20;
    auto m = model;
    m.coefficients = {.5, 0., 1., 0., 0.};
    auto ref = reference;
    ref.front() = 1.;
    const auto paired = contrast(m, high, window, ref);
    s.check("represent small path independent of very large difference", paired.front().reference_driver_fit - 1.5, 0);
  }
  rejects(s, "missing climate scenario", [&] {
    auto b = reference;
    b.back() = missing;
    contrast(model, a, window, b);
  });
  rejects(s, "mismatched scenario length", [&] { contrast(model, a, window, std::span(reference).first(3)); });
  rejects(s, "missing driver at later lag", [&] {
    auto x = a;
    x.climate[43] = missing;
    contrast(model, x, window, reference);
  });
  rejects(s, "missing pre-event response", [&] {
    auto x = a;
    x.growth[39] = missing;
    contrast(model, x, window, reference);
  });
  rejects(s, "no negative pulse horizon", [&] { pulse(model, -1); });
}

void memory(Suite& s) {
  auto panel = gappy();
  constexpr Years base{1903, 1939}, later{1940, 1951};
  const auto m = fit_memory(panel, base, 2, 4);
  // NumPy lstsq, pinv(X)*residual and dense Bartlett kernel on actual dates.
  s.require("calendar-aware complete-case response dates", m.years_used.size() == 26 && m.years_used.front() == 1905 &&
                                                               m.years_used[4] == 1915 && m.years_used.back() == 1939);
  s.check("intercept", m.coefficients[0] - 3.935587155004549, 1.e-12);
  s.check("negative persistence", m.coefficients[1] + .4542315168852753, 1.e-12);
  s.check("concurrent climate", m.coefficients[2] + .008075354268685409, 1.e-12);
  s.check("climate lag one", m.coefficients[3] - .05413699082906003, 1.e-12);
  s.check("climate lag two", m.coefficients[4] - .0030012677546569764, 1.e-12);
  s.check("intercept variance", m.covariance(0, 0) - .416148979143969, 1.e-12);
  s.check("HAC off diagonal", m.covariance(3, 1) - .0017097980760672783, 1.e-13);
  s.check("HAC climate variance", m.covariance(4, 4) - .000600225057130228, 1.e-13);
  s.check("bandwidth zero HC0", fit_memory(panel, base, 2, 0).covariance(1, 1) - .03835278083882979, 1.e-13);
  s.check("calibration RMSE", m.rmse - 1.439587000574768, 1.e-12);
  s.require("scaled conditioning flag", m.qr_ratio > 0 && m.qr_ratio <= 1);
  auto h = pulse(m, 8);
  s.require("pulse horizon includes impact", h.size() == 9 && h[0].inherited == 0 && h[3].direct == 0);
  s.check("lag two total", h[2].total + .023255617441943047, 1.e-13);
  s.check("cumulative pulse", h[2].cumulative - .026474099537282535, 1.e-13);
  s.check("delta SE versus complex differentiation", h[2].standard_error - .03230882460460506, 1.e-13);
  s.check("cumulative delta SE versus complex differentiation", h[2].cumulative_error - .02804893187937588, 1.e-13);
  s.check("long propagation", h[8].total + .00020426382563849027, 1.e-13);
  s.check("long cumulative propagation", h[8].cumulative - .03367422633815074, 1.e-13);
  s.check("long propagated error", h[8].standard_error - .0006135060427196198, 1.e-13);
  s.check("long cumulative error", h[8].cumulative_error - .021946377824581403, 1.e-13);
  auto scores = evaluate(m, panel, later);
  s.require("complete holdout count", scores.years.size() == 12 && scores.years.front() == 1940);
  s.check("nowcast first prediction", scores.predicted[0] - 1.693634631090241, 1.e-12);
  s.check("nowcast RMSE", scores.rmse - 2.085582804981675, 1.e-12);
  s.check("nowcast MAE", scores.mae - 1.739322749788254, 1.e-12);
  s.check("nowcast bias sign", scores.bias - .3312663753874423, 1.e-12);
  s.check("persistence same support", scores.persistence_rmse - 2.400694344004112, 1.e-12);
  auto disturbed = panel;
  disturbed.growth[1] = disturbed.growth[2] = disturbed.growth[43] = 1.e6;
  disturbed.climate[1] = disturbed.climate[2] = disturbed.climate[43] = missing;
  s.require("no response or lag leakage across training endpoints",
            fit_memory(disturbed, base, 2, 4).coefficients == m.coefficients);
  s.require("a missing driver spoils three validation years", evaluate(m, disturbed, later).years.size() == 9);
  auto scaled = panel;
  for (auto& v : scaled.climate)
    v *= 1.e12;
  auto units = fit_memory(scaled, base, 2, 4);
  s.check("driver rescaling", units.coefficients[4] * 1.e12 - m.coefficients[4], 1.e-13);
  s.check("covariance transforms in original units", units.covariance(1, 4) * 1.e12 - m.covariance(1, 4), 1.e-13);
  s.check("pulse error transforms in original units", pulse(units, 4)[4].standard_error * 1.e12 - h[4].standard_error,
          1.e-13);
  rejects(s, "rank-deficient lag model", [&] {
    auto t = panel;
    std::fill(t.climate.begin(), t.climate.end(), 2.);
    fit_memory(t, base, 2, 4);
  });
  rejects(s, "weakly separated climate lag", [&] {
    auto t = panel;
    for (auto& v : t.climate)
      v = 1 + 1.e-14 * v;
    fit_memory(t, base, 2, 4);
  });
  rejects(s, "misaligned predictor", [&] {
    auto t = panel;
    t.climate.pop_back();
    fit_memory(t, base, 0, 0);
  });
  rejects(s, "infinite predictor", [&] {
    auto t = panel;
    t.climate[0] = inf;
    fit_memory(t, base, 0, 0);
  });
  rejects(s, "insufficient complete years", [&] { fit_memory(panel, {1904, 1910}, 2, 0); });
  rejects(s, "negative lags", [&] { fit_memory(panel, base, -1, 0); });
  rejects(s, "HAC bandwidth exceeds calendar", [&] { fit_memory(panel, base, 1, 37); });
  rejects(s, "zero predictor", [&] {
    auto t = panel;
    std::fill(t.climate.begin(), t.climate.end(), 0.);
    fit_memory(t, base, 0, 0);
  });
  rejects(s, "unstable pulse", [&] {
    auto t = m;
    t.coefficients[1] = -1;
    pulse(t, 7);
  });
  rejects(s, "invalid pulse dimensions", [&] {
    auto t = m;
    t.covariance.a.pop_back();
    pulse(t, 7);
  });
  rejects(s, "negative pulse variance", [&] {
    auto t = m;
    t.covariance(2, 2) = -1;
    pulse(t, 7);
  });
  rejects(s, "validation overlap", [&] { evaluate(m, panel, {1939, 1951}); });
  rejects(s, "empty validation", [&] { evaluate(m, disturbed, {1943, 1945}); });
}
} // namespace

int main() {
  Suite s;
  geometry(s);
  curves(s);
  panel(s);
  synchrony(s);
  disturbances(s);
  exhaust(s);
  memory(s);
  paired(s);
  return s.done();
}
