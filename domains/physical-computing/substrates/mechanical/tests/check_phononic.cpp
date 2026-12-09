// Checks of phononic waveguides and filters (phononic.hpp).
//
// - The monograph's resonator, k_r = 490 N/m on m₀ = 0.125 kg, rings at f₀ = √(k_r/m₀)/(2π) = 9.96 Hz (to the
//   monograph's rounding, 5e−3 Hz).
// - A locally resonant filter of 60 cells driven at the middle of its band of negative effective mass falls by
//   e^{−κ} per cell, cosh κ = 1 − m_eff ω²/(2k) (1e−8 relative in the middle), and transmits e^{−κ(N−1)} up to a
//   factor of order one from its ends (|ln T / (−κ(N−1)) − 1| < 0.02), while in its pass band with light damping it
//   transmits more than a tenth.
// - The two-spring chain with a wall (k₁ = 1, k₂ = 2, 41 sites): the wall mode lies at √(d/m) (1e−12 relative) and
//   falls by −k₁/k₂ every two sites (1e−10); with every spring spread by ±20% and the diagonal kept (chiral disorder)
//   it stays at √(d/m) (1e−12), while a ±5% spread of the masses moves it by more than 1e−3: the protection is
//   the chiral symmetry's, not the springs'.
// - The valley-Hall ribbon (k = 1, masses 1.08 and 0.92, the monograph's relative contrast 0.16; 24 rows): the
//   valley Berry fluxes of the two domains (half the zone about K, physis's skewed construction) differ by 1
//   within the contrast, at contrasts 0.02 and 0.16 (the massive Dirac limit's correction is of the order of the
//   contrast); with a wall, modes within the bulk gap (√(3k/m_heavy), √(3k/m_light)) localised at the wall exist and
//   reach within 5% of both edges of the gap (a channel that crosses it); without a wall no mode within the gap is
//   localised in the middle of the ribbon, all of them lying on its free zigzag edges.

#include <cmath>
#include <numbers>

#include <calx/verification/check.hpp>
#include <physical_computing/mechanical/phononic.hpp>

using calx::verification::Suite;
namespace mech = physical_computing::mechanical;

int main() {
  Suite s;
  const double pi = std::numbers::pi;

  s.check("the monograph's resonator: f0 = sqrt(kr/m0)/2pi = 9.96 Hz", std::abs(mech::resonator_frequency_hz(490, 0.125) - 9.96), 5e-3);

  // ---- the resonant filter ---------------------------------------------------------------------------------------------------------
  {
    const mech::ResonantFilter f{1.0, 1.0, 0.5, 1.0, 60};
    const auto band = f.stop_band();
    const double om = 0.5 * (band.first + band.second), kappa = f.attenuation(om);
    const auto a = f.profile(om);
    s.check("in the negative-mass band the wave falls by e^-kappa per cell (relative)", std::abs(a[31] / a[30] / std::exp(-kappa) - 1), 1e-8);
    s.check("and the filter transmits e^-kappa(N-1) up to its ends", std::abs(std::log(f.transmission(om)) / (-kappa * 59) - 1), 0.02);
    s.require("in the pass band (lightly damped) it transmits more than a tenth", f.transmission(0.5 * band.first, 0.01, 0) > 0.1);
  }

  // ---- the two-spring chain with a wall --------------------------------------------------------------------------------------------
  {
    mech::SshWall w{1.0, 2.0, 1.0, 10};
    const auto clean = w.wall_mode();
    const double target = std::sqrt(w.build().diagonal / w.m);
    s.check("the wall mode lies at sqrt(d/m) (relative)", std::abs(clean.first / target - 1), 1e-12);
    s.check("and falls by -k1/k2 every two sites", std::abs(clean.second[w.wall() + 2] / clean.second[w.wall()] + 0.5), 1e-10);

    w.chiral_disorder = 0.2;
    const auto chiral = w.wall_mode();
    s.check("under chiral disorder of 20% it stays at sqrt(d/m) (relative)", std::abs(chiral.first / std::sqrt(w.build().diagonal / w.m) - 1), 1e-12);

    w.chiral_disorder = 0, w.mass_disorder = 0.05;
    s.require("disorder of the masses (5%) moves it by more than 1e-3", std::abs(w.wall_mode().first / target - 1) > 1e-3);
  }

  // ---- the valley-Hall ribbon ------------------------------------------------------------------------------------------------------
  {
    const double k = 1, mA = 1.08, mB = 0.92;
    // The half-zone flux about K departs from ±1/2 by about half the contrast; the jump across a wall by about the
    // contrast (0.98 at 0.02).
    for (double c : {0.02, 0.16}) {
      const double vu = mech::valley_flux(physis::mechanics::honeycomb(k, 1 + c / 2, 1 - c / 2));
      const double vd = mech::valley_flux(physis::mechanics::honeycomb(k, 1 - c / 2, 1 + c / 2));
      s.check(c < 0.1 ? "the two domains' valley fluxes differ by 1 (contrast 0.02)" : "the two domains' valley fluxes differ by 1 (contrast 0.16)",
              std::abs(std::abs(vu - vd) - 1), c);
    }

    mech::ValleyRibbon rb{k, mA, mB, 24, true};
    const auto gap = rb.bulk_gap();
    double lo = 1e300, hi = -1e300;
    for (int i = 0; i < 120; i++)
      for (const auto& m : rb.modes(2 * pi * i / 120))
        if (m.frequency > gap.first && m.frequency < gap.second && m.near_wall > 0.5) lo = std::min(lo, m.frequency), hi = std::max(hi, m.frequency);
    const double width = gap.second - gap.first;
    s.require("with a wall, modes localised at it cross the bulk gap (within 5% of both edges)",
              lo - gap.first < 0.05 * width && gap.second - hi < 0.05 * width);

    rb.wall = false;
    bool middle = false, edges_only = true;
    for (int i = 0; i < 120; i++)
      for (const auto& m : rb.modes(2 * pi * i / 120))
        if (m.frequency > gap.first && m.frequency < gap.second) {
          middle = middle || m.near_wall > 0.5;
          edges_only = edges_only && m.near_edges > 0.5;
        }
    s.require("without a wall no gap mode is localised in the middle; all lie on the free zigzag edges", !middle && edges_only);
  }

  return s.done();
}
