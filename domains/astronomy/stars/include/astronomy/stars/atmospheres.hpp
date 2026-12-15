// The surface of a star in the grey model.
//
// A star's atmosphere is thin beside its radius, so that it is a plane-parallel layer, and the light it lets out
// is set by the flux the star carries, σT_eff⁴, which defines its effective temperature. Taken grey (its opacity
// the same at every frequency) and in radiative equilibrium, it is Milne's problem, solved exactly by physis
// (physis/radiation/milne.hpp): the temperature falls to (√3/4)^{1/4} T_eff = 0.8112 T_eff at the surface, and the
// disc darkens toward its limb as H(μ)/H(1), to 0.3439 of its centre's brightness at the limb itself.
//
// Grey describes a star's light summed over frequency, and a real star's only roughly: its opacity depends on
// frequency, by far so in the Sun's visible light (the H⁻ ion), so that its limb in a band of the spectrum is not
// the grey limb (theory/grey-atmospheres.md compares it with the Sun's in Kepler's band). It is the exact law of a
// model, against which approximations (Eddington's, a quadratic law) and the computation of a transit can be held.
//
// GreyLimb is a law of limb darkening as astronomy::transits::light_lost takes one: operator()(μ) = H(μ)/H(1) and
// total() = ∫₀¹ I 2πr dr = 2π ∫₀¹ (H(μ)/H(1)) μ dμ = 2π α₁/H(1) = 4π/(√3 H(1)), since α₁ = 2/√3.
#pragma once

#include <cmath>
#include <numbers>

#include <physis/radiation/milne.hpp>

namespace astronomy::stars {

// The Sun's nominal effective temperature, K (IAU 2015 Resolution B3).
inline constexpr double nominal_solar_effective_temperature = 5772.0;

// The temperature at the surface of a grey atmosphere, T(0) = (√3/4)^{1/4} T_eff; T_eff in K.
inline double grey_surface_temperature(double effective_temperature) { return physis::radiation::grey_temperature(0, effective_temperature); }

// The grey star's darkening of its limb, for astronomy::transits.
struct GreyLimb {
  double centre = physis::radiation::h_function(1.0);  // H(1)
  double operator()(double mu) const { return physis::radiation::h_function(mu) / centre; }
  double total() const { return 4 * std::numbers::pi / (std::numbers::sqrt3 * centre); }
};

}  // namespace astronomy::stars
