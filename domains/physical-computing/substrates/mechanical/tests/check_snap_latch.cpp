// Checks of the snap-through latch (snap_latch.hpp).
//
// - EC4's figures from the closed forms: q_eq = 0.702935, ΔU = 0.518824, F_c = 1.136351 N, E_sw = 7.987811 mJ at
//   L₀ = 1 cm (the suite's printed values, to their six decimals); the equilibria at F_c meet at −q_s and 2q_s.
// - The exact barrier near the snap against the monograph's law (32√6/81) ΔU ε^{3/2}: the relative error falls
//   as ε (the term in √ε cancels), checked at ε = 10⁻² and 10⁻³.
// - A dead load cycled quasistatically between ∓1.5 F_c dissipates the loop area 6ΔU L₀ for an underdamped and
//   an overdamped cell alike; the excess over 6ΔU, from the finite ramp, shrinks as the ramp slows (the delayed
//   snap's overshoot, of order rate^{2/3}).
// - Through a spring of stiffness k₂/2 the cycle dissipates 2 · 3(k₂ − k_l)²/(4k₄) L₀; through a spring stiffer
//   than k₂ it dissipates almost nothing (the residue being viscous, of order the ramp's rate).
// - Kramers's retention time tends to the transition-state time 2π/ω_a e^{βΔU} without friction and to
//   2πγ/(m ω_a ω_b) e^{βΔU} at high friction.
// - NAND, NOR, AND and OR from both prior states of the output at J₀ = 1.05 J*, J* solving J q_eq = F_c(k₂ − 2J)
//   (ch. 25's condition); NAND fails at 0.95 J*.
// - The three-phase register carries 12 random bits from the input to the seventh cell, one cell per slot, and
//   its clocks' work more than halves when the slots double: clocked switching tends to no dissipation as it
//   slows, unlike a snap under a dead load.
// - ch. 29's break-even event rate at the lemma's example (10 mW idle, 16 mJ per event): 0.625 Hz; the wall-plug
//   account's ratio equals the closed form, and the latch leaves no boundary missing.

#include <cmath>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <physical_computing/mechanical/snap_latch.hpp>

using calx::verification::Suite;
namespace mech = physical_computing::mechanical;

int main() {
  Suite s;
  const mech::QuarticWell w;  // EC4: k₂ = 4.2, k₄ = 8.5, L₀ = 1 cm

  // ---- the closed forms against EC4 -----------------------------------------------------------------------------------------------
  {
    const double err = std::abs(w.well() - 0.702935) + std::abs(w.barrier() - 0.518824) + std::abs(w.snap_force() - 1.136351) +
                       std::abs(w.monograph_switching_energy() * 1e3 - 7.987811);
    s.check("EC4's q_eq, dU, F_c and E_sw reproduced (sum of errors)", err, 4 * 5e-7);
    const auto q = w.equilibria(w.snap_force() * (1 - 1e-12));
    s.check("at F_c the lower well meets the saddle at -q_s, the other well at 2 q_s",
            std::abs(q[0] + w.spinodal()) + std::abs(q[1] + w.spinodal()) + std::abs(q[2] - w.landing()), 1e-5);
  }

  // ---- the barrier near the snap ---------------------------------------------------------------------------------------------------
  {
    auto rel = [&](double eps) { return std::abs(w.barrier_at(w.snap_force() * (1 - eps)) / w.barrier_law(eps) - 1); };
    const double e2 = rel(1e-2), e3 = rel(1e-3);
    s.check("barrier law (32 sqrt6/81) dU eps^1.5 at eps = 1e-3 (relative)", e3, 1e-2);
    s.check("its error falls as eps (no sqrt(eps) term): ratio at 1e-2 and 1e-3 near 10", std::abs(e2 / e3 / 10 - 1), 0.05);
  }

  // ---- dissipation of a switch ------------------------------------------------------------------------------------------------------
  {
    const double Fc = w.snap_force();
    auto dead_cycle = [&](double damping, double duration) {
      mech::SnapLatch latch(w, 1.0, damping);
      latch.set(w.equilibria(-1.5 * Fc)[0]);
      const auto steps = static_cast<std::size_t>(duration / 0.02);
      return latch.ramp_dead(-1.5 * Fc, 1.5 * Fc, duration, steps) + latch.ramp_dead(1.5 * Fc, -1.5 * Fc, duration, steps);
    };
    const double loop = 2 * w.dead_load_snap_dissipation();
    const double slow_u = dead_cycle(0.5, 32000), fast_u = dead_cycle(0.5, 4000);
    const double slow_o = dead_cycle(5.0, 64000);
    s.check("dead-load cycle dissipates 6 dU L0, underdamped (relative)", std::abs(slow_u / loop - 1), 5e-3);
    s.check("dead-load cycle dissipates 6 dU L0, overdamped (relative)", std::abs(slow_o / loop - 1), 5e-3);
    s.require("the excess over 6 dU shrinks as the ramp slows (by more than 8^(2/3)/2)",
              slow_u > loop && fast_u - loop > 2 * (slow_u - loop));

    auto spring_cycle = [&](double k_load, double duration) {
      mech::SnapLatch latch(w, 1.0, 1.0);
      mech::QuarticWell eff = w;
      eff.k2 = w.k2 - k_load;
      const double X0 = -2.0, X1 = 2.0;
      // Start at rest at the support's first position: the lower root of k₄q³ − (k₂ − k_l)q − k_l X₀ = 0.
      latch.set(eff.k2 > 0 ? eff.equilibria(k_load * X0)[0] : eff.equilibria(k_load * X0).back());
      const auto steps = static_cast<std::size_t>(duration / 0.02);
      return latch.ramp_spring(k_load, X0, X1, duration, steps) + latch.ramp_spring(k_load, X1, X0, duration, steps);
    };
    const double soft = spring_cycle(0.5 * w.k2, 128000);
    s.check("through a spring k2/2 a cycle dissipates 2 * 3(k2 - kl)^2/(4 k4) L0 (relative)",
            std::abs(soft / (2 * w.spring_snap_dissipation(0.5 * w.k2)) - 1), 1e-2);
    const double stiff = spring_cycle(1.5 * w.k2, 32000);
    s.check("through a spring stiffer than k2 a cycle dissipates almost nothing (/ 6 dU L0)", stiff / loop, 1e-3);
  }

  // ---- Kramers's limits ------------------------------------------------------------------------------------------------------------
  {
    mech::QuarticWell tiny = w;
    const double m = 1e-15, T = 300, kT = 1.380649e-23 * T;
    tiny.length = 20 * kT / w.barrier();  // ΔU L₀ = 20 kT
    const double wa = std::sqrt(2 * w.k2 / (tiny.length * m)), wb = std::sqrt(w.k2 / (tiny.length * m));
    const double gamma = 1e6 * m * wb;  // high friction: γ/m ≫ ω_b
    const double tst = 2 * std::numbers::pi / wa * std::exp(20.0);
    const double high = 2 * std::numbers::pi * gamma / (m * wa * wb) * std::exp(20.0);
    s.check("Kramers without friction: 2 pi/w_a e^(dU/kT) (relative)", std::abs(tiny.retention_time(m, 1e-30, T) / tst - 1), 1e-6);
    s.check("Kramers at high friction: 2 pi gamma/(m w_a w_b) e^(dU/kT) (relative)",
            std::abs(tiny.retention_time(m, gamma, T) / high - 1), 1e-6);
  }

  // ---- gates -----------------------------------------------------------------------------------------------------------------------
  {
    const double Js = mech::Gate::threshold(w);
    auto nand = [](int a, int b) { return 1 - (a & b); };
    auto nor = [](int a, int b) { return 1 - (a | b); };
    auto band = [](int a, int b) { return a & b; };
    auto bor = [](int a, int b) { return a | b; };
    const double J = 1.05 * Js;
    s.require("NAND, NOR, AND, OR from both prior outputs at 1.05 J*",
              mech::Gate(w, J, -1, +1).realises(nand) && mech::Gate(w, J, -1, -1).realises(nor) && mech::Gate(w, J, +1, -1).realises(band) &&
                  mech::Gate(w, J, +1, +1).realises(bor));
    s.require("NAND fails at 0.95 J* (the softened snap force is not reached)", !mech::Gate(w, 0.95 * Js, -1, +1).realises(nand));
  }

  // ---- the shift register ----------------------------------------------------------------------------------------------------------
  {
    calx::random::Stream rng(20261209, 71, 0, 0);
    std::vector<int> bits(12);
    for (auto& b : bits) b = static_cast<int>(rng.below(2));
    const std::size_t N = 7;
    mech::ShiftRegister reg(w, N, 0.5, 2.0, 30.0);
    const auto out = reg.run(3 * bits.size() + N + 1, [&](std::size_t k) { return k < bits.size() ? bits[k] : 0; });
    int wrong = 0;
    for (std::size_t k = 0; k < bits.size(); k++) wrong += out[3 * k + 1 + (N - 1)][N - 1] != bits[k];
    s.require("the three-phase register carries 12 random bits to the seventh cell", wrong == 0);
    mech::ShiftRegister slow(w, N, 0.5, 2.0, 60.0);
    slow.run(3 * bits.size() + N + 1, [&](std::size_t k) { return k < bits.size() ? bits[k] : 0; });
    s.require("the clocks' work more than halves when the slots double (adiabatic clocking)", slow.clock_work() < 0.5 * reg.clock_work());
  }

  // ---- energy against a controller -------------------------------------------------------------------------------------------------
  {
    s.check("ch. 29's break-even rate at 10 mW and 16 mJ: 0.625 Hz", std::abs(mech::breakeven_rate(10e-3, 0, 16e-3, 0) - 0.625), 1e-12);
    const double events = 24, seconds = 86400, eta = 0.5, Psup = 1e-6, Pidle = 10e-3, Ecmos = 10e-9;
    const auto acc = mech::latch_versus_controller(w, events, seconds, eta, Psup, Pidle, Ecmos);
    const double want = (Pidle * seconds + events * Ecmos) / (events * w.dead_load_snap_dissipation() / eta + Psup * seconds);
    const auto adv = physical_computing::computer::advantage(acc.latch, acc.controller, 0.1, 1.0);
    s.check("wall-plug ratio = closed form (relative)", std::abs(adv.ratio / want - 1), 1e-12);
    s.require("the latch's account leaves no boundary missing", acc.latch.missing().empty());
  }

  return s.done();
}
