// Distribution of a small priority list. A mask records all features
// detected. Positive recurrences preserve structural zeros and rare events.
#pragma once
#include "accumulation.hpp"
#include <bit>

namespace ecology::survey {
struct Recovery {
  std::vector<double> missing_mask;   // bit j is one when feature j is missed
  std::vector<double> detected_count; // unweighted number of features detected
  double all() const { return missing_mask.at(0); }
};
namespace detail {
inline Vector combine_masks(const Vector& x, const Vector& y) {
  Vector out(x.size());
  for (std::size_t i = 0; i < x.size(); ++i)
    if (x[i])
      for (std::size_t j = 0; j < y.size(); ++j)
        if (y[j]) out[i | j] += x[i] * y[j];
  return out;
}
inline Vector empty_mask(std::size_t n) {
  Vector x(n);
  x[0] = 1;
  return x;
}
inline Vector plot_mask(const Plot& plot, const std::vector<std::size_t>& tags, std::size_t size, std::size_t visits) {
  Vector single = empty_mask(size);
  // One successful taxon detection can flag several features.
  for (std::size_t j = 0; j < tags.size(); ++j) {
    const Real p = plot.detection[j];
    const auto tag = tags[j];
    if (!tag || !p) continue;
    for (auto k = size; k > 0; --k) {
      const std::size_t from = k - 1, to = from | tag;
      if (from != to) {
        single[to] += p * single[from];
        single[from] *= 1 - p;
      }
    }
  }
  for (auto& x : single)
    x *= plot.availability;
  single[0] += 1.L - plot.availability;
  Vector result = empty_mask(size);
  // Repeated independent visits, even if the number of attempts is large.
  for (; visits; visits >>= 1) {
    if (visits & 1) result = combine_masks(result, single);
    if (visits > 1) single = combine_masks(single, single);
  }
  return result;
}
} // namespace detail

inline Recovery recovery(const Frame& frame, const std::vector<Feature>& priorities, const Plan& plan) {
  const auto columns = detail::validate(frame, priorities);
  detail::validate(frame, plan);
  if (priorities.size() > 8) throw std::length_error("survey: at most eight priorities for the full distribution");
  const auto size = std::size_t{1} << priorities.size();
  std::vector<std::size_t> tags(columns);
  for (std::size_t j = 0; j < priorities.size(); ++j)
    for (auto k : priorities[j].taxa)
      tags[k] |= std::size_t{1} << j;
  auto all = detail::empty_mask(size);
  for (std::size_t h = 0; h < frame.size(); ++h) {
    const auto effort = plan[h];
    if (!effort.plots) continue;
    std::vector<detail::Vector> law(effort.plots + 1, detail::Vector(size));
    law[0][0] = 1;
    const auto& group = frame[h];
    for (std::size_t i = 1; i <= group.size(); ++i) {
      const auto single = detail::plot_mask(group[i - 1], tags, size, effort.visits);
      for (std::size_t j = std::min(i, effort.plots); j > 0; --j) {
        const auto included = detail::combine_masks(law[j - 1], single);
        const auto p = detail::Real(j) / i;
        for (std::size_t mask = 0; mask < size; ++mask)
          law[j][mask] = (1 - p) * law[j][mask] + p * included[mask];
      }
    }
    all = detail::combine_masks(all, law.back());
  }
  Recovery result;
  result.missing_mask.resize(size);
  detail::Vector counts(priorities.size() + 1);
  detail::Real total = 0;
  for (std::size_t mask = 0; mask < size; ++mask) {
    result.missing_mask[size - 1 - mask] = detail::finite(all[mask]);
    counts[std::popcount(mask)] += all[mask];
    total += all[mask];
  }
  if (std::abs(total - 1) > 1e-9L) throw std::runtime_error("survey: unresolved probability mass");
  result.detected_count.assign(counts.begin(), counts.end());
  return result;
}
} // namespace ecology::survey
