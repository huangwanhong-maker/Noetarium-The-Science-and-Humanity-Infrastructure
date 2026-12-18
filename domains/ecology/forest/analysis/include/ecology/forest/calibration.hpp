// Plot-level power model for positive aboveground dry biomass density.
// Validation holds out whole field blocks and always refits the smearing factor.
#pragma once

#include <ecology/forest/lidar.hpp>
#include <tyche/regression/linear.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ecology::forest {

struct LidarPredictors {
  double height95_m, first_cover;
  double cutoff_m, cell_m;
  std::size_t nx, ny, pulses, observed_cells;
};

inline LidarPredictors lidar_predictors(const LidarMetrics& r) {
  const auto& p = r.options.probabilities;
  const auto it = std::find(p.begin(), p.end(), .95);
  if (it == p.end() || p.size() != r.quantiles.size() || !r.canopy_returns || !(r.first_cover > 0))
    throw std::invalid_argument("lidar_predictors: canopy p95 and positive first-return cover required");
  return {r.quantiles[static_cast<std::size_t>(it - p.begin())],
          r.first_cover,
          r.options.cutoff,
          r.grid.cell,
          r.grid.nx,
          r.grid.ny,
          r.pulses,
          r.occupied_cells};
}

struct BiomassPlot {
  std::string id;
  int block; // independent field block or validation fold, assigned before fitting
  LidarPredictors canopy;
  double aboveground_Mg_ha;
};

struct CoverageRule {
  std::size_t minimum_pulses = 1;
  double minimum_cell_fraction = 1;
};

struct BiomassPrediction {
  double geometric, mean; // exp(fitted log density), and after Duan smearing, Mg/ha
  double leverage;
  bool outside_range; // marginal predictor ranges only
};

struct BiomassError {
  std::size_t plots = 0, outside_range = 0;
  double bias = 0, mae = 0, rmse = 0, geometric_bias = 0; // errors are prediction minus field
};

struct BiomassValidation {
  std::vector<BiomassPrediction> predictions; // input order
  BiomassError pooled;
  std::map<int, BiomassError> by_block;
};

namespace calibration_detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}

inline BiomassValidation score(std::span<const BiomassPlot> test, std::vector<BiomassPrediction> fitted) {
  require(!test.empty(), "biomass: validation plots required");
  BiomassValidation v;
  std::set<std::string> ids;
  for (std::size_t i = 0; i < test.size(); ++i) {
    const auto y = test[i].aboveground_Mg_ha;
    require(y >= 0 && std::isfinite(y), "biomass: invalid validation stock");
    require(!test[i].id.empty() && ids.insert(test[i].id).second, "biomass: duplicate or missing validation ID");
    const auto d = fitted[i].mean - y;
    for (auto* r : {&v.pooled, &v.by_block[test[i].block]}) {
      ++r->plots;
      r->outside_range += fitted[i].outside_range;
      r->bias += d;
      r->mae += std::abs(d);
      r->rmse = std::hypot(r->rmse, d);
      r->geometric_bias += fitted[i].geometric - y;
    }
  }
  const auto finish = [](BiomassError& e) {
    const double n = static_cast<double>(e.plots);
    e.bias /= n;
    e.geometric_bias /= n;
    e.mae /= n;
    e.rmse /= std::sqrt(n);
    require(std::isfinite(e.mae) && std::isfinite(e.rmse) && std::isfinite(e.geometric_bias),
            "biomass: validation overflow");
  };
  finish(v.pooled);
  for (auto& [id, b] : v.by_block)
    finish(b);
  v.predictions = std::move(fitted);
  return v;
}
} // namespace calibration_detail

class BiomassModel {
  CoverageRule rule_;
  LidarPredictors support_{};
  std::set<std::string> ids_;
  std::set<int> blocks_;
  tyche::regression::LinearFit fit_;
  double min_height_ = INFINITY, max_height_ = 0, min_cover_ = 1, max_cover_ = 0, smear_ = 0;

  void check(const LidarPredictors& x) const {
    using calibration_detail::require;
    require(x.height95_m > x.cutoff_m && x.cutoff_m >= 0 && std::isfinite(x.height95_m) && x.first_cover > 0 &&
                x.first_cover <= 1,
            "biomass: positive canopy predictors required");
    require(x.cell_m > 0 && std::isfinite(x.cell_m) && x.nx && x.ny &&
                x.nx <= std::numeric_limits<std::size_t>::max() / x.ny && x.nx == support_.nx && x.ny == support_.ny &&
                x.cell_m == support_.cell_m && x.cutoff_m == support_.cutoff_m,
            "biomass: use the same grid dimensions, resolution and cutoff");
    const auto cells = x.nx * x.ny;
    require(x.observed_cells <= cells && x.pulses >= x.observed_cells && x.pulses >= rule_.minimum_pulses &&
                static_cast<double>(x.observed_cells) / static_cast<double>(cells) >= rule_.minimum_cell_fraction,
            "biomass: insufficient or inconsistent lidar sampling");
  }

public:
  explicit BiomassModel(std::span<const BiomassPlot> training, CoverageRule rule = {}) : rule_(rule) {
    using calibration_detail::require;
    require(training.size() > 3, "biomass: need residual degrees of freedom");
    require(rule.minimum_pulses && rule.minimum_cell_fraction > 0 && rule.minimum_cell_fraction <= 1,
            "biomass: invalid support rule");
    support_ = training.front().canopy;
    std::vector<double> h, c, y;
    for (const auto& plot : training) {
      require(!plot.id.empty() && ids_.insert(plot.id).second, "biomass: unique training plot IDs required");
      blocks_.insert(plot.block);
      require(plot.aboveground_Mg_ha > 0 && std::isfinite(plot.aboveground_Mg_ha),
              "biomass: positive training density required");
      const auto& x = plot.canopy;
      check(x);
      min_height_ = std::min(min_height_, x.height95_m);
      max_height_ = std::max(max_height_, x.height95_m);
      min_cover_ = std::min(min_cover_, x.first_cover);
      max_cover_ = std::max(max_cover_, x.first_cover);
      h.push_back(std::log(x.height95_m));
      c.push_back(std::log(x.first_cover));
      y.push_back(std::log(plot.aboveground_Mg_ha));
    }
    fit_ = tyche::regression::ols(tyche::regression::design_matrix({h, c}), y);
    for (double r : fit_.residuals)
      smear_ += std::exp(r) / static_cast<double>(training.size());
    require(smear_ > 0 && std::isfinite(smear_), "biomass: invalid retransformation");
  }

  const tyche::regression::LinearFit& log_fit() const { return fit_; }
  double smear() const { return smear_; }

  BiomassPrediction predict(const LidarPredictors& x) const {
    check(x);
    const std::array z{1., std::log(x.height95_m), std::log(x.first_cover)};
    double fitted = 0, leverage = 0;
    for (std::size_t i = 0; i < z.size(); ++i) {
      fitted += z[i] * fit_.beta[i];
      for (std::size_t j = 0; j < z.size(); ++j)
        leverage += z[i] * fit_.xtx_inverse(i, j) * z[j];
    }
    const double geometric = std::exp(fitted);
    calibration_detail::require(geometric > 0 && std::isfinite(geometric * smear_) && std::isfinite(leverage),
                                "biomass: prediction outside numerical range");
    return {geometric, geometric * smear_, leverage,
            x.height95_m < min_height_ || x.height95_m > max_height_ || x.first_cover < min_cover_ ||
                x.first_cover > max_cover_};
  }

  BiomassValidation validate(std::span<const BiomassPlot> external) const {
    std::vector<BiomassPrediction> estimates;
    for (const auto& p : external) {
      calibration_detail::require(!ids_.contains(p.id) && !blocks_.contains(p.block),
                                  "biomass: validation plot or block overlaps calibration");
      estimates.push_back(predict(p.canopy));
    }
    return calibration_detail::score(external, std::move(estimates));
  }
};

// Spatial transfer diagnostic. Whole blocks are omitted from all fitted steps.
// Block labels must be defined independently of the held-out observations.
inline BiomassValidation leave_block_out(std::span<const BiomassPlot> plots, CoverageRule rule = {}) {
  std::map<int, std::vector<std::size_t>> blocks;
  for (std::size_t i = 0; i < plots.size(); ++i)
    blocks[plots[i].block].push_back(i);
  calibration_detail::require(blocks.size() >= 2, "biomass: two or more field blocks required");
  std::vector<BiomassPrediction> estimates(plots.size());
  for (const auto& [block, indices] : blocks) {
    std::vector<BiomassPlot> training;
    for (const auto& p : plots)
      if (p.block != block) training.push_back(p);
    const BiomassModel fit(training, rule);
    for (const auto i : indices)
      estimates[i] = fit.predict(plots[i].canopy);
  }
  return calibration_detail::score(plots, std::move(estimates));
}

} // namespace ecology::forest
