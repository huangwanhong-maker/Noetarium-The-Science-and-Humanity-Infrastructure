#include <climate_risk/support_design.hpp>
#include <array>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace climate_risk::index_support;
constexpr int places = 45, years = 14, indicators = 6;
struct Annual {
  double yield;
  std::array<double, indicators> value;
};
using Table = std::array<std::array<Annual, places>, years>;

// The study creates a proxy for need from reported yield at an
// administrative scale. No location disappears when a report is absent.
Bounds loss(const Table& data, int t, int j) {
  Vector prior;
  for (int i = std::max(0, t - 5); i < t; ++i)
    if (data[i][j].yield > 0) prior.push_back(data[i][j].yield);
  if (prior.size() < 3 || data[t][j].yield < 0) return {0, 1};
  std::sort(prior.begin(), prior.end());
  const auto n = prior.size();
  double baseline = .5 * (prior[n / 2] + prior[(n - 1) / 2]);
  double target = ramp(data[t][j].yield / baseline, .9, .5);
  return {target, target};
}
Panel prepare(const Table& data, bool test) {
  Panel out;
  for (int t = test ? 9 : 3; t < (test ? years : 9); ++t) {
    Season y{1, {}};
    for (int j = 0; j < places; ++j) {
      Vector signals;
      for (int k = 0; k < indicators; ++k) {
        Vector earlier;
        for (int i = k == 3 ? 2 : 0; i < 9; ++i)
          earlier.push_back(data[i][j].value[k]);
        double rank = percentile(earlier, data[t][j].value[k]);
        signals.push_back(ramp(k == 2 ? 1 - rank : rank, .5, .1));
      }
      y.districts.push_back({1, loss(data, t, j), std::move(signals)});
    }
    out.push_back(std::move(y));
  }
  return out;
}
Panel subset(Panel data, const std::vector<int>& use, bool outage) {
  for (auto& year : data)
    for (auto& site : year.districts) {
      Vector x;
      for (auto j : use)
        x.push_back(outage && j >= 4 ? 0. : site.signals.at(j));
      site.signals = std::move(x);
    }
  return data;
}
void report(int budget, const std::string& label, int scenario, const Panel& panel, const Vector& weights) {
  auto score = audit(panel, weights, 1.8 * budget / 100, .5, .05, .3);
  std::cout << "test " << budget << " " << label << " " << scenario << " " << score.promised << " " << score.delivered
            << " " << score.frequency_capped;
  for (auto b : {score.need, score.shortfall, score.excess, score.tail_shortfall, score.missed.value()})
    std::cout << " " << b.lower << " " << b.upper;
  auto gain = spatial_gain(panel, weights, 1.8 * budget / 100);
  std::cout << " " << gain.mean.lower << " " << gain.mean.upper;
  for (auto b : gain.seasons)
    std::cout << " " << b.lower << " " << b.upper;
  for (auto x : score.seasonal_promises)
    std::cout << " " << x;
  for (auto x : score.seasonal_payments)
    std::cout << " " << x;
  std::cout << "\n";
}
struct Model {
  std::string label;
  std::vector<int> channels;
  bool tail = false, outage = false;
};
void compare(const Panel& train, const Panel& test, int budget) {
  const auto mean = budget / 100.;
  Panel equal = test;
  for (auto& year : equal)
    for (auto& d : year.districts)
      d.signals = {1};
  report(budget, "equal", 0, equal, Vector{mean});
  report(budget, "none", 0, equal, Vector{0});
  const std::vector<int> all{0, 1, 2, 3, 4, 5};
  for (const Model& m : std::vector<Model>{{"rain", {0}},
                                           {"weather", {0, 1, 2, 3}},
                                           {"vegetation", {4, 5}},
                                           {"all", all},
                                           {"tail", all, true},
                                           {"robust", all, true, true}}) {
    std::vector<Panel> scenarios{subset(train, m.channels, false)};
    if (m.outage) scenarios.push_back(subset(train, m.channels, true));
    auto f = fit(scenarios, {mean, 1.8 * mean, .35, .3, m.tail ? .6 : 0.});
    if (!f.converged) throw std::runtime_error("unresolved crop support fit");
    std::cout << "fit " << budget << " " << m.label << " " << f.risk << " " << f.lower_bound << " " << f.solves;
    for (double w : f.weights)
      std::cout << " " << w;
    std::cout << "\n";
    for (int mode = 0; mode <= 1; ++mode)
      report(budget, m.label, mode, subset(test, m.channels, mode != 0), f.weights);
  }
}
} // namespace
int main() {
  Table data{};
  for (int t = 0; t < years; ++t)
    for (int j = 0; j < places; ++j) {
      int year, index;
      auto& record = data[t][j];
      if (!(std::cin >> year >> index >> record.yield) || year != 2001 + t || index != j ||
          !(record.yield == -1 || record.yield > 0))
        return 1;
      for (auto& x : record.value)
        if (!(std::cin >> x) || !std::isfinite(x)) return 1;
    }
  std::string extra;
  if (std::cin >> extra) return 1;
  std::cout << std::setprecision(17);
  auto train = prepare(data, false);
  auto test = prepare(data, true);
  for (int budget : {4, 8, 12, 16})
    compare(train, test, budget);
}
