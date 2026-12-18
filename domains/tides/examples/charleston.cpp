#include <tides/harmonics.hpp>
#include <tides/surges.hpp>

#include <array>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace tides;
struct Year {
  std::vector<Level> data;
  std::vector<int> month;
};

void harmonic_test(const std::array<Year, 3>& years, const Model& model, std::string label, bool robust) {
  std::vector<Reading> train;
  for (auto& p : years[0].data)
    if (p.observed) train.push_back({{p.hour}, *p.observed});
  Options opt{24};
  if (robust) opt.clip = .18;
  auto result = fit(model, train, opt);
  std::cout << "fit " << label << " " << result.solves << " " << result.clipped;
  for (auto x : result.coefficients)
    std::cout << " " << x;
  std::cout << "\ncov " << label;
  for (auto x : result.covariance.a)
    std::cout << " " << x;
  std::cout << "\n";
  for (std::size_t i = 1; i < years.size(); ++i) {
    std::cout << "test " << label << " " << i;
    for (auto& p : years[i].data)
      std::cout << " " << result.predict({p.hour});
    std::cout << "\n";
  }
}

struct High {
  int month;
  double tide, skew, observed;
};
std::vector<High> extract(const Year& year, int id) {
  auto a = cycles(year.data, 1);
  std::cout << "cover " << id << " " << a.uncovered_samples << " " << a.cycles.size() << "\n";
  std::vector<High> result;
  for (auto& c : a.cycles) {
    const auto& high = c.predicted;
    std::cout << "cycle " << id << " " << c.begin << " " << c.end << " " << high.index << " " << high.height;
    if (c.surge) {
      auto& s = *c.surge;
      std::cout << " " << s.observed.index << " " << s.observed.height << " " << s.lag << " " << s.skew << " " << s.at_high
                << " " << s.max_residual.index << " " << s.max_residual.height << " " << s.boundary_peak;
      if (!s.boundary_peak) result.push_back({year.month[high.index], high.height, s.skew, s.observed.height});
    }
    std::cout << "\n";
  }
  return result;
}

// Millimeter observations. Express both components in integer mm to
// preserve strict equality at the stated datum and threshold.
void assess(const std::vector<High>& history, const std::vector<High>& test, int month, int threshold_mm) {
  std::vector<Atom> tides, skews;
  int observed = 0;
  for (auto& a : history)
    if (!month || a.month == month) skews.push_back({std::round(1000 * a.skew)});
  for (auto& a : test)
    if (!month || a.month == month) {
      tides.push_back({std::round(1000 * a.tide)});
      observed += std::round(1000 * a.observed) > threshold_mm;
    }
  auto risk = exposure(tides, skews, threshold_mm);
  const auto n = static_cast<double>(tides.size());
  std::cout << "risk " << month << " " << threshold_mm << " " << history.size() << " " << skews.size() << " " << n << " "
            << observed << " " << risk.lower.probability * n << " " << risk.independent * n << " "
            << risk.upper.probability * n << " " << risk.independent_excess / 1000 << "\n";
}
} // namespace

int main() {
  std::cout << std::setprecision(17);
  Model model{0, {}};
  for (int k = 0; k < 19; ++k) {
    double speed;
    if (!(std::cin >> speed)) return 1;
    model.lines.push_back({speed});
  }
  std::array<Year, 3> years{};
  int y, month, usable;
  double t, measured, forecast;
  while (std::cin >> y >> month >> t >> measured >> usable >> forecast) {
    auto& year = years.at(static_cast<std::size_t>(y));
    year.data.push_back({t, forecast, usable ? std::optional{measured} : std::nullopt});
    year.month.push_back(month);
  }
  if (!std::cin.eof()) return 1;
  auto basic = model;
  basic.lines.resize(8);
  harmonic_test(years, basic, "eight", false);
  harmonic_test(years, model, "extended", false);
  harmonic_test(years, model, "robust", true);
  auto history = extract(years[0], 0);
  auto later = extract(years[1], 1);
  auto test = extract(years[2], 2);
  history.insert(history.end(), later.begin(), later.end());
  for (int threshold : {570, 470, 370})
    for (int m = 0; m <= 12; ++m)
      assess(history, test, m, threshold);
}
