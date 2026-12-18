// Bayesian calibration of class intensities and overdispersion from
// source totals, optionally including observed child partitions.
#pragma once

#include "counts.hpp"
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/optimisation/nelder_mead.hpp>
#include <tyche/bayes/mcmc.hpp>

namespace geography::disaggregation {

struct LogNormal {
  double median, log_sd;
};
struct Prior {
  std::vector<LogNormal> rates;
  LogNormal precision;
  std::optional<LogNormal> within{}; // omit to share one precision
};

struct Support {
  std::size_t records = 0, informative_splits = 0;
  std::size_t source_rank = 0, finest_rank = 0;
  std::vector<std::size_t> unseen;
};

namespace detail {
inline std::size_t exposure_rank(calx::linalg::Rectangular matrix) {
  for (std::size_t j = 0; j < matrix.cols; ++j) {
    double maximum = 0;
    for (std::size_t i = 0; i < matrix.rows; ++i)
      maximum = std::max(maximum, matrix(i, j));
    if (maximum > 0)
      for (std::size_t i = 0; i < matrix.rows; ++i)
        matrix(i, j) /= maximum;
  }
  return calx::linalg::qr(std::move(matrix), true, 1e-10).rank;
}

inline Support support(const std::vector<Record>& data, std::size_t dim) {
  Support result;
  result.records = data.size();
  std::size_t n = 0;
  for (const auto& r : data)
    n += std::max<std::size_t>(1, r.children.size());
  calx::linalg::Rectangular source(data.size(), dim), finest(n, dim);
  std::vector<bool> seen(dim);
  std::size_t k = 0;
  for (std::size_t i = 0; i < data.size(); ++i) {
    const auto& r = data[i];
    for (std::size_t j = 0; j < dim; ++j) {
      source(i, j) = r.source.exposure[j];
      if (source(i, j) > 0) seen[j] = true;
    }
    auto insert = [&](const Observation& item) {
      for (std::size_t j = 0; j < dim; ++j)
        finest(k, j) = item.exposure[j];
      ++k;
    };
    if (r.children.empty())
      insert(r.source);
    else {
      std::size_t positive_mass = 0;
      for (const auto& child : r.children) {
        insert(child);
        positive_mass += std::any_of(child.exposure.begin(), child.exposure.end(), positive);
      }
      if (positive_mass >= 2 && r.source.total > 1) ++result.informative_splits;
    }
  }
  result.source_rank = exposure_rank(std::move(source));
  result.finest_rank = exposure_rank(std::move(finest));
  for (std::size_t j = 0; j < dim; ++j)
    if (!seen[j]) result.unseen.push_back(j);
  return result;
}
} // namespace detail

// Coordinates centered at a local log-posterior mode, with the observed
// curvature factored as R^T R. This only changes proposal coordinates.
struct LocalScale {
  Vector mode;
  calx::linalg::Matrix root_precision;
  Vector to_log(std::span<const double> z) const {
    if (z.size() != mode.size() || mode.size() != root_precision.n)
      throw std::invalid_argument("disaggregation: wrong scaled dimension");
    auto x = calx::linalg::solve_upper(root_precision, z);
    for (std::size_t i = 0; i < x.size(); ++i)
      x[i] += mode[i];
    return x;
  }
  Vector to_scaled(Vector x) const {
    if (x.size() != mode.size() || mode.size() != root_precision.n)
      throw std::invalid_argument("disaggregation: wrong initial dimension");
    for (std::size_t i = 0; i < x.size(); ++i)
      x[i] -= mode[i];
    return calx::linalg::multiply(root_precision, x);
  }
};

class Calibration {
  std::vector<Record> data_;
  Vector centre_, sd_;
  std::size_t classes_;
  Support support_;

public:
  Calibration(std::vector<Record> records, const Prior& prior) : data_(std::move(records)), classes_(prior.rates.size()) {
    if (data_.empty() || !classes_) throw std::invalid_argument("disaggregation: require data and rate priors");
    auto append = [&](LogNormal x) {
      if (!detail::positive(x.median) || !detail::positive(x.log_sd))
        throw std::invalid_argument("disaggregation: invalid log-normal prior");
      centre_.push_back(std::log(x.median));
      sd_.push_back(x.log_sd);
    };
    for (auto x : prior.rates)
      append(x);
    append(prior.precision);
    if (prior.within) append(*prior.within);
    for (const auto& r : data_)
      detail::validate(r, classes_);
    support_ = detail::support(data_, classes_);
  }

  const Support& support() const { return support_; }
  std::size_t dimension() const { return centre_.size(); }
  const Vector& log_medians() const { return centre_; }

  // Coordinate order: log rates, log source precision and, if separate,
  // log conditional precision. The normal priors live on this scale.
  Parameters decode(std::span<const double> x) const {
    if (x.size() != dimension()) throw std::invalid_argument("disaggregation: wrong parameter dimension");
    Parameters p{Vector(classes_), std::exp(x[classes_])};
    for (std::size_t j = 0; j < classes_; ++j)
      p.rates[j] = std::exp(x[j]);
    if (dimension() > classes_ + 1) p.within = std::exp(x.back());
    detail::check(p, classes_);
    return p;
  }

  double log_density(std::span<const double> x) const {
    if (x.size() != dimension()) throw std::invalid_argument("disaggregation: wrong parameter dimension");
    double out = 0;
    for (std::size_t j = 0; j < dimension(); ++j) {
      if (!detail::positive(std::exp(x[j]))) return detail::impossible;
      const auto z = (x[j] - centre_[j]) / sd_[j];
      out -= .5 * z * z;
    }
    const auto p = decode(x);
    for (const auto& r : data_)
      out += detail::log_mass(r, p);
    return std::isfinite(out) ? out : detail::impossible;
  }

  LocalScale local_scale() const {
    const auto d = dimension();
    auto objective = [&](std::span<const double> x) { return -log_density(x); };
    calx::optimisation::NelderMeadOptions options;
    options.x_tolerance = 1.e-5;
    options.f_tolerance = 1.e-6;
    options.adaptive = true;
    for (auto s : sd_)
      options.initial_step.push_back(.1 * s);
    const auto fit = calx::optimisation::nelder_mead(objective, centre_, options);
    if (!fit.converged || !std::isfinite(fit.value))
      throw std::runtime_error("disaggregation: could not locate a finite mode for scaling");
    calx::linalg::Matrix hessian(d);
    for (std::size_t i = 0; i < d; ++i) {
      const double h = .001 * sd_[i];
      auto plus = fit.x, minus = fit.x;
      plus[i] += h;
      minus[i] -= h;
      hessian(i, i) = (objective(plus) + objective(minus) - 2 * fit.value) / (h * h);
      for (std::size_t j = 0; j < i; ++j) {
        const double k = .001 * sd_[j];
        plus[j] = minus[j] = fit.x[j] + k;
        const double upper = objective(plus) - objective(minus);
        plus[j] = minus[j] = fit.x[j] - k;
        const double lower = objective(plus) - objective(minus);
        hessian(i, j) = hessian(j, i) = (upper - lower) / (4 * h * k);
        plus[j] = minus[j] = fit.x[j];
      }
    }
    auto factor = calx::linalg::cholesky(hessian);
    if (!factor.positive_definite ||
        std::any_of(factor.l.a.begin(), factor.l.a.end(), [](double x) { return !std::isfinite(x); }))
      throw std::runtime_error("disaggregation: unreliable mode curvature, use unscaled chains");
    return {fit.x, calx::linalg::transpose(factor.l)};
  }

  tyche::bayes::Chains sample(tyche::bayes::McmcOptions options = {}, bool scale = true) const {
    if (options.init.empty() && !detail::positive(options.init_spread))
      throw std::invalid_argument("disaggregation: invalid initial spread");
    if (scale) {
      const auto transform = local_scale();
      for (auto& x : options.init)
        x = transform.to_scaled(x);
      tyche::bayes::Target target{
          dimension(), [&](std::span<const double> z) { return log_density(transform.to_log(z)); }, {}};
      auto chains = tyche::bayes::metropolis(target, options);
      for (auto& chain : chains.draws)
        for (auto& x : chain)
          x = transform.to_log(x);
      const auto diagnostics = tyche::bayes::diagnose(chains.draws);
      chains.mean = diagnostics.mean;
      chains.sd = diagnostics.sd;
      chains.ess = diagnostics.ess;
      chains.mcse = diagnostics.mcse;
      chains.rhat = diagnostics.rhat;
      return chains;
    }
    if (options.init.empty()) {
      for (std::size_t i = 0; i < options.chains; ++i) {
        calx::random::Stream rng(options.seed, static_cast<std::uint32_t>(i), 2, 0);
        auto init = centre_;
        for (std::size_t j = 0; j < dimension(); ++j)
          init[j] += rng.normal() * sd_[j] * options.init_spread;
        options.init.push_back(std::move(init));
      }
    }
    tyche::bayes::Target target{dimension(), [this](std::span<const double> x) { return log_density(x); }, {}};
    return tyche::bayes::metropolis(target, options);
  }

  Ensemble states(const tyche::bayes::Chains& chains, std::size_t stride = 1) const {
    if (!stride) throw std::invalid_argument("disaggregation: zero sample stride");
    std::vector<Draw> out;
    for (const auto& chain : chains.draws)
      for (std::size_t j = 0; j < chain.size(); ++j)
        if (j % stride == 0) out.push_back({decode(chain[j])});
    return Ensemble(std::move(out));
  }
};
} // namespace geography::disaggregation
