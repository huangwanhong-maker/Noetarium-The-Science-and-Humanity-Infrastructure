// Read the numeric county histories prepared by tests/reference.py.
// Policy varies at state level. Keep counties in one state together.
#include <economics/adoption/trends.hpp>
#include <iomanip>
#include <iostream>
#include <set>

int main() {
  using namespace economics::adoption;
  Panel p;
  std::set<int> ids;
  for (int i = 0; i < 500; ++i) {
    int id, year;
    double x;
    if (!(std::cin >> id >> year >> x) || id < 1000 || id > 99999 || !ids.insert(id).second)
      throw std::invalid_argument("expected unique numeric county and adoption records");
    if (year != 0 && year != 2004 && year != 2006 && year != 2007)
      throw std::invalid_argument("unknown first treatment year");
    Unit u;
    u.cluster = id / 1000;
    if (year) u.first = year - 2003;
    u.covariates = {x};
    u.outcome.resize(5);
    for (auto& y : u.outcome)
      if (!(std::cin >> y)) throw std::invalid_argument("expected five annual log outcomes");
    p.push_back(std::move(u));
  }
  std::string extra;
  if (std::cin >> extra) throw std::invalid_argument("excess county records");
  std::cout << std::setprecision(14);
  for (int g : {1, 3, 4})
    for (int t = 0; t < 5; ++t)
      if (t != g - 1) {
        auto unadjusted = group_time(p, g, t, {Method::unadjusted});
        auto fitted = group_time(p, g, t);
        auto& support = fitted.support;
        std::cout << "cell " << g + 2003 << " " << t + 2003 << " " << support.treated_clusters << " "
                  << support.control_clusters << " " << unadjusted.effect.value << " " << fitted.effect.value << " "
                  << support.effective_controls << " " << support.imbalance_before.front() << " "
                  << support.imbalance_after.front() << "\n";
      }

  // A descriptive change, including cohorts too small for inference.
  auto mix = rollout_change(p, -3, 1);
  std::cout << "composition " << mix.change.value << " " << mix.exit.value << " " << mix.controls.value << " "
            << mix.continuing.value << " " << mix.entry.value << "\n";

  // Requiring two pre contrasts removes 2004, which has only one
  // adopting state. The 2006 cohort still has only three adopting states.
  Window window{-3, 0};
  auto fit = event_study(p, window);
  auto b = simultaneous(fit);
  auto leave = omit_clusters(p, window);
  if (!leave.jackknife_se) throw std::runtime_error("a state deletion lost support");
  std::cout << "diagnostics " << b.labels.size() << " " << b.min_treated_clusters << " " << b.min_control_clusters << " "
            << b.critical << " " << b.pre_pvalue.value() << " " << b.pre_upper_bound.value() << "\n";
  for (std::size_t j = 0; j < b.times.size(); ++j) {
    std::cout << "event " << b.times[j] << " " << b.estimates[j] << " " << b.se[j] << " " << (*leave.jackknife_se)[j]
              << " " << b.simultaneous[j].lower << " " << b.simultaneous[j].upper << " " << b.effective_clusters[j]
              << "\n";
  }
  for (const auto& [label, d] :
       std::map<std::string, Departures>{{"relative", {{}, 1.}}, {"smooth", {.01, {}}}, {"joint", {.02, .5}}}) {
    auto fixed = point_projection(fit, d);
    auto interval = band_projection(b, d);
    std::cout << "trend " << label;
    for (const auto& x : {fixed, interval}) {
      if (x)
        std::cout << " " << x->effect.lower << " " << x->effect.upper;
      else
        std::cout << " empty empty";
    }
    std::cout << "\n";
  }
  std::cerr << "State-cluster intervals are illustrative. Only three states adopt in the 2006 cohort.\n";
}
