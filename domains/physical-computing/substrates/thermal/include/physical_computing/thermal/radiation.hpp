// Thermal radiation shared by the thermal family's simulators: the Stefan–Boltzmann constant from the SI's
// defining constants, grey exchange between surfaces, and an emissivity that switches with temperature, with
// hysteresis, as a vanadium dioxide (VO₂) film does across its insulator–metal transition.
//
// The constant (Planck's law integrated over frequency and solid angle): σ = 2π⁵k⁴/(15h³c²), with k, h and c the
// exact values of the SI (physis::units::si); it is 5.670374419… × 10⁻⁸ W/(m² K⁴).
//
// Grey exchange. Two large parallel grey plates of emissivities ε₁, ε₂ exchange q = σ(T₁⁴ − T₂⁴)/(1/ε₁ + 1/ε₂ − 1)
// per unit area across a vacuum gap wider than the thermal wavelength (far field; Modest 2013, Radiative Heat
// Transfer, 3rd ed., ch. 6). A surface facing a sky of effective temperature T_sky emits ε σ (T⁴ − T_sky⁴) net.
//
// The switching emissivity (a declared model, not fitted to a film). A metallic fraction φ ∈ [0, 1] sets
// ε = ε_cold + (ε_hot − ε_cold) φ. Its major loop is two logistic branches, φ_up(T) = 1/(1 + e^{−(T − T_up)/w}) on
// heating and φ_down(T) = 1/(1 + e^{−(T − T_down)/w}) on cooling, T_down ≤ T_up, so that φ_up(T) ≤ φ_down(T). Inside
// the loop φ follows the play rule φ ← clamp(φ, φ_up(T), φ_down(T)): heating raises φ only once it meets the heating
// branch, cooling lowers it only once it meets the cooling branch, so minor loops are flat (rate-independent
// hysteresis). VO₂ films on a reflector or in a multilayer can be made either to gain or to lose emissivity on
// becoming metallic (Kats et al. 2013, Phys. Rev. X 3, 041004, for the loss); the simulators that use this state
// which.
//
// Limits: grey surfaces (no spectral selectivity beyond a declared atmospheric-window emissivity), the far field
// only (no evanescent tunnelling), the transition as a two-branch logistic with flat minor loops.
#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include <physis/units/constants.hpp>

namespace physical_computing::thermal {

// σ = 2π⁵k⁴/(15h³c²), W/(m² K⁴).
inline double stefan_boltzmann() {
  using namespace physis::units::si;
  const double pi = std::numbers::pi;
  return 2 * std::pow(pi, 5) * std::pow(boltzmann, 4) / (15 * std::pow(planck, 3) * speed_of_light * speed_of_light);
}

// Net flux from plate 1 to plate 2, W/m².
inline double grey_exchange(double T1, double e1, double T2, double e2) {
  if (!(e1 > 0 && e1 <= 1 && e2 > 0 && e2 <= 1)) throw std::invalid_argument("physical_computing::thermal::grey_exchange: emissivities in (0, 1]");
  return stefan_boltzmann() * (std::pow(T1, 4) - std::pow(T2, 4)) / (1 / e1 + 1 / e2 - 1);
}

struct SwitchingEmissivity {
  double cold = 0.8, hot = 0.2;  // ε of the insulating (cold) and metallic (hot) phases
  double T_up = 341, T_down = 341;  // centres of the heating and cooling branches, K
  double width = 2;                 // w, K

  void validate() const {
    if (!(cold > 0 && cold <= 1 && hot > 0 && hot <= 1 && width > 0 && T_down <= T_up)) throw std::invalid_argument("physical_computing::thermal::SwitchingEmissivity: ε in (0, 1], w > 0, T_down ≤ T_up");
  }
  static double logistic(double T, double centre, double w) { return 1 / (1 + std::exp(-(T - centre) / w)); }
  double fraction_up(double T) const { return logistic(T, T_up, width); }
  double fraction_down(double T) const { return logistic(T, T_down, width); }
  double of_fraction(double phi) const { return cold + (hot - cold) * phi; }
  // On one branch, ε and dε/dT.
  double on_branch(double T, bool heating) const { return of_fraction(heating ? fraction_up(T) : fraction_down(T)); }
  double slope_on_branch(double T, bool heating) const {
    const double f = heating ? fraction_up(T) : fraction_down(T);
    return (hot - cold) * f * (1 - f) / width;
  }
  // The play rule: the metallic fraction after the temperature has moved to T from the fraction φ.
  double follow(double phi, double T) const { return std::clamp(phi, fraction_up(T), fraction_down(T)); }
};

}  // namespace physical_computing::thermal
