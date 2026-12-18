// Evaluate transfer at both tree and site level. A held-out site is one
// observation for conformal calibration of the uncertainty of its total.
#pragma once

#include "stock.hpp"

namespace ecology::forest::allometry {

struct SiteError {
  Id site;
  std::size_t trees = 0, outside = 0;
  double observed = 0, predicted = 0, squared_tree_errors = 0;
  double independent_variance = 0; // sum of diagonal terms, for comparison
  Components variance;
  double residual() const { return observed - predicted; }
  double score() const {
    if (!detail::positive(variance.total()))
      throw std::domain_error("forest allometry: need positive predictive variance for studentization");
    return std::abs(residual()) / std::sqrt(variance.total());
  }
};

struct Transfer {
  std::vector<SiteError> sites;
  std::size_t trees = 0, outside = 0;
  double tree_rmse = 0, relative_total_error = 0, median_absolute_site_fraction = 0;
};

namespace detail {
inline Transfer summarize(std::vector<SiteError> rows) {
  if (rows.empty()) throw std::invalid_argument("forest allometry: empty transfer");
  Transfer result;
  double sum = 0, error = 0, squares = 0;
  Vector site_errors;
  for (const auto& row : rows) {
    sum += row.observed;
    error += row.predicted - row.observed;
    squares += row.squared_tree_errors;
    site_errors.push_back(std::abs(row.residual()) / row.observed);
    result.trees += row.trees;
    result.outside += row.outside;
  }
  if (!std::isfinite(sum + error + squares)) throw std::overflow_error("forest allometry: transfer score overflow");
  result.tree_rmse = std::sqrt(squares / result.trees);
  result.relative_total_error = error / sum;
  std::sort(site_errors.begin(), site_errors.end());
  const auto m = site_errors.size();
  result.median_absolute_site_fraction = std::midpoint(site_errors[(m - 1) / 2], site_errors[m / 2]);
  result.sites = std::move(rows);
  return result;
}
} // namespace detail

inline Transfer evaluate(const Model& model, std::span<const Harvest> test) {
  if (test.empty()) throw std::invalid_argument("forest allometry: empty holdout");
  std::map<Id, std::vector<Harvest>> groups;
  for (const auto& row : test) {
    if (model.known(row.site)) throw std::invalid_argument("forest allometry: training site reused for transfer");
    if (!detail::positive(row.dry_kg)) throw std::invalid_argument("forest allometry: nonpositive validation mass");
    groups[row.site].push_back(row);
  }
  std::vector<SiteError> results;
  for (const auto& [site, group] : groups) {
    std::vector<Stem> targets;
    SiteError row{};
    row.site = site;
    for (const auto& tree : group) {
      targets.push_back({site, targets.size(), 0, tree.size});
      row.observed += tree.dry_kg;
    }
    row.trees = group.size();
    auto forecast = stock(model, targets, std::array{Vector(group.size(), 1)});
    row.predicted = forecast.mean[0];
    row.variance = forecast.covariance(0, 0);
    for (std::size_t j = 0; j < group.size(); ++j) {
      const auto& tree = forecast.stems[j];
      if (tree.outside_range.value_or(false)) ++row.outside;
      row.independent_variance += tree.variance.total();
      const double diff = tree.mean - group[j].dry_kg;
      row.squared_tree_errors += diff * diff;
    }
    results.push_back(row);
  }
  return detail::summarize(std::move(results));
}

// Assign entire sites to folds. Omit a fold map for leave-one-site-out.
// Scores use only observations predicted with a fresh calibration fit.
inline Transfer validate(Equation eq, std::span<const Harvest> data, const std::map<Id, Id>& fold = {}) {
  std::map<Id, std::vector<Harvest>> groups;
  for (const auto& row : data) {
    if (!fold.empty() && !fold.contains(row.site)) throw std::invalid_argument("forest allometry: missing site fold");
    groups[fold.empty() ? row.site : fold.at(row.site)].push_back(row);
  }
  if (groups.size() < 2) throw std::invalid_argument("forest allometry: need at least two test folds");
  std::vector<SiteError> results;
  for (const auto& [id, test] : groups) {
    std::vector<Harvest> train;
    for (const auto& [g, group] : groups)
      if (g != id) train.insert(train.end(), group.begin(), group.end());
    auto held = evaluate(Model::fit(eq, train), test);
    results.insert(results.end(), held.sites.begin(), held.sites.end());
  }
  return detail::summarize(std::move(results));
}

struct Band {
  double low, high;
  bool covers(double value) const { return low <= value && value <= high; }
};

class SiteBands {
  Model model_;
  std::set<Id> used_;
  double factor_;

public:
  SiteBands(Model model, std::span<const Harvest> calibration, double coverage = .90) : model_(std::move(model)) {
    if (!(coverage > 0 && coverage < 1)) throw std::invalid_argument("forest allometry: invalid interval coverage");
    Vector scores;
    for (const auto& row : evaluate(model_, calibration).sites) {
      scores.push_back(row.score());
      used_.insert(row.site);
    }
    std::sort(scores.begin(), scores.end());
    const auto rank = static_cast<std::size_t>(std::ceil((scores.size() + 1) * coverage));
    factor_ = rank > scores.size() ? std::numeric_limits<double>::infinity() : scores[rank - 1];
  }

  double factor() const { return factor_; }
  Band interval(Id site, std::span<const Tree> trees) const {
    if (model_.known(site) || used_.contains(site)) throw std::invalid_argument("forest allometry: require a fresh site");
    std::vector<Stem> group;
    for (const auto& t : trees)
      group.push_back({site, group.size(), 0, t});
    auto forecast = stock(model_, group, std::array{Vector(group.size(), 1)});
    const double variance = forecast.covariance(0, 0).total();
    if (!detail::positive(variance)) throw std::domain_error("forest allometry: require positive site variance");
    const double width = factor_ * std::sqrt(variance);
    return {std::max(0., forecast.mean[0] - width), forecast.mean[0] + width};
  }
};

} // namespace ecology::forest::allometry
