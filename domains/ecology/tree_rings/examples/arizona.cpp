// Input from check_arizona.py. No archive, network or Python dependency in the library.
#include <ecology/tree_rings/memory.hpp>
#include <ecology/tree_rings/recovery.hpp>
#include <iomanip>
#include <iostream>

namespace {
using namespace ecology::tree_rings;
constexpr Years all{1901, 2014}, training{1901, 1979}, later{1980, 2014};
constexpr int samples = 17;

void report_memory(const Annual& panel, int site, int lags) {
  auto fit = fit_memory(panel, training, lags, 3);
  auto score = evaluate(fit, panel, later);
  std::cout << "fit " << site << " " << lags << " " << fit.years_used.size() << " " << fit.rmse << " "
            << score.years.size() << " " << score.rmse << " " << score.mae << " " << score.bias << " "
            << score.persistence_rmse;
  for (auto b : fit.coefficients)
    std::cout << " " << b;
  for (auto v : fit.covariance.a)
    std::cout << " " << v;
  std::cout << "\n";
  int h = 0;
  for (auto p : pulse(fit, 5))
    std::cout << "pulse " << site << " " << lags << " " << h++ << " " << p.direct << " " << p.inherited << " " << p.total
              << " " << p.standard_error << " " << p.cumulative << " " << p.cumulative_error << "\n";
  if (site == 0 && lags == 2) {
    // A conditional scenario, not an attribution. Set the 2002 driver to
    // zero, then supply the same realized summers through 2007.
    const auto begin = panel.climate.begin() + (2002 - all.first);
    std::vector<double> hypothetical(begin, begin + 6);
    hypothetical.front() = 0;
    int year = 2002;
    for (auto p : contrast(fit, panel, {2002, 2007}, hypothetical)) {
      std::cout << "scenario " << year++ << " " << p.actual_driver_fit << " " << p.reference_driver_fit << " "
                << p.residual << " " << p.difference.total << " " << p.difference.standard_error << " "
                << p.difference.cumulative << " " << p.difference.cumulative_error << "\n";
    }
  }
  for (std::size_t i = 0; i < score.years.size(); ++i)
    std::cout << "prediction " << site << " " << lags << " " << score.years[i] << " " << score.predicted[i] << "\n";
}

void report_events(const Stand& cohort, std::span<const double> climate) {
  auto spells = low_spells(cohort.years, climate, -2.);
  for (std::size_t i = 0; i < spells.size(); ++i) {
    const auto s = spells[i];
    if (s.years.first < later.first || s.left_censored || s.right_censored) continue;
    const int stop = i + 1 < spells.size() ? spells[i + 1].years.first - 1 : cohort.years.last;
    const auto result = episode(cohort, s.years, {}, stop);
    const int horizon = std::min(5, stop - s.years.last);
    auto band = simultaneous(result, horizon, 20000, .95, 9876);
    std::cout << "event " << s.years.first << " " << s.years.last << " " << result.trees.size() << " " << result.incomplete
              << " " << result.zero_base << " " << result.post_complete << " " << band.trees << " " << band.half_width;
    // Perturb one design choice at a time, keeping event timing fixed.
    for (auto config : {Settings{3, 3, 5, 1, 1}, Settings{3, 3, 5, 2, .9}, Settings{5, 3, 5, 2, 1}}) {
      auto alternative = episode(cohort, s.years, config, stop);
      auto final = alternative.by_lag.back();
      std::cout << " " << alternative.trees.size() << " " << final.confirmed << " " << final.possible;
    }
    std::cout << "\n";
    for (auto& t : result.trees)
      std::cout << "tree " << s.years.first << " " << t.tree << " " << t.pre << " " << t.event << " " << t.post << " "
                << t.resistance << " " << t.recovery << " " << t.resilience << " " << t.relative_resilience << " "
                << t.possible.value_or(0) << " " << t.confirmed.value_or(0) << "\n";
    for (int j = 0; j <= horizon; ++j)
      std::cout << "mean " << s.years.first << " " << j << " " << band.mean[j] << " " << band.standard_error[j] << "\n";
    int lag = 0;
    for (auto r : result.by_lag)
      std::cout << "recovery " << s.years.first << " " << ++lag << " " << r.observed << " " << r.confirmed << " "
                << r.possible << " " << r.lower << " " << r.upper << "\n";
  }
}

void run() {
  std::vector<Core> cores(samples);
  for (auto& c : cores) {
    c.first = all.first;
    c.sample = "1";
    std::cin >> c.tree;
  }
  std::vector<double> near, interpolated;
  for (int year = all.first; year <= all.last; ++year) {
    int date;
    double climate, alternative;
    if (!(std::cin >> date >> climate >> alternative) || date != year) throw std::runtime_error("Expected annual climate");
    near.push_back(climate);
    interpolated.push_back(alternative);
    for (auto& c : cores) {
      double x;
      if (!(std::cin >> x)) throw std::runtime_error("Expected annual widths");
      c.width.push_back(x == -1 ? missing : x);
    }
  }
  std::string trailing;
  if (std::cin >> trailing) throw std::runtime_error("Unexpected trailing data");
  const auto raw = collect(cores, all);
  const auto cohort = relative(raw, training, 70);
  const auto series = chronology(cohort, 10);
  const auto common = signal(cohort, training);
  std::cout << "sample " << raw.trees.size() << " " << cohort.trees.size() << " " << common.trees << " " << common.rbar
            << " " << common.eps << "\n";
  for (std::size_t t = 0; t < series.depth.size(); ++t)
    std::cout << "growth " << series.years.first + static_cast<int>(t) << " " << series.depth[t] << " " << series.mean[t]
              << " " << series.biweight[t] << "\n";
  // Keep the reference chronology for crossdating wholly in training years.
  auto reference = cohort;
  reference.years = training;
  for (auto& t : reference.trees)
    t.growth.resize(training.size());
  for (const auto& tree : reference.trees) {
    const auto alignment = crossdate(reference, tree.id, training, 2, 8, 40);
    std::cout << "alignment " << tree.id << " " << alignment.pairs;
    for (auto r : alignment.correlation)
      std::cout << " " << r;
    std::cout << "\n";
  }
  for (int lags : {0, 2}) {
    report_memory({all, series.mean, near}, 0, lags);
    report_memory({all, series.mean, interpolated}, 1, lags);
  }
  report_events(cohort, near);
}
} // namespace

int main() {
  std::cout << std::setprecision(17);
  try {
    run();
  } catch (const std::exception& ex) {
    std::cerr << ex.what() << "\n";
    return 1;
  }
}
