#include <astronomy/astrometry/orbit_determination.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <numbers>
#include <random>
#include <string>
#include <vector>

namespace {
using namespace astronomy::astrometry;
using namespace physis::geometry::operators;
using physis::mechanics::Vec3;
using physis::mechanics::norm;
constexpr double gm = .000295912208285591, c = 173.14463267424;
constexpr double arcsec = std::numbers::pi / 648000.;
constexpr KeplerModel delayed{gm, c};
constexpr double radius = 1.55, inclination = .65, phase = -.5;
constexpr std::array<double, 13> times{-44., -33., -26., -18., -13., -6., 0., 5., 11., 19., 25., 32., 44.};

Vec3 site(double time) {
  const double u = .35 + std::sqrt(gm) * time;
  return {std::cos(u), std::sin(u), 0};
}

OrbitState circular(double time) {
  const double rate = std::sqrt(gm / (radius * radius * radius)), u = phase + rate * time;
  const double a = radius * std::cos(u), b = radius * std::sin(u);
  return {time, {a, b * std::cos(inclination), b * std::sin(inclination)},
          rate * Vec3{-b, a * std::cos(inclination), a * std::sin(inclination)}};
}

// Independently generated observations. Closed-form motion on both circles and
// bisection for photon emission avoid the propagator and Newton iteration under test.
OrbitObservation observe(double time, int i, bool retarded = true) {
  const auto station = site(time);
  double lo = 0., hi = retarded ? .1 : 0.;
  for (int k = 0; k < 60; ++k) {
    const double d = .5 * (lo + hi);
    if (norm(circular(time - d).position - station) > c * d) lo = d;
    else hi = d;
  }
  const auto r = circular(time - lo).position - station;
  const Direction sky{std::atan2(r[1], r[0]), std::atan2(r[2], std::hypot(r[0], r[1]))};
  return {time, station, sky, (.19 + .03 * (i % 3)) * arcsec, (.29 - .02 * (i % 4)) * arcsec,
          i % 2 ? -.45 : .6};
}

void perturb(OrbitObservation& o, double a, double b) {
  o.sky.ra += a * o.sigma_east / std::cos(o.sky.dec);
  const double rho = o.correlation;
  o.sky.dec += o.sigma_north * (rho * a + std::sqrt(1 - rho * rho) * b);
}

std::vector<OrbitObservation> observations(bool noisy) {
  std::vector<OrbitObservation> obs;
  for (int i = 0; i < int(times.size()); ++i) {
    auto o = observe(times[i], i);
    if (noisy) perturb(o, 1.4 * std::sin(2.5 * i + .35), 1.2 * std::cos(1.4 * i - .27));
    obs.push_back(o);
  }
  return obs;
}

using calx::verification::Suite;

template <class Exception, class F>
bool rejects(F action) {
  try { action(); } catch (const Exception&) { return true; }
  return false;
}

void ambiguity(Suite& s) {
  const double dt = .27 / std::sqrt(gm);
  for (bool retarded : {false, true}) {
    const KeplerModel model = retarded ? delayed : KeplerModel{gm};
    const std::array arc{observe(-dt, 0, retarded), observe(0., 1, retarded), observe(dt, 2, retarded)};
    const auto result = determine_orbits(model, arc);
    s.require(retarded ? "two distinct light-time corrected solutions" : "two distinct geometric solutions",
              result.solutions.size() == 2 && result.seeds >= 2 && !result.degenerate && !result.failed);
    double best = 1e10, worst = 0., max_error = 0.;
    for (const auto& fit : result.solutions) {
      s.require("three directions exactly constrain each branch", fit.chi_squared < 1e-10 && !fit.degrees_of_freedom);
      for (std::size_t i = 0; i < arc.size(); ++i) {
        const auto [ra, dec] = arc[i].sky;
        const Vec3 sight{std::cos(dec) * std::cos(ra), std::cos(dec) * std::sin(ra), std::sin(dec)};
        const auto n = project_orbit(model, fit.state, arc[i].time, arc[i].site).sight;
        max_error = std::max(max_error, norm(n - sight));
      }
      const auto d = orbit_residual(model, fit.state, observe(67., 0, retarded)).offset;
      const double miss = std::hypot(d.east, d.north);
      best = std::min(best, miss);
      worst = std::max(worst, miss);
      if (miss < 1e-7) {
        s.check("physical branch position from analytic circular motion", norm(fit.state.position - circular(0).position), 3e-10);
        s.check("physical branch velocity", norm(fit.state.velocity - circular(0).velocity), 1e-11);
      }
    }
    s.check("held-out day 67 selects the known orbit", best, 1e-10, "rad");
    s.require("false branch departs by over four degrees on day 67", worst > .07);
    s.check("both solutions reproduce all three directions", max_error, 1e-11);
  }
}

void benchmark(Suite& s) {
  const auto obs = observations(true);
  const auto result = determine_orbits(delayed, obs);
  const auto& fit = result.best();
  s.require("all seed outcomes accounted for", result.triplets == 10 && result.merged > 0 &&
            result.seeds == result.solutions.size() + result.merged + result.failed + result.rank_deficient);
  s.require("condition and positive degrees of freedom", fit.degrees_of_freedom == 20 &&
            fit.scaled_condition > 80 && fit.scaled_condition < 85);
  // Independent SciPy DOP853, Brent light-time roots, finite-difference fit and SVD.
  // Regenerate with tests/orbit_reference.py.
  s.check("weighted residual against SciPy", fit.chi_squared - 19.81897364251617, 2e-6);
  s.check("fitted position against SciPy", norm(fit.state.position -
          Vec3{1.36025690069889, -.59158600103137, -.4497241857278}), 3e-9, "au");
  s.check("fitted velocity against SciPy", norm(fit.state.velocity -
          Vec3{.00662435243996, .00965295842245, .00733832265675}), 4e-11, "au/day");
  const auto cov = fit.covariance();
  const std::array sigma{4.39626704189426e-6, 9.31243911761665e-6, 4.71435510251430e-6,
                         1.17541511840100e-7, 5.98424768041918e-8, 9.54952679223054e-8};
  for (std::size_t j = 0; j < 6; ++j)
    s.check("state standard error against SVD " + std::to_string(j), std::sqrt(cov[j][j]) / sigma[j] - 1, 2e-7);
  const auto pred = forecast_orbit(fit, 67., site(67.));
  s.check("predicted angles against SciPy", std::hypot(pred.sky.ra - 5.74612576349923, pred.sky.dec - .05297830835576),
          5e-10, "rad");
  s.check("predicted range against SciPy", pred.range - 1.71850943345105, 6e-9, "au");
  s.check("one-way light cone", c * pred.light_time - pred.range, 4e-14, "au");
  s.check("east uncertainty", pred.sigma_east / 1.41883107100427e-6 - 1, 5e-7);
  s.check("north uncertainty", pred.sigma_north / 1.09081087369098e-6 - 1, 5e-7);
  s.check("angular correlation", pred.correlation - .509374780254609, 5e-7);
  s.check("range uncertainty", pred.sigma_range / 1.99080385805961e-5 - 1, 5e-7);

  const auto geometric = correct_orbit({gm}, obs, fit.state);
  s.require("omitting light time shifts this fit", geometric.chi_squared > fit.chi_squared + 10 &&
            norm(geometric.state.position - circular(0).position) > 9e-5);
  const std::array<std::array<std::size_t, 3>, 1> triples{{{0, 6, 12}}};
  const auto single = determine_orbits(delayed, obs, {}, triples);
  s.require("one chosen triplet still fits all rows", single.triplets == 1 && single.best().residuals.size() == obs.size());
  s.check("chosen triplet recovers same optimum", single.best().chi_squared - fit.chi_squared, 1e-7);

  auto scaled = obs;
  constexpr double au = 149597870700., day = 86400.;
  for (auto& o : scaled) {
    o.time = o.time * day + 1.e9;
    o.site = au * o.site;
    o.sky.ra += 2 * std::numbers::pi;
    o.sigma_east *= 3;
    o.sigma_north *= 3;
  }
  const auto si = determine_orbits({gm * au * au * au / day / day, c * au / day}, scaled);
  const auto& converted = si.best();
  s.check("length, time, epoch and RA wrapping invariance", norm((1 / au) * converted.state.position - fit.state.position), 1e-9);
  s.check("rescaling the astrometric error model", 9 * converted.chi_squared - fit.chi_squared, 1e-7);
  s.check("standard errors retain physical units", converted.covariance()[4][4] / cov[4][4] /
          std::pow(3 * au / day, 2) - 1., 2e-8);
}

void jacobians(Suite& s) {
  auto o = observe(37., 2);
  // A large residual exposes planar approximations to both the value and derivative.
  o.sky.ra -= 1.35;
  o.sky.dec += .38;
  const auto x = circular(0);
  const auto d = orbit_residual(delayed, x, o);
  const auto p = project_orbit(delayed, x, o.time, o.site);
  const double cos_angle = std::sin(o.sky.dec) * std::sin(p.sky.dec) +
                          std::cos(o.sky.dec) * std::cos(p.sky.dec) * std::cos(o.sky.ra - p.sky.ra);
  s.check("log-map length equals the great-circle angle",
          std::hypot(d.offset.east, d.offset.north) - std::acos(cos_angle), 1e-14, "rad");
  double worst = 0.;
  for (std::size_t j = 0; j < 6; ++j) {
    const double h = j < 3 ? 2e-6 : 3e-8;
    auto shift = [&](double step) {
      auto z = x;
      (j < 3 ? z.position : z.velocity)[j % 3] += step;
      return orbit_residual(delayed, z, o);
    };
    const auto a = shift(h), b = shift(-h);
    const double weight = j < 3 ? 1. : .01;
    worst = std::max({worst, weight * std::abs((a.offset.east - b.offset.east) / (2*h) - d.d_offset[j].east),
                      weight * std::abs((a.offset.north - b.offset.north) / (2*h) - d.d_offset[j].north),
                      weight * std::abs((a.range - b.range) / (2*h) - p.d_range[j])});
  }
  s.check("spherical and retarded-time derivatives by central differences", worst, 2e-9);

  // An unbound conic with eccentricity two, |a| = 1 and pericentre at time zero.
  const double anomaly = .5, light_speed = 50.;
  const Vec3 station{0., 0., 1.};
  const Vec3 path = Vec3{2 - std::cosh(anomaly), std::sqrt(3.) * std::sinh(anomaly), 0.} - station;
  const double received = 2 * std::sinh(anomaly) - anomaly + norm(path) / light_speed;
  const OrbitState open{0., {1., 0., 0.}, {0., std::sqrt(3.), 0.}};
  const auto unbound = project_orbit({1., light_speed}, open, received, station);
  s.check("retarded hyperbolic flight by hyperbolic anomaly", norm(unbound.range * unbound.sight - path), 5e-14);

  const OrbitState polar{0., {0, 0, 1}, {0, 1, 0}};
  const OrbitObservation pole{0., {}, {4., std::numbers::pi / 2}, 1., 1.};
  s.check("local chart remains regular at the pole", orbit_residual({1}, polar, pole).offset.north, 1e-15);
  auto opposite = pole;
  opposite.sky.dec *= -1;
  s.require("antipodal log map is undefined", rejects<std::domain_error>([&] { orbit_residual({1}, polar, opposite); }));
}

void covariance_trials(Suite& s) {
  // Test local uncertainty conditional on the known branch, with independent noise.
  std::mt19937_64 rng(306015);
  auto uniform = [&] { return (double(rng() >> 12) + .5) * 0x1p-52; };
  constexpr int trials = 200;
  int inside = 0;
  double mean = 0.;
  for (int j = 0; j < trials; ++j) {
    auto obs = observations(false);
    for (auto& o : obs) {
      const double a = std::sqrt(-2 * std::log(uniform())), t = 2 * std::numbers::pi * uniform();
      perturb(o, a * std::cos(t), a * std::sin(t));
    }
    const auto fit = correct_orbit(delayed, obs, circular(0.));
    const auto pred = forecast_orbit(fit, 67., site(67.));
    const auto d = orbit_residual(delayed, fit.state, observe(67., 0)).offset;
    const double u = d.east / pred.sigma_east, v = d.north / pred.sigma_north, r = pred.correlation;
    const double statistic = (u*u - 2*r*u*v + v*v) / (1 - r*r);
    inside += statistic < -2 * std::log(.05);
    mean += fit.chi_squared / trials;
  }
  s.check("mean chi-square in 200 injections minus 20", mean - 20., 1.5);
  s.check("day 67 latent-direction coverage minus 95 percent", double(inside)/trials - .95, .055);
}

void limits(Suite& s) {
  auto obs = observations(false);
  const auto truth = circular(0.);
  for (auto& o : obs) o.sky.dec = 0.;
  const auto empty = determine_orbits(delayed, obs);
  s.require("coplanar lines diagnosed", empty.triplets == empty.degenerate && empty.largest_volume == 0 &&
            empty.solutions.empty() && rejects<std::domain_error>([&] { empty.best(); }));
  obs = observations(true);
  for (auto& o : obs) o.site = {};
  const auto central = determine_orbits(delayed, obs);
  s.require("central sites cannot initialize ranges from a Gauss triple",
            central.largest_volume > 1e-4 && central.degenerate == central.triplets);
  obs.assign(5, observe(0., 0));
  s.require("repeated time has no measurable velocity", rejects<UnobservableOrbit>([&] { correct_orbit(delayed, obs, truth); }));
  auto narrow = [](double width) {
    std::vector<OrbitObservation> arc;
    for (int i = -4; i <= 4; ++i) arc.push_back(observe(width * i / 4, i + 4));
    return arc;
  };
  const auto short_arc = correct_orbit(delayed, narrow(.1), truth);
  s.require("weakly observable arc retains large uncertainty", short_arc.scaled_condition > 1e7 &&
            forecast_orbit(short_arc, 0., site(0.)).sigma_range > 2.);
  s.require("adjustable rank threshold rejects weak arc", rejects<UnobservableOrbit>([&] {
    correct_orbit(delayed, narrow(.1), truth, {.rank_tolerance = 1e-5});
  }));
  obs = observations(false);
  auto seed = truth;
  seed.position[0] += .01;
  s.require("an iteration limit reports failure", rejects<std::runtime_error>([&] {
    correct_orbit(delayed, obs, seed, {.max_iterations = 1});
  }));
  const std::array<std::array<std::size_t, 3>, 1> invalid{{{0, 3, obs.size()}}};
  s.require("invalid seed indices", rejects<std::invalid_argument>([&] { determine_orbits(delayed, obs, {}, invalid); }));
  s.require("undefined range", rejects<std::domain_error>([&] { project_orbit(delayed, truth, 0., truth.position); }));
  s.require("zero gravity", rejects<std::invalid_argument>([&] { determine_orbits({0.}, obs); }));
  s.require("unphysical speed", rejects<std::domain_error>([&] { project_orbit({gm, .001}, truth, 1., {}); }));
  obs[0].correlation = 1.;
  s.require("singular observation covariance", rejects<std::invalid_argument>([&] { determine_orbits(delayed, obs); }));
  obs[0] = obs.back();
  s.require("unordered times", rejects<std::invalid_argument>([&] { determine_orbits(delayed, obs); }));
  obs[0].time = std::numeric_limits<double>::quiet_NaN();
  s.require("nonfinite times", rejects<std::invalid_argument>([&] { determine_orbits(delayed, obs); }));
}
}  // namespace

int main() {
  Suite s;
  ambiguity(s);
  benchmark(s);
  jacobians(s);
  covariance_trials(s);
  limits(s);
  return s.done();
}
