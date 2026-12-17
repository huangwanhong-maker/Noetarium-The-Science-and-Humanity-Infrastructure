// A small-field along-scan model. Position angle is measured east from north.
// Times are TCB seconds from one stated reference epoch, angles in radians.
// For the orbital terms see Halbwachs et al. (2023), A&A 674, A9.
#pragma once

#include <astronomy/astrometry/plate.hpp>
#include <physis/mechanics/two_body.hpp>

#include <optional>

namespace astronomy::astrometry {

inline constexpr double au_m = 149597870700.0;  // IAU 2012 B2

// First-order displacement per radian of parallax. Observer from the solar
// system barycentre, axes ICRS, metres. Subtract the observer from the source.
inline Tangent parallax_factors(Direction star, const std::array<double, 3>& observer_m) {
  detail::validate(star);
  for (double x : observer_m)
    if (!std::isfinite(x)) throw std::invalid_argument("astrometry: invalid observer position");
  const auto [x, y, z] = observer_m;
  const double c = std::cos(star.ra), s = std::sin(star.ra);
  return {(x * s - y * c) / au_m, ((x * c + y * s) * std::sin(star.dec) - z * std::cos(star.dec)) / au_m};
}

struct Scan {
  double t, angle;
  Tangent parallax;       // dimensionless factors
  double offset, sigma;   // along-scan offset from the fixed direction and standard error
};

struct OrbitTrial {
  double period, eccentricity, periastron_time;
};

struct ThieleInnes {
  double A, B, F, G;  // north = AX + FY, east = BX + GY
  double semimajor_axis() const {
    return 0.5 * (std::hypot(A + G, B - F) + std::hypot(A - G, B + F));
  }
  double inclination() const {
    const double pro = std::hypot(A + G, B - F), retro = std::hypot(A - G, B + F);
    if (pro + retro == 0) throw std::domain_error("astrometry: zero orbit has no inclination");
    return 2 * std::atan2(std::sqrt(retro), std::sqrt(pro));
  }
};

struct Solution {
  Tangent position, proper_motion;  // (Δα cos δ, Δδ) and derivatives in rad/s
  double parallax;
  std::optional<ThieleInnes> orbit;
  calx::linalg::Matrix covariance;  // position, proper motion, parallax, [A, B, F, G]
  double chi_squared;
  std::size_t degrees_of_freedom;  // conditional on a fixed trial
};

// Solve all linear parameters together, including the parallax. A negative
// estimate is a possible measurement. It is never silently clipped or inverted.
inline Solution fit_scans(std::span<const Scan> scans, std::optional<OrbitTrial> trial = {}) {
  if (trial && (!(trial->period > 0 && std::isfinite(trial->period)) ||
                !(trial->eccentricity >= 0 && trial->eccentricity < 1) || !std::isfinite(trial->periastron_time)))
    throw std::invalid_argument("astrometry: need a finite elliptic orbit");
  const std::size_t n = trial ? 9 : 5;
  calx::linalg::Rectangular design(scans.size(), n);
  std::vector<double> b(scans.size());
  for (std::size_t i = 0; i < scans.size(); ++i) {
    const auto& [t, angle, p, offset, sigma] = scans[i];
    if (!(sigma > 0 && std::isfinite(sigma)) || !std::isfinite(t) || !std::isfinite(angle))
      throw std::invalid_argument("astrometry: invalid scan");
    const double u = std::sin(angle) / sigma, v = std::cos(angle) / sigma;
    design(i, 0) = u;
    design(i, 1) = v;
    design(i, 2) = u * t;
    design(i, 3) = v * t;
    design(i, 4) = u * p.east + v * p.north;
    if (trial) {
      const auto [period, e, tau] = *trial;
      const double M = 2 * std::numbers::pi * (std::remainder(t - tau, period) / period);
      const double E = physis::mechanics::eccentric_anomaly(M, e);
      const double X = std::cos(E) - e, Y = std::sqrt((1 - e) * (1 + e)) * std::sin(E);
      design(i, 5) = v * X;
      design(i, 6) = u * X;
      design(i, 7) = v * Y;
      design(i, 8) = u * Y;
    }
    b[i] = offset / sigma;
  }
  auto fit = detail::solve(std::move(design), b);
  const auto& x = fit.values;
  Solution out{{x[0], x[1]}, {x[2], x[3]}, x[4], {}, std::move(fit.covariance), fit.chi_squared, scans.size() - n};
  if (trial) out.orbit = ThieleInnes{x[5], x[6], x[7], x[8]};
  return out;
}

struct OrbitSearch {
  OrbitTrial trial;
  Solution best;
  double delta_chi_squared;  // improvement over the five-parameter fit
  std::size_t degenerate_trials;
};

// Profile the linear parameters over the supplied grid. An annual orbit can
// be indistinguishable from parallax. Keep count of unidentifiable trials.
inline OrbitSearch search_orbit(std::span<const Scan> scans, std::span<const OrbitTrial> trials) {
  if (trials.empty() || scans.size() <= 9) throw std::invalid_argument("astrometry: need trial orbits and more than nine scans");
  const double baseline = fit_scans(scans).chi_squared;
  std::optional<OrbitSearch> best;
  std::size_t skipped = 0;
  for (const auto& trial : trials) {
    try {
      auto fit = fit_scans(scans, trial);
      const double improvement = baseline - fit.chi_squared;
      if (!best || improvement > best->delta_chi_squared)
        best = OrbitSearch{trial, std::move(fit), improvement, 0};
    } catch (const std::domain_error&) {
      ++skipped;
    }
  }
  if (!best) throw std::domain_error("astrometry: no identifiable orbit on this grid");
  best->degenerate_trials = skipped;
  return std::move(*best);
}

}  // namespace astronomy::astrometry
