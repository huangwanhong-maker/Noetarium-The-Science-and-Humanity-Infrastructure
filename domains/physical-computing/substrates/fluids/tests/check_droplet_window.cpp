// Checks of the droplet junction's resistance window (droplet_window.hpp).
//
// - EC2's junction (R_b = 1, R_m = 1.4, ΔR = 0.9): the bypass carries 1.4/2.4 = 0.583333 of the flow before the first
//   droplet and the main branch 1.9/3.3 = 0.575758 before the second; the margins are 0.166667 and 0.151515 (absolute
//   5e−7, the ledger's six decimals).
// - The worst corners: on a grid of 21 points in each tolerance (21² and 21³ points), no point has a smaller margin
//   than the corner the window takes (1e−15).
// - The exact window: at its lower and upper bounds the worst margins equal η (relative 1e−12), and just inside both
//   the junction is deterministic.
// - The monograph's window (η = 0.1, δ_R = 0.05, δ_ΔR = 0.05): at R_m just above its lower bound the worst first margin
//   falls below η; its upper bound lies 2δ_R η/(1 + η) below the exact one (relative 1e−12); its lower bound
//   2δ_R η/(1 − η) below the exact one (relative 1e−12).

#include <physical_computing/fluids/droplet_window.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cstdio>

using physical_computing::fluids::DropletJunction;

int main() {
  calx::verification::Suite s;

  {  // EC2.
    const DropletJunction j;
    s.check("EC2: the bypass carries 0.583333 before the first droplet (absolute)", DropletJunction::bypass_share(1.0, 1.4) - 0.583333, 5e-7);
    s.check("EC2: the main branch carries 0.575758 before the second (absolute)", 1 - DropletJunction::bypass_share(1.9, 1.4) - 0.575758, 5e-7);
    s.check("EC2: the first choice's margin is 0.166667 (absolute)", j.first_margin() - 0.166667, 5e-7);
    s.check("EC2: the second choice's margin is 0.151515 (absolute)", j.second_margin() - 0.151515, 5e-7);
  }

  DropletJunction d;
  d.margin = 0.1, d.tolerance = 0.05, d.increment_tolerance = 0.05;

  {  // The worst corners.
    double first = 1e9, second = 1e9;
    for (int a = 0; a <= 20; a++)
      for (int b = 0; b <= 20; b++) {
        const double rb = d.bypass + d.tolerance * (a / 10.0 - 1), rm = d.main + d.tolerance * (b / 10.0 - 1);
        first = std::min(first, DropletJunction::asymmetry(rb, rm));
        for (int c = 0; c <= 20; c++) {
          const double dr = d.increment + d.increment_tolerance * (c / 10.0 - 1);
          second = std::min(second, -DropletJunction::asymmetry(rb + dr, rm));
        }
      }
    s.check("corners: no point of the tolerance box has a smaller first margin than the corner (absolute)", std::max(0.0, d.worst_first_margin() - first), 1e-15);
    s.check("corners: nor a smaller second margin (absolute)", std::max(0.0, d.worst_second_margin() - second), 1e-15);
  }

  {  // The exact window, and the monograph's.
    const auto [lo, hi] = d.window();
    const auto [mlo, mhi] = d.monograph_window();
    auto at = [&](double rm) {
      DropletJunction x = d;
      x.main = rm;
      return x;
    };
    s.check("window: at the lower bound the worst first margin is η (relative)", at(lo).worst_first_margin() / d.margin - 1, 1e-12);
    s.check("window: at the upper bound the worst second margin is η (relative)", at(hi).worst_second_margin() / d.margin - 1, 1e-12);
    s.require("window: just inside both bounds the junction is deterministic", at(lo + 1e-9).deterministic() && at(hi - 1e-9).deterministic());
    const double inside = mlo + 1e-6;
    char detail[160];
    std::snprintf(detail, sizeof detail, "R_m = %.6f: worst first margin %.6f against eta = %.2f", inside, at(inside).worst_first_margin(), d.margin);
    s.require("monograph: just above its lower bound the worst first margin falls below η", at(inside).worst_first_margin() < d.margin, detail);
    s.check("monograph: its lower bound lies 2δ_R η/(1 − η) below the exact one (relative)", (lo - mlo) / (2 * d.tolerance * d.margin / (1 - d.margin)) - 1, 1e-12);
    s.check("monograph: its upper bound lies 2δ_R η/(1 + η) below the exact one (relative)", (hi - mhi) / (2 * d.tolerance * d.margin / (1 + d.margin)) - 1, 1e-12);
    std::printf("  eta = 0.1, delta_R = 0.05, delta_dR = 0.05: the exact window of R_m is [%.6f, %.6f]; the monograph's [%.6f, %.6f]\n", lo, hi, mlo, mhi);
    std::printf("  EC2's R_m = 1.4 is %s under these tolerances (worst margins %.4f and %.4f)\n", at(1.4).deterministic() ? "deterministic" : "not deterministic",
                at(1.4).worst_first_margin(), at(1.4).worst_second_margin());
  }

  return s.done();
}
