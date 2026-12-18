// Receives compact paired rows from rhode_island.py. The first column is
// inventory year, followed by plot ID, interval, outcome, usable DBH pair,
// opening diameter, closing diameter (the last two in cm).
#include <ecology/forest/census.hpp>

#include <cmath>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace ecology::forest::dynamics;

int main() {
  constexpr double measurement_sd = .20, process_variance = .05;
  std::map<std::string, PanelPlot> train;
  std::vector<RiskInterval> validation;
  std::vector<History> diameters;
  std::string id;
  double gap, start, end;
  int year, code, usable;
  while (std::cin >> year >> id >> gap >> code >> usable >> start >> end) {
    if (year < 2022 || year > 2025 || code < 0 || code > 3 || (usable && code != 1))
      throw std::invalid_argument("invalid prepared record");
    if (code == 0) continue;
    RiskInterval r{gap, code == 1 ? Fate::survived : code == 2 ? Fate::died : Fate::removed};
    (year == 2025 ? validation : train[id].risks).push_back(r);
    if (usable) {
      (year == 2025 ? diameters : train[id].survivors).push_back({{0, start, measurement_sd}, {gap, end, measurement_sd}});
    }
  }
  if (!std::cin.eof() || validation.empty() || diameters.empty()) throw std::invalid_argument("incomplete sample");
  std::vector<PanelPlot> sample;
  for (auto& [_, p] : train)
    sample.push_back(std::move(p));
  const auto f = fit_panel(sample, process_variance);
  const auto h = f.risks.rates;
  const auto g = f.growth.drift_cm_year;
  double n = 0, died = 0, removed = 0;
  for (auto r : validation) {
    const auto p = h.probabilities(r.years);
    n += p.survived;
    died += p.died;
    removed += p.removed;
  }
  double predicted = 0, error = 0;
  for (auto& s : diameters) {
    const double growth = g * s[1].year;
    predicted += growth;
    error += std::pow(s[1].diameter_cm - s[0].diameter_cm - growth, 2);
  }
  std::cout << std::setprecision(15) << "fit " << h.death << ' ' << h.removal << ' ' << g << '\n'
            << "plot_se " << std::sqrt(f.covariance[0][0]) << ' ' << std::sqrt(f.covariance[1][1]) << ' '
            << std::sqrt(f.covariance[2][2]) << '\n'
            << "predicted_survival_death_removal " << n << ' ' << died << ' ' << removed << '\n'
            << "predicted_dbh_change_rmse " << predicted / diameters.size() << ' ' << std::sqrt(error / diameters.size())
            << '\n';
}
