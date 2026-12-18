// Discrete-return airborne lidar. Each complete pulse contributes exactly one
// first return, including single returns. The ground elevation is local to each echo.
#pragma once

#include <ecology/forest/canopy.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace ecology::forest {

struct LaserReturn {
  std::uint64_t pulse = 0;                                 // unique within the tile across flight lines and channels
  unsigned order = 0, count = 0;                           // one-based order, declared total
  double x = NAN, y = NAN, elevation = NAN, terrain = NAN; // local metres
};

struct LidarOptions {
  double cutoff = 2; // strict lower bound in metres above the terrain
  std::vector<double> probabilities{.25, .5, .75, .95};
  std::vector<double> layer_edges; // internal boundaries above cutoff, left closed
};

struct LidarMetrics {
  Grid grid;
  LidarOptions options;
  std::size_t pulses = 0, returns = 0, below_terrain = 0, canopy_returns = 0, occupied_cells = 0;
  double first_cover = NAN, all_cover = NAN; // ratios pooled across the tile
  std::vector<std::size_t> pulses_by_cell;
  std::vector<double> cover, maximum_height; // first ratio and maximum canopy return, NaN for no pulse
  double mean_height = NAN, sd_height = NAN; // canopy echoes only, population SD
  std::vector<double> quantiles;
  std::vector<std::size_t> layer_counts;
  double layer_entropy = NAN, effective_layers = NAN; // nats, exp(entropy)
};

namespace lidar_detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}

inline std::size_t bin(double x, double origin, double width, std::size_t n) {
  const double cell = std::floor((x - origin) / width);
  require(cell >= 0 && cell < static_cast<double>(n), "lidar: first returns must be inside the half-open grid");
  return static_cast<std::size_t>(cell);
}
} // namespace lidar_detail

// Sort echo indices to allow arbitrarily interleaved pulses. All echoes of one
// pulse belong to the cell in which its first echo lands, even at a grid edge.
inline LidarMetrics lidar_metrics(Grid grid, std::span<const LaserReturn> echoes, const LidarOptions& options = {}) {
  using lidar_detail::require;
  require(grid.nx > 0 && grid.ny > 0 && grid.nx <= std::numeric_limits<std::size_t>::max() / grid.ny && grid.cell > 0 &&
              std::isfinite(grid.cell) && std::isfinite(grid.x0) && std::isfinite(grid.y0),
          "lidar: invalid grid");
  require(std::isfinite(options.cutoff) && options.cutoff >= 0, "lidar: invalid canopy threshold");
  double previous = options.cutoff;
  for (const auto edge : options.layer_edges) {
    require(std::isfinite(edge) && edge > previous, "lidar: increasing finite edges above cutoff required");
    previous = edge;
  }
  for (const auto p : options.probabilities)
    require(p >= 0 && p <= 1, "lidar: invalid quantile");
  LidarMetrics r;
  r.grid = grid;
  r.options = options;
  const auto cells = grid.nx * grid.ny;
  r.returns = echoes.size();
  r.cover.assign(cells, NAN);
  r.maximum_height.assign(cells, NAN);
  r.pulses_by_cell.assign(cells, 0);
  r.quantiles.assign(options.probabilities.size(), NAN);
  r.layer_counts.assign(options.layer_edges.size() + 1, 0);

  std::vector<std::size_t> order(echoes.size());
  std::iota(order.begin(), order.end(), std::size_t{0});
  std::sort(order.begin(), order.end(), [&](std::size_t i, std::size_t j) {
    const auto& a = echoes[i];
    const auto& b = echoes[j];
    return std::tie(a.pulse, a.order) < std::tie(b.pulse, b.order);
  });

  std::size_t first_high = 0;
  std::vector<double> heights;
  long double mean = 0, m2 = 0;
  for (std::size_t i = 0; i < order.size();) {
    const auto& first = echoes[order[i]];
    const auto x = lidar_detail::bin(first.x, grid.x0, grid.cell, grid.nx);
    const auto y = lidar_detail::bin(first.y, grid.y0, grid.cell, grid.ny);
    const auto cell = grid.index(x, y);
    require(first.count >= 1 && first.count <= order.size() - i, "lidar: incomplete pulse");
    if (!r.pulses_by_cell[cell]++) {
      ++r.occupied_cells;
      r.cover[cell] = r.maximum_height[cell] = 0;
    }
    ++r.pulses;
    for (std::size_t k = 0; k < first.count; ++k) {
      const auto& echo = echoes[order[i + k]];
      require(echo.pulse == first.pulse && echo.count == first.count && echo.order == k + 1,
              "lidar: inconsistent count or repeated/missing echo");
      const double z = echo.elevation - echo.terrain;
      require(std::isfinite(z) && std::isfinite(echo.x) && std::isfinite(echo.y),
              "lidar: nonfinite echo or ground height");
      r.below_terrain += z < 0;
      if (z <= options.cutoff) continue;
      if (!k) {
        ++first_high;
        ++r.cover[cell];
      }
      r.maximum_height[cell] = std::max(r.maximum_height[cell], z);
      const auto edge = std::upper_bound(options.layer_edges.begin(), options.layer_edges.end(), z);
      ++r.layer_counts[static_cast<std::size_t>(edge - options.layer_edges.begin())];
      heights.push_back(z);
      const auto delta = z - mean;
      mean += delta / heights.size();
      m2 += delta * (z - mean);
    }
    i += first.count;
    require(i == order.size() || echoes[order[i]].pulse != first.pulse, "lidar: excess echoes for pulse");
  }
  for (std::size_t j = 0; j < cells; ++j)
    if (r.pulses_by_cell[j]) r.cover[j] /= static_cast<double>(r.pulses_by_cell[j]);
  r.canopy_returns = heights.size();
  if (r.pulses) {
    r.first_cover = static_cast<double>(first_high) / static_cast<double>(r.pulses);
    r.all_cover = static_cast<double>(r.canopy_returns) / static_cast<double>(r.returns);
  }
  if (!heights.empty()) {
    r.mean_height = static_cast<double>(mean);
    r.sd_height = static_cast<double>(std::sqrt(m2 / heights.size()));
    r.layer_entropy = 0;
    for (const auto n : r.layer_counts)
      if (n) {
        const double f = static_cast<double>(n) / static_cast<double>(heights.size());
        r.layer_entropy -= f * std::log(f);
      }
    r.effective_layers = std::exp(r.layer_entropy);
    std::sort(heights.begin(), heights.end());
    for (std::size_t j = 0; j < options.probabilities.size(); ++j) {
      const double pos = options.probabilities[j] * static_cast<double>(heights.size() - 1);
      const auto low = static_cast<std::size_t>(pos);
      r.quantiles[j] =
          std::lerp(heights[low], heights[std::min(low + 1, heights.size() - 1)], pos - static_cast<double>(low));
    }
  }
  return r;
}

struct LidarExposure {
  Exposure observed; // conditional on pulse coverage
  double unsurveyed_weight = 0;
  double full_mean_min = NAN, full_mean_max = NAN;
  std::vector<double> full_below_min, full_below_max;
};

// Complete the unobserved cells with 0 and 1 to bound population exposure.
// These bounds describe gaps in spatial support only.
inline LidarExposure lidar_exposure(const LidarMetrics& lidar, std::span<const double> weight,
                                    const std::vector<double>& thresholds) {
  using lidar_detail::require;
  require(lidar.cover.size() == weight.size() && weight.size() == lidar.pulses_by_cell.size(),
          "lidar_exposure: one weight per grid cell");
  for (double t : thresholds)
    require(t >= 0 && t <= 1, "lidar_exposure: invalid cover threshold");
  std::vector<double> observed_weight(weight.size());
  LidarExposure out;
  for (std::size_t i = 0; i < weight.size(); ++i) {
    require(weight[i] >= 0 && std::isfinite(weight[i]), "lidar_exposure: invalid weight");
    if (lidar.pulses_by_cell[i]) {
      require(lidar.cover[i] >= 0 && lidar.cover[i] <= 1, "lidar_exposure: invalid measured cover");
      observed_weight[i] = weight[i];
    } else
      out.unsurveyed_weight += weight[i];
  }
  out.observed = canopy_exposure(lidar.cover, observed_weight, thresholds);
  const double total = out.observed.weight + out.unsurveyed_weight;
  require(total > 0 && std::isfinite(total), "lidar_exposure: positive finite total weight required");
  const double share = out.observed.weight / total;
  out.full_mean_min = share * out.observed.mean;
  out.full_mean_max = std::min(1., out.full_mean_min + out.unsurveyed_weight / total);
  for (std::size_t j = 0; j < thresholds.size(); ++j) {
    const double lower = share * out.observed.share_below[j];
    out.full_below_min.push_back(lower);
    out.full_below_max.push_back(thresholds[j] == 0 ? 0 : std::min(1., lower + out.unsurveyed_weight / total));
    if (!out.observed.weight) out.observed.share_below[j] = NAN;
  }
  if (!out.observed.weight) out.observed.mean = NAN;
  return out;
}

} // namespace ecology::forest
