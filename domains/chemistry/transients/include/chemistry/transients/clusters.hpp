// Influence of a whole acquisition on shared kinetic parameters.
#pragma once
#include <chemistry/transients/fit.hpp>
#include <map>

namespace chemistry::transients {
struct Clustered {
  std::size_t groups, rank;
  Matrix covariance;
};

// Supply one label per point, in trace-major residual order. Within each
// label the residuals may be correlated. The linearized CR1 estimator
// assumes distinct groups are independent and uses the full parameter count.
inline std::optional<Clustered> clustered(const Fit& fit, std::span<const std::size_t> labels, bool small_sample = true) {
  const auto& p = fit.profile;
  const auto n = p.residual.size(), k = fit.varied.size();
  detail::require(labels.size() == n && k > 0, "transient: invalid cluster labels or no shared fit");
  std::map<std::size_t, std::size_t> groups;
  for (auto label : labels)
    groups.try_emplace(label, groups.size());
  const auto count = groups.size();
  detail::require(count > 1, "transient: need more than one cluster");
  if (!fit.covariance) return {};
  Rectangular score(count, k);
  for (std::size_t i = 0; i < n; ++i) {
    auto row = groups.at(labels[i]);
    for (std::size_t j = 0; j < k; ++j)
      score(row, j) += p.residual[i] * p.sensitivity(i, fit.varied[j]);
  }
  // The bottom rows of the joint linearized pseudoinverse are
  // (BᵀB)⁻¹ Bᵀ, where B is the projected sensitivity.
  Rectangular influence(count, k);
  if (fit.dispersion > 0) {
    for (std::size_t g = 0; g < count; ++g)
      for (std::size_t j = 0; j < k; ++j) {
        long double v = 0;
        for (std::size_t l = 0; l < k; ++l)
          v += static_cast<long double>((*fit.covariance)(j, l)) * score(g, l);
        influence(g, j) = detail::finite(double(v / fit.dispersion));
      }
  }
  auto covariance = calx::linalg::gram(influence);
  auto correction = small_sample ? (double(count) / (count - 1)) * ((n - 1) / double(fit.degrees_of_freedom)) : 1;
  for (auto& x : covariance.a)
    x = detail::finite(x * correction);
  const auto rank = calx::linalg::qr(std::move(influence), true, 1e-10).rank;
  return Clustered{count, rank, std::move(covariance)};
}

struct Deletion {
  std::size_t label, removed;
  // Log ratios for positive coordinates, ordinary differences otherwise.
  std::optional<std::vector<double>> shift;
};
struct Jackknife {
  Fit full;
  std::vector<Deletion> deletions;
  std::size_t rank = 0;
  std::optional<Matrix> covariance;
};

// Refit from the common optimum after removing each complete cluster.
// Center the delete-one estimates on their average (CV3J). Missing shifts
// invalidate the covariance. Labels must follow trace-major point order.
inline Jackknife jackknife(std::span<const Trace> data, const Model& seed, std::span<const Variable> variables,
                           std::span<const std::size_t> labels, Options options = {}) {
  const auto k = variables.size();
  detail::require(k > 0, "transient: no shared fit to jackknife");
  Jackknife result{fit(data, seed, variables, options), {}, 0, {}};
  const auto n = result.full.profile.residual.size();
  detail::require(labels.size() == n, "transient: missing deletion labels");
  std::map<std::size_t, std::size_t> counts;
  for (auto label : labels)
    ++counts[label];
  const auto g = counts.size();
  detail::require(g >= 2, "transient: need at least two deletion groups");
  const auto& model = result.full.profile.model;
  const auto base = parameters(model);
  for (auto [label, count] : counts) {
    auto& item = result.deletions.emplace_back(Deletion{label, count, {}});
    if (!result.full.covariance || count >= result.full.degrees_of_freedom) continue;
    std::vector<Trace> kept;
    std::size_t i = 0;
    bool enough = true;
    for (const auto& trace : data) {
      Trace subset{trace.coordinate, {}};
      for (auto point : trace.points)
        if (labels[i++] != label) subset.points.push_back(point);
      if (subset.points.size() < model.columns()) enough = false;
      kept.push_back(std::move(subset));
    }
    if (!enough) continue;
    try {
      auto refit = fit(kept, model, variables, options);
      if (!refit.covariance) continue;
      const auto values = parameters(refit.profile.model);
      std::vector<double> shift;
      for (auto v : variables) {
        const auto j = v.index;
        shift.push_back(j <= model.lifetimes.size() ? std::log(values[j]) - std::log(base[j]) : values[j] - base[j]);
      }
      item.shift = std::move(shift);
    } catch (const std::domain_error&) {
      // Removing an acquisition may have destroyed linear rank.
    }
  }
  std::vector<double> center(k);
  for (auto& deletion : result.deletions) {
    if (!deletion.shift) return result;
    for (std::size_t j = 0; j < k; ++j)
      center[j] += (*deletion.shift)[j] / g;
  }
  Rectangular deviations(g, k);
  for (std::size_t i = 0; i < g; ++i)
    for (std::size_t j = 0; j < k; ++j)
      deviations(i, j) = detail::finite(((*result.deletions[i].shift)[j] - center[j]) * std::sqrt(double(g - 1) / g));
  auto covariance = calx::linalg::gram(deviations);
  for (double value : covariance.a)
    detail::finite(value);
  result.rank = calx::linalg::qr(std::move(deviations), true, 1e-10).rank;
  result.covariance = std::move(covariance);
  return result;
}
} // namespace chemistry::transients
