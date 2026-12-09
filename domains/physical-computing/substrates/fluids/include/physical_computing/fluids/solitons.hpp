// Solitons of a shallow channel as tokens: the Korteweg–de Vries equation, its solitons' collisions, and the time-slot
// gate the monograph builds on their phase shifts (substrates/fluids/README.md; _additions-monograph-fluids.md).
//
// The model. In a channel of depth H, long waves of small amplitude travelling one way obey the KdV equation
// η_τ + (9/H³) η η_ξ + η_ξξξ = 0 in ξ = x − c₀t, τ = c₀H²t/6 (c₀ = √(gH)); with u = −3η/(2H³) it is the canonical
// u_τ − 6 u u_ξ + u_ξξξ = 0 (Korteweg and de Vries 1895; Gardner, Greene, Kruskal and Miura 1967), whose solitons
// u = −2κ² sech²(κ(ξ − 4κ²τ)) are the solitary waves η = a sech²(κ(x − ct)), a = (4/3)H³κ², c = c₀(1 + (2/3)H²κ²). Two
// solitons κ_m > κ_n emerge from an overtaking collision with their amplitudes and with phase shifts
// +(1/κ_m) ln((κ_m + κ_n)/(κ_m − κ_n)) for the faster and −(1/κ_n) ln(…) for the slower, and the shifts of a
// collision of many add pairwise (Zabusky and Kruskal 1965; Drazin and Johnson 1989, ch. 4). The monograph's chapter 23
// uses the faster soliton's shift as a time-slot gate: the presence of a slower control soliton moves the arrival of a
// signal soliton at a downstream tap. In units of the signal's width 1/κ_m the advance is ln((1 + ρ)/(1 − ρ)),
// ρ = κ_n/κ_m, whatever the scale.
//
// The integrator (provisional: to move to physis's continuum): Fourier modes on a periodic interval, the dispersive
// term exactly by an integrating factor and the rest by the classical Runge–Kutta method (Trefethen 2000, ch. 10),
// the product u² dealiased by the 2/3 rule, so that ∫u is kept exactly and ∫u² to the time step's error. A soliton's
// centre is the minimum of the field's trigonometric interpolant, found by Newton's method on its derivative.
//
// Limits: the integrable KdV only (no bottom drag, viscosity or forcing, which the monograph's equation carries and
// which make κ decay along a real flume); one direction of travel; a periodic interval long enough that tails and
// radiation do not wrap.
//
// Checks: substrates/fluids/tests/check_solitons.cpp.
#pragma once

#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/transforms/fft.hpp>

namespace physical_computing::fluids {

// ---- closed forms ------------------------------------------------------------------------------------------------------
inline double kdv_soliton(double x, double kappa, double centre) {
  const double c = 1 / std::cosh(kappa * (x - centre));
  return -2 * kappa * kappa * c * c;
}
inline double kdv_soliton_speed(double kappa) { return 4 * kappa * kappa; }
// The phase shift of soliton `kappa` from its collision with `other` (positive for the faster).
inline double kdv_phase_shift(double kappa, double other) {
  if (!(kappa > 0) || !(other > 0) || kappa == other) throw std::invalid_argument("physical_computing::fluids::kdv_phase_shift: two distinct positive kappas");
  const double l = std::log((kappa + other) / std::fabs(kappa - other));
  return (kappa > other ? 1 : -1) * l / kappa;
}

// A channel's solitary waves in its own units (m, s).
struct ShallowChannel {
  double depth = 0.1;  // H, m
  double gravity = 9.80665;
  double wave_speed() const { return std::sqrt(gravity * depth); }
  double kappa(double amplitude) const { return std::sqrt(3 * amplitude / (4 * depth * depth * depth)); }
  double amplitude(double kappa) const { return 4.0 / 3.0 * depth * depth * depth * kappa * kappa; }
  double speed(double kappa) const { return wave_speed() * (1 + 2.0 / 3.0 * depth * depth * kappa * kappa); }
  double volume(double kappa) const { return 8.0 / 3.0 * depth * depth * depth * kappa; }  // ∫η dx per unit width
  double square_integral(double kappa) const { return 64.0 / 27.0 * std::pow(depth, 6) * kappa * kappa * kappa; }  // ∫η² dx
  // The time-slot gate: how much earlier a signal of amplitude a_s reaches a tap far downstream when a control of
  // amplitude a_c < a_s, which it overtakes, is present (s).
  double arrival_advance(double signal, double control) const {
    const double ks = kappa(signal), kc = kappa(control);
    return kdv_phase_shift(ks, kc) / speed(ks);
  }
};

// ---- the integrator (provisional: to move to physis) ------------------------------------------------------------------
class KdV {
 public:
  using Complex = std::complex<double>;
  struct Parameters {
    std::size_t points = 1024;  // a power of two
    double length = 120;       // the periodic interval [−L/2, L/2)
    double step = 0.0025;
  };

  KdV() : KdV(Parameters{}) {}
  explicit KdV(Parameters p) : p_(p) {
    if (!calx::transforms::power_of_two(p_.points) || p_.points < 16 || !(p_.length > 0) || !(p_.step > 0)) throw std::invalid_argument("physical_computing::fluids::KdV: a power of two ≥ 16 points, a positive length and step");
    const std::size_t n = p_.points;
    k_.resize(n), keep_.resize(n), u_.assign(n, 0.0);
    for (std::size_t j = 0; j < n; j++) {
      const double m = j <= n / 2 ? static_cast<double>(j) : static_cast<double>(j) - static_cast<double>(n);
      k_[j] = 2 * std::numbers::pi * m / p_.length;
      keep_[j] = std::fabs(m) < static_cast<double>(n) / 3.0 ? 1 : 0;
    }
    factor(p_.step);
  }

  const Parameters& parameters() const { return p_; }
  double x(std::size_t j) const { return -p_.length / 2 + p_.length * static_cast<double>(j) / static_cast<double>(p_.points); }
  double time() const { return t_; }
  void set(const std::vector<double>& u) {
    if (u.size() != p_.points) throw std::invalid_argument("physical_computing::fluids::KdV::set: one value per point");
    u_.assign(u.begin(), u.end());
    calx::transforms::fft(u_, false);
    for (std::size_t j = 0; j < u_.size(); j++)
      if (!keep_[j]) u_[j] = 0;
    t_ = 0;
  }
  std::vector<double> field() const {
    auto a = u_;
    calx::transforms::fft(a, true);
    std::vector<double> out(a.size());
    for (std::size_t j = 0; j < a.size(); j++) out[j] = a[j].real();
    return out;
  }
  // ∫u dx and ∫u² dx over the interval.
  double integral() const { return u_[0].real() * p_.length / static_cast<double>(p_.points); }
  double integral_square() const {
    double s = 0;
    for (const auto& c : u_) s += std::norm(c);
    return s * p_.length / (static_cast<double>(p_.points) * static_cast<double>(p_.points));
  }

  void advance(double duration) {
    const auto steps = static_cast<std::size_t>(std::llround(duration / p_.step));
    if (std::fabs(static_cast<double>(steps) * p_.step - duration) > 1e-9 * std::max(1.0, duration)) throw std::invalid_argument("physical_computing::fluids::KdV::advance: a whole number of steps");
    const std::size_t n = u_.size();
    std::vector<Complex> a(n), b(n), c(n), d(n), w(n);
    for (std::size_t s = 0; s < steps; s++) {
      nonlinear(u_, a);
      for (std::size_t j = 0; j < n; j++) w[j] = half_[j] * (u_[j] + 0.5 * a[j]);
      nonlinear(w, b);
      for (std::size_t j = 0; j < n; j++) w[j] = half_[j] * u_[j] + 0.5 * b[j];
      nonlinear(w, c);
      for (std::size_t j = 0; j < n; j++) w[j] = full_[j] * u_[j] + half_[j] * c[j];
      nonlinear(w, d);
      for (std::size_t j = 0; j < n; j++) u_[j] = full_[j] * u_[j] + (full_[j] * a[j] + 2.0 * half_[j] * (b[j] + c[j]) + d[j]) / 6.0;
      t_ += p_.step;
    }
  }

  // The minimum of the field's trigonometric interpolant nearest x0 (a soliton's centre), by Newton's method.
  double trough(double x0) const {
    double xc = x0;
    for (int it = 0; it < 50; it++) {
      double d1 = 0, d2 = 0;
      for (std::size_t j = 0; j < u_.size(); j++) {
        if (!keep_[j]) continue;
        const Complex e = u_[j] * std::polar(1.0, k_[j] * (xc + p_.length / 2));
        d1 += (Complex(0, k_[j]) * e).real(), d2 += (-k_[j] * k_[j] * e).real();
      }
      const double dx = d1 / d2;
      xc -= dx;
      if (std::fabs(dx) < 1e-13 * p_.length) break;
    }
    return xc;
  }
  // The value of the interpolant at x.
  double value(double xv) const {
    double s = 0;
    for (std::size_t j = 0; j < u_.size(); j++)
      if (keep_[j]) s += (u_[j] * std::polar(1.0, k_[j] * (xv + p_.length / 2))).real();
    return s / static_cast<double>(u_.size());
  }

 private:
  void factor(double h) {
    half_.resize(k_.size()), full_.resize(k_.size());
    for (std::size_t j = 0; j < k_.size(); j++) {
      const double k3 = k_[j] * k_[j] * k_[j];
      half_[j] = std::polar(1.0, k3 * h / 2), full_[j] = std::polar(1.0, k3 * h);
    }
  }
  // h times the transform of 3 (u²)_x, dealiased: û_t = i k³ û + 3 i k (u²)^.
  void nonlinear(const std::vector<Complex>& v, std::vector<Complex>& out) const {
    auto f = v;
    calx::transforms::fft(f, true);
    for (auto& z : f) z = Complex(z.real() * z.real(), 0);
    calx::transforms::fft(f, false);
    for (std::size_t j = 0; j < f.size(); j++) out[j] = keep_[j] ? p_.step * Complex(0, 3 * k_[j]) * f[j] : Complex(0, 0);
  }

  Parameters p_;
  std::vector<double> k_;
  std::vector<char> keep_;
  std::vector<Complex> u_, half_, full_;
  double t_ = 0;
};

}  // namespace physical_computing::fluids
