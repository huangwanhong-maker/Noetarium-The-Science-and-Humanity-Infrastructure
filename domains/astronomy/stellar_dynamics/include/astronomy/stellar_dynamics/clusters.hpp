// Finite, self-gravitating clusters in physis's System representation. Mass parameters are Gm.
// Direct summation here also returns the energy of each star in the field of the others.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/stellar_dynamics/potentials.hpp>
#include <physis/gravitation/n_body.hpp>
#include <physis/mechanics/encounters.hpp>

namespace astronomy::stellar_dynamics {

using physis::gravitation::System;

namespace detail {
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
}  // namespace detail

// Draw independent equal-mass stars in the untruncated, isotropic Plummer equilibrium.
// Stream supplies uniform() on (0,1) and beta(a,b), as does calx::random::Stream.
// The sample retains its statistical centre and virial fluctuations until virialised().
template <class Stream>
inline System plummer_cluster(std::size_t count, double gm, double a, Stream& stream) {
  if (count < 2 || !detail::positive(gm) || !detail::positive(a))
    throw std::invalid_argument("stellar_dynamics: at least two stars, positive GM and Plummer scale required");
  auto draw = [&] {
    const double u = stream.uniform();
    if (!(u > 0 && u < 1)) throw std::domain_error("stellar_dynamics: uniform draw outside (0,1)");
    return u;
  };
  auto direction = [&](double length) {
    const double z = 2 * draw() - 1, azimuth = 2 * std::numbers::pi * draw();
    const double projected = length * std::sqrt(1 - z * z);
    return Vec3{projected * std::cos(azimuth), projected * std::sin(azimuth), length * z};
  };
  System stars;
  stars.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    // M(<r)/M = (1 + (a/r)²)^(-3/2). At fixed r, f(E) proportional to (-E)^(7/2)
    // and the velocity volume element v² dv give v²/v_esc² ~ Beta(3/2,9/2).
    const double r = a / std::sqrt(std::expm1((-2.0 / 3) * std::log(draw())));
    const double q2 = stream.beta(1.5, 4.5);
    if (!(q2 >= 0 && q2 < 1)) throw std::domain_error("stellar_dynamics: invalid squared speed fraction");
    const double v = std::sqrt(2 * q2 * gm / std::hypot(a, r));
    stars.push_back({gm / static_cast<double>(count), direction(r), direction(v)});
  }
  return stars;
}

struct ClusterSummary {
  double gm = 0;
  Vec3 centre{}, velocity{};
  double kinetic = 0, potential = 0;           // internal energies multiplied by G
  std::vector<double> specific_energy;         // in input order, excludes each star's self-field
  std::vector<std::pair<double, double>> shells;  // radius, enclosed GM

  double virial_ratio() const { return kinetic / -potential; }
  double dispersion_1d() const { return std::sqrt(2 * kinetic / (3 * gm)); }

  // Smallest stellar radius enclosing at least the specified mass fraction, with no interpolation.
  double radius_enclosing(double fraction) const {
    if (!(fraction > 0 && fraction <= 1 && !shells.empty()))
      throw std::invalid_argument("stellar_dynamics: mass fraction must lie in (0,1]");
    const auto found = std::lower_bound(shells.begin(), shells.end(), fraction * gm,
                                        [](auto shell, double target) { return shell.second < target; });
    return (found == shells.end() ? shells.back() : *found).first;
  }
};

inline ClusterSummary cluster_summary(const System& stars) {
  using namespace physis::geometry::operators;
  if (stars.size() < 2) throw std::invalid_argument("stellar_dynamics: cluster needs two or more stars");
  ClusterSummary c;
  for (const auto& star : stars) {
    if (!(detail::positive(star.gm) && std::isfinite(norm(star.r)) && std::isfinite(norm(star.v))))
      throw std::invalid_argument("stellar_dynamics: invalid stellar mass or phase-space state");
    c.gm += star.gm;
    c.centre = c.centre + star.gm * star.r;
    c.velocity = c.velocity + star.gm * star.v;
  }
  c.centre = (1 / c.gm) * c.centre;
  c.velocity = (1 / c.gm) * c.velocity;
  c.shells.reserve(stars.size());
  c.specific_energy.resize(stars.size());
  for (std::size_t i = 0; i < stars.size(); ++i) {
    const auto& star = stars[i];
    const Vec3 v = star.v - c.velocity;
    c.specific_energy[i] = 0.5 * dot(v, v);
    c.kinetic += star.gm * c.specific_energy[i];
    c.shells.emplace_back(norm(star.r - c.centre), star.gm);
    for (std::size_t j = 0; j < i; ++j) {
      const double d = norm(star.r - stars[j].r);
      if (!detail::positive(d)) throw std::domain_error("stellar_dynamics: coincident stars or invalid separation");
      c.specific_energy[i] -= stars[j].gm / d;
      c.specific_energy[j] -= star.gm / d;
      c.potential -= star.gm * stars[j].gm / d;
    }
  }
  std::sort(c.shells.begin(), c.shells.end());
  for (std::size_t i = 1; i < c.shells.size(); ++i) c.shells[i].second += c.shells[i-1].second;
  return c;
}

// Shift to the centre of mass and set the exact finite-sample kinetic/potential ratio Q.
inline System virialised(System stars, double Q = 0.5) {
  using namespace physis::geometry::operators;
  if (!(Q >= 0 && std::isfinite(Q))) throw std::invalid_argument("stellar_dynamics: invalid virial ratio");
  const auto c = cluster_summary(stars);
  if (c.kinetic == 0 && Q > 0) throw std::domain_error("stellar_dynamics: no internal motion to rescale");
  const double factor = Q == 0 ? 0 : std::sqrt(Q / c.virial_ratio());
  for (auto& star : stars) {
    star.r = star.r - c.centre;
    star.v = factor * (star.v - c.velocity);
  }
  return stars;
}

// Spitzer-Hart half-mass relaxation time for equal masses. Pass ln Lambda itself.
inline double half_mass_relaxation_time(std::size_t count, double gm, double half_mass_radius, double log_lambda) {
  if (count < 2 || !detail::positive(gm) || !detail::positive(half_mass_radius) || !detail::positive(log_lambda))
    throw std::invalid_argument("stellar_dynamics: invalid cluster parameters or Coulomb logarithm");
  return 0.138 * static_cast<double>(count) / log_lambda * half_mass_radius * std::sqrt(half_mass_radius / gm);
}

// Distant-tide approximation for a small satellite on a circular orbit in the host's midplane.
// A Plummer cluster uses its mass inside r_J. For a point cluster supply zero scale.
inline double jacobi_radius(const Galaxy& host, double R, double gm, double plummer_scale = 0) {
  if (!detail::positive(R) || !detail::positive(gm) || !(plummer_scale >= 0 && std::isfinite(plummer_scale)))
    throw std::invalid_argument("stellar_dynamics: invalid circular orbit or cluster");
  const auto f = host.spheres(R);
  // 4 Omega² - kappa² = 3 g/R - 4 pi G rho in a sphere. At z=0 the disc
  // has the radial field of a Plummer component with scale a+b.
  double tide = 3 * f.g / R - f.four_pi_g_rho;
  for (auto [mass, a, b] : host.discs) {
    if (!detail::positive(mass) || !detail::positive(b) || !(a >= 0 && std::isfinite(a)))
      throw std::invalid_argument("stellar_dynamics: invalid host disc");
    const double d = std::hypot(R, a + b);
    tide += 3 * mass / d / d / d * (R / d) * (R / d);
  }
  if (!(tide > 16 * std::numeric_limits<double>::epsilon() * f.g / R && std::isfinite(tide)))
    throw std::domain_error("stellar_dynamics: unresolved or nonextensive radial tide");
  const double point = std::cbrt(gm / tide);
  if (point <= plummer_scale) return 0;  // no positive solution for this central density
  return std::sqrt((point - plummer_scale) * (point + plummer_scale));
}

// A pericentre below d. For physical contact use d = R1 + R2, gm_pair = G(m1 + m2).
inline double encounter_cross_section(double gm_pair, double d, double v_infinity) {
  if (!detail::positive(gm_pair) || !detail::positive(d) || !detail::positive(v_infinity))
    throw std::invalid_argument("stellar_dynamics: invalid encounter parameters");
  const double b = physis::mechanics::impact_parameter(d, v_infinity, gm_pair);
  return std::numbers::pi * b * b;
}

// Rate per target in a uniform background. The relative velocity has three independent
// Gaussian components of dispersion sigma_rel and no mean drift. Average the product sigma(v)*v.
inline double maxwellian_encounter_rate(double gm_pair, double d, double number_density, double sigma_rel) {
  if (!detail::positive(gm_pair) || !detail::positive(d) || !detail::positive(sigma_rel) ||
      !(number_density >= 0 && std::isfinite(number_density)))
    throw std::invalid_argument("stellar_dynamics: invalid encounter rate parameters");
  return number_density * std::sqrt(8 * std::numbers::pi) * d * (d * sigma_rel + gm_pair / sigma_rel);
}

}  // namespace astronomy::stellar_dynamics
