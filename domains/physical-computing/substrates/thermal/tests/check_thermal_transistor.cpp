// Checks of the thermal transistor (thermal_transistor.hpp).
//
// The monograph's declared branches (EC1):
// - The amplification at the monograph's operating point T_M = 330.4 K, α = |g_D/(g_D + g_S)| with the exact
//   derivative, is 5.30142; the monograph's 5.307555 is what central differences on its 0.2 K grid give, and this
//   check holds the exact value to the closed-form derivative evaluated by hand from the declared curve
//   (relative 1e−9) and the grid value to central differences (relative 1e−6).
// - That operating point is unstable under a fixed gate current: g_D + g_S = −0.279 < 0 (it lies between the folds),
//   and a gate clamped through g_ctrl = 1 makes it relax (rate (g_S + g_D + g_ctrl)/C_M > 0).
// - The folds, where g_D + g_S = 0, lie at 330.052 K and 350.026 K with J_G = 18.4420 and −22.7290 (the monograph:
//   330.00 and 350.00 K, 18.4409 and −22.7289 on its grid): each root is held to |g_D + g_S| < 1e−9.
// - The latch's equilibria at J_G = 0 are 323.3499, 338.0652 and 371.1082 K with J_D = 67.9801 and 10.6701
//   (the monograph's values, to its four decimals), the middle one unstable.
// - Latch dynamics (C_M = 1, RK4 with h = 0.01): a gate pulse of +30 for 5 s sets the node from the low state to the
//   high one, a pulse of −30 resets it, each final temperature the equilibrium to 1e−6 K.
// - Threshold gates (inputs 0 or 12, bias 10 for OR and 0 for AND, the upper fold at J_G = 18.44): the truth tables
//   of OR and AND from the low state (60 s of RK4); the drain current read as output gives NOR and NAND.
// The far-field radiative transistor (black source and drain, a base of emissivity 0.8 → 0.2 across 341 K, w = 2 K,
// T_D = 300 K, T_S = (2T_c⁴ − T_D⁴)^{1/4} = 370.99 K):
// - The zero-gate point is T⁴ = (T_S⁴ + T_D⁴)/2 = T_c⁴ whatever the emissivity (relative 1e−12).
// - There g_D + g_S = 8εσT³ (the slopes of ε cancel) and g_D = 4εσT³ + ε′σ(T⁴ − T_D⁴), closed forms (relative 1e−10);
//   α = 2.064 > 1, stable under a fixed gate current.
// - A small gate step δJ_G = 0.01 W/m² moves the steady drain current by g_D/(g_D + g_S) δJ_G = −α δJ_G (relative
//   1e−3, the step's curvature), found by integrating the node to its new steady state: the stage inverts, heat
//   added at the gate lowering the drain current by twice as much.
// - With a constant emissivity (0.5) the same transistor amplifies by exactly ½: a monotone conductor never
//   amplifies.

#include <physical_computing/thermal/thermal_transistor.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace physical_computing::thermal;

int main() {
  calx::verification::Suite s;

  const auto t = ThermalTransistor::monograph();
  {
    // The closed-form derivative of J_D = (0.15 + 2.8 e^{−u²})(T − 300), u = (T − 325)/14, written out again.
    const double T = 330.4, u = (T - 325) / 14, g = std::exp(-u * u);
    const double gD = 0.15 + 2.8 * g - 2.8 * g * 2 * u / 14 * (T - 300), alpha = std::fabs(gD / (gD + 1.2));
    const double h = 0.2, gd_grid = (t.drain_current(T + h) - t.drain_current(T - h)) / (2 * h), gg_grid = (t.gate_current(T + h) - t.gate_current(T - h)) / (2 * h);
    const double defect = std::fmax(std::fabs(t.amplification(T) / alpha - 1) / 1e-9, std::fabs(std::fabs(gd_grid / gg_grid) / 5.307555 - 1) / 1e-6);
    s.check("declared branches: α(330.4 K) exact (relative 1e−9 ↦ 1) and the monograph's 5.307555 its 0.2 K central difference (1e−6 ↦ 1)", defect, 1.0);
    s.require("declared branches: the operating point 330.4 K is unstable under a fixed gate current, stable clamped (g_ctrl = 1)", !t.stable_under_gate_current(T) && t.clamped_rate(T, 1.0) > 0);
  }
  {
    const auto f = t.folds(310, 368);
    double worst = 0;
    for (double x : f) worst = std::fmax(worst, std::fabs(t.drain_conductance(x) + t.source_conductance(x)));
    const bool where = f.size() == 2 && std::fabs(f[0] - 330.052) < 1e-3 && std::fabs(f[1] - 350.026) < 1e-3 && std::fabs(t.gate_current(f[0]) - 18.4420) < 1e-4 && std::fabs(t.gate_current(f[1]) + 22.7290) < 1e-4;
    s.require("declared branches: two folds, at 330.052 and 350.026 K with J_G = 18.4420 and −22.7290, |g_D + g_S| < 1e−9", where && worst < 1e-9);
  }
  const auto eq = t.equilibria(0, 300, 400);
  {
    const bool roots = eq.size() == 3 && std::fabs(eq[0] - 323.3499) < 1e-4 && std::fabs(eq[1] - 338.0652) < 1e-4 && std::fabs(eq[2] - 371.1082) < 1e-4;
    const bool currents = roots && std::fabs(t.drain_current(eq[0]) - 67.9801) < 1e-4 && std::fabs(t.drain_current(eq[2]) - 10.6701) < 1e-4;
    const bool stability = roots && t.stable_under_gate_current(eq[0]) && !t.stable_under_gate_current(eq[1]) && t.stable_under_gate_current(eq[2]);
    s.require("declared branches: latch states 323.3499, 338.0652, 371.1082 K, J_D 67.9801 and 10.6701, middle unstable", roots && currents && stability);
  }
  {
    const double set = t.evolve(eq[0], [](double time) { return time < 5 ? 30.0 : 0.0; }, 40, 0.01);
    const double reset = t.evolve(set, [](double time) { return time < 5 ? -30.0 : 0.0; }, 40, 0.01);
    s.check("latch: a gate pulse sets the high state and an opposite pulse resets the low (K)", std::fmax(std::fabs(set - eq[2]), std::fabs(reset - eq[0])), 1e-6);
  }
  {
    bool ok = true;
    for (int a = 0; a < 2; a++)
      for (int b = 0; b < 2; b++) {
        const std::vector<double> in{12.0 * a, 12.0 * b};
        ok = ok && t.threshold(eq[0], 340, 10, in, 60, 0.01) == (a || b);
        ok = ok && t.threshold(eq[0], 340, 0, in, 60, 0.01) == (a && b);
      }
    s.require("threshold gates: OR (bias 10) and AND (bias 0) truth tables from the low state", ok);
  }

  SwitchingEmissivity e;
  e.cold = 0.8, e.hot = 0.2, e.T_up = e.T_down = 341, e.width = 2;
  const double sigma = stefan_boltzmann(), TD = 300, Tc = 341, TS = std::pow(2 * std::pow(Tc, 4) - std::pow(TD, 4), 0.25);
  const auto r = ThermalTransistor::radiative(e, TS, TD, 1e3);
  {
    const auto zero = r.equilibria(0, TD + 1, TS - 1);
    s.check("radiative: the zero-gate point is T_c, where T⁴ = (T_S⁴ + T_D⁴)/2 (relative)", zero.size() == 1 ? zero[0] / Tc - 1 : 1.0, 1e-12);
    const double eps = e.on_branch(Tc, true), deps = e.slope_on_branch(Tc, true);
    const double sum = 8 * eps * sigma * Tc * Tc * Tc, gD = 4 * eps * sigma * Tc * Tc * Tc + deps * sigma * (std::pow(Tc, 4) - std::pow(TD, 4));
    const double defect = std::fmax(std::fabs((r.drain_conductance(Tc) + r.source_conductance(Tc)) / sum - 1), std::fabs(r.drain_conductance(Tc) / gD - 1));
    char text[128];
    std::snprintf(text, sizeof text, "relative defect %.2e, α = %.4f", defect, r.amplification(Tc));
    s.require("radiative: g_D + g_S = 8εσT³, g_D = 4εσT³ + ε′σ(T⁴ − T_D⁴) (1e−10); α > 1 and stable under a fixed gate current", defect < 1e-10 && r.amplification(Tc) > 1 && r.stable_under_gate_current(Tc), text);
    // A gate step, integrated to the new steady state (C = 1000 J/(m² K): rate ≈ 9/1000 per s, 4000 s ≈ 36 time constants).
    const double dJ = 0.01, T1 = r.evolve(Tc, [dJ](double) { return dJ; }, 4000, 0.5);
    const double signed_gain = r.drain_conductance(Tc) / (r.drain_conductance(Tc) + r.source_conductance(Tc));
    s.check("radiative: a gate step δJ_G moves the steady drain current by g_D/(g_D + g_S) δJ_G = −α δJ_G (relative)", (r.drain_current(T1) - r.drain_current(Tc)) / dJ / signed_gain - 1, 1e-3);
  }
  {
    SwitchingEmissivity flat;
    flat.cold = flat.hot = 0.5;
    const auto m = ThermalTransistor::radiative(flat, TS, TD, 1e3);
    s.check("radiative with a constant emissivity: α = ½ exactly at the zero-gate point", m.amplification(Tc) - 0.5, 1e-12);
  }
  return s.done();
}
