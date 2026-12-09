// Stochastic resonance in a mechanical bistable element: a weak periodic load made legible by noise
// (monograph ch. 80 and suite EC17, Part E; ch. 29, the Kramers rate and the adiabatic SNR).
//
// The element. An overdamped bistable cell, γq̇ = k₂q − k₄q³ + F cos Ωt + √(2γk_BT) ξ(t), in the units
// x = q/q_eq and τ = t k₂/γ becomes
//
//   dx = (x − x³ + A cos ωτ) dτ + √(2D) dW,   A = F/(k₂q_eq),  D = k_BT/(k₂q_eq²L₀),
//
// with the physical barrier ΔU_phys = k₂q_eq²L₀/4, so that ΔU/D = ΔU_phys/k_BT;
// the double well U(x) = x⁴/4 − x²/2 of barrier ΔU = 1/4 (Benzi, Sutera and Vulpiani 1981; Gammaitoni,
// Hänggi, Jung and Marchesoni 1998, Rev. Mod. Phys. 70, 223), EC17's model. A is static-subthreshold when
// A < 2/(3√3).
//
// Laws held here:
//   - Kramers's rate r_K = (√(U''(±1)|U''(0)|)/2π) e^{−ΔU/D} = (√2/2π) e^{−1/(4D)} (Kramers 1940), against the
//     exact mean first-passage time from one well to the other, T = (1/D) ∫_{−1}^{1} dy e^{U(y)/D}
//     ∫_{−∞}^{y} dz e^{−U(z)/D} (Gardiner 2009, §5.5), to which 1/r_K tends as D → 0;
//   - the periodically forced Fokker–Planck equation ∂P/∂τ = −∂_x[(x − x³ + A cos ωτ)P] + D ∂²_x P, solved
//     on a grid by Scharfetter–Gummel fluxes (exact for a constant drift across a cell, so that the discrete
//     law is positive and the unforced one is the Boltzmann law to O(h²)) and Crank–Nicolson steps, carried
//     until periodic: the exact ensemble response, the reference for the Langevin runs;
//   - the two-state theory (McNamara and Wiesenfeld 1989, Phys. Rev. A 39, 4854): rates r e^{∓εcos ωτ},
//     ε = A/D, give ⟨sign x⟩ a first harmonic of amplitude 2rε/√(4r² + ω²) and an SNR proportional to rε²,
//     largest at D = ΔU/2 whatever the frequency; the amplitude is largest where ΔU ω² = D(4r² + ω²).
//
// Simulation: Euler–Maruyama (weak order 1, Kloeden and Platen 1992, §9.1) with calx's keyed streams. The
// SNR is estimated as EC17 does in kind (the periodogram of the readout sign x at the drive's bin over the
// mean of bins 3 to 15 away), but on records of a whole number of periods, so that the drive falls on one bin,
// and averaged over independent realisations.
//
// Limits: overdamped (no inertia), white noise, a symmetric well, a single harmonic drive; the mapping from
// a cell assumes a constant friction. Checks: tests/check_stochastic_resonance.cpp.
#pragma once

#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/linalg/band.hpp>
#include <calx/random/stream.hpp>
#include <calx/transforms/fft.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::mechanical {

struct BistableNoise {
  double amplitude = 0.22;            // A
  double frequency = 0.025;           // f, ω = 2πf (EC17)
  double noise = 0.1;                 // D

  static double potential(double x) { return 0.25 * x * x * x * x - 0.5 * x * x; }
  static double barrier() { return 0.25; }
  static double static_threshold() { return 2 / (3 * std::sqrt(3.0)); }
  double omega() const { return 2 * std::numbers::pi * frequency; }

  // The dimensionless amplitude and noise of a cell (k₂, k₄ in N; γ in N s per unit q; F in N) at T (K)
  // with physical barrier ΔU L₀: A = F/(k₂q_eq), D = k_BT/(k₂ q_eq² L₀), so that ΔU/D = ΔU_phys/k_BT.
  static BistableNoise from_cell(double k2, double k4, double length, double force, double temperature, double frequency_hz,
                                 double friction) {
    const double qe = std::sqrt(k2 / k4);
    BistableNoise b;
    b.amplitude = force / (k2 * qe);
    b.noise = 1.380649e-23 * temperature / (k2 * qe * qe * length);
    b.frequency = frequency_hz * friction / k2;  // per unit of τ = t k₂/γ
    return b;
  }
};

// Kramers's rate (√2/2π) e^{−1/(4D)}.
inline double kramers_rate(double D) { return std::sqrt(2.0) / (2 * std::numbers::pi) * std::exp(-0.25 / D); }

// The exact mean time from `from` to `to` (> from), reflecting at −∞, by nested Simpson quadrature.
inline double mean_passage_time(double D, double from = -1.0, double to = 1.0, std::size_t n = 20000) {
  const double lo = -3.0;
  const double h = (to - lo) / n;
  // Inner integral I(y) = ∫_{lo}^{y} e^{−(U(z) − U(−1))/D} dz by cumulative Simpson on pairs; the scale e^{U(−1)/D}
  // cancels in the product with the outer weight.
  std::vector<double> inner(n + 1, 0.0);
  auto g = [&](double z) { return std::exp(-(BistableNoise::potential(z) + 0.25) / D); };
  for (std::size_t i = 1; i <= n; i++) {
    const double a = lo + (i - 1) * h, b = lo + i * h;
    inner[i] = inner[i - 1] + h / 6 * (g(a) + 4 * g(0.5 * (a + b)) + g(b));
  }
  double T = 0;
  const std::size_t start = static_cast<std::size_t>(std::llround((from - lo) / h));
  auto outer = [&](std::size_t i) { return std::exp((BistableNoise::potential(lo + i * h) + 0.25) / D) * inner[i]; };
  for (std::size_t i = start; i + 2 <= n; i += 2) T += h / 3 * (outer(i) + 4 * outer(i + 1) + outer(i + 2));
  return T / D;
}

// One Euler–Maruyama step of dx = (x − x³ + A cos ωτ) dτ + √(2D) dW.
inline double em_step(double x, double tau, double dt, const BistableNoise& p, calx::random::Stream& rng) {
  return x + (x - x * x * x + p.amplitude * std::cos(p.omega() * tau)) * dt + std::sqrt(2 * p.noise * dt) * rng.normal();
}

// The time to go from −1 to +1 without forcing, by simulation.
inline double simulated_passage(double D, double dt, calx::random::Stream& rng) {
  BistableNoise p{0.0, 0.0, D};
  double x = -1, t = 0;
  while (x < 1) {
    x = em_step(x, t, dt, p, rng);
    t += dt;
  }
  return t;
}

// The periodic state of the forced Fokker–Planck equation on [−L, L] with `cells` cells.
struct PeriodicResponse {
  std::complex<double> mean_harmonic;  // the first harmonic of ⟨x⟩: ⟨x⟩ ≈ Re(c e^{iωτ}) + ...
  std::complex<double> sign_harmonic;  // the same for ⟨sign x⟩
  double mean_amplitude() const { return std::abs(mean_harmonic); }
  double sign_amplitude() const { return std::abs(sign_harmonic); }
};

class FokkerPlanck {
 public:
  FokkerPlanck(BistableNoise p, std::size_t cells = 400, double half_width = 2.5)
      : p_(p), n_(cells), L_(half_width), h_(2 * half_width / cells), P_(cells) {
    for (std::size_t i = 0; i < n_; i++) P_[i] = std::exp(-BistableNoise::potential(x(i)) / p_.noise);
    normalise();
  }
  double x(std::size_t i) const { return -L_ + (i + 0.5) * h_; }
  const std::vector<double>& density() const { return P_; }  // per unit x
  double spacing() const { return h_; }

  // Bernoulli function B(z) = z/(e^z − 1).
  static double bernoulli(double z) { return std::abs(z) < 1e-8 ? 1 - z / 2 : z / std::expm1(z); }

  // Advance by dt from time τ by Crank–Nicolson with the drift at the midpoint time.
  void step(double tau, double dt) {
    const double D = p_.noise;
    const double force = p_.amplitude * std::cos(p_.omega() * (tau + 0.5 * dt));
    // Flux through face i+½: J = (D/h)[B(−w)P_i − B(w)P_{i+1}], w = f h/D, f at the face.
    std::vector<double> a(n_ - 1), b(n_ - 1);  // J = a P_i − b P_{i+1}
    for (std::size_t i = 0; i + 1 < n_; i++) {
      const double xf = -L_ + (i + 1) * h_;
      const double w = (xf - xf * xf * xf + force) * h_ / D;
      a[i] = D / h_ * bernoulli(-w);
      b[i] = D / h_ * bernoulli(w);
    }
    // dP_i/dτ = (J_{i−½} − J_{i+½})/h: row i of the operator M.
    calx::linalg::Band lhs(n_, 1, 1);
    std::vector<double> rhs(n_);
    for (std::size_t i = 0; i < n_; i++) {
      double diag = 0, lower = 0, upper = 0;
      if (i > 0) {  // + J_{i−½} = a[i−1] P_{i−1} − b[i−1] P_i
        lower = a[i - 1] / h_;
        diag -= b[i - 1] / h_;
      }
      if (i + 1 < n_) {  // − J_{i+½} = −a[i] P_i + b[i] P_{i+1}
        diag -= a[i] / h_;
        upper = b[i] / h_;
      }
      double mp = diag * P_[i];
      if (i > 0) mp += lower * P_[i - 1];
      if (i + 1 < n_) mp += upper * P_[i + 1];
      rhs[i] = P_[i] + 0.5 * dt * mp;
      lhs(i, i) = 1 - 0.5 * dt * diag;
      if (i > 0) lhs(i, i - 1) = -0.5 * dt * lower;
      if (i + 1 < n_) lhs(i, i + 1) = -0.5 * dt * upper;
    }
    P_ = calx::linalg::band_solve(calx::linalg::band_lu(lhs), rhs);
  }

  double mean() const {
    double m = 0;
    for (std::size_t i = 0; i < n_; i++) m += x(i) * P_[i] * h_;
    return m;
  }
  double mean_sign() const {
    double m = 0;
    for (std::size_t i = 0; i < n_; i++) m += (x(i) > 0 ? 1.0 : -1.0) * P_[i] * h_;
    return m;
  }

  // Runs `transient` periods, then measures the first harmonics over `measure` periods, `steps` per period.
  PeriodicResponse periodic(std::size_t transient, std::size_t measure, std::size_t steps) {
    const double T = 1 / p_.frequency, dt = T / steps;
    double tau = 0;
    for (std::size_t k = 0; k < transient * steps; k++, tau += dt) step(tau, dt);
    std::complex<double> cm = 0, cs = 0;
    for (std::size_t k = 0; k < measure * steps; k++) {
      step(tau, dt);
      tau += dt;
      const auto e = std::exp(std::complex<double>(0, -p_.omega() * tau));
      cm += mean() * e;
      cs += mean_sign() * e;
    }
    const double norm = 2.0 / (measure * steps);
    return {cm * norm, cs * norm};
  }

 private:
  void normalise() {
    double s = 0;
    for (double v : P_) s += v * h_;
    for (double& v : P_) v /= s;
  }
  BistableNoise p_;
  std::size_t n_;
  double L_, h_;
  std::vector<double> P_;
};

// The two-state theory's amplitude of ⟨sign x⟩ at rate r: 2rε/√(4r² + ω²), ε = A/D.
inline double two_state_amplitude(const BistableNoise& p, double rate) {
  const double eps = p.amplitude / p.noise, w = p.omega();
  return 2 * rate * eps / std::sqrt(4 * rate * rate + w * w);
}

// The Langevin ensemble's first harmonic of ⟨x⟩ over `measure` periods after `transient` periods, from `runs`
// realisations, with its standard error (from the spread of the realisations' own harmonics).
struct EnsembleHarmonic {
  std::complex<double> value;
  double standard_error;
};
inline EnsembleHarmonic langevin_harmonic(const BistableNoise& p, std::size_t runs, std::size_t transient, std::size_t measure,
                                          double dt, std::uint64_t seed) {
  const double T = 1 / p.frequency;
  const auto per = static_cast<std::size_t>(std::llround(T / dt));
  std::complex<double> sum = 0;
  double sq = 0;
  for (std::size_t r = 0; r < runs; r++) {
    calx::random::Stream rng(seed, 7, static_cast<std::uint32_t>(r), 0);
    double x = (r % 2) ? 1.0 : -1.0, tau = 0;
    for (std::size_t k = 0; k < transient * per; k++, tau += dt) x = em_step(x, tau, dt, p, rng);
    std::complex<double> c = 0;
    for (std::size_t k = 0; k < measure * per; k++) {
      x = em_step(x, tau, dt, p, rng);
      tau += dt;
      c += x * std::exp(std::complex<double>(0, -p.omega() * tau));
    }
    c *= 2.0 / (measure * per);
    sum += c;
    sq += std::norm(c);
  }
  const auto mean = sum / static_cast<double>(runs);
  const double var = (sq / runs - std::norm(mean)) / (runs - 1);
  return {mean, std::sqrt(std::max(var, 0.0))};
}

// EC17's kind of SNR, done on whole periods and averaged: the mean periodogram of sign x(τ), sampled every
// `sample` over `periods` periods (after `transient`), at the drive's bin over the mean of bins 3 to 15 away.
struct SpectralSnr {
  double ratio;         // P(f)/P_noise, as EC17 reports it
  double excess() const { return ratio - 1; }  // the signal's share above the noise floor
};
inline SpectralSnr spectral_snr(const BistableNoise& p, std::size_t runs, std::size_t periods, std::size_t transient, double dt,
                                double sample, std::uint64_t seed) {
  const double T = 1 / p.frequency;
  const auto per = static_cast<std::size_t>(std::llround(T / dt));
  const auto every = static_cast<std::size_t>(std::llround(sample / dt));
  const std::size_t n = periods * per / every;
  std::vector<double> psd(n / 2 + 1, 0.0);
  for (std::size_t r = 0; r < runs; r++) {
    calx::random::Stream rng(seed, 11, static_cast<std::uint32_t>(r), 0);
    double x = -1, tau = 0;
    for (std::size_t k = 0; k < transient * per; k++, tau += dt) x = em_step(x, tau, dt, p, rng);
    std::vector<double> s;
    s.reserve(n);
    for (std::size_t k = 0; k < periods * per; k++) {
      x = em_step(x, tau, dt, p, rng);
      tau += dt;
      if ((k + 1) % every == 0) s.push_back(x >= 0 ? 1.0 : -1.0);
    }
    double m = 0;
    for (double v : s) m += v;
    m /= static_cast<double>(s.size());
    for (double& v : s) v -= m;
    const auto X = calx::transforms::fft(s);
    for (std::size_t k = 0; k <= n / 2; k++) psd[k] += std::norm(X[k]) / n;
  }
  const std::size_t bin = periods;  // the drive's bin on a record of whole periods
  double noise = 0;
  int count = 0;
  for (std::size_t d = 3; d <= 15; d++) {
    noise += psd[bin - d] + psd[bin + d];
    count += 2;
  }
  return {psd[bin] / (noise / count)};
}

inline runtime::TargetDescription describe_stochastic_resonance() {
  runtime::TargetDescription d;
  d.family = "mechanical", d.substrate = "bistable element under a weak periodic load and noise (stochastic resonance)";
  d.accepts = {tasks::Kind::phenomenon, tasks::Kind::filter};
  d.inputs = {{"periodic load A cos(wt)", "1 (units of k2 q_eq)"}, {"noise intensity D", "1 (units of k2 q_eq^2)"}};
  d.outputs = {{"fold coordinate x", "1"}, {"its sign, the read bit", "1"}};
  d.materials.materials = {{"thermoplastic polyurethane", "the bistable beam"}};
  d.materials.reuse = computer::Reuse::reusable;
  d.model = "overdamped quartic double well with white noise and a harmonic drive (Benzi et al. 1981; Gammaitoni et al. 1998; "
            "EC17 Part E); Kramers, exact first passage, forced Fokker-Planck";
  d.limits = {"overdamped", "white noise", "symmetric well", "one harmonic"};
  return d;
}

}  // namespace physical_computing::mechanical
