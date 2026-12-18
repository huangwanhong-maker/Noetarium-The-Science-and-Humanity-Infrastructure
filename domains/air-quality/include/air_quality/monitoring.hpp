// Area-wide air pollution from monitoring stations. See monitoring.md.
// Coordinates are projected distances, time averaging and concentration units
// must agree across all records. All variances are squared concentration units.
#pragma once

#include <calx/linalg/qr.hpp>
#include <tyche/spatial/conditioning.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace air_quality::monitoring {

struct Site {
  double x, y;
  std::vector<double> predictors; // land-use etc., intercept added internally
};
struct Reading {
  Site at;
  double value, noise_variance;
  std::size_t block; // preassigned spatial validation block
};
struct Cell {
  Site at;
  double population;
};

struct Covariance {
  double variance, major, minor, radians = 0; // exponential correlation lengths and angle from x

  double operator()(const Site& a, const Site& b) const {
    if (!(variance > 0 && major > 0 && minor > 0 && std::isfinite(variance + major + minor) && std::isfinite(radians)))
      throw std::invalid_argument("monitoring: invalid covariance");
    const double dx = a.x - b.x, dy = a.y - b.y, c = std::cos(radians), s = std::sin(radians);
    const double distance = std::hypot((c * dx + s * dy) / major, (c * dy - s * dx) / minor);
    if (!std::isfinite(distance)) throw std::invalid_argument("monitoring: invalid distance");
    return variance * std::exp(-distance);
  }
};

namespace detail {
inline void check(const Reading& r) {
  if (!(std::isfinite(r.value) && r.noise_variance >= 0 && std::isfinite(r.noise_variance)))
    throw std::invalid_argument("monitoring: invalid observation");
}
inline double dot(const std::vector<double>& a, const std::vector<double>& b) {
  return std::inner_product(a.begin(), a.end(), b.begin(), 0.);
}
inline std::vector<double> features(const Site& site, std::size_t p) {
  if (!(std::isfinite(site.x) && std::isfinite(site.y) && site.predictors.size() + 1 == p &&
        std::all_of(site.predictors.begin(), site.predictors.end(), [](double x) { return std::isfinite(x); })))
    throw std::invalid_argument("monitoring: inconsistent covariates or position");
  std::vector<double> design{1};
  design.insert(design.end(), site.predictors.begin(), site.predictors.end());
  return design;
}
} // namespace detail

inline double inverse_distance(std::span<const Reading> data, const Site& q, double power = 2) {
  if (data.empty() || !(power > 0 && std::isfinite(power))) throw std::invalid_argument("monitoring: invalid IDW model");
  double nearest = std::numeric_limits<double>::infinity();
  std::vector<double> distances;
  for (const auto& r : data) {
    detail::check(r);
    const double d = std::hypot(q.x - r.at.x, q.y - r.at.y);
    if (!std::isfinite(d)) throw std::invalid_argument("monitoring: nonfinite distance");
    nearest = std::min(nearest, d);
    distances.push_back(d);
  }
  double w = 0, sum = 0;
  for (std::size_t i = 0; i < data.size(); ++i) {
    const double weight = distances[i] == 0 ? 1 : std::pow(nearest / distances[i], power);
    sum += weight * data[i].value;
    w += weight;
  }
  return sum / w;
}

struct Estimate {
  double mean, variance;
};
struct Exposure {
  Estimate average;
  double population, expected_above; // expected population in cells above an explicit threshold
};

class Surface {
public:
  Surface(std::span<const Reading> data, Covariance covariance) : kernel_(covariance) {
    if (data.empty()) throw std::invalid_argument("monitoring: empty station network");
    const auto p = data.front().at.predictors.size() + 1;
    if (p > data.size()) throw std::invalid_argument("monitoring: underdetermined drift");
    design_.resize(p);
    for (const auto& row : data) {
      detail::check(row);
      const auto f = detail::features(row.at, p);
      if (row.noise_variance == 0 && !exact_.emplace(std::pair{row.at.x, row.at.y}, row).second)
        throw std::invalid_argument("monitoring: duplicate exact station");
      std::vector<double> k;
      for (const auto& site : sites_)
        k.push_back(kernel_(row.at, site));
      process_.observe(k, kernel_(row.at, row.at), row.noise_variance, row.value);
      sites_.push_back(row.at);
      for (std::size_t j = 0; j < p; ++j)
        design_[j].push_back(f[j]);
    }
    for (auto& x : design_)
      x = process_.whiten(x);
    const auto qr = calx::linalg::qr(calx::linalg::Rectangular::from_columns(design_));
    if (qr.rank != p) throw std::domain_error("monitoring: rank-deficient land-use predictors");
    beta_ = calx::linalg::least_squares(qr, process_.whitened());
    uncertainty_ = calx::linalg::normal_inverse(qr);
  }

  const std::vector<double>& coefficients() const { return beta_; }

  // Uncertainty for the latent field. Add observation noise when validating
  // against a future reading at this location.
  Estimate predict(const Site& q) const {
    const auto a = represent(q);
    return {a.mean, variance(q, a)};
  }
  double covariance(const Site& a, const Site& b) const { return cross(a, represent(a), b, represent(b)); }

  Exposure population(std::span<const Cell> cells, double threshold) const {
    if (!std::isfinite(threshold)) throw std::invalid_argument("monitoring: invalid threshold");
    const double total = population_size(cells);
    std::vector<Projection> projections;
    long double mean = 0, area_variance = 0, above = 0;
    for (std::size_t i = 0; i < cells.size(); ++i) {
      const auto& a = cells[i];
      projections.push_back(represent(a.at));
      const auto& pa = projections.back();
      const double v = variance(a.at, pa);
      const double probability =
          v == 0 ? double(pa.mean > threshold) : .5 * std::erfc((threshold - pa.mean) / std::sqrt(2 * v));
      const double w = a.population / total;
      mean += w * pa.mean;
      above += a.population * probability;
      area_variance += w * w * v;
      for (std::size_t j = 0; j < i; ++j) {
        const auto& b = cells[j];
        area_variance += 2 * w * (b.population / total) * cross(a.at, pa, b.at, projections[j]);
      }
    }
    return {{double(mean), checked_variance(double(area_variance))}, total, double(above)};
  }

  // Expected reduction of the population mean's variance if one additional
  // independent instrument is installed. No prospective reading is required.
  double gain(std::span<const Cell> cells, const Site& candidate, double noise_variance) const {
    if (!(noise_variance >= 0 && std::isfinite(noise_variance)))
      throw std::invalid_argument("monitoring: invalid candidate noise");
    const double total = population_size(cells);
    const auto q = represent(candidate);
    const double denominator = variance(candidate, q) + noise_variance;
    if (denominator == 0) return 0;
    long double cov = 0;
    for (const auto& cell : cells)
      cov += cell.population / total * cross(cell.at, represent(cell.at), candidate, q);
    return double(cov * cov / denominator);
  }

private:
  struct Projection {
    double mean;
    std::vector<double> whitened, residual;
  };
  Covariance kernel_;
  std::vector<Site> sites_;
  std::map<std::pair<double, double>, Reading> exact_;
  tyche::spatial::GaussianConditioning process_;
  std::vector<std::vector<double>> design_;
  std::vector<double> beta_;
  calx::linalg::Matrix uncertainty_;

  static double population_size(std::span<const Cell> cells) {
    double total = 0;
    for (const auto& cell : cells) {
      if (!(cell.population >= 0)) throw std::invalid_argument("monitoring: invalid cell population");
      total += cell.population;
    }
    if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("monitoring: invalid population total");
    return total;
  }
  Projection represent(const Site& q) const {
    auto f = detail::features(q, beta_.size());
    const auto it = exact_.find({q.x, q.y});
    if (it != exact_.end() && it->second.at.predictors == q.predictors) return {it->second.value, {}, {}};
    std::vector<double> k;
    for (const auto& site : sites_)
      k.push_back(kernel_(q, site));
    auto u = process_.whiten(k);
    for (std::size_t j = 0; j < f.size(); ++j)
      f[j] -= detail::dot(design_[j], u);
    const double mean = detail::dot(u, process_.whitened()) + detail::dot(f, beta_);
    if (!std::isfinite(mean)) throw std::domain_error("monitoring: nonfinite prediction");
    return {mean, std::move(u), std::move(f)};
  }
  double cross(const Site& a, const Projection& pa, const Site& b, const Projection& pb) const {
    // No uncertainty remains at observed locations with exact readings.
    if (pa.whitened.empty() || pb.whitened.empty()) return 0;
    double result = kernel_(a, b) - detail::dot(pa.whitened, pb.whitened);
    for (std::size_t i = 0; i < beta_.size(); ++i)
      for (std::size_t j = 0; j < beta_.size(); ++j)
        result += pa.residual[i] * uncertainty_(i, j) * pb.residual[j];
    return result;
  }
  double checked_variance(double v) const {
    if (!std::isfinite(v) || v < -1e-10 * kernel_.variance)
      throw std::domain_error("monitoring: unstable prediction variance");
    return std::max(0., v);
  }
  double variance(const Site& q, const Projection& a) const { return checked_variance(cross(q, a, q, a)); }
};

struct Validation {
  std::size_t folds;
  double kriging_rmse, idw_rmse, mean_error, standardized_rmse;
};

inline Validation validate_blocks(std::span<const Reading> data, Covariance covariance) {
  std::map<std::size_t, std::vector<Reading>> blocks;
  for (const auto& r : data)
    blocks[r.block].push_back(r);
  if (blocks.size() < 2) throw std::invalid_argument("monitoring: need at least two spatial blocks");
  double sse = 0, baseline = 0, bias = 0, normalized = 0;
  for (const auto& [block, held] : blocks) {
    std::vector<Reading> retained;
    for (const auto& r : data)
      if (r.block != block) retained.push_back(r);
    const Surface map(retained, covariance);
    for (const auto& r : held) {
      const auto q = map.predict(r.at);
      const double e = q.mean - r.value, b = inverse_distance(retained, r.at) - r.value;
      const double variance = q.variance + r.noise_variance;
      if (!(variance > 0)) throw std::domain_error("monitoring: deterministic held-out station");
      sse += e * e;
      baseline += b * b;
      bias += e;
      normalized += e * e / variance;
    }
  }
  const double n = double(data.size());
  return {blocks.size(), std::sqrt(sse / n), std::sqrt(baseline / n), bias / n, std::sqrt(normalized / n)};
}

} // namespace air_quality::monitoring
