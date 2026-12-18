// Connectivity curves with missing observations and exchangeable blocks.
#pragma once

#include "patches.hpp"
#include <calx/random/stream.hpp>
#include <map>
#include <numeric>

namespace geography::landscape {

struct Bounds {
  double threshold;
  pc::Clusters observed, completed;
};

namespace detail {
struct Order {
  std::vector<std::size_t> sites, levels, unknown;
  Order(Frame f, const Field& field, std::span<const double> thresholds) {
    if (f.grid().size() != field.size() || thresholds.empty()) throw std::invalid_argument("field or threshold extent");
    for (std::size_t i = 0; i < field.size(); ++i) {
      if (field[i] && !std::isfinite(*field[i])) throw std::invalid_argument("nonfinite observation");
      (field[i] ? sites : unknown).push_back(i);
    }
    std::sort(sites.begin(), sites.end(), [&](auto i, auto j) { return *field[i] > *field[j]; });
    for (std::size_t k = 0; k < thresholds.size(); ++k) {
      if (!std::isfinite(thresholds[k])) throw std::invalid_argument("nonfinite threshold");
      levels.push_back(k);
    }
    std::sort(levels.begin(), levels.end(), [&](auto i, auto j) { return thresholds[i] > thresholds[j]; });
  }
};
} // namespace detail

// Two simultaneous fits. With a fixed denominator, site mass, maximum mass,
// connected pairs and crossings are bounded. Patch count and edge length are not.
inline std::vector<Bounds> bounds(Frame f, const Field& field, std::span<const double> thresholds) {
  detail::Order order(f, field, thresholds);
  pc::Lattice observed(f.grid()), completed(f.grid());
  for (auto i : order.unknown)
    completed.add(i);
  std::vector<Bounds> result(thresholds.size());
  std::size_t k = 0;
  for (auto j : order.levels) {
    while (k < order.sites.size() && *field[order.sites[k]] >= thresholds[j]) {
      auto i = order.sites[k++];
      observed.add(i);
      completed.add(i);
    }
    result[j] = {thresholds[j], observed.counts(), completed.counts()};
  }
  return result;
}

struct Blocks {
  std::size_t rows = 1, columns = 1;
  // Optional stratum per block in block row-major order.
  std::vector<std::size_t> strata;
};

struct TestPoint {
  double threshold;
  double observed, pooled_mean, pooled_sd; // pair probabilities
  double standardized;                     // zero for a constant column
  double pointwise_p, adjusted_p;
};

struct Test {
  std::vector<TestPoint> curve;
  std::size_t movable_blocks, movable_sites;
  double global_p;
};

namespace detail {
// The permutation carries each observation to its destination, so a single
// sorted order is valid across the whole experiment. Blocks are never rotated.
class Permutations {
  std::vector<std::vector<std::size_t>> groups_;
  std::vector<std::size_t> origins_;
  std::size_t stride_, rows_, cols_;

public:
  std::size_t movable_blocks = 0, movable_sites = 0;
  Permutations(Frame f, const Field& field, const Blocks& b) : stride_(f.columns), rows_(b.rows), cols_(b.columns) {
    if (!rows_ || !cols_ || f.rows % rows_ || f.columns % cols_) throw std::invalid_argument("blocks must tile the frame");
    const auto across = f.columns / cols_;
    const auto n = across * (f.rows / rows_);
    if (!b.strata.empty() && b.strata.size() != n) throw std::invalid_argument("block strata extent");
    std::map<std::pair<std::size_t, std::vector<std::uint8_t>>, std::vector<std::size_t>> dict;
    for (std::size_t i = 0; i < n; ++i) {
      auto start = i / across * rows_ * stride_ + i % across * cols_;
      std::vector<std::uint8_t> pattern;
      bool any = false;
      for (std::size_t y = 0; y < rows_; ++y)
        for (std::size_t x = 0; x < cols_; ++x) {
          bool observed = field[start + y * stride_ + x].has_value();
          pattern.push_back(observed);
          any |= observed;
        }
      if (any) dict[{b.strata.empty() ? 0 : b.strata[i], std::move(pattern)}].push_back(start);
    }
    for (auto& [key, group] : dict) {
      if (group.size() < 2) continue;
      movable_blocks += group.size();
      movable_sites += group.size() * std::count(key.second.begin(), key.second.end(), 1);
      groups_.push_back(std::move(group));
    }
  }

  void shuffle(std::span<std::size_t> dst, calx::random::Stream& stream) {
    for (const auto& group : groups_) {
      origins_ = group;
      for (auto k = origins_.size(); k > 1; --k)
        std::swap(origins_[k - 1], origins_[stream.below(k)]);
      for (std::size_t i = 0; i < group.size(); ++i)
        for (std::size_t y = 0; y < rows_; ++y)
          for (std::size_t x = 0; x < cols_; ++x) {
            const auto offset = y * stride_ + x;
            dst[group[i] + offset] = origins_[i] + offset;
          }
    }
  }
};
} // namespace detail

// One-sided test for unusually high connectivity, searching a specified list
// of thresholds. Every curve participates equally in centering and scaling.
inline Test randomization(Frame f, const Field& field, std::span<const double> thresholds, const Blocks& blocks,
                          std::size_t draws, std::uint64_t seed) {
  detail::Order order(f, field, thresholds);
  if (!draws || draws >= std::numeric_limits<std::uint32_t>::max())
    throw std::invalid_argument("invalid randomization count");
  detail::Permutations perm(f, field, blocks);
  const auto n = field.size(), m = draws + 1;
  std::vector<std::size_t> dst(n);
  std::iota(dst.begin(), dst.end(), 0);
  std::vector<std::vector<std::uint64_t>> series(thresholds.size(), std::vector<std::uint64_t>(m));
  for (std::size_t sample = 0; sample < m; ++sample) {
    if (sample) {
      calx::random::Stream stream(seed, 0x4c414e44u, 0, std::uint32_t(sample));
      perm.shuffle(dst, stream);
    }
    pc::Lattice lattice(f.grid());
    std::size_t k = 0;
    for (auto j : order.levels) {
      while (k < order.sites.size() && *field[order.sites[k]] >= thresholds[j])
        lattice.add(dst[order.sites[k++]]);
      series[j][sample] = lattice.counts().sum_squares;
    }
  }
  Test out{{}, perm.movable_blocks, perm.movable_sites, 1};
  const double pairs = double(detail::square(n));
  std::vector<double> maximum(m, -std::numeric_limits<double>::infinity());
  for (std::size_t j = 0; j < thresholds.size(); ++j) {
    const auto& values = series[j];
    const auto low = *std::min_element(values.begin(), values.end());
    long double mean = 0, var = 0;
    std::size_t tail = 0;
    for (auto x : values) {
      mean += x - low;
      tail += x >= values[0];
    }
    mean /= m;
    for (auto x : values) {
      const auto d = (x - low) - mean;
      var += d * d;
    }
    const auto sd = std::sqrt(var / (m - 1));
    auto z = [&](std::size_t r) { return sd ? double(((values[r] - low) - mean) / sd) : 0.; };
    // Constant levels carry no evidence and must not raise a negative maximum.
    if (sd)
      for (std::size_t r = 0; r < m; ++r)
        maximum[r] = std::max(maximum[r], z(r));
    out.curve.push_back(
        {thresholds[j], values[0] / pairs, double((mean + low) / pairs), double(sd / pairs), z(0), double(tail) / m, 1.});
  }
  if (!std::isfinite(maximum[0])) return out;
  std::sort(maximum.begin() + 1, maximum.end());
  auto tail = [&](double z) {
    return double(1 + (maximum.end() - std::lower_bound(maximum.begin() + 1, maximum.end(), z))) / m;
  };
  for (auto& point : out.curve)
    if (point.pooled_sd > 0) point.adjusted_p = tail(point.standardized);
  out.global_p = tail(maximum.front());
  return out;
}
} // namespace geography::landscape
