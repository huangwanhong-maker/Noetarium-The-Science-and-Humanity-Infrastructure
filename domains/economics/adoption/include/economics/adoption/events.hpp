// Event-time aggregation with explicit composition and support diagnostics.
#pragma once
#include "group_time.hpp"

namespace economics::adoption {

struct Window {
  int first = -2, last = 0;  // event time zero is adoption minus anticipation
  bool fixed = true;         // same cohorts and within-cohort comparison pool throughout
  std::vector<int> groups{}; // empty requests every observed cohort
};

struct Event {
  int time = 0;
  std::vector<Cell> cells;
  Series shares; // treated-population shares
  Estimate effect;
};

enum class Reason { missing_period, no_controls };
struct Omission {
  int group, time; // nominal cohort and requested event time
  Reason reason;
};
struct Study {
  Window window;
  Design design;
  std::vector<Cluster> clusters; // in unit order
  std::vector<Event> events;     // ascending event time, -1 omitted
  std::vector<Omission> omitted; // support exclusions only
};

namespace detail {
inline void aggregate(Event& e, std::size_t n) {
  if (e.cells.empty()) throw std::domain_error("adoption: no comparison for event " + std::to_string(e.time));
  long double mass = 0, estimate = 0;
  for (const auto& c : e.cells) {
    mass += c.support.treated_mass;
    estimate += static_cast<long double>(c.support.treated_mass) * c.effect.value;
  }
  e.effect.value = number(estimate / mass);
  e.effect.score.assign(n, 0);
  for (const auto& c : e.cells) {
    double share = number(c.support.treated_mass / mass);
    e.shares.push_back(share);
    for (std::size_t i = 0; i < n; ++i) {
      // Cohort masses are estimated from sampled units too.
      double composition = c.treated_weights[i] * (c.effect.value - e.effect.value);
      e.effect.score[i] = number(e.effect.score[i] + share * (c.effect.score[i] + composition));
    }
  }
}

inline Event event_at(const Panel& p, int n, const std::set<int>& all, int e, const Window& window, Design design,
                      std::vector<Omission>& omitted) {
  Event event;
  event.time = e;
  for (int g : all) {
    int onset = g - design.anticipation;
    auto first = static_cast<std::int64_t>(onset) + (window.fixed ? window.first : e);
    auto last = static_cast<std::int64_t>(onset) + (window.fixed ? window.last : e);
    if (first < 0 || last >= n) {
      omitted.push_back({g, e, Reason::missing_period});
      continue;
    }
    int through = std::max(onset - 1, static_cast<int>(last));
    if (std::none_of(p.begin(), p.end(), [&](const auto& u) { return detail::donor(u, g, through, design); })) {
      omitted.push_back({g, e, Reason::no_controls});
      continue;
    }
    // A rank, convergence or overlap failure remains visible to the caller.
    event.cells.push_back(detail::fit(p, g, onset + e, through, design));
  }
  detail::aggregate(event, p.size());
  return event;
}
} // namespace detail

inline Study event_study(const Panel& p, Window window = {}, Design design = {}) {
  int n = detail::validate(p, design);
  detail::require(window.first <= 0 && window.first >= 1 - n && window.last >= 0 && window.last < n - 1,
                  "invalid event window");
  Study out;
  out.window = window;
  out.design = design;
  std::set<int> all;
  for (const auto& u : p) {
    out.clusters.push_back(u.cluster);
    if (u.first) all.insert(*u.first);
  }
  if (!window.groups.empty()) {
    std::set<int> selected;
    for (int g : window.groups)
      detail::require(all.contains(g) && selected.insert(g).second, "missing or duplicate requested cohort");
    all = std::move(selected);
  }
  detail::require(!all.empty(), "no adopting cohort");
  for (int e = window.first; e <= window.last; ++e) {
    if (e == -1) continue;
    out.events.push_back(detail::event_at(p, n, all, e, window, design, out.omitted));
  }
  return out;
}

// Fixed linear contrast in chronological event order. The reference -1
// contributes no coordinate. Coefficients may be signed and need not sum to one.
inline Estimate contrast(const Study& study, std::span<const double> coefficients) {
  detail::require(!coefficients.empty() && coefficients.size() == study.events.size(), "one coefficient per event");
  detail::finite(coefficients);
  Estimate r;
  r.score.assign(study.clusters.size(), 0);
  for (std::size_t j = 0; j < coefficients.size(); ++j) {
    const auto& e = study.events[j].effect;
    detail::require(e.score.size() == r.score.size(), "invalid event score length");
    r.value = detail::number(r.value + coefficients[j] * e.value);
    for (std::size_t i = 0; i < r.score.size(); ++i)
      r.score[i] = detail::number(r.score[i] + coefficients[j] * e.score[i]);
  }
  return r;
}
struct EventChange {
  Estimate change, exit, controls, continuing, entry;
  std::vector<int> departing, common, entering;
  std::vector<Omission> omitted;
};

// Decompose the difference between two available-cohort event estimates.
// Remove departing cohorts, update the comparison pool at the earlier
// date, compare common cohorts using these same donors, then add entrants.
inline EventChange rollout_change(const Panel& p, int from, int to, Design design = {}) {
  int n = detail::validate(p, design);
  detail::require(from < to && from >= 1 - n && to < n - 1 && from != -1 && to != -1, "invalid change dates");
  EventChange out;
  std::set<int> all;
  for (const auto& u : p)
    if (u.first) all.insert(*u.first);
  Window rolling{0, 0, false};
  auto start = detail::event_at(p, n, all, from, rolling, design, out.omitted);
  auto finish = detail::event_at(p, n, all, to, rolling, design, out.omitted);
  Event earlier, later, frozen;
  for (const auto& a : start.cells) {
    auto b = std::find_if(finish.cells.begin(), finish.cells.end(), [&](const Cell& c) { return c.group == a.group; });
    if (b == finish.cells.end()) {
      out.departing.push_back(a.group);
      continue;
    }
    out.common.push_back(a.group);
    earlier.cells.push_back(a);
    later.cells.push_back(*b);
    frozen.cells.push_back(detail::fit(p, a.group, a.period, b->donor_through, design));
  }
  if (out.common.empty()) throw std::domain_error("adoption: no common cohort for change");
  for (const auto& b : finish.cells)
    if (!std::binary_search(out.common.begin(), out.common.end(), b.group)) out.entering.push_back(b.group);
  for (auto* e : {&earlier, &later, &frozen})
    detail::aggregate(*e, p.size());
  auto difference = [](const Event& a, const Event& b) {
    Estimate r = a.effect;
    r.value = detail::number(r.value - b.effect.value);
    for (std::size_t i = 0; i < r.score.size(); ++i)
      r.score[i] = detail::number(r.score[i] - b.effect.score[i]);
    return r;
  };
  out.change = difference(finish, start);
  out.exit = difference(earlier, start);
  out.controls = difference(frozen, earlier);
  out.continuing = difference(later, frozen);
  out.entry = difference(finish, later);
  return out;
}
} // namespace economics::adoption
