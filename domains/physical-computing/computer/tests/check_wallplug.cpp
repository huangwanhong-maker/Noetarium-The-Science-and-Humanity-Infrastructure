// Checks of the wall-plug account and the crossover (wallplug.hpp).
//
// - The total is PUE times the six facility boundaries plus the consumables spread over their runs of reuse;
//   PUE does not multiply consumables, and reuse divides only them.
// - A boundary with no term is reported missing; the dominant boundary and the core's share are as summed by hand;
//   the declared share counts only declared terms.
// - The advantage ratio is the baseline's total over the substrate's; superiority needs R > 1 and the latency
//   ceiling met; R = 1 is a tie, not a win.
// - The crossover, in all four sign cases, against brute force over batch sizes 0 to 10⁴ on 2,000 random pairs of
//   affine energies: the substrate wins at N exactly when crossover() says so (the monograph's proposition is the
//   case "beyond", whose threshold is (E_setup,S − E_setup,B)/(e_op,B − e_op,S)); at N = N_crit neither wins.
// - Carnot: lifting 1 W from 4 K to 300 K needs 74 W at Carnot's coefficient, from 10 mK 29 999 W, and ten times
//   that at a tenth of Carnot.

#include <physical_computing/computer/wallplug.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

using namespace physical_computing;
using computer::Basis;
using computer::Boundary;

int main() {
  calx::verification::Suite s;

  computer::WallPlugAccount a(1.5, 10.0);
  a.add({"waveguide", Boundary::core, 2.0, Basis::derived, "model"});
  a.add({"ADC", Boundary::conversion, 30.0, Basis::declared, "a converter's figure of merit"});
  a.add({"DRAM", Boundary::memory_io, 28.0, Basis::declared, "a memory's energy per bit"});
  a.add({"laser", Boundary::drive, 25.0, Basis::declared, "wall-plug efficiency"});
  a.add({"heaters", Boundary::drive, 15.0, Basis::measured, "bench"});
  a.add({"reagent", Boundary::consumables, 50.0, Basis::declared, "synthesis energy"});
  const double by_hand = 1.5 * (2 + 30 + 28 + 25 + 15) + 50.0 / 10.0;
  s.check("wall plug: PUE · (facility terms) + consumables / reuse", a.total() - by_hand, 1e-12);
  s.check("wall plug: PUE does not multiply consumables", a.at(Boundary::consumables) - 5.0, 1e-15);
  s.check("wall plug: the drive boundary sums its terms under PUE", a.at(Boundary::drive) - 60.0, 1e-12);
  const auto miss = a.missing();
  s.require("wall plug: cooling and control are missing, not zero", miss.size() == 2 && miss[0] == Boundary::cooling && miss[1] == Boundary::control);
  s.require("wall plug: the dominant boundary is the drive", a.dominant() == Boundary::drive);
  s.check("wall plug: the core's share of the whole", a.core_share() - 3.0 / by_hand, 1e-15);
  s.check("wall plug: the declared share", a.declared_share() - (1.5 * (30 + 28 + 25) + 5.0) / by_hand, 1e-15);

  computer::WallPlugAccount cheap(1.0), dear(1.0);
  cheap.add({"core", Boundary::core, 4.0, Basis::derived, ""});
  dear.add({"core", Boundary::core, 8.0, Basis::derived, ""});
  const auto adv = computer::advantage(cheap, dear, 1e-3, 1e-2);
  s.check("advantage: the baseline's total over the substrate's", adv.ratio - 2.0, 1e-15);
  s.require("advantage: superior when R > 1 within the latency ceiling", adv.superior());
  s.require("advantage: not superior when the ceiling is missed", !computer::advantage(cheap, dear, 1.0, 1e-2).superior());
  s.require("advantage: a tie is not a win", !computer::advantage(cheap, cheap, 0.0, 1.0).superior());

  // The crossover against brute force.
  calx::random::Stream rng(20261209, 7, 0, 0);
  int disagreements = 0, seen[4] = {0, 0, 0, 0};
  for (int trial = 0; trial < 2000; trial++) {
    // Integers make ties at N_crit occur, and the tie rule is then tested too.
    const computer::Affine sub{std::floor(rng.uniform(0, 50)), std::floor(rng.uniform(0, 20))};
    const computer::Affine base{std::floor(rng.uniform(0, 50)), std::floor(rng.uniform(0, 20))};
    const auto c = computer::crossover(sub, base);
    seen[static_cast<int>(c.kind)]++;
    for (int n = 0; n <= 10000; n++)
      if ((sub.at(n) < base.at(n)) != c.wins_at(n)) disagreements++;
  }
  s.require("crossover: all four cases occur among the random pairs", seen[0] > 0 && seen[1] > 0 && seen[2] > 0 && seen[3] > 0);
  s.require("crossover: it agrees with brute force at every batch size of every pair", disagreements == 0);
  const auto prop = computer::crossover({1e6, 1e-12}, {0.0, 1e-9});
  s.check("crossover: the proposition's threshold (E_s − E_b)/(e_b − e_s)", prop.threshold - 1e6 / (1e-9 - 1e-12), 1e-3);
  s.require("crossover: at N_crit itself neither wins", computer::crossover({10, 1}, {0, 2}).threshold == 10 && !computer::crossover({10, 1}, {0, 2}).wins_at(10));
  const auto rev = computer::crossover({0, 3}, {10, 1});
  s.require("crossover: a lower setup with a higher marginal energy wins only below N_crit", rev.kind == computer::CrossoverKind::below && rev.wins_at(4) && !rev.wins_at(6));

  s.check("Carnot: 1 W lifted from 4 K to 300 K", computer::lift_work(1.0, 4.0, 300.0) - 74.0, 1e-12, "W");
  s.check("Carnot: 1 W lifted from 10 mK to 300 K", computer::lift_work(1.0, 0.01, 300.0) - 29999.0, 1e-9, "W");
  s.check("Carnot: at a tenth of Carnot, ten times the work", computer::lift_work(1.0, 4.0, 300.0, 0.1) - 740.0, 1e-10, "W");
  return s.done();
}
