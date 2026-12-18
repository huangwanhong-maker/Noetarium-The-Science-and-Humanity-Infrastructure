// Delete-cluster and finite assignment diagnostics for a common-date
// intervention. Keep the full time series together in every replicate.
#pragma once

#include "sdid.hpp"
#include <cstdint>
#include <set>

namespace economics::synthetic {

using Cluster = std::int64_t;
enum class JackknifeWeights { fixed, refit };
struct Jackknife {
  Sdid full;
  std::vector<Cluster> deleted; // replicate order
  Series estimates;
  Rows effects;                    // replicate x post period
  calx::linalg::Matrix covariance; // post x post
  double se = 0;
};

namespace detail {
inline double centered_ss(std::span<const double> sample) {
  const double mu = mean(sample);
  long double ss = 0;
  for (double v : sample) {
    long double e = static_cast<long double>(v) - mu;
    ss += e * e;
  }
  return number(ss);
}
} // namespace detail

// Pass one label per unit, controls first. Empty labels imply one cluster
// per unit. In the fixed-weights version deletion only renormalizes donor
// weights and leaves the time vector unchanged. The output contains the
// post-period contrasts and the mean estimate for each deletion.
inline Jackknife jackknife(const Panel& p, std::span<const Cluster> labels = {},
                           JackknifeWeights mode = JackknifeWeights::fixed, Settings settings = {}) {
  const auto k = detail::validate(p) - p.pre, n = p.controls.size(), total = n + p.treated.size();
  detail::require(mode == JackknifeWeights::fixed || mode == JackknifeWeights::refit, "invalid jackknife mode");
  detail::require(n > 1 && p.treated.size() > 1, "jackknife needs multiple units in each group");
  detail::require(labels.empty() || labels.size() == total, "one cluster label per unit");
  detail::require(k <= Series{}.max_size() / k, "jackknife covariance too large");
  auto label = [&](std::size_t i) { return labels.empty() ? static_cast<Cluster>(i) : labels[i]; };
  std::set<Cluster> clusters;
  for (std::size_t i = 0; i < total; ++i)
    clusters.insert(label(i));
  detail::require(clusters.size() >= 2, "jackknife needs multiple clusters");
  Jackknife out;
  out.full = fit(p, settings);
  for (auto cluster : clusters) {
    Panel subset{{}, {}, p.pre};
    Series omega;
    for (std::size_t i = 0; i < n; ++i)
      if (label(i) != cluster) {
        subset.controls.push_back(p.controls[i]);
        omega.push_back(out.full.unit.weights[i]);
      }
    for (std::size_t i = 0; i < p.treated.size(); ++i)
      if (label(n + i) != cluster) subset.treated.push_back(p.treated[i]);
    detail::validate(subset);
    Estimate replicate;
    if (mode == JackknifeWeights::fixed) {
      detail::normalize(omega);
      replicate = contrast(subset, omega, out.full.time.weights);
    } else
      replicate = fit(subset, settings).effect;
    out.deleted.push_back(cluster);
    out.estimates.push_back(replicate.estimate);
    out.effects.push_back(std::move(replicate.effects));
  }
  const auto center = detail::mean_rows(out.effects);
  const double factor = static_cast<double>(clusters.size() - 1) / clusters.size();
  out.se = std::sqrt(factor * detail::centered_ss(out.estimates));
  out.covariance = calx::linalg::Matrix(k);
  for (std::size_t j = 0; j < k; ++j)
    for (std::size_t h = 0; h <= j; ++h) {
      long double sum = 0;
      for (const auto& y : out.effects)
        sum += (static_cast<long double>(y[j]) - center[j]) * (static_cast<long double>(y[h]) - center[h]);
      out.covariance(j, h) = out.covariance(h, j) = detail::number(factor * sum);
    }
  return out;
}

enum class Assignments { controls_only, complete_randomization };
struct AssignmentStudy {
  double observed = 0, mean = 0, sd = 0;
  Series estimates;
  std::optional<double> p_value; // available only under complete randomization
};

// Enumerate pseudo-treated subsets of the original treated size. Donor-only
// dispersion and a Fisher sharp-null test have different assignment spaces.
inline AssignmentStudy assignments(const Panel& p, Assignments design = Assignments::controls_only, Settings settings = {},
                                   std::size_t budget = 10000) {
  detail::validate(p);
  detail::require(design == Assignments::controls_only || design == Assignments::complete_randomization,
                  "invalid assignment design");
  const bool randomization = design == Assignments::complete_randomization;
  const auto k = p.treated.size();
  const auto n = p.controls.size() + (randomization ? k : 0);
  detail::require(n > k, "more controls than treated units required for donor placebos");
  detail::require(budget >= 2, "assignment budget too small");
  // Bound the work before storing any estimates.
  long double count = 1;
  for (std::size_t i = 1; i <= std::min(k, n - k); ++i) {
    count = count * (n - i + 1) / i;
    detail::require(count <= budget, "exact assignment budget exceeded");
  }
  AssignmentStudy out;
  out.observed = fit(p, settings).effect.estimate;
  std::vector<std::size_t> index(k);
  std::iota(index.begin(), index.end(), 0);
  std::size_t extreme = 0;
  for (;;) {
    Panel subset{{}, {}, p.pre};
    std::size_t j = 0;
    for (std::size_t i = 0; i < n; ++i) {
      const auto& row = i < p.controls.size() ? p.controls[i] : p.treated[i - p.controls.size()];
      if (j < k && i == index[j]) {
        subset.treated.push_back(row);
        ++j;
      } else
        subset.controls.push_back(row);
    }
    const double value = fit(subset, settings).effect.estimate;
    out.estimates.push_back(value);
    const double tolerance =
        64 * std::numeric_limits<double>::epsilon() * std::max(std::abs(value), std::abs(out.observed));
    if (std::abs(value) + tolerance >= std::abs(out.observed)) ++extreme;
    j = k;
    while (j > 0 && index[j - 1] == n - k + j - 1)
      --j;
    if (j == 0) break;
    ++index[j - 1];
    while (j < k) {
      index[j] = index[j - 1] + 1;
      ++j;
    }
  }
  out.mean = detail::mean(out.estimates);
  out.sd = std::sqrt(detail::centered_ss(out.estimates) / out.estimates.size());
  if (randomization) out.p_value = static_cast<double>(extreme) / out.estimates.size();
  return out;
}

// A local dependence diagnostic that remains defined with one treated unit.
// Refit in each reduced panel. The entries have the original donor order.
inline Series omit_donors(const Panel& p, Settings settings = {}) {
  detail::validate(p);
  detail::require(p.controls.size() >= 2, "need at least two controls to delete one");
  Series estimates;
  for (std::size_t i = 0; i < p.controls.size(); ++i) {
    Panel reduced = p;
    reduced.controls.erase(reduced.controls.begin() + i);
    estimates.push_back(fit(reduced, settings).effect.estimate);
  }
  return estimates;
}
} // namespace economics::synthetic
