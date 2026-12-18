// Plates 40-42. The two synthetic cities are unrelated to the Freetown loss catalogue.
#include <air_quality/monitoring.hpp>
#include <climate_risk/freetown.hpp>
#include <climate_risk/pathways.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
std::ofstream table(const char* name, const char* columns) {
  std::ofstream out(name);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << columns << '\n' << std::setprecision(15);
  return out;
}

// A synthetic arterial road, two clusters of residents and a sparse instrument network.
void stations() {
  using namespace air_quality::monitoring;
  auto site = [](double x, double y) {
    const double offset = y - .5 - .45 * x;
    return Site{x, y, {std::exp(-.5 * offset * offset / .16)}};
  };
  const std::vector<Reading> monitors{
      {site(.5, .6), 15.3, .12, 0},   {site(1.4, 1.6), 12.1, .12, 0}, {site(.7, 3.1), 8.2, .20, 0},
      {site(2.3, .3), 9.2, .20, 1},   {site(2.9, 1.9), 18.5, .15, 1}, {site(2.5, 3.4), 9.6, .18, 1},
      {site(5.6, 3.4), 16.2, .12, 2}, {site(4.6, .4), 11.2, .20, 2},  {site(5.5, 1.4), 11.9, .18, 2}};
  const auto density = [](double x, double y) {
    return 4 + 220 * std::exp(-2.5 * (std::pow(x - 4.1, 2) + std::pow(y - 2.8, 2))) +
           100 * std::exp(-2 * (std::pow(x - 1, 2) + std::pow(y - 1.8, 2)));
  };
  std::vector<Cell> cells;
  for (double y = .125; y < 4; y += .25)
    for (double x = .125; x < 6; x += .25)
      cells.push_back({site(x, y), density(x, y)});
  const Covariance covariance{4, 1.3, .7, .4};
  Surface field(monitors, covariance);
  auto points = table("instruments.csv", "x,y,value");
  for (const auto& r : monitors)
    points << r.at.x << ',' << r.at.y << ',' << r.value << '\n';
  const auto exposure = field.population(cells, 15);
  auto grid = table("surface.csv", "x,y,concentration,sd,population,gain");
  for (int j = 0; j <= 40; ++j)
    for (int i = 0; i <= 60; ++i) {
      const auto q = site(i * .1, j * .1);
      const auto p = field.predict(q);
      grid << q.x << ',' << q.y << ',' << p.mean << ',' << std::sqrt(p.variance) << ',' << density(q.x, q.y) << ','
           << field.gain(cells, q, .15) / exposure.average.variance << '\n';
    }
  auto mean = table("average.csv", "concentration,sd,population,above");
  mean << exposure.average.mean << ',' << std::sqrt(exposure.average.variance) << ',' << exposure.population << ','
       << exposure.expected_above << '\n';
}

void losses(const std::filesystem::path& cache) {
  using namespace climate_risk::exposure;
  std::ifstream source(cache / "freetown-flood-risk/2023s0512_SLE_Freetown_03_gul_S2_pltcalc.csv");
  if (!source) throw std::runtime_error("fetch the freetown-flood-risk dataset first");
  const auto city = catalogue(freetown_years, freetown_plt(source));
  auto ranked = city.aggregate;
  std::sort(ranked.begin(), ranked.end(), std::greater<>());
  auto largest = city.largest;
  std::sort(largest.begin(), largest.end(), std::greater<>());
  double cumulative = 0;
  auto rows = table("freetown.csv", "rank,period,total,largest,share");
  const double sum = city.mean() * freetown_years;
  for (std::size_t i = 0; i < ranked.size(); ++i) {
    cumulative += ranked[i];
    rows << i + 1 << ',' << double(freetown_years) / (i + 1) << ',' << ranked[i] << ',' << largest[i] << ','
         << cumulative / sum << '\n';
  }
  if (std::abs(city.mean() - 808904.9073) > .001 || std::abs(ranked[99] - 13576143) > .01)
    throw std::runtime_error("unexpected Freetown catalogue revision");
}

void investments() {
  using namespace climate_risk;
  using namespace climate_risk::pathways;
  const exposure::Response damage({{0, 0}, {1, .5}, {2, 1}});
  const exposure::Response days({{0, 0}, {1, 5}, {2, 20}});
  const std::array groups{exposure::Group{1e6, 100, .1, damage, days}, exposure::Group{2e6, 500, .5, damage, days}};
  const hazards::Trend local{{.25, .18, .1}, 0, .2, .08};
  const auto scenario = [&](double forcing) {
    return forcing_step({}, forcing, local, groups, std::array{0., .25, .55}, 30, .01, .02);
  };
  const std::array scenarios{scenario(0), scenario(1.85), scenario(3.7)};
  const std::array plans{Pathway{}, Pathway{{2, 0, 1, 0, 5e6, 25000}},
                         Pathway{{1, 0, 1, 0, 2e6, 12000}, {2, 1, 2, 3, 3.5e6, 25000}}};
  constexpr double limit = 2;
  const auto assessment = compare(scenarios, plans, .03, limit, 3);
  auto costs = table("costs.csv", "plan,scenario,total,regret,misses,persondays");
  auto times = table("interruptions.csv", "plan,scenario,year,signal,days,target,level,commit");
  for (std::size_t i = 0; i < plans.size(); ++i)
    for (std::size_t k = 0; k < scenarios.size(); ++k) {
      const auto& v = assessment.alternatives[i].futures[k];
      costs << i << ',' << k << ',' << v.total() << ',' << v.total() - assessment.best_by_future[k] << ','
            << v.years_above_target << ',' << v.person_days << '\n';
      for (std::size_t t = 0; t < v.history.size(); ++t) {
        const auto& y = v.history[t];
        times << i << ',' << k << ',' << t + 1 << ',' << scenarios[k][t].observed << ',' << y.worst_group_days << ','
              << limit << ',' << y.alternative << ',' << bool(y.committed) << '\n';
      }
    }
}
} // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: plot_environment CACHE\n";
    return 2;
  }
  try {
    losses(argv[1]);
    investments();
    stations();
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
