#pragma once
// physical_computing::spintronics: a skyrmion racetrack, bits as the presence of skyrmions in the slots of a track
// (the monograph's ch. 35).
//
// The substrate. A magnetic multilayer (Pt/Co/Ir) on a heavy metal; a Néel skyrmion is a particle-like texture of
// the magnetisation stabilised by the Dzyaloshinskii–Moriya interaction. A track of width w carries skyrmions in
// slots set by notches every d along it; a current in the heavy metal pushes them by spin–orbit torque, and a
// pulse of the right length shifts every skyrmion by one slot: a shift register whose bits are presence and
// absence (Fert, Cros and Sampaio 2013).
//
// The model. Each skyrmion is a rigid texture moving by Thiele's equation, α D v + G ẑ × v = F (Thiele 1973; physis
// electromagnetism: ThieleTexture, RK4):
// - its profile is the 360° wall θ(r) = 2 atan(sinh(R/Δ)/sinh(r/Δ)) of radius R and wall width Δ (Romming et al.
//   2015); G = 4π Q M_s t/γ with Q = −1, and D = (M_s t/γ) π ∫ (θ'² + sin²θ/r²) r dr, both by quadrature (physis);
// - the force of the damping-like spin–orbit torque of a current density J along x, with spin polarisation along
//   y, is F_x = (ħ θ_SH J/(2e)) π |∫₀^∞ (r θ' + sin θ cos θ) dr| (the Thiele projection of the torque on the
//   Néel profile, derived in the theory of the family's README; its sign is taken along +x for J > 0);
// - the notches are the potential U_pin(x) = (V₀/2)(1 − cos 2πx/d), whose greatest restoring force is
//   F_c = π V₀/d; the edges repel by U_edge(y) = U₀ [e^{−(y_e − y)/ℓ} + e^{−(y_e + y)/ℓ}], y_e = w/2 − R, and a
//   skyrmion whose centre reaches |y| = y_e touches the edge and is annihilated.
// Closed forms of the model, held by the checks:
// - a free skyrmion (no edges, no notches) moves at the Hall angle tan θ_H = −G/(α D);
// - guided by the edge, its steady velocity is F/(α D) along the track (faster than free, by 1 + G²/(α D)²), at the
//   y* where F_edge(y*) = G F/(α D); it is annihilated once F exceeds F_max = α D |F_edge(y_e)|/|G|;
// - on notches without edges the motion is Adler's equation with friction (α²D² + G²)/(α D), so a slot takes
//   T = ((α²D² + G²)/(α D)) d / √(F² − F_c²);
// - at rest the notches hold a skyrmion against any F < F_c, with or without edges.
// Energy: the Joule heat of the heavy metal over one slot, ρ J² (w t_HM d) t_pulse.
// State: the skyrmions' positions (m) and whether each lives. Parameters (SkyrmionTrackParameters) in SI: the
// material is the monograph's table (ch. 35: Pt/Co/Ir, M_s = 950 kA/m, α = 0.08); the radius, the wall width, the
// spin Hall angle, the heavy metal's thickness and resistivity, the notches and the edges are declared, and the
// notches' depth V₀ is set to 40 k_B T at 300 K for retention.
// Noise: none (thermal hopping over the notches is not modelled). Integrator: RK4 (physis), the step a fraction of
// the fastest relaxation rate at the edge.
// Limits: rigid skyrmions (no breathing, no deformation near the edge), no forces between skyrmions (slots far
// apart compared with their range), no thermal diffusion or hopping, no inertia, a phenomenological edge.
// Checks: tests/check_skyrmion_track.cpp.

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

#include "calx/quadrature/gauss_kronrod.hpp"
#include "calx/solvers/roots.hpp"
#include "physical_computing/runtime/backend.hpp"
#include "physis/electromagnetism/magnetisation.hpp"
#include "physis/units/constants.hpp"

namespace physical_computing::spintronics {

struct SkyrmionTrackParameters {
  double saturation_magnetisation = 9.5e5;  // A/m, Pt/Co/Ir (monograph ch. 35)
  double damping = 0.08;                    // α, Pt/Co/Ir (monograph ch. 35)
  double thickness = 1e-9;                  // magnetic layer, m, declared
  double radius = 15e-9;                    // R, m, declared
  double wall_width = 5e-9;                 // Δ, m, declared
  double spin_hall_angle = 0.1;             // θ_SH, declared
  double heavy_metal_thickness = 5e-9;      // t_HM, m, declared
  double heavy_metal_resistivity = 2.5e-7;  // ρ, Ω m, declared
  double width = 100e-9;                    // w, m, declared
  double slot = 50e-9;                      // d, m, declared
  double notch_depth = 40 * physis::units::si::boltzmann * 300;  // V₀, J: 40 k_B T at 300 K, declared
  double edge_energy = 5e-19;               // U₀, J, declared
  double edge_range = 3e-9;                 // ℓ, m, declared
  double gyromagnetic_ratio = physis::electromagnetism::si::electron_gyromagnetic_ratio;
};

struct Skyrmion {
  double x = 0, y = 0;
  bool alive = true;
};

class SkyrmionTrack {
 public:
  explicit SkyrmionTrack(SkyrmionTrackParameters p = {}) : p_(p) {
    if (!(p_.saturation_magnetisation > 0 && p_.damping > 0 && p_.thickness > 0 && p_.radius > 0 && p_.wall_width > 0 && p_.width > 2 * p_.radius &&
          p_.slot > 0 && p_.notch_depth >= 0 && p_.edge_energy > 0 && p_.edge_range > 0))
      throw std::invalid_argument("physical_computing::spintronics::SkyrmionTrack: positive parameters and a track wider than a skyrmion");
    const double rmax = p_.radius + 40 * p_.wall_width;
    auto th = [this](double r) { return theta(r); };
    auto dth = [this](double r) { return dtheta(r); };
    charge_ = physis::electromagnetism::axisymmetric_charge(th, dth, rmax);
    dissipation_ = physis::electromagnetism::axisymmetric_dissipation(th, dth, rmax);
    const double unit = p_.saturation_magnetisation * p_.thickness / p_.gyromagnetic_ratio;
    G_ = physis::electromagnetism::gyrocoupling(std::round(charge_), p_.saturation_magnetisation, p_.thickness, p_.gyromagnetic_ratio);
    aD_ = p_.damping * dissipation_ * unit;
    profile_integral_ = std::numbers::pi * std::fabs(calx::quadrature::integrate(
                                                [&](double r) { return r * dtheta(r) + std::sin(theta(r)) * std::cos(theta(r)); }, 0.0, rmax, 1e-30, 1e-12, 4000)
                                                .value);
  }

  const SkyrmionTrackParameters& parameters() const { return p_; }
  // The profile and its derivative.
  double theta(double r) const { return 2 * std::atan(std::sinh(p_.radius / p_.wall_width) / std::sinh(std::max(r, 1e-300) / p_.wall_width)); }
  double dtheta(double r) const {
    const double S = std::sinh(p_.radius / p_.wall_width), a = std::max(r, 1e-300) / p_.wall_width;
    const double sh = std::sinh(a);
    return -2 * S * std::cosh(a) / (p_.wall_width * (sh * sh + S * S));
  }
  double charge() const { return charge_; }
  double dissipation_factor() const { return dissipation_; }  // D in units of M_s t/γ
  double gyrocoupling() const { return G_; }                  // G, N s/m
  double damped_dissipation() const { return aD_; }           // α D, N s/m
  double profile_integral() const { return profile_integral_; }  // π |∫ (rθ' + sinθ cosθ) dr|, m
  // The spin–orbit torque's force for a current density J (A/m²), N.
  double sot_force(double J) const {
    return physis::electromagnetism::si::reduced_planck * p_.spin_hall_angle * J / (2 * physis::units::si::elementary_charge) * profile_integral_;
  }
  double current_for_force(double F) const { return F / sot_force(1.0); }

  // Forces of the notches and the edges, N.
  double pinning_force(double x) const {
    return -p_.notch_depth * std::numbers::pi / p_.slot * std::sin(2 * std::numbers::pi * x / p_.slot);
  }
  double depinning_force() const { return std::numbers::pi * p_.notch_depth / p_.slot; }  // F_c
  double annihilation_line() const { return 0.5 * p_.width - p_.radius; }                  // y_e
  double edge_force(double y) const {
    const double ye = annihilation_line(), l = p_.edge_range;
    return -(p_.edge_energy / l) * (std::exp(-(ye - y) / l) - std::exp(-(ye + y) / l));
  }

  // Closed forms.
  double hall_angle() const { return physis::electromagnetism::hall_angle(G_, aD_); }
  double edge_velocity(double F) const { return F / aD_; }
  double edge_position(double F) const {
    const double target = G_ * F / aD_, ye = annihilation_line();
    if (std::fabs(target) >= std::fabs(edge_force(ye))) throw std::invalid_argument("physical_computing::spintronics::SkyrmionTrack::edge_position: beyond annihilation");
    return calx::solvers::brent([&](double y) { return edge_force(y) - target; }, -ye, ye, 1e-22).x;
  }
  double annihilation_force() const { return aD_ * std::fabs(edge_force(annihilation_line())) / std::fabs(G_); }
  double free_washboard_period(double F) const {
    const double Fc = depinning_force();
    if (!(std::fabs(F) > Fc)) throw std::invalid_argument("physical_computing::spintronics::SkyrmionTrack::free_washboard_period: F beyond F_c");
    return (aD_ * aD_ + G_ * G_) / aD_ * p_.slot / std::sqrt(F * F - Fc * Fc);
  }
  // A step small against the fastest relaxation at the annihilation line, s.
  double stable_step() const {
    const double kappa = p_.edge_energy / (p_.edge_range * p_.edge_range) + 4 * std::numbers::pi * std::numbers::pi * p_.notch_depth / (2 * p_.slot * p_.slot);
    return 0.3 * (aD_ * aD_ + G_ * G_) / (kappa * std::hypot(aD_, G_));
  }

  // Moves the skyrmions for `duration` under a drive force F along x; edges and notches can be switched off.
  void evolve(std::vector<Skyrmion>& sk, double F, double duration, bool edges = true, bool notches = true, double step = 0) const {
    const double dt0 = step > 0 ? step : stable_step();
    const long n = std::max(1L, static_cast<long>(std::ceil(duration / dt0)));
    const double dt = duration / n;
    const double ye = annihilation_line();
    for (auto& s : sk) {
      if (!s.alive) continue;
      physis::electromagnetism::ThieleTexture tex{G_, aD_, {s.x, s.y}, 0};
      auto force = [&](double x, double y, double) {
        return std::array<double, 2>{F + (notches ? pinning_force(x) : 0), edges ? edge_force(y) : 0.0};
      };
      for (long k = 0; k < n; k++) {
        tex.step(force, dt);
        if (edges && std::fabs(tex.position[1]) >= ye) {
          s.alive = false;
          break;
        }
      }
      s.x = tex.position[0], s.y = tex.position[1];
    }
  }

  // The Joule heat of the heavy metal under one slot for a pulse of current density J and length t, J.
  double joule_energy_per_slot(double J, double duration) const {
    return p_.heavy_metal_resistivity * J * J * p_.width * p_.heavy_metal_thickness * p_.slot * duration;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "spintronics", d.substrate = "skyrmion racetrack (shift register)";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"current density", "A/m^2"}};
    d.outputs = {{"presence per slot", "1"}};
    d.time_scale = p_.slot * aD_ / depinning_force();
    d.materials.materials = {{"cobalt", "Co layers"}, {"platinum group metals", "Pt and Ir layers, the heavy metal"},
                             {"tantalum", "buffer"}, {"silicon metal", "the substrate"}};
    d.materials.hazards = {"cobalt compounds: sensitising, carcinogenic category 1B as dusts (EU CLP)"};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "Thiele's equation for rigid Néel skyrmions (physis), spin–orbit torque, notches and repulsive edges";
    d.limits = {"rigid skyrmions", "no skyrmion–skyrmion forces", "no thermal hopping", "phenomenological edge and notches"};
    return d;
  }

 private:
  SkyrmionTrackParameters p_;
  double charge_ = 0, dissipation_ = 0, G_ = 0, aD_ = 0, profile_integral_ = 0;
};

}  // namespace physical_computing::spintronics
