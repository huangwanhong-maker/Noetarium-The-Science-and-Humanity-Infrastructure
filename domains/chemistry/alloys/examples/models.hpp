#pragma once
#include <chemistry/alloys/assessment.hpp>

namespace tin_bismuth {
using namespace chemistry::alloys;

inline Real bismuth(Real mass_fraction) { return mole_fraction(mass_fraction, 118.710L, 208.98038L); }

// NIST assessed eutectic, Lee, Oh & Shim. The sensitivity case changes
// only the assumed terminal solubility on the Sn-rich side.
inline EutecticData data(bool sensitivity = false) {
  return {411.95L, sensitivity ? .065L : bismuth(.2101L), bismuth(.5697L), bismuth(.9989L)};
}

inline Term tin() { return fusion(505.078L, 7168); }
inline Term bismuth_melting() { return fusion(544.552L, 11114); }

// A common 3R heat capacity cancels in all tangent and latent heat
// calculations. It supplies illustrative sensible heat for inversion.
inline constexpr Term solid{0, 0, 3 * R};
inline Assessment assessed(bool sensitivity = false) {
  return calibrate(data(sensitivity), tin(), bismuth_melting(), solid, solid);
}
inline Model ideal() {
  auto liquid = [](Term t) { return Term{t.h, t.s, solid.cp}; };
  return {Compound{0, solid}, Solution{liquid(tin()), liquid(bismuth_melting()), {}}, Compound{1, solid}};
}
} // namespace tin_bismuth
