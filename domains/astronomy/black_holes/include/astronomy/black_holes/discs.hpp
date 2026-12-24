// The disc of gas about a black hole, hot by its own sinking: how hot at each distance, the spectrum that reaches us with its light bent and shifted, and
// the most a hole may swallow (Novikov and Thorne 1973; Page and Thorne 1974; Cunningham 1975, ApJ 202, 788; Li et al. 2005, ApJS 157, 335).
//
// The disc is physis's ThinDisc, so thin that it keeps none of its heat: each place shines as a black body of σT⁴ = F, hardened by `f`, the ratio of the
// colour's temperature to it (Shimura and Takahara 1995: 1.7 for a stellar hole), with f⁻⁴ of a black body's brightness. Seen at the distance D,
//
//   F_ν = ∫ g³ B_{ν/g}(fT)/f⁴ dΩ,  dΩ = (GM/c²D)² dα dβ,                                                        (1)
//
// over the directions of light that meet the disc, each traced back from the eye. Light that falls back on the disc and lights it again is left out.
//
// The luminosity whose push on the electrons holds off the hole's pull on the protons: L_E = 4πGMm_p c/σ_T, 1.26 × 10³¹ W for a solar mass of hydrogen.
//
// Units: the mass in solar masses, the rate in kg/s, temperatures in K, frequencies in Hz, the flux in W m⁻² Hz⁻¹.
//
// Checks: tests/check_discs.cpp.

#pragma once

#include <cmath>
#include <numbers>
#include <vector>

#include <astronomy/black_holes/shadows.hpp>
#include <calx/scheduler/parallel_for.hpp>
#include <physis/gravitation/kerr_light.hpp>
#include <physis/radiation/planck.hpp>
#include <physis/units/constants.hpp>

namespace astronomy::black_holes {

inline constexpr double thomson_cross_section = 6.6524587051e-29;  // m² (CODATA 2022)
inline constexpr double proton_mass = 1.67262192595e-27;           // kg
inline double eddington_luminosity(double mass_solar) { return 4 * std::numbers::pi * mass_solar * solar_mass_parameter * proton_mass * speed_of_light / thomson_cross_section; }

struct Accretion {
  double mass = 10;        // solar masses
  double rate = 1e15;      // kg/s
  double spin = 0;
  double inclination = 1;  // rad, of the eye from the hole's axis
  double distance = 1e3;   // pc
  double hardening = 1;    // f
  double outer = 1000;     // GM/c²
};

class AccretionDisc {
 public:
  explicit AccretionDisc(const Accretion& a) : a_(a), disc_(a.spin, a.outer), length_(a.mass * solar_mass_parameter / (speed_of_light * speed_of_light)) {}
  const physis::gravitation::ThinDisc& disc() const { return disc_; }
  double length() const { return length_; }                                     // GM/c², m
  double luminosity() const { return disc_.efficiency() * a_.rate * speed_of_light * speed_of_light; }  // of both faces, to all sides or into the hole
  double flux(double r) const { return disc_.flux(r) * a_.rate * speed_of_light * speed_of_light / (length_ * length_); }  // W/m², one face
  double temperature(double r) const { return std::pow(flux(r) / physis::radiation::stefan_boltzmann, 0.25); }

  // Trace the light once; every frequency is then a sum.
  void look(calx::scheduler::ThreadPool& pool, std::size_t rings = 300, std::size_t spokes = 200) {
    const double far = 1.3 * a_.outer, near = 0.5, step = std::log(far / near) / static_cast<double>(rings), turn = 2 * std::numbers::pi / static_cast<double>(spokes);
    std::vector<std::vector<Seen>> part(rings);
    calx::scheduler::parallel_for(pool, rings, 1, [&](std::size_t from, std::size_t to, std::size_t) {
      for (std::size_t i = from; i < to; i++) {
        const double b = near * std::exp(step * (static_cast<double>(i) + 0.5));
        for (std::size_t j = 0; j < spokes; j++) {
          const double t = turn * (static_cast<double>(j) + 0.5), x = b * std::cos(t), y = b * std::sin(t);
          for (const auto& c : physis::gravitation::trace(a_.spin, a_.inclination, x, y, 4, 1e-8).crossings) {
            if (c.radius < disc_.inner() || c.radius > disc_.outer()) continue;
            part[i].push_back({disc_.redshift(c.radius, physis::gravitation::ray_at(a_.spin, a_.inclination, x, y).xi), temperature(c.radius), b * b * step * turn});
            break;
          }
        }
      }
    });
    seen_.clear();
    for (const auto& p : part) seen_.insert(seen_.end(), p.begin(), p.end());
  }
  double spectrum(double frequency) const {  // (1), W m⁻² Hz⁻¹
    double s = 0;
    for (const auto& p : seen_) s += p.area * p.g * p.g * p.g * physis::radiation::planck_frequency(frequency / p.g, a_.hardening * p.temperature);
    return s * solid() / std::pow(a_.hardening, 4);
  }
  double received() const {  // in all, W/m²
    double s = 0;
    for (const auto& p : seen_) s += p.area * std::pow(p.g, 4) * physis::radiation::stefan_boltzmann * std::pow(p.temperature, 4) / std::numbers::pi;
    return s * solid();
  }

 private:
  struct Seen { double g, temperature, area; };
  double solid() const { return std::pow(length_ / (a_.distance * parsec), 2); }
  Accretion a_;
  physis::gravitation::ThinDisc disc_;
  double length_;
  std::vector<Seen> seen_;
};

}  // namespace astronomy::black_holes
