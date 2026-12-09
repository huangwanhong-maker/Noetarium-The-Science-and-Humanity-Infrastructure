// A Kerr microresonator driven by a continuous laser: the Lugiato–Lefever equation, its continuous-wave branch,
// modulational instability and bright dissipative solitons, the source of the frequency comb that ch. 31 proposes
// for wavelength-parallel optical computing (substrates/photonics/README.md, simulator 4; the monograph's ch. 31,
// eq. ch31_lle and Theorem ch31_lle_soliton).
//
// The model (Lugiato and Lefever 1987; in the normalisation of Chembo and Menyuk 2013 and Coen and Erkintalo 2013,
// which is the monograph's): on the ring θ ∈ [−π, π),
//     ∂ψ/∂τ = −(1 + iα) ψ + i (d₂/2) ∂²ψ/∂θ² + i|ψ|²ψ + f,
// τ time in units of twice the photon lifetime, α the detuning, d₂ > 0 anomalous dispersion, f the pump.
// Integrated by Strang splitting on M Fourier modes (provisional: to move to physis, beside propagation.hpp's
// split step for the undriven equation): the linear part with the pump is solved exactly mode by mode (the pump
// drives the mode k = 0 only), the Kerr part exactly as a phase rotation ψ e^{i|ψ|²h}; the scheme is second order in
// h and its steady states are those of the equation to O(h²).
//
// Closed forms, each checked by simulation: the continuous-wave branch f² = I₀[1 + (α − I₀)²]; bistability for
// α > √3 with turning points I± = (2α ± √(α² − 3))/3; Bogoliubov's growth rates λ± = −1 ± √(I₀² − Δ_k²),
// Δ_k = α − 2I₀ + d₂k²/2, unstable only for I₀ > 1. The soliton: ψ ≈ ψ₀ + √(2α) sech(√(2α/d₂) θ) e^{iφ} with
// cos φ = √(8α)/(πf) (Herr et al. 2014), which bounds the detuning by α ≤ π²f²/8; this bound comes from a
// leading-order balance that neglects the background and the soliton's chirp, and the simulation finds where
// solitons in fact cease to exist.
//
// What a comb gives a computer (comb_lines(), conversion_efficiency()): the lines within a declared power window of
// the strongest sideband, and the fraction of the pump's power the bus carries in them, 4 (κ_ext/κ)² Σ_{k≠0} |ψ_k|²/f²
// in this normalisation (|ψ_k|² the mean intensity of mode k; κ_ext/κ = 1/2 at critical coupling).
//
// Limits: one mode family, second-order dispersion only, no thermal or Raman effects, no noise; the pump is a fixed
// amplitude (no laser locking).
//
// Checks: tests/check_kerr_comb.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/transforms/fft.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::photonics {

using Complex = std::complex<double>;

struct KerrResonator {
  double detuning = 3;     // α
  double dispersion = 0.05;  // d₂ > 0 anomalous
  double pump = 2;         // f
  std::size_t modes = 512; // M, a power of two
  double step = 1e-3;      // h
};

// The continuous-wave branch: f² = I₀[1 + (α − I₀)²].
inline double cw_pump_squared(double intensity, double detuning) { return intensity * (1 + (detuning - intensity) * (detuning - intensity)); }
// Its turning points I± = (2α ± √(α² − 3))/3, NaN when α ≤ √3 (no bistability).
inline double cw_turning_point(double detuning, int sign) {
  const double d = detuning * detuning - 3;
  if (d <= 0) return std::nan("");
  return (2 * detuning + sign * std::sqrt(d)) / 3;
}
// All real intensities on the branch for a given pump: the real roots of I³ − 2αI² + (α² + 1)I − f² = 0, ascending.
inline std::vector<double> cw_intensities(double pump, double detuning) {
  // Cardano's trigonometric form for three real roots, else the single real root.
  const double a = -2 * detuning, b = detuning * detuning + 1, c = -pump * pump;
  const double p = b - a * a / 3, q = 2 * a * a * a / 27 - a * b / 3 + c;
  const double disc = q * q / 4 + p * p * p / 27;
  std::vector<double> r;
  if (disc > 0) {
    const double s = std::sqrt(disc);
    r.push_back(std::cbrt(-q / 2 + s) + std::cbrt(-q / 2 - s) - a / 3);
  } else {
    const double m = 2 * std::sqrt(-p / 3), th = std::acos(3 * q / (p * m)) / 3;
    for (int k = 0; k < 3; k++) r.push_back(m * std::cos(th - 2 * std::numbers::pi * k / 3) - a / 3);
    std::sort(r.begin(), r.end());
  }
  // One step of Newton on each, to rounding.
  for (auto& x : r) {
    const double f = x * x * x + a * x * x + b * x + c, d = 3 * x * x + 2 * a * x + b;
    if (d != 0) x -= f / d;
  }
  return r;
}
// The continuous-wave field for an intensity on the branch: ψ₀ = f/(1 + i(α − I₀)).
inline Complex cw_field(double intensity, double detuning, double pump) { return pump / Complex(1, detuning - intensity); }
// Bogoliubov's larger growth rate at mode k (its real part).
inline double bogoliubov_rate(double intensity, double detuning, double dispersion, double k) {
  const double delta = detuning - 2 * intensity + 0.5 * dispersion * k * k;
  const double d = intensity * intensity - delta * delta;
  return d > 0 ? -1 + std::sqrt(d) : -1.0;
}
// The soliton's predicted locking phase and detuning ceiling (Herr et al. 2014; the monograph's eq. ch31_phase_lock).
inline double soliton_cos_phase(double detuning, double pump) { return std::sqrt(8 * detuning) / (std::numbers::pi * pump); }
inline double soliton_detuning_ceiling(double pump) { return std::numbers::pi * std::numbers::pi * pump * pump / 8; }

class KerrComb {
 public:
  explicit KerrComb(KerrResonator r) : r_(r), psi_(r.modes, Complex(0, 0)) {
    if (r.modes == 0 || (r.modes & (r.modes - 1)) != 0) throw std::invalid_argument("physical_computing::photonics::KerrComb: a power of two of modes");
    k_.resize(r.modes);
    for (std::size_t j = 0; j < r.modes; j++) k_[j] = j < r.modes / 2 ? static_cast<double>(j) : static_cast<double>(j) - static_cast<double>(r.modes);
    build();
  }
  const KerrResonator& resonator() const { return r_; }
  void set_detuning(double a) { r_.detuning = a, build(); }
  void set_pump(double f) { r_.pump = f, build(); }

  // θ_j = −π + 2πj/M.
  double angle(std::size_t j) const { return -std::numbers::pi + 2 * std::numbers::pi * static_cast<double>(j) / static_cast<double>(r_.modes); }
  const std::vector<Complex>& field() const { return psi_; }
  void set_field(std::vector<Complex> psi) {
    if (psi.size() != r_.modes) throw std::invalid_argument("physical_computing::photonics::KerrComb::set_field: one value per point");
    psi_ = std::move(psi);
  }
  void set_uniform(Complex v) { std::fill(psi_.begin(), psi_.end(), v); }
  // The soliton ansatz ψ₀ + √(2α) sech(√(2α/d₂) θ) e^{iφ} at the predicted phase (cos φ clipped to 1).
  void set_soliton_ansatz() {
    const double a = r_.detuning, b = std::sqrt(2 * a / r_.dispersion), amp = std::sqrt(2 * a);
    const double c = std::min(1.0, soliton_cos_phase(a, r_.pump));
    const Complex e = std::polar(1.0, std::acos(c));
    const auto I = cw_intensities(r_.pump, a);
    const Complex bg = cw_field(I.front(), a, r_.pump);
    for (std::size_t j = 0; j < r_.modes; j++) psi_[j] = bg + amp / std::cosh(b * angle(j)) * e;
  }

  // One Strang step: half linear (with the pump), Kerr, half linear.
  void step() {
    linear_half();
    for (auto& v : psi_) v *= std::polar(1.0, std::norm(v) * r_.step);
    linear_half();
    time_ += r_.step;
  }
  void advance(double duration) {
    const auto n = static_cast<std::size_t>(std::llround(duration / r_.step));
    for (std::size_t i = 0; i < n; i++) step();
  }
  double time() const { return time_; }

  // Mode amplitudes ψ_k with Σ_k |ψ_k|² the mean of |ψ(θ)|² (index as k_ below: 0..M/2−1, then negative).
  std::vector<Complex> spectrum() const {
    std::vector<Complex> s = psi_;
    calx::transforms::fft(s);
    const double m = static_cast<double>(r_.modes);
    for (std::size_t j = 0; j < r_.modes; j++) s[j] *= std::polar(1.0 / m, -std::numbers::pi * k_[j]);  // θ starts at −π
    return s;
  }
  double mode_number(std::size_t j) const { return k_[j]; }
  double mean_intensity() const {
    double s = 0;
    for (const auto& v : psi_) s += std::norm(v);
    return s / static_cast<double>(r_.modes);
  }
  double peak_intensity() const {
    double s = 0;
    for (const auto& v : psi_) s = std::max(s, std::norm(v));
    return s;
  }
  // The comb lines k ≠ 0 within `window_db` of the strongest one.
  std::size_t comb_lines(double window_db) const {
    const auto s = spectrum();
    double top = 0;
    for (std::size_t j = 1; j < r_.modes; j++) top = std::max(top, std::norm(s[j]));
    std::size_t n = 0;
    for (std::size_t j = 1; j < r_.modes; j++)
      if (std::norm(s[j]) >= top * std::pow(10.0, -window_db / 10)) n++;
    return n;
  }
  // The fraction of the pump's power carried out on the bus in lines k ≠ 0, for a coupling ratio κ_ext/κ.
  double conversion_efficiency(double coupling_ratio = 0.5) const {
    const auto s = spectrum();
    double side = 0;
    for (std::size_t j = 1; j < r_.modes; j++) side += std::norm(s[j]);
    return 4 * coupling_ratio * coupling_ratio * side / (r_.pump * r_.pump);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "photonics", d.substrate = "Kerr microresonator (frequency comb source)";
    d.accepts = {tasks::Kind::phenomenon};
    d.inputs = {{"pump amplitude f", "1"}, {"detuning alpha", "1"}};
    d.outputs = {{"intracavity field psi(theta)", "1"}};
    d.time_scale = 1;  // in units of 2/κ, twice the photon lifetime: no device is declared here
    d.materials.materials = {{"silicon metal", "the silicon nitride ring, deposited from silane"},
                             {"silica", "cladding"},
                             {"indium", "the pump laser (indium phosphide)"},
                             {"phosphorus", "the pump laser (indium phosphide)"}};
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "Lugiato-Lefever equation on a ring by Strang splitting (Lugiato and Lefever 1987; Coen and Erkintalo 2013; Herr et al. 2014)";
    d.limits = {"one mode family", "second-order dispersion only", "no thermal, Raman or quantum noise"};
    return d;
  }

 private:
  void build() {
    const double h = 0.5 * r_.step;
    lin_.resize(r_.modes);
    for (std::size_t j = 0; j < r_.modes; j++) lin_[j] = std::exp(Complex(-1, -r_.detuning - 0.5 * r_.dispersion * k_[j] * k_[j]) * h);
    const Complex l0(-1, -r_.detuning);
    pump_ = r_.pump * (lin_[0] - 1.0) / l0;  // ∫₀^{h} e^{L₀ s} ds f
  }
  void linear_half() {
    calx::transforms::fft(psi_);
    const double m = static_cast<double>(r_.modes);
    for (std::size_t j = 0; j < r_.modes; j++) psi_[j] *= lin_[j];
    psi_[0] += pump_ * m;  // the uniform mode's coefficient is M times its mean
    calx::transforms::fft(psi_, true);
  }

  KerrResonator r_;
  std::vector<Complex> psi_;
  std::vector<double> k_;
  std::vector<Complex> lin_;
  Complex pump_;
  double time_ = 0;
};

}  // namespace physical_computing::photonics
