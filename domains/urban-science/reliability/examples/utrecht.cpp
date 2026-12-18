// Replay the Utrecht example. check_utrecht.py validates and normalises
// two monthly archives, writes this input and checks the numeric output.
#include <urban/reliability/policy.hpp>
#include <array>
#include <iostream>
#include <iomanip>
#include <string>

namespace {
using namespace urban::reliability;
struct Setting {
  int seats, walk;
};
constexpr std::array<Setting, 3> settings{{{60, 240}, {35, 240}, {60, 360}}};
constexpr std::array<int, 5> caps{0, 60, 120, 180, 240};
constexpr double through = 100;
constexpr double end = 12 * 3600;
constexpr std::array<Demand, 3> local{
    {{0, 7 * 3600, 8 * 3600, 60}, {0, 8 * 3600, 9 * 3600, 120}, {0, 9 * 3600, 10 * 3600, 60}}};
struct Day {
  std::string date;
  std::vector<Feeder> feeders;
  std::vector<Outbound> receivers;
};

Day read() {
  Day day;
  unsigned n, m;
  std::cin >> day.date >> n >> m;
  for (unsigned i = 0; i < n; ++i) {
    int planned, actual;
    std::cin >> planned >> actual;
    day.feeders.push_back({double(planned), double(actual), 0, 16, 1});
  }
  for (unsigned i = 0; i < m; ++i) {
    int planned, actual;
    std::cin >> planned >> actual;
    Outbound call{int(i), double(planned), {}, 0};
    if (actual >= 0) call.observed = actual;
    day.receivers.push_back(call);
  }
  return day;
}

void margins(const Day& d, const Interchange& stop) {
  int targets = 0, operated = 0, met = 0, certain = 0, possible = 0;
  double low = 0, high = 0;
  for (auto intent : stop.diagnose(30)) {
    if (!intent) continue;
    ++targets;
    operated += intent->operating;
    met += intent->met;
    certain += intent->target_range.certain;
    possible += intent->target_range.possible;
    low += intent->any_range.least;
    high += intent->any_range.greatest;
  }
  std::cout << "calls " << d.date << ' ' << d.feeders.size() << ' ' << targets << ' ' << operated << ' ' << met << ' '
            << certain << ' ' << possible << ' ' << low << ' ' << high << '\n';
}

using Table = std::vector<std::vector<Burden>>;
Table measure(const Day& day) {
  Table tab;
  for (auto setting : settings) {
    auto d = day;
    for (auto& x : d.feeders)
      x.walk = setting.walk;
    for (auto& x : d.receivers)
      x.seats = setting.seats;
    Interchange stop(d.feeders, d.receivers, end);
    if (tab.empty()) margins(d, stop);
    auto& row = tab.emplace_back();
    for (auto cap : caps) {
      auto results = stop.replay(local, {double(cap), 120});
      auto all = summarize(results.queue, 900);
      auto transfers = summarize(results.queue, 900, .9, 1);
      row.push_back({all.person_seconds, results.vehicle_seconds});
      std::cout << "replay " << d.date << ' ' << setting.seats << ' ' << setting.walk << ' ' << cap << ' ' << all.people
                << ' ' << all.boarded << ' ' << all.person_seconds << ' ' << transfers.person_seconds << ' '
                << all.quantile << ' ' << all.expected_shortfall << ' ' << all.above_lower << ' ' << all.above_upper << ' '
                << results.vehicle_seconds << ' ' << results.delayed << '\n';
    }
  }
  return tab;
}

// Stress two coherent timestamp shifts only after selection. Arrival
// and departure records move in opposite directions. Local arrivals stay put.
void stress(Day d, std::size_t selected, int shift) {
  for (auto& x : d.feeders) {
    x.walk = settings[0].walk;
    x.observed += shift;
  }
  for (auto& x : d.receivers) {
    x.seats = settings[0].seats;
    if (x.observed) *x.observed -= shift;
  }
  Interchange stop(d.feeders, d.receivers, end);
  for (auto p : {std::size_t(0), selected}) {
    auto replay = stop.replay(local, {double(caps[p]), 120});
    auto summary = summarize(replay.queue, 900);
    std::cout << "shift " << d.date << ' ' << shift << ' ' << caps[p] << ' ' << summary.person_seconds << ' '
              << summary.boarded << ' ' << replay.vehicle_seconds << '\n';
    if (!selected) break;
  }
}

std::size_t train() {
  Table total(settings.size(), std::vector<Burden>(caps.size()));
  for (int day = 0; day < 31; ++day) {
    auto values = measure(read());
    for (std::size_t i = 0; i < settings.size(); ++i)
      for (std::size_t j = 0; j < caps.size(); ++j) {
        total[i][j].passenger_seconds += values[i][j].passenger_seconds;
        total[i][j].vehicle_seconds += values[i][j].vehicle_seconds;
      }
  }
  auto decision = minimax(total, {50, 200});
  for (std::size_t i = 0; i < caps.size(); ++i) {
    auto& r = decision.regrets[i];
    std::cout << "regret " << caps[i] << ' ' << r.worst << ' ' << r.through << ' ' << r.scenario << ' '
              << caps[r.competitor] << '\n';
  }
  std::cout << "chosen " << caps[decision.policy] << '\n';
  return decision.policy;
}
} // namespace

int main() {
  std::cin.exceptions(std::ios::failbit | std::ios::badbit);
  std::cout << std::setprecision(17);
  const auto selected = train(); // No evaluation days read until selection is final.
  std::vector<std::vector<double>> costs(caps.size());
  for (int day = 0; day < 28; ++day) {
    const auto calendar = read();
    auto values = measure(calendar);
    stress(calendar, selected, -30);
    stress(calendar, selected, 30);
    for (std::size_t i = 0; i < caps.size(); ++i)
      costs[i].push_back(values[0][i].cost(through));
  }
  // Also report a fixed one-minute sensitivity, regardless of selection.
  for (auto i : {selected, std::size_t(1)}) {
    for (auto block : {1, 3, 7}) {
      auto effect = paired(costs[i], costs[0], block, 30000, 2025);
      std::cout << "paired " << caps[i] << ' ' << block << ' ' << effect.mean << ' ' << effect.standard_error << ' '
                << effect.low << ' ' << effect.high << '\n';
    }
    if (selected == 1) break;
  }
}
