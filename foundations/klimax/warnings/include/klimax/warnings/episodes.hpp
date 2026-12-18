// Episode policies, prospective matching, and calibration on whole runs.
#pragma once
#include <klimax/warnings/online.hpp>

namespace klimax::warnings {

struct Rule {
  Real on, off; // strict trigger, inclusive reset
  size_t persistence = 1;
  size_t refractory = 0; // complete samples skipped after an issue
};

// Consecutive calls represent equally spaced opportunities. Missing
// readings break persistence but do not certify a return to normal.
class Gate {
  Rule rule_;
  size_t streak_ = 0, remaining_ = 0;
  bool latched_ = false;

public:
  explicit Gate(Rule rule) : rule_(rule) {
    detail::require(std::isfinite(rule.on) && std::isfinite(rule.off) && rule.off <= rule.on && rule.persistence > 0,
                    "warnings: invalid alert rule");
  }
  bool push(std::optional<Real> value) {
    if (value) detail::require(std::isfinite(*value), "warnings: nonfinite score");
    const bool cooling = remaining_ != 0;
    if (cooling) --remaining_;
    if (value && *value <= rule_.off) latched_ = false;
    if (cooling || latched_ || !value || *value <= rule_.on) {
      streak_ = 0;
      return false;
    }
    if (++streak_ < rule_.persistence) return false;
    remaining_ = rule_.refractory;
    streak_ = 0;
    latched_ = true;
    return true;
  }
};

struct Calibration {
  size_t runs;
  std::optional<Real> threshold; // empty means no finite cutoff
  Real bound;                    // for one exchangeable new run, ties conservative
};

// One scalar per *complete* independent or exchangeable control run.
// Use, for example, the maximum score over every monitored time/channel.
inline Calibration calibrate(std::span<const Real> maxima, Real level) {
  detail::require(maxima.size() && level > 0 && level < 1, "warnings: need controls and level in (0,1)");
  Row sorted(maxima.begin(), maxima.end());
  for (auto m : sorted)
    detail::require(std::isfinite(m), "warnings: invalid control maximum");
  std::sort(sorted.begin(), sorted.end());
  const auto n = sorted.size();
  size_t tail = std::min(n, size_t(std::floor((Real(n) + 1) * level)));
  if (tail && Real(tail) / (Real(n) + 1) > level) --tail;
  if (!tail) return {n, std::nullopt, 0};
  return {n, sorted[n - tail], Real(tail) / (Real(n) + 1)};
}

using Times = std::vector<size_t>;
struct Lead {
  size_t minimum, maximum;
};
struct Match {
  size_t issue, event;
  size_t lead() const { return event - issue; }
};
struct Audit {
  std::vector<Match> hits;
  Times missed, redundant, false_alerts, censored, partial_events;
  std::optional<Real> sensitivity() const {
    const auto n = hits.size() + missed.size();
    if (!n) return std::nullopt;
    return Real(hits.size()) / n;
  }
  std::optional<Real> precision() const {
    const auto n = hits.size() + redundant.size() + false_alerts.size();
    if (!n) return std::nullopt;
    return Real(hits.size()) / n;
  }
};

// Earliest eligible issue matched to the earliest eligible event.
// For a common lead window this maximizes the number of distinct hits.
// Follow-up is inclusive and event ascertainment is assumed complete.
inline Audit audit(std::span<const size_t> issues, std::span<const size_t> events, size_t begin, size_t through,
                   Lead lead) {
  detail::require(begin <= through && lead.minimum > 0 && lead.minimum <= lead.maximum,
                  "warnings: invalid lead or exposure");
  for (auto series : {issues, events}) {
    for (size_t i = 0; i < series.size(); ++i)
      detail::require(series[i] >= begin && series[i] <= through && (!i || series[i] > series[i - 1]),
                      "warnings: times must be strictly increasing within observation");
  }
  Audit out;
  for (size_t t : events)
    if (t - begin < lead.maximum) out.partial_events.push_back(t);
  size_t j = 0;
  for (auto t : issues) {
    while (j < events.size() && (events[j] <= t || events[j] - t < lead.minimum)) {
      out.missed.push_back(events[j++]);
    }
    if (j < events.size() && events[j] - t <= lead.maximum) {
      out.hits.push_back({t, events[j++]});
    } else {
      // Determine whether a previous match has already used an eligible
      // event, even if multiple earlier matches are still in range.
      auto it = std::lower_bound(out.hits.begin(), out.hits.end(), t, [&](Match h, size_t issue) {
        return h.event <= issue || h.event - issue < lead.minimum;
      });
      if (it != out.hits.end() && it->event - t <= lead.maximum)
        out.redundant.push_back(t);
      else if (through - t < lead.maximum)
        out.censored.push_back(t);
      else
        out.false_alerts.push_back(t);
    }
  }
  for (; j < events.size(); ++j)
    out.missed.push_back(events[j]);
  return out;
}

} // namespace klimax::warnings
