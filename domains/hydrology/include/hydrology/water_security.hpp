// Reservoir sizing, operation and shortage records. Volumes in m³ per
// equal time step. See water_security.md for priority and boundary rules.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace hydrology::water_security {

struct Period {
  double inflow_m3;
  double demand_m3;            // requested at the user end
  double environmental_m3 = 0; // priority downstream target
  double evaporation_m3 = 0;   // potential open-water loss
};

struct Reservoir {
  double capacity_m3, initial_m3;
  double reserve_m3 = 0;       // protects water from supply withdrawals
  double leakage_fraction = 0; // fraction of supply withdrawal lost en route
  double withdrawal_limit_m3 = std::numeric_limits<double>::infinity();
};

struct Hedge {
  double trigger_m3 = 0;       // accessible water for full service, zero disables
  double minimum_fraction = 0; // requested fraction at the zero-water limit
};

struct CriticalPeriod {
  double storage_m3, initial_m3;
  std::size_t start, length; // zero-based, can wrap the cycle
};

struct Episode {
  std::size_t begin, end; // half-open observed interval
  double shortage_m3, peak_m3;
  bool left_censored, right_censored;
};

struct Service {
  std::vector<Episode> episodes;
  std::size_t requested_periods = 0, failed_periods = 0;
  std::size_t observed_transitions = 0, recoveries = 0, worst_duration = 0;
  double requested_m3 = 0, total_shortage_m3 = 0, max_shortage_m3 = 0, worst_episode_m3 = 0;
  std::optional<double> reliability, volume_reliability, resilience, mean_failure_m3;
};

struct Step {
  double end_m3, evaporation_m3, environmental_m3, withdrawal_m3, leakage_m3;
  double delivered_m3, shortage_m3, rationed_m3, spill_m3;
};

struct Run {
  std::vector<Step> series;
  Service supply, environment;
  double inflow_m3 = 0, evaporation_m3 = 0, environmental_m3 = 0, spill_m3 = 0;
  double withdrawal_m3 = 0, leakage_m3 = 0, delivered_m3 = 0, rationed_m3 = 0;
  double final_m3 = 0, water_error_m3 = 0; // signed inflow + initial - outputs - final
};

namespace detail {
inline bool valid(double x) { return x >= 0 && std::isfinite(x); }
inline void check(std::span<const Period> record, double leakage) {
  if (record.empty() || !(leakage >= 0 && leakage < 1))
    throw std::invalid_argument("water security: expected periods and leakage in [0,1)");
  for (const auto& p : record)
    if (!valid(p.inflow_m3) || !valid(p.demand_m3) || !valid(p.environmental_m3) || !valid(p.evaporation_m3))
      throw std::invalid_argument("water security: expected finite nonnegative period volumes");
}

inline double output(long double volume) {
  if (!std::isfinite(volume) || std::abs(volume) > std::numeric_limits<double>::max())
    throw std::overflow_error("water security: volume out of range");
  return static_cast<double>(volume);
}

// With nonpositive total deficit, each maximum drawdown spans at most
// one cycle. A second pass captures the critical interval over the seam.
inline std::optional<CriticalPeriod> sequent(std::span<const Period> record, double leakage,
                                             std::optional<double> uniform = {}) {
  const long double efficiency = 1.L - leakage;
  long double debt = 0, initial_debt = 0, maximum = 0, total = 0, scale = 0;
  std::size_t start = 0, length = 0, worst_start = 0, worst_length = 0;
  constexpr long double eps = 8 * std::numeric_limits<double>::epsilon();
  for (int pass = 0; pass < 2; ++pass) {
    for (std::size_t i = 0; i < record.size(); ++i) {
      const auto& p = record[i];
      const long double gross = uniform.value_or(p.demand_m3) / efficiency;
      const long double available = static_cast<long double>(p.inflow_m3) - p.environmental_m3 - p.evaporation_m3;
      long double deficit = gross - available;
      if (std::abs(deficit) <= eps * std::max(gross, std::abs(available))) deficit = 0;
      if (pass == 0) {
        total += deficit;
        scale += std::abs(deficit);
      }
      if (debt == 0) start = i;
      const auto previous = debt;
      debt += deficit;
      if (debt <= eps * previous) {
        debt = 0;
        length = 0;
        continue;
      }
      ++length;
      if (debt > maximum && length <= record.size()) {
        maximum = debt;
        worst_start = start;
        worst_length = length;
      }
    }
    if (pass == 0) {
      if (total > eps * scale) return std::nullopt;
      initial_debt = debt;
    }
  }
  return CriticalPeriod{output(maximum), output(maximum - initial_debt), worst_start, worst_length};
}

template <class Target, class Received> inline Service service(std::size_t n, Target target, Received received) {
  if (n == 0) throw std::invalid_argument("water security: empty service record");
  Service s;
  long double total = 0, unmet = 0;
  bool previous_failed = false, previous_active = false;
  for (std::size_t i = 0; i < n; ++i) {
    const double goal = target(i), actual = received(i);
    if (!valid(goal) || !valid(actual) || actual > goal)
      throw std::invalid_argument("water security: use credited delivery in [0,demand]");
    const double shortage = goal - actual;
    const bool failed = shortage > 64 * std::numeric_limits<double>::epsilon() * goal;
    if (previous_failed && goal > 0) {
      ++s.observed_transitions;
      if (!failed) {
        ++s.recoveries;
        s.episodes.back().right_censored = false;
      }
    }
    if (goal > 0) {
      total += goal;
      ++s.requested_periods;
    }
    if (failed) {
      if (!previous_failed) s.episodes.push_back({i, i, 0, 0, !previous_active, true});
      auto& e = s.episodes.back();
      e.end = i + 1;
      e.shortage_m3 += shortage;
      e.peak_m3 = std::max(e.peak_m3, shortage);
      s.worst_episode_m3 = std::max(s.worst_episode_m3, e.shortage_m3);
      s.worst_duration = std::max(s.worst_duration, e.end - e.begin);
      s.max_shortage_m3 = std::max(s.max_shortage_m3, shortage);
      unmet += shortage;
      ++s.failed_periods;
    }
    previous_active = goal > 0;
    previous_failed = failed;
  }
  s.requested_m3 = output(total);
  s.total_shortage_m3 = output(unmet);
  if (s.requested_periods > 0) {
    s.reliability = 1. - static_cast<double>(s.failed_periods) / s.requested_periods;
    s.volume_reliability = static_cast<double>(1 - unmet / total);
  }
  if (s.observed_transitions > 0) s.resilience = static_cast<double>(s.recoveries) / s.observed_transitions;
  if (s.failed_periods > 0) s.mean_failure_m3 = s.total_shortage_m3 / s.failed_periods;
  return s;
}
} // namespace detail

// Classical active capacity under full delivery, fixed evaporation and
// unlimited withdrawal. Null means recurrent demand exceeds mean supply.
inline std::optional<CriticalPeriod> required_storage(std::span<const Period> record, double leakage_fraction = 0) {
  detail::check(record, leakage_fraction);
  return detail::sequent(record, leakage_fraction);
}

// Largest constant delivered volume per period. Replace the demand column
// while retaining all inflows, required environmental releases and losses.
// Null means even zero delivery cannot meet the environmental and loss terms.
inline std::optional<double> firm_yield(std::span<const Period> record, double capacity_m3, double leakage_fraction = 0) {
  detail::check(record, leakage_fraction);
  if (!detail::valid(capacity_m3)) throw std::invalid_argument("water security: invalid capacity");
  const auto feasible = [&](double target) {
    const auto critical = detail::sequent(record, leakage_fraction, target);
    return critical && critical->storage_m3 <= capacity_m3;
  };
  const auto minimum = detail::sequent(record, leakage_fraction, 0.);
  if (!minimum || minimum->storage_m3 > capacity_m3) return std::nullopt;
  if (minimum->length > 0 && minimum->storage_m3 == capacity_m3) return 0.;
  long double net = 0, least = std::numeric_limits<long double>::infinity();
  for (const auto& p : record) {
    const long double available = static_cast<long double>(p.inflow_m3) - p.environmental_m3 - p.evaporation_m3;
    net += available;
    least = std::min(least, available);
  }
  if (capacity_m3 == 0) return detail::output(least * (1.L - leakage_fraction));
  double low = 0, high = detail::output(std::max(0.L, net * (1.L - leakage_fraction) / record.size()));
  if (feasible(high)) return high;
  // Stop when no representable interior point remains.
  for (;;) {
    const double mid = std::midpoint(low, high);
    if (mid == low || mid == high) break;
    if (feasible(mid))
      low = mid;
    else
      high = mid;
  }
  return low;
}

// Score observed or simulated deliveries. Periods with no target interrupt
// the service record and cannot supply evidence of a recovery.
inline Service assess(std::span<const double> demand, std::span<const double> credited) {
  if (demand.size() != credited.size()) throw std::invalid_argument("water security: mismatched service records");
  return detail::service(demand.size(), [&](auto i) { return demand[i]; }, [&](auto i) { return credited[i]; });
}

// Period order: mix inflow, evaporate, meet environmental target, deliver
// subject to reserve, hedging and physical limits, then spill above capacity.
inline Run simulate(const Reservoir& facility, std::span<const Period> record, Hedge rule = {}) {
  detail::check(record, facility.leakage_fraction);
  if (!detail::valid(facility.capacity_m3) || !detail::valid(facility.initial_m3) || !detail::valid(facility.reserve_m3) ||
      facility.initial_m3 > facility.capacity_m3 || facility.reserve_m3 > facility.capacity_m3 ||
      !(facility.withdrawal_limit_m3 >= 0) || !detail::valid(rule.trigger_m3) ||
      !(rule.minimum_fraction >= 0 && rule.minimum_fraction <= 1))
    throw std::invalid_argument("water security: invalid reservoir or hedge");
  Run out;
  out.series.reserve(record.size());
  const double efficiency = 1 - facility.leakage_fraction;
  long double storage = facility.initial_m3;
  long double balance = facility.initial_m3;
  for (const auto& p : record) {
    storage += p.inflow_m3;
    const double evaporation = detail::output(std::min<long double>(storage, p.evaporation_m3));
    storage = std::max(0.L, storage - evaporation);
    const double environment = detail::output(std::min<long double>(storage, p.environmental_m3));
    storage = std::max(0.L, storage - environment);
    const long double usable = std::max(0.L, storage - facility.reserve_m3);
    const long double limit = std::min<long double>(usable, facility.withdrawal_limit_m3);
    const double fraction = usable >= rule.trigger_m3
                                ? 1
                                : std::lerp(rule.minimum_fraction, 1., static_cast<double>(usable / rule.trigger_m3));
    const double unhedged = detail::output(std::min<long double>(p.demand_m3, limit * efficiency));
    const double requested = p.demand_m3 * fraction;
    const double delivered = std::min(unhedged, requested);
    const double withdrawal = detail::output(std::min(limit, static_cast<long double>(delivered) / efficiency));
    const double lost = withdrawal - delivered;
    const double rationed = unhedged - delivered; // additional curtailment due to hedging
    storage = std::max(0.L, storage - withdrawal);
    const double spill = detail::output(std::max(0.L, storage - facility.capacity_m3));
    storage = std::min<long double>(storage, facility.capacity_m3);
    out.series.push_back({double(storage), evaporation, environment, withdrawal, lost, delivered, p.demand_m3 - delivered,
                          rationed, spill});
    out.inflow_m3 += p.inflow_m3;
    out.evaporation_m3 += evaporation;
    out.environmental_m3 += environment;
    out.withdrawal_m3 += withdrawal;
    out.delivered_m3 += delivered;
    out.leakage_m3 += lost;
    out.spill_m3 += spill;
    out.rationed_m3 += rationed;
    balance += static_cast<long double>(p.inflow_m3) - evaporation - environment - delivered - lost - spill;
  }
  out.final_m3 = double(storage);
  out.water_error_m3 = detail::output(balance - storage);
  out.supply = detail::service(
      record.size(), [&](auto i) { return record[i].demand_m3; }, [&](auto i) { return out.series[i].delivered_m3; });
  out.environment = detail::service(
      record.size(), [&](auto i) { return record[i].environmental_m3; },
      [&](auto i) { return out.series[i].environmental_m3; });
  if (!std::isfinite(out.inflow_m3) || !std::isfinite(out.spill_m3) || !std::isfinite(out.withdrawal_m3))
    throw std::overflow_error("water security: totals out of range");
  return out;
}
} // namespace hydrology::water_security
