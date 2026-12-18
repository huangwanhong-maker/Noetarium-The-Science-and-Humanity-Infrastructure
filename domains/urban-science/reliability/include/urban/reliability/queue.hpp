// FIFO boarding with piecewise uniform arrival rates and timed groups.
// Times and waits are seconds from a common origin. Mass can be fractional.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <deque>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::reliability {
namespace detail {
inline void require(bool yes, const char* message) {
  if (!yes) throw std::invalid_argument(message);
}
inline double checked(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("reliability: nonfinite result");
  return static_cast<double>(x);
}
inline bool nonnegative(double x) { return x >= 0 && std::isfinite(x); }
} // namespace detail

struct Demand {
  int group;
  double first, last, people; // uniform on the interval, a batch if first==last
};
struct Vehicle {
  int run;
  double time, seats; // remaining boarding places, +infinity for unlimited
};
struct Load {
  Vehicle departure;
  double before, boarded, left;
};
struct Wait {
  int group;
  std::optional<int> run;   // no run for passengers still waiting at the cutoff
  double low, high, people; // waiting time uniform between these endpoints
};
struct Queue {
  double end;
  std::vector<Load> loads;
  std::vector<Wait> waits;
};
namespace detail {
inline void validate(Vehicle v) {
  require(v.run >= 0 && nonnegative(v.time) && v.seats >= 0, "reliability: invalid vehicle");
}
struct Tick {
  std::vector<std::size_t> start, stop;
  std::map<int, long double> batch;
  std::vector<Vehicle> service;
};
struct Chunk {
  long double first, last;
  std::map<int, long double> masses;
  long double total;
};
} // namespace detail

// All groups share one eligible service. For coincident arrivals the
// allocation is proportional. Tied departures are processed by run ID.
inline Queue board(std::span<const Demand> demand, std::span<const Vehicle> vehicles, double end) {
  using namespace detail;
  require(nonnegative(end), "reliability: invalid cutoff");
  std::map<double, Tick> events;
  events[end];
  for (std::size_t i = 0; i < demand.size(); ++i) {
    auto x = demand[i];
    require(x.group >= 0 && nonnegative(x.first) && x.first <= x.last && x.last <= end && nonnegative(x.people) &&
                x.people > 0,
            "reliability: invalid arrival window");
    if (x.first == x.last)
      events[x.first].batch[x.group] += x.people;
    else {
      events[x.first].start.push_back(i);
      events[x.last].stop.push_back(i);
    }
  }
  std::set<int> ids;
  for (auto v : vehicles) {
    validate(v);
    require(ids.insert(v.run).second, "reliability: duplicate departure");
    if (v.time <= end) events[v.time].service.push_back(v);
  }
  Queue out{end, {}, {}};
  std::set<std::size_t> active;
  std::deque<Chunk> line;
  long double queued = 0;
  auto append = [&](long double first, long double last, std::map<int, long double> masses) {
    long double total = 0;
    for (auto [group, n] : masses)
      total += n;
    if (total > 0) {
      line.push_back({first, last, std::move(masses), total});
      queued += total;
    }
  };
  auto take = [&](long double time, long double spaces, std::optional<int> run) {
    long double boarded = 0;
    while (spaces > 0 && !line.empty()) {
      auto& chunk = line.front();
      const auto amount = std::min(chunk.total, spaces);
      const auto fraction = amount / chunk.total;
      const auto cut = std::lerp(chunk.first, chunk.last, fraction);
      for (auto& [group, n] : chunk.masses) {
        const auto share = n * fraction;
        out.waits.push_back({group, run, checked(time - cut), checked(time - chunk.first), checked(share)});
        n -= share;
      }
      queued -= amount;
      spaces -= amount;
      boarded += amount;
      if (amount == chunk.total)
        line.pop_front();
      else {
        chunk.total -= amount;
        chunk.first = cut;
      }
    }
    if (line.empty()) queued = 0;
    return checked(boarded);
  };
  long double previous = 0;
  for (auto& [time, tick] : events) {
    std::map<int, long double> mix;
    for (auto i : active) {
      auto x = demand[i];
      mix[x.group] += (time - previous) / (static_cast<long double>(x.last) - x.first) * x.people;
    }
    append(previous, time, std::move(mix));
    append(time, time, std::move(tick.batch));
    for (auto i : tick.stop)
      active.erase(i);
    for (auto i : tick.start)
      active.insert(i);
    std::sort(tick.service.begin(), tick.service.end(), [](auto a, auto b) { return a.run < b.run; });
    for (auto v : tick.service) {
      auto before = checked(queued);
      auto boarded = take(time, v.seats, v.run);
      out.loads.push_back({v, before, boarded, checked(std::max(0.L, queued))});
    }
    previous = time;
  }
  take(end, std::numeric_limits<long double>::infinity(), {});
  return out;
}

inline constexpr double undefined = std::numeric_limits<double>::quiet_NaN();
struct Distribution {
  double people = 0, boarded = 0, person_seconds = 0;
  double mean = undefined, quantile = undefined, expected_shortfall = undefined;
  double above_lower = undefined, above_upper = undefined; // eventual wait > threshold
};
namespace detail {
inline long double exceeding(const Wait& w, long double t) {
  if (w.high <= t) return 0;
  if (w.low >= t) return w.people;
  return w.people * ((w.high - t) / (static_cast<long double>(w.high) - w.low));
}
} // namespace detail

// Means and upper tail statistics use elapsed waiting, censored at end.
// For the eventual tail, unserved riders are assumed to keep waiting.
inline Distribution summarize(const Queue& q, double threshold, double probability = .9, std::optional<int> group = {}) {
  detail::require(detail::nonnegative(threshold) && probability > 0 && probability < 1 && (!group || *group >= 0),
                  "reliability: invalid threshold, probability or group");
  std::vector<const Wait*> selected;
  long double n = 0, served = 0, seconds = 0, lower = 0, upper = 0;
  double hi = 0;
  for (const auto& w : q.waits) {
    if (group && *group != w.group) continue;
    detail::require(detail::nonnegative(w.low) && w.low <= w.high && std::isfinite(w.high) &&
                        detail::nonnegative(w.people),
                    "reliability: invalid wait measure");
    selected.push_back(&w);
    n += w.people;
    seconds += static_cast<long double>(w.people) * std::midpoint(w.low, w.high);
    hi = std::max(hi, w.high);
    auto tail = detail::exceeding(w, threshold);
    if (w.run) {
      served += w.people;
      lower += tail;
      upper += tail;
    } else {
      lower += w.low == w.high && w.low == threshold ? w.people : tail;
      upper += w.people;
    }
  }
  if (n == 0) return {};
  // Invert the mixed discrete/continuous CDF. A point mass at the
  // quantile contributes only the fraction needed for the upper tail.
  double lo = 0;
  const auto target = (1.L - probability) * n;
  // Evaluate the smaller tail directly. Round the resulting CDF once so
  // a user-specified .9 agrees with the empirical 9/10 at an atom.
  auto below = [&](double t) {
    long double sum = 0;
    if (probability <= .5) {
      for (auto w : selected) {
        if (t >= w->high)
          sum += w->people;
        else if (t > w->low)
          sum += w->people * ((static_cast<long double>(t) - w->low) / (static_cast<long double>(w->high) - w->low));
      }
      return static_cast<double>(sum / n) < probability;
    }
    for (auto w : selected)
      sum += detail::exceeding(*w, t);
    return static_cast<double>(1 - sum / n) < probability;
  };
  const auto maximum = hi;
  if (!below(0)) hi = 0;
  while (lo < hi) {
    const auto mid = std::midpoint(lo, hi);
    if (mid == lo || mid == hi) break;
    if (below(mid))
      lo = mid;
    else
      hi = mid;
  }
  long double excess = 0;
  for (auto w : selected) {
    if (w->high <= hi) continue;
    auto length =
        std::midpoint(static_cast<long double>(std::max(w->low, hi)) - hi, static_cast<long double>(w->high) - hi);
    excess += length * detail::exceeding(*w, hi);
  }
  return {detail::checked(n),
          detail::checked(served),
          detail::checked(seconds),
          detail::checked(seconds / n),
          hi,
          detail::checked(std::min<long double>(maximum, hi + excess / target)),
          detail::checked(lower / n),
          detail::checked(upper / n)};
}
} // namespace urban::reliability
