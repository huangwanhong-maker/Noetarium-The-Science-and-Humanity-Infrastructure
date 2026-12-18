// Reuse the same cohorts and session capacities across complete disruption scenarios. A scenario can close
// an entire service by omitting all its eligibility edges. Each selection can adapt its travel route.
#pragma once

#include <urban/journeys/appointments.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::journeys {

struct Scenario {
  double probability;
  std::vector<Option> options;
};

struct Outcome {
  Count retained = 0; // feasible bookings of the reference plan
  std::vector<Count> retained_by_cohort;
  Allocation rebooked; // complete reallocation under this scenario
};

struct Resilience {
  std::vector<Outcome> outcomes;
  std::vector<Option> common_options;
  Allocation guaranteed; // the same bookings must work in every scenario
  Count worst_retained = 0, worst_rebooked = 0;
  double expected_retained = 0, expected_rebooked = 0;
};

inline Resilience stress_test(const std::vector<Cohort>& cohorts, const std::vector<Slot>& slots,
                              const std::vector<Scenario>& scenarios, Priority priority, Index reference = 0) {
  if (reference >= scenarios.size()) throw std::invalid_argument("unknown reference scenario");
  long double mass = 0;
  for (const auto& s : scenarios) {
    if (!(s.probability > 0 && s.probability <= 1))
      throw std::invalid_argument("each scenario needs positive probability");
    mass += s.probability;
  }
  if (std::abs(mass - 1) > 1e-12L) throw std::invalid_argument("scenario probabilities must sum to one");

  Resilience result;
  result.outcomes.resize(scenarios.size());
  for (Index i = 0; i < scenarios.size(); ++i)
    result.outcomes[i].rebooked = allocate(cohorts, slots, scenarios[i].options, priority);

  using Key = std::pair<Index, Index>;
  std::map<Key, Option> common;
  for (const auto& e : scenarios[reference].options)
    common.emplace(Key{e.cohort, e.slot}, e);
  const auto& nominal = result.outcomes[reference].rebooked;
  result.worst_retained = result.worst_rebooked = nominal.served;
  long double retained = 0, rebooked = 0;
  for (Index i = 0; i < scenarios.size(); ++i) {
    auto& out = result.outcomes[i];
    std::map<Key, Option> feasible;
    for (const auto& e : scenarios[i].options)
      feasible.emplace(Key{e.cohort, e.slot}, e);
    out.retained_by_cohort.resize(cohorts.size());
    for (const auto& booking : nominal.bookings) {
      const auto& e = scenarios[reference].options[booking.option];
      if (feasible.contains({e.cohort, e.slot})) {
        out.retained += booking.people;
        out.retained_by_cohort[e.cohort] += booking.people;
      }
    }
    result.worst_retained = std::min(result.worst_retained, out.retained);
    result.worst_rebooked = std::min(result.worst_rebooked, out.rebooked.served);
    retained += static_cast<long double>(scenarios[i].probability) * out.retained;
    rebooked += static_cast<long double>(scenarios[i].probability) * out.rebooked.served;

    // Intersect feasible pairs. Reserve enough time on EACH side for all scenarios. The two extremes
    // need not occur in one scenario, so the resulting time cost is a conservative envelope.
    for (auto it = common.begin(); it != common.end();) {
      const auto found = feasible.find(it->first);
      if (found == feasible.end()) {
        it = common.erase(it);
      } else {
        it->second.leave = std::min(it->second.leave, found->second.leave);
        it->second.back = std::max(it->second.back, found->second.back);
        ++it;
      }
    }
  }
  result.expected_retained = static_cast<double>(retained / mass);
  result.expected_rebooked = static_cast<double>(rebooked / mass);
  for (const auto& edge : common)
    result.common_options.push_back(edge.second);
  result.guaranteed = allocate(cohorts, slots, result.common_options, priority);
  return result;
}

} // namespace urban::journeys
