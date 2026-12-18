#pragma once
// Time-varying transport without a fixed impulse response. Discrete
// quantities are volumes within bins. See delivery.md for assumptions.
#include <hydrology/response.hpp>

#include <optional>
#include <variant>

namespace hydrology::response::delivery {
inline constexpr std::size_t unbounded = std::numeric_limits<std::size_t>::max();

struct Reading {
  double measured, scale = 1;
};
using Record = std::vector<std::optional<Reading>>;

struct Limits {
  std::size_t minimum = 0, maximum = unbounded;             // inclusive lags in bins
  double storage = std::numeric_limits<double>::infinity(); // end-of-bin inventory
};

struct Parcel {
  std::size_t source, arrival;
  double volume;
};

struct Schedule {
  Vector delivered, stored;
  std::vector<Parcel> matching; // includes eventual delivery after the end of observation
  std::size_t max_lag = 0;
  double peak_storage = 0;
};

struct Envelope {
  // Each endpoint is a complete schedule. Earliest maximizes all
  // cumulative deliveries and minimizes peak storage and maximum delay.
  Schedule earliest, latest;
};

enum class Cause { negative_upper, too_early, too_late };
struct Conflict {
  std::size_t first, end; // half-open conflicting interval
  Cause cause;
  double gap;
};
using Result = std::variant<Envelope, Conflict>;

struct Tolerance {
  double lower, upper; // bracketing infimum. Upper is feasible
  std::optional<Conflict> below;
  Envelope solution;
};

namespace intern {
using Wide = long double;
struct Range {
  Wide low, high;
};
struct Path {
  std::vector<Wide> input;
  std::vector<Range> cumulative;
};
using Trial = std::variant<Path, Conflict>;

inline Trial propagate(std::span<const double> source, const Record& observed, Limits limits, double radius) {
  if (source.empty() || source.size() != observed.size() || limits.maximum < limits.minimum || !(limits.storage >= 0) ||
      !detail::nonnegative(radius) || limits.minimum > unbounded - source.size())
    throw std::invalid_argument("invalid delivery record, delay, storage or tolerance");
  Path p{{0}, {{0, 0}}};
  for (double v : source) {
    if (!detail::nonnegative(v)) throw std::invalid_argument("invalid delivery supply");
    p.input.push_back(p.input.back() + v);
    if (p.input.back() > std::numeric_limits<double>::max()) throw std::overflow_error("delivery sum overflow");
  }
  for (auto q : observed)
    if (q && (!std::isfinite(q->measured) || !detail::nonnegative(q->scale)))
      throw std::invalid_argument("invalid delivery reading");
  std::size_t lower_from = 0, upper_from = 0;
  std::vector<Range> bins;
  bins.reserve(source.size());
  for (std::size_t i = 0; i < source.size(); ++i) {
    Range y{0, p.input.back()};
    if (auto q = observed[i]) {
      Wide width = static_cast<Wide>(q->scale) * radius;
      y.low = std::max<Wide>(0, q->measured - width);
      y.high = std::min<Wide>(p.input.back(), q->measured + width);
      if (y.high < 0) return Conflict{i, i + 1, Cause::negative_upper, static_cast<double>(-y.high)};
    }
    bins.push_back(y);
    // Prefix t is the end of bin t-1. A deadline and a storage
    // ceiling both impose lower bounds on cumulative delivery.
    std::size_t t = i + 1;
    Wide due = std::max(p.input[t > limits.maximum ? t - limits.maximum : 0], p.input[t] - limits.storage);
    Wide available = p.input[t > limits.minimum ? t - limits.minimum : 0];
    Wide low = p.cumulative.back().low + y.low, high = p.cumulative.back().high + y.high;
    if (due > available) return Conflict{t, t, Cause::too_late, static_cast<double>(due - available)};
    if (low > available) return Conflict{lower_from, t, Cause::too_early, static_cast<double>(low - available)};
    if (high < due) return Conflict{upper_from, t, Cause::too_late, static_cast<double>(due - high)};
    if (low < due) {
      low = due;
      lower_from = t;
    }
    if (high > available) {
      high = available;
      upper_from = t;
    }
    p.cumulative.push_back({low, high});
  }
  // A future measurement may force a parcel to have left earlier
  // than the prefix-only analysis suggested.
  for (std::size_t i = source.size(); i-- > 0;) {
    auto& x = p.cumulative[i];
    const auto& next = p.cumulative[i + 1];
    x.low = std::clamp(next.low - bins[i].high, x.low, x.high);
    x.high = std::clamp(next.high - bins[i].low, x.low, x.high);
  }
  return p;
}

inline Schedule construct(const Path& path, Limits limits, bool early) {
  Schedule out;
  const auto n = path.input.size() - 1;
  std::size_t from = 0;
  Wide previous = 0;
  for (std::size_t i = 0; i < n; ++i) {
    auto range = path.cumulative[i + 1];
    Wide target = early ? range.high : range.low;
    // Clamp only roundoff from backward subtraction.
    target = std::clamp(target, previous, path.input[i + 1]);
    out.delivered.push_back(static_cast<double>(target - previous));
    out.stored.push_back(static_cast<double>(path.input[i + 1] - target));
    out.peak_storage = std::max(out.peak_storage, out.stored.back());
    while (previous < target) {
      while (from < n && path.input[from + 1] <= previous)
        ++from;
      if (from >= n || from > i || i - from < limits.minimum || i - from > limits.maximum)
        throw std::runtime_error("delivery match outside lag range");
      Wide end = std::min(target, path.input[from + 1]);
      out.matching.push_back({from, i, static_cast<double>(end - previous)});
      out.max_lag = std::max(out.max_lag, i - from);
      previous = end;
    }
  }
  // The observation window ends at n. Release the unmatched suffix as
  // soon as the lower lag allows. No future input is postulated.
  for (; from < n; ++from) {
    Wide left = path.input[from + 1] - std::max(previous, path.input[from]);
    if (left <= 0) continue;
    std::size_t arrival = std::max(n, from + limits.minimum);
    if (arrival - from > limits.maximum) throw std::runtime_error("delivery deadline overrun");
    out.matching.push_back({from, arrival, static_cast<double>(left)});
    out.max_lag = std::max(out.max_lag, arrival - from);
  }
  return out;
}
inline Envelope extremes(const Path& p, Limits limits) {
  return {construct(p, limits, true), construct(p, limits, false)};
}
} // namespace intern

inline Result assess(std::span<const double> source, const Record& observed, Limits limits = {}, double radius = 0) {
  auto trial = intern::propagate(source, observed, limits, radius);
  if (auto p = std::get_if<Conflict>(&trial)) return *p;
  return intern::extremes(std::get<intern::Path>(trial), limits);
}

// Find the least common multiplier of the declared reading tolerances.
// Missing readings impose no restrictions. Zero scales stay exact, so
// even an arbitrarily large radius may leave an infeasible problem.
inline std::variant<Tolerance, Conflict> minimum_tolerance(std::span<const double> source, const Record& observed,
                                                           Limits limits = {}) {
  auto zero = intern::propagate(source, observed, limits, 0);
  if (auto a = std::get_if<intern::Path>(&zero)) return Tolerance{0, 0, {}, intern::extremes(*a, limits)};
  double lo = 0, hi = 0;
  long double total = std::accumulate(source.begin(), source.end(), 0.L);
  for (auto q : observed)
    if (q && q->scale > 0) {
      long double bound = (total + std::abs(q->measured)) / q->scale;
      hi = std::max(hi, static_cast<double>(std::min<long double>(bound, std::numeric_limits<double>::max())));
    }
  if (hi < std::numeric_limits<double>::max()) hi = std::nextafter(hi, std::numeric_limits<double>::max());
  auto upper = intern::propagate(source, observed, limits, hi);
  if (auto c = std::get_if<Conflict>(&upper)) return *c;
  auto last = std::get<Conflict>(zero);
  // Search representable nonnegative doubles, including very small
  // scales. A geometric step first spans widely separated exponents.
  for (unsigned iteration = 0; iteration < 128; ++iteration) {
    double mid = std::midpoint(lo, hi);
    if (mid <= lo || mid >= hi) break;
    if (std::ilogb(hi) - std::ilogb(std::max(lo, std::numeric_limits<double>::denorm_min())) > 8)
      mid = std::sqrt(hi) * std::sqrt(std::max(lo, std::numeric_limits<double>::denorm_min()));
    auto trial = intern::propagate(source, observed, limits, mid);
    if (auto bad = std::get_if<Conflict>(&trial)) {
      lo = mid;
      last = *bad;
    } else {
      hi = mid;
      upper = std::move(trial);
    }
  }
  return Tolerance{lo, hi, last, intern::extremes(std::get<intern::Path>(upper), limits)};
}
} // namespace hydrology::response::delivery
