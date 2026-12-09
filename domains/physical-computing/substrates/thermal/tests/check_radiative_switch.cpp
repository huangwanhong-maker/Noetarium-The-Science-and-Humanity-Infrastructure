// Checks of the sky-facing radiative switch (radiative_switch.hpp), on the monograph's EC1 sky (T_amb = 300 K,
// T_sky = 245 K, h = 4.5 W/(m² K)) and its inverted VO₂ cavity (ε 0.92 → 0.18, T_c = 295 K, w = 2 K; ch15).
//
// - EC1's two states with σ from physis's constants: T₀ = 276.9252 K, T₁ = 306.9314 K, ΔT = 30.0061 K, and the flux
//   budget of its table (0.92 and 0.18 of σ(300⁴ − 245⁴), radiative 118.837 and 53.809, convective 103.837 and
//   31.191 W/m²), each within half a unit of its last printed digit; σ(300⁴ − 245⁴) itself is 254.9967, which the
//   text truncates to 254.996 (held within one unit).
// - The climate-stress table (five regimes, T₀, T₁, ΔT to 0.01 K) and the text's 10.37 K, −47.7%, 13.77 K and
//   3.85 K, each within half a unit of its last printed digit.
// - The contrast enclosure: [29.150, 30.852] K about 30.0061 K, as printed ([29.15, 30.85], ±2.8%), and the theorem
//   holds on 2000 random switches that meet its hypotheses.
// - The lemma: the return to T* from 0.01 K away runs at (4εσT*³ + h)/C_A (relative 1e−4), and from 350 K the
//   distance never exceeds its start times e^{−ht/C_A}.
// - The gain: R′(T_c) by a central difference equals G₀(1 − Γ) (relative 1e−6), with Γ = 2.7036; the monograph's
//   σ(T_c⁴ − T_sky⁴) = 225.35 should read 225.13 W/m² and its Γ = 2.707 should read 2.7036 (a finding).
// - The bistable window from the exact folds: q₊ = 128.02 W/m² (at 291.36 K) and q₋ = 60.12 W/m² (at 300.28 K), a
//   width of 67.90 W/m²; the monograph's bound 21.85 holds, its frozen formula gives 65.60, and its "≈ 62.6" is
//   neither (a finding).
// - A slow sweep of the load jumps after each fold, never before, and the overshoot falls as the 2/3 power of the
//   sweep rate (the saddle-node's scaling; ratio 4 ± 0.8 for rates eight times apart).
// - At q_sym = 101.32 W/m² there are three equilibria, 286.55, 295.00 and 309.77 K, stable, unstable, stable; a write
//   pulse above q₊ latches the warm state and an erase below q₋ the cool one; a load held within the corollary's
//   margin keeps the bit, one held just beyond it flips it. The latch's states are not EC1's 276.93 and 306.93 K,
//   which need two different loads; at EC1's 15 W/m² the warm state does not exist (a finding).
// - With 6 K of intrinsic hysteresis the window is q₋ = 42.43 to q₊ = 155.53 W/m², the play rule's sweep jumps at its
//   edges, its overshoot again falling as the 2/3 power of the sweep rate (ratio 4 ± 0.8).
// - The entropy audit: σ̇ = 0.13633 and 0.30889 W/(m² K) (printed 0.13632 and 0.30888), 9.87e21 and 2.24e22 k_B/s,
//   the TUR floor 2.03e−24; and the cascade ceiling γ = 0.319, L_max = ⌊2.98⌋ = 2.

#include <physical_computing/thermal/radiative_switch.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace physical_computing::thermal;

namespace {

std::string text(const char* format, double a, double b = 0, double c = 0, double d = 0) {
  char buffer[256];
  std::snprintf(buffer, sizeof buffer, format, a, b, c, d);
  return buffer;
}

// The load at which a sweep from `from` at `rate` (W/m² per s) first carries T across `across`.
double sweep(RadiativeSwitch r, double from, double to, double rate, double across, double h) {
  r.set_absorbed(from);
  const bool up = to > from;
  r.set_state(r.environment().equilibrium(up ? r.emissivity_law().cold : r.emissivity_law().hot, from), up ? 0.0 : 1.0);
  r.evolve(20 * r.areal_capacity() / 5, h);  // settle
  double q = from;
  while (up ? q < to : q > to) {
    q += (up ? 1 : -1) * rate * h;
    r.set_absorbed(q);
    r.evolve(h, h);
    if (up ? r.temperature() > across : r.temperature() < across) return q;
  }
  return NAN;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const SkyEnvironment sky;
  const double sigma = stefan_boltzmann();

  {
    const double T0 = sky.equilibrium(0.92, 15), T1 = sky.equilibrium(0.18, 85), black = sigma * (std::pow(300.0, 4) - std::pow(245.0, 4));
    const double rows[][3] = {{T0, 276.9252, 5e-5},
                              {T1, 306.9314, 5e-5},
                              {T1 - T0, 30.0061, 5e-5},
                              {black, 254.996, 1e-3},  // 254.9967 truncated: one unit
                              {0.92 * black, 234.597, 5e-4},
                              {0.18 * black, 45.899, 5e-4},
                              {sky.radiative(0.92, T0), 118.837, 5e-4},
                              {sky.radiative(0.18, T1), 53.809, 5e-4},
                              {4.5 * (300 - T0), 103.837, 5e-4},
                              {4.5 * (T1 - 300), 31.191, 5e-4}};
    double worst = 0;
    for (const auto& r : rows) worst = std::fmax(worst, std::fabs(r[0] - r[1]) / r[2]);
    s.check("EC1's states and flux budget with physis's σ: |error| ÷ half the last printed digit", worst, 1.0);
  }

  {
    struct Regime {
      SkyEnvironment env;
      double T0, T1, dT;
    };
    const Regime table[] = {{{300, 245, 4.5}, 276.93, 306.93, 30.01}, {{300, 245, 12}, 287.30, 302.98, 15.68}, {{305, 275, 4.5}, 291.23, 314.63, 23.40}, {{300, 290, 4.5}, 296.15, 313.13, 16.97}, {{304, 251, 4.5}, 281.03, 310.74, 29.71}};
    double worst = 0;
    std::vector<double> T0, T1;
    for (const auto& r : table) {
      T0.push_back(r.env.equilibrium(0.92, 15)), T1.push_back(r.env.equilibrium(0.18, 85));
      worst = std::fmax(worst, std::fmax(std::fabs(T0.back() - r.T0), std::fmax(std::fabs(T1.back() - r.T1), std::fabs(T1.back() - T0.back() - r.dT))) / 5e-3);
    }
    worst = std::fmax(worst, std::fabs(T0[1] - T0[0] - 10.37) / 5e-3);
    worst = std::fmax(worst, std::fabs(100 * (1 - (T1[1] - T0[1]) / (T1[0] - T0[0])) - 47.7) / 5e-2);
    worst = std::fmax(worst, std::fabs(305 - T0[2] - 13.77) / 5e-3);
    worst = std::fmax(worst, std::fabs(300 - T0[3] - 3.85) / 5e-3);
    s.check(text("the climate-stress table and its text: |error| ÷ half the last printed digit (the warming shifts are +%.4f and +%.4f K; printed +4.10 and +3.81)", T0[4] - T0[0], T1[4] - T1[0]), worst, 1.0);
  }

  {
    const auto c = contrast_enclosure(sky, 0.92, 15, 0.18, 85);
    const bool printed = std::fabs(c.lower - 29.15) < 5e-3 && std::fabs(c.upper - 30.85) < 5e-3 && std::fabs(0.5 * (c.upper - c.lower) / c.contrast() - 0.028) < 5e-4;
    calx::random::Stream rng(20261209, 1, 0, 0);  // keyed: (seed, the enclosure test, 0, 0)
    int violations = 0, tried = 0;
    while (tried < 2000) {
      const SkyEnvironment env{rng.uniform(270, 320), rng.uniform(200, 290), rng.uniform(1, 20)};
      if (!(env.sky < env.ambient)) continue;
      const double e1 = rng.uniform(0.05, 0.6), e0 = rng.uniform(e1 + 0.05, 1.0), q0 = rng.uniform(0, 100), q1 = rng.uniform(q0, 300);
      const double black = sigma * (std::pow(env.ambient, 4) - std::pow(env.sky, 4));
      if (!(q0 < e0 * black && q1 > e1 * black)) continue;  // the theorem's two criteria
      tried++;
      const auto r = contrast_enclosure(env, e0, q0, e1, q1);
      if (!(r.lower <= r.contrast() * (1 + 1e-12) && r.contrast() <= r.upper * (1 + 1e-12))) violations++;
    }
    s.require("the enclosure [29.15, 30.85] K holds 30.0061 K to ±2.8% as printed, and holds on 2000 random switches meeting the theorem's criteria",
              printed && c.lower < c.contrast() && c.contrast() < c.upper && violations == 0,
              text("[%.4f, %.4f] K, drive %.4f W/m², violations %.0f", c.lower, c.upper, c.drive, violations));
  }

  {
    const SwitchingEmissivity fixed{0.92, 0.92, 295, 295, 2};
    RadiativeSwitch r(sky, fixed, 1e3, 15);
    const double Ts = sky.equilibrium(0.92, 15), rate = sky.relaxation_rate(0.92, Ts, 1e3);
    r.set_state(Ts + 0.01, 0);
    r.evolve(100, 0.5);
    const double d1 = r.temperature() - Ts;
    r.evolve(200, 0.5);
    const double d2 = r.temperature() - Ts, measured = std::log(d1 / d2) / 200;
    r.set_state(350, 0);
    double worst = 0;
    for (int k = 1; k <= 200; k++) {
      r.evolve(10, 0.5);
      worst = std::fmax(worst, std::fabs(r.temperature() - Ts) / (std::fabs(350 - Ts) * std::exp(-4.5 * 10 * k / 1e3)));
    }
    s.require("the lemma: the return to T* runs at (4εσT*³ + h)/C_A (relative 1e−4); from 350 K the distance stays within its start × e^{−ht/C_A}",
              std::fabs(measured / rate - 1) < 1e-4 && worst <= 1, text("rate %.6e against %.6e 1/s; largest ratio to the bound %.3f", measured, rate, worst));
  }

  const auto vo2 = RadiativeSwitch::monograph();
  {
    const double Tc = vo2.centre(), dT = 1e-4;
    const double slope = (vo2.rejection_on_branch(Tc + dT, true) - vo2.rejection_on_branch(Tc - dT, true)) / (2 * dT);
    const double gain = vo2.feedback_gain(), drive = sigma * (std::pow(Tc, 4) - std::pow(245.0, 4));
    s.require("finding: R′(T_c) = G₀(1 − Γ) with Γ = 2.7036 and σ(T_c⁴ − T_sky⁴) = 225.13 W/m², where the monograph prints 225.35 and 2.707",
              std::fabs(slope / (vo2.background_slope() * (1 - gain)) - 1) < 1e-6 && std::fabs(gain - 2.7036) < 5e-5 && std::fabs(drive - 225.13) < 5e-3 && std::fabs(gain - 2.707) > 3e-3,
              text("Γ = %.5f, σ(T_c⁴ − T_sky⁴) = %.4f W/m², G₀ = %.4f W/(m² K)", gain, drive, vo2.background_slope()));
  }

  const auto window = vo2.window();
  {
    const bool folds = std::fabs(vo2.rejection_slope_on_branch(window.jump_up_at, true)) < 1e-9 && std::fabs(vo2.rejection_slope_on_branch(window.jump_down_at, false)) < 1e-9;
    s.require("finding: the exact window is 60.12 to 128.02 W/m² (67.90 wide); the monograph's bound 21.85 holds, its frozen formula gives 65.60, its \"≈ 62.6\" is neither",
              folds && std::fabs(window.upper - 128.02) < 5e-3 && std::fabs(window.lower - 60.12) < 5e-3 && vo2.window_bound() < window.width() &&
                  std::fabs(vo2.window_bound() - 21.85) < 5e-3 && std::fabs(vo2.window_estimate() - 65.60) < 5e-3 && std::fabs(62.6 - window.width()) > 5 && std::fabs(62.6 - vo2.window_estimate()) > 2 &&
                  window.lower < vo2.symmetric_forcing() && vo2.symmetric_forcing() < window.upper,
              text("q₋ = %.4f at %.3f K, q₊ = %.4f at %.3f K", window.lower, window.jump_down_at, window.upper, window.jump_up_at));
  }

  {
    const double fast = 0.01, slow = fast / 8, h = 2;
    const double up_fast = sweep(vo2, 40, 170, fast, 295, h) - window.upper, up_slow = sweep(vo2, 40, 170, slow, 295, h) - window.upper;
    const double down_fast = window.lower - sweep(vo2, 170, 30, fast, 295, h), down_slow = window.lower - sweep(vo2, 170, 30, slow, 295, h);
    const double ratio_up = up_fast / up_slow, ratio_down = down_fast / down_slow;
    s.require("a slow sweep jumps after each fold, never before, its overshoot falling as rate^{2/3} (ratio 4 ± 0.8 for rates 8 apart)",
              up_slow > 0 && down_slow > 0 && std::fabs(ratio_up - 4) < 0.8 && std::fabs(ratio_down - 4) < 0.8,
              text("overshoots up %.4f, %.4f, down %.4f, %.4f W/m²", up_fast, up_slow, down_fast, down_slow));
  }

  {
    const double qs = vo2.symmetric_forcing();
    const auto eq = vo2.equilibria(qs, true);
    bool signs = eq.size() == 3 && vo2.rejection_slope_on_branch(eq[0], true) > 0 && vo2.rejection_slope_on_branch(eq[1], true) < 0 && vo2.rejection_slope_on_branch(eq[2], true) > 0;
    RadiativeSwitch r = vo2;
    auto settle = [&](double T0) {
      r.set_absorbed(qs), r.set_state(T0, T0 > 295 ? 1.0 : 0.0), r.evolve(5000, 2);
      return r.temperature();
    };
    const double below = settle(eq[1] - 0.5), above = settle(eq[1] + 0.5);
    r.set_absorbed(qs), r.set_state(eq[0], 0), r.evolve(2000, 2);
    r.set_absorbed(window.upper + 20), r.evolve(1500, 2), r.set_absorbed(qs), r.evolve(5000, 2);
    const double written = r.temperature();
    r.set_absorbed(window.lower - 20), r.evolve(1500, 2), r.set_absorbed(qs), r.evolve(5000, 2);
    const double erased = r.temperature();
    const double margin = std::fmin(window.upper - qs, qs - window.lower);
    r.set_absorbed(qs - margin + 1), r.evolve(20000, 2);
    const double kept = r.temperature();
    r.set_absorbed(qs + margin + 1), r.evolve(20000, 2);
    const double flipped = r.temperature();
    const bool latch = std::fabs(below - eq[0]) < 1e-6 && std::fabs(above - eq[2]) < 1e-6 && std::fabs(written - eq[2]) < 1e-6 && std::fabs(erased - eq[0]) < 1e-6 && kept < 295 && flipped > 295;
    const bool not_ec1 = std::fabs(eq[0] - 286.55) < 5e-3 && std::fabs(eq[2] - 309.77) < 5e-3 && vo2.equilibria(15, true).size() == 1 && vo2.equilibria(15, false).size() == 1 && vo2.equilibria(15, false)[0] < 295;
    s.require("finding: at q_sym three equilibria 286.55, 295.00, 309.77 K (stable, unstable, stable), written and erased by pulses, kept within the margin and flipped beyond it; not EC1's 276.93 and 306.93 K, and at 15 W/m² no warm state",
              signs && latch && not_ec1, text("equilibria %.4f %.4f %.4f K at %.4f W/m²", eq.size() > 0 ? eq[0] : 0, eq.size() > 1 ? eq[1] : 0, eq.size() > 2 ? eq[2] : 0, qs));
  }

  {
    const auto wide = RadiativeSwitch::monograph(6);
    const auto w6 = wide.window();
    const double h = 2, fast = 0.01, slow = fast / 8;
    const double up_fast = sweep(wide, 30, 200, fast, 295, h) - w6.upper, up_slow = sweep(wide, 30, 200, slow, 295, h) - w6.upper;
    const double down_fast = w6.lower - sweep(wide, 200, 20, fast, 295, h), down_slow = w6.lower - sweep(wide, 200, 20, slow, 295, h);
    s.require("with 6 K of intrinsic hysteresis the window is 42.43 to 155.53 W/m²; the play rule's sweep jumps past each edge, the overshoot falling as rate^{2/3} (ratio 4 ± 0.8)",
              std::fabs(w6.lower - 42.43) < 5e-3 && std::fabs(w6.upper - 155.53) < 5e-3 && up_slow > 0 && down_slow > 0 && std::fabs(up_fast / up_slow - 4) < 0.8 && std::fabs(down_fast / down_slow - 4) < 0.8,
              text("q₋ = %.4f, q₊ = %.4f W/m²; overshoots up %.3f, %.3f", w6.lower, w6.upper, up_fast, up_slow) + text(", down %.3f, %.3f W/m²", down_fast, down_slow));
  }

  {
    const double kB = 1.380649e-23, s0 = sky.entropy_production(0.92, 15, 5778), s1 = sky.entropy_production(0.18, 85, 5778);
    const double tur = 2 * kB / (0.13632 * 1.0 * 100);
    const double a = 4 * 0.85 * sigma * std::pow(300.0, 3), b = 4 * 0.7 * 0.85 * 0.85 * sigma * std::pow(300.0, 3), gamma = b / (4.5 + a);
    const double depth = std::log(30.0) / std::log(1 / gamma);
    s.require("entropy audit 0.13633 and 0.30889 W/(m² K) (printed 0.13632, 0.30888), 9.87e21 and 2.24e22 k_B/s, TUR floor 2.03e−24; cascade γ = 0.319, L_max = ⌊2.98⌋ = 2",
              std::fabs(s0 - 0.13632) < 2e-5 && std::fabs(s1 - 0.30888) < 2e-5 && std::fabs(s0 / kB / 9.87e21 - 1) < 1e-3 && std::fabs(s1 / kB / 2.24e22 - 1) < 2e-3 && std::fabs(tur / 2.03e-24 - 1) < 3e-3 &&
                  std::fabs(gamma - 0.319) < 5e-4 && std::floor(depth) == 2,
              text("σ̇ = %.6f and %.6f W/(m² K), γ = %.5f, ln30/ln(1/γ) = %.4f", s0, s1, gamma, depth));
  }

  return s.done();
}
