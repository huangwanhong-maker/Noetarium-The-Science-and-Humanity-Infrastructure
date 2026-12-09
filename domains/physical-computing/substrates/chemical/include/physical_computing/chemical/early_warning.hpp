// A chemical detector of critical slowing down: filters that a reaction network can run, fed with a record that
// approaches a fold (engine CC9 of the chemistry manuscripts, a chemical early-warning sensor for tipping; the
// detector of the class B/C4 schemes).
//
// The watched system is the normal form of a fold with noise, dx = (μ − x²) dt + σ dW (the engine's stand-in for an
// overturning circulation), whose stable branch x* = √μ relaxes at λ = 2√μ, so that by the linear noise
// approximation its fluctuations about x* have variance s² = σ²/(2λ) = σ²/(4√μ) and lag-τ autocorrelation e^{−λτ}:
// both rise as μ → 0 (Wissel 1984; Scheffer et al. 2009, *Nature* 461, 53).
//
// The detector is the engine's three linear filters with a quadratic input, each a first-order relaxation that a
// mass-action network realises on dual rails (signed values as differences of two concentrations; Fages et al.
// 2017, physis::chemistry::dual_rail), a bimolecular step supplying the square:
//
//   τ_m m' = x − m,   τ_v v' = (x − m)² − v,   τ_v c' = (x − m)(x(t − ℓ) − m(t − ℓ)) − c.
//
// m is a running mean, v the variance of the deviation d = x − m, c its lag-ℓ covariance. For x an
// Ornstein–Uhlenbeck process of rate λ and variance s², d = x − m is x through the high-pass filter iωτ_m/(1 + iωτ_m),
// and integrating its spectrum gives the detector's mean output in closed form:
//
//   E[v] = s² λτ_m / (1 + λτ_m) = σ² τ_m / (2 (1 + λτ_m)).
//
// Its lag covariance is likewise E[c] = R_d(ℓ) = λ s² (a e^{−aℓ} − λ e^{−λℓ})/(a² − λ²), a = 1/τ_m, which is small
// against E[v] for the engine's τ_m and ℓ: the lag channel carries a weak signal.
//
// So the detrending caps the warning: as λ falls from λ₀ to 0 the mean of v grows by at most the factor 1 + λ₀τ_m,
// however close the fold. With the engine's τ_m = 0.85 and μ starting at 1 (λ₀ = 2) the cap is 2.7.
//
// State: x (dimensionless), the filters m, v, c. Noise: the Wiener increments, from calx's keyed stream, by
// Euler–Maruyama at step Δt (weak order one); the filters by explicit Euler at the same step. Limits: the watched
// system is a normal form, not an ocean; the detector's chemistry is not simulated molecule by molecule (its
// dual-rail realisation adds annihilation reactions whose speed sets how well it follows); the engine's floor at
// x = −1.2 after the collapse is kept as a declared lower basin. Checks: tests/check_early_warning.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <vector>

#include <calx/random/stream.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

struct FoldRecord {
  double sigma = 0.045, step = 0.02, floor = -1.2;

  // Euler–Maruyama under μ(t) from x₀ for n steps; the record of x.
  std::vector<double> run(double x0, std::size_t n, const std::function<double(double)>& mu, calx::random::Stream& rng) const {
    std::vector<double> x(n);
    x[0] = x0;
    const double sq = std::sqrt(step);
    for (std::size_t i = 0; i + 1 < n; i++) {
      const double t = static_cast<double>(i) * step;
      double next = x[i] + (mu(t) - x[i] * x[i]) * step + sigma * sq * rng.normal();
      if (next < floor) next = floor;
      x[i + 1] = next;
    }
    return x;
  }
  // The linear noise approximation on the stable branch.
  double relaxation(double mu) const { return 2 * std::sqrt(mu); }
  double variance(double mu) const { return sigma * sigma / (2 * relaxation(mu)); }
};

struct SlowingDetector {
  double tau_m = 0.85, tau_v = 4.5;  // the engine's
  std::size_t lag = 30;              // steps
  double step = 0.02;

  struct Output {
    std::vector<double> mean, variance, covariance;
  };
  Output run(const std::vector<double>& x) const {
    const std::size_t n = x.size();
    Output o{std::vector<double>(n, 0.0), std::vector<double>(n, 0.0), std::vector<double>(n, 0.0)};
    o.mean[0] = x[0];
    for (std::size_t i = 0; i + 1 < n; i++) {
      const double d = x[i] - o.mean[i], dl = i >= lag ? x[i - lag] - o.mean[i - lag] : 0.0;
      o.mean[i + 1] = o.mean[i] + step / tau_m * d;
      o.variance[i + 1] = o.variance[i] + step / tau_v * (d * d - o.variance[i]);
      o.covariance[i + 1] = o.covariance[i] + step / tau_v * (d * dl - o.covariance[i]);
    }
    return o;
  }
  // E[v] for an Ornstein–Uhlenbeck input of rate λ and variance s².
  double expected_variance(double lambda, double s2) const { return s2 * lambda * tau_m / (1 + lambda * tau_m); }
  // E[c] for the same input: the high-passed process's autocovariance at the lag ℓ Δt,
  // R_d(τ) = λ s² (a e^{−aτ} − λ e^{−λτ}) / (a² − λ²), a = 1/τ_m (from its spectrum by partial fractions).
  double expected_covariance(double lambda, double s2) const {
    const double a = 1 / tau_m, tau = static_cast<double>(lag) * step;
    return lambda * s2 * (a * std::exp(-a * tau) - lambda * std::exp(-lambda * tau)) / (a * a - lambda * lambda);
  }
  // The largest factor by which E[v] can grow as λ falls from λ₀.
  double cap(double lambda0) const { return 1 + lambda0 * tau_m; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "chemical detector of critical slowing down";
    d.accepts = {tasks::Kind::filter};
    d.inputs = {{"watched signal x", "1"}};
    d.outputs = {{"running mean m", "1"}, {"deviation variance v", "1"}, {"lag covariance c", "1"}};
    d.time_scale = tau_v;
    d.materials.materials = {{"a dual-rail reaction network (for example DNA strand displacement)", "the filters"}};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "first-order chemical filters with a quadratic input (the engine's), fed by the noisy fold normal form; E[v] in closed form for an Ornstein–Uhlenbeck input";
    d.limits = {"filters simulated as rate equations, not molecule by molecule", "the watched system a normal form"};
    return d;
  }
};

}  // namespace physical_computing::chemical
