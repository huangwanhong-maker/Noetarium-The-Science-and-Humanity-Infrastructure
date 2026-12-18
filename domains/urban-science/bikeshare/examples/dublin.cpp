// Run via check_dublin.py. Input contains only validated counts and timestamps.
#include <urban/bikeshare/shortage.hpp>
#include <urban/bikeshare/planning.hpp>
#include <iomanip>
#include <iostream>
#include <string>

using namespace urban::bikeshare;

namespace {
using Panel = std::vector<Observation>;
struct CityStation {
  std::size_t capacity = 0, initial = 0;
  Panel train, validation, test;
  std::map<int, Panel> days;
};

void score_line(std::string label, const Scores& v) {
  std::cout << label << ' ' << v.weight << ' ' << v.log_loss << ' ' << v.ranked << ' ' << v.persistence_ranked << ' '
            << v.empty_brier << ' ' << v.full_brier << '\n';
}
void plan_line(const std::string& label, const Plan& p) {
  std::cout << label << ' ' << p.moved << ' ' << p.expected_cost << ' ' << p.minimum_fill;
  for (auto x : p.targets)
    std::cout << ' ' << x;
  for (auto s : p.scenarios)
    std::cout << ' ' << s.lost_pickups << ' ' << s.lost_returns << ' ' << s.affected_stations << ' ' << s.minimum_fill;
  std::cout << '\n';
}
} // namespace

int main() try {
  std::map<int, CityStation> data;
  int id, day;
  std::size_t capacity, initial, a, b;
  while (std::cin >> id) {
    if (!(std::cin >> capacity >> initial >> day >> a >> b) || id < 1 || id > 6 || day < 3 || day > 35 || capacity < 1 ||
        capacity > 100 || initial > capacity || a > capacity || b > capacity)
      throw std::runtime_error("unexpected station input");
    auto& site = data[id];
    if (site.capacity && (capacity != site.capacity || initial != site.initial))
      throw std::runtime_error("inconsistent station");
    site.capacity = capacity;
    site.initial = initial;
    Observation r{a, b, 1. / 6};
    if (day <= 21)
      site.train.push_back(r);
    else if (day <= 28)
      site.validation.push_back(r);
    else {
      site.test.push_back(r);
      site.days[day].push_back(r);
    }
  }
  if (!std::cin.eof() || data.size() != 6) throw std::runtime_error("expected six Dublin stations");
  std::cout << std::setprecision(17);
  std::vector<Hypothesis> prior;
  for (int p = -6; p <= 16; ++p)
    for (int r = -6; r <= 16; ++r)
      prior.push_back({{std::exp2(p / 2.), std::exp2(r / 2.)}});
  std::vector<Station> stations;
  for (const auto& [i, s] : data) {
    auto name = std::to_string(i);
    auto plain = calibrate(s.capacity, s.train, prior);
    auto robust = calibrate(s.capacity, s.train, prior, -6 * std::log(.97));
    std::cout << "rates_" << i << ' ' << s.train.size() << ' ' << s.test.size() << ' ' << plain.mean.pickups << ' '
              << plain.mean.returns << ' ' << robust.mean.pickups << ' ' << robust.mean.returns << ' '
              << robust.log_evidence << ' ' << robust.effective_support << '\n';
    const auto basic = predictive(plain, 1. / 6), model = predictive(robust, 1. / 6);
    score_line("validation_" + name, score(model, s.validation));
    score_line("base_" + name, score(basic, s.test));
    score_line("mixture_" + name, score(model, s.test));
    for (auto& [day, rows] : s.days)
      score_line("day_" + name + "_" + std::to_string(day), score(model, rows));
    Station station{s.initial, {service(robust, 2), service(robust, 2, .45, 3)}};
    for (std::size_t j = 0; j < station.scenarios.size(); ++j) {
      if (i == 2) {
        auto law = shortage(robust, s.initial, 2, 32, j ? .45 : 0.);
        std::cout << "tail_" << j << ' ' << law.excess << ' ' << law.mean() << ' ' << law.expected_shortfall(.95).value();
        for (double p : law.mass)
          std::cout << ' ' << p;
        std::cout << '\n';
      }
      const auto& c = station.scenarios[j];
      auto x = c.start[s.initial];
      std::cout << "reference_" << i << '_' << j << ' ' << c.attempted.pickups << ' ' << c.attempted.returns << ' '
                << x.stock << ' ' << x.empty << ' ' << x.full << ' ' << x.empty_hours << ' ' << x.full_hours << ' '
                << x.any_denial << ' ' << x.lost_pickups << ' ' << x.lost_returns << ' ' << x.variance_pickups << ' '
                << x.variance_returns << ' ' << x.covariance << '\n';
    }
    stations.push_back(std::move(station));
  }
  Series weights{.5, .5};
  plan_line("initial", rebalance(stations, weights, {0}).plan.value());
  plan_line("cost", rebalance(stations, weights, {8}).plan.value());
  plan_line("floor", rebalance(stations, weights, {8, Goal::max_min}).plan.value());
  // The high-activity station is unavailable to the redistribution crew.
  // Riders still use its docks. This sensitivity is hypothetical.
  stations.at(4).change_limit = 0;
  plan_line("restricted", rebalance(stations, weights, {8}).plan.value());
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
