#include <calx/verification/check.hpp>
#include <hydrology/water_security.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace hydrology::water_security;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

std::vector<Period> example() {
  std::vector<Period> record;
  for (double q : {24., 34., 68., 95., 60., 28., 11., 6., 8., 14., 14., 26.})
    record.push_back({1000 * q, 20000, 5000, 1000});
  return record;
}

void sizing(Suite& s) {
  const auto record = example();
  const auto critical = required_storage(record, .15).value();
  s.check("cyclic LP storage", critical.storage_m3 - 105235.29411764709, 2e-9, "m³");
  s.require("critical interval crosses end of year", critical.start == 5 && critical.length == 8);
  s.check("cyclic initial volume", critical.initial_m3 - 5529.411764705882, 2e-10);
  const auto operated = simulate({critical.storage_m3, critical.initial_m3, 0, .15}, record);
  s.check("no shortage at design capacity", operated.supply.total_shortage_m3, 1e-10);
  s.check("periodic terminal storage", operated.final_m3 - critical.initial_m3, 1e-9);
  s.check("limiting storage exhausted", operated.series[0].end_m3, 1e-9);
  const auto too_small = simulate({critical.storage_m3 - 1, critical.initial_m3, 0, .15}, record);
  // The crossing interval can affect the next year even if year one looks fine.
  s.check("too-small reservoir loses carryover", too_small.final_m3 - critical.initial_m3 + 1, 2e-9);
  for (const auto [capacity, yield] : std::array<std::array<double, 2>, 5>{{{50000., 12410.},
                                                                            {80000., 17121.42857142857},
                                                                            {100000., 19443.75},
                                                                            {150000., 22383.333333333336},
                                                                            {200000., 22383.333333333336}}}) {
    const auto value = firm_yield(record, capacity, .15).value();
    s.check("cyclic LP yield", value - yield, 1e-8, "m³/period");
    auto fixed = record;
    for (auto& period : fixed)
      period.demand_m3 = value + .01;
    const auto larger = required_storage(fixed, .15);
    s.require("larger yield infeasible", !larger || larger->storage_m3 > capacity);
  }
  const auto simple = std::array{Period{0, 5}, Period{0, 5}, Period{30, 5}, Period{0, 5}};
  const auto wrapped = required_storage(simple).value();
  s.require("two dry periods plus last dry period",
            wrapped.start == 3 && wrapped.length == 3 && wrapped.storage_m3 == 15 && wrapped.initial_m3 == 10);
  s.check("zero-capacity seasonal supply", firm_yield(simple, 0).value(), 0);
  s.check("one-period throughflow", firm_yield(std::array{Period{12, 73, 1, 1}}, 0, .2).value() - 8, 1e-14);
  s.check("no required storage", required_storage(std::array{Period{12, 8, 1, 1}}, .2)->storage_m3, 0);
  s.require("permanent supply deficit", !required_storage(std::array{Period{2, 3}, Period{1, 2}}));
  const auto ecological = std::array{Period{0, 0, 3}, Period{10, 0, 3}};
  s.require("insufficient environmental storage", !firm_yield(ecological, 2));
  s.check("binding environmental interval gives zero yield", firm_yield(ecological, 3).value(), 0);
  s.check("exact mean balance", required_storage(std::array{Period{2, 3}, Period{4, 3}})->storage_m3 - 1, 0);
}

// Exhaustive circular intervals give a separate O(n²) bound on minimum
// capacity and maximum yield. Rotate each record to exercise every seam.
void enumerate(Suite& s) {
  double cap_error = 0, yield_error = 0, replay_error = 0;
  for (std::size_t n = 3; n <= 21; ++n) {
    std::vector<Period> data;
    for (std::size_t i = 0; i < n; ++i)
      data.push_back({double((i * 13 + n * 17) % 21), double(2 + (i * 7) % 5), double((i + 3) % 4), .5});
    data.back().inflow_m3 += 5 * n;
    constexpr double capacity = 18, efficiency = .8;
    double required = 0, net = 0;
    for (auto p : data)
      net += p.inflow_m3 - p.environmental_m3 - p.evaporation_m3;
    double firm = efficiency * net / n;
    for (std::size_t i = 0; i < n; ++i) {
      double available = 0, gross = 0;
      for (std::size_t j = 0; j < n; ++j) {
        const auto& p = data[(i + j) % n];
        available += p.inflow_m3 - p.environmental_m3 - p.evaporation_m3;
        gross += p.demand_m3 / efficiency;
        required = std::max(required, gross - available);
        firm = std::min(firm, efficiency * (capacity + available) / (j + 1));
      }
    }
    for (std::size_t i = 0; i < n; ++i) {
      const auto design = required_storage(data, 1 - efficiency).value();
      cap_error = std::max(cap_error, std::abs(design.storage_m3 - required));
      yield_error = std::max(yield_error, std::abs(firm_yield(data, capacity, 1 - efficiency).value() - firm));
      const auto r = simulate({design.storage_m3, design.initial_m3, 0, 1 - efficiency}, data);
      replay_error = std::max(replay_error, std::abs(design.initial_m3 - r.final_m3) + r.supply.total_shortage_m3);
      std::rotate(data.begin(), data.begin() + 1, data.end());
    }
  }
  s.check("circular-interval capacity and seam invariance", cap_error, 1e-10);
  s.check("circular-interval yield and seam invariance", yield_error, 1e-10);
  s.check("replay from reported periodic initial condition", replay_error, 1e-10);
}

void scoring(Suite& s) {
  const auto service = assess(std::array{5., 5., 5., 5., 0., 5., 5., 5.}, std::array{3., 0., 5., 2., 0., 1., 5., 0.});
  s.require("active periods only", service.requested_periods == 7 && service.failed_periods == 5);
  s.check("period reliability", service.reliability.value() - 2. / 7, 1e-14);
  s.check("volume reliability", service.volume_reliability.value() - 16. / 35, 1e-14);
  s.check("recovery conditional on observed transition", service.resilience.value() - 2. / 3, 1e-14);
  s.check("mean shortfall in failed periods", service.mean_failure_m3.value() - 19. / 5, 1e-14);
  s.require("censored failures retained in severity", service.total_shortage_m3 == 19 && service.worst_episode_m3 == 7 &&
                                                          service.worst_duration == 2 && service.episodes.size() == 4);
  s.require("first episode observed recovery", service.episodes.at(0).left_censored &&
                                                   !service.episodes.at(0).right_censored &&
                                                   service.episodes.at(0).end == 2);
  s.require("no demand separates episodes", service.episodes.at(1).right_censored &&
                                                service.episodes.at(2).left_censored && service.episodes.at(2).begin == 5);
  s.require("last episode has no assumed future recovery",
            service.episodes.at(3).right_censored && service.observed_transitions == 3 && service.recoveries == 2);
  const auto terminal = assess(std::array{5., 5.}, std::array{5., 2.});
  s.require("terminal failure alone gives undefined resilience", !terminal.resilience && terminal.failed_periods == 1);
  const auto none = assess(std::array{0.}, std::array{0.});
  s.require("no service requested", !none.reliability && !none.volume_reliability && !none.resilience);
  const auto ok = assess(std::array{4.}, std::array{4.});
  s.require("no failure leaves conditional statistics undefined",
            ok.reliability == 1 && !ok.resilience && !ok.mean_failure_m3);
}

void operations(Suite& s) {
  const Reservoir limited{10, 10, 3, .2, 5};
  const auto periods = std::array{Period{10, 10, 3, 2}, Period{0, 10, 5, 1}, Period{0, 10, 3, 1}, Period{40, 8, 2, 0}};
  const auto r = simulate(limited, periods);
  s.check("withdrawal limit", r.series[0].withdrawal_m3 - 5, 1e-14);
  s.check("distribution leakage", r.series[0].leakage_m3 - 1, 1e-14);
  s.check("reserve protects ecological drawdown", r.series[1].end_m3 - 3, 1e-14);
  s.check("delivery above reserve", r.series[1].delivered_m3 - .8, 1e-14);
  s.check("environment draws reserve", r.series[2].environmental_m3 - 2, 1e-14);
  s.check("environment unmet volume", r.environment.total_shortage_m3 - 1, 1e-14);
  s.check("environment recovery", r.environment.resilience.value() - 1, 0);
  s.check("spill after withdrawals", r.series[3].spill_m3 - 23, 1e-14);
  s.check("water ledger", r.water_error_m3, 1e-12);
  s.check("withdrawal ledger", r.delivered_m3 + r.leakage_m3 - r.withdrawal_m3, 1e-12);
  const Reservoir plant{80000, 52000, 10000, .15, 28000};
  const auto data = example();
  const auto direct = simulate(plant, data), hedge = simulate(plant, data, {60000, .4});
  s.check("full target above trigger", hedge.series[4].delivered_m3 - 20000, 0);
  s.check("baseline reliability", direct.supply.reliability.value() - .75, 1e-14);
  s.check("baseline deficit", direct.supply.total_shortage_m3 - 25250, 1e-8);
  s.require("hedging reduces worst shortfall at a cost",
            hedge.supply.max_shortage_m3 < direct.supply.max_shortage_m3 &&
                hedge.supply.worst_duration > direct.supply.worst_duration &&
                hedge.supply.total_shortage_m3 > direct.supply.total_shortage_m3);
  s.require("rationing and carryover",
            hedge.final_m3 > direct.final_m3 && hedge.rationed_m3 > 0 && direct.rationed_m3 == 0);
  s.check("hedging water closure", hedge.water_error_m3, 1e-8);
  s.check("full floor disables hedge", simulate(plant, data, {120000, 1}).final_m3 - direct.final_m3, 0);
  const auto drought = simulate({5, 2}, std::array{Period{0, 0, 4, 20}});
  s.require("evaporation limited by water",
            drought.evaporation_m3 == 2 && drought.environmental_m3 == 0 && drought.final_m3 == 0);
}

void invalid(Suite& s) {
  const auto data = example();
  s.require("empty history", rejects([] { required_storage({}); }));
  s.require("no withdrawal efficiency", rejects([&] { required_storage(data, 1.); }));
  s.require("impossible initial volume", rejects([&] { simulate({50, 60}, data); }));
  s.require("invalid release reserve", rejects([&] { simulate({50, 10, 75}, data); }));
  s.require("excess floor", rejects([&] { simulate({50, 20}, data, {1, 1.2}); }));
  s.require("invalid capacity", rejects([&] { firm_yield(data, -1.); }));
  s.require("invalid hydrology",
            rejects([] { required_storage(std::array{Period{std::numeric_limits<double>::quiet_NaN(), 2}}); }));
  s.require("inconsistent credits", rejects([] { assess(std::array{2.}, std::array{3.}); }));
  s.require("missing deliveries", rejects([] { assess(std::array{2.}, {}); }));
}
} // namespace
int main() {
  Suite s;
  sizing(s);
  enumerate(s);
  scoring(s);
  operations(s);
  invalid(s);
  return s.done();
}
