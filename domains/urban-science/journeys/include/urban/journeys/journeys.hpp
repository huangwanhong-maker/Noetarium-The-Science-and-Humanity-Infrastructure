// Timetable accessibility with directed pedestrian transfers. See journeys/README.md for the assumptions and proof.
#pragma once

#include <urban/access/access.hpp>
#include <morphe/combinatorics/shortest_paths.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::journeys {

using Seconds = std::int64_t;
using Index = std::size_t;
inline constexpr Seconds last_second = 2'147'483'647; // inclusive planning horizon, measured from service day zero
inline constexpr Seconds never = last_second + 1;     // unreachable in either time direction
inline constexpr Index none = std::numeric_limits<Index>::max();

struct Call {
  Index stop;
  Seconds arrival, departure;
  bool pickup = true, dropoff = true, step_free = false;
};

struct Trip {
  std::vector<Call> calls;
  bool step_free = false;
};

struct Footpath {
  Index from, to;
  Seconds duration;
  bool step_free = false;
};

struct Rules {
  Index max_boardings = 3;
  bool step_free = false;
};

struct Leg {
  Index from, to;
  Seconds departure, arrival;
  Index trip = none, board_call = none, alight_call = none; // none on a walking leg
};

struct Journey {
  Seconds arrival;
  Index boardings;
  std::vector<Leg> legs;
};

namespace detail {
inline void check_time(Seconds t) {
  if (t < 0 || t > last_second) throw std::invalid_argument("journeys requires whole seconds within the planning horizon");
}

inline Seconds clock(double value) { return std::isfinite(value) ? static_cast<Seconds>(value) : never; }

struct Round {
  morphe::combinatorics::ShortestPaths after_walk;
  std::vector<Leg> rides; // indexed by the stop at which the trip was left, before walking
};
} // namespace detail

// Keep the access network's vertex numbers. Rounding each arc up avoids catching a connection too early.
inline std::vector<Footpath> footpaths(const urban::access::Network& network, bool step_free = false) {
  std::vector<Footpath> result;
  for (Index i = 0; i < network.arcs.size(); ++i) {
    for (const auto& arc : network.arcs[i]) {
      if (arc.to >= network.arcs.size() || !(arc.weight >= 0 && arc.weight <= last_second))
        throw std::invalid_argument("journeys needs valid vertices and finite nonnegative walking times");
      result.push_back({i, arc.to, static_cast<Seconds>(std::ceil(arc.weight)), step_free});
    }
  }
  return result;
}

// Every point in the walking graph can be an origin, a destination or a transit stop. The transfer buffer is paid once
// on boarding after a previous ride, in addition to any walking, including when boarding at the same stop.
class Timetable {
  using Graph = morphe::combinatorics::WeightedAdjacency;
  using Paths = morphe::combinatorics::ShortestPaths;
  using Seeds = std::vector<std::pair<Index, double>>;
  std::vector<Trip> trips_;
  std::vector<Seconds> change_;
  Graph forward_[2], reverse_[2]; // unrestricted and step-free

  template <bool reverse> static Seconds orient(Seconds t) { return reverse ? last_second - t : t; }

  template <bool reverse>
  std::vector<Seconds> search(Index source, Seconds start, Rules rules, bool rides_only,
                              std::vector<detail::Round>* trace = nullptr) const {
    check_stop(source);
    detail::check_time(start);
    const Graph& graph = reverse ? reverse_[rules.step_free] : forward_[rules.step_free];
    const auto close = [&](const Seeds& seeds) { return morphe::combinatorics::dijkstra(graph, seeds, last_second); };
    Paths previous = close({{source, static_cast<double>(orient<reverse>(start))}});
    std::vector<Seconds> best(size(), never), seeds(size());
    const auto collect = [&](const Paths& paths) {
      for (Index p = 0; p < size(); ++p)
        best[p] = std::min(best[p], detail::clock(paths.distance[p]));
    };
    if (!rides_only) collect(previous);
    // A shortest feasible path never needs to board at the same vertex twice. Waiting there suffices.
    const Index rounds = std::min(rules.max_boardings, size());
    std::vector<Leg> rides;
    for (Index k = 1; k <= rounds; ++k) {
      std::fill(seeds.begin(), seeds.end(), never);
      if (trace) rides.assign(size(), Leg{});
      for (Index t = 0; t < trips_.size(); ++t) {
        const Trip& trip = trips_[t];
        if (rules.step_free && !trip.step_free) continue;
        Index boarded = none;
        for (Index pos = 0; pos < trip.calls.size(); ++pos) {
          const Index i = reverse ? trip.calls.size() - 1 - pos : pos;
          const Call& c = trip.calls[i];
          if (rules.step_free && !c.step_free) continue; // passing through stays legal
          const Index p = c.stop;
          if (boarded != none) {
            if (!(reverse ? c.pickup : c.dropoff)) continue;
            const Seconds arr = orient<reverse>(reverse ? c.departure : c.arrival);
            if (arr < seeds[p]) {
              seeds[p] = arr;
              if (trace) {
                const Call& board = trip.calls[boarded];
                rides[p] = {board.stop, p, board.departure, c.arrival, t, boarded, i};
              }
            }
          } else if (reverse ? c.dropoff : c.pickup) {
            const Seconds dep = orient<reverse>(reverse ? c.arrival : c.departure);
            const Seconds slack = (!reverse && k > 1) ? change_[p] : 0;
            if (detail::clock(previous.distance[p]) + slack <= dep) boarded = i;
          }
        }
      }
      Seeds sources;
      for (Index p = 0; p < size(); ++p)
        if (seeds[p] != never) sources.emplace_back(p, static_cast<double>(seeds[p]));
      if (sources.empty()) break;
      if (trace) trace->push_back({std::move(previous), std::move(rides)});
      previous = close(sources);
      collect(previous);
      // In reverse, walking from a boarding stop towards home is uncharged. For the next round (a previous
      // ride), the change time is paid at this boarding stop BEFORE propagating back along transfer paths.
      if constexpr (reverse) {
        if (k < rounds) {
          for (auto& [p, time] : sources)
            time += static_cast<double>(change_[p]);
          previous = close(sources);
        }
      }
    }
    if (trace) trace->push_back({std::move(previous), {}});
    if constexpr (reverse)
      for (auto& t : best)
        if (t != never) t = orient<true>(t);
    return best;
  }

public:
  explicit Timetable(Index stops, std::vector<Trip> trips = {}, const std::vector<Footpath>& paths = {},
                     std::vector<Seconds> minimum_change = {})
      : trips_(std::move(trips)), change_(std::move(minimum_change)) {
    if (stops == 0) throw std::invalid_argument("journeys needs at least one vertex");
    if (change_.empty()) change_.resize(stops);
    if (change_.size() != stops) throw std::invalid_argument("journeys needs one change time per vertex");
    for (Seconds t : change_)
      detail::check_time(t);
    for (const auto& trip : trips_) {
      if (trip.calls.size() < 2) throw std::invalid_argument("a trip needs at least two calls");
      Seconds previous = 0;
      for (const auto& c : trip.calls) {
        check_stop(c.stop);
        if (c.arrival < previous || c.departure < c.arrival || c.departure > last_second)
          throw std::invalid_argument("trip calls must have nondecreasing times within the planning horizon");
        previous = c.departure;
      }
    }
    for (int mode : {0, 1}) {
      forward_[mode].resize(stops);
      reverse_[mode].resize(stops);
      for (const auto& e : paths) {
        check_stop(e.from);
        check_stop(e.to);
        detail::check_time(e.duration);
        if (mode && !e.step_free) continue;
        forward_[mode][e.from].push_back({e.to, static_cast<double>(e.duration)});
        reverse_[mode][e.to].push_back({e.from, static_cast<double>(e.duration)});
      }
    }
  }

  Index size() const { return change_.size(); }
  const std::vector<Trip>& trips() const { return trips_; }
  void check_stop(Index p) const {
    if (p >= size()) throw std::invalid_argument("unknown journey vertex");
  }

  // Earliest arrival at each vertex, including walking and waiting. With rides_only, require at least one boarding.
  std::vector<Seconds> arrivals(Index from, Seconds depart, Rules rules = {}, bool rides_only = false) const {
    return search<false>(from, depart, rules, rides_only);
  }
  // Latest departure at each vertex to reach the destination by the given deadline. Check for never before comparing.
  std::vector<Seconds> latest_departures(Index to, Seconds by, Rules rules = {}) const {
    return search<true>(to, by, rules, false);
  }

  // The nondominated journeys in increasing order of boardings. Walking legs retain every vertex. Gaps are waiting.
  std::vector<Journey> frontier(Index from, Index to, Seconds depart, Rules rules = {}) const {
    check_stop(to);
    std::vector<detail::Round> trace;
    search<false>(from, depart, rules, false, &trace);
    std::vector<Journey> result;
    for (Index k = 0; k < trace.size(); ++k) {
      const Seconds time = detail::clock(trace[k].after_walk.distance[to]);
      if (time == never || (!result.empty() && result.back().arrival <= time)) continue;
      Journey path{time, k, {}};
      Index stop = to;
      for (Index j = k;; --j) {
        const auto& paths = trace[j].after_walk;
        while (paths.parent[stop] != none) {
          const Index p = paths.parent[stop];
          path.legs.push_back({p, stop, detail::clock(paths.distance[p]), detail::clock(paths.distance[stop])});
          stop = p;
        }
        if (!j) break;
        const auto& ride = trace[j - 1].rides[stop];
        path.legs.push_back(ride);
        stop = ride.from;
      }
      std::reverse(path.legs.begin(), path.legs.end());
      result.push_back(std::move(path));
    }
    return result;
  }
};

} // namespace urban::journeys
