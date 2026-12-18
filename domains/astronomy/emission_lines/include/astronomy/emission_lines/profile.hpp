// Solve the signed nuisance coefficients and nonnegative integrated line
// fluxes at a specified redshift and intrinsic dispersion.
#pragma once

#include "instrument.hpp"
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/random/stream.hpp>
#include <tyche/regression/nnls.hpp>

#include <optional>
#include <span>

namespace astronomy::emission_lines {

enum class Support { ok, insufficient_response, rank_deficient };

struct Profile {
  double z = 0, dispersion_mps = 0;
  Support support = Support::ok;
  Vector captured, flux;  // catalog order, flux only present for supported trials
  double improvement = 0; // chi-square reduction from adding the families
  bool valid() const { return support == Support::ok && !flux.empty(); }
};

struct ArmFit {
  Vector coefficients;           // Legendre in increasing order, then user columns
  Vector continuum, lines;       // mean densities including masked bins
  Vector residuals, innovations; // in error units, active bins only
  double chi_squared = 0;
};

struct LocalCovariance {
  // [q, intrinsic variance, positive family fluxes in active order].
  calx::linalg::Matrix matrix;
  std::vector<std::size_t> active;
  double shift_error() const { return std::sqrt(matrix(0, 0)); }
  double variance_error() const { return std::sqrt(matrix(1, 1)); }
  std::optional<std::size_t> index(std::size_t family) const {
    auto it = std::find(active.begin(), active.end(), family);
    if (it == active.end()) return {};
    return 2 + (it - active.begin());
  }
};

struct Estimate {
  double value, error;
};

struct Fit {
  Profile profile;
  std::vector<ArmFit> arms;
  std::size_t used_bins = 0, nuisance_count = 0;
  double chi_squared = 0;
  std::optional<LocalCovariance> covariance;

  // Conditional on this identification and active set. No symmetric
  // dispersion error at zero, see profile_intervals for boundary fits.
  std::optional<double> redshift_error() const {
    if (!covariance) return {};
    return (1 + profile.z) * covariance->shift_error() / c_mps;
  }
  std::optional<double> dispersion_error() const {
    if (!covariance || profile.dispersion_mps == 0) return {};
    return covariance->variance_error() / (2 * profile.dispersion_mps);
  }
  std::optional<Estimate> flux(std::size_t family) const {
    if (!covariance) return {};
    auto i = covariance->index(family);
    if (!i) return {};
    return Estimate{profile.flux.at(family), std::sqrt(covariance->matrix(*i, *i))};
  }
  std::optional<Estimate> log10_ratio(std::size_t numerator, std::size_t denominator) const {
    if (!covariance) return {};
    const auto i = covariance->index(numerator), j = covariance->index(denominator);
    if (!i || !j) return {};
    const double a = profile.flux.at(numerator), b = profile.flux.at(denominator);
    const auto& m = covariance->matrix;
    const double variance = m(*i, *i) / a / a + m(*j, *j) / b / b - 2 * m(*i, *j) / a / b;
    return Estimate{std::log10(a) - std::log10(b), std::sqrt(std::max(0.0, variance)) / std::numbers::ln10};
  }
};

namespace detail {
using calx::linalg::Rectangular;
inline double norm(std::span<const double> a) {
  double s = 0;
  for (double v : a)
    s += v * v;
  if (!std::isfinite(s)) throw std::overflow_error("emission_lines: column or residual too large");
  return std::sqrt(s);
}

inline Vector normalise(Rectangular& a) {
  Vector scales(a.cols);
  for (std::size_t j = 0; j < a.cols; ++j) {
    const double scale = norm(a.column(j));
    if (scale == 0) return {};
    scales[j] = scale;
    for (std::size_t i = 0; i < a.rows; ++i)
      a(i, j) /= scale;
  }
  return scales;
}

struct Window {
  Arm arm;
  Instrument instrument;
  std::vector<std::size_t> indices, row;
  Rectangular basis;
  calx::linalg::Qr nuisance;
  Vector scales, data;
  calx::linalg::SymmetricBand whitening_factor;

  void prepare_noise() {
    const auto p = arm.correlations.size();
    if (!p) return;
    if (p >= arm.bins.size()) throw std::invalid_argument("emission_lines: invalid correlation bandwidth");
    for (std::size_t d = 1; d <= p; ++d)
      if (arm.correlations[d - 1].size() != arm.bins.size() - d)
        throw std::invalid_argument("emission_lines: wrong correlation diagonal length");
    // Factor the observed marginal covariance after removing masked
    // rows and columns. Their original distances still determine lag.
    calx::linalg::SymmetricBand matrix(indices.size(), std::min(p, indices.size() - 1));
    for (std::size_t i = 0; i < indices.size(); ++i) {
      matrix(i, i) = 1;
      for (std::size_t k = i > matrix.p ? i - matrix.p : 0; k < i; ++k) {
        const auto d = indices[i] - indices[k];
        if (d <= p) {
          const double r = arm.correlations[d - 1][indices[k]];
          if (!(std::abs(r) < 1)) throw std::invalid_argument("emission_lines: invalid correlation");
          matrix(i, k) = r;
        }
      }
    }
    auto factor = calx::linalg::band_cholesky(matrix);
    if (!factor.positive_definite)
      throw std::invalid_argument("emission_lines: correlation matrix must be positive definite on active bins");
    whitening_factor = std::move(factor.l);
  }

  void whiten(Vector& values) const {
    const auto& l = whitening_factor;
    for (std::size_t i = 0; i < l.n; ++i) {
      for (std::size_t k = i > l.p ? i - l.p : 0; k < i; ++k)
        values[i] -= l(i, k) * values[k];
      values[i] /= l(i, i);
    }
  }

  void simulate(calx::random::Stream& rng) {
    const auto& l = whitening_factor;
    Vector z(indices.size());
    for (std::size_t i = 0; i < indices.size(); ++i) {
      z[i] = rng.normal();
      double draw = z[i];
      if (l.n) {
        draw = 0;
        for (std::size_t k = i > l.p ? i - l.p : 0; k <= i; ++k)
          draw += l(i, k) * z[k];
      }
      auto& bin = arm.bins[indices[i]];
      bin.density = draw * bin.error;
    }
    update();
  }

  explicit Window(Arm source) : arm(std::move(source)), instrument(arm) {
    const auto n = arm.bins.size();
    if (arm.degree > 3) throw std::invalid_argument("emission_lines: degree must be 0 to 3");
    for (const auto& col : arm.templates)
      if (col.size() != n) throw std::invalid_argument("emission_lines: template has wrong length");
    basis = Rectangular(n, arm.degree + 1 + arm.templates.size());
    const double first = arm.bins.front().lower_nm, span = arm.bins.back().upper_nm - first;
    row.resize(n);
    for (std::size_t i = 0; i < n; ++i) {
      const auto& b = arm.bins[i];
      // Exact average in linear wavelength over a finite bin x +/- h.
      const double x = ((b.lower_nm - first) + (b.upper_nm - first)) / span - 1;
      const double h = (b.upper_nm - b.lower_nm) / span;
      basis(i, 0) = 1;
      if (arm.degree >= 1) basis(i, 1) = x;
      if (arm.degree >= 2) basis(i, 2) = (3 * x * x + h * h - 1) / 2;
      if (arm.degree >= 3) basis(i, 3) = (5 * (x * x * x + x * h * h) - 3 * x) / 2;
      for (std::size_t j = 0; j < arm.templates.size(); ++j) {
        const double value = arm.templates[j][i];
        if (!std::isfinite(value)) throw std::invalid_argument("emission_lines: non-finite template");
        basis(i, arm.degree + 1 + j) = value;
      }
      if (b.masked) continue;
      if (!(positive(b.error) && std::isfinite(b.density / b.error)))
        throw std::invalid_argument("emission_lines: finite active flux and positive standard error");
      row[i] = indices.size();
      indices.push_back(i);
    }
    if (indices.size() <= basis.cols) throw std::invalid_argument("emission_lines: too few active bins for continuum");
    Rectangular design(indices.size(), basis.cols);
    for (std::size_t k = 0; k < indices.size(); ++k)
      for (std::size_t j = 0; j < basis.cols; ++j)
        design(k, j) = basis(indices[k], j) / arm.bins[indices[k]].error;
    prepare_noise();
    if (whitening_factor.n) {
      for (std::size_t j = 0; j < basis.cols; ++j) {
        auto column = design.column(j);
        whiten(column);
        for (std::size_t i = 0; i < column.size(); ++i)
          design(i, j) = column[i];
      }
    }
    scales = normalise(design);
    nuisance = calx::linalg::qr(std::move(design), true, 1e-10);
    if (scales.empty() || nuisance.rank != basis.cols)
      throw std::invalid_argument("emission_lines: collinear continuum columns");
    update();
  }

  // Work in the orthonormal complement of the nuisance design. The
  // discarded coordinates have an exact fit for any choice of fluxes.
  Vector project(Vector values) const {
    whiten(values);
    auto work = calx::linalg::apply_qt(nuisance, values);
    work.erase(work.begin(), work.begin() + nuisance.rank);
    return work;
  }

  void update() {
    Vector y;
    for (auto i : indices)
      y.push_back(arm.bins[i].density / arm.bins[i].error);
    data = project(std::move(y));
    norm(data);
  }
};

inline std::optional<LocalCovariance> covariance(Rectangular profiles, const std::vector<std::size_t>& active) {
  if (active.empty() || profiles.rows < profiles.cols) return {};
  auto scales = normalise(profiles);
  if (scales.empty()) return {};
  auto qr = calx::linalg::qr(std::move(profiles), true, 1e-9);
  if (qr.rank != scales.size()) return {};
  auto cov = calx::linalg::normal_inverse(qr);
  for (std::size_t i = 0; i < scales.size(); ++i)
    for (std::size_t j = 0; j < scales.size(); ++j) {
      cov(i, j) = cov(i, j) / scales[i] / scales[j];
      if (!std::isfinite(cov(i, j))) return {};
    }
  return LocalCovariance{std::move(cov), active};
}

} // namespace detail

struct FluxLimits {
  double estimate, low, high;
  double zero_penalty; // profiled chi^2(F=0) - chi^2(best)
};

class Model {
  std::vector<detail::Window> windows_;
  Catalogue families_;
  double minimum_;
  std::size_t rows_ = 0;

public:
  Model(std::vector<Arm> arms, Catalogue families, double minimum_response = 0.1)
      : families_(std::move(families)), minimum_(minimum_response) {
    if (arms.empty() || families_.empty() || !detail::positive(minimum_))
      throw std::invalid_argument("emission_lines: require arms, families and a positive minimum response");
    for (auto& line : families_)
      detail::prepare(line);
    for (auto& arm : arms) {
      windows_.emplace_back(std::move(arm));
      rows_ += windows_.back().data.size();
    }
  }

  double continuum_chi_squared() const {
    double sum = 0;
    for (const auto& w : windows_)
      for (const auto y : w.data)
        sum += y * y;
    return sum;
  }

  // Under the continuum-only null its unknown coefficients disappear from
  // every test statistic after projection. Retain design, weights and mask.
  Model noise_only(calx::random::Stream& rng) const {
    Model simulated = *this;
    for (auto& w : simulated.windows_)
      w.simulate(rng);
    return simulated;
  }

private:
  struct Compressed {
    detail::Rectangular design;
    Vector values, scales;
    std::vector<std::size_t> permutation;
  };

  static tyche::regression::NnlsResult solve(const detail::Rectangular& design, const Vector& values) {
    auto solution = tyche::regression::nnls(design, values);
    if (!solution.converged) throw std::runtime_error("emission_lines: NNLS failed to converge");
    const double allowance = 1e-8 * (1 + detail::norm(values));
    for (std::size_t k = 0; k < design.cols; ++k)
      if (!(std::isfinite(solution.x[k]) && solution.dual[k] <= allowance &&
            (solution.x[k] == 0 || solution.dual[k] >= -allowance)))
        throw std::runtime_error("emission_lines: unreliable NNLS solution");
    return solution;
  }

  Profile linear_fit(double z, double dispersion_mps, Compressed* save) const {
    const auto shift = shift_mps(z);
    detail::check_width(dispersion_mps);
    const auto n = families_.size();
    Profile trial;
    trial.z = z;
    trial.dispersion_mps = dispersion_mps;
    trial.captured.resize(n);
    std::vector<Vector> columns(n);
    Vector raw_power(n), data;
    for (const auto& w : windows_) {
      std::vector<Vector> local(n);
      bool needed = false;
      for (std::size_t j = 0; j < n; ++j) {
        detail::integrate<false>(w.arm, w.instrument, families_[j], shift, dispersion_mps,
                                 [&](std::size_t i, double mass, double density, double, double) {
                                   if (w.arm.bins[i].masked) return;
                                   if (local[j].empty()) local[j].resize(w.indices.size());
                                   needed = true;
                                   local[j][w.row[i]] += density / w.arm.bins[i].error;
                                   trial.captured[j] += mass;
                                 });
      }
      // Skipping zero rows changes neither the improvement nor the fluxes.
      if (!needed) continue;
      data.insert(data.end(), w.data.begin(), w.data.end());
      for (std::size_t j = 0; j < n; ++j) {
        if (local[j].empty()) {
          columns[j].resize(data.size());
          continue;
        }
        for (auto v : local[j])
          raw_power[j] += v * v;
        auto projected = w.project(std::move(local[j]));
        columns[j].insert(columns[j].end(), projected.begin(), projected.end());
      }
    }
    for (auto fraction : trial.captured)
      if (fraction < minimum_ * (1 - 64 * std::numeric_limits<double>::epsilon())) {
        trial.support = Support::insufficient_response;
        return trial;
      }
    auto design = detail::Rectangular::from_columns(columns);
    auto scales = detail::normalise(design);
    auto qr = calx::linalg::qr(std::move(design), true, 1e-9);
    trial.support = Support::rank_deficient;
    if (scales.empty() || qr.rank != n) return trial;
    for (std::size_t j = 0; j < n; ++j)
      if (scales[j] <= 1e-9 * std::sqrt(raw_power[j])) return trial;

    // Orthogonal compression keeps the NNLS problem small without forming
    // normal equations. The last coordinates of Q^T y cancel in the gain.
    auto b = calx::linalg::apply_qt(qr, data);
    b.resize(n);
    auto r = detail::Rectangular::from_square(calx::linalg::r_factor(qr));
    auto solution = solve(r, b);
    auto fitted = calx::linalg::multiply(r, solution.x);
    trial.flux.resize(n);
    double allowance = 1e-8 * (1 + detail::norm(b));
    for (std::size_t k = 0; k < n; ++k) {
      const auto j = qr.permutation[k];
      trial.flux[j] = solution.x[k] / scales[j];
      if (!std::isfinite(trial.flux[j])) throw std::overflow_error("emission_lines: non-finite flux");
      trial.improvement += fitted[k] * (2 * b[k] - fitted[k]);
    }
    if (!std::isfinite(trial.improvement) || trial.improvement < -allowance)
      throw std::runtime_error("emission_lines: invalid profile improvement");
    trial.improvement = std::max(0.0, trial.improvement);
    trial.support = Support::ok;
    if (save) *save = {std::move(r), std::move(b), std::move(scales), std::move(qr.permutation)};
    return trial;
  }

public:
  Profile evaluate(double z, double dispersion_mps) const { return linear_fit(z, dispersion_mps, nullptr); }

  // A conditional Delta chi-square contour at fixed kinematics, including
  // for a line on the nonnegativity boundary. Refit every other flux and
  // the signed nuisance columns. The profiled objective is convex in F.
  FluxLimits flux_limits(double z, double dispersion_mps, std::size_t family, double delta = 1) const {
    const auto n = families_.size();
    if (!(family < n && detail::positive(delta))) throw std::invalid_argument("emission_lines: invalid flux contour");
    Compressed system;
    const auto trial = linear_fit(z, dispersion_mps, &system);
    if (!trial.valid()) throw std::domain_error("emission_lines: unsupported trial");
    const auto& p = system.permutation;
    const auto k = static_cast<std::size_t>(std::find(p.begin(), p.end(), family) - p.begin());
    const double scale = system.scales[family], optimum = trial.flux[family] * scale;
    detail::Rectangular others(n, n - 1);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n - 1; ++j)
        others(i, j) = system.design(i, j >= k ? j + 1 : j);

    auto residual = [&](double x) {
      auto y = system.values;
      for (std::size_t i = 0; i < n; ++i)
        y[i] -= system.design(i, k) * x;
      return n == 1 ? detail::norm(y) : solve(others, y).residual_norm;
    };
    const double base = residual(optimum);
    auto penalty = [&](double x) {
      const double r = residual(x);
      return (r - base) * (r + base);
    };
    auto crossing = [&](double outer) {
      double inner = optimum;
      for (int i = 0; i < 64; ++i) {
        const double mid = std::midpoint(inner, outer);
        if (mid == inner || mid == outer) break;
        if (penalty(mid) < delta)
          inner = mid;
        else
          outer = mid;
      }
      return std::midpoint(inner, outer) / scale;
    };
    const auto zero = std::max(0., penalty(0));
    double step = std::sqrt(delta);
    for (int i = 0; i < 64; ++i, step *= 2) {
      const double upper = optimum + step;
      if (upper > optimum && penalty(upper) >= delta)
        return {trial.flux[family], zero <= delta ? 0 : crossing(0), crossing(upper), zero};
    }
    throw std::runtime_error("emission_lines: could not resolve the flux contour");
  }

  Fit diagnose(double z, double dispersion_mps) const {
    Fit fit;
    fit.profile = evaluate(z, dispersion_mps);
    if (!fit.profile.valid()) throw std::domain_error("emission_lines: unsupported trial");
    std::vector<std::size_t> active;
    for (std::size_t j = 0; j < families_.size(); ++j)
      if (fit.profile.flux[j] > 0) active.push_back(j);
    detail::Rectangular jacobian(rows_, 2 + active.size());
    std::size_t offset = 0;
    for (const auto& w : windows_) {
      const auto m = w.indices.size();
      fit.used_bins += m;
      fit.nuisance_count += w.nuisance.rank;
      ArmFit result;
      result.lines.resize(w.arm.bins.size());
      detail::Rectangular local(m, jacobian.cols);
      for (std::size_t k = 0; k < active.size(); ++k) {
        const auto j = active[k];
        const double flux = fit.profile.flux[j];
        detail::integrate<true>(w.arm, w.instrument, families_[j], shift_mps(z), dispersion_mps,
                                [&](std::size_t i, double, double density, double dq, double dv) {
                                  result.lines[i] += density * flux;
                                  if (w.arm.bins[i].masked) return;
                                  const auto row = w.row[i];
                                  local(row, 0) += flux * dq / w.arm.bins[i].error;
                                  local(row, 1) += flux * dv / w.arm.bins[i].error;
                                  local(row, 2 + k) += density / w.arm.bins[i].error;
                                });
      }
      for (std::size_t k = 0; k < local.cols; ++k) {
        auto column = w.project(local.column(k));
        for (std::size_t i = 0; i < column.size(); ++i)
          jacobian(offset + i, k) = column[i];
      }
      offset += w.data.size();

      Vector y;
      for (auto i : w.indices)
        y.push_back((w.arm.bins[i].density - result.lines[i]) / w.arm.bins[i].error);
      w.whiten(y);
      result.coefficients = calx::linalg::least_squares(w.nuisance, y);
      for (std::size_t j = 0; j < result.coefficients.size(); ++j)
        result.coefficients[j] /= w.scales[j];
      result.continuum = calx::linalg::multiply(w.basis, result.coefficients);
      for (auto i : w.indices) {
        const auto& bin = w.arm.bins[i];
        const auto residual = (bin.density - result.continuum[i] - result.lines[i]) / bin.error;
        result.residuals.push_back(residual);
      }
      result.innovations = result.residuals;
      w.whiten(result.innovations);
      for (auto v : result.innovations)
        result.chi_squared += v * v;
      if (!std::isfinite(result.chi_squared)) throw std::overflow_error("emission_lines: non-finite residual");
      fit.chi_squared += result.chi_squared;
      fit.arms.push_back(std::move(result));
    }
    fit.covariance = detail::covariance(std::move(jacobian), active);
    return fit;
  }
};

} // namespace astronomy::emission_lines
