// Thermohaline memory: the two-box overturning of Stommel in Cessi's reduction, a bistable store whose two states
// are a strong and a collapsed overturning, written by the freshwater forcing; and the double-diffusive instability
// of a stratified column, salt fingers and diffusive layering (substrates/fluids/README.md;
// _additions-monograph-fluids.md).
//
// The substrate. Two well-mixed boxes of seawater exchange water through an overturning driven by their density
// difference; temperature is restored fast, salinity slowly, and a freshwater flux p pushes the salinity difference
// y. In the overturning's thermal mode (small y) the flow is strong; in its haline mode (y near and past 1) it is
// weak and reversed in sense. Between two folds both modes are stable, so the box pair holds one bit, written by
// taking p beyond a fold and read from y. The monograph's chapter 20 (the section on the Cessi–Stommel bifurcation,
// its theorem on the saddle-node hysteresis envelope and critical slowing down, and the proposition on bifurcation,
// noise-induced and rate-induced tipping) and its EC3 suite (μ² = 6.2) are the source; the model is the standard
// one, so it is implemented as the monograph states it.
//
// The model (Stommel 1961, Tellus 13; in the nondimensional form of Cessi 1994, J. Phys. Oceanogr. 24):
//   dy/dt = p − y [1 + μ² (1 − y)²] + σ ξ(t),   ⟨ξ(t) ξ(t′)⟩ = δ(t − t′),
// time in the slow salinity-restoring unit (`time_unit` seconds, declared), y and p nondimensional, μ² the ratio
// of the advective to the diffusive exchange, σ the noise of the freshwater forcing.
//
// Closed forms, with P(y) = y [1 + μ² (1 − y)²] the curve of equilibria:
// - the box pair is bistable iff μ² > 3; at μ² = 3 the folds meet in a cusp at (y, p) = (2/3, 8/9);
// - the folds lie at y_tip,rec = (2 ∓ √(1 − 3/μ²))/3, at the forcings p₊ = P(y_tip) (the thermal mode collapses)
//   and p₋ = P(y_rec) (the haline mode recovers); the loop's width is p₊ − p₋ = (4μ²/27)(1 − 3/μ²)^{3/2};
// - an equilibrium relaxes at λ = P′(y) = 1 + μ²(1 − y)(1 − 3y); near the collapse λ ~ √(4μ² s (p₊ − p)),
//   s = √(1 − 3/μ²), and the linearised stationary variance σ²/(2λ) grows as (p₊ − p)^{−1/2} (critical slowing down);
// - the barrier of U(y) = −p y + y²/2 + μ²(y²/2 − 2y³/3 + y⁴/4) between the thermal mode and the saddle, and
//   Kramers's rate of a noise-induced collapse √(U″(y_s)|U″(y_u)|)/(2π) e^{−2ΔU/σ²}; near the fold
//   ΔU ≈ (4√2/3) |P″(y_tip)|^{−1/2} (p₊ − p)^{3/2};
// - a ramp of p at rate r passes the fold by Δp* = z₁ (r²/K)^{1/3}, K = |P″(y_tip)|/2 = μ² s, before the state
//   leaves (the slow passage through a fold, as for the Coandă flip-flop; z₁ the first zero of Ai(−s)).
//
// Double diffusion. A column with mean gradients T̄_z, S̄_z, perturbations ∝ e^{σt + i k·x}, K² = k_h² + m²,
// σ̂ = σ/(κ_T K²), Pr = ν/κ_T, τ = κ_S/κ_T, the density ratio R_ρ = α T̄_z/(β S̄_z) and Λ = g α T̄_z k_h²/(κ_T² K⁶):
//   σ̂³ + (Pr + 1 + τ) σ̂² + [Pr + τ + Pr τ + Λ (1 − R_ρ⁻¹)] σ̂ + Pr τ + Λ (τ − R_ρ⁻¹) = 0
// (the linearised non-rotating Boussinesq equations; Stern 1960, Tellus 12; Baines and Gill 1969, J. Fluid Mech. 37;
// the monograph's eq:ch20_dd_cubic). Salt fingers (Λ > 0) grow, monotonically, for some wavenumber iff
// 1 < R_ρ < 1/τ, from Λ_c = Pr τ/(R_ρ⁻¹ − τ); diffusive layering (Λ < 0) is overstable iff
// (Pr + τ)/(Pr + 1) < R_ρ < 1, from the Routh–Hurwitz boundary a₂a₁ = a₀. growth() solves the cubic by the
// eigenvalues of its companion matrix.
//
// Integrators: the classical fourth-order Runge–Kutta method without noise; Euler and Maruyama's scheme with it
// (its stationary variance for the linearised dynamics is σ²/(2λ(1 − λh/2)), stationary_variance_scheme()). Noise
// from calx's keyed streams.
//
// Limits: two boxes, temperature restored instantly (Cessi's limit), a constant μ², white noise; the double-
// diffusive analysis is linear, unbounded and non-rotating, without staircases. The same reduced law is held, as a
// climate model, by domains/climate's overturning module (climate/overturning/overturning.hpp); this domain may
// not depend on that one, so the law is written again here and the duplication is left to the author to resolve.
//
// Checks: substrates/fluids/tests/check_thermohaline.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigenvalues.hpp>
#include <calx/random/stream.hpp>

#include <physical_computing/fluids/coanda.hpp>  // airy_first_zero
#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

class ThermohalineBoxes final : public runtime::Backend {
 public:
  struct Parameters {
    double coupling = 6.2;   // μ² (EC3, declared)
    double noise = 0;        // σ
    double step = 0.01;      // the integrator's step, nondimensional time
    double time_unit = 1;    // s per unit of time (declared)
  };

  ThermohalineBoxes() : ThermohalineBoxes(Parameters{}) {}
  explicit ThermohalineBoxes(Parameters p) : p_(p) {
    if (!(p_.coupling > 0) || !(p_.noise >= 0) || !(p_.step > 0) || !(p_.time_unit > 0))
      throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes: positive coupling, step and time unit, non-negative noise");
    reset(0);
  }

  const Parameters& parameters() const { return p_; }
  double mu2() const { return p_.coupling; }

  // The curve of equilibria and its derivatives.
  double equilibrium_forcing(double y) const { return y * (1 + mu2() * (1 - y) * (1 - y)); }       // P(y)
  double relaxation_rate(double y) const { return 1 + mu2() * (1 - y) * (1 - 3 * y); }             // P′(y)
  double curvature(double y) const { return mu2() * (6 * y - 4); }                                 // P″(y)
  double drift(double y, double forcing) const { return forcing - equilibrium_forcing(y); }
  double potential(double y, double forcing) const {
    return -forcing * y + 0.5 * y * y + mu2() * (0.5 * y * y - 2.0 / 3 * y * y * y + 0.25 * y * y * y * y);
  }

  bool bistable() const { return mu2() > 3; }
  double fold_spread() const { return std::sqrt(1 - 3 / mu2()); }  // s
  double tipping_state() const { require_bistable(); return (2 - fold_spread()) / 3; }
  double recovery_state() const { require_bistable(); return (2 + fold_spread()) / 3; }
  double tipping_forcing() const { return equilibrium_forcing(tipping_state()); }    // p₊
  double recovery_forcing() const { return equilibrium_forcing(recovery_state()); }  // p₋
  double hysteresis_width() const { require_bistable(); return 4 * mu2() / 27 * std::pow(1 - 3 / mu2(), 1.5); }

  // The equilibria at forcing p, in increasing y: the real roots of μ²y³ − 2μ²y² + (μ² + 1)y − p.
  std::vector<double> equilibria(double forcing) const {
    calx::linalg::Matrix c(3);
    c(0, 0) = 2, c(0, 1) = -(mu2() + 1) / mu2(), c(0, 2) = forcing / mu2();
    c(1, 0) = 1, c(2, 1) = 1;
    std::vector<double> r;
    for (auto z : calx::linalg::eigenvalues(c))
      if (std::fabs(z.imag()) <= 1e-9 * (1 + std::fabs(z.real()))) r.push_back(polish(z.real(), forcing));
    std::sort(r.begin(), r.end());
    return r;
  }
  // The thermal mode at forcing p (the smallest equilibrium), when it exists below the fold.
  double thermal_mode(double forcing) const {
    const auto e = equilibria(forcing);
    if (e.empty() || e.front() > tipping_state()) throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes::thermal_mode: past the collapse");
    return e.front();
  }

  // Critical slowing down: the rate's asymptote near p₊, the linearised variance, and the scheme's.
  double slowing_asymptote(double forcing) const { return std::sqrt(4 * mu2() * fold_spread() * (tipping_forcing() - forcing)); }
  double stationary_variance(double forcing) const { return p_.noise * p_.noise / (2 * relaxation_rate(thermal_mode(forcing))); }
  double stationary_variance_scheme(double forcing) const {
    const double l = relaxation_rate(thermal_mode(forcing));
    return p_.noise * p_.noise / (2 * l * (1 - l * p_.step / 2));
  }

  // The barrier from the thermal mode to the saddle, its asymptote, and Kramers's rate of collapse.
  double barrier(double forcing) const {
    const auto e = equilibria(forcing);
    if (e.size() != 3) throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes::barrier: a bistable forcing");
    return potential(e[1], forcing) - potential(e[0], forcing);
  }
  double barrier_asymptote(double forcing) const {
    return 4 * std::sqrt(2.0) / 3 / std::sqrt(std::fabs(curvature(tipping_state()))) * std::pow(tipping_forcing() - forcing, 1.5);
  }
  double collapse_rate(double forcing) const {
    if (!(p_.noise > 0)) throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes::collapse_rate: noise");
    const auto e = equilibria(forcing);
    if (e.size() != 3) throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes::collapse_rate: a bistable forcing");
    return std::sqrt(relaxation_rate(e[0]) * std::fabs(relaxation_rate(e[1]))) / (2 * std::numbers::pi) * std::exp(-2 * barrier(forcing) / (p_.noise * p_.noise));
  }
  // How far a ramp of p at rate r passes p₊ before the thermal mode is left.
  double sweep_overshoot(double rate) const { return airy_first_zero * std::cbrt(rate * rate / (mu2() * fold_spread())); }

  // The state.
  double state() const { return y_; }
  void set_state(double y) { y_ = y; }
  double time() const override { return t_; }
  void run(double forcing, double duration) {
    if (duration < 0) throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes::run: a non-negative duration");
    const auto n = static_cast<std::size_t>(std::ceil(duration / p_.step - 1e-9));
    const double h = n ? duration / static_cast<double>(n) : 0;
    for (std::size_t i = 0; i < n; i++) advance(forcing, forcing, forcing, h);
  }
  // Run at constant forcing and record the state every `every` steps.
  std::vector<double> record(double forcing, std::size_t samples, std::size_t every = 1) {
    std::vector<double> out(samples);
    for (std::size_t k = 0; k < samples; k++) {
      for (std::size_t j = 0; j < every; j++) advance(forcing, forcing, forcing, p_.step);
      out[k] = y_;
    }
    return out;
  }
  // Ramp p linearly from `from` to `to` at rate r > 0; the forcing at which y first crosses 2/3 (the curve's point of
  // inflection, between the modes), or NaN.
  double sweep(double from, double to, double rate) {
    if (!(rate > 0)) throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes::sweep: a positive rate");
    const double dir = to > from ? 1 : -1, duration = std::fabs(to - from) / rate, mid = 2.0 / 3;
    const auto n = static_cast<std::size_t>(std::ceil(duration / p_.step));
    const double h = duration / static_cast<double>(n);
    for (std::size_t i = 0; i < n; i++) {
      const double f0 = from + dir * rate * h * static_cast<double>(i), before = y_ - mid;
      advance(f0, f0 + dir * rate * h / 2, f0 + dir * rate * h, h);
      const double after = y_ - mid;
      if (before * after <= 0 && before != 0) return f0 + dir * rate * h * before / (before - after);
    }
    return std::numeric_limits<double>::quiet_NaN();
  }

  // Double diffusion in a stratified column.
  struct DoubleDiffusion {
    double prandtl = 7.0;            // Pr = ν/κ_T (seawater, declared)
    double diffusivity_ratio = 0.01;  // τ = κ_S/κ_T (seawater, declared)

    // The three nondimensional growth rates σ̂ at buoyancy parameter Λ and density ratio R_ρ.
    std::vector<std::complex<double>> growth(double lambda, double density_ratio) const {
      const double Pr = prandtl, t = diffusivity_ratio, ir = 1 / density_ratio;
      calx::linalg::Matrix c(3);
      c(0, 0) = -(Pr + 1 + t), c(0, 1) = -(Pr + t + Pr * t + lambda * (1 - ir)), c(0, 2) = -(Pr * t + lambda * (t - ir));
      c(1, 0) = 1, c(2, 1) = 1;
      return calx::linalg::eigenvalues(c);
    }
    double largest_real_part(double lambda, double density_ratio) const {
      double m = -std::numeric_limits<double>::infinity();
      for (auto z : growth(lambda, density_ratio)) m = std::max(m, z.real());
      return m;
    }
    double finger_window_upper() const { return 1 / diffusivity_ratio; }                                     // R_ρ < 1/τ
    double diffusive_window_lower() const { return (prandtl + diffusivity_ratio) / (prandtl + 1); }          // R_ρ > (Pr + τ)/(Pr + 1)
    // The least Λ > 0 at which fingers grow, for 1 < R_ρ < 1/τ.
    double finger_onset(double density_ratio) const {
      const double ir = 1 / density_ratio;
      if (!(ir > diffusivity_ratio)) return std::numeric_limits<double>::infinity();
      return prandtl * diffusivity_ratio / (ir - diffusivity_ratio);
    }
    // The least |Λ| (Λ < 0) at which the diffusive column is overstable, for (Pr + τ)/(Pr + 1) < R_ρ < 1.
    double diffusive_onset(double density_ratio) const {
      const double Pr = prandtl, t = diffusivity_ratio, ir = 1 / density_ratio;
      const double den = (ir - t) - (Pr + 1 + t) * (ir - 1);
      if (!(den > 0)) return std::numeric_limits<double>::infinity();
      return ((Pr + 1 + t) * (Pr + t + Pr * t) - Pr * t) / den;
    }
  };

  // The Backend interface: one input, the freshwater forcing p; the reading, y.
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "thermohaline boxes";
    d.accepts = {tasks::Kind::phenomenon, tasks::Kind::function};
    d.inputs = {{"freshwater forcing p", "1 (nondimensional)"}};
    d.outputs = {{"salinity difference y", "1 (nondimensional)"}};
    d.time_scale = p_.time_unit / std::max(1e-12, std::fabs(relaxation_rate(y_)));
    d.materials.materials = {{"water", "the medium"}, {"sodium chloride", "the solute whose difference stores the state"}};
    d.model = "Stommel's two boxes in Cessi's reduction (Stommel 1961; Cessi 1994), with additive noise; double diffusion by the Boussinesq cubic (Baines and Gill 1969)";
    d.limits = {"two boxes, temperature restored instantly", "constant coupling, white noise", "double diffusion linear, unbounded, non-rotating"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, t_ = 0, y_ = 0;
    rng_ = calx::random::Stream(seed, 0x5A17u, 0, 0);
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes::apply: one input, the forcing");
    run(inputs[0], duration);
  }
  std::vector<double> read() const override { return {y_}; }
  runtime::Provenance provenance() const override {
    auto pr = simulator_provenance("thermohaline boxes", describe().model, seed_);
    pr.conditions = {{"coupling μ²", p_.coupling}, {"noise σ", p_.noise}};
    return pr;
  }

 private:
  void require_bistable() const {
    if (!bistable()) throw std::invalid_argument("physical_computing::fluids::ThermohalineBoxes: folds need μ² > 3");
  }
  double polish(double y, double forcing) const {  // two Newton steps on the cubic
    for (int k = 0; k < 2; k++) {
      const double d = relaxation_rate(y);
      if (d != 0) y -= (equilibrium_forcing(y) - forcing) / d;
    }
    return y;
  }
  void advance(double p0, double pm, double p1, double h) {
    if (p_.noise > 0) {
      y_ += h * drift(y_, p0) + p_.noise * std::sqrt(h) * rng_.normal();
    } else {
      const double k1 = drift(y_, p0), k2 = drift(y_ + 0.5 * h * k1, pm), k3 = drift(y_ + 0.5 * h * k2, pm), k4 = drift(y_ + h * k3, p1);
      y_ += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
    }
    t_ += h;
  }

  Parameters p_;
  double y_ = 0, t_ = 0;
  std::uint64_t seed_ = 0;
  calx::random::Stream rng_{0, 0x5A17u, 0, 0};
};

}  // namespace physical_computing::fluids
