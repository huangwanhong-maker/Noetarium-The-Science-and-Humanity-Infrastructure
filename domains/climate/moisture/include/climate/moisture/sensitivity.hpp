// Refit whole sounding groups so that dependence across pressure levels,
// vapor and wind is retained in every diagnostic.
#pragma once
#include <climate/moisture/budget.hpp>
#include <map>
#include <numeric>

namespace climate::moisture {
enum class Quantity : std::size_t {
  water,
  eastward,
  northward,
  convergence,
  advection,
  mass,
  mismatch,
  tendency,
  residual
};

inline std::vector<double> values(const Terms& t) {
  std::vector<double> result{t.water,     t.transport.east, t.transport.north, t.convergence,
                             t.advection, t.mass,           t.mismatch()};
  if (t.tendency) {
    result.push_back(*t.tendency);
    result.push_back(*t.residual());
  }
  return result;
}

struct Omitted {
  std::size_t group, count;
  std::optional<Terms> retained;
};
struct Sensitivity {
  Budget full;
  std::vector<Omitted> deletions;
  // In values() order. Absent for unbalanced deletions or rank loss.
  std::optional<calx::linalg::Matrix> covariance;
  std::optional<double> standard_error(Quantity q) const {
    const auto i = static_cast<std::size_t>(q);
    if (!covariance || i >= covariance->n) return {};
    return std::sqrt((*covariance)(i, i));
  }
};

// With no labels, omit one sonde at a time. Explicit labels can identify
// nearby profiles acquired along one leg of a flight.
inline Sensitivity jackknife(std::span<const Sounding> sample, const Plan& plan,
                             std::span<const std::size_t> labels = {}) {
  const auto n = sample.size();
  detail::require(labels.empty() || labels.size() == n, "moisture: incorrect number of labels");
  const auto requested = labels;
  std::vector<std::size_t> single;
  if (labels.empty()) {
    single.resize(n);
    std::iota(single.begin(), single.end(), std::size_t{});
    labels = single;
  }
  std::map<std::size_t, std::size_t> counts;
  for (auto x : labels)
    ++counts[x];
  detail::require(counts.size() > 1, "moisture: need at least two omission groups");
  Sensitivity result{analyze(sample, plan, requested), {}, {}};
  const auto k = values(result.full.integrated).size(), g = counts.size();
  std::vector<double> average(k);
  calx::linalg::Rectangular shifts(g, k);
  bool balanced = true;
  for (auto [group, count] : counts) {
    const auto index = result.deletions.size();
    auto& item = result.deletions.emplace_back(Omitted{group, count, {}});
    if (count != counts.begin()->second) balanced = false;
    if (n - count <= (plan.temporal ? 4u : 3u)) {
      balanced = false;
      continue;
    }
    std::vector<Sounding> retained;
    retained.reserve(n - count);
    for (std::size_t i = 0; i < n; ++i)
      if (labels[i] != group) retained.push_back(sample[i]);
    try {
      item.retained = analyze(retained, plan).integrated;
    } catch (const std::domain_error&) {
      balanced = false;
      continue;
    }
    auto value = values(*item.retained);
    for (std::size_t j = 0; j < k; ++j) {
      shifts(index, j) = value[j];
      average[j] += value[j] / g;
    }
  }
  if (!balanced) return result;
  for (std::size_t i = 0; i < g; ++i)
    for (std::size_t j = 0; j < k; ++j)
      shifts(i, j) = detail::checked((shifts(i, j) - average[j]) * std::sqrt(double(g - 1) / g));
  auto covariance = calx::linalg::gram(shifts);
  for (double value : covariance.a)
    detail::checked(value);
  result.covariance = std::move(covariance);
  return result;
}
} // namespace climate::moisture
