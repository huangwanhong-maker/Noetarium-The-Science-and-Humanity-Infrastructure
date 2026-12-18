#include "kepler.hpp"
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <string_view>

namespace {
using namespace astronomy::transit_inference;
using calx::verification::Suite;
template <class Exception = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F f) {
  bool rejected = false;
  try {
    f();
  } catch (const Exception&) {
    rejected = true;
  }
  s.require(name, rejected);
}
double diff(const Vector& x, const Vector& y) {
  if (x.size() != y.size()) return INFINITY;
  double d = 0;
  for (std::size_t j = 0; j < x.size(); ++j) {
    if (!std::isfinite(x[j] - y[j])) return INFINITY;
    d = std::max(d, std::abs(x[j] - y[j]));
  }
  return d;
}
double square(const Vector& x) { return std::inner_product(x.begin(), x.end(), x.begin(), 0.); }

void orbit_tests(Suite& s) {
  namespace t = astronomy::transits;
  const Planet p{3.1, 7., .07, .43, 10.2};
  const Passage event(p, 24);
  const t::Transit original{p.period, p.epoch, p.ratio, p.impact, p.axis};
  const auto& c = event.contacts();
  s.check("circular duration", c.duration() - t::duration(original), 1e-13);
  s.check("circular full duration", c.full_duration() - t::flat_duration(original), 1e-13);
  s.check("circular minimum", c.minimum, 1e-15);
  s.check("phase wrapping", event.flux(p.epoch + .03 + 12 * p.period) - event.flux(p.epoch + .03), 1e-13);
  s.check("midpoint flux", event.flux(p.epoch) - t::flux(original, p.epoch, p.limb()), 1e-14);
  s.require("behind the star",
            event.flux(p.epoch + .5 * p.period) == 1 && std::isinf(event.separation(p.epoch + .5 * p.period)));
  auto limb = p.limb();
  s.check("Kipping linear term", limb.u1 - .4, 1e-15);
  s.check("Kipping quadratic term", limb.u2 - .1, 1e-15);
  auto grazing = p;
  grazing.impact = 1.04;
  const Passage partial(grazing);
  s.require("grazing limits", !partial.contacts().second && !partial.contacts().third &&
                                  partial.contacts().full_duration() == 0 && partial.flux(p.epoch) < 1);
  auto diluted = p;
  diluted.dilution = .36;
  s.check("constant contaminant", Passage(diluted).flux(p.epoch) - (.36 + .64 * event.flux(p.epoch)), 1e-14);

  Planet central{10., 0, .05, 0., 50.};
  central.q1 = 0;
  const Passage edge(central, 32);
  s.check("uniform central occultation", edge.flux(0) - .9975, 2e-15);
  s.check("transit within long exposure", (1 - edge.flux(.01, 2.)) - .1 * (1 - edge.flux(.01, .2)), 1e-15);
  s.check("exposure crossing cycle boundary", edge.flux(5., 10) - edge.flux(0., 10), 1e-14);
  s.require("never miss a narrow transit", edge.flux(0, 10) < 1);

  // 50-digit independent roots in eccentric anomaly. The stationary
  // point solves d(X^2+Y^2)/dE=0, with X,Y the projected ellipse.
  const Planet ecc{4.25, 0, .13, .65, 8.1, .47, -1.07};
  const Passage ellipse(ecc, 40);
  const auto& r = ellipse.contacts();
  s.check("inferior conjunction convention", ellipse.separation(0) - .65, 1e-13);
  s.check("inclination", std::cos(ellipse.inclination()) - .060534432091489669, 1e-14);
  s.check("minimum separation time", r.minimum + .001905609072940533, 1e-13);
  s.check("minimum separation", r.closest - .6498233978938897, 1e-13);
  s.check("first contact", r.first + .118454231490822694, 1e-13);
  s.check("second contact", *r.second + .074730328625352685, 1e-13);
  s.check("third contact", *r.third - .07090575657687350, 1e-13);
  s.check("fourth contact", r.fourth - .11459332719821093, 1e-13);
  s.check("ingress position", ellipse.separation(-.02) - .6655555988873708, 1e-13);
  s.check("egress position", ellipse.separation(.02) - .67275596696340635, 1e-13);
  s.require("three timing conventions differ",
            std::abs(r.minimum) > .001 && std::abs(r.minimum - std::midpoint(r.first, r.fourth)) > 1e-5);
  // batman-package 2.5.3, 1024-point Gauss-Legendre time quadrature.
  s.check("eccentric integrated center", ellipse.flux(0, .01) - .9822198571444887, 1e-7);
  s.check("eccentric internal contact", ellipse.flux(-.07, .03) - .9848749263046067, 1e-7);
  s.check("eccentric external contact", ellipse.flux(.104, .048) - .9961262478771907, 1e-7);
  s.check("integral invariant to bin subdivision",
          ellipse.flux(.104, .048) - .5 * (ellipse.flux(.092, .024) + ellipse.flux(.116, .024)), 2e-10);

  double worst = 0;
  constexpr double pi = std::numbers::pi;
  for (double b : {0., .41, .99, 1.09})
    for (double w : {-pi, -2.2, -pi / 2, -.001, 0., .81, pi / 2, pi, 7.3})
      for (double e : {.01, .6, .94}) {
        Planet x{3., 0., .1, b, 1.12 / (1 - e), e, w};
        Passage trial(x);
        const auto& h = trial.contacts();
        auto test = [&](double u, double target) { worst = std::max(worst, std::abs(trial.separation(u) - target)); };
        test(h.first, 1.1);
        test(h.fourth, 1.1);
        test(h.minimum, h.closest);
        if (h.second) {
          test(*h.second, .9);
          test(*h.third, .9);
        }
        if (!(h.first < 0 && h.fourth > 0 && h.closest <= b + 1e-12)) worst = INFINITY;
      }
  s.check("contacts over 108 high-eccentricity and grazing cases", worst, 2e-10);
}

// Direct integral of exp(-|s-t|/tau) for disjoint intervals, including
// point samples. This construction uses no state propagation.
Matrix dense(std::span<const Sample> rows, const Noise& noise) {
  Matrix c(rows.size());
  for (std::size_t i = 0; i < c.n; ++i) {
    const auto a = rows[i];
    c(i, i) = a.error * a.error + noise.jitter * noise.jitter;
    for (std::size_t j = 0; j <= i; ++j) {
      const auto b = rows[j];
      if (a.segment != b.segment) continue;
      for (auto kernel : noise.terms) {
        const double x = a.width / kernel.days, y = b.width / kernel.days;
        auto average = [](double u) { return u > 0 ? std::sinh(.5 * u) / (.5 * u) : 1.; };
        const double rho = i == j ? (x > 0 ? 2 * (x + std::expm1(-x)) / (x * x) : 1.)
                                  : average(x) * average(y) * std::exp(-std::abs(a.time - b.time) / kernel.days);
        c(i, j) += rho * kernel.sd * kernel.sd;
      }
      c(j, i) = c(i, j);
    }
  }
  return c;
}

void noise_tests(Suite& s) {
  std::vector<Sample> sample;
  for (std::size_t g : {2, 8}) {
    for (int k = 0; k < 11; ++k)
      sample.push_back({k * .061 + (k >= 5 ? .17 : 0.), k % 4 == 0 ? 0. : .011 * (1 + k % 4),
                        1. + .02 * std::sin(1.84 * k + g), .005 + .002 * (k % 3), g});
  }
  const Noise noise{.001, {{.014, .08}, {.008, .002}, {.011, 1.2}}};
  const Whitening w(sample, noise);
  const Matrix c = dense(sample, noise);
  const auto chol = calx::linalg::cholesky(c);
  double ld = 0;
  Vector x, y;
  for (std::size_t i = 0; i < c.n; ++i) {
    ld += 2 * std::log(chol.l(i, i));
    x.push_back(sample[i].flux - 1);
    y.push_back(std::cos(i * .31));
  }
  auto wx = w.apply(x), wy = w.adjoint(y);
  auto z = x;
  for (std::size_t i = 0; i < c.n; ++i) {
    for (std::size_t j = 0; j < i; ++j)
      z[i] -= chol.l(i, j) * z[j];
    z[i] /= chol.l(i, i);
  }
  s.check("innovation transform versus dense Cholesky", diff(wx, z), 5e-13);
  s.check("covariance log determinant", w.log_determinant() - ld, 1e-11);
  s.check("innovation adjoint",
          std::inner_product(wx.begin(), wx.end(), y.begin(), 0.) - std::inner_product(x.begin(), x.end(), wy.begin(), 0.),
          1e-12);
  s.check("precision operator", diff(w.adjoint(wx), calx::linalg::cholesky_solve(chol, x)), 1e-10);
  auto independent = x;
  for (std::size_t i = 0; i < 11; ++i)
    independent[i] += i;
  auto wi = w.apply(independent);
  s.require("state reset across segments", std::equal(wi.begin() + 11, wi.end(), wx.begin() + 11));

  const Likelihood raw(sample, noise, {-1});
  const Vector one(c.n, 1);
  const auto direct = raw.assess(one);
  s.check("mean model score without nuisance terms", direct.chi2 - square(z), 1e-11);
  s.check("absolute likelihood normalization",
          direct.log_likelihood + .5 * (square(z) + ld + c.n * std::log(2 * std::numbers::pi)), 1e-11);
  s.check("no restricted penalty without baseline", direct.restricted - direct.log_likelihood, 1e-14);
  Vector latent = calx::linalg::cholesky_solve(chol, x);
  for (std::size_t i = 0; i < c.n; ++i)
    latent[i] = x[i] - (sample[i].error * sample[i].error + 1e-6) * latent[i];
  s.check("conditional mean of correlated flux", diff(direct.correlated, latent), 1e-13);
  const Likelihood local(sample, noise, {2, {y}});
  const auto nuisance = local.assess(one);
  s.check("projection preserves GLS score", square(local.project(one)) - nuisance.chi2, 1e-10);
  s.require("baseline counts by segment", nuisance.baseline.size() == 2 && nuisance.baseline[0].coefficients.size() == 4 &&
                                              nuisance.residual_count == 14);
  const auto wd = w.apply(y);
  s.check("slope normal equation", std::inner_product(wd.begin(), wd.end(), nuisance.innovations.begin(), 0.), 1e-10);
  const auto flat = Likelihood(sample, {}, {-1}).assess(one);
  s.check("white noise posterior", diff(flat.correlated, Vector(c.n)), 1e-16);
  auto scaled = sample;
  for (auto& row : scaled)
    row.error *= 2;
  s.check("white chi-square scale", Likelihood(scaled, {}, {-1}).assess(one).chi2 - .25 * flat.chi2, 1e-12);

  const std::array short_row{Sample{0, 1.e-9, 1, .002}};
  const double tiny = Whitening(short_row, {0, {{.4, 1}}}).log_determinant();
  s.check("short-exposure limit", std::exp(tiny) - (.16 * (1 - 1e-9 / 3) + 4e-6), 1e-15);
  const std::array long_row{Sample{0, 1.e3, 1, .002}};
  const double large = Whitening(long_row, {0, {{.4, 1}}}).log_determinant();
  s.check("variance suppressed by averaging", std::exp(large) - (.16 * .001998 + 4e-6), 1e-16);

  std::vector<Sample> run;
  for (int j = 0; j < 15000; ++j)
    run.push_back({j * .01, .01, 1, .001});
  const Whitening wide(run, noise);
  s.require("long run with touching exposures",
            std::isfinite(wide.log_determinant()) && wide.apply(Vector(run.size(), 0)).back() == 0);
}

std::vector<Sample> inject(Planet p) {
  Passage event(p, 6);
  std::vector<Sample> data;
  for (int n = -1; n <= 1; ++n) {
    for (int j = -20; j <= 20; ++j) {
      const double t = p.epoch + p.period * n + j * .006;
      const double y = event.flux(t, .005) + .001 * n + .0005 * j / 20;
      data.push_back({t, .005, y, .0003, std::size_t(n + 1)});
    }
  }
  return data;
}

void fit_tests(Suite& s) {
  Planet p{3., 1., .12, .64, 8.2, .17, .4};
  auto rows = inject(p);
  const Noise noise{.0001, {{.0002, .03}}};
  const Likelihood data(rows, noise);
  auto start = p;
  start.epoch += .001;
  start.period -= .0005;
  start.ratio += .01;
  start.impact -= .03;
  start.axis += .2;
  const std::array free{Bound{&Planet::period, 2.98, 3.02}, Bound{&Planet::epoch, .99, 1.01},
                        Bound{&Planet::ratio, .07, .17}, Bound{&Planet::impact, .3, .95}, Bound{&Planet::axis, 7., 10.}};
  const auto solved = fit(data, start, free, {6});
  s.require("five parameters with six nuisance coefficients", solved.converged && solved.rank == 5 &&
                                                                  !solved.near_boundary && solved.covariance &&
                                                                  solved.evaluation.residual_count == 117);
  s.check("retrieve period", solved.planet.period - p.period, 1e-9);
  s.check("retrieve epoch", solved.planet.epoch - p.epoch, 1e-9);
  s.check("retrieve radius ratio", solved.planet.ratio - p.ratio, 1e-8);
  s.check("retrieve impact", solved.planet.impact - p.impact, 1e-7);
  s.check("retrieve scaled axis", solved.planet.axis - p.axis, 1e-6);
  s.check("retrieve centered baseline", solved.evaluation.baseline[2].coefficients[0] - .001, 1e-9);
  s.check("retrieve baseline slope", solved.evaluation.baseline[1].coefficients[1] - .0005, 1e-9);
  s.check("noiseless residual", solved.evaluation.chi2, 1e-11);
  s.require("positive timing and radius variances", solved.timing_variance(8) > 0 && (*solved.covariance)(2, 2) > 0);
  s.check("propagate an earlier ephemeris",
          solved.timing_variance(-7) - solved.timing_variance(0) - 49 * (*solved.covariance)(0, 0) +
              14 * (*solved.covariance)(0, 1),
          1e-17);
  const double sigma = std::sqrt((*solved.covariance)(2, 2));
  const auto slices = profile(data, solved.planet, free, &Planet::ratio, Vector{.12 - sigma, .12, .12 + sigma}, {6});
  s.require("profile reoptimizes other parameters",
            slices[0].converged && slices[2].converged && std::abs(slices[0].optimum.impact - p.impact) > 1e-5);
  s.check("profile minimum", slices[1].chi2, 1e-10);
  s.check("one-sigma profile left side", slices[0].chi2 - 1, .12);
  s.check("one-sigma profile right side", slices[2].chi2 - 1, .12);
  const auto early = fit(data, start, free, {6, 1});
  s.require("iteration limit visible", !early.converged && !early.covariance);
  auto ld = p;
  ld.q1 -= .08;
  ld.q2 += .06;
  const auto fitted_limb = fit(data, ld, std::array{Bound{&Planet::q1, .05, .85}, Bound{&Planet::q2, .05, .8}}, {6});
  s.check("retrieve first limb coordinate", fitted_limb.planet.q1 - p.q1, 1e-7);
  s.check("retrieve second limb coordinate", fitted_limb.planet.q2 - p.q2, 1e-7);
  auto altered = p;
  altered.omega = .51;
  altered.eccentricity = .19;
  const auto shape =
      fit(data, altered, std::array{Bound{&Planet::eccentricity, .01, .3}, Bound{&Planet::omega, -.5, 1.}}, {6});
  s.check("retrieve eccentricity", shape.planet.eccentricity - p.eccentricity, 1e-7);
  s.check("retrieve argument of periastron", shape.planet.omega - p.omega, 1e-7);

  // A one-column predictive covariance has a scalar Sherman-Morrison
  // inverse. Use independent follow-up samples with a clock offset.
  const auto train = fit(data, p, std::array{Bound{&Planet::epoch, .99, 1.01}}, {6});
  const double variance = train.timing_variance(0);
  auto later = p;
  later.epoch += 5 * p.period + 2 * std::sqrt(variance);
  const Likelihood test(inject(later), noise);
  const auto marginal = predictive(test, train, 6);
  const auto base = test.project(test.signal(p, 6));
  auto plus = p, minus = p;
  plus.epoch += 1e-7;
  minus.epoch -= 1e-7;
  auto u = test.project(test.signal(plus, 6)), v = test.project(test.signal(minus, 6));
  for (std::size_t i = 0; i < u.size(); ++i)
    u[i] = (u[i] - v[i]) * std::sqrt(variance) / 2e-7;
  const double uu = square(u), ru = std::inner_product(u.begin(), u.end(), base.begin(), 0.);
  s.check("predictive rank-one precision", marginal.chi2 - square(base) + ru * ru / (1 + uu), 2e-5);
  s.check("determinant lemma", marginal.log_det_ratio - std::log1p(uu), 2e-6);
  s.check("local posterior diagnostic", marginal.shift[0] + std::sqrt(variance) * ru / (1 + uu), 1e-9);
  s.require("account for timing uncertainty",
            marginal.chi2 < marginal.conditional_chi2 && marginal.dimensions == test.residual_count());
  const auto exact = predictive(test, fit(data, p, {}, {6}), 6);
  s.check("no fitted uncertainty", exact.chi2 - exact.conditional_chi2, 0);

  const Likelihood flat(std::array{Sample{1.5, .02, 1, .001}, Sample{1.6, .02, 1, .001}, Sample{1.7, .02, 1, .001}}, {},
                        {0});
  const auto unknown = fit(flat, p, std::array{Bound{&Planet::ratio, .05, .2}});
  s.require("out-of-transit data carry no radius information", unknown.rank == 0 && !unknown.covariance);
  rejects<std::domain_error>(s, "reject timing estimate without rank", [&] { unknown.timing_variance(1); });
  rejects(s, "no predictive covariance for unidentified model", [&] { predictive(test, unknown); });
  auto small = p;
  small.ratio = .09;
  const auto limit = fit(data, small, std::array{Bound{&Planet::ratio, .05, .1}}, {6});
  s.require("boundary solution suppresses covariance", limit.near_boundary && !limit.covariance);
}

void limb_tests(Suite& s) {
  Planet planet{3., 0., .14, .42, 8., .21, .67, .34, .42, .04};
  const Passage target(planet, 6);
  std::vector<Sample> data;
  for (int i = -16; i <= 16; ++i) {
    const double t = .006 * i;
    data.push_back({t, .005, target.flux(t, .005) + .0003 * i, .002});
  }
  const Likelihood likelihood(data, {.0001, {{.0005, .017}}});
  const LimbSurface plane(likelihood, planet, 6);
  const auto best = plane.optimum();
  s.require("two limb coordinates identified", best.rank == 2);
  s.check("exact first limb coordinate", best.q1 - planet.q1, 1e-10);
  s.check("exact second limb coordinate", best.q2 - planet.q2, 1e-10);
  s.check("exact triangle optimum", best.chi2, 1e-14);
  const auto quadrature = calx::quadrature::gauss_legendre(26);
  double worst = 0, mass = 0, linear = 0, quad = 0;
  // Independent direct quadrature in (sqrt(q1),q2), evaluating actual
  // transit curves and the Gaussian likelihood at all 676 nodes.
  for (std::size_t i = 0; i < quadrature.x.size(); ++i)
    for (std::size_t j = 0; j < quadrature.x.size(); ++j) {
      const double r = .5 + .5 * quadrature.x[i], u = .5 + .5 * quadrature.x[j];
      auto trial = planet;
      trial.q1 = r * r;
      trial.q2 = u;
      const auto fit = likelihood.assess(likelihood.signal(trial, 6));
      worst = std::max(worst, std::abs(fit.chi2 - plane.chi2(r * r, u)));
      const double w = .5 * quadrature.w[i] * quadrature.w[j] * r * std::exp(-fit.chi2 / 2);
      mass += w;
      linear += w * trial.limb().u1;
      quad += w * trial.limb().u2;
    }
  const auto post = plane.average(18);
  s.check("affine plane versus direct light curves", worst, 2e-10);
  s.check("physical-prior integral", post.log_fraction - std::log(mass), 1e-8);
  s.check("conditional linear limb mean", post.mean.u1 - linear / mass, 1e-8);
  s.check("conditional quadratic limb mean", post.mean.u2 - quad / mass, 1e-8);
  s.check("integrated restricted likelihood",
          post.log_restricted - likelihood.assess(likelihood.signal(planet, 6)).restricted - post.log_fraction, 1e-10);

  for (auto& row : data)
    row.error = 1e-7;
  const LimbSurface sharp(Likelihood(data), planet, 6);
  const auto finite = sharp.average(12), refined = sharp.average(24);
  s.check("narrow posterior, integration convergence", finite.log_fraction - refined.log_fraction, 1e-7);
  s.check("narrow posterior, physical mean", refined.mean.u1 - planet.limb().u1, 1e-7);
  s.require("narrow posterior, finite width",
            refined.covariance(0, 0) > 0 && refined.covariance(0, 0) < 1e-6 && refined.log_fraction < -12);
  auto edge = planet;
  edge.q1 = 1;
  edge.q2 = .3;
  Passage limb(edge, 6);
  for (auto& row : data)
    row.flux = limb.flux(row.time, row.width);
  const LimbSurface boundary(Likelihood(data), planet, 6);
  s.check("active triangle edge", boundary.optimum().q1 - 1, 1e-9);
  s.check("active edge integral", boundary.average(24).log_fraction - boundary.average(12).log_fraction, 1e-6);

  const Likelihood no_signal(std::array{Sample{1, .01, 1, .001}, Sample{1.1, .01, .99, .001}}, {}, {-1});
  const LimbSurface prior(no_signal, planet);
  const auto flat = prior.average(24);
  s.require("no sensitivity to limb away from transit", prior.optimum().rank == 0);
  s.check("normalized flat-prior integral", flat.log_fraction, 1e-14);
  s.check("prior linear mean", flat.mean.u1 - 2. / 3, 1e-14);
  s.check("prior quadratic mean", flat.mean.u2, 1e-14);
  s.check("prior linear variance", flat.covariance(0, 0) - 2. / 9, 1e-14);
  s.check("prior quadratic variance", flat.covariance(1, 1) - 1. / 6, 1e-14);
  s.check("prior cross covariance", flat.covariance(0, 1) + 1. / 6, 1e-14);
  rejects(s, "invalid limb surface query", [&] { plane.chi2(1, -.001); });
  rejects(s, "invalid limb quadrature", [&] { plane.average(0); });
}

void recovery(Suite& s) {
  // Generate correlated averages from the independent dense construction.
  // Compare fitting with the correct covariance and with its diagonal.
  calx::random::Stream rng(5367, 1, 0, 0);
  const Planet truth{2.5, .25, .10, .51, 7.};
  const Passage signal(truth, 4);
  const Noise noise{0, {{.00026, .008}}};
  std::vector<Sample> data;
  for (int j = -38; j <= 38; ++j) {
    if (j >= 9 && j <= 11) continue;
    const double t = truth.epoch + .0025 * j;
    data.push_back({t, .002, signal.flux(t, .002) + .0005 * j / 38, .00013});
  }
  const auto c = dense(data, noise);
  const auto lower = calx::linalg::cholesky(c).l;
  const std::array bounds{Bound{&Planet::epoch, .245, .255}};
  auto seed = truth;
  seed.epoch += .0007;
  constexpr int n = 96;
  double sum = 0, ss = 0, wrong = 0;
  int covered = 0, complete = 0;
  for (int run = 0; run < n; ++run) {
    Vector z(c.n);
    for (auto& x : z)
      x = rng.normal();
    auto error = calx::linalg::multiply(lower, z);
    auto sample = data;
    for (std::size_t j = 0; j < c.n; ++j)
      sample[j].flux += error[j];
    const auto a = fit(Likelihood(sample, noise), seed, bounds, {4});
    for (std::size_t j = 0; j < c.n; ++j)
      sample[j].error = std::sqrt(c(j, j));
    const auto b = fit(Likelihood(sample), seed, bounds, {4});
    if (!a.covariance || !b.covariance) continue;
    ++complete;
    const double u = (a.planet.epoch - truth.epoch) / std::sqrt(a.timing_variance(0));
    const double v = (b.planet.epoch - truth.epoch) / std::sqrt(b.timing_variance(0));
    sum += u;
    ss += u * u;
    wrong += v * v;
    covered += std::abs(u) <= 1;
  }
  s.require("all paired timing fits identified", complete == n);
  s.check("standardized timing bias", sum / n, .35);
  s.check("standardized timing RMS", std::sqrt(ss / n) - 1, .25);
  s.check("nominal one-sigma timing coverage", double(covered) / n - .6827, .15);
  s.require("diagonal errors understate timing scatter in this experiment", wrong > 1.4 * ss);
}

void invalid(Suite& s) {
  Planet p;
  rejects(s, "invalid axis", [] { Passage bad({3, 0, .1, .2, 1}); });
  rejects(s, "periastron inside star", [] { Passage bad({3, 0, .1, .2, 5, .8}); });
  rejects(s, "non-transiting chord", [] { Passage bad({3, 0, .1, 1.1}); });
  rejects(s, "invalid eccentricity", [] { Passage bad({3, 0, .1, .1, 4, -.1}); });
  rejects(s, "nonfinite angle", [] { Passage bad({3, 0, .1, .1, 4, .3, NAN}); });
  rejects(s, "invalid q1", [&] {
    auto v = p;
    v.q1 = -.01;
    Passage bad(v);
  });
  rejects(s, "invalid q2", [&] {
    auto v = p;
    v.q2 = 1.1;
    Passage bad(v);
  });
  rejects(s, "invalid contaminating fraction", [&] {
    auto v = p;
    v.dilution = 1;
    Passage bad(v);
  });
  rejects(s, "invalid quadrature order", [&] { Passage bad(p, 0); });
  rejects(s, "negative exposure", [&] { Passage(p).flux(0, -.01); });
  rejects(s, "overlong exposure", [&] { Passage(p).flux(0, 1.1); });
  rejects(s, "nonfinite observation time", [&] { Passage(p).separation(NAN); });
  const std::array sample{Sample{1, .01, 1, .02}, Sample{1.1, .02, 1, .01}, Sample{1.2, .02, 1, .02}};
  rejects(s, "no samples", [] { Whitening w({}, {}); });
  rejects(s, "nonpositive error", [&] {
    auto data = sample;
    data[0].error = 0;
    Whitening w(data, {});
  });
  rejects(s, "nonfinite flux", [&] {
    auto data = sample;
    data[0].flux = NAN;
    Whitening w(data, {});
  });
  rejects(s, "overlapping exposures", [&] {
    auto data = sample;
    data[1].width = .2;
    Whitening w(data, {});
  });
  rejects(s, "unordered data", [&] {
    auto data = sample;
    std::swap(data[1], data[2]);
    Whitening w(data, {});
  });
  rejects(s, "interleaved segments", [&] {
    auto data = sample;
    data[1].segment = 1;
    Whitening w(data, {});
  });
  rejects(s, "invalid jitter", [&] { Whitening w(sample, {-.1}); });
  rejects(s, "invalid kernel scale", [&] { Whitening w(sample, {0, {{1, 0}}}); });
  rejects(s, "invalid kernel SD", [&] { Whitening w(sample, {0, {{-1, 1}}}); });
  rejects(s, "unaligned whitening vector", [&] { Whitening(sample, {}).apply(Vector{1}); });
  rejects(s, "nonfinite adjoint input", [&] { Whitening(sample, {}).adjoint(Vector{1, NAN, 1}); });
  rejects(s, "insufficient local baseline data", [&] { Likelihood bad(sample, {}, {2}); });
  rejects(s, "invalid polynomial degree", [&] { Likelihood bad(sample, {}, {3}); });
  rejects(s, "duplicate intercept", [&] { Likelihood bad(sample, {}, {0, {Vector(3, 1)}}); });
  rejects(s, "unaligned covariate", [&] { Likelihood bad(sample, {}, {0, {Vector(2, 1)}}); });
  rejects(s, "empty covariance comparison", [&] { compare_noise(sample, {}); });
  const Likelihood model(sample);
  rejects(s, "unaligned mean", [&] { model.assess(Vector(2)); });
  rejects(s, "no residual degrees of freedom", [&] { fit(model, p, std::array{Bound{&Planet::period, .9, 1.2}}); });

  const Likelihood more(sample, {}, {-1});
  const Bound radius{&Planet::ratio, .02, .19};
  rejects(s, "same field twice", [&] { fit(more, p, std::array{radius, radius}); });
  rejects(s, "unknown field", [&] { fit(more, p, std::array{Bound{nullptr, .1, .2}}); });
  rejects(s, "initial value on boundary", [&] { fit(more, p, std::array{Bound{&Planet::ratio, .1, .2}}); });
  rejects(s, "invalid box corner", [&] {
    auto seed = p;
    seed.impact = .8;
    fit(more, seed, std::array{radius, Bound{&Planet::impact, .2, 1.05}});
  });
  rejects(s, "time resolution exceeds period range", [&] { fit(more, p, std::array{Bound{&Planet::period, .001, 1.2}}); });
  rejects(s, "empty profile", [&] { profile(more, p, std::array{radius}, &Planet::ratio, {}); });
  rejects(s, "profile of fixed field", [&] { profile(more, p, std::array{radius}, &Planet::impact, Vector{.2}); });
  rejects(s, "forbidden profile value", [&] { profile(more, p, std::array{radius}, &Planet::ratio, Vector{.3}); });
  rejects(s, "invalid derivative step", [&] { fit(more, p, std::array{radius}, {8, 10, 0}); });
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--kepler") return kepler::run();
  if (argc != 1) return 2;
  calx::verification::Suite s;
  orbit_tests(s);
  noise_tests(s);
  fit_tests(s);
  limb_tests(s);
  recovery(s);
  invalid(s);
  return s.done();
}
