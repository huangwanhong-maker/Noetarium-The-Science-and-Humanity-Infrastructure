// Plates 48–51. All interventions, observations and weights here are synthetic.
#include <hydrology/water_security.hpp>
#include <policy/discovery/discovery.hpp>
#include <policy/robustness/robustness.hpp>
#include <urban_risk_management/water/water.hpp>
#include "../../domains/economics/distribution/examples/survey.hpp"

#include <array>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>

namespace {
auto table(const char* path, const char* column_names) {
  std::ofstream file(path);
  file.exceptions(std::ios::failbit | std::ios::badbit);
  file << std::setprecision(16) << column_names << '\n';
  return file;
}

void repairs() {
  using namespace urban_risk_management::water;
  hydraulic::Network net;
  net.reservoirs = {{"R", 40, {}}};
  net.junctions = {{"A", 0, .002, {}}, {"B", 1, .001, {}}};
  net.pipes = {{"a", "R", "A", 100, .2, 130}, {"b", "R", "B", 200, .2, 130}};
  Model model(net, {{"A", "west", 100}, {"B", "east", 400}}, {0, 20, .9});
  std::vector<Repair> tasks{{"a", 900}, {"b", 900}};
  auto file = table("repairs.csv", "people_first,start,end,litres_per_second,users,volume,person_h");
  for (auto goal : {Goal::volume, Goal::equivalent_hours}) {
    auto plan = optimal_order(model, 3600, tasks, goal);
    auto total = plan.service.burden.total;
    for (const auto& t : plan.service.periods) {
      auto loss = t.burden.total;
      file << (goal == Goal::equivalent_hours) << ',' << t.start_s / 60. << ',' << t.end_s / 60. << ','
           << loss.deficit_m3 * 1000 / (t.end_s - t.start_s) << ','
           << loss.equivalent_person_h * 3600 / (t.end_s - t.start_s) << ',' << total.deficit_m3 << ','
           << total.equivalent_person_h << '\n';
    }
  }
}

void conditions() {
  using namespace policy::discovery;
  using namespace hydrology::water_security;
  std::array<double, 12> baseline{24, 34, 68, 95, 60, 28, 11, 6, 8, 14, 14, 26};
  auto ensemble = [&](bool shifted) {
    std::vector<Scenario> data;
    const int length = shifted ? 40 : 41;
    for (int i = 0; i < length; ++i)
      for (int j = 0; j < length; ++j) {
        const double demand = 14 + .25 * (i + (shifted ? .5 : 0));
        const double flow = 50 + 2.5 * (j + (shifted ? .5 : 0));
        std::vector<Period> record;
        for (std::size_t k = 0; k < baseline.size(); ++k)
          record.push_back({baseline[k] * (k < 5 ? 1000 : flow * 10), demand * 1000, 5000, 1000});
        const Reservoir plant{80000, 52000, 10000, .15, 28000};
        auto run = simulate(plant, record);
        data.push_back({{demand, flow}, run.supply.volume_reliability.value() < .95});
      }
    return data;
  };
  const auto training = ensemble(false), test = ensemble(true);
  const auto rule = discover(training).best();
  auto data = table("conditions.csv", "test,demand,inflow,failure,selected");
  auto score = table("quality.csv", "test,demand_floor,flow_ceiling,coverage,density");
  for (int held : {0, 1}) {
    const auto& rows = held ? test : training;
    auto performance = evaluate(rule.box, rows);
    for (auto& row : rows)
      data << held << ',' << row.factors[0] << ',' << row.factors[1] << ',' << row.failure << ','
           << rule.box.contains(row.factors) << '\n';
    score << held << ',' << rule.box.axes[0].lower << ',' << rule.box.axes[1].upper << ',' << performance.coverage.value()
          << ',' << performance.density.value() << '\n';
  }
}

void policies() {
  using namespace policy::robustness;
  Weights laws(4);
  laws.constraints = {{{0, 0, 1, 1}, .15, .32}, {{0, 1, 2, 3}, 0, 1.2}};
  const std::array plans{Plan{{1, 3, 12, 29}, {false, false, true, true}},
                         Plan{{4, 6, 8, 10}, {false, false, false, false}},
                         Plan{{3, 4, 6, 15}, {false, false, false, true}}};
  auto data = table("policies.csv", "radius,plan,cost,tail,failure,regret,feasible");
  for (int j = 0; j <= 80; ++j) {
    const double radius = j / 200.;
    laws.variation = Variation{{.5, .25, .15, .1}, radius};
    const auto result = stress_test(laws, plans, .40, .30);
    for (std::size_t k = 0; k < plans.size(); ++k) {
      auto& p = result.plans[k];
      data << radius << ',' << k << ',' << p.expected_loss.upper.value << ',' << p.tail.mean << ','
           << p.worst_failure.value << ',' << p.regret.value << ',' << p.feasible << '\n';
    }
  }
}

void households() {
  using namespace economics::distribution;
  const auto sample = distribution_example::sample();
  const auto states = distribution_example::scenarios();
  const auto risk = vulnerability(sample, states, 6, .5);
  auto risk_file = table("risk.csv", "row,welfare,people,probability,expected");
  auto incidence = table("incidence.csv", "line,observed,expected,by_mean");
  const auto mass = sample.mass({});
  for (std::size_t i = 0; i < sample.size(); ++i) {
    auto r = risk.risks.at(sample.rows()[i].id);
    risk_file << i << ',' << sample.welfare()[i] << ',' << mass[i] << ',' << r.probability << ',' << r.expected_welfare
              << '\n';
  }
  for (int i = 1; i <= 104; ++i) {
    const double z = i * .25;
    const auto baseline = poverty(sample, z);
    auto impact = vulnerability(sample, states, z, .5);
    double poor = 0;
    for (std::size_t k = 0; k < sample.size(); ++k)
      if (impact.risks.at(sample.rows()[k].id).expected_welfare < z) poor += mass[k];
    incidence << z << ',' << baseline.headcount << ',' << impact.expected_headcount.value << ',' << poor / baseline.people
              << '\n';
  }
}
} // namespace

int main() {
  repairs();
  conditions();
  policies();
  households();
}
