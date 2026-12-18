// Thin-plate spline interpolation and finite deformation of corresponding
// planar landmarks. See deformation.md for the kernel and strain convention.
#pragma once

#include "landmarks.hpp"
#include <calx/linalg/qr.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace developmental_biology::growth {

using Matrix2 = std::array<std::array<double, 2>, 2>;

struct Deformation {
  Complex point, affine_part, bending_part;
  Matrix2 gradient{}, green_strain{}; // F and (FᵀF-I)/2
  double signed_area_ratio = 0;
  double maximum_stretch = 0, minimum_stretch = 0;
  std::optional<double> principal_angle; // maximum stretch in the reference plane, modulo pi
  bool collapsed = false;
  bool inverted() const { return !collapsed && signed_area_ratio < 0; }
  double logarithmic_area_rate(double interval) const {
    if (!(interval > 0 && std::isfinite(interval))) throw std::invalid_argument("positive time interval required");
    if (collapsed || !(signed_area_ratio > 0)) throw std::domain_error("nonpositive or unresolved area ratio");
    const double value = std::log(signed_area_ratio) / interval;
    if (!std::isfinite(value)) throw std::overflow_error("unrepresentable area rate");
    return value;
  }
};

class ThinPlateSpline {
  using Real = long double;
  using Wide = std::complex<Real>;
  std::vector<Wide> source_, coefficients_;
  Wide origin_, target_;
  Real radius_ = 0, extent_ = 0, scale_ = 1;
  calx::linalg::Qr system_;
  double residual_ = 0, roughness_ = 0;
  static constexpr Real eps = std::numeric_limits<double>::epsilon();

  static double finite(Real x) {
    if (!(std::abs(x) <= std::numeric_limits<double>::max()))
      throw std::overflow_error("unrepresentable thin-plate result");
    return static_cast<double>(x);
  }
  static Complex narrow(Wide z) { return {finite(z.real()), finite(z.imag())}; }
  static Wide checked(Complex z) {
    if (!std::isfinite(z.real()) || !std::isfinite(z.imag()))
      throw std::invalid_argument("nonfinite landmark");
    return z;
  }
  static Real kernel(Wide x) {
    const auto r = std::abs(x);
    return r == 0 ? 0 : r * r * std::log(r);
  }
  struct Expansion {
    Wide affine, bending, dx, dy;
  };
  Expansion expand(Wide q) const {
    const auto n = source_.size();
    const auto dx = coefficients_[n + 1], dy = coefficients_[n + 2];
    Expansion f{coefficients_[n] + dx * q.real() + dy * q.imag(), {}, dx, dy};
    for (std::size_t i = 0; i < n; ++i) {
      const auto v = q - source_[i];
      const auto r = std::abs(v);
      if (r == 0) continue; // kernel and first derivatives vanish at a knot
      const auto w = coefficients_[i] / scale_;
      const Real log = std::log(r);
      f.bending += (r * r * log) * w;
      f.dx += ((2 * log + 1) * v.real()) * w;
      f.dy += ((2 * log + 1) * v.imag()) * w;
    }
    return f;
  }

public:
  // Smoothing adds lambda I to the physical kernel r² log r. Its units
  // are squared source length. Both coordinate components share one QR.
  ThinPlateSpline(const Landmarks& source, const Landmarks& target, double smoothing = 0) {
    const auto n = source.size();
    if (n < 3 || target.size() != n || !(smoothing >= 0 && std::isfinite(smoothing)))
      throw std::invalid_argument("expected matching landmark sets and nonnegative smoothing");
    if (n > 2048) throw std::length_error("dense thin-plate spline limit");
    origin_ = checked(source.front());
    target_ = checked(target.front());
    for (std::size_t i = 0; i < n; ++i) {
      radius_ = std::max(radius_, std::abs(checked(source[i]) - origin_));
      extent_ = std::max(extent_, std::abs(checked(target[i]) - target_));
    }
    if (!(radius_ > 0 && std::isfinite(radius_) && std::isfinite(extent_)))
      throw std::domain_error("unresolved landmark extent");
    if (extent_ == 0) extent_ = 1; // a constant map is a legitimate collapse
    const Real lambda = smoothing / radius_ / radius_;
    scale_ = std::max(1.L, lambda);
    if (!std::isfinite(scale_)) throw std::overflow_error("unrepresentable normalized smoothing");

    // Divide the upper-left block by scale_ and solve for scaled weights.
    // The affine columns remain O(1) even at high smoothing.
    calx::linalg::Rectangular m(n + 3, n + 3);
    std::vector<double> x(n + 3), y(n + 3);
    for (std::size_t i = 0; i < n; ++i) {
      const auto q = (Wide(source[i]) - origin_) / radius_;
      source_.push_back(q);
      const auto b = (Wide(target[i]) - target_) / extent_;
      x[i] = finite(b.real());
      y[i] = finite(b.imag());
      m(i, n) = m(n, i) = 1;
      m(i, n + 1) = m(n + 1, i) = finite(q.real());
      m(i, n + 2) = m(n + 2, i) = finite(q.imag());
      m(i, i) = finite(lambda / scale_);
      for (std::size_t j = 0; j < i; ++j) {
        const auto v = q - source_[j];
        if (!(std::abs(v) > 32 * eps)) throw std::domain_error("coincident or unresolved source landmarks");
        m(i, j) = m(j, i) = finite(kernel(v) / scale_);
      }
    }
    system_ = calx::linalg::qr(m, true, double(32 * eps * (n + 3)));
    if (system_.rank != n + 3) throw std::domain_error("singular thin-plate system");
    const auto a = calx::linalg::least_squares(system_, x), b = calx::linalg::least_squares(system_, y);
    for (std::size_t i = 0; i < n + 3; ++i)
      coefficients_.emplace_back(a[i], b[i]);

    // Project residual roundoff out of the affine null modes. K is only
    // positive on the moment-constrained subspace. Even a nominally
    // affine solution can otherwise have a small negative quadratic form.
    if (n == 3) {
      std::fill_n(coefficients_.begin(), 3, Wide{});
    } else {
      calx::linalg::Rectangular design(n, 3);
      for (std::size_t i = 0; i < n; ++i)
        for (int j = 0; j < 3; ++j)
          design(i, j) = m(i, n + j);
      const auto frame = calx::linalg::qr(std::move(design));
      if (frame.rank < 3) throw std::domain_error("unresolved affine frame");
      const auto basis = calx::linalg::thin_q(frame);
      for (int j = 0; j < 3; ++j) {
        Wide projection{};
        for (std::size_t i = 0; i < n; ++i)
          projection += Real(basis(i, j)) * coefficients_[i];
        for (std::size_t i = 0; i < n; ++i)
          coefficients_[i] -= Real(basis(i, j)) * projection;
      }
    }

    Real error = 0, bending = 0;
    for (std::size_t i = 0; i < n + 3; ++i) {
      Wide check{-x[i], -y[i]};
      for (std::size_t j = 0; j < n + 3; ++j)
        check += Real(m(i, j)) * coefficients_[j];
      if (!(std::abs(check) <= 1e-9L)) throw std::domain_error("unresolved thin-plate solve");
      if (i < n) {
        const auto f = expand(source_[i]);
        error += std::norm(f.affine + f.bending - (Wide(target[i]) - target_) / extent_);
        bending += std::real(std::conj(coefficients_[i] / scale_) * f.bending);
      }
    }
    residual_ = finite(extent_ * std::sqrt(error / n));
    if (!(bending >= 0)) throw std::domain_error("unresolved thin-plate roughness");
    roughness_ = finite(bending * (extent_ / radius_) * (extent_ / radius_));
  }

  double rms_residual() const { return residual_; }
  double roughness() const { return roughness_; } // trace(Wᵀ K W) in physical units

  Complex operator()(Complex p) const {
    const auto f = expand((checked(p) - origin_) / radius_);
    return narrow(target_ + extent_ * (f.affine + f.bending));
  }

  Deformation evaluate(Complex p) const {
    const auto f = expand((checked(p) - origin_) / radius_);
    Deformation r;
    r.point = narrow(target_ + extent_ * (f.affine + f.bending));
    r.affine_part = narrow(target_ + extent_ * f.affine);
    r.bending_part = narrow(extent_ * f.bending);
    const auto dx = f.dx * (extent_ / radius_), dy = f.dy * (extent_ / radius_);
    const auto a = dx.real(), b = dy.real(), c = dx.imag(), d = dy.imag();
    r.gradient = {{{finite(a), finite(b)}, {finite(c), finite(d)}}};
    const auto xx = std::norm(dx), xy = a * b + c * d, yy = std::norm(dy);
    r.green_strain = {{{finite((xx - 1) / 2), finite(xy / 2)}, {finite(xy / 2), finite((yy - 1) / 2)}}};
    const auto det = a * d - b * c;
    const auto high = .5L * (std::hypot(a + d, b - c) + std::hypot(a - d, b + c));
    r.signed_area_ratio = finite(det);
    r.maximum_stretch = finite(high);
    r.minimum_stretch = high == 0 ? 0 : finite(std::abs(det) / high);
    r.collapsed = !r.signed_area_ratio || std::abs(det) <= 64 * eps * high * high;
    if (std::hypot(xx - yy, 2 * xy) > 128 * eps * high * high)
      r.principal_angle = finite(.5L * std::atan2(2 * xy, xx - yy));
    return r;
  }

  // Landmark residuals target_i - prediction_without_i. The i-th
  // diagonal of the inverse augmented matrix gives the deletion formula.
  Landmarks leave_one_out() const {
    const auto n = source_.size();
    if (n < 4) throw std::domain_error("deletion requires four or more landmarks");
    Landmarks result;
    std::vector<double> e(n + 3);
    for (std::size_t i = 0; i < n; ++i) {
      e[i] = 1;
      const auto column = calx::linalg::least_squares(system_, e);
      e[i] = 0;
      if (!(column[i] > 64 * eps * (n + 3))) throw std::domain_error("unresolved landmark deletion");
      result.push_back(narrow((extent_ / column[i]) * coefficients_[i]));
    }
    return result;
  }
};
} // namespace developmental_biology::growth
