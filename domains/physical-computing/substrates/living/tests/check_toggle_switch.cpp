// Checks of the genetic toggle switch (toggle_switch.hpp).
//
// - The boundary of bistability, found by bisecting the drive and counting equilibria, is the symmetric
//   threshold of ch46's derivation, α̃_crit(n) = n (n−1)^{−(n+1)/n}, for five cooperativities.
// - The closed form ch46 prints, n/(n−1)^{(n−1)/n}, is that only at n = 2; above it the printed value exceeds
//   the boundary by exactly (n−1)^{2/n}, so at n = 4 it calls a bistable latch monostable.
// - Without cooperativity (n₁n₂ ≤ 1) there is one equilibrium at every drive on a grid.
// - det J = 1 − (the loop gain of ch46's eq. (toggle_cusp)) at a fixed point, and not away from one.
// - The eigenvalues at the saddle agree with those of a numerically differentiated Jacobian.
// - The cusp branch is a saddle-node boundary: F = 0 and the loop gain is 1 there, and crossing it in one
//   drive alone turns one equilibrium into three; at its tip both drives turn, and for n₁ = n₂ = 2 that tip
//   is the symmetric threshold, which ties the theorem's parts 2 and 3 together.
// - An inducer pulse sets the latch, which holds after the inducer is gone; too short a pulse does not.
// - The simulated time to flip is the exact mean exit time of the master equation, and the simulated runs'
//   survival beyond that mean is the law's.
// - The ATP ledger reproduces ch50's 0.17 fJ for a 1 kb transcript; its 300-amino-acid protein comes to
//   0.112 fJ, where the chapter's table prints 0.11 pJ, a thousandfold.

#include <physical_computing/living/toggle_switch.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace physical_computing;

namespace {

// The least drive at which the symmetric toggle has three equilibria, by bisection: no closed form used.
double bistability_boundary(double n) {
  double lo = 1e-3, hi = 50.0;
  for (int k = 0; k < 80; k++) {
    const double m = 0.5 * (lo + hi);
    living::Toggle t;
    t.drive_u = t.drive_v = m, t.hill_on_u = t.hill_on_v = n;
    (t.bistable() ? hi : lo) = m;
  }
  return 0.5 * (lo + hi);
}

// The eigenvalues of a 2 × 2 matrix given as rows, by the quadratic formula.
std::array<double, 2> eigen2(double a, double b, double c, double d) {
  const double tr = a + d, det = a * d - b * c;
  const double r = std::sqrt(std::max(tr * tr / 4 - det, 0.0));
  return {tr / 2 - r, tr / 2 + r};
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. The threshold is the boundary.
  double worst = 0;
  for (double n : {1.5, 2.0, 3.0, 4.0, 6.0}) {
    const double found = bistability_boundary(n), expected = living::Toggle::critical_drive(n);
    worst = std::max(worst, std::fabs(found - expected) / expected);
  }
  // The count resolves the boundary only as finely as its scan: the merging roots part like √(α̃ − α̃_crit),
  // so a grid of 6000 over the interval places the boundary to about 1e-7 relative.
  s.check("toggle: the counted boundary of bistability is α̃_crit(n) = n (n−1)^{−(n+1)/n}", worst, 1e-6);

  // 2. ch46's printed closed form.
  s.check("toggle: ch46's printed α̃_crit agrees with the derivation at n = 2",
          living::Toggle::critical_drive_as_printed(2) - living::Toggle::critical_drive(2), 1e-15);
  double gap = 0;
  for (double n : {3.0, 4.0, 6.0})
    gap = std::max(gap, std::fabs(living::Toggle::critical_drive_as_printed(n) / living::Toggle::critical_drive(n) - std::pow(n - 1, 2 / n)));
  s.check("toggle: above n = 2 the printed form is the derivation times (n−1)^{2/n}", gap, 1e-14);
  {
    living::Toggle t;
    t.hill_on_u = t.hill_on_v = 4;
    t.drive_u = t.drive_v = living::Toggle::critical_drive_as_printed(4);  // 4/3^{3/4}, the chapter's 1.7548
    s.require("toggle: at the printed threshold for n = 4 the latch is already bistable", t.bistable());
  }

  // 3. No bistability without cooperativity (ch46's Part 1).
  bool always_one = true;
  const std::vector<std::array<double, 2>> weak{{0.5, 2.0}, {0.8, 1.25}, {1.0, 1.0}, {0.5, 1.0}, {0.9, 0.9}};
  for (const auto& pair : weak)
    for (double a1 = 0.25; a1 <= 8.0; a1 *= 2)
      for (double a2 = 0.25; a2 <= 8.0; a2 *= 2) {
        living::Toggle t;
        t.hill_on_u = pair[0], t.hill_on_v = pair[1];  // n₁n₂ ≤ 1
        t.drive_u = a1, t.drive_v = a2;
        if (t.equilibria().size() != 1) always_one = false;
      }
  s.require("toggle: with n₁n₂ ≤ 1 there is exactly one equilibrium at every drive on the grid", always_one);

  // 4. The determinant and the loop gain.
  {
    living::Toggle t;
    t.drive_u = 4, t.drive_v = 2.5, t.hill_on_u = 2, t.hill_on_v = 3;
    double worst_fixed = 0;
    for (const auto& e : t.equilibria())
      worst_fixed = std::max(worst_fixed, std::fabs(t.jacobian_determinant(e[0], e[1]) - (1 - t.loop_gain(e[0], e[1]))));
    s.check("toggle: det J = 1 − the loop gain at every fixed point", worst_fixed, 1e-9);
    s.require("toggle: away from the nullclines the two differ",
              std::fabs(t.jacobian_determinant(0.3, 0.3) - (1 - t.loop_gain(0.3, 0.3))) > 0.5);
  }

  // 5. The saddle's eigenvalues against a numerically differentiated Jacobian.
  {
    living::Toggle t;
    const double n = 2.5;
    t.hill_on_u = t.hill_on_v = n;
    t.drive_u = t.drive_v = 3 * living::Toggle::critical_drive(n);
    const auto e = t.equilibria();
    s.require("toggle: three equilibria well above the threshold", e.size() == 3);
    const auto& saddle = e[1];
    const auto mine = t.eigenvalues_at(saddle[0], saddle[1]);
    const auto J = physis::dynamics::jacobian(t, 0.0, physis::dynamics::State{saddle[0], saddle[1]}, 1e-5);
    const auto num = eigen2(J(0, 0), J(0, 1), J(1, 0), J(1, 1));
    s.check("toggle: the saddle's eigenvalues, analytic against numerical",
            std::max(std::fabs(mine[0] - num[0]), std::fabs(mine[1] - num[1])), 1e-6);
    s.require("toggle: the middle equilibrium is a saddle", mine[0] < 0 && mine[1] > 0);
  }

  // 6. The cusp branch.
  {
    const double n1 = 3, n2 = 2;  // hill_on_v = n₁, hill_on_u = n₂
    const double least = living::Toggle::cusp_least_u(n2, n1);
    double worst_res = 0, worst_gain = 0;
    bool folds = true;
    const double tip = living::Toggle::cusp_tip_u(n2, n1);
    for (double f : {1.1, 2.5, 5.0}) {  // away from the tip, where the branch turns and the fold is degenerate
      const double u = least * f;
      const living::Toggle t = living::Toggle::on_cusp(u, n2, n1);
      const double v = t.drive_v / (1 + std::pow(u, n1));
      worst_res = std::max(worst_res, std::fabs(t.residual(u)));
      worst_gain = std::max(worst_gain, std::fabs(t.loop_gain(u, v) - 1));
      living::Toggle up = t, down = t;  // crossing the branch in α̃₁ alone, at fixed α̃₂
      up.drive_u *= 1.02, down.drive_u *= 0.98;
      const std::size_t a = up.equilibria().size(), b = down.equilibria().size();
      if (std::min(a, b) != 1 || std::max(a, b) != 3) folds = false;
    }
    s.check("toggle: on the cusp branch F(u) = 0", worst_res, 1e-12);
    s.check("toggle: on the cusp branch the loop gain is 1", worst_gain, 1e-12);
    s.require("toggle: crossing the branch in one drive turns one equilibrium into three", folds);
    // At the tip both drives turn: ch46's dα̃₁/du = dα̃₂/du = 0.
    const double h = 1e-6;
    const auto slope = [&](double u, bool first) {
      const living::Toggle a = living::Toggle::on_cusp(u + h, n2, n1), b = living::Toggle::on_cusp(u - h, n2, n1);
      return ((first ? a.drive_u : a.drive_v) - (first ? b.drive_u : b.drive_v)) / (2 * h);
    };
    s.check("toggle: at the tip of the cusp the second drive turns too", slope(tip, false), 1e-5);
    s.require("toggle: and the first turns there by construction", std::fabs(slope(tip, true)) < 1e-5);
    const living::Toggle symmetric_tip = living::Toggle::on_cusp(living::Toggle::cusp_tip_u(2, 2), 2, 2);
    s.check("toggle: for n₁ = n₂ = 2 the tip is the symmetric threshold α̃_crit(2)",
            std::max(std::fabs(symmetric_tip.drive_u - living::Toggle::critical_drive(2)),
                     std::fabs(symmetric_tip.drive_v - living::Toggle::critical_drive(2))),
            1e-9);
  }

  // 7. The inducer pulse.
  {
    living::Toggle t;
    t.drive_u = t.drive_v = 5, t.leak = 0.02;
    const auto e = t.equilibria();
    s.require("toggle: the symmetric latch at a drive of 5 has two stable states", e.size() == 3);
    const std::array<double, 2> low{e.front()[0], e.front()[1]};  // u low, v high
    s.require("toggle: it starts reset", !living::Toggle::set_high(low));
    const double least = t.flip_time(low, 8, 1);
    s.require("toggle: an inducer that relieves u's repression sets the latch", std::isfinite(least));
    const auto after = t.pulse(low, 8, 1, 2 * least, 200);
    s.require("toggle: the latch holds once the inducer is gone", living::Toggle::set_high(after));
    const auto brief_pulse = t.pulse(low, 8, 1, 0.5 * least, 200);
    s.require("toggle: half that pulse leaves it reset", !living::Toggle::set_high(brief_pulse));
    const living::HoldingCost cost;
    const double minutes = least * cost.seconds_per_time_unit() / 60;
    s.check("toggle: the least pulse that sets the latch, against ch46's 30 to 120 min", minutes - 75, 45, "min");
  }

  // 8. The stochastic flip: simulation against the master equation.
  {
    living::ToggleCounts c;
    c.law.drive_u = c.law.drive_v = 3;
    c.volume = 5, c.cap = 30;  // 465 states in the high half: one inverse and one exponential
    const auto start = c.high_state();
    const auto law = c.flip_law(start[0], start[1]);
    const double exact = law.moment(1);
    const std::size_t runs = 600;
    const auto t = c.simulate_flips(11, runs, start[0], start[1]);
    double mean = 0;
    for (double x : t) mean += x;
    mean /= static_cast<double>(runs);
    double variance = 0;
    for (double x : t) variance += (x - mean) * (x - mean);
    variance /= static_cast<double>(runs - 1);
    const double error = std::sqrt(variance / static_cast<double>(runs));
    s.check("toggle: the simulated mean time to flip is the exact mean exit time", mean - exact, 3 * error, "1/γ");
    const double survives = law.survival(exact);  // one matrix exponential, not a bisected quantile
    std::size_t beyond = 0;
    for (double x : t) beyond += (x > exact ? 1 : 0);
    const double share = static_cast<double>(beyond) / static_cast<double>(runs);
    s.check("toggle: the simulated runs' survival at the exact mean is the law's", share - survives,
            3 * std::sqrt(survives * (1 - survives) / static_cast<double>(runs)));
  }

  // 9. The ATP ledger.
  {
    const living::HoldingCost cost;
    s.check("toggle: a 1 kb transcript costs ch50's 0.17 fJ", cost.energy_per_transcript() - 1.66054e-16, 1e-20, "J");
    s.check("toggle: a 300-amino-acid protein costs 0.112 fJ", cost.energy_per_protein() - 1.12086e-16, 1e-20, "J");
    s.require("toggle: that is a thousandth of the 0.11 pJ ch50's table prints",
              std::fabs(cost.energy_per_protein() / 0.11e-12 - 1e-3) < 5e-5);
    s.check("toggle: one hydrolysis is 28.9 of Landauer's minima", cost.landauer_multiple_per_hydrolysis() - 28.92, 0.01);
    s.require("toggle: holding a thousand repressors is a small part of the cell's 1.66 pW",
              cost.share_of_maintenance() > 1e-5 && cost.share_of_maintenance() < 1e-3);
    s.require("toggle: holding the bit for a second costs thousands of Landauer minima",
              cost.landauer_multiple_per_second() > 1e3 && cost.landauer_multiple_per_second() < 1e6);
  }

  // The description.
  {
    const living::Toggle t;
    const auto d = t.describe();
    s.require("toggle: the description names containment among its hazards", !d.materials.hazards.empty());
    s.require("toggle: it offers a bit", d.outputs.size() == 2 && d.outputs[0].unit == "bit");
  }

  return s.done();
}
