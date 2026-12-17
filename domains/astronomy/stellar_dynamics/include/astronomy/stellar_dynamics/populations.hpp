// A continuous piecewise power law for birth masses, and a normalized action
// distribution for a phase-mixed tracer population in a fixed spherical field.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/stellar_dynamics/actions.hpp>
#include <astronomy/stellar_dynamics/clusters.hpp>

namespace astronomy::stellar_dynamics {

// dN/dm ~ m^(-alpha). Break masses in any one mass unit. The density is per
// unit mass and integrates to one, including the continuity factors at breaks.
class MassSpectrum {
 public:
  MassSpectrum(std::vector<double> breaks, std::vector<double> slopes)
      : edge_(std::move(breaks)), alpha_(std::move(slopes)) {
    if (alpha_.empty() || edge_.size() != alpha_.size() + 1 || !detail::positive(edge_.front()))
      throw std::invalid_argument("MassSpectrum: one more edge than slope required");
    double amplitude = 1;
    for (std::size_t i = 0; i < alpha_.size(); ++i) {
      const double a = edge_[i], b = edge_[i+1];
      if (!(detail::positive(b) && b > a && std::isfinite(alpha_[i])))
        throw std::invalid_argument("MassSpectrum: positive ordered edges and finite exponents required");
      amplitude_.push_back(amplitude);
      total_ += amplitude * a * integral(a, b, 1 - alpha_[i]);
      cumulative_.push_back(total_);
      amplitude *= std::pow(b / a, -alpha_[i]);
    }
    if (!detail::positive(total_)) throw std::domain_error("MassSpectrum: normalization out of range");
  }

  // A Kroupa-like stellar IMF in solar masses, excluding brown dwarfs.
  static MassSpectrum kroupa(double upper = 100) { return {{0.08, 0.5, upper}, {1.3, 2.3}}; }

  double density(double m) const {
    if (!std::isfinite(m)) throw std::invalid_argument("MassSpectrum: nonfinite mass");
    if (m < edge_.front() || m > edge_.back()) return 0;
    const auto i = index(m);
    return amplitude_[i] * std::pow(m / edge_[i], -alpha_[i]) / total_;
  }
  double cdf(double m) const {
    if (!std::isfinite(m)) throw std::invalid_argument("MassSpectrum: nonfinite mass");
    if (m <= edge_.front()) return 0;
    if (m >= edge_.back()) return 1;
    const auto i = index(m);
    return (cumulative_[i] + amplitude_[i] * edge_[i] * integral(edge_[i], m, 1 - alpha_[i])) / total_;
  }
  double quantile(double probability) const {
    if (!(probability >= 0 && probability <= 1)) throw std::invalid_argument("MassSpectrum: invalid quantile");
    if (probability == 0) return edge_.front();
    if (probability == 1) return edge_.back();
    const double target = probability * total_;
    const auto i = static_cast<std::size_t>(std::lower_bound(cumulative_.begin() + 1, cumulative_.end(), target)
                                            - cumulative_.begin() - 1);
    const double z = (target - cumulative_[i]) / (amplitude_[i] * edge_[i]), p = 1 - alpha_[i];
    return std::clamp(edge_[i] * std::exp(p == 0 ? z : std::log1p(p * z) / p), edge_[i], edge_[i+1]);
  }
  double moment(double k) const {
    if (!std::isfinite(k)) throw std::invalid_argument("MassSpectrum: invalid moment order");
    double value = 0;
    for (std::size_t i = 0; i < alpha_.size(); ++i)
      value += amplitude_[i] * std::pow(edge_[i], k + 1) * integral(edge_[i], edge_[i+1], k + 1 - alpha_[i]);
    return value / total_;
  }

 private:
  std::vector<double> edge_, alpha_, amplitude_, cumulative_{0.0};
  double total_ = 0;
  std::size_t index(double m) const {
    return std::lower_bound(edge_.begin() + 1, edge_.end(), m) - edge_.begin() - 1;
  }
  static double integral(double a, double b, double p) {
    const double u = std::log(b / a);
    return p == 0 ? u : std::expm1(p * u) / p;
  }
};

// Sample masses first, then the phase-space coordinates in the Plummer field of
// their actual sum. Initial positions and velocities are independent of mass.
template <class Stream>
inline System plummer_population(std::size_t n, const MassSpectrum& spectrum, double gm_per_unit, double scale,
                                 Stream& stream) {
  if (n < 2 || !detail::positive(gm_per_unit) || !detail::positive(scale))
    throw std::invalid_argument("plummer_population: invalid count or mass and length scales");
  std::vector<double> gm(n);
  double total = 0;
  for (double& x : gm) {
    x = gm_per_unit * spectrum.quantile(stream.uniform());
    total += x;
  }
  auto stars = plummer_cluster(n, total, scale, stream);
  for (std::size_t i = 0; i < n; ++i) stars[i].gm = gm[i];
  return stars;
}

struct Actions { double jr, jtheta, jphi; };

inline Actions population_actions(const SphericalActions& a) { return {a.jr, a.jtheta, a.jphi}; }

struct TracerKinematics {
  double density, radial_variance, tangential_variance;  // one tangential component
  double beta() const { return 1 - tangential_variance / radial_variance; }
};

// Exponential member of the spherical action family of Pascale et al.
// f(J) is a density per unit six-dimensional phase volume, normalized to one.
// J_phi is signed, J_theta + |J_phi| = L. The potential is held fixed.
class ExponentialPopulation {
 public:
  ExponentialPopulation(double action_scale, double eta) : scale_(action_scale), eta_(eta) {
    if (!detail::positive(scale_) || !detail::positive(eta_))
      throw std::invalid_argument("ExponentialPopulation: positive scale and angular weight required");
  }
  double action_scale() const { return scale_; }
  double angular_weight() const { return eta_; }

  double log_density(Actions a) const {
    const double L = angular(a);
    return 2 * std::log(eta_) - std::log(2.0) - 3 * std::log(2 * std::numbers::pi * scale_) - (a.jr + eta_ * L) / scale_;
  }

  template <class Stream>
  Actions draw(Stream& stream) const {
    const double jr = scale_ * stream.exponential(), jtheta = scale_ / eta_ * stream.exponential();
    const double absolute = scale_ / eta_ * stream.exponential();
    return {jr, jtheta, stream.uniform() < 0.5 ? absolute : -absolute};
  }

  // Maximum likelihood for complete independent draws, no observational errors.
  static ExponentialPopulation fit(std::span<const Actions> sample) {
    if (sample.empty()) throw std::invalid_argument("ExponentialPopulation: no actions");
    double radial = 0, total = 0;
    for (const auto a : sample) {
      total += angular(a);
      radial += a.jr;
    }
    if (!(radial > 0 && total > 0)) throw std::domain_error("ExponentialPopulation: boundary maximum");
    return {radial / static_cast<double>(sample.size()), 2 * radial / total};
  }

  // Integrate f and velocity moments over the local bound velocity sphere.
  // Sign symmetry halves the polar integral. Use mu=cos(angle to the radius).
  TracerKinematics at(const SphericalPotential& potential, double r, std::size_t order = 24) const {
    if (!detail::positive(r) || order < 4) throw std::invalid_argument("ExponentialPopulation: invalid radius or order");
    const double escape = std::sqrt(-2 * potential(r).phi);
    const auto rule = calx::quadrature::gauss_legendre(order);
    double rho = 0, radial = 0, tangential = 0;
    for (std::size_t i = 0; i < order; ++i) {
      const double v = 0.5 * escape * (1 + rule.x[i]);
      for (std::size_t j = 0; j < order; ++j) {
        // mu = sin(theta) makes the tangential speed smooth at radial motion.
        const double theta = std::numbers::pi / 4 * (1 + rule.x[j]);
        const double c = std::cos(theta), vr = v * std::sin(theta), vt = v * c;
        const auto orbit = spherical_actions(potential, {r, 0, 0}, {vr, vt, 0});
        const double w = std::numbers::pi * std::numbers::pi / 2 * escape * v * v * c * rule.w[i] * rule.w[j]
                         * std::exp(log_density(population_actions(orbit)));
        rho += w;
        radial += w * vr * vr;
        tangential += 0.5 * w * vt * vt;
      }
    }
    if (!detail::positive(rho)) throw std::domain_error("ExponentialPopulation: unresolved density");
    return {rho, radial / rho, tangential / rho};
  }

 private:
  double scale_, eta_;
  static double angular(Actions a) {
    if (!(a.jr >= 0 && a.jtheta >= 0 && std::isfinite(a.jr) && std::isfinite(a.jtheta) && std::isfinite(a.jphi)))
      throw std::invalid_argument("ExponentialPopulation: invalid actions");
    return a.jtheta + std::abs(a.jphi);
  }
};

}  // namespace astronomy::stellar_dynamics
