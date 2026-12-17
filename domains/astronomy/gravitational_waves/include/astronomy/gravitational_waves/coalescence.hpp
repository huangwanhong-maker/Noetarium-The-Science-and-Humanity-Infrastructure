// Two black holes becoming one: the whole of the wave, and what is left.
//
// The wave: inspiral, merger and ringing in one formula fitted to numerical relativity, PhenomB (Ajith et al. 2011, PRL 106, 241101, arXiv:0909.2867,
// eq. 1 and Table I), for spins along the axis through one number χ = [(1 + δ)χ₁ + (1 − δ)χ₂]/2, δ = (m₁ − m₂)/M:
//
//   h̃(f) = C e^{−iψ(f)} × { f′^{−7/6}(1 + Σα_iv^i),  f < f₁;  w_m f′^{−2/3}(1 + Σε_iv^i),  f₁ ≤ f < f₂;  w_r 𝓛(f, f₂, σ),  f₂ ≤ f < f₃ },  (1)
//   ψ = 2πft₀ + φ₀ + 3/(128ηv⁵)(1 + Σ_{k=2}^{7} v^kψ_k),
//
// f′ = f/f₁, v = (πMf)^{1/3}, C the quadrupole's height at f₁ (physis, inspiral.hpp). It matches the numerical waves better than 0.965 for mass ratios to 10 and
// |χ| ≤ 0.85, for what lies above Mf = 10⁻³; later models (PhenomD, the effective-one-body ones) are closer, and orbits that wobble need more.
//
// What is left, from the same kind of fits for holes without spin: the spin 2√3η − 3.871η² + 4.028η³ (Barausse and Rezzolla 2009, ApJ 704, L40) and the
// share of the mass that leaves as waves, 0.0559745η + 0.580951η² − 0.960673η³ + 3.35241η⁴ (Husa et al. 2016, PRD 93, 044006). The new hole rings at the
// frequencies of physis's ringdown.hpp.
//
// Masses as a distant detector sees them, (1 + z) times their own. Units: solar masses, Mpc, Hz.
//
// Checks: tests/check_gravitational_waves.cpp.

#pragma once

#include <array>
#include <cmath>
#include <complex>
#include <numbers>
#include <stdexcept>

#include <physis/gravitation/inspiral.hpp>
#include <physis/gravitation/ringdown.hpp>

namespace astronomy::gravitational_waves {

inline constexpr double solar_second = 4.925490947641267e-6;          // GM_☉/c³
inline constexpr double megaparsec_second = 1.0292712503794876e14;    // Mpc/c

class Coalescence {
 public:
  Coalescence(double m1, double m2, double spin1 = 0, double spin2 = 0) : waves_{m1 * solar_second, m2 * solar_second, spin1, spin2} {
    if (!(m1 > 0 && m2 > 0 && std::fabs(spin1) < 1 && std::fabs(spin2) < 1)) throw std::domain_error("Coalescence: masses, and spins below one");
    using std::numbers::pi;
    const double M = waves_.total(), n = waves_.ratio(), d = (m1 - m2) / (m1 + m2), x = 0.5 * ((1 + d) * spin1 + (1 - d) * spin2);
    spin_ = x;
    const auto sum = [&](double at, const std::array<double, 6>& c) { return at + n * (c[0] + x * (c[1] + x * c[2])) + n * n * (c[3] + x * c[4]) + n * n * n * c[5]; };
    const double q = 1 - 0.63 * std::pow(1 - x, 0.3);
    f1_ = sum(1 - 4.455 * std::pow(1 - x, 0.217) + 3.521 * std::pow(1 - x, 0.26), {0.6437, 0.827, -0.2706, -0.05822, -3.935, -7.092}) / (pi * M);
    f2_ = sum(0.5 * q, {0.1469, -0.1228, -0.02609, -0.0249, 0.1701, 2.325}) / (pi * M);
    width_ = sum(0.25 * q * std::pow(1 - x, 0.45), {-0.4098, -0.03523, 0.1008, 1.829, -0.02017, -2.87}) / (pi * M);
    f3_ = sum(0.3236 + 0.04894 * x + 0.01346 * x * x, {-0.1331, -0.08172, 0.1451, -0.2714, 0.1279, 4.922}) / (pi * M);
    psi_ = {1, 0,
            sum(3715.0 / 756, {-920.9, 492.1, 135, 6742, -1053, -1.34e4}),
            sum(-16 * pi + 113 * x / 3, {1.702e4, -9566, -2182, -1.214e5, 2.075e4, 2.386e5}),
            sum(15293365.0 / 508032 - 405 * x * x / 8, {-1.254e5, 7.507e4, 1.338e4, 8.735e5, -1.657e5, -1.694e6}),
            0,
            sum(0, {-8.898e5, 6.31e5, 5.068e4, 5.981e6, -1.415e6, -1.128e7}),
            sum(0, {8.696e5, -6.71e5, -3.008e4, -5.838e6, 1.514e6, 1.089e7})};
    a2_ = -323.0 / 224 + 451 * n / 168; a3_ = (27.0 / 8 - 11 * n / 6) * x;
    e1_ = 1.4547 * x - 1.8897; e2_ = -1.8153 * x + 1.6557;
    const double v1 = waves_.speed(f1_), v2 = waves_.speed(f2_);
    merge_ = (1 + a2_ * v1 * v1 + a3_ * v1 * v1 * v1) / (1 + e1_ * v1 + e2_ * v1 * v1);
    ring_ = merge_ * std::pow(f2_ / f1_, -2.0 / 3) * (1 + e1_ * v2 + e2_ * v2 * v2) * (pi * width_ / 2);
  }
  // |h̃| seen from above at a distance in Mpc, 1/Hz
  double height(double f, double distance = 1) const {
    if (!(f > 0) || f >= f3_) return 0;
    const double C = waves_.height(f1_, distance * megaparsec_second), v = waves_.speed(f), r = f / f1_;
    if (f < f1_) return C * std::pow(r, -7.0 / 6) * (1 + a2_ * v * v + a3_ * v * v * v);
    if (f < f2_) return C * merge_ * std::pow(r, -2.0 / 3) * (1 + e1_ * v + e2_ * v * v);
    return C * ring_ * width_ / (2 * std::numbers::pi) / ((f - f2_) * (f - f2_) + 0.25 * width_ * width_);
  }
  double phase(double f) const {
    const double v = waves_.speed(f);
    double s = 0, p = 1;
    for (std::size_t k = 0; k < 8; k++, p *= v) s += psi_[k] * p;
    return 3 / (128 * waves_.ratio() * std::pow(v, 5)) * s;
  }
  std::complex<double> operator()(double f, double distance = 1) const { const double a = height(f, distance); return a == 0 ? 0 : std::polar(a, -phase(f)); }
  const physis::gravitation::BinaryWaves& inspiral() const { return waves_; }
  double merger_frequency() const { return f1_; }
  double ring_frequency() const { return f2_; }
  double last_frequency() const { return f3_; }
  double effective_spin() const { return spin_; }

  struct Remnant { double mass = 0, spin = 0, radiated = 0, frequency = 0, fading = 0; };  // M_☉, J/M², M_☉c², Hz, s
  // for two holes without spin
  Remnant remnant() const {
    const double n = waves_.ratio(), M = waves_.total() / solar_second, e = n * (0.0559745 + n * (0.580951 + n * (-0.960673 + n * 3.35241)));
    Remnant r;
    r.mass = M * (1 - e);
    r.spin = n * (2 * std::sqrt(3.0) + n * (-3.871 + n * 4.028));
    r.radiated = M * e;
    const auto w = physis::gravitation::ringing_mode(2, 2, 0, r.spin).omega / (r.mass * solar_second);
    r.frequency = w.real() / (2 * std::numbers::pi);
    r.fading = 1 / std::fabs(w.imag());
    return r;
  }

 private:
  physis::gravitation::BinaryWaves waves_;
  std::array<double, 8> psi_{};
  double spin_ = 0, f1_ = 0, f2_ = 0, f3_ = 0, width_ = 0, a2_ = 0, a3_ = 0, e1_ = 0, e2_ = 0, merge_ = 1, ring_ = 1;
};

}  // namespace astronomy::gravitational_waves
