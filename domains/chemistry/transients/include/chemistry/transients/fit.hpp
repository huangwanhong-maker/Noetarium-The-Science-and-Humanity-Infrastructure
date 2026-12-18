// Bounded nonlinear fitting, local identifiability and nuisance-adjusted
// uncertainty for globally linked transient spectra.
#pragma once
#include <chemistry/transients/projection.hpp>
#include <calx/solvers/systems.hpp>
#include <optional>

namespace chemistry::transients {
struct Variable {
  std::size_t index; // lifetimes, sigma, time-zero coefficients
  double low, high;  // physical units, including for positive parameters
};
struct Options {
  bool absolute_sd = false;
  double linear_tolerance = 1e-11, rank_tolerance = 1e-9;
  double boundary_fraction = 1e-6;
  int iterations = 250;
};
struct Fit {
  Projection profile;
  std::vector<std::size_t> varied, at_limit;
  int iterations = 0;
  bool converged = false;
  std::size_t rank = 0, degrees_of_freedom = 0;
  double dispersion = 0;
  // Covariance follows varied order in the projection's log/absolute
  // coordinates. Withheld at a boundary, on rank loss or nonconvergence.
  std::optional<Matrix> covariance;
};
inline std::vector<double> parameters(const Model& m) {
  auto values = m.lifetimes;
  values.push_back(m.sigma);
  values.insert(values.end(), m.zero.begin(), m.zero.end());
  return values;
}
namespace detail {
inline void assign(Model& m, std::size_t j, double x) {
  auto n = m.lifetimes.size();
  if (j < n)
    m.lifetimes[j] = x;
  else if (j == n)
    m.sigma = x;
  else
    m.zero.at(j - n - 1) = x;
}

struct Transform {
  std::size_t index;
  double low, high;
  bool logarithmic;
  double initial;
  static double fraction(double z) {
    double exp = std::exp(-std::abs(z));
    return z < 0 ? exp / (1 + exp) : 1 / (1 + exp);
  }
  double parameter(double z) const {
    double v = std::lerp(low, high, fraction(z));
    return logarithmic ? std::exp(v) : v;
  }
  double slope(double z) const {
    const double f = fraction(z);
    return (high - low) * f * (1 - f);
  }
};
inline Transform transform(const Variable& var, const Model& m) {
  auto x = parameters(m);
  auto [j, lo, hi] = var;
  require(j < x.size() && std::isfinite(lo) && std::isfinite(hi) && lo < x[j] && x[j] < hi,
          "transient: initial value must be strictly inside the bounds");
  bool log = j <= m.lifetimes.size();
  double v = x[j];
  if (log) {
    require(lo > 0, "transient: nonpositive lifetime or width bound");
    lo = std::log(lo);
    hi = std::log(hi);
    v = std::log(v);
  }
  require(lo < v && v < hi && positive(hi - lo), "transient: indistinguishable or overflowing bounds");
  return {j, lo, hi, log, std::log(v - lo) - std::log(hi - v)};
}

inline void information(Fit& out, const Options& options) {
  auto& p = out.profile;
  const auto n = p.residual.size(), k = out.varied.size();
  auto total = p.bands.size() * p.model.columns() + k;
  require(n > total, "transient: no residual degrees of freedom");
  out.degrees_of_freedom = n - total;
  out.dispersion = options.absolute_sd ? 1 : p.sum_squares / (n - total);
  // Relative to the *unprojected* columns. A pure amplitude rescaling,
  // e.g. a time shift with only a late exponential tail, has zero rank.
  Rectangular reduced(n, k);
  for (std::size_t j = 0; j < k; ++j) {
    auto v = out.varied[j];
    if (p.direct_norms[v] == 0) continue;
    double norm = 0;
    for (std::size_t i = 0; i < n; ++i) {
      reduced(i, j) = p.sensitivity(i, v) / p.direct_norms[v];
      norm += reduced(i, j) * reduced(i, j);
    }
    if (std::sqrt(norm) <= options.rank_tolerance)
      for (std::size_t i = 0; i < n; ++i)
        reduced(i, j) = 0;
  }
  auto factor = calx::linalg::qr(std::move(reduced), true, options.rank_tolerance);
  out.rank = factor.rank;
  if (out.rank != k || !out.converged || !out.at_limit.empty()) return;
  auto cov = calx::linalg::normal_inverse(factor);
  for (std::size_t j = 0; j < k; ++j)
    for (std::size_t i = 0; i <= j; ++i) {
      auto c = out.dispersion * static_cast<long double>(cov(i, j)) / p.direct_norms[out.varied[i]] /
               p.direct_norms[out.varied[j]];
      if (!std::isfinite(c) || std::abs(c) > std::numeric_limits<double>::max()) return;
      cov(i, j) = cov(j, i) = static_cast<double>(c);
    }
  out.covariance = std::move(cov);
}
} // namespace detail

// Variables absent from the list stay fixed. Each active coordinate is
// optimized on a logit scale inside the specified physical bounds.
inline Fit fit(std::span<const Trace> data, const Model& seed, std::span<const Variable> variables, Options options = {}) {
  detail::require(options.rank_tolerance > 0 && options.rank_tolerance < 1 && options.iterations > 0 &&
                      options.boundary_fraction > 0 && options.boundary_fraction < .5,
                  "transient: invalid fitting options");
  Fit result;
  auto state = project(data, seed, options.linear_tolerance);
  const auto n = state.residual.size();
  detail::require(n > variables.size() + seed.columns() * data.size(), "transient: insufficient measurements");
  std::vector<detail::Transform> transforms;
  std::vector<double> initial;
  for (auto v : variables) {
    detail::require(std::find(result.varied.begin(), result.varied.end(), v.index) == result.varied.end(),
                    "transient: repeated optimization parameter");
    result.varied.push_back(v.index);
    transforms.push_back(detail::transform(v, seed));
    initial.push_back(transforms.back().initial);
  }
  result.converged = true;
  if (!variables.empty()) {
    auto last = initial;
    auto update = [&](const std::vector<double>& z) {
      if (last == z) return;
      auto model = seed;
      for (std::size_t i = 0; i < transforms.size(); ++i) {
        auto& x = transforms[i];
        detail::assign(model, x.index, detail::finite(x.parameter(detail::finite(z[i]))));
      }
      state = project(data, model, options.linear_tolerance);
      last = z;
    };
    auto residual = [&](const std::vector<double>& z) {
      try {
        update(z);
        return state.residual;
      } catch (const std::domain_error&) {
        // A trial may merge response columns. Reject this step.
      } catch (const std::overflow_error&) {
      }
      return std::vector<double>(n, std::numeric_limits<double>::infinity());
    };
    auto jacobian = [&](const std::vector<double>& z) {
      update(z);
      Rectangular j(n, transforms.size());
      for (std::size_t k = 0; k < transforms.size(); ++k) {
        auto slope = transforms[k].slope(z[k]);
        for (std::size_t i = 0; i < n; ++i)
          j(i, k) = detail::finite(state.jacobian(i, transforms[k].index) * slope);
      }
      return j;
    };
    calx::solvers::LeastSquaresOptions settings;
    settings.maximum_iterations = options.iterations;
    auto optimum = calx::solvers::levenberg_marquardt(residual, jacobian, initial, settings);
    update(optimum.x);
    result.iterations = optimum.iterations;
    result.converged = optimum.converged;
    for (std::size_t k = 0; k < transforms.size(); ++k) {
      auto f = detail::Transform::fraction(optimum.x[k]);
      if (std::min(f, 1 - f) <= options.boundary_fraction) result.at_limit.push_back(transforms[k].index);
    }
  }
  result.profile = std::move(state);
  detail::information(result, options);
  return result;
}

// Local joint covariance for any two spectral coefficient vectors, including
// dependence between different wavelengths induced by the shared parameters.
inline std::optional<Matrix> spectral_covariance(const Fit& fit, std::size_t first, std::size_t second) {
  auto& a = fit.profile.bands.at(first);
  auto& b = fit.profile.bands.at(second);
  if (!fit.covariance) return {};
  Matrix cross(a.amplitudes.size());
  for (std::size_t i = 0; i < cross.n; ++i)
    for (std::size_t j = 0; j < cross.n; ++j) {
      double c = first == second ? a.conditional(i, j) * fit.dispersion : 0;
      for (std::size_t k = 0; k < fit.varied.size(); ++k)
        for (std::size_t l = 0; l < fit.varied.size(); ++l)
          c += a.coupling(i, fit.varied[k]) * (*fit.covariance)(k, l) * b.coupling(j, fit.varied[l]);
      cross(i, j) = detail::finite(c);
    }
  return cross;
}

struct Prediction {
  double mean;
  std::optional<double> standard_error; // fitted mean, excludes new observation noise
};
inline Prediction predict(const Fit& fitted, std::size_t band, double time) {
  const auto& info = fitted.profile.bands.at(band);
  const auto& model = fitted.profile.model;
  const auto& c = info.amplitudes;
  Prediction result{evaluate(model, info.coordinate, time, c), {}};
  if (!fitted.covariance) return result;
  std::vector<Response> row(c.size());
  detail::basis(row, model, time, detail::center(model, info.coordinate));
  std::vector<double> gradient(model.parameters());
  detail::derivatives(model, info.coordinate, row, [&](auto i, auto j, double d) { gradient[j] += c[i] * d; });
  double variance = 0;
  for (std::size_t i = 0; i < c.size(); ++i) {
    for (std::size_t j = 0; j < c.size(); ++j)
      variance += row[i].value * info.conditional(i, j) * row[j].value * fitted.dispersion;
    for (auto j : fitted.varied)
      gradient[j] -= row[i].value * info.coupling(i, j);
  }
  for (std::size_t j = 0; j < fitted.varied.size(); ++j)
    for (std::size_t k = 0; k < fitted.varied.size(); ++k)
      variance += gradient[fitted.varied[j]] * (*fitted.covariance)(j, k) * gradient[fitted.varied[k]];
  if (variance >= 0 && std::isfinite(variance)) result.standard_error = std::sqrt(variance);
  return result;
}

// Hold one physical parameter fixed and re-optimize all remaining active
// coordinates from the same seed. A singular trial has no identifiable fit.
inline std::vector<std::optional<Fit>> sweep(std::span<const Trace> data, const Model& seed,
                                             std::span<const Variable> variables, std::size_t fixed,
                                             std::span<const double> values, Options options = {}) {
  detail::require(fixed < seed.parameters() && !values.empty(), "transient: invalid profile coordinate");
  std::vector<Variable> rest;
  for (auto v : variables)
    if (v.index != fixed) rest.push_back(v);
  std::vector<std::optional<Fit>> samples;
  for (auto x : values) {
    auto trial = seed;
    detail::assign(trial, fixed, x);
    try {
      samples.emplace_back(fit(data, trial, rest, options));
    } catch (const std::domain_error&) {
      samples.emplace_back();
    }
  }
  return samples;
}
} // namespace chemistry::transients
