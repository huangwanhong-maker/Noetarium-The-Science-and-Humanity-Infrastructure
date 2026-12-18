// Coherent gross and net changes and confusion areas for a user-defined
// event, retaining the covariance from measuring the same units twice.
#pragma once
#include "survey.hpp"
#include <array>

namespace geography::map_audit {

// Entry i*k+j is the estimated area going from i to j. This returns
// the full covariance of the k^2 vector. For large legends prefer flow.
inline Joint transitions(const Survey& s, Method method = Method::primary) {
  const auto k = s.classes();
  return estimate(
      s, detail::square(k), [k](Transition, Transition r, std::span<double> x) { x[k * r.before + r.after] = 1.; },
      method);
}

struct Flow {
  Joint areas; // neither, gain, loss, persistence
  Estimate opening, closing, gain, loss, persistence, gross, net;
  double gain_loss_covariance;
  bool feasible;
};

template <class Membership> Flow flow(const Survey& s, Membership belongs, Method method = Method::primary) {
  auto a = estimate(
      s, 4,
      [&](Transition, Transition r, std::span<double> x) {
        x[(belongs(r.before) ? 2 : 0) + (belongs(r.after) ? 1 : 0)] = 1.;
      },
      method);
  auto c = [&](double z, double g, double l, double p) { return a.contrast(std::array{z, g, l, p}); };
  const bool feasible = std::all_of(a.totals.begin(), a.totals.end(), [](double v) { return v >= 0; });
  const auto cov = a.covariance()(1, 2);
  return {a,   c(0, 0, 1, 1), c(0, 1, 0, 1), c(0, 1, 0, 0), c(0, 0, 1, 0), c(0, 0, 0, 1), c(0, 1, 1, 0), c(0, 1, -1, 0),
          cov, feasible};
}

struct Accuracy {
  Joint cells;                               // TN, FN, FP, TP in map-row order
  Estimate mapped, reference, bias, overall; // bias = map area minus reference area
  Ratio user, producer;
  bool feasible;
};

template <class Event> Accuracy accuracy(const Survey& s, Event event, Method method = Method::primary) {
  auto a = estimate(
      s, 4, [&](Transition m, Transition r, std::span<double> x) { x[(event(m) ? 2 : 0) + (event(r) ? 1 : 0)] = 1.; },
      method);
  const std::array yes{0., 0., 0., 1.}, mapped{0., 0., 1., 1.}, reference{0., 1., 0., 1.};
  const auto scale = detail::finite(1 / s.area());
  const bool feasible = std::all_of(a.totals.begin(), a.totals.end(), [](double v) { return v >= 0; });
  return {a,
          a.contrast(mapped),
          a.contrast(reference),
          a.contrast(std::array{0., -1., 1., 0.}),
          a.contrast(std::array{scale, 0., 0., scale}),
          a.ratio(yes, mapped),
          a.ratio(yes, reference),
          feasible};
}

// Sharp extrema of a linear statistic over the candidate label sets.
// Even a zero-probability alternative is included. These bounds condition
// on the realized sample, before allowing for random sampling.
struct Range {
  double lower = 0, upper = 0;
};

template <class F> Range sensitivity(const Survey& s, F score) {
  long double lower = 0, upper = 0;
  for (const auto& h : s.strata()) {
    const auto weight = static_cast<long double>(detail::area(h)) / h.sample.size();
    for (const auto& p : h.sample) {
      double a = std::numeric_limits<double>::infinity(), b = -a;
      for (auto l : p.labels) {
        const auto v = detail::finite(double(score(p.map, l.pair)));
        a = std::min(a, v);
        b = std::max(b, v);
      }
      lower += weight * a;
      upper += weight * b;
    }
  }
  return {detail::finite(double(lower)), detail::finite(double(upper))};
}

struct RatioRange {
  std::optional<Range> defined; // range restricted to positive denominators
  bool zero_possible;
};

namespace detail {
// Independent choices in the two disjoint parts of a denominator.
inline RatioRange proportion(Range a, Range b) {
  if (!a.upper && !b.upper) return {{}, true};
  const bool zero = !a.lower && !b.lower;
  if (!a.upper) return {Range{0, 0}, zero};
  if (!b.upper) return {Range{1, 1}, zero};
  return {Range{a.lower / (a.lower + b.upper), a.upper / (a.upper + b.lower)}, zero};
}
} // namespace detail

struct Sensitivity {
  Range reference, bias, overall;
  RatioRange user, producer;
};

template <class Event> Sensitivity sensitivity_accuracy(const Survey& s, Event event) {
  auto tp = sensitivity(s, [&](Transition m, Transition r) { return event(m) && event(r); });
  auto fn = sensitivity(s, [&](Transition m, Transition r) { return !event(m) && event(r); });
  const double mapped = sensitivity(s, [&](Transition m, Transition) { return event(m); }).upper;
  const auto overall = sensitivity(s, [&](Transition m, Transition r) { return bool(event(m)) == bool(event(r)); });
  const Range area{tp.lower + fn.lower, tp.upper + fn.upper};
  RatioRange user{{}, !mapped};
  if (mapped) user.defined = Range{tp.lower / mapped, tp.upper / mapped};
  return {area,
          {mapped - area.upper, mapped - area.lower},
          {overall.lower / s.area(), overall.upper / s.area()},
          user,
          detail::proportion(tp, fn)};
}

// Attribute contribution of each stratum to an estimated event area
// variance. Zero observed hits can hide a rare omission.
struct StratumCheck {
  std::uint64_t population;
  std::size_t sample, hits;
  double expansion, area, variance;
};

template <class Event> std::vector<StratumCheck> diagnose(const Survey& s, Event event) {
  std::vector<StratumCheck> out;
  for (const auto& h : s.strata()) {
    const auto n = h.sample.size();
    std::size_t count = 0;
    for (const auto& p : h.sample)
      if (event(p.map, p.labels.front().pair)) ++count;
    const auto a = detail::area(h);
    const long double variance =
        n == h.population ? 0. : detail::factor(h.population, n, a) * count * (n - count) / n / (n - 1);
    out.push_back({h.population, n, count, a / n, a * (double(count) / n), detail::finite(double(variance))});
  }
  return out;
}

} // namespace geography::map_audit
