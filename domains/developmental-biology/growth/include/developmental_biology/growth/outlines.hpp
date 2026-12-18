// Elliptic Fourier analysis of a simple piecewise linear boundary,
// integrated in arc length. See outlines.md for normalization choices.
#pragma once

#include "landmarks.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace developmental_biology::growth {

struct FourierEllipse {
  Complex cosine, sine; // (a,c) and (b,d) in the Kuhl-Giardina convention
};

class EllipticFourier {
  using Real = long double;
  using Wide = std::complex<Real>;
  static constexpr Real tau = 2 * std::numbers::pi_v<Real>;
  static constexpr Real tolerance = 64 * std::numeric_limits<double>::epsilon();
  static constexpr auto all = std::numeric_limits<std::size_t>::max();

  Wide base_, offset_; // perimeter mean = starting landmark + offset
  double perimeter_, area_;
  Real variance_ = 0;
  std::vector<FourierEllipse> terms_;

  static double finite(Real x) {
    if (!(std::abs(x) <= std::numeric_limits<double>::max()))
      throw std::overflow_error("outline value outside finite range");
    return static_cast<double>(x);
  }
  static Complex narrow(Wide z) { return {finite(z.real()), finite(z.imag())}; }
  static Real dot(Wide a, Wide b) { return std::real(std::conj(a) * b); }
  static Real cross(Wide a, Wide b) { return std::imag(std::conj(a) * b); }
  static int orientation(Wide a, Wide b, Wide c) {
    const auto u = b - a, v = c - a;
    const auto d = cross(u, v);
    if (std::abs(d) <= tolerance * std::abs(u) * std::abs(v)) return 0;
    return d > 0 ? 1 : -1;
  }
  static void validate(const std::vector<Wide>& x) {
    const auto n = x.size();
    for (std::size_t i = 0; i < n; ++i) {
      const auto a = x[i], b = x[(i + 1) % n], c = x[(i + 2) % n];
      if (!(std::abs(a - b) > tolerance) ||
          (orientation(a, b, c) == 0 && dot(b - a, c - b) <= 0))
        throw std::invalid_argument("zero, unresolved or backtracking edge");
      for (std::size_t j = i + 2; j < n; ++j) {
        if (i == 0 && j == n - 1) continue;
        const auto p = x[j], q = x[(j + 1) % n];
        if (std::max(a.real(), b.real()) < std::min(p.real(), q.real()) ||
            std::max(p.real(), q.real()) < std::min(a.real(), b.real()) ||
            std::max(a.imag(), b.imag()) < std::min(p.imag(), q.imag()) ||
            std::max(p.imag(), q.imag()) < std::min(a.imag(), b.imag())) continue;
        if (orientation(a, b, p) * orientation(a, b, q) <= 0 &&
            orientation(p, q, a) * orientation(p, q, b) <= 0)
          throw std::invalid_argument("outline must be a simple polygon");
      }
    }
  }
  std::size_t count(std::size_t requested) const {
    if (requested == all) return terms_.size();
    if (requested > terms_.size()) throw std::out_of_range("unavailable Fourier order");
    return requested;
  }
  Real power(std::size_t k) const {
    Real energy = 0;
    for (std::size_t i = 0; i < k; ++i)
      energy += (std::norm(Wide(terms_[i].cosine)) + std::norm(Wide(terms_[i].sine))) / 2;
    return energy;
  }

public:
  explicit EllipticFourier(const Landmarks& polygon, std::size_t order) {
    auto n = polygon.size();
    if (n && polygon.front() == polygon.back()) --n;
    if (n < 3 || !order) throw std::invalid_argument("expected a polygon and positive Fourier order");
    if (order > 65536) throw std::length_error("outline harmonic limit");
    base_ = polygon.front();
    std::vector<Wide> x(n);
    Real radius = 0;
    for (std::size_t i = 0; i < n; ++i) {
      x[i] = Wide(polygon[i]) - base_;
      if (!std::isfinite(std::abs(x[i]))) throw std::invalid_argument("nonfinite outline");
      radius = std::max(radius, std::abs(x[i]));
    }
    if (!radius) throw std::invalid_argument("coincident vertices");
    for (auto& p : x) p /= radius;
    validate(x);
    std::vector<Real> lengths(n);
    Real length = 0, twice = 0;
    Wide mean{};
    for (std::size_t i = 0; i < n; ++i) {
      const auto p = x[i], q = x[(i + 1) % n];
      length += lengths[i] = std::abs(q - p);
      mean += lengths[i] * (p + q) / 2.L;
      twice += cross(p, q);
    }
    if (!(std::abs(twice) > tolerance)) throw std::domain_error("unresolved outline area");
    perimeter_ = finite(radius * length);
    area_ = finite((twice / 2) * radius * radius);
    if (!area_ || !perimeter_) throw std::domain_error("unrepresentable outline scale");
    mean /= length;
    offset_ = radius * mean;

    // Integrate each linear edge analytically. Half-angle identities
    // avoid differences of close sines and cosines at short edges.
    std::vector<Wide> cosine(order), sine(order);
    Real start = 0;
    for (std::size_t i = 0; i < n; ++i) {
      const auto p = x[i] - mean, q = x[(i + 1) % n] - mean;
      const auto dt = lengths[i] / length;
      variance_ += dt * (std::norm(p) + dot(p, q) + std::norm(q)) / 3;
      const auto derivative = (q - p) / dt;
      for (std::size_t j = 0; j < order; ++j) {
        const auto omega = tau * (j + 1);
        const auto angle = omega * (start + dt / 2);
        const auto weight = 4 * std::sin(omega * dt / 2) / (omega * omega);
        cosine[j] -= (weight * std::sin(angle)) * derivative;
        sine[j] += (weight * std::cos(angle)) * derivative;
      }
      start += dt;
    }
    variance_ *= radius * radius;
    if (!(variance_ > 0 && std::isfinite(variance_))) throw std::domain_error("unresolved boundary variance");
    for (std::size_t i = 0; i < order; ++i)
      terms_.push_back({narrow(radius * cosine[i]), narrow(radius * sine[i])});
  }

  double perimeter() const { return perimeter_; }
  double polygon_area() const { return area_; } // signed
  Complex center() const { return narrow(base_ + offset_); }
  const std::vector<FourierEllipse>& coefficients() const { return terms_; }

  Complex point(double fraction, std::size_t terms = all) const {
    if (!std::isfinite(fraction)) throw std::invalid_argument("nonfinite outline phase");
    const auto k = count(terms);
    const Real t = tau * std::remainder(fraction, 1.);
    Wide p = offset_;
    for (std::size_t i = 0; i < k; ++i)
      p += Wide(terms_[i].cosine) * std::cos((i + 1) * t) + Wide(terms_[i].sine) * std::sin((i + 1) * t);
    return narrow(base_ + p);
  }

  // Green's formula gives signed area including any winding of the
  // truncated curve. Parseval gives mean square error in arc fraction.
  double reconstructed_area(std::size_t terms = all) const {
    const auto k = count(terms);
    Real area = 0;
    for (std::size_t i = 0; i < k; ++i)
      area += (i + 1) * cross(terms_[i].cosine, terms_[i].sine);
    return finite(tau / 2 * area);
  }
  double retained_power(std::size_t terms = all) const {
    return finite(std::min(1.L, power(count(terms)) / variance_));
  }
  double rms_error(std::size_t terms = all) const {
    return finite(std::sqrt(std::max(0.L, variance_ - power(count(terms)))));
  }

  // Start at the anatomical base. Compare points at opposite arc
  // fractions after reflecting across the line through base and tip.
  double bilateral_asymmetry(Complex tip, std::size_t terms = all) const {
    const auto k = count(terms);
    const Wide axis = Wide(tip) - base_;
    if (!(std::abs(axis) > tolerance * perimeter_ && std::isfinite(std::abs(axis))))
      throw std::invalid_argument("unresolved base-to-tip axis");
    const Real dc = std::imag(offset_ / axis);
    Real mismatch = 4 * dc * dc;
    for (std::size_t i = 0; i < k; ++i) {
      const auto c = std::imag(Wide(terms_[i].cosine) / axis);
      const auto s = std::real(Wide(terms_[i].sine) / axis);
      mismatch += 2 * (c * c + s * s);
    }
    return finite(std::sqrt(mismatch));
  }

  // Remove pose and traversal direction. The first ellipse defines an
  // unoriented major axis. A half-period shift followed by a half turn
  // changes exactly the even harmonics' signs.
  std::vector<FourierEllipse> normalized() const {
    const Real direction = area_ > 0 ? 1 : -1;
    const Wide a = terms_[0].cosine, b = direction * Wide(terms_[0].sine);
    const Real difference = std::norm(a) - std::norm(b), coupling = 2 * dot(a, b);
    const Real total = std::norm(a) + std::norm(b);
    if (total <= tolerance * variance_ || std::hypot(difference, coupling) <= 1e-10L * total)
      throw std::domain_error("absent or circular first harmonic cannot define a reference axis");
    const Real phase = .5L * std::atan2(coupling, difference);
    const auto major = a * std::cos(phase) + b * std::sin(phase);
    std::vector<FourierEllipse> out;
    double pivot = 0;
    for (std::size_t i = 0; i < terms_.size(); ++i) {
      const auto angle = (i + 1) * phase;
      const auto u = Wide(terms_[i].cosine), v = direction * Wide(terms_[i].sine);
      const auto c = narrow((std::cos(angle) * u + std::sin(angle) * v) / major);
      const auto s = narrow((std::cos(angle) * v - std::sin(angle) * u) / major);
      out.push_back({c, s});
      if (i % 2)
        for (double x : {c.real(), s.real(), c.imag(), s.imag()})
          if (std::abs(x) > std::abs(pivot) + 1e-12) pivot = x;
    }
    if (pivot < 0)
      for (std::size_t i = 1; i < out.size(); i += 2) {
        out[i].cosine *= -1;
        out[i].sine *= -1;
      }
    return out;
  }
};

// Compare both major-axis choices to avoid jumps when the sign pivot
// changes. Reflection of the specimen remains observable.
inline double outline_distance(const EllipticFourier& a, const EllipticFourier& b) {
  if (a.coefficients().size() != b.coefficients().size())
    throw std::invalid_argument("compare the same harmonic orders");
  const auto x = a.normalized(), y = b.normalized();
  double same = 0, other = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    const double sign = i % 2 ? -1. : 1.;
    same += std::norm(x[i].cosine - y[i].cosine) + std::norm(x[i].sine - y[i].sine);
    other += std::norm(x[i].cosine - sign * y[i].cosine) + std::norm(x[i].sine - sign * y[i].sine);
  }
  return std::sqrt(.5 * std::min(same, other));
}

} // namespace developmental_biology::growth
