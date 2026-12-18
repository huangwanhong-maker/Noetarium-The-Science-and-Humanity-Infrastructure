// Consequence-based repair scheduling and criticality for correlated outages.
#pragma once
#include <urban_risk_management/water/service.hpp>
#include <risk_management/criticality/criticality.hpp>

namespace urban_risk_management::water {
namespace rc = risk_management::criticality;
enum class Goal { volume, equivalent_hours, below_hours, weighted_volume };

inline double loss(const Impact& b, Goal goal) {
  switch (goal) {
  case Goal::volume:
    return b.deficit_m3;
  case Goal::equivalent_hours:
    return b.equivalent_person_h;
  case Goal::below_hours:
    return b.below_person_h;
  case Goal::weighted_volume:
    return b.weighted_deficit_m3;
  }
  throw std::invalid_argument("urban water: unknown goal");
}

struct Repair {
  std::string link;
  Seconds duration_s;
  std::vector<std::string> after{};
  Seconds available_s = 0;
};
struct Assignment {
  std::string link;
  std::size_t crew;
  Seconds start_s, completed_s;
};
struct Recovery {
  std::vector<Assignment> work;
  Seconds finished_s = 0;
  std::size_t unfinished = 0; // jobs still incomplete at the study horizon
  Trajectory service;
};

namespace detail {
inline Seconds add_time(Seconds a, Seconds b) {
  if (a > std::numeric_limits<Seconds>::max() - b) throw std::overflow_error("urban water: time overflow");
  return a + b;
}

// Check the full precedence graph even if individual risk scenarios only
// activate a subset. A missing predecessor in an event is already intact.
inline std::map<std::string, std::size_t> tasks(const Model& model, const std::vector<Repair>& work) {
  std::map<std::string, std::size_t> index;
  for (const auto& t : work) {
    model.check_link(t.link);
    require(t.duration_s > 0 && t.available_s >= 0, "invalid repair timing");
    require(index.emplace(t.link, index.size()).second, "duplicate repair");
  }
  std::set<std::string> finished;
  while (finished.size() < work.size()) {
    const auto old = finished.size();
    for (const auto& t : work)
      if (std::all_of(t.after.begin(), t.after.end(), [&](const auto& id) { return finished.contains(id); }))
        finished.insert(t.link);
    require(old != finished.size(), "cyclic or unknown prerequisite");
  }
  return index;
}
} // namespace detail

// All listed links fail at time zero. At each event dispatch available
// crews to ready jobs in input order. Jobs are not preempted.
inline Recovery restore(const Model& model, Seconds horizon_s, const std::vector<Repair>& work, std::size_t crews = 1) {
  detail::require(horizon_s > 0 && crews > 0, "need a positive horizon and crew count");
  const auto id = detail::tasks(model, work);
  Recovery result;
  std::vector<Seconds> free(std::min(crews, work.size()));
  std::vector<std::optional<Seconds>> finish(work.size());
  std::vector<Outage> events;
  while (result.work.size() < work.size()) {
    auto worker = std::min_element(free.begin(), free.end());
    // Earliest feasible start for this worker, then priority order.
    std::optional<Seconds> earliest;
    std::size_t choice = 0;
    for (std::size_t k = 0; k < work.size(); ++k) {
      if (finish[k]) continue;
      const auto& job = work[k];
      auto start = std::max(*worker, job.available_s);
      bool ready = true;
      for (const auto& dep : job.after) {
        const auto& end = finish[id.at(dep)];
        if (!end) {
          ready = false;
          break;
        }
        start = std::max(start, *end);
      }
      if (ready && (!earliest || start < *earliest)) {
        earliest = start;
        choice = k;
      }
    }
    if (!earliest) throw std::logic_error("urban water: no feasible task");
    const auto& t = work[choice];
    const Seconds done = detail::add_time(*earliest, t.duration_s);
    *worker = done;
    finish[choice] = done;
    result.work.push_back({t.link, static_cast<std::size_t>(worker - free.begin()), *earliest, done});
    events.push_back({t.link, 0, done});
    if (done > horizon_s) ++result.unfinished;
    result.finished_s = std::max(done, result.finished_s);
  }
  result.service = model.evaluate(horizon_s, events);
  return result;
}

// Exact subset dynamic program over feasible, non-idling, single-crew
// orders. Elapsed time is fixed by the completed set. All jobs must be
// released at zero and hydraulic states must be independent of history.
inline Recovery optimal_order(const Model& model, Seconds horizon_s, const std::vector<Repair>& work,
                              Goal goal = Goal::volume, std::size_t state_budget = 4096) {
  detail::require(horizon_s > 0 && work.size() < std::numeric_limits<std::size_t>::digits,
                  "invalid horizon or subset size");
  const auto id = detail::tasks(model, work);
  const auto bit = [](std::size_t k) { return std::size_t{1} << k; };
  const auto states = bit(work.size()), full = states - 1;
  detail::require(states <= state_budget, "subset state budget exceeded");
  std::vector<std::size_t> needs(work.size());
  for (std::size_t i = 0; i < work.size(); ++i) {
    detail::require(work[i].available_s == 0, "optimal order requires all tasks released at zero");
    for (const auto& dep : work[i].after)
      needs[i] |= bit(id.at(dep));
  }
  std::vector<double> value(states, std::numeric_limits<double>::infinity());
  std::vector<std::size_t> best(states);
  value[full] = 0; // Any post-repair baseline is identical for all orders.
  for (std::size_t mask = full; mask != 0;) {
    --mask;
    Seconds start = 0;
    std::vector<Outage> outages;
    bool feasible = true;
    for (std::size_t i = 0; i < work.size(); ++i) {
      if (mask & bit(i)) {
        if ((needs[i] & mask) != needs[i]) {
          feasible = false;
          break;
        }
        start = detail::add_time(start, work[i].duration_s);
      } else
        outages.push_back({work[i].link});
    }
    if (!feasible) continue;
    // Equal job durations require the same interval calculation here.
    std::map<Seconds, double> cost;
    for (std::size_t i = 0; i < work.size(); ++i) {
      if ((mask & bit(i)) || (needs[i] & mask) != needs[i]) continue;
      const auto end = std::min(horizon_s, detail::add_time(start, work[i].duration_s));
      if (!cost.contains(end)) cost[end] = start < end ? loss(model.evaluate(end, outages, start).burden.total, goal) : 0.;
      const auto candidate = detail::finite(cost.at(end) + value[mask | bit(i)]);
      if (candidate < value[mask]) {
        value[mask] = candidate;
        best[mask] = i;
      }
    }
  }
  std::vector<Repair> ordered;
  for (std::size_t mask = 0; mask != full;) {
    const auto i = best[mask];
    ordered.push_back(work[i]);
    mask |= bit(i);
  }
  return restore(model, horizon_s, ordered);
}

struct Event {
  std::string name;
  double probability;
  std::vector<std::string> failed;
};
struct Risk {
  std::vector<std::string> links; // component order
  std::vector<Burden> scenarios;
  Burden baseline, expected;
  rc::Assessment importance;
  std::size_t unique_states = 0;
};

// Vary initial damage while keeping the joint states of all other links.
// With zero crews every outage persists for the horizon. Positive crews
// follow the fixed input priority list on just the damaged links.
inline Risk assess(const Model& model, Seconds horizon_s, const std::vector<Repair>& components,
                   const std::vector<Event>& events, std::size_t crews = 0, Goal goal = Goal::volume) {
  detail::require(horizon_s > 0 && !components.empty(), "invalid assessment horizon or components");
  const auto id = detail::tasks(model, components);
  std::vector<rc::Scenario> scenarios;
  long double sum = 0;
  for (const auto& e : events) {
    detail::require(detail::nonnegative(e.probability) && e.probability <= 1, "invalid event probability");
    sum += e.probability;
    rc::State state(components.size(), 1);
    for (const auto& link : e.failed) {
      detail::require(id.contains(link) && state[id.at(link)] == 1, "unknown or repeated failure");
      state[id.at(link)] = 0;
    }
    scenarios.push_back({e.name, e.probability, std::move(state)});
  }
  detail::require(std::abs(sum - 1) <= 1e-12, "event probabilities must sum to one");
  for (auto& x : scenarios)
    x.weight /= static_cast<double>(sum);

  std::map<rc::State, Burden> cache;
  const auto solve = [&](const rc::State& state) -> const Burden& {
    if (auto it = cache.find(state); it != cache.end()) return it->second;
    std::vector<Repair> work;
    std::vector<Outage> failures;
    for (std::size_t i = 0; i < components.size(); ++i) {
      if (state[i] != 0) continue;
      auto t = components[i];
      std::erase_if(t.after, [&](const auto& key) { return state[id.at(key)] != 0; });
      failures.push_back({t.link});
      work.push_back(std::move(t));
    }
    auto burden =
        crews ? restore(model, horizon_s, work, crews).service.burden : model.evaluate(horizon_s, failures).burden;
    return cache.emplace(state, std::move(burden)).first->second;
  };

  Risk result;
  for (const auto& t : components)
    result.links.push_back(t.link);
  result.baseline = solve(rc::State(components.size(), 1));
  for (const auto& event : scenarios) {
    result.scenarios.push_back(solve(event.state));
    detail::accumulate(result.expected, result.scenarios.back(), event.weight);
  }
  result.importance =
      rc::assess(components.size(), scenarios, [&](const rc::State& x) { return loss(solve(x).total, goal); });
  result.unique_states = cache.size();
  return result;
}
} // namespace urban_risk_management::water
