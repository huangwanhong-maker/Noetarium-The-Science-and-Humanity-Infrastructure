// Optional blind comparison to the Chave et al. direct harvest database.
#pragma once
#include <ecology/forest/allometry/allometry.hpp>

#include <iomanip>
#include <iostream>

namespace harvest_example {
using namespace ecology::forest::allometry;

inline int run() {
  std::size_t n;
  if (!(std::cin >> n) || n != 4004) return 2;
  std::array<std::vector<Harvest>, 3> rows;
  for (std::size_t i = 0; i < n; ++i) {
    std::size_t split;
    Harvest row;
    if (!(std::cin >> split >> row.site >> row.size.dbh_cm >> row.size.height_m >> row.size.wood_gravity >> row.dry_kg) ||
        split >= 3)
      return 2;
    rows[split].push_back(row);
  }
  std::vector<Harvest> all;
  for (const auto& group : rows)
    all.insert(all.end(), group.begin(), group.end());
  std::cout << std::setprecision(17);
  for (auto eq : {Equation::diameter, Equation::diameter_wood, Equation::volume, Equation::separate}) {
    const auto fit = Model::fit(eq, rows[0]);
    const SiteBands calibrated(fit, rows[1], .90);
    const auto validation = evaluate(fit, rows[2]);
    std::cout << "model " << static_cast<int>(eq) << ' ' << fit.tree_variance() << ' ' << fit.site_variance() << ' '
              << calibrated.factor() << '\n';
    std::cout << "beta";
    for (double v : fit.coefficients())
      std::cout << ' ' << v;
    std::cout << "\ncov";
    for (double v : fit.covariance().a)
      std::cout << ' ' << v;
    std::cout << "\nerror " << validation.trees << ' ' << validation.outside << ' ' << validation.tree_rmse << ' '
              << validation.relative_total_error << ' ' << validation.median_absolute_site_fraction << '\n';
    const auto loo = validate(eq, all);
    std::cout << "loo " << loo.trees << ' ' << loo.outside << ' ' << loo.tree_rmse << ' ' << loo.relative_total_error
              << ' ' << loo.median_absolute_site_fraction << '\n';
    for (const auto& site : loo.sites)
      std::cout << "held " << site.site << ' ' << site.predicted << ' ' << site.squared_tree_errors << ' '
                << site.variance.total() << ' ' << site.independent_variance << '\n';
    for (const auto& site : validation.sites) {
      std::vector<Tree> trees;
      for (const auto& item : rows[2])
        if (item.site == site.site) trees.push_back(item.size);
      const auto interval = calibrated.interval(site.site, trees);
      std::cout << "site " << site.site << ' ' << site.trees << ' ' << site.observed << ' ' << site.predicted << ' '
                << site.variance.coefficients << ' ' << site.variance.site << ' ' << site.variance.residual << ' '
                << site.independent_variance << ' ' << interval.low << ' ' << interval.high << '\n';
    }
  }
  return 0;
}
} // namespace harvest_example
