// Rank-aware thermochemical reconciliation by orthogonal elimination.
// See the thermonet guide for the constrained model and covariance.
#pragma once

#include "thermal.hpp"

#include <calx/linalg/qr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chemistry::thermonet {

using Matrix = calx::linalg::Rectangular;

struct Anchor {
  Vector row;
  double value;
};

struct Instrument {
  Vector row;
  double sigma;    // strictly positive independent standard deviation
  Vector shared{}; // signed loadings of independent unit-variance source errors
};

struct Observation {
  Instrument instrument;
  double value;
};

struct Options {
  double rank_tolerance = 1e-11;
  std::size_t entry_budget = 4194304; // per dense workspace
};

struct Estimate {
  double value = 0;
  double standard_error = 0;
  Vector weights;             // derivative with respect to the raw measurements
  Vector independent, shared; // signed contributions to estimation error
};

struct Closure {
  Vector weights; // measurement combination implied by the exact constraints
  double expected = 0, measured = 0;
  double standardized = 0; // unit variance for the prescribed covariance
};

namespace detail {
namespace la = calx::linalg;
inline double norm(std::span<const double> v) {
  double n = 0;
  for (double x : v)
    n = std::hypot(n, x);
  return finite(n);
}
inline void workspace(std::size_t n, std::size_t m, std::size_t budget) {
  if (n && m > std::min(budget, Vector().max_size()) / n)
    throw std::length_error("thermonet: dense matrix budget exceeded");
}
inline void check(const Instrument& x, std::size_t p, std::size_t q) {
  validate(x.row, p);
  if (!x.shared.empty()) validate(x.shared, q);
  if (!(x.sigma > 0 && std::isfinite(x.sigma)))
    throw std::invalid_argument("thermonet: private standard uncertainty required");
}
inline Matrix complete(const la::Qr& qr) {
  const auto n = qr.factors.rows;
  Matrix q(n, n);
  Vector v(n);
  for (std::size_t j = 0; j < n; ++j) {
    v[j] = 1;
    const auto col = la::apply_q(qr, v);
    v[j] = 0;
    for (std::size_t i = 0; i < n; ++i)
      q(i, j) = finite(col[i]);
  }
  return q;
}
inline Matrix columns(const Matrix& q, std::size_t start, std::size_t width) {
  Matrix x(q.rows, width);
  for (std::size_t i = 0; i < x.rows; ++i)
    for (std::size_t j = 0; j < x.cols; ++j)
      x(i, j) = q(i, j + start);
  return x;
}

struct AffineSpace {
  Vector point;
  Matrix directions;
};

// B^T P = QR. The leading triangular block finds a particular solution
// in the row space. Trailing columns of Q span the full null space.
inline AffineSpace constraints(std::size_t p, std::span<const Anchor> anchors, double tol) {
  Matrix bt(p, anchors.size());
  Vector rhs;
  for (std::size_t i = 0; i < anchors.size(); ++i) {
    const auto& a = anchors[i];
    validate(a.row, p);
    const double n = norm(a.row);
    if (!n || !std::isfinite(a.value)) throw std::invalid_argument("thermonet: invalid anchor");
    for (std::size_t j = 0; j < p; j++)
      bt(j, i) = a.row[j] / n;
    rhs.push_back(finite(a.value / n));
  }
  const auto qr = la::qr(bt, true, tol);
  const auto q = complete(qr);
  Vector selected(qr.rank);
  for (std::size_t i = 0; i < qr.rank; i++)
    selected[i] = rhs[qr.permutation[i]];
  const auto z = la::solve_upper_transpose(la::r_factor(qr), selected);
  const auto point = la::multiply(columns(q, 0, qr.rank), z);
  for (double x : point)
    finite(x);
  // Componentwise backward error on the normalized equation. An
  // unrelated reference with a huge magnitude must not loosen this test.
  for (std::size_t i = 0; i < anchors.size(); ++i) {
    long double residual = -rhs[i], scale = std::abs(rhs[i]);
    for (std::size_t j = 0; j < p; ++j) {
      const long double v = static_cast<long double>(bt(j, i)) * point[j];
      residual += v;
      scale += std::abs(v);
    }
    if (!std::isfinite(scale) || std::abs(residual) > tol * std::max(1.L, scale))
      throw std::domain_error("thermonet: mutually inconsistent or numerically unresolved exact anchors");
  }
  return {point, columns(q, qr.rank, p - qr.rank)};
}

inline Vector project(const Matrix& frame, std::span<const double> row, double tol) {
  auto v = la::multiply_transpose(frame, row);
  if (norm(v) <= tol * norm(row)) std::fill(v.begin(), v.end(), 0);
  return v;
}
} // namespace detail

// The nuisance variables b represent common measurement errors.
// Minimize || D^-1 (X theta + U b - y) ||^2 + ||b||^2, with B theta=d.
// Only identifiable linear functionals of theta can be queried.
class Fit {
  Options options_;
  Vector origin_, raw_, baseline_, scales_, rhs_, rotated_, column_scale_;
  Matrix frame_, unresolved_;
  calx::linalg::Qr qr_;
  calx::linalg::Matrix upper_;
  std::size_t q_ = 0, constraints_ = 0;
  double chi_square_ = 0;

public:
  explicit Fit(std::span<const Observation> data, std::span<const Anchor> anchors = {}, Options options = {})
      : options_(options) {
    namespace la = calx::linalg;
    const auto n = data.size();
    if (!n || data[0].instrument.row.empty()) throw std::invalid_argument("thermonet: empty network");
    const auto p = data[0].instrument.row.size();
    const auto tol = options.rank_tolerance;
    if (!(tol > 0 && tol < 1)) throw std::invalid_argument("thermonet: rank tolerance must be between zero and one");
    for (const auto& record : data)
      q_ = std::max(q_, record.instrument.shared.size());
    for (const auto& record : data) {
      detail::check(record.instrument, p, q_);
      if (!std::isfinite(record.value)) throw std::invalid_argument("thermonet: nonfinite observation");
    }
    const auto limit = options.entry_budget;
    detail::workspace(p, p, limit);
    detail::workspace(p, anchors.size(), limit);
    detail::workspace(n, p, limit);
    if (n > Vector().max_size() - q_ || p > Vector().max_size() - q_)
      throw std::length_error("thermonet: dimensions too large");
    detail::workspace(n + q_, p + q_, limit);

    auto space = detail::constraints(p, anchors, tol);
    origin_ = std::move(space.point);
    const auto& free = space.directions;
    constraints_ = p - free.cols;
    Matrix directions(free.cols, n);
    for (std::size_t i = 0; i < n; i++) {
      const auto& obs = data[i];
      const auto& meter = obs.instrument;
      auto v = detail::project(free, meter.row, tol);
      const double scale = detail::norm(v);
      if (scale > 0)
        for (std::size_t j = 0; j < free.cols; j++)
          directions(j, i) = v[j] / scale;
      raw_.push_back(obs.value);
      scales_.push_back(meter.sigma);
      baseline_.push_back(detail::dot(meter.row, origin_));
      rhs_.push_back(detail::finite((obs.value - baseline_.back()) / meter.sigma));
    }
    rhs_.resize(n + q_);
    // Use the row span of the unweighted, normalized thermal equations
    // to decide identifiability independently of measurement units.
    const auto span = la::qr(std::move(directions), true, tol);
    const auto basis = detail::complete(span);
    const auto r = span.rank;
    frame_ = free * detail::columns(basis, 0, r);
    unresolved_ = free * detail::columns(basis, r, free.cols - r);

    Matrix design(n + q_, r + q_);
    for (std::size_t i = 0; i < n; i++) {
      const auto& meter = data[i].instrument;
      const auto v = detail::project(frame_, meter.row, tol);
      for (std::size_t j = 0; j < r; j++)
        design(i, j) = detail::finite(v[j] / meter.sigma);
      for (std::size_t j = 0; j < meter.shared.size(); j++)
        design(i, r + j) = detail::finite(meter.shared[j] / meter.sigma);
    }
    for (std::size_t j = 0; j < q_; j++)
      design(n + j, r + j) = 1;
    for (std::size_t j = 0; j < design.cols; j++) {
      const double scale = detail::norm(design.column(j));
      if (!scale) throw std::domain_error("thermonet: vanished weighted column");
      column_scale_.push_back(scale);
      for (std::size_t i = 0; i < design.rows; i++)
        design(i, j) /= scale;
    }
    qr_ = la::qr(std::move(design), true, tol);
    if (qr_.rank != r + q_) throw std::domain_error("thermonet: ill-conditioned weighted system");
    upper_ = la::r_factor(qr_);
    rotated_ = la::apply_qt(qr_, rhs_);
    const auto tail = std::span<const double>(rotated_).subspan(qr_.rank);
    chi_square_ = detail::dot(tail, tail);
    rotated_.resize(qr_.rank);
    for (double x : rotated_)
      detail::finite(x);
  }

  std::size_t parameters() const { return origin_.size(); }
  std::size_t measurements() const { return raw_.size(); }
  std::size_t sources() const { return q_; }
  std::size_t rank() const { return frame_.cols; } // thermal directions learned from noisy data
  std::size_t anchor_rank() const { return constraints_; }
  std::size_t degrees_of_freedom() const { return measurements() - rank(); }
  std::size_t entry_budget() const { return options_.entry_budget; }
  const Matrix& unresolved() const { return unresolved_; }
  double chi_square() const { return chi_square_; }

  bool identifiable(std::span<const double> row) const {
    detail::validate(row, parameters());
    return detail::norm(calx::linalg::multiply_transpose(unresolved_, row)) <= options_.rank_tolerance * detail::norm(row);
  }

  // Include loadings only for a source-contaminated readout. A physical
  // reaction or species property has zero loadings.
  Estimate estimate(std::span<const double> row, std::span<const double> loadings = {}) const {
    namespace la = calx::linalg;
    if (!identifiable(row)) throw std::domain_error("thermonet: unidentifiable contrast");
    if (!loadings.empty()) detail::validate(loadings, q_);
    auto functional = detail::project(frame_, row, options_.rank_tolerance);
    functional.resize(rank() + q_);
    std::copy(loadings.begin(), loadings.end(), functional.begin() + rank());
    Vector permuted(qr_.rank);
    for (std::size_t i = 0; i < permuted.size(); i++) {
      const auto j = qr_.permutation[i];
      permuted[i] = detail::finite(functional[j] / column_scale_[j]);
    }
    auto dual = la::solve_upper_transpose(upper_, permuted);
    Estimate result;
    result.value = detail::finite(detail::dot(row, origin_) + detail::dot(dual, rotated_));
    result.standard_error = detail::norm(dual);
    dual.resize(rhs_.size());
    const auto derivatives = la::apply_q(qr_, dual);
    for (std::size_t i = 0; i < measurements(); i++) {
      result.weights.push_back(detail::finite(derivatives[i] / scales_[i]));
      result.independent.push_back(derivatives[i]);
    }
    // A positive random source in the measurements has the opposite
    // sign to the coefficient of its synthetic zero-mean prior row.
    for (std::size_t j = 0; j < q_; j++)
      result.shared.push_back(detail::finite(-derivatives[measurements() + j]));
    return result;
  }

  // A basis of mutually uncorrelated, unit-variance closure contrasts.
  // Coefficients may combine properties of different kinds and units.
  Closure closure(std::size_t index) const {
    if (index >= degrees_of_freedom()) throw std::out_of_range("thermonet: closure index");
    Vector e(rhs_.size());
    e[qr_.rank + index] = 1;
    const auto q = calx::linalg::apply_q(qr_, e);
    Closure result;
    for (std::size_t i = 0; i < measurements(); i++)
      result.weights.push_back(detail::finite(q[i] / scales_[i]));
    result.standardized = detail::dot(q, rhs_);
    result.measured = detail::dot(result.weights, raw_);
    result.expected = detail::dot(result.weights, baseline_);
    return result;
  }
};

// Estimates must come from the same fit, preserving source and row order.
inline double covariance(const Estimate& a, const Estimate& b) {
  return detail::finite(detail::dot(a.independent, b.independent) + detail::dot(a.shared, b.shared));
}

} // namespace chemistry::thermonet
