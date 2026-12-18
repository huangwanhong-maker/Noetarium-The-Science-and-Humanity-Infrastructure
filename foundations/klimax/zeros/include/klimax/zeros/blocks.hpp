// Repeat the full winding and isolation fit, omitting one block at a time.
#pragma once

#include "contour.hpp"

#include <cstdint>
#include <map>
#include <span>
#include <utility>

namespace klimax::zeros {

struct BlockZero {
  Root full;
  std::vector<Root> deleted;
  Complex bias;
  long double variance_real, covariance, variance_imag;
};

inline BlockZero block_zero(std::span<const Histogram> blocks, Probe probe, Box box, Options opt = {}) {
  if (blocks.size() < 2) throw std::invalid_argument("zeros: require at least two blocks");
  const auto sites = blocks.front().sites;
  const auto beta = blocks.front().reference_beta;
  std::uint64_t size = 0;
  for (const auto& h : blocks) {
    if (h.sites != sites || h.reference_beta != beta || h.bins.empty())
      throw std::invalid_argument("zeros: require matching ensembles and nonempty blocks");
    std::uint64_t observations = 0;
    for (auto b : h.bins) {
      if (!b.count || !std::isfinite(b.energy) || !std::isfinite(b.order))
        throw std::invalid_argument("zeros: invalid block observation");
      if (b.count > std::numeric_limits<std::uint64_t>::max() - observations)
        throw std::overflow_error("zeros: block count overflow");
      observations += b.count;
    }
    if (!observations || (size && observations != size))
      throw std::invalid_argument("zeros: require equal positive block sizes");
    size = observations;
  }
  auto fit = [&](std::size_t omit) {
    Histogram h{sites, beta, {}};
    // Compress repeated states before the many contour evaluations.
    // A count spanning multiple full-width bins remains exact.
    std::map<std::pair<double, double>, std::uint64_t> counts;
    for (std::size_t i = 0; i < blocks.size(); ++i) {
      if (i == omit) continue;
      for (auto b : blocks[i].bins) {
        auto& n = counts[{b.energy, b.order}];
        if (b.count > std::numeric_limits<std::uint64_t>::max() - n) {
          h.bins.push_back({b.energy, b.order, n});
          n = 0;
        }
        n += b.count;
      }
    }
    h.bins.reserve(h.bins.size() + counts.size());
    for (auto [key, n] : counts)
      h.bins.push_back({key.first, key.second, n});
    return isolate(Transform(h, probe), box, opt);
  };
  auto full = fit(blocks.size());
  std::vector<Root> roots;
  roots.reserve(blocks.size());
  detail::Sum x, y;
  for (std::size_t i = 0; i < blocks.size(); ++i) {
    roots.push_back(fit(i));
    const auto shift = roots.back().z - full.z;
    x.add(shift.real());
    y.add(shift.imag());
  }
  const long double count = blocks.size();
  auto mean = Complex(x.total(), y.total()) / count;
  detail::Sum xx, xy, yy;
  for (const auto& root : roots) {
    auto shift = root.z - full.z - mean;
    xx.add(shift.real() * shift.real());
    xy.add(shift.real() * shift.imag());
    yy.add(shift.imag() * shift.imag());
  }
  auto weight = (count - 1) / count;
  return {full,
          std::move(roots),
          {detail::finite((count - 1) * mean.real()), detail::finite((count - 1) * mean.imag())},
          xx.total() * weight,
          xy.total() * weight,
          yy.total() * weight};
}
} // namespace klimax::zeros
