// A finite frame of equal-area plot units. Stratified simple random sampling
// without replacement, paired measurements, and fixed external predictions.
// See analysis/README.md for the estimands and sampling assumptions.
#pragma once

#include <peira/small_areas/fay_herriot.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ecology::forest {

struct DensityPair {
  double opening = NAN, closing = NAN; // same stock measure per hectare on both dates
  static DensityPair single(double value) { return {value, value}; }
};

struct InventoryStratum {
  int id, region;
  std::size_t units;                   // number of finite-frame units, including sampled ones
  std::optional<DensityPair> map_mean; // over all units in this stratum
};

struct InventoryPlot {
  std::string id;
  int stratum;
  DensityPair field;
  std::optional<DensityPair> prediction; // map value over this very plot
};

struct StockEstimate {
  double per_ha, se_per_ha;
  double total, se_total;
};

struct PairedEstimate {
  StockEstimate opening, closing, change;
  double covariance_per_ha; // covariance of the two estimated means
};

struct InventoryEstimate {
  std::size_t units, plots;
  double area_ha;
  PairedEstimate direct;
  std::optional<PairedEstimate> assisted;
};

struct ForestInventory {
  InventoryEstimate overall;
  std::map<int, InventoryEstimate> regions, strata;
};

namespace estimation_detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}

inline std::size_t add(std::size_t n, std::size_t m) {
  require(m <= std::numeric_limits<std::size_t>::max() - n, "inventory: frame too large");
  return n + m;
}

inline double narrow(long double v) {
  require(std::isfinite(v) && std::abs(v) <= std::numeric_limits<double>::max(),
          "inventory: estimate outside numerical range");
  return static_cast<double>(v);
}

using Triple = std::array<long double, 3>;

inline Triple series(DensityPair p) {
  require(std::isfinite(p.opening) && std::isfinite(p.closing), "inventory: both dates required on the same support");
  return {p.opening, p.closing, static_cast<long double>(p.closing) - p.opening};
}

struct Moments {
  Triple mean{}, ss{};
  long double cross = 0;

  // Welford updates on the two dates and the paired change itself. Computing the
  // latter from variances minus twice the covariance can lose small changes.
  void observe(Triple x, std::size_t count) {
    const auto dx = x[0] - mean[0];
    for (std::size_t t = 0; t < 3; ++t) {
      const auto d = x[t] - mean[t];
      mean[t] += d / count;
      ss[t] += d * (x[t] - mean[t]);
    }
    cross += dx * (x[1] - mean[1]);
  }
};

struct Sample {
  std::size_t n = 0;
  Moments field, residual, prediction;
};

struct Sums {
  Triple total{}, variance{};
  long double covariance = 0;

  void accumulate(const Moments& sample, std::size_t n, std::size_t N, Triple offset = {}) {
    // N^2 (1 - n/N) s^2 / n, including the exact zero for a census.
    const long double f = n == N ? 0 : static_cast<long double>(N) * (N - n) / n / (n - 1);
    for (std::size_t t = 0; t < 3; ++t) {
      total[t] += N * (offset[t] + sample.mean[t]);
      variance[t] += f * sample.ss[t];
    }
    covariance += f * sample.cross;
  }

  PairedEstimate finish(std::size_t N, double unit_ha) const {
    const auto estimate = [&](std::size_t t) {
      const auto se = std::sqrt(variance[t]);
      return StockEstimate{narrow(total[t] / N), narrow(se / N), narrow(total[t] * unit_ha), narrow(se * unit_ha)};
    };
    return {estimate(0), estimate(1), estimate(2), narrow(covariance / N / N)};
  }
};

struct Aggregate {
  std::size_t plots = 0, units = 0;
  Sums direct, assisted;
  void include(const Sample& sample, const InventoryStratum& h) {
    plots = add(plots, sample.n);
    units = add(units, h.units);
    direct.accumulate(sample.field, sample.n, h.units);
    if (h.map_mean) {
      if (sample.n == h.units)
        assisted.accumulate(sample.field, sample.n, h.units);
      else
        assisted.accumulate(sample.residual, sample.n, h.units, series(*h.map_mean));
    }
  }
  InventoryEstimate finish(double unit_ha, bool mapped) const {
    InventoryEstimate result{units, plots, narrow(static_cast<long double>(units) * unit_ha),
                             direct.finish(units, unit_ha), std::nullopt};
    if (mapped) result.assisted = assisted.finish(units, unit_ha);
    return result;
  }
};
} // namespace estimation_detail

// Regions are unions of complete, independently sampled strata. Every selected
// unit has a field row, including zeros. A map must cover the entire frame.
inline ForestInventory stratified_inventory(std::span<const InventoryStratum> frame, std::span<const InventoryPlot> plots,
                                            double unit_ha) {
  using namespace estimation_detail;
  require(unit_ha > 0 && std::isfinite(unit_ha) && !frame.empty(),
          "inventory: positive unit area and nonempty frame required");
  const bool mapped = frame.front().map_mean.has_value();
  std::map<int, Sample> samples;
  for (const auto& h : frame) {
    require(h.units && samples.try_emplace(h.id).second, "inventory: unique nonempty strata required");
    require(h.map_mean.has_value() == mapped, "inventory: incomplete map frame");
    if (mapped) series(*h.map_mean);
  }
  std::set<std::string> ids;
  for (const auto& plot : plots) {
    const auto it = samples.find(plot.stratum);
    require(it != samples.end(), "inventory: plot outside frame");
    require(!plot.id.empty() && ids.insert(plot.id).second, "inventory: unique plot ID required");
    require(plot.prediction.has_value() == mapped, "inventory: missing or extraneous map value");
    auto& sample = it->second;
    auto y = series(plot.field);
    require(y[0] >= 0 && y[1] >= 0, "inventory: field stocks must be nonnegative");
    sample.field.observe(y, ++sample.n);
    if (mapped) {
      const auto x = series(*plot.prediction);
      sample.prediction.observe(x, sample.n);
      for (std::size_t t = 0; t < 3; ++t)
        y[t] -= x[t];
      sample.residual.observe(y, sample.n);
    }
  }
  ForestInventory result;
  Aggregate all;
  std::map<int, Aggregate> regions;
  for (const auto& h : frame) {
    const auto& sample = samples.at(h.id);
    require(sample.n <= h.units && (sample.n >= 2 || sample.n == h.units),
            "inventory: require at least two sampled plots or a census in each stratum");
    if (mapped && sample.n == h.units) {
      const auto mean = series(*h.map_mean);
      for (std::size_t t = 0; t < 2; ++t) {
        const auto a = sample.prediction.mean[t], b = mean[t];
        require(std::abs(a - b) <= 1e-10L * std::max({1.L, std::abs(a), std::abs(b)}),
                "inventory: census predictions disagree with frame map mean");
      }
    }
    Aggregate stratum;
    stratum.include(sample, h);
    result.strata.emplace(h.id, stratum.finish(unit_ha, mapped));
    regions[h.region].include(sample, h);
    all.include(sample, h);
  }
  result.overall = all.finish(unit_ha, mapped);
  for (const auto& [id, r] : regions)
    result.regions.emplace(id, r.finish(unit_ha, mapped));
  return result;
}

enum class Period { opening, closing, change };

struct RegionalEstimates {
  std::vector<int> region;            // aligned with all area-level arrays in fit
  peira::small_areas::FayHerriot fit; // per hectare, MSE in squared density units
};

// Region-specific direct estimates are independent under the nested design.
// This working area model treats plug-in design variances as known.
inline RegionalEstimates small_area_inventory(const ForestInventory& inventory, Period period,
                                              const std::map<int, std::vector<double>>& auxiliary = {},
                                              const peira::small_areas::Options& options = {}) {
  using estimation_detail::require;
  require(auxiliary.empty() || auxiliary.size() == inventory.regions.size(),
          "inventory: expected one auxiliary row per region");
  require(options.tolerance > 0 && std::isfinite(options.tolerance) && options.most > 0,
          "inventory: invalid fitting controls");
  std::vector<peira::small_areas::Area> areas;
  RegionalEstimates result;
  for (const auto& [id, r] : inventory.regions) {
    const auto row = auxiliary.find(id);
    require(auxiliary.empty() || row != auxiliary.end(), "inventory: unrecognised auxiliary region");
    std::vector<double> x;
    if (row != auxiliary.end()) x = row->second;
    for (const auto v : x)
      require(std::isfinite(v), "inventory: invalid region predictor");
    const StockEstimate* estimate = nullptr;
    switch (period) {
    case Period::opening:
      estimate = &r.direct.opening;
      break;
    case Period::closing:
      estimate = &r.direct.closing;
      break;
    case Period::change:
      estimate = &r.direct.change;
      break;
    default:
      throw std::invalid_argument("inventory: unknown period");
    }
    const double variance = estimate->se_per_ha * estimate->se_per_ha;
    require(std::isfinite(estimate->per_ha) && estimate->se_per_ha > 0 && variance > 0 && std::isfinite(variance),
            "inventory: small-area model requires positive finite sampling variances");
    result.region.push_back(id);
    areas.push_back({estimate->per_ha, variance, std::move(x)});
  }
  result.fit = peira::small_areas::fay_herriot(areas, options);
  return result;
}

struct PilotStratum {
  std::size_t units;
  double sd;               // pilot SD of field stock, change or fixed-map residual, per ha
  std::size_t minimum = 0; // zero uses min(2,units)
  std::size_t maximum = 0; // zero permits a census
};

struct Allocation {
  std::vector<std::size_t> plots; // input order
  double expected_se_per_ha;
};

// Exact integer allocation for equal plot costs. Each additional plot reduces
// variance by a decreasing amount, so taking the largest remaining gain is optimal.
inline Allocation allocate_plots(std::span<const PilotStratum> pilot, std::size_t budget) {
  using namespace estimation_detail;
  require(!pilot.empty(), "allocate_plots: empty pilot frame");
  Allocation result;
  std::size_t units = 0, required = 0, available = 0;
  std::vector<std::size_t> cap;
  std::priority_queue<std::pair<long double, std::size_t>> queue;
  const auto offer = [&](std::size_t i) {
    const long double n = result.plots[i];
    if (result.plots[i] < cap[i]) {
      const long double w = static_cast<long double>(pilot[i].units) * pilot[i].sd;
      queue.emplace(w / std::sqrt(n * (n + 1)), pilot.size() - 1 - i);
    }
  };
  for (std::size_t i = 0; i < pilot.size(); ++i) {
    const auto& h = pilot[i];
    require(h.units > 0 && h.sd >= 0 && std::isfinite(h.sd), "allocate_plots: invalid population or spread");
    const auto base = std::min<std::size_t>(2, h.units);
    const auto low = h.minimum ? h.minimum : base;
    const auto high = h.maximum ? h.maximum : h.units;
    require(base <= low && low <= high && high <= h.units, "allocate_plots: infeasible bounds");
    result.plots.push_back(low);
    cap.push_back(high);
    required = add(required, low);
    available = add(available, high);
    units = add(units, h.units);
    offer(i);
  }
  require(required <= budget && budget <= available, "allocate_plots: infeasible plot budget");
  for (auto n = required; n < budget; ++n) {
    const auto i = pilot.size() - 1 - queue.top().second;
    queue.pop();
    ++result.plots[i];
    offer(i);
  }
  long double variance = 0;
  for (std::size_t i = 0; i < pilot.size(); ++i) {
    const auto n = result.plots[i], N = pilot[i].units;
    const long double sd = pilot[i].sd;
    variance += static_cast<long double>(N) * (N - n) / n * sd * sd;
  }
  result.expected_se_per_ha = narrow(std::sqrt(variance) / units);
  return result;
}

} // namespace ecology::forest
