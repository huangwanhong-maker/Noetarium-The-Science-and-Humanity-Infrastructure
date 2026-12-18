// Transfer margins, timestamp sensitivity and bounded departure holding.
#pragma once

#include <urban/reliability/queue.hpp>

namespace urban::reliability {
struct Interval {
  double low, high;
};
struct Window {
  Interval time;
  bool required = true; // false allows that departure to be cancelled
};
struct Opportunity {
  bool possible, certain; // at least one connection before or at end
  double least, greatest; // infimum and supremum of elapsed wait, censored at end
};

namespace detail {
inline void validate(Interval x) {
  require(nonnegative(x.low) && x.low <= x.high && std::isfinite(x.high), "reliability: invalid time interval");
}
} // namespace detail

// A single ready time shared across departures. Clocks are independently
// variable over closed intervals. No seat constraint applies to this bound.
inline Opportunity opportunity(Interval ready, std::span<const Window> service, double end) {
  detail::validate(ready);
  detail::require(std::isfinite(end) && end >= ready.high, "reliability: invalid cutoff");
  Opportunity result{false, false, end - ready.high, 0};
  std::vector<Interval> forced;
  for (auto [time, required] : service) {
    detail::validate(time);
    if (time.high >= ready.low && time.low <= end) {
      result.possible = true;
      result.least = std::min(result.least, std::max(0., time.low - ready.high));
    }
    if (required && time.high <= end && time.low >= ready.low) {
      forced.push_back(time);
      if (time.low >= ready.high) result.certain = true;
    }
  }
  std::sort(forced.begin(), forced.end(), [](auto x, auto y) { return x.low > y.low; });
  // Worst case at readiness r: skip every departure whose lower clock
  // endpoint is before r. The remaining minimum upper endpoint minus r
  // decreases until another departure can be skipped just after its low.
  double next = end;
  for (std::size_t i = 0; i < forced.size(); ++i) {
    auto low = forced[i].low;
    if (low < ready.high && (i == 0 || low != forced[i - 1].low)) result.greatest = std::max(result.greatest, next - low);
    next = std::min(next, forced[i].high);
  }
  result.greatest = std::max(result.greatest, next - ready.low);
  return result;
}

struct Feeder {
  double scheduled, observed, walk, people; // arriving vehicle at this interchange
  int group;
};
struct Outbound {
  int run;
  double scheduled;
  std::optional<double> observed; // cancelled if absent
  double seats;
};
struct Intent {
  int target; // first scheduled departure, ties by run, including cancellations
  bool operating, met;
  Opportunity target_range, any_range;
};
struct Policy {
  double cap, spacing; // maximum added departure delay and protected spacing
};
struct Replay {
  Queue queue;
  double vehicle_seconds;
  std::size_t delayed;
};
class Interchange {
  struct Transfer {
    double arrived, ready, walk;
    std::optional<int> target;
  };
  std::vector<Transfer> transfers_;
  std::map<int, std::vector<std::size_t>> by_target_;
  std::vector<Vehicle> actual_;
  std::vector<Demand> arrivals_;
  double end_;

public:
  // Only operated feeders generate demand. Local demand and all transfers
  // must be ready by the cutoff. Include the full planning service window.
  Interchange(std::span<const Feeder> feeds, std::span<const Outbound> departures, double end) : end_(end) {
    std::vector<Outbound> schedule(departures.begin(), departures.end());
    detail::require(detail::nonnegative(end), "reliability: invalid cutoff");
    std::set<int> ids;
    for (auto x : schedule) {
      detail::validate(Vehicle{x.run, x.scheduled, x.seats});
      detail::require(ids.insert(x.run).second, "reliability: duplicate run");
      if (x.observed) {
        detail::require(detail::nonnegative(*x.observed), "reliability: invalid observed departure");
        actual_.push_back({x.run, *x.observed, x.seats});
      }
    }
    auto earlier = [](auto x, auto y) { return x.time < y.time || (x.time == y.time && x.run < y.run); };
    std::sort(actual_.begin(), actual_.end(), earlier);
    std::sort(schedule.begin(), schedule.end(), [](const Outbound& x, const Outbound& y) {
      return x.scheduled < y.scheduled || (x.scheduled == y.scheduled && x.run < y.run);
    });
    for (auto x : feeds) {
      detail::require(detail::nonnegative(x.scheduled) && detail::nonnegative(x.observed) && detail::nonnegative(x.walk) &&
                          detail::nonnegative(x.people) && x.people > 0 && x.group >= 0,
                      "reliability: invalid feeder");
      auto ready = detail::checked(static_cast<long double>(x.observed) + x.walk);
      detail::require(ready <= end, "reliability: feeder beyond cutoff");
      auto planned = detail::checked(static_cast<long double>(x.scheduled) + x.walk);
      auto it =
          std::lower_bound(schedule.begin(), schedule.end(), planned, [](auto& v, double t) { return v.scheduled < t; });
      std::optional<int> target;
      if (it != schedule.end() && it->scheduled <= end) {
        target = it->run;
        by_target_[it->run].push_back(transfers_.size());
      }
      transfers_.push_back({x.observed, ready, x.walk, target});
      arrivals_.push_back({x.group, ready, ready, x.people});
    }
  }
  // The symmetric uncertainty radius applies independently to arrivals
  // and departures. Intersect readiness with [0,end]. A missing intent
  // marks a feeder with no eligible scheduled service in this window.
  std::vector<std::optional<Intent>> diagnose(double radius = 0) const {
    detail::require(detail::nonnegative(radius), "reliability: invalid clock radius");
    auto window = [&](double t) {
      return Interval{std::max(0., t - radius), detail::checked(static_cast<long double>(t) + radius)};
    };
    std::map<int, double> times;
    std::vector<Window> all;
    for (auto v : actual_) {
      times.emplace(v.run, v.time);
      all.push_back({window(v.time)});
    }
    std::vector<std::optional<Intent>> results;
    for (auto x : transfers_) {
      if (!x.target) {
        results.emplace_back();
        continue;
      }
      Interval range = window(x.ready);
      range.high = std::min(end_, range.high);
      range.low = std::max(range.low, x.walk); // no arrival before origin
      auto it = times.find(*x.target);
      bool operating = it != times.end();
      bool met = operating && x.ready <= it->second && it->second <= end_;
      std::vector<Window> target;
      if (operating) target.push_back({window(it->second)});
      results.emplace_back(
          Intent{*x.target, operating, met, opportunity(range, target, end_), opportunity(range, all, end_)});
    }
    return results;
  }

  // At release, only inspect intended cohorts already arrived and still
  // walking. Hold once for those able to reach the train within the cap.
  // Carry the protected part of observed headways through subsequent runs.
  Replay replay(std::span<const Demand> local, Policy policy) const {
    detail::require(detail::nonnegative(policy.cap) && detail::nonnegative(policy.spacing), "reliability: invalid policy");
    auto people = arrivals_;
    people.insert(people.end(), local.begin(), local.end());
    auto departures = actual_;
    long double seconds = 0;
    std::size_t delayed = 0;
    for (std::size_t i = 0; i < departures.size(); ++i) {
      auto& v = departures[i];
      double release = v.time;
      if (i) {
        const double gap = std::min(policy.spacing, v.time - actual_[i - 1].time);
        const double prior = departures[i - 1].time;
        if (prior > actual_[i - 1].time)
          release = std::max(release, std::min(detail::checked(static_cast<long double>(v.time) + policy.cap),
                                               detail::checked(static_cast<long double>(prior) + gap)));
      }
      if (auto it = by_target_.find(v.run); it != by_target_.end()) {
        for (auto index : it->second) {
          const auto& x = transfers_[index];
          if (x.arrived <= release && x.ready > release &&
              static_cast<long double>(x.ready) - actual_[i].time <= policy.cap)
            v.time = std::max(v.time, x.ready);
        }
      }
      v.time = std::max(v.time, release);
      seconds += v.time - actual_[i].time;
      delayed += v.time > actual_[i].time;
    }
    return {board(people, departures, end_), detail::checked(seconds), delayed};
  }
};
} // namespace urban::reliability
