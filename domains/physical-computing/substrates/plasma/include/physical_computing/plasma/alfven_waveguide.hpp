// A magnetic flux tube as a waveguide for shear Alfvén waves: the "Alfvén waveguide" of *Emerging Computing for
// Climate Changes* (ch. 59), with the toroidal Alfvén continuum, its gap, and the vacuum's attenuation of a mode's
// field on its way to the coils at the wall.
//
// The model.
// - Along a straight uniform field B a shear Alfvén wave travels at v_A = B/√(μ₀ρ) without dispersion (its group
//   velocity is v_A along B whatever the wavevector), so a tube of field lines carries a disturbance as a delay line.
//   Where the density varies along the tube the wave obeys ρ(z) ξ_tt = (B²/μ₀) ξ_zz, a layered medium of impedance
//   Z = B√(ρ/μ₀) (physis::continuum::magnetohydrodynamics, alfven_line()); the tube is cut into segments of uniform
//   density. Its ends are line-tied (ξ = 0, footpoints held by a dense conductor: a coronal loop's photosphere, a
//   divertor plate) or, for a delay line, absorbing. Eigenfrequencies come from the propagator (exact for the
//   piecewise-uniform tube), signals from physis's exact Goupillaud lattice (each segment rounded to a whole number
//   of steps, the rounding reported).
// - In a torus of major radius R₀ with safety factor q(r), a mode e^{i(mθ − nφ)} has k_∥ = (n − m/q)/R₀ and the
//   shear Alfvén continuum ω_A(r) = |k_∥(r)| v_A(r) (e.g. Wesson 2011, Tokamaks, 4th ed., ch. 6). The continua of m
//   and m + 1 cross where q = (2m + 1)/(2n), at ω = v_A/(2qR₀); toroidal coupling opens a gap there, of relative
//   width about 2ε = 2r/R₀, in which toroidal Alfvén eigenmodes live (Cheng, Chen and Chance 1985, Ann. Phys. 161,
//   21–47). continuum_crossing() finds the crossing; tae_frequency() is the closed form.
// - Outside the plasma the perturbed field is a vacuum field, −∇χ with ∇²χ = 0; in a cylinder χ ∝ r^{−m} sin mθ, so
//   the poloidal field falls as r^{−(m+1)} from the plasma edge to the coils (vacuum_attenuation()).
//
// State and parameters in SI: B (T), densities (kg/m³), lengths (m), times (s). Noise: none; the medium is linear
// and lossless.
//
// Limits: ideal MHD (no resistivity, no kinetic effects, no phase mixing across field lines); a uniform field along
// a straight tube (no flux-tube expansion); the continuum and the gap in the large-aspect-ratio estimate; a
// cylindrical vacuum. Checks: tests/check_alfven_waveguide.cpp.
#pragma once

#include <cmath>
#include <functional>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

#include <calx/solvers/roots.hpp>
#include <physis/continuum/layered_waves.hpp>
#include <physis/continuum/magnetohydrodynamics.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::plasma {

class AlfvenWaveguide {
 public:
  AlfvenWaveguide(std::span<const double> lengths, std::span<const double> densities, double B)
      : line_(physis::continuum::alfven_line(lengths, densities, B)) {}

  const std::vector<physis::continuum::Layer>& segments() const { return line_; }
  double transit_time() const { return physis::continuum::alfven_transit_time(line_); }

  // Angular eigenfrequencies of the line-tied tube below omega_max (rad/s).
  std::vector<double> eigenfrequencies(double omega_max) const {
    return physis::continuum::eigenfrequencies(line_, physis::continuum::End::fixed, physis::continuum::End::fixed, omega_max);
  }

  // The amplitude of the first arrival at the far end per unit amplitude launched, for a wave launched into the
  // first segment: the product of the interfaces' transmission coefficients.
  double direct_transmission() const {
    double t = 1;
    for (std::size_t i = 0; i + 1 < line_.size(); i++) t *= physis::continuum::interface_transmission(line_[i].impedance(), line_[i + 1].impedance());
    return t;
  }

  // The velocity at the far end of the tube, absorbing at both ends, for a traction history `force` (Pa, one value
  // per step dt) applied at the near end: the tube as a delay line, by the exact lattice.
  std::vector<double> delay_line(std::span<const double> force, double dt, std::size_t steps) const {
    physis::continuum::LayeredLattice lat(line_, dt, physis::continuum::LayeredLattice::Boundary::absorbing, physis::continuum::LayeredLattice::Boundary::absorbing);
    rounding_ = lat.rounding_error();
    std::vector<double> out(steps);
    for (std::size_t k = 0; k < steps; k++) {
      lat.step(k < force.size() ? force[k] : 0.0);
      out[k] = lat.bottom_velocity();
    }
    return out;
  }
  double rounding_error() const { return rounding_; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "plasma", d.substrate = "magnetic flux tube as an Alfvén waveguide";
    d.accepts = {tasks::Kind::filter};
    d.inputs = {{"transverse force at one footpoint", "Pa"}};
    d.outputs = {{"transverse velocity at the other footpoint", "m/s"}};
    d.time_scale = transit_time();
    d.materials.materials = {{"helium", "cryogenics of a laboratory device's coils"}, {"niobium", "superconducting coils"}};
    d.materials.hazards = {"none in a natural tube (corona, magnetosphere); a laboratory plasma has its device's hazards"};
    d.materials.vacuum = true;
    d.model = "shear Alfvén waves along a uniform field with density varying along the tube (physis::continuum::magnetohydrodynamics, layered_waves)";
    d.limits = {"ideal MHD", "uniform field, straight tube", "no phase mixing across field lines", "lossless"};
    return d;
  }

 private:
  std::vector<physis::continuum::Layer> line_;
  mutable double rounding_ = 0;
};

// The poloidal field's attenuation from radius r_s to r_w in a cylindrical vacuum, (r_s/r_w)^{m+1}.
inline double vacuum_attenuation(int m, double r_s, double r_w) { return std::pow(r_s / r_w, m + 1); }

// The toroidal Alfvén eigenmode's frequency at the crossing q = (2m + 1)/(2n): v_A/(2 q R₀) (rad/s).
inline double tae_frequency(double vA, int m, int n, double R0) {
  const double q = (2.0 * m + 1) / (2.0 * n);
  return vA / (2 * q * R0);
}

struct ContinuumCrossing {
  double radius = std::numeric_limits<double>::quiet_NaN(), q = 0, omega = 0;
};

// Where the shear Alfvén continua of (m, n) and (m + 1, n) cross, for a monotonic q(r) and a v_A(r) on (0, a).
inline ContinuumCrossing continuum_crossing(const std::function<double(double)>& q, const std::function<double(double)>& vA, int m, int n, double R0, double a) {
  auto kpar = [&](int mm, double r) { return (n - mm / q(r)) / R0; };
  auto f = [&](double r) { return std::fabs(kpar(m, r)) - std::fabs(kpar(m + 1, r)); };
  ContinuumCrossing out;
  const int samples = 4000;
  double r0 = a * 1e-6, f0 = f(r0);
  for (int i = 1; i <= samples; i++) {
    const double r1 = a * i / double(samples), f1 = f(r1);
    if ((f0 < 0) != (f1 < 0)) {
      out.radius = calx::solvers::brent(f, r0, r1, 1e-15 * a).x;
      out.q = q(out.radius);
      out.omega = std::fabs(kpar(m, out.radius)) * vA(out.radius);
      return out;
    }
    r0 = r1, f0 = f1;
  }
  return out;
}

}  // namespace physical_computing::plasma
