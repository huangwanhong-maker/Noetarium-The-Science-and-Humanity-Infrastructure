// Checks of the fatigue of a bistable hinge (fatigue.hpp).
//
// - The snap threshold computed from the cell (EC4's k₂ = 4.2, k₄ = 8.5) with k₂ ∝ (1 − a/h)³ and k₄ ∝ (1 − a/h)
//   retains (1 − a/h)⁴ of itself at five depths (1e−13), as the chapter says; it falls to 80% at
//   a/h = 1 − 0.8^{1/4} = 0.05426 (the chapter's figure, to its rounding 5e−6); creep scales it linearly (1e−13).
// - Paris: the closed-form cycles from a₀ to a₁ agree with Runge–Kutta integration of da/dN over that many cycles
//   (1e−9 relative in the final depth); three blocks of different stress ranges give the same depth in either order
//   and by the sum of their damages (1e−12 relative), Palmgren–Miner being exact for this law.
// - The chapter's Palmgren–Miner bound (1 − a/h)⁴ ≤ (1 − D)^{4/m} (m = 3, a₀ = 1e−3 h, D the damage fraction to the
//   logic depth) fails at the end of the life (at D = 1 the retention is 0.8 and the bound 0), and in fact from very
//   early on (printed): cracks spend most of their life shallow. Its criterion (1 − D)^{4/m} ≥ 0.8 ends the life at
//   D = 1 − 0.8^{m/4} = 0.154, where the hinge still retains more than 99% of its threshold.
// - Basquin and Coffin–Manson (declared constants within the chapter's ranges: σ_f′ = 1 GPa, E = 193 GPa,
//   b = −0.09, ε_f′ = 0.5, c = −0.6): the life at twice the elastic amplitude of the transition life is the
//   transition life 2N_t = (ε_f′E/σ_f′)^{1/(b−c)} (1e−9 relative).

#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/verification/check.hpp>
#include <physical_computing/mechanical/fatigue.hpp>

using calx::verification::Suite;
namespace mech = physical_computing::mechanical;

int main() {
  Suite s;
  const mech::QuarticWell w;  // EC4's cell

  {
    double err = 0;
    for (double x : {0.0, 0.01, 0.05426, 0.1, 0.3}) err = std::max(err, std::abs(mech::snap_retention(w, x) - std::pow(1 - x, 4)));
    s.check("the snap threshold retains (1 - a/h)^4 through the cell's snap force", err, 1e-13);
    s.check("it falls to 80% at a/h = 0.05426 (the chapter's figure)", std::abs(mech::logic_depth(0.8) - 0.05426), 5e-6);
    s.check("creep scales the threshold linearly", std::abs(mech::snap_retention(w, 0, 0.93) - 0.93), 1e-13);
  }

  const mech::ParisLaw paris{1e-11, 3.0, 1.12};  // declared: C in m/cycle per (MPa √m)^3 with stresses in MPa
  {
    const double a0 = 1e-5, a1 = 1e-4, ds = 200;  // m, MPa
    const double N = paris.cycles(a0, a1, ds);
    s.check("Paris: closed-form cycles agree with integration of da/dN (relative depth)", std::abs(paris.integrate(a0, ds, N, 20000) / a1 - 1), 1e-9);

    const std::vector<std::pair<double, double>> blocks{{150, 2e5}, {300, 5e4}, {80, 1e6}}, reversed{{80, 1e6}, {300, 5e4}, {150, 2e5}};
    const double af = paris.after(a0, blocks), ar = paris.after(a0, reversed);
    double sum = paris.s(a0);
    for (const auto& [d, n] : blocks) sum -= paris.driving(d) * n;
    s.check("blocks in either order and by their summed damage give one depth (relative)",
            std::max(std::abs(af / ar - 1), std::abs(af / paris.depth_at(sum) - 1)), 1e-12);
  }
  {
    const double m = paris.m, h = 1.0, a0 = 1e-3 * h, al = mech::logic_depth(0.8) * h;
    auto retention_at = [&](double D) {  // the depth reached at damage fraction D, and its retention
      const double S = paris.s(a0) - D * (paris.s(a0) - paris.s(al));
      return std::pow(1 - paris.depth_at(S) / h, 4);
    };
    // The bound holds only at the very start (D = 0: (1 − a₀/h)⁴ ≤ 1); find where it first fails.
    double lo = 0.0, hi = 1.0;
    for (int k = 0; k < 60; k++) {
      const double mid = 0.5 * (lo + hi);
      (retention_at(mid) <= mech::monograph_miner_bound(mid, m) ? lo : hi) = mid;
    }
    s.require("the chapter's Miner bound fails at the end of the life (D = 1: retention 0.8, bound 0)", retention_at(1.0) > mech::monograph_miner_bound(1.0, m));
    // Its criterion (1 − D)^{4/m} ≥ 0.8 ends the life at D = 1 − 0.8^{m/4}, where the hinge still retains almost all.
    const double D_bound = 1 - std::pow(0.8, m / 4);
    s.require("its criterion ends the life at D = 1 - 0.8^(m/4), where retention is still above 0.99", retention_at(D_bound) > 0.99);
    std::printf("      the chapter's Miner bound fails from D = %.2e on; its criterion ends the life at D = %.4f (retention there %.4f)\n",
                0.5 * (lo + hi), D_bound, retention_at(D_bound));
  }
  {
    const mech::StrainLife sl{1e9, 193e9, -0.09, 0.5, -0.6};
    const double Nt = sl.transition(), elastic = sl.fatigue_strength / sl.modulus * std::pow(Nt, sl.basquin);
    s.check("Coffin-Manson: the life at twice the transition's elastic amplitude is the transition life (relative)",
            std::abs(sl.reversals(2 * elastic) / Nt - 1), 1e-9);
  }

  return s.done();
}
