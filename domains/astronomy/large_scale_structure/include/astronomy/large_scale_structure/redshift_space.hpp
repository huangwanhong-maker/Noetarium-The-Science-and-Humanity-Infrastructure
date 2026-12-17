// Clustering at one epoch, in the coordinates of a survey's fiducial cosmology.
// Lengths are comoving Mpc. A power spectrum maps k in 1/Mpc to P(k) in Mpc³.
// Kaiser (1987), the dispersion model and Alcock–Paczyński scaling. See the module README.

#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/cosmology/inference.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/special_functions/bessel.hpp>

namespace astronomy::large_scale_structure {

using Multipoles = std::array<double, 3>;  // ℓ = 0, 2, 4, in that order

inline Multipoles legendre_even(double mu) {
  const double x = mu * mu;
  return {1, (3 * x - 1) / 2, (35 * x * x - 30 * x + 3) / 8};
}

struct Dilation {
  double transverse = 1, radial = 1;  // true length divided by fiducial length
};

// Purely geometrical. A change of the physical sound horizon belongs in the spectrum.
inline Dilation dilation(const cosmology::Distances& truth, const cosmology::Distances& fiducial, double z) {
  if (!(z > 0 && std::isfinite(z))) throw std::invalid_argument("dilation requires a positive finite redshift");
  return {truth.across(z) / fiducial.across(z), truth.along(z) / fiducial.along(z)};
}

struct RedshiftSpace {
  double bias = 1, growth = 0;     // linear b and f = d ln D / d ln a
  double pair_dispersion = 0;      // rms of the pairwise line-of-sight displacement in Mpc
  Dilation geometry{};
};

// P_obs(k,μ) = (b + f μ_t²)² P(k_t) exp[−(σ_pair k_t μ_t)²/2] / (q_perp² q_parallel).
// Separate the two components before rescaling to keep the transverse and radial limits exact.
template <class Power>
double redshift_power(const Power& matter, double k, double mu, const RedshiftSpace& model) {
  const auto [qt, qr] = model.geometry;
  if (!(k > 0 && std::isfinite(k) && std::abs(mu) <= 1 && qt > 0 && std::isfinite(qt) && qr > 0 && std::isfinite(qr)
        && std::isfinite(model.bias) && std::isfinite(model.growth) && model.pair_dispersion >= 0 && std::isfinite(model.pair_dispersion)))
    throw std::invalid_argument("redshift_power requires a positive k, |mu| <= 1 and finite physical parameters");
  const double along = k * mu / qr, across = k * std::sqrt((1 - mu) * (1 + mu)) / qt;
  const double wave = std::hypot(along, across);
  if (!(wave > 0 && std::isfinite(wave))) throw std::domain_error("invalid rescaled wave number");
  const double cosine = along / wave, factor = model.bias + model.growth * cosine * cosine;
  const double smear = model.pair_dispersion * along;
  const double p = matter(wave) * factor * factor * std::exp(-0.5 * smear * smear) / (qt * qt * qr);
  if (!(p >= 0 && std::isfinite(p))) throw std::domain_error("invalid redshift-space power");
  return p;
}

namespace detail {
template <class Power>
Multipoles project(const Power& matter, double k, const RedshiftSpace& model, const calx::quadrature::Rule& rule) {
  Multipoles sum{};
  for (std::size_t i = 0; i < rule.x.size(); ++i) {
    const double mu = (rule.x[i] + 1) / 2;
    const double p = 0.5 * rule.w[i] * redshift_power(matter, k, mu, model);
    const auto l = legendre_even(mu);
    for (std::size_t m = 0; m < 3; ++m) sum[m] += (4 * m + 1) * l[m] * p;
  }
  return sum;
}
}  // namespace detail

// Even multipoles need only the integral on 0 ≤ μ ≤ 1.
template <class Power>
Multipoles power_multipoles(const Power& matter, double k, const RedshiftSpace& model, std::size_t angular_order = 32) {
  return detail::project(matter, k, model, calx::quadrature::gauss_legendre(angular_order));
}

// ξ_ℓ(s) = i^ℓ ∫ k² dk j_ℓ(ks) P_ℓ(k) / (2π²) on a declared band of fiducial k.
// Cache the spectrum once, so each new separation needs only the Bessel functions.
// The caller controls the oscillatory integral by refining panels and widening the band.
class CorrelationTransform {
 public:
  template <class Power>
  CorrelationTransform(const Power& matter, const RedshiftSpace& model, double first, double last,
                       std::size_t panels = 256, std::size_t angular_order = 32) {
    if (!(first >= 0 && last > first && std::isfinite(last) && panels > 0))
      throw std::invalid_argument("CorrelationTransform requires an increasing nonnegative band and positive panel count");
    const auto angles = calx::quadrature::gauss_legendre(angular_order);
    static const auto rule = calx::quadrature::gauss_legendre(12);
    const double width = (last - first) / static_cast<double>(panels);
    for (std::size_t j = 0; j < panels; ++j) {
      for (std::size_t i = 0; i < rule.x.size(); ++i) {
        const double k = first + width * (j + 0.5 * (1 + rule.x[i]));
        const double w = k * k * width * rule.w[i] / (4 * std::numbers::pi * std::numbers::pi);
        const auto p = detail::project(matter, k, model, angles);
        nodes_.push_back({k, {w * p[0], -w * p[1], w * p[2]}});
      }
    }
  }

  Multipoles operator()(double separation) const {
    if (!(separation >= 0 && std::isfinite(separation))) throw std::invalid_argument("expected a nonnegative finite separation");
    Multipoles sum{};
    for (const auto& node : nodes_) {
      const double x = node.k * separation;
      if (!std::isfinite(x)) throw std::domain_error("overflow in k times separation");
      double j[5];
      calx::special_functions::spherical_bessel(4, x, j);
      for (std::size_t m = 0; m < 3; ++m) sum[m] += j[2 * m] * node.weight[m];
    }
    return sum;
  }

 private:
  struct Node { double k; Multipoles weight; };
  std::vector<Node> nodes_;
};

}  // namespace astronomy::large_scale_structure
