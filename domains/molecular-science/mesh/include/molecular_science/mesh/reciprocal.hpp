// Smooth particle mesh Ewald with analytic differentiation of the assignment.
// The real grid uses z as the innermost axis. See README.md for normalization.
#pragma once
#include <molecular_science/mechanics/ewald.hpp>
#include <calx/transforms/fft_nd.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::mesh {

struct Grid {
  double alpha;                                      // inverse nm
  std::array<std::size_t, 3> dimensions{32, 32, 32}; // points, z must be even
  int order = 6;                                     // cardinal spline order 4 through 10
  bool interlace = false;                             // average a second half-cell-shifted mesh
};

namespace detail {
constexpr int max_order = 10;
struct Weights {
  std::array<double, max_order> value{}, slope{}; // derivative with respect to grid coordinate
};

// For u=floor(u)+f the stencil starts at floor(u)+1-floor(order/2).
// Weights are M_p(j+1-f), using M'_p(t) = M_{p-1}(t)-M_{p-1}(t-1).
inline Weights spline(double f, int order) {
  Weights w;
  w.value[0] = 1 - f;
  w.value[1] = f;
  for (int p = 3; p <= order; ++p) {
    for (int j = p - 1; j >= 0; --j) {
      const auto k = static_cast<std::size_t>(j);
      const double left = j ? w.value[k - 1] : 0, right = w.value[k];
      const double t = j + 1 - f;
      if (p == order) w.slope[k] = left - right;
      w.value[k] = (t * right + (p - t) * left) / (p - 1);
    }
  }
  return w;
}

struct Axis {
  Weights w;
  std::array<std::size_t, max_order> offset{};
};
using Stencil = std::array<Axis, 3>;

// Square of the inverse discrete Fourier response at integer spline knots.
// Remove the common phase before summing the symmetric stencil. For an
// odd order its centre lies halfway between two knots.
inline double deconvolution(const Weights& knot, int order, double phase) {
  double sum = 0;
  for (int j = 0; j < order; ++j)
    sum += knot.value[static_cast<std::size_t>(j)] * std::cos(phase * (j + 1 - .5 * order));
  if (!(std::abs(sum) > 1e-12)) throw std::domain_error("singular spline response");
  return 1 / (sum * sum);
}

class Reciprocal {
  struct Influence {
    double weight;          // coefficient of |Q|² over the full spectrum
    double virial_factor;   // -d log(weight)/d log(L)
    double multiplicity;    // omitted conjugate partners along z
  };
  geometry::Box box_;
  Grid grid_;
  std::vector<std::size_t> shape_;
  std::size_t total_ = 1;
  std::vector<Influence> kernel_;

  Stencil stencil(geometry::Vec3 r, double shift) const {
    Stencil p;
    const auto wrapped = box_.wrap(r);
    std::size_t stride = 1;
    for (std::size_t d = 3; d-- > 0;) {
      const auto n = shape_[d];
      const double scale = static_cast<double>(n) / box_.lengths[d];
      const double u = wrapped[d] * scale - shift, lower = std::floor(u);
      if (!(lower >= -1 && lower <= static_cast<double>(n)))
        throw std::domain_error("unrepresentable fractional coordinate");
      auto& a = p[d];
      a.w = spline(u - lower, grid_.order);
      // Include the wrapping offset in the index before subtracting the half width.
      std::size_t index = (n + static_cast<std::size_t>(lower + 1) - static_cast<std::size_t>(grid_.order / 2)) % n;
      for (std::size_t t = 0; t < static_cast<std::size_t>(grid_.order); ++t) {
        a.offset[t] = index * stride;
        a.w.slope[t] *= scale;
        if (++index == n) index = 0;
      }
      stride *= n;
    }
    return p;
  }

  void spread(const Stencil& s, double charge, std::vector<double>& rho) const {
    const auto& [x, y, z] = s;
    const auto p = static_cast<std::size_t>(grid_.order);
    for (std::size_t i = 0; i < p; ++i)
      for (std::size_t j = 0; j < p; ++j) {
        const auto row = x.offset[i] + y.offset[j];
        const double q = charge * x.w.value[i] * y.w.value[j];
        for (std::size_t k = 0; k < p; ++k) rho[row + z.offset[k]] += q * z.w.value[k];
      }
  }

  geometry::Vec3 gradient(const Stencil& s, const std::vector<double>& phi) const {
    const auto& [x, y, z] = s;
    const auto p = static_cast<std::size_t>(grid_.order);
    geometry::Vec3 g;
    for (std::size_t i = 0; i < p; ++i)
      for (std::size_t j = 0; j < p; ++j) {
        const auto row = x.offset[i] + y.offset[j];
        double a = 0, b = 0;
        for (std::size_t k = 0; k < p; ++k) {
          const double v = phi[row + z.offset[k]];
          a += v * z.w.value[k];
          b += v * z.w.slope[k];
        }
        g.x += x.w.slope[i] * y.w.value[j] * a;
        g.y += x.w.value[i] * y.w.slope[j] * a;
        g.z += x.w.value[i] * y.w.value[j] * b;
      }
    return g;
  }

  double evaluate(std::span<const geometry::Vec3> x, std::span<const double> q,
                  geometry::Evaluation& out, double shift, double fraction) const {
    std::vector<Stencil> stencils;
    stencils.reserve(x.size());
    std::vector<double> rho(total_);
    for (std::size_t i = 0; i < x.size(); ++i) if (q[i] != 0) {
      stencils.push_back(stencil(x[i], shift));
      spread(stencils.back(), q[i], rho);
    }
    auto spectrum = calx::transforms::real_to_half(rho, shape_);
    double energy = 0, virial = 0;
    for (std::size_t i = 0; i < spectrum.size(); ++i) {
      const auto& k = kernel_[i];
      const double e = k.weight * k.multiplicity * std::norm(spectrum[i]);
      energy += e;
      virial += k.virial_factor * e;
      // The inverse transform already reinstates the omitted conjugate partners.
      spectrum[i] *= k.weight;
    }
    out.virial += fraction * virial;
    const auto phi = calx::transforms::half_to_real(std::move(spectrum), shape_);
    const double factor = 2 * fraction * static_cast<double>(total_);
    std::size_t site = 0;
    for (std::size_t i = 0; i < x.size(); ++i) if (q[i] != 0)
      out.forces[i] -= (factor * q[i]) * gradient(stencils[site++], phi);
    return fraction * energy;
  }

 public:
  Reciprocal(geometry::Box box, mechanics::Ewald split, Grid grid)
      : box_(box), grid_(grid), shape_(grid.dimensions.begin(), grid.dimensions.end()) {
    const double volume = box.volume();
    const double denominator = 4 * grid.alpha * grid.alpha;
    if (!(grid.alpha == split.alpha && grid.alpha > 0 && denominator > 0 && std::isfinite(denominator)))
      throw std::invalid_argument("mesh requires a positive consistent Ewald split");
    if (grid.order < 4 || grid.order > max_order)
      throw std::invalid_argument("mesh supports spline orders from four through ten");
    if (shape_[2] % 2) throw std::invalid_argument("real FFT requires even z dimension");
    for (const auto n : shape_) {
      if (n < static_cast<std::size_t>(grid.order))
        throw std::invalid_argument("mesh axis shorter than spline stencil");
      if (n > kernel_.max_size() / total_) throw std::length_error("mesh size overflow");
      total_ *= n;
    }
    using std::numbers::pi;
    struct Component { double k2, deconvolution; };
    std::array<std::vector<Component>, 3> axes;
    const auto knot = spline(0, grid.order);
    for (std::size_t d = 0; d < 3; ++d) {
      const auto n = shape_[d];
      for (std::size_t i = 0; i < (d == 2 ? n / 2 + 1 : n); ++i) {
        const double mode = calx::transforms::frequency(i, n);
        const double component = 2 * pi * mode / box.lengths[d];
        const double phase = 2 * pi * mode / static_cast<double>(n);
        // For odd orders the Nyquist response vanishes identically. Omit the
        // unresolved plane rather than amplifying a roundoff-sized denominator.
        const bool singular = grid.order % 2 && n % 2 == 0 && i == n / 2;
        axes[d].push_back({component * component, singular ? 0. : deconvolution(knot, grid.order, phase)});
      }
    }
    kernel_.reserve(shape_[0] * shape_[1] * axes[2].size());
    for (auto x : axes[0]) for (auto y : axes[1]) for (std::size_t i = 0; i < axes[2].size(); ++i) {
      const auto z = axes[2][i];
      const double k2 = x.k2 + y.k2 + z.k2;
      if (k2 == 0) {
        kernel_.push_back({0, 0, 0});  // neutral system with conducting boundary
        continue;
      }
      const double exponent = k2 / denominator;
      const double weight = (2*pi * mechanics::coulomb_constant / volume) * std::exp(-exponent)
                            * x.deconvolution * y.deconvolution * z.deconvolution / k2;
      if (!std::isfinite(weight)) throw std::domain_error("unrepresentable mesh influence function");
      kernel_.push_back({weight, weight == 0 ? 0 : 1 - 2 * exponent, i == 0 || i == shape_[2]/2 ? 1. : 2.});
    }
  }

  double add(std::span<const geometry::Vec3> x, std::span<const double> q, geometry::Evaluation& out) const {
    if (!grid_.interlace) return evaluate(x, q, out, 0, 1);
    const double first = evaluate(x, q, out, 0, .5);
    return first + evaluate(x, q, out, .5, .5);
  }
};
}  // namespace detail
}  // namespace molecular_science::mesh
