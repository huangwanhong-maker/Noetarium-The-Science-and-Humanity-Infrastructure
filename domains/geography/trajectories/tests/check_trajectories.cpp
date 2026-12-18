#include <geography/trajectories/trajectories.hpp>
#include <calx/verification/check.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>
#include <vector>

namespace {
using namespace geography::trajectories;
using calx::verification::Suite;
using namespace std::chrono;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}

int series() {
  std::size_t n, total;
  Options o;
  Prior prior{};
  int span;
  if (!(std::cin >> n >> total >> o.max_breaks >> o.harmonics >> o.min_clear >> span >> o.min_months >>
        o.hazard_per_year >> prior.level >> prior.noise_rms >> prior.level_scale >> prior.trend_scale >>
        prior.season_scale >> prior.shape) ||
      n >= total || total > 5000)
    return 2;
  o.min_span = Days{span};
  std::vector<Observation> records;
  for (std::size_t i = 0; i < total; ++i) {
    int tick;
    double value;
    if (!(std::cin >> tick >> value)) return 2;
    records.push_back({Day{Days{tick}}, value});
  }
  const auto data = std::span<const Observation>(records);
  const auto model = fit(data.first(n), prior, o);
  const auto& x = model;
  std::cout << std::setprecision(17);
  std::cout << x.log_evidence << ' ' << x.map_probability << ' ' << x.map.size() - 1 << '\n';
  for (const auto& v : {x.prior_count, x.posterior_count}) {
    for (double t : v)
      std::cout << t << ' ';
    std::cout << '\n';
  }
  for (const auto& g : x.gaps)
    std::cout << g.probability << ' ';
  std::cout << '\n';
  for (const auto& segment : x.map) {
    std::cout << segment.begin << ' ' << segment.end << ' ' << segment.log_likelihood << ' ' << segment.shape << ' '
              << segment.rate;
    for (std::size_t j = 0; j < segment.terms; ++j)
      std::cout << ' ' << segment.coefficients[j];
    std::cout << '\n';
  }
  for (std::size_t k = 1; k < x.map.size(); ++k) {
    const auto when = credible(x, x.map.size() - 1, k);
    std::cout << when.left.time_since_epoch().count() << ' ' << when.right.time_since_epoch().count() << ' ' << when.mass;
    for (double v : timing(x, x.map.size() - 1, k))
      std::cout << ' ' << v;
    std::cout << '\n';
  }
  const auto held = score(model, data.subspan(n));
  std::cout << held.rmse << ' ' << held.mae << ' ' << held.mean_log_density << ' ' << held.covered << '\n';
  for (const auto& m : smooth(x))
    std::cout << m.signal << ' ' << m.signal_sd << ' ' << m.level << ' ' << m.slope << ' ' << m.slope_sd << '\n';
  for (const auto& row : data.subspan(n)) {
    const auto y = predict(x, row.date);
    std::cout << y.mean << ' ' << y.sd << ' ' << y.cdf(row.value) << ' ' << y.log_density(row.value) << '\n';
  }
  return 0;
}

void simple(Suite& s) {
  const Prior prior{.7, .1};
  const Day origin{year{2017} / January / 1};
  std::vector<Observation> data;
  for (int i = 0; i < 100; ++i)
    data.push_back({origin + Days{16 * i}, i >= 50 ? .3 : .8});
  const auto fit1 = fit(data, prior);
  s.require("detect step", fit1.map.size() == 2 && fit1.map[1].begin == 50);
  s.check("posterior concentration", fit1.gaps[49].probability - 1, 1e-5);
  const auto z = smooth(fit1);
  s.require("smoothed step", z[49].signal - z[50].signal > .49);
}

// Brute-force evaluation of every cut set with direct two-by-two normal
// equations and determinants. No QR updates or likelihood recurrences.
double direct(std::span<const Observation> x, Prior prior) {
  const double a = prior.shape, b = (a - 1) * prior.noise_rms * prior.noise_rms;
  const double p = 1 / (prior.level_scale * prior.level_scale), q = 1 / (prior.trend_scale * prior.trend_scale);
  double xx = p, xz = 0, zz = q, xy = 0, zy = 0, yy = 0;
  for (const auto& row : x) {
    const double t = (row.date - x.front().date).count() / year_days, y = row.value - prior.level;
    xx += 1;
    xz += t;
    zz += t * t;
    xy += y;
    zy += t * y;
    yy += y * y;
  }
  const double det = xx * zz - xz * xz, rate = b + .5 * (yy - (zz * xy * xy + xx * zy * zy - 2 * xz * xy * zy) / det);
  const double post = a + .5 * x.size();
  return std::sqrt(p * q / det) * std::pow(2 * std::numbers::pi, -.5 * x.size()) * std::tgamma(post) / std::tgamma(a) *
         std::pow(b, a) / std::pow(rate, post);
}

void exhaustive(Suite& s) {
  const Day start{year{2019} / November / 28};
  const std::array offsets{0, 11, 57, 123, 144, 210, 305, 350, 418, 540};
  const std::array values{.61, .66, .45, .59, .41, .24, .11, .35, .24, .48};
  const auto n = offsets.size();
  std::vector<Observation> x;
  for (std::size_t i = 0; i < n; ++i)
    x.push_back({start + Days{offsets[i]}, values[i]});
  const Prior prior{.4, .07, 3., 1.2, 1.3, 2.5};
  const Options options{3, 0, 2, Days{30}, 1, .8};
  const auto model = fit(x, prior, options);
  Vector count(4), prior_count(4), gap(n - 1), terminal(n);
  std::vector ordered(4, std::vector(4, Vector(n - 1)));
  double total = 0, normalizer = 0, top = 0;
  std::vector<std::size_t> best;
  for (unsigned mask = 0; mask < 1u << (n - 1); ++mask) {
    if (std::popcount(mask) > 3) continue;
    std::vector<std::size_t> cuts{0};
    double odds = 1, likelihood = 1;
    for (std::size_t i = 1; i < n; ++i)
      if (mask & (1u << (i - 1))) {
        cuts.push_back(i);
        odds *= std::expm1(options.hazard_per_year * (offsets[i] - offsets[i - 1]) / year_days);
      }
    cuts.push_back(n);
    for (std::size_t k = 1; k < cuts.size(); ++k) {
      const auto segment = std::span<const Observation>(x).subspan(cuts[k - 1], cuts[k] - cuts[k - 1]);
      if (segment.size() < options.min_clear || segment.back().date - segment.front().date < options.min_span) {
        likelihood = 0;
        break;
      }
      likelihood *= direct(segment, prior);
    }
    if (!likelihood) continue;
    const auto breaks = cuts.size() - 2;
    const double mass = odds * likelihood;
    total += mass;
    normalizer += odds;
    count[breaks] += mass;
    prior_count[breaks] += odds;
    terminal[cuts[breaks]] += mass;
    for (std::size_t k = 1; k <= breaks; ++k) {
      gap[cuts[k] - 1] += mass;
      ordered[breaks][k][cuts[k] - 1] += mass;
    }
    if (mass > top) {
      top = mass;
      best = cuts;
    }
  }
  s.check("normalized evidence", model.log_evidence - std::log(total / normalizer), 1e-10);
  s.check("maximum partition probability", model.map_probability - top / total, 1e-10);
  std::vector<std::size_t> found{0};
  for (const auto& seg : model.map)
    found.push_back(seg.end);
  s.require("optimal cut set", found == best);
  double mean = 0;
  for (std::size_t k = 0; k <= 3; ++k) {
    s.check("count prior conditions on legal partitions", model.prior_count[k] - prior_count[k] / normalizer, 1e-12);
    s.check("posterior count", model.posterior_count[k] - count[k] / total, 1e-11);
    mean += k * model.posterior_count[k];
    for (std::size_t order = 1; order <= k; ++order) {
      const auto p = timing(model, k, order);
      double error = 0;
      for (std::size_t t = 0; t < n - 1; ++t)
        error = std::max(error, std::abs(p[t] - ordered[k][order][t] / count[k]));
      s.check("conditional ordered dates", error, 1e-11);
      const auto interval = credible(model, k, order, .8);
      double mass = 0;
      for (std::size_t t = 0; t < n - 1; ++t)
        if (model.gaps[t].left >= interval.left && model.gaps[t].right <= interval.right) mass += p[t];
      s.require("credible set retains at least requested mass",
                mass >= .8 - 1e-13 && std::abs(mass - interval.mass) < 1e-12);
    }
  }
  double sum = 0;
  for (std::size_t i = 0; i < n - 1; ++i) {
    s.check("posterior boundary probability", model.gaps[i].probability - gap[i] / total, 1e-11);
    sum += model.gaps[i].probability;
  }
  s.check("sum of boundary probabilities equals expected count", sum - mean, 1e-11);
  Vector last(n);
  for (const auto& item : model.terminal)
    last[item.segment.begin] = item.probability;
  for (std::size_t i = 0; i < n; ++i)
    s.check("terminal segment law", last[i] - terminal[i] / total, 1e-11);
  const auto forecast = predict(model, x.back().date + Days{90});
  const auto signal = predict(model, x.back().date + Days{90}, false);
  s.check("same predictive mean", forecast.mean - signal.mean, 1e-12);
  s.require("observation includes noise", forecast.sd > signal.sd);
  double spread = 0;
  for (const auto& term : forecast.mixture)
    spread += term.probability * term.distribution.variance();
  s.require("mixture includes between-model uncertainty", forecast.sd * forecast.sd > spread);
  for (double p : {.05, .5, .95})
    s.check("mixture quantile inversion", forecast.cdf(forecast.quantile(p)) - p, 1e-11);
}

void calendar(Suite& s) {
  const Day start{year{2015} / January / 3};
  const Prior prior{.62, .035};
  std::vector<Observation> all, retained;
  for (int k = -1; k <= 180; ++k) {
    const auto d = start + Days{16 * k};
    if (k == -1 || k == 180 || (k >= 51 && k <= 66) || k % 13 == 0) {
      all.push_back({d});
      continue;
    }
    const auto angle = 2 * std::numbers::pi * d.time_since_epoch().count() / year_days;
    const double value = (k < 60 ? .81 : k < 120 ? .27 : .63) + .07 * std::sin(angle) + .04 * std::cos(2 * angle);
    all.push_back({d, value});
    retained.push_back(all.back());
  }
  const Options opts{4, 2};
  const auto a = fit(all, prior, opts), b = fit(retained, prior, opts);
  s.require("mask bookkeeping",
            a.clear.size() + a.masked == all.size() && a.start == all.front().date && a.through == all.back().date);
  s.check("omitted versus masked likelihood", a.log_evidence - b.log_evidence, 1e-12);
  s.require("same retained boundaries", a.posterior_count == b.posterior_count && a.gaps.size() + 1 == retained.size());
  s.require("two shifts despite missing interval", a.map.size() == 3 && a.posterior_count[2] > .95);
  const auto bracket = credible(a, 2, 1);
  s.require("gap bracket does not impute date",
            bracket.left == start + Days{50 * 16} && bracket.right == start + Days{67 * 16});
  const auto gap = a.gaps[a.map.front().end - 1];
  s.require("count supplied masks inside gap", gap.masked == 16 && gap.probability > .999);
  const auto series = smooth(a);
  s.require("no hidden interpolations", series.size() == retained.size());
  s.check("recover annual sine", a.map[1].coefficients[3] - .07, .006);
  s.check("recover semiannual cosine", a.map[1].coefficients[4] - .04, .004);
  s.require("separate seasonal and background signal", std::abs(series[0].signal - series[0].level) > .01);
  s.require("exclude trailing masked period", rejects([&] { predict(a, all.back().date); }));
  const auto later = all.back().date + Days{20};
  const auto prediction = predict(a, later);
  const auto result = score(a, std::array{Observation{later, prediction.mean}, Observation{later + Days{16}}});
  s.require("evaluation skips explicit masks", result.clear == 1 && result.masked == 1 && result.covered == 1);
  s.check("predictive mean RMSE", result.rmse, 1e-14);
  s.check("predictive density", result.mean_log_density - prediction.log_density(prediction.mean), 1e-13);
  s.require("reject overlapping train and test",
            rejects([&] { score(a, std::array{all.back(), Observation{later, .8}}); }));
  s.require("reject empty held-out period", rejects([&] { score(a, std::array{Observation{later}}); }));
}

void regression(Suite& s) {
  const Day start{year{2012} / January / 1};
  std::vector<Observation> y;
  for (int k = 0; k < 24; ++k)
    y.push_back({start + Days{31 * k}, k * .01 - .5});
  const Prior prior{-.3, .05};
  const auto single = fit(y, prior, {0, 0});
  auto none = Options{4, 0, 8, Days{80}, 1, 0.};
  const auto zero = fit(y, prior, none);
  s.check("zero hazard disables splitting", zero.log_evidence - single.log_evidence, 1e-13);
  s.require("zero hazard prior", zero.prior_count[0] == 1 && zero.map_probability == 1);
  s.check("unbroken integrated likelihood", single.log_evidence - std::log(direct(y, prior)), 1e-10);
  s.require("positive trend", single.map[0].trend().cdf(0) < .01);
  const auto z = smooth(single);
  double error = 0;
  for (const auto& r : z) {
    const auto conditional = single.map[0].at(r.date);
    error = std::max({error, std::abs(r.signal - conditional.location), std::abs(r.signal - r.level),
                      std::abs(r.signal_sd - std::sqrt(conditional.variance())),
                      std::abs(r.slope_sd - std::sqrt(single.map[0].trend().variance()))});
  }
  s.check("single-regime smoother moments", error, 1e-11);
  // Scaling and translating VI units, including prior, preserves posterior probabilities.
  auto z2 = y;
  for (auto& row : z2)
    row.value = 10 + 3 * row.value;
  const auto first = fit(y, prior, {2, 0, 5, Days{60}, 3, .8});
  const auto second = fit(z2, {10 + 3 * prior.level, 3 * prior.noise_rms}, {2, 0, 5, Days{60}, 3, .8});
  s.check("density change of variables", second.log_evidence - first.log_evidence + y.size() * std::log(3.), 1e-10);
  for (std::size_t k = 0; k < first.posterior_count.size(); ++k)
    s.check("invariant posterior count", first.posterior_count[k] - second.posterior_count[k], 1e-12);
  const Student t{-.4, .3, 7};
  s.check("SciPy predictive CDF", t.cdf(.25) - .9665271481577864, 1e-12);
  s.check("SciPy predictive log density", t.log_density(.25) + 1.8033763309292727, 1e-12);
  s.check("central CDF precision", Student{.8, .3, 7}.cdf(.8 + 1e-10) - .5000000001283306, 1e-14);
  s.require("invalid quantile", rejects([&] { predict(first, start + Days{900}).quantile(1); }));
  s.require("impossible count", rejects([&] { timing(zero, 1, 1); }));
  s.require("invalid break index", rejects([&] { timing(first, 1, 0); }));
  s.require("invalid mass", rejects([&] { credible(first, 1, 1, -1); }));
}

void invalid(Suite& s) {
  const Day start{year{2016} / January / 1};
  const auto obs = Observation{start, .5};
  const Prior prior{.3, .03};
  const Options opts{1, 0, 1, Days{0}, 1, .2};
  const auto one = fit(std::array{obs}, prior, opts);
  s.require("single observation with proper prior", one.map.size() == 1 && one.gaps.empty() && one.terminal.size() == 1);
  s.require("empty series", rejects([&] { fit({}, prior); }));
  s.require("all masked", rejects([&] { fit(std::array{Observation{start}}, prior, opts); }));
  s.require("duplicate dates", rejects([&] { fit(std::array{obs, obs}, prior, opts); }));
  s.require("unordered dates", rejects([&] { fit(std::array{obs, Observation{start - Days{1}, .3}}, prior, opts); }));
  s.require("nonfinite value", rejects([&] { fit(std::array{Observation{start, INFINITY}}, prior, opts); }));
  s.require("invalid calendar date", rejects([&] { fit(std::array{Observation{Day::max(), .2}}, prior, opts); }));
  s.require("too few samples", rejects([&] { fit(std::array{obs}, prior); }));
  s.require("insufficient span", rejects([&] { fit(std::array{obs}, prior, {1, 0, 1, Days{2}, 1}); }));
  s.require("insufficient season coverage",
            rejects([&] { fit(std::array{obs, Observation{start + Days{366}, .2}}, prior, {1, 0, 2, Days{10}, 2}); }));
  s.require("invalid harmonic count", rejects([&] { fit(std::array{obs}, prior, {1, 3, 1, Days{0}, 1}); }));
  s.require("zero minimum size", rejects([&] { fit(std::array{obs}, prior, {1, 2, 0, Days{0}, 1}); }));
  s.require("negative hazard", rejects([&] { fit(std::array{obs}, prior, {1, 0, 1, Days{0}, 1, -.1}); }));
  for (const auto& p : {Prior{INFINITY, .1}, Prior{.5, 0}, Prior{.5, .1, 0}, Prior{.5, .1, 2, 1, 1, 1}})
    s.require("invalid prior", rejects([&] { fit(std::array{obs}, p, opts); }));
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--series") return series();
  if (argc != 1) return 2;
  Suite s;
  simple(s);
  exhaustive(s);
  calendar(s);
  regression(s);
  invalid(s);
  return s.done();
}
