// Read minute flow and COD through berlin.py. Fit on 2010-11 only.
// All capacities and signal assumptions describe hypothetical facilities.
#include <civil_engineering/overflow/sizing.hpp>
#include <civil_engineering/overflow/control.hpp>
#include <civil_engineering/overflow/uncertainty.hpp>

#include <iomanip>
#include <iostream>

using namespace civil_engineering::overflow;

namespace {
const Facility facility{1000, 1.25};
using Events = std::vector<Event>;

Events read() {
  Events result(22);
  for (auto& evt : result) {
    std::size_t n;
    if (!(std::cin >> n) || !n || n > 10000) throw std::runtime_error("bad sample count");
    for (std::size_t j = 0; j < n; ++j) {
      double q, c;
      if (!(std::cin >> q >> c)) throw std::runtime_error("incomplete record");
      evt.push_back({60, q, c, .10, c});
    }
  }
  return result;
}
Fit calibrate(const Events& events, int excluded = -1, double radius = 0) {
  std::vector<Case> cases;
  for (int i = 0; i < 12; ++i)
    if (i != excluded) cases.push_back({facility, events[i]});
  std::vector<Rule> candidates{{}};
  for (double reserve : {.25, .5, .75, 1.})
    for (double threshold = 50; threshold <= 1500; threshold += 50)
      for (double minutes : {5., 10., 15., 30., 60., 1440.})
        candidates.push_back({threshold, reserve, 60 * minutes});
  return train(cases, candidates, .95, radius);
}

void print(const Run& r) {
  std::cout << ' ' << r.admitted.m3 << ' ' << r.admitted.kg << ' ' << r.transferred.m3 << ' ' << r.transferred.kg << ' '
            << r.stored.m3 << ' ' << r.stored.kg << ' ' << r.peak_bypass_m3_s;
}
void replay_group(const Events& all, Rule rule, int scenario) {
  std::vector<Assay> measurements;
  if (scenario == 3) rule.lag_blocks = 5;
  const auto begin = scenario ? 12u : 0u, end = scenario ? 22u : 12u;
  for (auto i = begin; i < end; ++i) {
    auto e = all[i];
    auto plant = facility;
    for (auto& b : e) {
      if (scenario == 2) b.flow_m3_s *= 1.25;
      if (scenario == 4) b.pump_m3_s = 0;
      if (scenario == 5) b.reading_mg_l = 0.8 * b.concentration_mg_l;
    }
    if (scenario == 6) plant.initial = {500, 100};
    const auto baseline = passive(plant, e);
    const auto gated = control(plant, e, rule);
    const auto ideal = ideal_capture(plant, e);
    std::cout << "event " << scenario << ' ' << i + 1 << ' ' << baseline.inflow.m3 << ' ' << baseline.inflow.kg;
    print(baseline);
    print(gated);
    print(ideal);
    std::cout << '\n';
    std::cout << "admit " << scenario << ' ' << i + 1;
    for (const auto& s : ideal.steps)
      std::cout << ' ' << s.admitted.m3;
    std::cout << '\n';
    if (scenario <= 1) {
      // Empty one hour after the record if pumping continues at 0.10 m³/s and there is no new inflow.
      const auto ready = ideal_capture(plant, e, 360.);
      std::cout << "ready " << scenario << ' ' << i + 1 << ' ' << ready.admitted.kg << ' ' << ready.stored.m3 << '\n';
    }
    for (std::size_t j = 0; j < e.size(); ++j) {
      const auto& b = e[j];
      const auto c = b.concentration_mg_l;
      measurements.push_back(
          {b.seconds * b.flow_m3_s, baseline.steps[j].admitted.m3, gated.steps[j].admitted.m3, {.8 * c, 1.2 * c}});
    }
    if (scenario <= 2) {
      const auto size = size_storage(e, plant.inlet_m3_s, .50, .001);
      std::cout << "size " << scenario << ' ' << i + 1 << ' ' << size.maximum_fraction;
      if (size.ideal)
        std::cout << ' ' << size.ideal->lower_m3 << ' ' << size.ideal->upper_m3 << ' ' << size.passive->lower_m3 << ' '
                  << size.passive->upper_m3;
      std::cout << '\n';
    }
  }
  const auto cmp = compare(measurements);
  std::cout << "bounds " << scenario << ' ' << cmp.inflow_kg.lower << ' ' << cmp.inflow_kg.upper << ' '
            << cmp.advantage_kg.lower << ' ' << cmp.advantage_kg.upper << ' ' << cmp.advantage_share->lower << ' '
            << cmp.advantage_share->upper << '\n';
}
} // namespace

int main() {
  const auto data = read();
  const auto fit = calibrate(data);
  const auto& r = fit.rule;
  std::cout << std::setprecision(16) << "fit " << fit.index << ' ' << fit.feasible << ' ' << r.threshold_mg_l << ' '
            << r.reserve_fraction << ' ' << r.until_seconds << ' ' << fit.mean_captured_kg << ' ' << fit.mean_volume_m3
            << ' ' << fit.minimum_volume_ratio << '\n';
  for (int i = 0; i < 12; ++i) {
    const auto alt = calibrate(data, i);
    std::cout << "omit " << i + 1 << ' ' << alt.index << ' ' << alt.feasible << ' ' << alt.mean_captured_kg << '\n';
  }
  Rule cautious;
  for (int percent : {0, 10, 20, 25, 50}) {
    const auto alt = calibrate(data, -1, percent / 100.);
    if (percent == 20) cautious = alt.rule;
    std::cout << "robust " << percent << ' ' << alt.index << ' ' << alt.minimum_mean_advantage_kg << '\n';
  }
  for (int scenario = 0; scenario <= 6; ++scenario)
    replay_group(data, r, scenario);
  replay_group(data, cautious, 7);
}
