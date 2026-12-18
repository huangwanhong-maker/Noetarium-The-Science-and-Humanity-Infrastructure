// Hypergeometric inversion for a rare binary variable under stratified
// simple random sampling without replacement. Conservative family-wise
// coverage by simultaneous per-stratum bounds, no independence of labels.
#pragma once
#include "assessment.hpp"
#include <numeric>

namespace geography::map_audit {

struct Counts {
  std::uint64_t lower, upper;
};

namespace detail {
using Count = std::uint64_t;
inline long double allowance(double level) {
  if (!(level > 0 && level < 1)) throw std::invalid_argument("map_audit: invalid coverage probability");
  // Retain ties such as P(X >= 1 | N=40, n=1, K=1) = 0.025 at 95%.
  // 1 - double(.95) is slightly above .05. Round outward, limiting
  // the margin to a few relative ulps even for extreme tail levels.
  constexpr auto eps = std::numeric_limits<double>::epsilon();
  const long double error = 1.L - level;
  return error - std::min(.5L * eps, 32 * eps * error);
}
// Evaluate a tail relative to the mode. Direct log-binomial subtraction
// loses digits for a pixel frame containing billions of cells.
inline long double tail(Count N, Count n, Count successes, Count x, bool right) {
  const Count lo = n > N - successes ? n - (N - successes) : 0;
  const Count hi = std::min(successes, n);
  if (x <= lo && right) return 1;
  if (x >= hi && !right) return 1;
  if (x < lo || x > hi) return 0;
  auto inside = [&](Count k) { return right ? k >= x : k <= x; };
  const long double raw = (1.L + n) * (1.L + successes) / (2.L + N);
  const auto mode = raw >= hi ? hi : std::max(lo, Count(raw));
  long double sum = 1, mass = inside(mode) ? 1 : 0, w = 1;
  for (auto k = mode; k > lo; --k) {
    const auto failures = N - successes - (n - k);
    w *= static_cast<long double>(k) * failures / ((1.L + (successes - k)) * (1.L + (n - k)));
    if (w == 0) break;
    sum += w;
    if (inside(k - 1)) mass += w;
  }
  w = 1;
  for (auto k = mode; k < hi; ++k) {
    const auto failures = N - successes - (n - k);
    w *= static_cast<long double>(successes - k) * (n - k) / ((k + 1.L) * (1.L + failures));
    if (w == 0) break;
    sum += w;
    if (inside(k + 1)) mass += w;
  }
  return mass / sum;
}

inline Counts invert(Count N, Count n, Counts hits, long double error) {
  if (!n || n > N || hits.lower > hits.upper || hits.upper > n || !(error > 0 && error < 1))
    throw std::invalid_argument("map_audit: invalid hypergeometric interval");
  if (n == N) return hits;
  // Increasing number of hits increases both endpoints, so only two
  // inversions are required for a whole interval of admissible counts.
  Count lo = hits.lower, hi = N - (n - hits.lower);
  while (lo < hi) {
    const Count m = std::midpoint(lo, hi);
    if (tail(N, n, m, hits.lower, true) >= error / 2)
      hi = m;
    else
      lo = m + 1;
  }
  const Count lower = lo;
  lo = hits.upper;
  hi = N - (n - hits.upper);
  while (lo < hi) {
    const Count m = std::midpoint(hi, lo);
    if (tail(N, n, m, hits.upper, false) >= error / 2)
      lo = m;
    else
      hi = m - 1;
  }
  return {lower, hi};
}
} // namespace detail

// Integer bounds for the unknown number of positive pixels in a stratum.
inline Counts count_interval(std::uint64_t population, std::uint64_t sample, Counts hits, double level = .95) {
  return detail::invert(population, sample, hits, detail::allowance(level));
}

enum class Evidence {
  primary,    // condition on the first interpretation
  admissible, // unknown truth assumed to lie in each candidate set
  audits_only // nested random audit sample, which is marginally SRS
};

namespace detail {
template <class Event> Range bounded_area(const Survey& s, Event event, Evidence evidence, long double error) {
  if (evidence != Evidence::primary && evidence != Evidence::admissible && evidence != Evidence::audits_only)
    throw std::invalid_argument("map_audit: unknown source of evidence");
  long double lower = 0, upper = 0;
  for (const auto& h : s.strata()) {
    std::size_t n = 0;
    Counts hits{};
    for (const auto& p : h.sample) {
      if (evidence == Evidence::audits_only && !p.audit) continue;
      ++n;
      if (evidence == Evidence::admissible) {
        bool all = true, any = false;
        for (auto l : p.labels) {
          const bool yes = event(p.map, l.pair);
          all &= yes;
          any |= yes;
        }
        hits.lower += all;
        hits.upper += any;
      } else {
        const auto x = evidence == Evidence::primary ? p.labels.front().pair : *p.audit;
        if (event(p.map, x)) {
          ++hits.lower;
          ++hits.upper;
        }
      }
    }
    const auto band = invert(h.population, n, hits, error / s.strata().size());
    lower += static_cast<long double>(h.pixel_area) * band.lower;
    upper += static_cast<long double>(h.pixel_area) * band.upper;
  }
  return {finite(double(lower)), finite(double(upper))};
}
} // namespace detail

// One family consists of all strata for one binary area.
template <class Event>
Range area_interval(const Survey& s, Event event, Evidence evidence = Evidence::primary, double level = .95) {
  return detail::bounded_area(s, event, evidence, detail::allowance(level));
}

struct AccuracyInterval {
  Range true_positive, false_positive, false_negative;
  RatioRange user, producer;
};

template <class Event>
AccuracyInterval accuracy_interval(const Survey& s, Event event, Evidence evidence = Evidence::primary,
                                   double level = .95) {
  const long double error = detail::allowance(level) / 3;
  auto bound = [&](bool mapped, bool reference) {
    return detail::bounded_area(
        s, [&](Transition m, Transition r) { return bool(event(m)) == mapped && bool(event(r)) == reference; }, evidence,
        error);
  };
  const auto tp = bound(true, true), fp = bound(true, false), fn = bound(false, true);
  return {tp, fp, fn, detail::proportion(tp, fp), detail::proportion(tp, fn)};
}
} // namespace geography::map_audit
