// A viscous electron fluid in a graphene channel: the substrate of the author's "Gate-Array Viscous Graphene Fluid
// Chip" (manuscript "Towards programmable fluid computation", §10.2), modelled as far as linear transport carries.
//
// In clean graphene at 100–200 K electrons collide with each other over ℓ_ee, conserving momentum, much more often
// than they lose momentum to phonons and impurities over ℓ_mr; between the two lengths they flow as a viscous
// fluid (Gurzhi 1968, Sov. Phys. Usp. 11; Bandurin et al. 2016, Science 351; Polini and Geim 2020, Phys. Today; all
// written from memory). Steady, linear, along a channel of width W driven by a field E, the drift velocity obeys
// the Stokes–Ohm (Brinkman) equation
//
//   η u'' − (n m/τ) u + n e E = 0,  u(±W/2) = 0,  η = n m ν,  ν = v_F ℓ_ee/4,  τ = ℓ_mr/v_F,
//
// whose solution is u(y) = (eEτ/m) (1 − cosh(y/D)/cosh(W/(2D))) with the Gurzhi length D = √(ν τ), and whose
// resistivity is ρ = ρ_D / (1 − (2D/W) tanh(W/(2D))), ρ_D = m/(n e² τ) (Drude's). Its limits: Drude's for D ≪ W,
// Poiseuille's ρ = 12 m ν/(n e² W²) for D ≫ W. Because ν falls as ℓ_ee does (ℓ_ee ∝ T⁻² for electron–electron
// collisions), the viscous resistivity falls as the temperature rises: the Gurzhi effect; ρ rises with ν at every
// W and τ (checked). The energy the field puts in, E j W per unit length, leaves by viscous shear η ∫u'² and by
// momentum relaxation (n m/τ) ∫u² (an identity of the equation, checked by quadrature). Graphene's carriers are
// massless Dirac fermions: the hydrodynamic mass is m = ħ k_F/v_F with k_F = √(4π n/g), g = 4 (spin and valley).
//
// Through a slit of width w in a wall the viscous conductance is G_v = π n² e² w²/(32 η) (Hasimoto's 1958 Stokes
// flow through a slit, per unit depth, carried to electrons by Guo et al. 2017, PNAS 114; written from memory); the
// ballistic (Sharvin) conductance counts the slit's transverse modes, G_b = (g e²/h) k_F w/π. The viscous one
// grows as w² and passes the ballistic one beyond w* = 32 g η k_F/(π² n² h): the super-ballistic regime the
// manuscript invokes. The manuscript writes G_b with 2e²/h, which omits graphene's valley degeneracy (g = 4): its
// ballistic conductance is half the true one (reported, with the true crossover width).
//
// An operation's energy is the Joule heat V²/R over a clock period for a signal V across the channel (R = ρ L/W),
// and its cooling is computer/wallplug.hpp's lift_work at the operating temperature, so that a claim of energy per
// operation can be put on the wall-plug account. No noise (the Johnson floor 4 k_B T per unit SNR per sample is
// stated, not simulated). Declared values (the manuscript's, or typical, written from memory): n = 10¹⁶ m⁻² (10¹²
// cm⁻²), v_F = 10⁶ m/s, ℓ_ee = 100 nm (its 50–150 nm), ℓ_mr = 2 µm (its "≳ 2–5 µm"), W = L = 1 µm, 150 K.
// Constants: the SI's defining e, h, k_B. Limits: linear response (no (u·∇)u, no Hall viscosity, no magnetic
// field), no-slip walls (diffuse walls give a slip length ~ ℓ_ee, not modelled), a single carrier type (not the
// Dirac point's two-fluid regime), one dimension across the channel; the slit's G_v is Stokes's, not computed from
// the electron equation here. Checks: tests/check_electron_fluid.cpp (the channel also against physis's lattice
// Boltzmann method, as an independent solution).
#pragma once

#include <cmath>
#include <stdexcept>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

namespace electron_constants {
inline constexpr double charge = 1.602176634e-19;   // C (SI defining constant)
inline constexpr double planck = 6.62607015e-34;    // J s (SI defining constant)
inline constexpr double boltzmann = 1.380649e-23;   // J/K (SI defining constant)
inline constexpr double pi = 3.14159265358979323846;
inline constexpr double hbar = planck / (2 * pi);
}  // namespace electron_constants

struct ElectronFluidOptions {
  double density = 1e16;          // n, m⁻²
  double fermi_velocity = 1e6;    // v_F, m/s
  double degeneracy = 4;          // g, spin × valley
  double ee_length = 100e-9;      // ℓ_ee, m
  double mr_length = 2e-6;        // ℓ_mr, m
  double width = 1e-6;            // W, m
  double length = 1e-6;           // L, m
  double temperature = 150;       // K
};

class ElectronFluid {
 public:
  explicit ElectronFluid(const ElectronFluidOptions& o = {}) : o_(o) {
    if (!(o.density > 0) || !(o.fermi_velocity > 0) || !(o.degeneracy > 0) || !(o.ee_length > 0) || !(o.mr_length > 0) || !(o.width > 0) || !(o.length > 0) ||
        !(o.temperature > 0))
      throw std::invalid_argument("physical_computing::fluids::ElectronFluid: positive density, velocities, lengths and temperature");
  }
  double fermi_wavenumber() const { return std::sqrt(4 * electron_constants::pi * o_.density / o_.degeneracy); }
  double mass() const { return electron_constants::hbar * fermi_wavenumber() / o_.fermi_velocity; }
  double viscosity() const { return o_.fermi_velocity * o_.ee_length / 4; }  // ν, m²/s
  double dynamic_viscosity() const { return o_.density * mass() * viscosity(); }  // η, kg/s (two-dimensional)
  double relaxation_time() const { return o_.mr_length / o_.fermi_velocity; }
  double gurzhi_length() const { return std::sqrt(viscosity() * relaxation_time()); }
  double drude_resistivity() const {
    const double e = electron_constants::charge;
    return mass() / (o_.density * e * e * relaxation_time());
  }
  double poiseuille_resistivity() const {
    const double e = electron_constants::charge;
    return 12 * mass() * viscosity() / (o_.density * e * e * o_.width * o_.width);
  }
  // The channel's sheet resistivity (Ω per square).
  double resistivity() const {
    const double x = o_.width / (2 * gurzhi_length());
    return drude_resistivity() / (1 - std::tanh(x) / x);
  }
  double resistance() const { return resistivity() * o_.length / o_.width; }
  // The drift velocity across the channel under a field E (y from the centre line).
  double velocity(double y, double field) const {
    const double D = gurzhi_length();
    return electron_constants::charge * field * relaxation_time() / mass() * (1 - std::cosh(y / D) / std::cosh(o_.width / (2 * D)));
  }
  double velocity_gradient(double y, double field) const {
    const double D = gurzhi_length();
    return -electron_constants::charge * field * relaxation_time() / mass() * std::sinh(y / D) / (D * std::cosh(o_.width / (2 * D)));
  }
  // The time momentum takes to diffuse across the channel, W²/ν.
  double momentum_time() const { return o_.width * o_.width / viscosity(); }

  // Sharvin's ballistic conductance and the viscous slit conductance of an aperture of width w.
  double sharvin_conductance(double w) const {
    const double e = electron_constants::charge;
    return o_.degeneracy * e * e / electron_constants::planck * fermi_wavenumber() * w / electron_constants::pi;
  }
  double slit_conductance(double w) const {
    const double e = electron_constants::charge;
    return electron_constants::pi * o_.density * o_.density * e * e * w * w / (32 * dynamic_viscosity());
  }
  double superballistic_width() const {
    const double pi = electron_constants::pi;
    return 32 * o_.degeneracy * dynamic_viscosity() * fermi_wavenumber() / (pi * pi * o_.density * o_.density * electron_constants::planck);
  }

  // The Joule heat of one operation: a signal V across the channel for one clock period.
  double operation_energy(double signal, double period) const { return signal * signal / resistance() * period; }
  // Johnson's floor: the energy per sample to read a signal at a power signal-to-noise ratio snr, 4 k_B T snr.
  double johnson_floor(double snr) const { return 4 * electron_constants::boltzmann * o_.temperature * snr; }
  // Its wall-plug account: the core's Joule heat and the work of lifting it from T to the room at a declared
  // fraction of Carnot (the other boundaries left to the caller, and reported missing).
  computer::WallPlugAccount account(double signal, double period, double room, double fraction_of_carnot) const {
    computer::WallPlugAccount a;
    const double q = operation_energy(signal, period);
    a.add({"Joule heat of the channel", computer::Boundary::core, q, computer::Basis::derived, "Stokes–Ohm channel (electron_fluid.hpp)"});
    a.add({"refrigeration to the operating temperature", computer::Boundary::cooling, computer::lift_work(q, o_.temperature, room, fraction_of_carnot),
           computer::Basis::derived, "Carnot at a declared fraction (wallplug.hpp)"});
    return a;
  }
  const ElectronFluidOptions& options() const { return o_; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "viscous electron fluid in a graphene channel (Stokes–Ohm transport)";
    d.accepts = {tasks::Kind::function, tasks::Kind::filter};
    d.inputs = {{"voltage across the channel", "V"}};
    d.outputs = {{"current", "A"}};
    d.time_scale = momentum_time();
    d.materials.materials = {{"graphene", "the channel"}, {"hexagonal boron nitride", "the encapsulation"}, {"gold", "the contacts and gates"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.materials.operating_temperature = o_.temperature;
    d.model = "Stokes–Ohm (Brinkman) channel flow of the electron fluid (Gurzhi 1968; Polini and Geim 2020); Hasimoto's slit; Sharvin's contact";
    d.limits = {"linear response", "no Hall viscosity or magnetic field", "no-slip walls", "one carrier type", "the slit's conductance is Stokes's"};
    return d;
  }

 private:
  ElectronFluidOptions o_;
};

}  // namespace physical_computing::fluids
