// A layered crust read by its seismic coda: the "lithospheric scattering reservoir" of *Emerging Computing for
// Climate Changes* (ch. 57, suite EC10), in which a change of shear speed in a deep stratum (a geothermal fracture
// zone losing stiffness as its fluid pressure rises) is read from the late, multiply scattered part of a seismogram
// recorded in a shallow borehole.
//
// The model. Horizontally polarised shear (SH) waves at vertical incidence in a stack of homogeneous strata over a
// half-space, under a free surface, driven by a traction at the surface: ρ u_tt = ∂_z(μ ∂_z u) with welded
// interfaces, solved exactly in frequency by the Thomson–Haskell propagator (physis::continuum::layered_waves;
// Aki and Richards 2002, Quantitative Seismology, ch. 7). With e^{−iωt}, the surface state w₀ = (u₀, τ₀) and
// τ₀ = −τ_src, the radiation condition at the top of the half-space τ = iωZ_b u gives
// u₀ = τ₀ (iωZ_b p₁₂ − p₂₂)/(p₂₁ − iωZ_b p₁₁), and the receiver at depth d inside the first stratum records the
// first component of P_d w₀. The source is a Ricker wavelet of peak frequency f delayed by t₀, whose transform is
// R(ω) = (ω²/2a) √(π/a) e^{−ω²/4a} e^{iωt₀}, a = π²f². A trace is synthesised by sampling R H on N frequencies
// and one fast Fourier transform (calx::transforms), periodic over N Δt; the crust's response must have decayed
// within that period (with N Δt = 82 s it has fallen below 10⁻¹⁵ for the EC10 column, which the checks confirm by
// agreement with the exact lattice). The synthesis is exact up to that wrap-around and rounding: there is no
// spatial grid, no numerical dispersion and no artificial boundary.
//
// The monograph's column (EC10). Five strata of 600 m with shear speeds 2200, 3100, 2600, 3800 and 4400 m/s, the
// last continuing as the half-space; the third (1200–1800 m) is the fracture zone, whose speed drops by 220 m/s
// (θ = δc₃/c₃ = −0.0846); a Ricker source of 12 Hz at t₀ = 0.12 s; a receiver at 100 m; a trace of 220 samples at
// Δt = 5 ms; the direct window t < 0.3 s and the coda after it. The densities are not given by the engine, whose
// finite-difference scheme u_tt = c² u_zz is the SH law at uniform shear modulus (ρ ∝ c⁻²): ec10_column() offers
// declared densities (2300, 2600, 2400, 2700, 2800 kg/m³, typical of sediments over crystalline rock, not from the
// monograph), uniform density (the chapter's own reflection coefficients, R = (c_a − c_b)/(c_a + c_b)) and uniform
// modulus (the engine's scheme, whose interfaces reflect with the opposite sign; a change of speed is then made at
// fixed modulus, as the scheme makes it, rather than at fixed density, as a softened rock makes it).
//
// What the medium computes. The medium is linear: the trace is the source filtered by the crust's transfer
// function, a linear filter with fading memory. It is nonlinear in θ, the property to be read. The chapter's task
// is to estimate θ from the trace by a linear readout; for small θ the trace changes by θ g, and with Gaussian noise
// of variance σ_η² per sample and a prior of variance σ_θ² the best linear readout has the error
// σ_θ²/(1 + σ_θ² ‖g‖²/σ_η²) (the chapter's Theorem on the anti-readout-illusion bound; it is the standard linear
// minimum mean square error estimator). jacobian() gives g by central differences of exact traces; lmmse() the
// bound on a window. Before the two-way time from the source to the fracture zone and back to the receiver, g is
// zero exactly (causality), which is why the direct window carries nothing. This is a measurement of the medium's
// own parameter (the crust is the sensor and the measurand), not a computation on an input.
//
// Noise: sensor noise is added by the caller from calx's keyed streams (the checks do so); the medium itself is
// noiseless and lossless.
//
// Limits: vertical incidence, SH only (no P–SV conversion, no lateral heterogeneity, so no true diffuse coda: the
// "coda" here is the reverberation of a layered column); no attenuation (Q = ∞); a point traction source; the
// receiver inside the first stratum; a uniform change of speed within the fracture zone at fixed density.
// Checks: tests/check_seismic_reservoir.cpp.
#pragma once

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

#include <calx/transforms/fft.hpp>
#include <physis/continuum/layered_waves.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::geophysical {

using physis::continuum::Layer;

// A layered column: strata from the top, a half-space below (its density and speed), the index of the stratum
// whose speed is perturbed, and the receiver's depth (within the first stratum).
struct Column {
  std::vector<Layer> strata;
  double half_space_density = 0, half_space_speed = 0;
  std::size_t sensitive = 2;
  double receiver_depth = 0;
  bool fixed_modulus = false;  // perturb the speed at fixed modulus (density ∝ c⁻²) rather than at fixed density
};

enum class Densities { declared, uniform_density, uniform_modulus };

// The EC10 column of the monograph's engine: five strata of 600 m, the fifth continuing as the half-space.
inline Column ec10_column(Densities d = Densities::declared, double receiver_depth = 100.0) {
  const std::array<double, 5> speed{2200.0, 3100.0, 2600.0, 3800.0, 4400.0};
  std::array<double, 5> rho{2300.0, 2600.0, 2400.0, 2700.0, 2800.0};  // declared, see the opening comment
  if (d == Densities::uniform_density) rho.fill(2600.0);
  if (d == Densities::uniform_modulus)
    for (std::size_t i = 0; i < 5; i++) rho[i] = 2300.0 * (speed[0] / speed[i]) * (speed[0] / speed[i]);
  Column c;
  for (std::size_t i = 0; i < 5; i++) c.strata.push_back(Layer{600.0, rho[i], speed[i]});
  c.half_space_density = rho[4], c.half_space_speed = speed[4];
  c.sensitive = 2;
  c.receiver_depth = receiver_depth;
  c.fixed_modulus = d == Densities::uniform_modulus;
  return c;
}

struct Lmmse {
  double jacobian_norm2 = 0;  // ‖g‖² on the window (m² per unit θ, squared)
  double mse = 0;             // σ_θ²/(1 + σ_θ²‖g‖²/σ_η²)
  double gain = 0;            // σ_θ²/mse, the chapter's Γ against a readout that sees nothing
};

class SeismicReservoir {
 public:
  // f: the Ricker's peak frequency (Hz); t0: its delay (s); dt: the trace's sampling (s); n: the synthesis length
  // (a power of two), the period being n dt.
  explicit SeismicReservoir(Column column, double f = 12.0, double t0 = 0.12, double dt = 0.005, std::size_t n = 16384)
      : column_(std::move(column)), f_(f), t0_(t0), dt_(dt), n_(n) {
    if (column_.strata.empty() || column_.sensitive >= column_.strata.size()) throw std::invalid_argument("SeismicReservoir: a stratum to perturb");
    if (!(column_.receiver_depth >= 0 && column_.receiver_depth < column_.strata[0].thickness)) throw std::invalid_argument("SeismicReservoir: the receiver within the first stratum");
    if (n_ < 16 || (n_ & (n_ - 1)) != 0) throw std::invalid_argument("SeismicReservoir: n a power of two");
  }

  const Column& column() const { return column_; }
  double step() const { return dt_; }

  // The column with the sensitive stratum's speed scaled by 1 + θ, at fixed density (a softened rock), or at fixed
  // modulus when the column says so (the engine's scheme, whose density follows c⁻²).
  std::vector<Layer> stack(double theta) const {
    auto s = column_.strata;
    s[column_.sensitive].speed *= 1 + theta;
    if (column_.fixed_modulus) s[column_.sensitive].density /= (1 + theta) * (1 + theta);
    return s;
  }

  // Particle velocity at the receiver per unit traction at the surface (m s⁻¹ Pa⁻¹ per unit bandwidth), exactly.
  std::complex<double> velocity_transfer(double omega, double theta = 0) const {
    using physis::continuum::layer_propagator;
    using physis::continuum::stack_propagator;
    const auto s = stack(theta);
    const auto P = stack_propagator(s, omega);
    const std::complex<double> i(0, 1), iwZ = i * omega * column_.half_space_density * column_.half_space_speed;
    const std::complex<double> tau0 = -1.0;
    const std::complex<double> u0 = tau0 * (iwZ * P[1] - P[3]) / (P[2] - iwZ * P[0]);
    std::complex<double> u = u0;
    if (column_.receiver_depth > 0) {
      const auto Pd = layer_propagator(Layer{column_.receiver_depth, s[0].density, s[0].speed}, omega);
      u = Pd[0] * u0 + Pd[1] * tau0;
    }
    return -i * omega * u;
  }

  // The Ricker wavelet in time and in frequency (convention ∫ r(t) e^{iωt} dt).
  double ricker(double t) const {
    const double a = std::numbers::pi * std::numbers::pi * f_ * f_, tau = t - t0_;
    return (1 - 2 * a * tau * tau) * std::exp(-a * tau * tau);
  }
  std::complex<double> ricker_spectrum(double omega) const {
    const double a = std::numbers::pi * std::numbers::pi * f_ * f_;
    return omega * omega / (2 * a) * std::sqrt(std::numbers::pi / a) * std::exp(-omega * omega / (4 * a)) * std::polar(1.0, omega * t0_);
  }

  // The first `samples` values of the trace (velocity, or displacement when `displacement`), at t_j = j dt.
  std::vector<double> trace(double theta, std::size_t samples, bool displacement = true) const {
    std::vector<std::complex<double>> x(n_, 0.0);
    const double period = double(n_) * dt_;
    for (std::size_t k = 1; k <= n_ / 2; k++) {
      const double omega = 2 * std::numbers::pi * double(k) / period;
      std::complex<double> h = velocity_transfer(omega, theta);
      if (displacement) h /= std::complex<double>(0, -omega);
      const std::complex<double> v = ricker_spectrum(omega) * h / period;
      x[k] = v;
      if (k < n_ / 2) x[n_ - k] = std::conj(v);
    }
    calx::transforms::fft(x, false);
    std::vector<double> out(std::min(samples, n_));
    for (std::size_t j = 0; j < out.size(); j++) out[j] = x[j].real();
    return out;
  }

  // g = ∂u/∂θ by central differences of exact traces (error O(h²)).
  std::vector<double> jacobian(double theta, std::size_t samples, double h = 1e-4, bool displacement = true) const {
    const auto a = trace(theta + h, samples, displacement), b = trace(theta - h, samples, displacement);
    std::vector<double> g(a.size());
    for (std::size_t j = 0; j < g.size(); j++) g[j] = (a[j] - b[j]) / (2 * h);
    return g;
  }

  // The earliest time at which a change in the sensitive stratum reaches the receiver, for an impulse at t = 0:
  // down from the surface to the stratum's top and back up to the receiver.
  double causal_time() const {
    double down = 0;
    for (std::size_t i = 0; i < column_.sensitive; i++) down += column_.strata[i].travel_time();
    return 2 * down - column_.receiver_depth / column_.strata[0].speed;
  }

  // The relative L² change of the trace on samples [from, to) between θ = 0 and θ (the monograph's δ).
  double relative_change(double theta, std::size_t from, std::size_t to, bool displacement = true) const {
    const auto a = trace(0, to, displacement), b = trace(theta, to, displacement);
    double num = 0, den = 0;
    for (std::size_t j = from; j < to; j++) num += (b[j] - a[j]) * (b[j] - a[j]), den += a[j] * a[j];
    return std::sqrt(num / den);
  }

  // The linear minimum mean square error bound for θ read from samples [from, to) of the trace.
  Lmmse lmmse(double sigma_theta, double sigma_eta, std::size_t from, std::size_t to, bool displacement = true) const {
    const auto g = jacobian(0, to, 1e-4, displacement);
    Lmmse out;
    for (std::size_t j = from; j < to; j++) out.jacobian_norm2 += g[j] * g[j];
    const double s2 = sigma_theta * sigma_theta;
    out.mse = s2 / (1 + s2 * out.jacobian_norm2 / (sigma_eta * sigma_eta));
    out.gain = s2 / out.mse;
    return out;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "geophysical", d.substrate = "layered crust read by its SH coda";
    d.accepts = {tasks::Kind::filter};
    d.inputs = {{"surface traction (Ricker source)", "Pa"}};
    d.outputs = {{"particle displacement at the borehole receiver", "m"}};
    d.time_scale = causal_time();
    d.materials.materials = {{"copper", "the seismometers' coils and cables"}, {"germanium", "dopant of a fibre for distributed acoustic sensing, if used"}};
    d.materials.hazards = {"none from the medium; an active source (explosive or vibrator) has its own"};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "SH waves at vertical incidence in a layered column, exact by the Thomson–Haskell propagator (physis::continuum::layered_waves)";
    d.limits = {"vertical incidence, SH only", "no attenuation", "no lateral heterogeneity, so no diffuse coda", "a linear filter of the source; nonlinear only in the medium's parameter"};
    return d;
  }

 private:
  Column column_;
  double f_, t0_, dt_;
  std::size_t n_;
};

}  // namespace physical_computing::geophysical
