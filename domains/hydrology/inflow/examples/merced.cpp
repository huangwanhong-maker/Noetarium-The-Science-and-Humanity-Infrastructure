// Measured monthly volumes on stdin, via check_merced.py. The facility,
// schedule, priorities and objective weights are hypothetical.
#include <hydrology/inflow/operation.hpp>
#include <iomanip>
#include <iostream>

namespace {
using namespace hydrology::inflow;
constexpr double unit = 1.e6;

void experiment(const char* id, std::span<const double> history, std::size_t regimes, double prior, Risk risk,
                std::size_t grid, int divisions, double capacity) {
  const auto train = history.first(360);
  auto law = fit(train, 12, regimes, prior);
  const Reservoir r{capacity * unit, 60 * unit, 3 * unit, .05, 20 * unit};
  const Criteria objective{1, 60 * unit, 3};
  const std::vector<Needs> needs(12, {16 * unit, 3 * unit, .5 * unit});
  std::vector<double> actions;
  if (!divisions)
    actions.push_back(1);
  else
    for (int i = 0; i <= divisions; i++)
      actions.push_back(static_cast<double>(i) / divisions);
  const Policy policy(r, std::move(law), needs, actions, grid, objective, risk);
  const auto run = replay(policy, train.back(), history.subspan(train.size()));
  const auto& s = run.supply;
  std::cout << "trial " << id << ' ' << run.mean_crps_m3 / unit << ' ' << run.loss << ' ' << s.failed_periods << ' '
            << s.total_shortage_m3 / unit << ' ' << s.max_shortage_m3 / unit << ' ' << s.worst_duration << ' '
            << run.environment.failed_periods << ' ' << run.environment.total_shortage_m3 / unit << ' '
            << run.water_error_m3 / unit << '\n';
  for (std::size_t i = 0; i < run.records.size(); i++) {
    const auto& [decision, forecast, z, loss, terminal] = run.records[i];
    const auto j = train.size() + i;
    const auto band = interval(policy.law().forecast(i % 12, history[j - 1]), history[j], .8);
    std::cout << "band " << id << ' ' << i << ' ' << band.lower_m3 / unit << ' ' << band.upper_m3 / unit << ' '
              << band.forecast_mass << ' ' << band.covered << ' ' << band.score_m3 / unit << '\n';
    std::cout << "month " << id << ' ' << i << ' ' << forecast.mean_m3 / unit << ' ' << forecast.crps_m3 / unit << ' '
              << decision.fraction << ' ' << decision.value << ' ' << decision.preview << ' ' << z.end_m3 / unit << ' '
              << z.evaporation_m3 / unit << ' ' << z.environmental_m3 / unit << ' ' << z.withdrawal_m3 / unit << ' '
              << z.leakage_m3 / unit << ' ' << z.delivered_m3 / unit << ' ' << z.rationed_m3 / unit << ' '
              << z.spill_m3 / unit << ' ' << loss << ' ' << terminal << '\n';
  }
}

void run() {
  std::vector<double> history(45 * 12);
  for (auto& q : history)
    std::cin >> q;
  std::cin >> std::ws;
  if (!std::cin.eof()) throw std::invalid_argument("trailing volumes");
  experiment("full", history, 1, 0, {}, 100, 0, 100);
  experiment("calendar", history, 1, 0, {}, 100, 10, 100);
  experiment("lag", history, 3, 3, {}, 100, 10, 100);
  experiment("tail", history, 3, 3, {.25, .15}, 100, 10, 100);
  experiment("grid", history, 3, 3, {}, 200, 10, 100);
  experiment("actions", history, 3, 3, {}, 100, 20, 100);
  experiment("raw", history, 3, 0, {}, 100, 10, 100);
  experiment("small", history, 3, 3, {}, 70, 10, 70);
  experiment("large", history, 3, 3, {}, 130, 10, 130);
}
} // namespace
int main() {
  try {
    std::cout << std::setprecision(17);
    std::cin.exceptions(std::ios::failbit | std::ios::badbit);
    run();
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
