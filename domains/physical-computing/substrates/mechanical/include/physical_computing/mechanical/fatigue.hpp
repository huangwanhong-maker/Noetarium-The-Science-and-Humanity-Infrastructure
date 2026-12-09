// Fatigue of a bistable hinge: how a crack and creep wear down the snap threshold that stores a bit (monograph
// ch. 29, viscoelastic creep and structural fatigue; its theorem on the Paris and viscoelastic collapse of
// bistability).
//
// The laws are the standard ones the chapter states:
//   - Paris and Erdogan (1963): an edge crack of depth a grows per cycle as da/dN = C (Y Δσ √(πa))^m (m > 2, no
//     threshold, no closure), so that between depths a₀ and a₁ it takes
//       N = 2 [a₀^{1−m/2} − a₁^{1−m/2}] / ((m − 2) C (Y Δσ √π)^m) cycles;
//     a spectrum of blocks (Δσ_i, n_i) advances it by Σ C (Y Δσ_i √π)^m n_i in the variable a^{1−m/2}·2/(m − 2),
//     whatever the order of the blocks (Palmgren–Miner is exact for this law);
//   - Basquin and Coffin–Manson: a total strain amplitude Δε/2 = (σ_f′/E)(2N_f)^b + ε_f′(2N_f)^c, solved for the
//     life 2N_f by bisection in log 2N_f; the elastic and plastic parts are equal at the transition life
//     2N_t = (ε_f′E/σ_f′)^{1/(b−c)};
//   - logarithmic creep of the hinge's modulus, G(t)/G₀ = 1 − c_cr ln(1 + t/τ₀).
// The cell is snap_latch.hpp's quartic well: its snap force F_c = (2/(3√3)) k₂^{3/2}/√k₄. With the chapter's
// scalings of an intact ligament h − a, k₂ ∝ (1 − a/h)³ (bending) and k₄ ∝ (1 − a/h) (membrane), the retention
// R = F_c(a)/F_c(0) = (1 − a/h)⁴, and the bit is lost (the chapter's 80% floor) at a/h = 1 − 0.8^{1/4}. A creep
// factor g scales k₂ and k₄ alike and F_c by g.
//
// What the checks find (tests/check_fatigue.cpp): the chapter's retention law, its depth of logic loss and its
// Paris lifetime are right; its Palmgren–Miner bound, (1 − a/h)⁴ ≤ (1 − D)^{4/m} with D the Paris damage fraction to
// the logic depth, is not: at D = 1 the left side is 0.8 and the right side 0, and for m = 3 and a₀ = 10⁻³h it fails
// from D ≈ 3·10⁻³ on, since a crack spends most of its life shallow; its criterion (1 − D)^{4/m} ≥ 0.8 ends the
// life at D = 1 − 0.8^{m/4} (0.154 for m = 3), where the hinge still retains more than 99% of its threshold.
//
// Limits: linear-elastic fracture mechanics without threshold, closure or a plastic zone; a single edge crack with
// a constant geometry factor Y; the stiffness scalings are the chapter's, not a shell or crease analysis; creep
// and cracking multiply (the chapter's assumption). Material constants in the checks are declared within the
// chapter's ranges, not measured.
#pragma once

#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

#include <physical_computing/mechanical/snap_latch.hpp>

namespace physical_computing::mechanical {

struct ParisLaw {
  double C;      // m/cycle per (Pa √m)^m
  double m;      // exponent, > 2
  double Y = 1.12;

  double rate(double a, double dsigma) const { return C * std::pow(Y * dsigma * std::sqrt(std::numbers::pi * a), m); }
  // The variable in which the law is linear: S(a) = 2 a^{1−m/2}/(m − 2), decreasing in a.
  double s(double a) const { return 2 * std::pow(a, 1 - m / 2) / (m - 2); }
  double depth_at(double s_value) const { return std::pow(s_value * (m - 2) / 2, 1 / (1 - m / 2)); }
  double driving(double dsigma) const { return C * std::pow(Y * dsigma * std::sqrt(std::numbers::pi), m); }
  // Cycles to grow from a0 to a1 at a constant stress range.
  double cycles(double a0, double a1, double dsigma) const {
    if (!(m > 2)) throw std::invalid_argument("ParisLaw: m > 2");
    return (s(a0) - s(a1)) / driving(dsigma);
  }
  // The depth after blocks of (stress range, cycles), in order.
  double after(double a0, const std::vector<std::pair<double, double>>& blocks) const {
    double S = s(a0);
    for (const auto& [ds, n] : blocks) S -= driving(ds) * n;
    return S > 0 ? depth_at(S) : INFINITY;
  }
  // The same by integrating da/dN cycle by cycle with fourth-order Runge–Kutta in N (a check of the closed form).
  double integrate(double a0, double dsigma, double cycles, std::size_t steps) const {
    double a = a0;
    const double h = cycles / static_cast<double>(steps);
    for (std::size_t i = 0; i < steps; i++) {
      const double k1 = rate(a, dsigma), k2 = rate(a + 0.5 * h * k1, dsigma), k3 = rate(a + 0.5 * h * k2, dsigma), k4 = rate(a + h * k3, dsigma);
      a += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
    }
    return a;
  }
};

// The chapter's retention of the snap threshold for a crack of depth a in a hinge of thickness h, computed through
// the cell's snap force with k₂ and k₄ scaled (not from the closed form).
inline double snap_retention(const QuarticWell& w, double a_over_h, double creep_factor = 1) {
  const double lig = 1 - a_over_h;
  QuarticWell c = w;
  c.k2 = w.k2 * lig * lig * lig * creep_factor;
  c.k4 = w.k4 * lig * creep_factor;
  return c.snap_force() / w.snap_force();
}

// The depth at which retention falls to a floor: 1 − floor^{1/4}.
inline double logic_depth(double floor = 0.8) { return 1 - std::pow(floor, 0.25); }

// The chapter's Palmgren–Miner bound, (1 − D)^{4/m}, for damage fraction D toward the logic depth.
inline double monograph_miner_bound(double damage, double m) { return std::pow(std::max(0.0, 1 - damage), 4 / m); }

struct StrainLife {
  double fatigue_strength;   // σ_f′, Pa
  double modulus;            // E, Pa
  double basquin;            // b < 0
  double ductility;          // ε_f′
  double coffin_manson;      // c < 0
  double amplitude(double reversals) const {
    return fatigue_strength / modulus * std::pow(reversals, basquin) + ductility * std::pow(reversals, coffin_manson);
  }
  double transition() const { return std::pow(ductility * modulus / fatigue_strength, 1 / (basquin - coffin_manson)); }
  // Reversals to failure 2N_f at a total strain amplitude, by bisection in log 2N_f on [1, 1e20].
  double reversals(double strain_amplitude) const {
    double lo = 0, hi = 20;
    if (amplitude(1) < strain_amplitude) return 1;
    for (int k = 0; k < 200; k++) {
      const double mid = 0.5 * (lo + hi);
      (amplitude(std::pow(10, mid)) > strain_amplitude ? lo : hi) = mid;
    }
    return std::pow(10, 0.5 * (lo + hi));
  }
};

// Logarithmic creep of the modulus.
inline double creep_factor(double t, double c_cr, double tau0) { return 1 - c_cr * std::log1p(t / tau0); }

}  // namespace physical_computing::mechanical
