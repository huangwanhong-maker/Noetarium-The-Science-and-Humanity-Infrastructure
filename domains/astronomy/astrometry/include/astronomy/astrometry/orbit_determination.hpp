// Preliminary small-body orbits and differential corrections from angular astrometry.
// One coherent system of length and time units throughout. Angles are radians.
// The observing site is inertial, relative to the attracting centre at reception.
// See astrometry/orbit_determination.md for the statistical model and seed limitations.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/astrometry/plate.hpp>
#include <physis/mechanics/kepler_transition.hpp>
#include <physis/mechanics/orbit_determination.hpp>

namespace astronomy::astrometry {

struct OrbitObservation {
  double time;
  physis::mechanics::Vec3 site;
  Direction sky;
  double sigma_east, sigma_north;  // tangent standard errors, including cos(dec) in the east component
  double correlation = 0;
};

struct KeplerModel {
  double gm;
  double light_speed = std::numeric_limits<double>::infinity();  // geometric observations by default
};

struct OrbitState {
  double epoch;
  physis::mechanics::Vec3 position, velocity;
};

struct OrbitOptions {
  std::size_t max_iterations = 40;
  double rank_tolerance = 1e-11;   // relative threshold on pivoted QR after scaling
  double fit_tolerance = 1e-6;     // projected residual norm in whitened coordinates
};

struct OrbitProjection {
  Direction sky;
  double range, light_time;
  physis::mechanics::Vec3 sight;
  // Derivatives with respect to x,y,z,vx,vy,vz at the orbit epoch.
  std::array<physis::mechanics::Vec3, 6> d_sight;
  std::array<double, 6> d_range;
};

struct OrbitResidual {
  Tangent offset, whitened;  // computed minus observed in the local spherical log chart
  double range, light_time;
  std::array<Tangent, 6> d_offset;
};

struct OrbitFit {
  KeplerModel model;
  OrbitState state;
  std::vector<OrbitResidual> residuals;
  double chi_squared, scaled_condition;
  std::size_t degrees_of_freedom, iterations;
  physis::mechanics::Mat6 factor;  // state covariance = factor times its transpose

  physis::mechanics::Mat6 covariance() const {
    physis::mechanics::Mat6 c{};
    for (std::size_t i = 0; i < 6; ++i)
      for (std::size_t j = 0; j < 6; ++j)
        for (std::size_t k = 0; k < 6; ++k) c[i][j] += factor[i][k] * factor[j][k];
    for (std::size_t i = 0; i < 6; ++i)
      if (!(c[i][i] > 0 && std::isfinite(c[i][i]))) throw std::domain_error("unresolved state covariance");
    return c;
  }
};

struct OrbitForecast {
  Direction sky;
  double range, light_time;
  double sigma_east, sigma_north, correlation, sigma_range;  // state uncertainty only
};

struct OrbitDetermination {
  std::vector<OrbitFit> solutions;  // sorted by chi_squared, all at the same epoch
  std::size_t triplets = 0, degenerate = 0, no_seed = 0;  // counts by triplet
  double largest_volume = 0;
  std::size_t seeds = 0, rank_deficient = 0, failed = 0, merged = 0;  // counts by seed

  const OrbitFit& best() const {
    if (solutions.empty()) throw std::domain_error("no corrected orbit");
    return solutions.front();
  }
};

struct UnobservableOrbit : std::domain_error {
  UnobservableOrbit() : std::domain_error("rank-deficient angular orbit fit") {}
};

namespace orbit_detail {
namespace pm = physis::mechanics;
using pm::Vec3;
using pm::dot;
using pm::cross;
using pm::norm;
using namespace physis::geometry::operators;

struct Frame { Vec3 line, east, north; };

inline Frame frame(Direction d) {
  const double x = std::cos(d.ra), y = std::sin(d.ra), z = std::sin(d.dec), h = std::cos(d.dec);
  return {{h * x, h * y, z}, {-y, x, 0.}, {-x * z, -y * z, h}};
}

inline void validate(KeplerModel model) {
  if (!(model.gm > 0 && std::isfinite(model.gm) && model.light_speed > 0))
    throw std::invalid_argument("invalid gravity or light speed");
}

inline void validate(const OrbitObservation& o) {
  detail::validate(o.sky);
  if (!(std::isfinite(o.time) && std::isfinite(norm(o.site)) && o.sigma_east > 0 &&
        std::isfinite(o.sigma_east) && o.sigma_north > 0 && std::isfinite(o.sigma_north) &&
        std::abs(o.correlation) < 1))
    throw std::invalid_argument("invalid angular observation");
}

inline void validate(KeplerModel model, std::span<const OrbitObservation> obs, OrbitOptions options) {
  validate(model);
  if (obs.size() < 3 || !options.max_iterations ||
      !(options.rank_tolerance > 0 && options.rank_tolerance < 1 &&
        options.fit_tolerance > 0 && options.fit_tolerance < 1))
    throw std::invalid_argument("invalid orbit correction options or insufficient observations");
  for (std::size_t i = 0; i < obs.size(); ++i) {
    validate(obs[i]);
    if (i && obs[i].time < obs[i - 1].time) throw std::invalid_argument("orbit observations out of order");
  }
  if (!std::isfinite(obs.back().time - obs.front().time))
    throw std::invalid_argument("unrepresentable arc length");
}

inline void check_state(const OrbitState& x, KeplerModel m) {
  if (!(std::isfinite(x.epoch) && norm(x.position) > 0 && std::isfinite(norm(x.position)) &&
        norm(x.velocity) < m.light_speed && norm(cross(x.position, x.velocity)) > 0))
    throw std::domain_error("invalid or radial Kepler state");
}

// Solve for the delay, keeping the small correction separate from the absolute time.
inline OrbitProjection observe(KeplerModel m, const OrbitState& state, double time, const Vec3& site) {
  const double dt = time - state.epoch;
  double delay = 0.;
  constexpr double tol = 64 * std::numeric_limits<double>::epsilon();
  for (int k = 0; k < 16; ++k) {
    const double t = dt - delay;
    if (!std::isfinite(t)) break;
    const auto [r, v] = pm::propagate(state.position, state.velocity, t, m.gm);
    const Vec3 relative = r - site;
    const double range = norm(relative);
    if (!(range > 0 && std::isfinite(range) && norm(v) < m.light_speed)) break;
    const Vec3 n = (1 / range) * relative;
    const double transit = range / m.light_speed, slope = 1 + dot(n, v) / m.light_speed;
    if (!(slope > 0 && std::isfinite(transit))) break;
    if (std::abs(transit - delay) > tol * transit) {
      delay += (transit - delay) / slope;
      continue;
    }
    double ra = std::atan2(n[1], n[0]);
    if (ra < 0) ra += 2 * std::numbers::pi;
    OrbitProjection out{{ra, std::atan2(n[2], std::hypot(n[0], n[1]))}, range, delay, n, {}, {}};
    const auto flow = pm::propagate_with_transition(state.position, state.velocity, t, m.gm);
    for (std::size_t j = 0; j < 6; ++j) {
      const Vec3 a{flow.phi[0][j], flow.phi[1][j], flow.phi[2][j]};
      // Implicit differentiation of range = |r(time - range / c) - site(time)|.
      const double dr = dot(n, a) / slope;
      out.d_range[j] = dr;
      out.d_sight[j] = (1 / range) * (a - (dr / m.light_speed) * v - dr * n);
      if (!(std::isfinite(dr) && std::isfinite(norm(out.d_sight[j]))))
        throw std::domain_error("unresolved astrometric derivative");
    }
    return out;
  }
  throw std::domain_error("undefined range or unconverged light time");
}

inline Tangent whiten(const OrbitObservation& o, Tangent e) {
  const double a = e.east / o.sigma_east;
  const double b = (e.north / o.sigma_north - o.correlation * a) / std::sqrt(1 - o.correlation * o.correlation);
  if (!(std::isfinite(a) && std::isfinite(b))) throw std::domain_error("unresolved angular uncertainty");
  return {a, b};
}

inline OrbitResidual residual(KeplerModel m, const OrbitState& state, const OrbitObservation& o) {
  const auto p = observe(m, state, o.time, o.site);
  const auto [u, e, f] = frame(o.sky);
  const double x = dot(e, p.sight), y = dot(f, p.sight), z = dot(u, p.sight), h = std::hypot(x, y);
  if (z < 0 && h < 1e-10) throw std::domain_error("antipodal angular residual");
  const double theta = std::atan2(h, z), scale = h == 0 ? 1 : theta / h;
  const Tangent d{scale * x, scale * y};
  OrbitResidual out{d, whiten(o, d), p.range, p.light_time, {}};
  for (std::size_t j = 0; j < 6; ++j) {
    const auto& dn = p.d_sight[j];
    const double dx = dot(e, dn), dy = dot(f, dn);
    out.d_offset[j] = {dx, dy};
    if (h == 0) continue;
    // Radial and transverse derivatives of (theta / h) (x,y).
    const double a = x / h, b = y / h, dh = a * dx + b * dy;
    const double dtheta = z * dh - h * dot(u, dn);
    out.d_offset[j] = {a * dtheta + scale * (dx - a * dh), b * dtheta + scale * (dy - b * dh)};
  }
  return out;
}

struct Evaluation {
  std::vector<OrbitResidual> rows;
  double loss = 0.;
};

inline Evaluation evaluate(KeplerModel m, const OrbitState& x, std::span<const OrbitObservation> obs) {
  check_state(x, m);
  Evaluation fit;
  fit.rows.reserve(obs.size());
  for (const auto& o : obs) {
    const auto [a, b] = fit.rows.emplace_back(residual(m, x, o)).whitened;
    fit.loss += a * a + b * b;
  }
  if (!std::isfinite(fit.loss)) throw std::domain_error("angular loss overflow");
  return fit;
}

struct Linearization {
  std::array<double, 2> scale;
  calx::linalg::Qr qr;
  std::vector<double> y;
  double projected;
};

inline Linearization linearize(std::span<const OrbitObservation> obs, const Evaluation& fit, OrbitOptions options) {
  namespace la = calx::linalg;
  la::Rectangular design(2 * obs.size(), 6);
  std::vector<double> rhs(2 * obs.size());
  std::array<double, 2> scale{};
  for (std::size_t i = 0; i < obs.size(); ++i) {
    rhs[2 * i] = -fit.rows[i].whitened.east;
    rhs[2 * i + 1] = -fit.rows[i].whitened.north;
    for (std::size_t j = 0; j < 6; ++j) {
      const auto [a, b] = whiten(obs[i], fit.rows[i].d_offset[j]);
      design(2 * i, j) = a;
      design(2 * i + 1, j) = b;
      scale[j / 3] = std::hypot(scale[j / 3], a, b);
    }
  }
  // One scale for position, one for velocity. Keep weak directions within either block visible.
  for (double s : scale) if (!(s > 0 && std::isfinite(s))) throw UnobservableOrbit();
  for (std::size_t i = 0; i < design.rows; ++i)
    for (std::size_t j = 0; j < 6; ++j) design(i, j) /= scale[j / 3];
  auto qr = la::qr(std::move(design), true, options.rank_tolerance);
  if (qr.rank != 6) throw UnobservableOrbit();
  auto y = la::apply_qt(qr, rhs);
  double step = 0.;
  for (int i = 0; i < 6; ++i) step = std::hypot(step, y[i]);
  return {scale, std::move(qr), std::move(y), step};
}

inline OrbitFit correct(KeplerModel model, std::span<const OrbitObservation> obs, OrbitState state,
                        OrbitOptions options) {
  namespace la = calx::linalg;
  auto fit = evaluate(model, state, obs);
  for (std::size_t iter = 0; ; ++iter) {
    const auto [scale, qr, y, step] = linearize(obs, fit, options);
    const auto r = la::r_factor(qr);
    // Below this floor the predicted decrease is at the scale of roundoff in chi-squared.
    const double floor = 2 * std::sqrt(std::numeric_limits<double>::epsilon() * fit.loss);
    if (step <= std::max(options.fit_tolerance, floor)) {
      const auto ri = la::upper_inverse(r);
      pm::Mat6 factor{};
      double inverse_norm = 0.;
      for (std::size_t i = 0; i < 6; ++i) {
        const auto row = qr.permutation[i];
        for (std::size_t j = i; j < 6; ++j) {
          inverse_norm = std::hypot(inverse_norm, ri(i, j));
          factor[row][j] = ri(i, j) / scale[row / 3];
          if (!std::isfinite(factor[row][j])) throw std::domain_error("unresolved orbit covariance");
        }
      }
      return {model, state, std::move(fit.rows), fit.loss, std::numbers::sqrt2 * inverse_norm,
              2 * obs.size() - 6, iter, factor};
    }
    if (iter == options.max_iterations) throw std::runtime_error("orbit correction did not converge");
    const auto delta = la::solve_upper(r, std::span<const double>(y.data(), 6));
    bool improved = false;
    for (double alpha = 1.; alpha >= 0x1p-22; alpha *= .5) {
      OrbitState trial = state;
      for (std::size_t i = 0; i < 6; ++i) {
        const std::size_t j = qr.permutation[i];
        (j < 3 ? trial.position : trial.velocity)[j % 3] += alpha * delta[i] / scale[j / 3];
      }
      try {
        auto next = evaluate(model, trial, obs);
        // Subtracting nearly equal directions can obscure the last decrease in loss.
        // Within a narrow numerical tie, take a full step if it halves the projected residual.
        const double tie = std::sqrt(std::numeric_limits<double>::epsilon()) * (1 + fit.loss);
        if (next.loss < fit.loss || (alpha == 1. && next.loss - fit.loss <= tie &&
                                    linearize(obs, next, options).projected < .5 * step)) {
          state = trial;
          fit = std::move(next);
          improved = true;
          break;
        }
      } catch (const std::domain_error&) {}  // a shorter step may stay within the model
    }
    if (!improved) throw std::runtime_error("orbit correction stalled before convergence");
  }
}

inline bool same_orbit(const OrbitFit& a, const OrbitFit& b) {
  const double radius = norm(a.state.position);
  const double speed = std::max(norm(a.state.velocity), std::sqrt(a.model.gm / radius));
  return norm(a.state.position - b.state.position) < 1e-8 * radius &&
         norm(a.state.velocity - b.state.velocity) < 1e-8 * speed;
}
}  // namespace orbit_detail

inline OrbitProjection project_orbit(KeplerModel model, const OrbitState& state, double time,
                                     const physis::mechanics::Vec3& site) {
  orbit_detail::validate(model);
  orbit_detail::check_state(state, model);
  if (!std::isfinite(time) || !std::isfinite(physis::mechanics::norm(site)))
    throw std::invalid_argument("invalid orbit projection event");
  return orbit_detail::observe(model, state, time, site);
}

inline OrbitResidual orbit_residual(KeplerModel model, const OrbitState& state, const OrbitObservation& obs) {
  orbit_detail::validate(model);
  orbit_detail::validate(obs);
  orbit_detail::check_state(state, model);
  return orbit_detail::residual(model, state, obs);
}

// Transport the covariance square root instead of differencing large correlated variances.
inline OrbitForecast forecast_orbit(const OrbitFit& fit, double time, const physis::mechanics::Vec3& site) {
  namespace od = orbit_detail;
  const auto p = project_orbit(fit.model, fit.state, time, site);
  const auto basis = od::frame(p.sky);
  double se = 0., sn = 0., sr = 0., en = 0.;
  for (std::size_t j = 0; j < 6; ++j) {
    double e = 0., n = 0., r = 0.;
    for (std::size_t k = 0; k < 6; ++k) {
      e += od::dot(basis.east, p.d_sight[k]) * fit.factor[k][j];
      n += od::dot(basis.north, p.d_sight[k]) * fit.factor[k][j];
      r += p.d_range[k] * fit.factor[k][j];
    }
    se = std::hypot(se, e);
    sn = std::hypot(sn, n);
    sr = std::hypot(sr, r);
    en += e * n;
  }
  if (!(se > 0 && sn > 0 && sr > 0 && std::isfinite(se * sn) && se * sn > 0 &&
        std::isfinite(en) && std::isfinite(sr))) throw std::domain_error("unresolved orbit forecast");
  return {p.sky, p.range, p.light_time, se, sn, std::clamp(en / (se * sn), -1., 1.), sr};
}

inline OrbitFit correct_orbit(KeplerModel model, std::span<const OrbitObservation> obs, OrbitState seed,
                              OrbitOptions options = {}) {
  orbit_detail::validate(model, obs, options);
  return orbit_detail::correct(model, obs, seed, options);
}

// All triples on at most five evenly spaced sample indices by default. Pass explicit
// index triples to choose the seed observations. Every correction uses the complete arc.
inline OrbitDetermination determine_orbits(KeplerModel model, std::span<const OrbitObservation> obs,
                                           OrbitOptions options = {},
                                           std::span<const std::array<std::size_t, 3>> triples = {}) {
  namespace pm = physis::mechanics;
  namespace od = orbit_detail;
  od::validate(model, obs, options);
  OrbitDetermination out;
  const double epoch = obs[obs.size() / 2].time;
  auto start = [&](std::array<std::size_t, 3> idx) {
    if (!(idx[0] < idx[1] && idx[1] < idx[2] && idx[2] < obs.size()))
      throw std::invalid_argument("invalid orbit observation indices");
    ++out.triplets;
    std::array<pm::DirectionSighting, 3> q;
    for (std::size_t i = 0; i < 3; ++i) {
      const auto& o = obs[idx[i]];
      q[i] = {o.time, o.site, od::frame(o.sky).line};
    }
    const double volume = std::abs(pm::dot(q[0].direction, pm::cross(q[1].direction, q[2].direction)));
    out.largest_volume = std::max(out.largest_volume, volume);
    // A central observer has no baseline for the Gauss range polynomial,
    // even if measurement noise moves the three directions out of a plane.
    const bool central = pm::norm(q[0].site) == 0 && pm::norm(q[1].site) == 0 && pm::norm(q[2].site) == 0;
    if (volume < 1e-12 || q[0].t == q[1].t || q[1].t == q[2].t || central) {
      ++out.degenerate;
      return;
    }
    std::vector<pm::AnglesOnlyOrbit> seeds;
    try {
      seeds = pm::angles_only(q, model.gm);
    } catch (const std::domain_error&) {
      ++out.no_seed;
      return;
    } catch (const std::runtime_error&) {
      ++out.no_seed;
      return;
    }
    if (seeds.empty()) ++out.no_seed;
    out.seeds += seeds.size();
    for (const auto& seed : seeds) {
      try {
        // The Gauss seed is geometric. Approximate its middle epoch by emission time.
        const double dt = (epoch - q[1].t) + seed.range[1] / model.light_speed;
        const auto [r, v] = pm::propagate(seed.r, seed.v, dt, model.gm);
        auto fit = od::correct(model, obs, {epoch, r, v}, options);
        auto found = std::find_if(out.solutions.begin(), out.solutions.end(),
                                  [&](const auto& other) { return od::same_orbit(other, fit); });
        if (found == out.solutions.end()) out.solutions.push_back(std::move(fit));
        else {
          ++out.merged;
          if (fit.chi_squared < found->chi_squared) *found = std::move(fit);
        }
      } catch (const UnobservableOrbit&) {
        ++out.rank_deficient;
      } catch (const std::domain_error&) {
        ++out.failed;
      } catch (const std::runtime_error&) {
        ++out.failed;
      }
    }
  };
  if (triples.empty()) {
    const std::size_t count = std::min<std::size_t>(obs.size(), 5);
    auto row = [&](std::size_t i) { return i * (obs.size() - 1) / (count - 1); };
    for (std::size_t i = 0; i < count; ++i)
      for (std::size_t j = i + 1; j < count; ++j)
        for (std::size_t k = j + 1; k < count; ++k) start({row(i), row(j), row(k)});
  } else {
    for (const auto& idx : triples) start(idx);
  }
  std::stable_sort(out.solutions.begin(), out.solutions.end(),
                   [](const auto& a, const auto& b) { return a.chi_squared < b.chi_squared; });
  return out;
}

}  // namespace astronomy::astrometry
