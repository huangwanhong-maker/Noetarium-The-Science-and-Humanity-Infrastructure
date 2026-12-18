#include <ecology/occupancy/dynamic.hpp>
#include <peira/detection/occupancy.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using namespace ecology::occupancy;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

void reduction(Suite& s) {
  SiteVisits y(5, 3);
  y.y = {1, 0, -1, 0, 0, 0, 0, -1, -1, -1, -1, -1, 1, 1, 1};
  const Survey survey({y});
  const auto state = survey.smooth(std::array{0., -.2, 1., 0.})[0];
  const auto single = peira::detection::occupancy_log_likelihood(y, intercept(5), intercept(15), std::array{0., 0.});
  s.check("reduction to Peira single season", survey.log_likelihood(std::array{0., -.2, 1., 0.}) - single, 1e-12);
  s.require("unvisited excluded from detection denominator",
            survey.sites_surveyed() == 4 && state.surveyed == 4 && state.detected == 2);
  s.check("raw detection fraction", state.naive - .5, 1e-15);
  s.check("positive observations force occupancy", state.smoothed[0] - 1, 0);
  s.check("posterior after three misses", state.smoothed[1] - 1. / 9, 1e-15);
  s.check("posterior after one miss", state.smoothed[2] - 1. / 3, 1e-15);
  s.check("no visits leave the prior unchanged", state.smoothed[3] - .5, 1e-15);
  s.require("finite site quantiles", state.lower == .4 && state.upper == .8);
  const auto count = occupied_count(std::array{1., .2, .7, 0.});
  s.check("zero and one occupied", count[0] + std::abs(count[1] - .24), 1e-15);
  s.check("two occupied", count[2] - .62, 1e-15);
  s.check("three and four occupied", count[4] + std::abs(count[3] - .14), 1e-15);
  s.check("no local extinction or colonization", propagate(.25, 0, 0) - .25, 0);
  s.check("equilibrium occupancy", propagate(.4, .2, .3) - .4, 1e-15);
}

void histories(Suite& s) {
  SiteVisits a(2, 2), b(2, 0), c(2, 1), d(2, 3);
  a.y = {0, 0, -1, -1};
  c.y = {1, -1};
  d.y = {0, 0, 0, -1, -1, -1};
  Survey survey({a, b, c, d});
  const std::array theta{-.3, -.6, -1.5, .1};
  const auto state = survey.smooth(theta);
  const double psi = probability(theta[0]), g = probability(theta[1]), e = probability(theta[2]),
               p = probability(theta[3]);
  double evidence = 0;
  std::array<double, 4> occ{}, gain{}, loss{};
  // Direct enumeration of latent states, including the missing season.
  for (int mask = 0; mask < 16; ++mask) {
    auto z = [&](int t) { return (mask >> t) & 1; };
    if (!z(2)) continue;
    double path = (z(0) ? psi : 1 - psi) * (z(0) ? std::pow(1 - p, 2) : 1) * p * (z(3) ? std::pow(1 - p, 3) : 1);
    for (int t = 1; t < 4; ++t) {
      const double q = z(t - 1) ? 1 - e : g;
      path *= z(t) ? q : 1 - q;
    }
    evidence += path;
    for (int t = 0; t < 4; ++t) {
      occ[t] += z(t) * path;
      if (t > 0) {
        gain[t] += (1 - z(t - 1)) * z(t) * path;
        loss[t] += z(t - 1) * (1 - z(t)) * path;
      }
    }
  }
  s.check("enumerated sequence probability", std::exp(survey.log_likelihood(theta)) - evidence, 2e-15);
  s.require("missing season has no naive estimate", std::isnan(state[1].naive));
  s.require("future detection informs a missing season", state[1].smoothed[0] > state[1].filtered[0]);
  s.check("final filter equals smoothing", state.back().smoothed[0] - state.back().filtered[0], 0);
  for (int t = 0; t < 4; ++t) {
    s.check("smoothed probabilities", state[t].smoothed[0] - occ[t] / evidence, 1e-14);
    s.check("no observations recover marginal", state[t].smoothed[1] - state[t].unconditional[1], 2e-15);
    if (t == 0) continue;
    s.check("posterior pair gain", state[t].gains[0] - gain[t] / evidence, 1e-14);
    s.check("posterior pair loss", state[t].losses[0] - loss[t] / evidence, 1e-14);
    s.check("pair flow balance", state[t].smoothed[0] - state[t - 1].smoothed[0] - state[t].gains[0] + state[t].losses[0],
            2e-15);
  }
  const auto l = survey.likelihood(theta);
  const double h = 2e-5;
  double diff = 0, curvature = 0;
  for (int i = 0; i < 4; ++i) {
    auto plus = theta, minus = theta;
    plus[i] += h;
    minus[i] -= h;
    const auto lp = survey.likelihood(plus), lm = survey.likelihood(minus);
    diff = std::max(diff, std::abs(l.gradient[i] - (lp.value - lm.value) / (2 * h)));
    for (int j = 0; j < 4; ++j)
      curvature = std::max(curvature, std::abs(l.hessian(i, j) - (lp.gradient[j] - lm.gradient[j]) / (2 * h)));
  }
  s.check("finite difference of likelihood", diff, 2e-9);
  s.check("finite difference of score", curvature, 2e-9);
  const std::array extreme{-1000., 0., 0., -1000.};
  SiteVisits hard(1, 2);
  hard.y = {1, 1};
  s.check("rare detection underflow avoided", Survey({hard}).log_likelihood(extreme) + 3000., 1e-12);
  const std::vector<SiteVisits> many(1400, hard);
  s.check("long histories", Survey(many).log_likelihood(std::array{0., 0., 0., 0.}) + 4200 * std::log(2.), 2e-9);
}

void covariates(Suite& s) {
  // Regenerate the panel used by dynamic_reference.py.
  constexpr std::size_t n = 200;
  std::mt19937 rng(1776);
  auto draw = [&](unsigned threshold) { return rng() % 1000 < threshold; };
  std::vector<SiteVisits> y;
  for (auto v : {2, 3, 2, 1, 3})
    y.emplace_back(n, v);
  Design x{intercept(n), Rectangular(4 * n, 2), intercept(4 * n), Rectangular(11 * n, 2)};
  for (std::size_t i = 0; i < n; ++i) {
    bool present = draw(450);
    std::size_t row = 0;
    for (std::size_t t = 0; t < 5; ++t) {
      if (t) {
        present = draw(present ? 740 : (i % 2 ? 380 : 140));
        x.colonization((t - 1) * n + i, 0) = 1;
        x.colonization((t - 1) * n + i, 1) = i % 2;
      }
      for (std::size_t v = 0; v < y[t].visits; ++v) {
        if ((i + 3 * t + v) % 11) y[t](i, v) = present && draw(v ? 550 : 350);
        x.detection(row + i * y[t].visits + v, 0) = 1;
        x.detection(row + i * y[t].visits + v, 1) = v > 0;
      }
      row += n * y[t].visits;
    }
  }
  Survey model(y, x);
  const auto fit = model.fit();
  s.require("multivariate fit converged", fit.converged);
  s.require("positive information", fit.information_positive);
  s.check("enumerated log likelihood", fit.log_likelihood + 867.5469068029124, 1e-9);
  const std::array estimate{-.48746232804163114, -2.287054586846079, 1.6693178280186631,
                            -1.2536396869730446, -.6307650734325204, .8064426144316891};
  const std::array diag{.03614594408653657, .07643724396234851,  .11441874254024857,
                        .04704441075334729, .014897398216301466, .02101006782553198};
  for (std::size_t j = 0; j < estimate.size(); ++j) {
    s.check("SciPy enumerated estimator", fit.theta[j] - estimate[j], 2e-7);
    if (fit.information_positive) s.check("observed inverse curvature", fit.covariance(j, j) - diag[j], 2e-8);
  }
  if (fit.information_positive) {
    s.check("colonization coefficient covariance", fit.covariance(1, 2) + .0727796039938857, 2e-8);
    s.check("cross-block covariance", fit.covariance(0, 5) + .00159953064580765, 2e-8);
  }
  const std::array avg{.3804915602615538, .42646519080495326, .4588171014192088, .46212197314579984, .4536384031554052};
  const auto states = model.smooth(fit.theta);
  for (std::size_t t = 0; t < 5; ++t)
    s.check("enumerated mean occupancy", states[t].smoothed_mean - avg[t], 1e-8);
  const auto ordinary = Survey(y).fit();
  s.require("covariates improve AIC", ordinary.converged && ordinary.aic > fit.aic);
  for (std::size_t i = 0; i < x.colonization.rows; ++i)
    x.colonization(i, 1) = 0;
  s.require("singular design has no covariance", !Survey(y, x).fit().information_positive);
  x.detection(2, 0) = std::numeric_limits<double>::quiet_NaN();
  s.require("reject nonfinite covariate", rejects([&] { Survey bad(y, x); }));
}

void invalid(Suite& s) {
  SiteVisits y(2, 2);
  Survey model({y, y});
  s.require("fit without observations", rejects([&] { model.fit(); }));
  s.require("invalid design", rejects([&] { Survey bad({y, y}, Design{}); }));
  s.require("invalid transition", rejects([&] { propagate(.5, .1, 1.1); }));
  s.require("site IDs cannot disappear", rejects([&] { Survey bad({y, SiteVisits(1, 2)}); }));
  s.require("missing coefficient", rejects([&] { model.log_likelihood(std::array{1., 1.}); }));
  y.y = {0, 0, 0, 0};
  s.require("missing all detections", rejects([&] { Survey({y, y}).fit(); }));
  y.y = {1, 1, 1, 1};
  s.require("all visits positive", rejects([&] { Survey({y, y}).fit(); }));
  y.y[0] = 2;
  s.require("bad visit", rejects([&] { Survey bad({y}); }));
  y.y.pop_back();
  s.require("malformed history", rejects([&] { Survey bad({y}); }));
}
} // namespace

int main() {
  Suite s;
  reduction(s);
  histories(s);
  covariates(s);
  invalid(s);
  return s.done();
}
