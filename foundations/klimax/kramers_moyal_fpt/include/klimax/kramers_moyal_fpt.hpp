#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::kramers_moyal_fpt {

struct FptParams {
  double barrier_a{4.0};      // absorbing barrier distance a > 0
  double drift_mu{1.0};       // positive drift toward barrier mu > 0
  double sigma{2.0};          // volatility sigma > 0
  double discount_s{0.25};    // Laplace / discount rate s >= 0
  double corridor_L{8.0};     // two-sided corridor [0, L] with 0 < a < L
};

struct FptResult {
  double barrier_a{0.0};
  double drift_mu{0.0};
  double sigma{0.0};
  double discount_s{0.0};
  double peclet_number{0.0};       // Pe = a * mu / sigma^2
  double mean_tau{0.0};            // a / mu
  double var_tau{0.0};             // a * sigma^2 / mu^3
  double cv_squared{0.0};          // Var / Mean^2 = 1 / Pe
  double skewness{0.0};            // 3 / sqrt(Pe)
  double mode_tau{0.0};            // (a/mu)*(sqrt(1 + 9/(4 Pe^2)) - 3/(2 Pe))
  double laplace_transform{0.0};   // E[exp(-s tau)]
  double backward_ode_err{0.0};    // |0.5*sigma^2*u'' + mu*u' - s*u|
  double splitting_prob_upper{0.0};// P(hit L before 0 | X_0 = a)
  double splitting_ode_err{0.0};   // |0.5*sigma^2*p'' + mu*p'|
  double cdf_at_mean{0.0};         // exact reflection-principle P(tau <= E[tau])
  double integral_mass{0.0};       // numerical quadrature mass of IG density
  double integral_mass_err{0.0};   // |integral_mass - 1|
  double integral_mean_err{0.0};   // |numerical_mean - a/mu|
  std::vector<double> t_sweep;
  std::vector<double> pdf_sweep;
  std::vector<double> cdf_sweep;
  bool certified{false};
};

inline double normal_cdf(double z) noexcept {
  return 0.5 * std::erfc(-z / std::sqrt(2.0));
}

inline double ig_pdf(double t, double a, double mu, double sigma) noexcept {
  if (t <= 0.0 || a <= 0.0 || sigma <= 0.0) return 0.0;
  constexpr double kTwoPi = 6.28318530717958647692;
  const double diff = a - mu * t;
  const double expo = -(diff * diff) / (2.0 * sigma * sigma * t);
  return (a / std::sqrt(kTwoPi * sigma * sigma * t * t * t)) * std::exp(expo);
}

inline double ig_cdf(double t, double a, double mu, double sigma) noexcept {
  if (t <= 0.0) return 0.0;
  const double st = sigma * std::sqrt(t);
  const double z1 = (mu * t - a) / st;
  const double z2 = (-mu * t - a) / st;
  const double pe2 = (2.0 * a * mu) / (sigma * sigma);
  // Numerically stable product exp(pe2) * Phi(z2) via erfcx-style scaling when pe2 is large
  double term2 = 0.0;
  if (pe2 < 600.0) {
    term2 = std::exp(pe2) * normal_cdf(z2);
  } else {
    // Asymptotic exp(pe2 - z2^2/2) / (-z2 * sqrt(2*pi))
    const double arg = pe2 - 0.5 * z2 * z2;
    if (arg > -700.0 && z2 < -1.0) {
      constexpr double kSqrt2Pi = 2.50662827463100050242;
      term2 = std::exp(arg) / (-z2 * kSqrt2Pi);
    }
  }
  return std::clamp(normal_cdf(z1) + term2, 0.0, 1.0);
}

inline FptResult analyze_first_passage(const FptParams& p) {
  FptResult res{};
  const double a = std::max(0.25, p.barrier_a);
  const double mu = std::max(0.1, p.drift_mu);
  const double sig = std::max(0.2, p.sigma);
  const double s = std::max(0.0, p.discount_s);
  const double L = std::max(a + 0.5, p.corridor_L);

  res.barrier_a = a;
  res.drift_mu = mu;
  res.sigma = sig;
  res.discount_s = s;

  const double sig2 = sig * sig;
  const double pe = (a * mu) / sig2;
  res.peclet_number = pe;
  res.mean_tau = a / mu;
  res.var_tau = (a * sig2) / (mu * mu * mu);
  res.cv_squared = res.var_tau / (res.mean_tau * res.mean_tau);
  res.skewness = 3.0 / std::sqrt(pe);
  res.mode_tau = res.mean_tau * (std::sqrt(1.0 + 2.25 / (pe * pe)) - 1.5 / pe);

  // Exact Laplace transform u(x) = exp(lambda * x) for x = a where
  // lambda = (mu - sqrt(mu^2 + 2 s sigma^2)) / sigma^2 satisfies 0.5*sig^2*lam^2 - mu*lam - s = 0
  // For hitting barrier a from x in [0, a]: v(x) = exp(theta * (a - x)) with theta = (mu - sqrt(mu^2 + 2 s sig^2))/sig^2
  // satisfies 0.5*sig^2*v'' + mu*v' - s*v = (0.5*sig^2*theta^2 - mu*theta - s)*v = 0!
  const double rad = std::sqrt(mu * mu + 2.0 * s * sig2);
  const double theta = (mu - rad) / sig2; // <= 0
  res.laplace_transform = std::exp(a * theta);
  const double ode_factor = 0.5 * sig2 * theta * theta - mu * theta - s;
  res.backward_ode_err = std::abs(ode_factor * res.laplace_transform);

  // Two-sided corridor [0, L] splitting probability p(x) = (1 - exp(-2*mu*x/sig^2)) / (1 - exp(-2*mu*L/sig^2))
  const double k = (2.0 * mu) / sig2;
  const double denom = -std::expm1(-k * L);
  const double num = -std::expm1(-k * a);
  res.splitting_prob_upper = num / denom;
  // Exact derivatives of p(x) at x = a: p'(a) = k*exp(-k*a)/denom, p''(a) = -k^2*exp(-k*a)/denom
  const double ek = std::exp(-k * a);
  const double dp = (k * ek) / denom;
  const double d2p = (-k * k * ek) / denom;
  res.splitting_ode_err = std::abs(0.5 * sig2 * d2p + mu * dp);

  res.cdf_at_mean = ig_cdf(res.mean_tau, a, mu, sig);

  // High-precision composite Simpson quadrature in log-time u = ln(t) so t = exp(u), dt = t du
  // Covers [1e-4 * mean, 40 * mean] capturing > 99.9999% mass even at low Pe
  const double t_lo = std::max(1e-6, res.mean_tau * 1e-4);
  const double t_hi = res.mean_tau * (25.0 + 30.0 / pe);
  const double u_lo = std::log(t_lo);
  const double u_hi = std::log(t_hi);
  constexpr int N = 400;
  const double du = (u_hi - u_lo) / static_cast<double>(N);
  double mass = 0.0;
  double mean_num = 0.0;
  for (int i = 0; i <= N; ++i) {
    const double u = u_lo + du * static_cast<double>(i);
    const double t = std::exp(u);
    const double f = ig_pdf(t, a, mu, sig);
    const double w = (i == 0 || i == N) ? 1.0 : ((i % 2 == 1) ? 4.0 : 2.0);
    mass += w * f * t;
    mean_num += w * f * t * t;
  }
  res.integral_mass = mass * (du / 3.0);
  const double num_mean = mean_num * (du / 3.0);
  res.integral_mass_err = std::abs(res.integral_mass - 1.0);
  res.integral_mean_err = std::abs(num_mean - res.mean_tau);

  // Clean 15-point time sweep covering [0.05 * mean, 2.85 * mean]
  res.t_sweep.reserve(15);
  res.pdf_sweep.reserve(15);
  res.cdf_sweep.reserve(15);
  for (int i = 0; i < 15; ++i) {
    const double t = res.mean_tau * (0.05 + 0.20 * static_cast<double>(i));
    res.t_sweep.push_back(t);
    res.pdf_sweep.push_back(ig_pdf(t, a, mu, sig));
    res.cdf_sweep.push_back(ig_cdf(t, a, mu, sig));
  }

  const bool cv_ok = std::abs(res.cv_squared - 1.0 / pe) < 1e-12;
  const bool mode_ok = res.mode_tau > 0.0 && res.mode_tau < res.mean_tau;
  const bool ode_ok = res.backward_ode_err < 1e-12 && res.splitting_ode_err < 1e-12;
  const bool quad_ok = res.integral_mass_err < 1e-4 && res.integral_mean_err < 1e-3 * res.mean_tau;
  const bool cdf_ok = res.cdf_at_mean > 0.5 && res.cdf_at_mean < 1.0;
  res.certified = cv_ok && mode_ok && ode_ok && quad_ok && cdf_ok;
  return res;
}

} // namespace klimax::kramers_moyal_fpt
