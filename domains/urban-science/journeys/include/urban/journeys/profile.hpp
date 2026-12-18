// Exact one-to-many departure profiles. A start is chosen uniformly from integer seconds in [begin,end).
#pragma once

#include <urban/journeys/journeys.hpp>

#include <algorithm>
#include <optional>
#include <vector>

namespace urban::journeys {

struct Segment {
  Seconds begin, end;
  Seconds duration; // at begin, or never
  bool decreases;   // duration falls by one for each second waited before starting
};

class Profile {
  std::vector<Segment> pieces_;
  friend std::vector<Profile> profiles(const Timetable&, Index, const std::vector<Index>&, Seconds, Seconds, Rules);
  Profile() = default;

  void append(Seconds a, Seconds b, Seconds duration, bool decreases) {
    if (a >= b) return;
    if (!pieces_.empty()) {
      auto& prev = pieces_.back();
      if (prev.decreases == decreases && prev.duration - (decreases ? a - prev.begin : 0) == duration) {
        prev.end = b;
        return;
      }
    }
    pieces_.push_back({a, b, duration, decreases});
  }

public:
  const std::vector<Segment>& segments() const { return pieces_; }
  Seconds starts() const { return pieces_.back().end - pieces_.front().begin; }

  Seconds duration(Seconds start) const {
    if (start < pieces_.front().begin || start >= pieces_.back().end)
      throw std::invalid_argument("departure outside the profile window");
    const auto it =
        std::upper_bound(pieces_.begin(), pieces_.end(), start, [](Seconds t, const Segment& s) { return t < s.end; });
    return it->duration - (it->decreases ? start - it->begin : 0);
  }

  Seconds within(Seconds budget) const {
    detail::check_time(budget);
    Seconds count = 0;
    for (const auto& s : pieces_) {
      if (s.duration <= budget)
        count += s.end - s.begin;
      else if (s.decreases)
        count += std::max<Seconds>(0, s.end - s.begin - (s.duration - budget));
    }
    return count;
  }
  double probability_within(Seconds budget) const {
    return static_cast<double>(within(budget)) / static_cast<double>(starts());
  }
  Seconds reachable() const { return within(last_second); }

  // Conditional on reaching this destination. No arbitrary upper penalty is imputed to a stranded departure.
  std::optional<double> mean_duration() const {
    long double sum = 0;
    Seconds n = 0;
    for (const auto& s : pieces_) {
      if (s.duration == never) continue;
      const Seconds count = s.end - s.begin;
      sum += count * (static_cast<long double>(s.duration) - (s.decreases ? (count - 1) * 0.5L : 0.0L));
      n += count;
    }
    if (n == 0) return std::nullopt;
    return static_cast<double>(sum / n);
  }

  // The smallest whole-second duration whose CDF reaches p, including unreachable starts unless conditional is true.
  Seconds quantile(double p, bool conditional = false) const {
    if (!(p > 0 && p <= 1)) throw std::invalid_argument("a journey quantile requires 0 < p <= 1");
    const Seconds n = conditional ? reachable() : starts();
    if (!n) return never;
    Seconds lo = 0, hi = never;
    while (lo < hi) {
      const Seconds mid = lo + (hi - lo) / 2;
      if (static_cast<double>(within(mid)) / static_cast<double>(n) >= p)
        hi = mid;
      else
        lo = mid + 1;
    }
    return lo;
  }
};

// A first boarding can change feasibility only after its departure minus the shortest initial walk. Until then,
// all non-walking alternatives have the same absolute arrival times. Each destination shares the same searches.
inline std::vector<Profile> profiles(const Timetable& table, Index from, const std::vector<Index>& destinations,
                                     Seconds begin, Seconds end, Rules rules = {}) {
  if (begin < 0 || begin >= end || end > last_second + 1 || destinations.empty())
    throw std::invalid_argument("profiles needs destinations and a nonempty half-open time window");
  for (Index p : destinations)
    table.check_stop(p);
  const auto walking = table.arrivals(from, 0, {0, rules.step_free});
  std::vector<Seconds> events{begin, end};
  if (rules.max_boardings) {
    for (const auto& trip : table.trips()) {
      if (rules.step_free && !trip.step_free) continue;
      for (Index i = 0; i + 1 < trip.calls.size(); ++i) {
        const auto& c = trip.calls[i];
        if (!c.pickup || (rules.step_free && !c.step_free)) continue;
        const Seconds lost = c.departure - walking[c.stop] + 1;
        if (begin < lost && lost < end) events.push_back(lost);
      }
    }
  }
  std::sort(events.begin(), events.end());
  events.erase(std::unique(events.begin(), events.end()), events.end());
  std::vector<Profile> result(destinations.size(), Profile{});
  for (Index i = 1; i < events.size(); ++i) {
    const Seconds a = events[i - 1], b = events[i];
    const auto ride = table.arrivals(from, a, rules, true);
    for (Index j = 0; j < destinations.size(); ++j) {
      const Index p = destinations[j];
      if (ride[p] == never) {
        const Seconds split = std::clamp(last_second - walking[p] + 1, a, b);
        result[j].append(a, split, walking[p], false);
        result[j].append(split, b, never, false);
      } else {
        const Seconds split = std::clamp(ride[p] - walking[p], a, b);
        result[j].append(a, split, walking[p], false);
        result[j].append(split, b, ride[p] - split, true);
      }
    }
  }
  return result;
}

} // namespace urban::journeys
