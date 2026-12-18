// Free-energy profiles on a supplied partition. Use the measure of each
// cell explicitly, including radial, angular or other Jacobians as needed.
#pragma once

#include "fit.hpp"
#include <optional>

namespace molecular_science::reweighting {
struct Partition {
  std::vector<std::size_t> bin;
  Values measure;
};

// Intervals [left, right), final upper endpoint included. For a cyclic
// coordinate, wrap points into one interval before calling.
inline Partition histogram(View coordinate, View edges) {
  detail::check(coordinate, coordinate.size());
  detail::check(edges, edges.size());
  detail::require(edges.size() > 1, "reweighting: missing histogram edges");
  Partition p;
  for (std::size_t j = 1; j < edges.size(); ++j) {
    detail::require(edges[j] > edges[j - 1], "reweighting: unordered bin boundaries");
    p.measure.push_back(detail::number(static_cast<long double>(edges[j]) - edges[j - 1]));
  }
  for (double x : coordinate) {
    detail::require(x >= edges.front() && x <= edges.back(), "reweighting: observation outside partition");
    p.bin.push_back(std::upper_bound(edges.begin() + 1, edges.end() - 1, x) - (edges.begin() + 1));
  }
  return p;
}

struct Bin {
  std::size_t count;
  Support support; // within-bin conditional support
  Estimate log_probability;
  Estimate relative; // free energy relative to the reference cell
};
using Profile = std::vector<std::optional<Bin>>;

// Empty cells are absent. Conditional weights are formed in log space
// even when a cell's probability underflows in ordinary arithmetic.
inline Profile profile(const Ensemble& fit, View reduced, const Partition& p, std::size_t reference) {
  const auto k = p.measure.size(), n = fit.origin().size();
  detail::require(p.bin.size() == n && reference < k, "reweighting: invalid partition or reference");
  detail::check(p.measure, k);
  for (double m : p.measure)
    detail::require(m > 0, "reweighting: invalid cell measure");
  std::vector<std::vector<std::size_t>> cells(k);
  for (std::size_t j = 0; j < n; ++j) {
    detail::require(p.bin[j] < k, "reweighting: unknown cell");
    cells[p.bin[j]].push_back(j);
  }
  detail::require(!cells[reference].empty(), "reweighting: unsupported reference bin");
  const auto target = fit.target(reduced);
  Profile out(k);
  for (std::size_t i = 0; i < k; ++i) {
    const auto& bin = cells[i];
    if (bin.empty()) continue;
    Values logs, weights;
    for (auto j : bin)
      logs.push_back(target.log_probability[j]);
    const auto logp = detail::normalize(logs, weights);
    Values direct(n);
    for (std::size_t j = 0; j < bin.size(); ++j)
      direct[bin[j]] = weights[j];
    auto support = fit.support(direct);
    for (std::size_t j = 0; j < n; ++j)
      direct[j] -= target.probability[j];
    out[i] = Bin{bin.size(), std::move(support), fit.propagate(logp, std::move(direct)), {}};
  }
  for (std::size_t i = 0; i < k; ++i)
    if (out[i]) {
      auto df = difference(out[reference]->log_probability, out[i]->log_probability);
      df.value =
          detail::number(static_cast<long double>(df.value) + (std::log(p.measure[i]) - std::log(p.measure[reference])));
      out[i]->relative = std::move(df);
    }
  return out;
}
} // namespace molecular_science::reweighting
