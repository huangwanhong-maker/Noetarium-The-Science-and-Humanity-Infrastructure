// Language shift (ADR 0215): Abrams and Strogatz's model of two languages competing for speakers, its fixed points, their
// stability, and its fit to shares over time.
//
// Let x be the share of speakers of language X and y = 1 − x that of Y. Abrams and Strogatz (2003, Modelling the dynamics of
// language death, Nature 424, 900) take the rate at which speakers move from Y to X as c x^a s and from X to Y as
// c y^a (1 − s), where s ∈ (0, 1) is X's relative status, a > 0 the volatility, c a rate, so that
//
//   dx/dt = c [ (1 − x) x^a s − x (1 − x)^a (1 − s) ] = c x (1 − x) [ s x^{a−1} − (1 − s) (1 − x)^{a−1} ].
//
// Its fixed points are 0, 1 and, for a ≠ 1, x* = r / (1 + r) with r = ((1 − s)/s)^{1/(a−1)}. For a > 1 (their fit to
// forty-two regions gave a ≈ 1.31) both ends are stable and x* unstable: one language wins and which one depends on where
// the shares start and on status; for a < 1 the ends are unstable and x* stable, a bilingual coexistence (the case Mira and Paredes
// 2005, Interlinguistic similarity and language death dynamics, Europhysics Letters 69, 1031–1034, extend). For a = 1 the
// interior vanishes and X wins exactly when s > 1/2.
//
// FIT. The shares observed at times t_i are fitted by least squares over (s, c, x₀) with a fixed, or (a, s, c, x₀), integrating
// by the classical fourth-order Runge–Kutta method in steps of at most a year and minimising by calx's Nelder–Mead on transformed
// parameters (logits for s and x₀, logarithms for a and c). *Caveat.* Three censuses identify at most three parameters; the fit
// says how many observations it had against how many parameters, and a fit with fewer observations than parameters plus one is
// marked not identified: it is a declared reading of the record, not an estimate.
//
// FORM. Every path of a one-dimensional autonomous flow dx/dt = f(x) with f locally Lipschitz is monotone (two instants with equal
// shares would make the path periodic, and a periodic path of a scalar flow is constant). Shares that rise and fall, or fall and
// rise, are therefore outside the model whatever its parameters, closed or open (μ declared): the fit says that they turn.

#pragma once

#include <linguistics/core/core.hpp>

#include <calx/optimisation/nelder_mead.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>
#include <string>
#include <vector>

namespace linguistics::shift {

struct Parameters {
  double a = 1.31;  // volatility
  double s = 0.5;   // X's status
  double c = 0.1;   // rate, per year
  double mu = 0;    // turnover by migration, per year: declared, never fitted (an open population)
  double x_in = 0;  // X's share among those who arrive
};

// dx/dt, with the open term μ (x_in − x) of arrivals and departures when μ is declared (the survey's §5.6: a closed model reads
// migration as shift).
inline double rate(const Parameters& p, double x) {
  x = std::clamp(x, 0.0, 1.0);
  const double shift = (x <= 0 || x >= 1) ? 0.0 : p.c * ((1 - x) * std::pow(x, p.a) * p.s - x * std::pow(1 - x, p.a) * (1 - p.s));
  return shift + p.mu * (p.x_in - x);
}

struct FixedPoint {
  double x = 0;
  double slope = 0;  // d(dx/dt)/dx there
  bool stable = false;
};

// The fixed points in [0, 1] with their stability, by the slope of the rate (one-sided at the ends): in closed form for a closed
// population, by bisection on a grid of 10,000 cells when a turnover is declared.
inline std::vector<FixedPoint> fixed_points(const Parameters& p) {
  std::vector<FixedPoint> out;
  const double h = 1e-7;
  const auto slope_at = [&](double x) {
    if (x <= 0) return (rate(p, h) - rate(p, 0)) / h;
    if (x >= 1) return (rate(p, 1) - rate(p, 1 - h)) / h;
    return (rate(p, x + h) - rate(p, x - h)) / (2 * h);
  };
  if (p.mu == 0) {
    out.push_back({0, slope_at(0), false});
    if (std::abs(p.a - 1) > 1e-12) {
      const double r = std::pow((1 - p.s) / p.s, 1 / (p.a - 1));
      const double xs = r / (1 + r);
      if (xs > 0 && xs < 1) out.push_back({xs, slope_at(xs), false});
    }
    out.push_back({1, slope_at(1), false});
  } else {
    const int n = 10000;
    if (rate(p, 0) == 0) out.push_back({0, slope_at(0), false});
    for (int i = 0; i < n; i++) {
      double a = static_cast<double>(i) / n, b = static_cast<double>(i + 1) / n;
      double fa = rate(p, a), fb = rate(p, b);
      if (fa == 0 || fa * fb > 0) continue;
      for (int k = 0; k < 80; k++) {
        const double m = (a + b) / 2, fm = rate(p, m);
        if ((fm < 0) == (fa < 0)) { a = m; fa = fm; } else b = m;
      }
      out.push_back({(a + b) / 2, slope_at((a + b) / 2), false});
    }
    if (rate(p, 1) == 0) out.push_back({1, slope_at(1), false});
  }
  for (auto& f : out) f.stable = f.slope < 0;
  return out;
}

// The share at time t from x0 at t0, by fourth-order Runge–Kutta in steps of at most `step` years.
inline double share_at(const Parameters& p, double x0, double t0, double t, double step = 1.0) {
  if (t == t0) return x0;
  const int n = std::max(1, static_cast<int>(std::ceil(std::abs(t - t0) / step)));
  const double h = (t - t0) / n;
  double x = x0;
  for (int i = 0; i < n; i++) {
    const double k1 = rate(p, x), k2 = rate(p, x + h / 2 * k1), k3 = rate(p, x + h / 2 * k2), k4 = rate(p, x + h * k3);
    x += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
    x = std::clamp(x, 0.0, 1.0);
  }
  return x;
}

struct Observation {
  double t = 0;      // in years
  double share = 0;  // of X
};

struct Fit {
  Parameters parameters;
  double x0 = 0, t0 = 0;
  double rmse = 0;
  std::size_t observations = 0, fitted = 0;  // the number of parameters fitted
  bool identified = false;                   // observations ≥ parameters fitted + 1: a degree of freedom left to test the model
  bool turns = false;                        // the shares rise and fall (or fall and rise): no path of the model passes through them
  bool converged = false;
  std::vector<double> predicted;
};

inline double logit(double p) { return std::log(p / (1 - p)); }
inline double expit(double z) { return 1 / (1 + std::exp(-z)); }

// Shares over time fitted by the model, a fixed when `fix_a`, from the first observation's time.
inline Fit fit(const std::vector<Observation>& obs, bool fix_a = true, const Parameters& start = {}) {
  Fit f;
  f.observations = obs.size();
  if (obs.empty()) return f;
  f.t0 = obs.front().t;
  for (const auto& o : obs) f.t0 = std::min(f.t0, o.t);
  double x0 = obs.front().share;
  for (const auto& o : obs)
    if (o.t == f.t0) x0 = o.share;
  x0 = std::clamp(x0, 1e-4, 1 - 1e-4);
  // the declared open terms (a when fixed, the turnover mu toward x_in) are kept in every trial; s, c and the first share are fitted
  const auto unpack = [&](std::span<const double> z, Parameters& p, double& xs) {
    p = start;
    p.s = expit(z[0]);
    p.c = std::exp(z[1]);
    xs = expit(z[2]);
    p.a = fix_a ? start.a : std::exp(z[3]);
  };
  const auto loss = [&](std::span<const double> z) {
    Parameters p;
    double xs = 0;
    unpack(z, p, xs);
    double e = 0;
    for (const auto& o : obs) {
      const double d = share_at(p, xs, f.t0, o.t) - o.share;
      e += d * d;
    }
    return e;
  };
  std::vector<double> z0 = {logit(std::clamp(start.s, 1e-3, 1 - 1e-3)), std::log(start.c), logit(x0)};
  if (!fix_a) z0.push_back(std::log(start.a));
  calx::optimisation::NelderMeadOptions opt;
  opt.max_evaluations = 20000;
  opt.initial_step = {0.5};
  const auto r = calx::optimisation::nelder_mead(loss, z0, opt);
  unpack(r.x, f.parameters, f.x0);
  f.converged = r.converged;
  f.fitted = fix_a ? 3 : 4;
  f.identified = f.observations >= f.fitted + 1;
  {
    // whether the shares, taken in the order of time, rise and fall
    std::vector<Observation> by_time = obs;
    std::stable_sort(by_time.begin(), by_time.end(), [](const Observation& a, const Observation& b) { return a.t < b.t; });
    bool up = false, down = false;
    for (std::size_t k = 1; k < by_time.size(); k++) {
      up |= by_time[k].share > by_time[k - 1].share;
      down |= by_time[k].share < by_time[k - 1].share;
    }
    f.turns = up && down;
  }
  double e = 0;
  for (const auto& o : obs) {
    const double v = share_at(f.parameters, f.x0, f.t0, o.t);
    f.predicted.push_back(v);
    e += (v - o.share) * (v - o.share);
  }
  f.rmse = std::sqrt(e / static_cast<double>(obs.size()));
  return f;
}

}  // namespace linguistics::shift
