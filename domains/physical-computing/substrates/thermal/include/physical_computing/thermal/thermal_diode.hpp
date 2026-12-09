// A thermal diode: a junction that carries more heat one way than the other, in two physical models
// (substrates/thermal/README.md, simulator 1; the monograph's ch. 13, Definition of the rectification ratio and
// the Kirchhoff-transform obstruction lemma).
//
// The lattice (Terraneo, Peyrard and Casati 2002, Phys. Rev. Lett. 88, 094302; Li, Wang and Casati 2004, Phys.
// Rev. Lett. 93, 184301). Two Frenkel–Kontorova segments, each a chain of unit masses with harmonic bonds k and
// a periodic on-site potential V/(2π)² (1 − cos 2πx), joined by a weak harmonic bond k_int; the end particles
// are held by Langevin baths at temperatures θ_L, θ_R (physis::statistical_mechanics heat_chains: BAOAB, the
// current from the baths' heat by batch means). The segments' phonon bands overlap when the stiffly pinned
// segment is hot and the softly pinned one cold, and part when the bias is reversed: the current rectifies. The
// parameters are Li, Wang and Casati's in their dimensionless units (V_L = 5, k_L = 1; V_R = 1, k_R = 0.2;
// k_int = 0.05; θ = k_B T in units of the lattice), the segments shortened to 16 sites each to fit a check's
// budget. Its harmonic counterpart (each potential replaced by its curvature at the bottom, κ = V/a²) carries
// exactly opposite currents under opposite biases whatever its asymmetry (the Green's function current is odd
// in θ_L − θ_R), so rectification is a property of the nonlinearity and not of the asymmetry alone.
//
// The bulk junction (Peyrard 2006, Europhys. Lett. 76, 49; Dames 2009, J. Heat Transfer 131, 061301). Two bars
// in series, lengths ℓ_A, ℓ_B, conductivities κ_A(T) = κ_A0 (T/T_ref)^{p_A}, κ_B(T) = κ_B0 (T/T_ref)^{p_B}, ends
// held at T_L and T_R. In each bar the Kirchhoff potential Θ(T) = ∫ κ dT is linear in x, so the steady current is
// J = (Θ_A(T_L) − Θ_A(T_i))/ℓ_A = (Θ_B(T_i) − Θ_B(T_R))/ℓ_B with the interface temperature T_i the root (by
// Brent) of their difference. When p_A = p_B the conductivity is separable, κ = f(x) g(T), and the monograph's
// lemma holds: J(T_R, T_L) = −J(T_L, T_R) exactly. When p_A ≠ p_B the junction rectifies. In either case
// ∂J/∂T_L > 0 (raising T_L raises Θ_A(T_L) and so J): a bulk conductor, separable or not, never shows negative
// differential thermal resistance.
//
// State and units. The lattice: positions, velocities, the baths' streams (calx keyed streams, reproducible by
// seed); dimensionless. The bulk junction: SI (W/(m K), m, K, W/m²); deterministic.
//
// Noise: the baths' thermal noise is part of the lattice model (it is what carries heat in), not a non-ideality
// that can be switched off; the bulk junction is deterministic.
//
// Limits. The lattice is one-dimensional, classical, short (16 + 16 sites; Li, Wang and Casati used longer
// segments and report that rectification falls with length), and in lattice units: it is the mechanism, not a
// device. The bulk junction ignores interface (Kapitza) resistance and the size effects of nanostructures, and
// takes power laws for κ(T).
//
// Checks: tests/check_thermal_diode.cpp.
#pragma once

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>

#include <calx/solvers/roots.hpp>

#include <physis/statistical_mechanics/heat_chains.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::thermal {

namespace sm = physis::statistical_mechanics;

// The two-segment Frenkel–Kontorova lattice between Langevin baths.
struct LatticeDiode {
  std::size_t sites_left = 16, sites_right = 16;
  double pinning_left = 5, bond_left = 1;      // V_L, k_L
  double pinning_right = 1, bond_right = 0.2;  // V_R, k_R
  double interface = 0.05;                     // k_int
  double friction = 1;                         // γ of both baths

  // The chain; with `harmonic`, each periodic potential replaced by its curvature κ = V/a² at the bottom.
  sm::OscillatorChain chain(bool harmonic = false) const {
    auto site = [&](double V) {
      sm::ChainSite s;
      if (harmonic) s.pin_harmonic = V;
      else s.pin_periodic = V;
      return s;
    };
    return sm::chain_of_segments({{sites_left, site(pinning_left), {bond_left, 0}}, {sites_right, site(pinning_right), {bond_right, 0}}}, {{interface, 0}});
  }

  struct Run {
    double relax = 4000, measure = 40000, step = 0.05;
    std::size_t batches = 20;
  };
  // The current from left to right with the left bath at θ_L and the right at θ_R, measured after a relaxation.
  sm::HeatCurrent current(double theta_left, double theta_right, std::uint64_t seed, Run run, bool harmonic = false) const {
    sm::LangevinChain c(chain(harmonic), {friction, friction, theta_left, theta_right}, seed);
    c.relax(run.relax, run.step);
    return c.measure(run.measure, run.step, run.batches);
  }
  // The harmonic counterpart's current, exactly (Green's function).
  double harmonic_current(double theta_left, double theta_right) const { return sm::harmonic_flux(chain(true), {friction, friction, theta_left, theta_right}); }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "thermal", d.substrate = "phononic thermal diode (two-segment Frenkel–Kontorova lattice)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"left bath temperature θ_L", "lattice units (k_B T)"}, {"right bath temperature θ_R", "lattice units (k_B T)"}};
    d.outputs = {{"heat current", "lattice units"}};
    d.materials.materials = {{"a crystalline lattice with two segments of different pinning", "the phonon bands that overlap or part"}};
    d.model = "two Frenkel–Kontorova segments between Langevin baths, BAOAB (Terraneo, Peyrard and Casati 2002; Li, Wang and Casati 2004)";
    d.limits = {"one dimension, classical, 16 + 16 sites", "dimensionless lattice units, not a device", "currents by batch means with their errors"};
    return d;
  }
};

// Two bars in series with power-law conductivities.
struct BulkJunction {
  double length_a = 1e-3, length_b = 1e-3;              // ℓ_A, ℓ_B, m
  double conductivity_a = 1, conductivity_b = 1;        // κ_A0, κ_B0 at T_ref, W/(m K)
  double exponent_a = 0, exponent_b = 0;                // p_A, p_B
  double reference_temperature = 300;                   // T_ref, K

  static double kirchhoff(double k0, double p, double Tref, double T) {
    if (std::fabs(p + 1) < 1e-12) return k0 * Tref * std::log(T / Tref);
    return k0 * Tref / (p + 1) * (std::pow(T / Tref, p + 1) - 1);
  }
  double theta_a(double T) const { return kirchhoff(conductivity_a, exponent_a, reference_temperature, T); }
  double theta_b(double T) const { return kirchhoff(conductivity_b, exponent_b, reference_temperature, T); }

  // (J, T_i): the steady current from the A end (at T_a) to the B end (at T_b), W/m², and the interface temperature.
  std::pair<double, double> current(double T_a, double T_b) const {
    if (!(T_a > 0 && T_b > 0 && length_a > 0 && length_b > 0 && conductivity_a > 0 && conductivity_b > 0)) throw std::invalid_argument("physical_computing::thermal::BulkJunction: positive temperatures, lengths and conductivities");
    if (T_a == T_b) return {0.0, T_a};
    auto f = [&](double Ti) { return (theta_a(T_a) - theta_a(Ti)) / length_a - (theta_b(Ti) - theta_b(T_b)) / length_b; };
    const double lo = std::fmin(T_a, T_b), hi = std::fmax(T_a, T_b);
    const auto root = calx::solvers::brent(f, lo, hi, 1e-13 * hi);
    return {(theta_a(T_a) - theta_a(root.x)) / length_a, root.x};
  }
  // The monograph's ratio (J₊ − |J₋|)/|J₋|, J₊ with the A end at T₀ + ΔT and J₋ with the B end there.
  double rectification(double T0, double dT) const {
    const double forward = current(T0 + dT, T0).first, reverse = std::fabs(current(T0, T0 + dT).first);
    return (forward - reverse) / reverse;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "thermal", d.substrate = "bulk thermal rectifier (two bars of different κ(T))";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"A end temperature", "K"}, {"B end temperature", "K"}};
    d.outputs = {{"heat current", "W/m^2"}, {"interface temperature", "K"}};
    d.materials.materials = {{"two solids whose conductivities change differently with temperature", "the bars"}};
    d.model = "steady Fourier conduction in two bars, Kirchhoff transform in each (Peyrard 2006; Dames 2009)";
    d.limits = {"no interface resistance", "power-law κ(T)", "steady state only"};
    return d;
  }
};

}  // namespace physical_computing::thermal
