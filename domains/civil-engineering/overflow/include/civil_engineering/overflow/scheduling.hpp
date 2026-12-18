// Continuous-volume offline bound with finite inlet, varying pump,
// nonempty initial tank and optional terminal storage constraint.
#pragma once

#include "balance.hpp"
#include <iterator>
#include <map>
#include <utility>

namespace civil_engineering::overflow {

struct Optimum {
  Run run; // physically mixed replay of the schedule
  double objective;
};

// Maximize sum_i reward[i] * admitted_m3[i]. A unit arriving in block
// i can be served by its pump or a later pump, subject to available
// storage across each intervening boundary. Retrospective priorities
// assign capacity, not physical parcels of effluent.
inline Optimum optimize(Facility f, const Event& event, const std::vector<double>& reward,
                        std::optional<double> terminal_m3 = {}) {
  using detail::Real;
  detail::validate(f, event);
  if (reward.size() != event.size()) throw std::invalid_argument("overflow: expected one unit value per block");
  const double end = terminal_m3.value_or(f.capacity_m3);
  detail::positive(end);
  if (end > f.capacity_m3) throw std::invalid_argument("overflow: terminal limit exceeds capacity");
  std::vector<Real> x(event.size());
  std::map<std::pair<double, std::size_t>, Real> pending;
  Real prior = f.initial.m3, awaiting = 0;
  const auto remove = [&](Real budget, bool accept) {
    while (budget > 0 && !pending.empty()) {
      auto it = accept ? std::prev(pending.end()) : pending.begin();
      const auto v = std::min(budget, it->second);
      if (accept) x[it->first.second] += v;
      it->second -= v;
      budget -= v;
      awaiting -= v;
      if (!it->second) pending.erase(it);
    }
    if (pending.empty()) awaiting = 0;
  };
  for (std::size_t i = 0; i < event.size(); ++i) {
    const auto& b = event[i];
    const detail::Parcel p(f, b);
    if (!std::isfinite(reward[i])) throw std::invalid_argument("overflow: nonfinite unit value");
    // Never reject water already in the tank. Its units can be assigned
    // to the earliest service slots without sacrificing a feasible plan.
    const Real reserved = std::min(prior, p.pump);
    prior -= reserved;
    const Real capacity = (i + 1 == event.size() ? end : f.capacity_m3);
    if (prior > capacity + 8.L * std::numeric_limits<double>::epsilon() * f.initial.m3)
      throw std::domain_error("overflow: pump cannot drain initial storage by deadline");
    const Real space = std::max(0.L, capacity - prior), service = p.pump - reserved;
    // No part of the current inflow beyond service + space could
    // survive even if all earlier optional admissions were rejected.
    // Truncate *before* insertion to avoid subtracting nearly equal
    // flood volumes when the tank is tiny relative to the pulse.
    const Real candidate = std::min(p.limit, space + service);
    if (candidate > 0 && reward[i] >= 0) {
      pending.emplace(std::pair{reward[i], i}, candidate);
      awaiting += candidate;
    }
    remove(service, true);
    // At the deadline take the best remaining volumes directly. This
    // also handles a tiny terminal allowance after a nearly full tank.
    if (i + 1 == event.size())
      remove(space, true);
    else if (space > 0)
      remove(awaiting - space, false);
    else {
      pending.clear();
      awaiting = 0;
    }
  }
  auto run = detail::run(f, event, [&](auto i, auto, auto, const auto&) { return x[i]; });
  Real total = 0;
  for (std::size_t i = 0; i < event.size(); ++i)
    total += Real(reward[i]) * run.steps[i].admitted.m3;
  return {std::move(run), detail::number(total)};
}

inline Run ideal_capture(Facility f, const Event& event, std::optional<double> terminal_m3 = {}) {
  std::vector<double> reward;
  for (const auto& b : event)
    reward.push_back(b.concentration_mg_l);
  return optimize(f, event, reward, terminal_m3).run;
}

} // namespace civil_engineering::overflow
