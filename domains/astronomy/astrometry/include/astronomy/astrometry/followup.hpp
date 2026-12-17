// Photometric follow-up of a bank of independently supplied ephemerides.
// See followup.md for the conditional depth and the joint null calibration.
#pragma once

#include <astronomy/astrometry/joint_orbit.hpp>
#include <calx/linalg/qr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <span>
#include <stdexcept>
#include <vector>

namespace astronomy::astrometry {

struct FollowupOptions {
  transits::Star star{};
  transits::QuadraticLimb limb = transits::SUNLIKE;
  double integration_step = 60;  // maximum interval between exposure midpoints, s
  bool linear_trends = true;     // separate intercepts and optional slopes by group
};

struct FluxBaseline {
  double epoch, flux, slope;  // flux + slope * (t - epoch), t in seconds
};

struct DepthFit {
  std::size_t trial;
  double depth, sigma, z;  // signed amplitude of (model flux - 1) / radius_ratio^2
  double chi_squared, null_chi_squared;
  std::size_t degrees_of_freedom;
  std::vector<FluxBaseline> baselines;
};

struct FollowupDetection {
  DepthFit best;
  double local_p;   // one prespecified trial
  double global_p;  // maximum over all observable trials
};

class TransitFollowup {
  using Vec = std::vector<double>;
  struct Shape {
    Vec weighted, unit;
    double sigma = 0;
  };

 public:
  // Only the schedule and errors are used here. Freeze the bank before using fluxes.
  TransitFollowup(std::span<const Photometry> schedule, std::span<const Companion> trials,
                  FollowupOptions options = {})
      : schedule_(schedule.begin(), schedule.end()), trends_(options.linear_trends) {
    const std::size_t n = schedule.size(), groups = joint_detail::groups(schedule);
    const std::size_t columns = trends_ ? 2 * groups : groups;
    if (n <= columns + 1 || trials.empty() || !(options.integration_step > 0) ||
        !std::isfinite(options.integration_step) || !options.limb.physical())
      throw std::invalid_argument("follow-up requires a schedule, trials, positive step and physical limb law");
    Vec low(groups, std::numeric_limits<double>::infinity()), high(groups, -std::numeric_limits<double>::infinity());
    std::vector<int> samples;
    for (const auto& row : schedule) {
      const double count = std::ceil(row.exposure / options.integration_step);
      if (!(row.exposure >= 0 && count <= std::numeric_limits<int>::max() && std::isfinite(1 / row.sigma)))
        throw std::invalid_argument("unrepresentable follow-up exposure or uncertainty");
      samples.push_back(std::max(1, static_cast<int>(count)));
      low[row.group] = std::min(low[row.group], row.t);
      high[row.group] = std::max(high[row.group], row.t);
    }
    calx::linalg::Rectangular base(n, columns);
    for (std::size_t g = 0; g < groups; ++g) {
      epoch_.push_back(std::midpoint(low[g], high[g]));
      span_.push_back(trends_ ? high[g] - low[g] : 1);
      if (!(span_[g] > 0 && std::isfinite(span_[g])))
        throw std::domain_error("group cannot constrain a photometric trend");
    }
    for (std::size_t i = 0; i < n; ++i) {
      const auto& p = schedule[i];
      base(i, p.group) = 1 / p.sigma;
      if (trends_) base(i, groups + p.group) = ((p.t - epoch_[p.group]) / span_[p.group]) / p.sigma;
    }
    baseline_ = calx::linalg::qr(std::move(base), true, 1e-12);
    if (baseline_.rank != columns) throw std::domain_error("rank deficient follow-up baselines");

    // After orthogonal rotation the first rank(A) coordinates contain the nuisance
    // fit. The remaining coordinates have independent unit variance under the null.
    for (const auto& p : trials) {
      const CompanionModel orbit(p, options.star);
      Shape shape;
      double norm = 0;
      for (std::size_t i = 0; i < n; ++i) {
        const auto& row = schedule[i];
        const double flux = orbit.flux(row.t, options.limb, row.exposure, samples[i]);
        const double x = (flux - 1) / (p.radius_ratio * p.radius_ratio) / row.sigma;
        norm = std::hypot(norm, x);
        shape.weighted.push_back(x);
      }
      if (!std::isfinite(norm)) throw std::domain_error("unrepresentable follow-up template");
      shape.unit = project(shape.weighted);
      double size = 0;
      for (double x : shape.unit) size = std::hypot(size, x);
      if (size > 1e-12 * norm) {
        shape.sigma = 1 / size;
        for (double& x : shape.unit) x /= size;
        ++usable_;
      }
      shapes_.push_back(std::move(shape));
    }
    if (!usable_) throw std::domain_error("no observable transit in the follow-up bank");
  }

  std::size_t usable_trials() const { return usable_; }
  bool observable(std::size_t trial) const { return shapes_.at(trial).sigma > 0; }
  double correlation(std::size_t i, std::size_t j) const {
    return std::clamp(dot(shape(i).unit, shape(j).unit), -1., 1.);
  }

  // A single Gaussian null realization drives every trial, including duplicates.
  // The maximum absolute score also calibrates simultaneous two-sided intervals.
  void calibrate(std::size_t draws, std::uint64_t seed) {
    if (!draws) throw std::invalid_argument("follow-up calibration requires positive draw count");
    std::mt19937_64 rng(seed);
    std::normal_distribution<double> noise;
    Vec z(schedule_.size() - baseline_.rank), maxima(draws), absolute(draws);
    for (std::size_t j = 0; j < draws; ++j) {
      for (double& x : z) x = noise(rng);
      maxima[j] = -std::numeric_limits<double>::infinity();
      for (const auto& s : shapes_) if (s.sigma > 0) {
        const double v = dot(z, s.unit);
        maxima[j] = std::max(maxima[j], v);
        absolute[j] = std::max(absolute[j], std::abs(v));
      }
    }
    std::sort(maxima.begin(), maxima.end());
    std::sort(absolute.begin(), absolute.end());
    maxima_ = std::move(maxima);
    absolute_ = std::move(absolute);
  }

  double global_p(double z) const {
    if (maxima_.empty()) throw std::logic_error("calibrate the follow-up bank first");
    if (!std::isfinite(z)) throw std::invalid_argument("nonfinite follow-up score");
    const auto above = maxima_.end() - std::lower_bound(maxima_.begin(), maxima_.end(), z);
    return (1. + static_cast<double>(above)) / (1. + static_cast<double>(maxima_.size()));
  }

  // Multiply each fixed-template sigma by this factor for simultaneous coverage
  // of the population projection coefficients, including the selected one.
  double simultaneous_radius(double alpha) const {
    if (absolute_.empty()) throw std::logic_error("calibrate the follow-up bank first");
    if (!(alpha > 0 && alpha < 1)) throw std::invalid_argument("follow-up alpha must be in (0,1)");
    const double k = std::ceil((1 - alpha) * (1. + static_cast<double>(absolute_.size())));
    if (k > static_cast<double>(absolute_.size())) throw std::domain_error("too few follow-up null draws for alpha");
    return absolute_[static_cast<std::size_t>(k) - 1];
  }

  DepthFit fit(std::span<const Photometry> light, std::size_t trial) const {
    const Vec y = weighted_flux(light);
    return estimate(y, project(y), trial);
  }

  FollowupDetection search(std::span<const Photometry> light) const {
    const Vec y = weighted_flux(light), projected = project(y);
    std::size_t winner = 0;
    double best = -std::numeric_limits<double>::infinity();
    for (std::size_t j = 0; j < shapes_.size(); ++j) if (observable(j)) {
      const double z = dot(projected, shapes_[j].unit);
      if (z > best) { best = z; winner = j; }
    }
    return {estimate(y, projected, winner), 0.5 * std::erfc(best / std::sqrt(2.)), global_p(best)};
  }

 private:
  const Shape& shape(std::size_t j) const {
    if (!observable(j)) throw std::domain_error("unobservable follow-up trial");
    return shapes_[j];
  }
  static double dot(const Vec& a, const Vec& b) {
    return std::inner_product(a.begin(), a.end(), b.begin(), 0.);
  }
  Vec project(const Vec& x) const {
    const Vec y = calx::linalg::apply_qt(baseline_, x);
    return Vec(y.begin() + static_cast<std::ptrdiff_t>(baseline_.rank), y.end());
  }
  Vec weighted_flux(std::span<const Photometry> light) const {
    if (light.size() != schedule_.size()) throw std::invalid_argument("follow-up schedule size changed");
    Vec y(light.size());
    for (std::size_t i = 0; i < light.size(); ++i) {
      const auto& p = light[i];
      const auto& q = schedule_[i];
      y[i] = (p.flux - 1) / q.sigma;
      if (p.t != q.t || p.exposure != q.exposure || p.sigma != q.sigma || p.group != q.group || !std::isfinite(y[i]))
        throw std::invalid_argument("follow-up requires finite flux and the original schedule and errors");
    }
    return y;
  }
  DepthFit estimate(Vec y, const Vec& projected, std::size_t j) const {
    const auto& s = shape(j);
    const double z = dot(s.unit, projected), depth = z * s.sigma;
    for (std::size_t i = 0; i < y.size(); ++i) y[i] -= depth * s.weighted[i];
    const auto b = calx::linalg::least_squares(baseline_, y);
    double chi2 = 0;
    for (std::size_t i = 0; i < projected.size(); ++i) {
      const double r = projected[i] - z * s.unit[i];
      chi2 += r * r;
    }
    DepthFit fit{j, depth, s.sigma, z, chi2, dot(projected, projected), projected.size() - 1, {}};
    for (std::size_t g = 0; g < epoch_.size(); ++g)
      fit.baselines.push_back({epoch_[g], 1 + b[g], trends_ ? b[epoch_.size() + g] / span_[g] : 0});
    return fit;
  }

  std::vector<Photometry> schedule_;
  bool trends_;
  Vec epoch_, span_, maxima_, absolute_;
  calx::linalg::Qr baseline_;
  std::vector<Shape> shapes_;
  std::size_t usable_ = 0;
};

}  // namespace astronomy::astrometry
