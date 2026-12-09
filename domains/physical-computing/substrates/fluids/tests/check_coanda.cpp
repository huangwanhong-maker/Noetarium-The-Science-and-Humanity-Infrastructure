// Checks of the Coandă flip-flop (coanda.hpp): its closed forms, its dynamics, its gates and its cost.
//
// - The monograph's table of the flip-flop (ch. 18, tab:ch18_ec2_coanda_sweep; Re_c = 120, μ = 0.015, γ = 2.5):
//   θ*, θ_sn, u_snap and ΔV at Re = 150, 200, 260, 310 and 360, printed to six decimals (absolute 5e−7); Re = 100
//   has the centre alone.
// - The fold: three equilibria just below u_snap and one just above (the cubic's discriminant, relative 1e−9).
// - The dynamic fold: a sweep of the control at rate 1e−6 leaves the wall z₁ (r²/K)^{1/3} past u_snap, z₁ the first
//   zero of Ai(−s) (relative 1e−2: the Riccati inner problem leaves out the cubic term, of relative order
//   (r/K²)^{1/3} = 4e−3); at 1e−7 the overshoot falls as r^{2/3} (order 2/3 to 1e−2); the down sweep mirrors the
//   up sweep, so the loop is 2 (u_snap + Δu*) wide (relative 1e−9), the monograph's window 2 u_snap = 1.482 widened
//   by the delay.
// - Pulses: from a wall of the unbiased chamber, a pulse of 1.2 u_snap or 2 u_snap lasting 0.99 of pulse_time()
//   leaves the jet on its wall and one lasting 1.01 of it carries the jet to the other wall (the quadrature against
//   the integrator).
// - The bottleneck law: pulse_time() at overdrives 1e−6 and 4e−6, extrapolated in 1/√Δu, gives the coefficient
//   π/(3γa)^{1/4} (relative 1e−3); at the monograph's design overdrive of 0.4 u_snap the law is reported against the
//   exact pulse.
// - Gates: a chamber biased with h = −1.5 u_snap computes OR/NOR with each input at 1.2 times the threshold, and
//   AND/NAND with each at 0.75 times it, returning to rest when the inputs stop; the unbiased chamber is a
//   set/reset latch that holds (the four rows of each table).
// - Kramers: the exact mean first-passage time T from one wall to the other, times Kramers's rate k, extrapolated
//   from ΔV/D = 20 and 40 in D, is 1 (absolute 2e−3), and to the saddle 1/2: the mean time to flip is
//   1/k = √2 π/a · e^{ΔV/D}, twice the monograph's τ_ret = π/(√2 a) e^{ΔV/D} (a finding).
// - Langevin: 4000 noisy runs at ΔV/D = 2 (step 2e−3) flip in a mean time within 7e−2 of the exact
//   mean_passage_time() (four standard errors of a nearly exponential time, 6.3e−2, and 1e−2 for the scheme's
//   bias); every run flips.
// - Cost: one switch costs Q ΔP τ_sw = 2e−5 J (EC2's declared figures); against Landauer's bound at 298 K that is
//   the monograph's 7.0e15 (relative 5e−3, its rounding) and its TUR floor 2.028e−8 (relative 5e−4); the floor
//   inverts physis's precision_cost_bound (1e−12); against a CMOS inverter of 1–10 fJ the ratio is reported.
// - Wall plug: 20 gates on a blower of efficiency 0.1 against the monograph's 5 W electromechanical loop: the
//   advantage is 50 (relative 1e−12), the blower dominates, the core is the efficiency's share of the total, and
//   the loop that would tie draws 0.1 W.

#include <physical_computing/fluids/coanda.hpp>

#include <physical_computing/computer/wallplug.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

using physical_computing::fluids::CoandaFlipFlop;

namespace {

std::string number(double v) {
  char b[64];
  std::snprintf(b, sizeof b, "%.4g", v);
  return b;
}

CoandaFlipFlop at_reynolds(double re) {
  CoandaFlipFlop::Parameters p;
  p.reynolds = re;
  return CoandaFlipFlop(p);
}

// Run a gate: from its resting wall, inputs held for 30 units, then released for 30; the wall under the inputs and
// whether it went back to rest.
struct GateRun {
  int under = 0;
  bool back = false;
};
GateRun gate(CoandaFlipFlop& g, double input) {
  g.set_angle(g.equilibria(0).front());
  g.run(input, 30);
  GateRun r;
  r.under = g.wall();
  g.run(0, 30);
  r.back = g.wall() == -1;
  return r;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  {  // The monograph's table.
    const double re[5] = {150, 200, 260, 310, 360};
    const double table[5][4] = {{0.424264, 0.244949, 0.073485, 0.020250},
                                {0.692820, 0.400000, 0.320000, 0.144000},
                                {0.916515, 0.529150, 0.740810, 0.441000},
                                {1.067708, 0.616441, 1.171239, 0.812250},
                                {1.200000, 0.692820, 1.662769, 1.296000}};
    double worst = 0;
    for (int i = 0; i < 5; i++) {
      const auto f = at_reynolds(re[i]);
      const double got[4] = {f.wall_angle(), f.fold_angle(), f.snap_control(), f.barrier()};
      for (int j = 0; j < 4; j++) worst = std::max(worst, std::fabs(got[j] - table[i][j]));
    }
    s.check("table: θ*, θ_sn, u_snap, ΔV at Re = 150 … 360 as the monograph prints them (absolute)", worst, 5e-7);
    const auto sub = at_reynolds(100);
    s.require("table: at Re = 100 the symmetric jet alone", sub.wall_angle() == 0 && sub.equilibria(0).size() == 1 && std::fabs(sub.equilibria(0)[0]) < 1e-15);
  }

  const CoandaFlipFlop base;
  const double us = base.snap_control(), a = base.growth(), g = base.parameters().saturation;

  s.require("fold: three equilibria at (1 − 1e−9) u_snap, one at (1 + 1e−9) u_snap",
            base.equilibria(us * (1 - 1e-9)).size() == 3 && base.equilibria(us * (1 + 1e-9)).size() == 1);

  {  // The dynamic fold.
    CoandaFlipFlop::Parameters p;
    p.step = 0.01;
    CoandaFlipFlop f(p);
    auto overshoot = [&](double rate, double start_below, double sign) {
      f.set_angle(sign > 0 ? f.equilibria(us - start_below).front() : f.equilibria(-(us - start_below)).back());
      return sign * f.sweep(sign * (us - start_below), sign * (us + 0.01), rate) - us;
    };
    const double d1 = overshoot(1e-6, 0.01, 1), d2 = overshoot(1e-7, 0.003, 1);
    s.check("dynamic fold: the overshoot at r = 1e−6 is z₁ (r²/K)^{1/3} (relative)", d1 / f.sweep_overshoot(1e-6) - 1, 1e-2);
    s.check("dynamic fold: the overshoot falls as r^{2/3} (order between 1e−6 and 1e−7)", calx::verification::order(d1, d2, 10) - 2.0 / 3, 1e-2);
    const double up = us + d1, down = -(us + overshoot(1e-6, 0.01, -1));
    s.check("hysteresis: the down sweep leaves the other wall at the mirror control, the loop 2 (u_snap + Δu*) wide (relative)", (up - down) / (2 * us + 2 * d1) - 1, 1e-9);
    s.require("hysteresis: the slow loop is the monograph's window 2 u_snap = 1.482 widened by the delay",
              std::fabs(2 * us - 1.481620) < 1e-6 && up - down > 2 * us, "width " + number(up - down) + " against 2 u_snap = " + number(2 * us));
  }

  {  // Pulses.
    CoandaFlipFlop f;
    bool ok = true;
    std::string detail;
    for (double m : {1.2, 2.0}) {
      const double u = -m * us, T = f.pulse_time(u, +1);
      for (double frac : {0.99, 1.01}) {
        f.set_angle(f.wall_angle());
        f.run(u, frac * T);
        f.run(0, 40);
        const int expect = frac < 1 ? 1 : -1;
        ok = ok && f.wall() == expect && std::fabs(std::fabs(f.angle()) - f.wall_angle()) < 1e-9;
      }
      detail += "T(" + number(m) + " u_snap) = " + number(T) + "  ";
    }
    s.require("pulses: 0.99 of pulse_time() keeps the wall, 1.01 of it switches", ok, detail);
  }

  {  // The bottleneck law.
    const double e1 = 1e-6, e2 = 4e-6;
    const double t1 = base.pulse_time(-(us + e1), +1), t2 = base.pulse_time(-(us + e2), +1);
    const double A = (t1 - t2) / (1 / std::sqrt(e1) - 1 / std::sqrt(e2));
    s.check("bottleneck: T(u_snap + Δu) √Δu → π/(3γa)^{1/4} (relative, extrapolated)", A / (std::numbers::pi / std::pow(3 * g * a, 0.25)) - 1, 1e-3);
    const double design = 0.4 * us, exact = base.pulse_time(-(us + design), +1), law = base.bottleneck_time(design);
    s.require("bottleneck: at the monograph's overdrive 0.4 u_snap the law overstates the least pulse", law > exact,
              "law " + number(law) + " against exact " + number(exact) + " (ratio " + number(law / exact) + ")");
  }

  {  // Gates.
    CoandaFlipFlop::Parameters p;
    p.bias = -1.5 * us;
    CoandaFlipFlop f(p);
    const double th = f.threshold();
    bool or_ok = true, and_ok = true;
    for (int x = 0; x < 2; x++)
      for (int y = 0; y < 2; y++) {
        const auto o = gate(f, 1.2 * th * (x + y));
        or_ok = or_ok && (o.under == 1) == (x || y) && o.back;
        const auto n = gate(f, 0.75 * th * (x + y));
        and_ok = and_ok && (n.under == 1) == (x && y) && n.back;
      }
    s.require("gates: biased by −1.5 u_snap, inputs of 1.2 × threshold give OR/NOR and return to rest", or_ok);
    s.require("gates: inputs of 0.75 × threshold give AND/NAND and return to rest", and_ok);

    CoandaFlipFlop latch;
    latch.set_angle(-latch.wall_angle());
    latch.run(1.5 * us, 5);
    latch.run(0, 60);
    const int set = latch.wall();
    latch.run(-0.9 * us, 60);  // against the wall, below the fold: no change
    const int held = latch.wall();
    latch.run(-1.5 * us, 5);
    latch.run(0, 60);
    s.require("gates: the unbiased chamber is a set/reset latch that holds below u_snap", set == 1 && held == 1 && latch.wall() == -1);
  }

  {  // Kramers, against the exact mean first-passage time.
    auto with_noise = [&](double ratio) {
      CoandaFlipFlop::Parameters p;
      p.noise = base.barrier() / ratio;
      return CoandaFlipFlop(p);
    };
    const auto f20 = with_noise(20), f40 = with_noise(40);
    const double th = base.wall_angle();
    const double q20 = f20.mean_passage_time(th, -th) * f20.kramers_rate(), q40 = f40.mean_passage_time(th, -th) * f40.kramers_rate();
    const double h20 = f20.mean_passage_time(th, 0) * f20.kramers_rate(), h40 = f40.mean_passage_time(th, 0) * f40.kramers_rate();
    s.check("Kramers: T(θ* → −θ*) · k → 1 as D → 0 (extrapolated from ΔV/D = 20, 40)", 2 * q40 - q20 - 1, 2e-3);
    s.check("Kramers: T(θ* → 0) · k → 1/2: the barrier's top is reached in half the time to flip", 2 * h40 - h20 - 0.5, 2e-3);
    const double monograph = std::numbers::pi / (std::sqrt(2.0) * a) * std::exp(base.barrier() / f40.parameters().noise);
    s.require("Kramers: the mean time to flip is twice the monograph's τ_ret = π/(√2 a) e^{ΔV/D}",
              std::fabs(f40.retention_time() / monograph - 2) < 1e-12,
              "exact T / τ_ret at ΔV/D = 40: " + number(f40.mean_passage_time(th, -th) / monograph));
  }

  {  // Langevin runs against the exact mean first-passage time.
    CoandaFlipFlop::Parameters p;
    p.noise = base.barrier() / 2, p.step = 2e-3;
    CoandaFlipFlop f(p);
    const double th = f.wall_angle(), exact = f.mean_passage_time(th, -th);
    const int runs = 4000;
    double sum = 0;
    int lost = 0;
    for (int k = 0; k < runs; k++) {
      f.reset(static_cast<std::uint64_t>(k) + 1);
      f.set_angle(th);
      const double t = f.run_until_past(0, -th, 40 * exact);
      if (std::isnan(t)) lost++;
      else sum += t;
    }
    s.check("Langevin: the mean time to flip at ΔV/D = 2 matches the exact passage time (relative)", sum / (runs - lost) / exact - 1, 7e-2);
    s.require("Langevin: every run flipped within 40 mean times", lost == 0, "exact " + number(exact) + ", Kramers " + number(f.retention_time()));
  }

  {  // Cost.
    const double T0 = 298;
    s.check("cost: one switch costs Q ΔP τ_sw = 2e−5 J (relative)", base.switching_energy() / 2e-5 - 1, 1e-12);
    s.check("cost: against Landauer at 298 K, the monograph's 7.0e15 (relative)", base.landauer_ratio(T0) / 7.0e15 - 1, 5e-3);
    s.check("cost: the TUR floor √(2 k_B T / E_sw), the monograph's 2.028e−8 (relative)", base.tur_floor(T0) / 2.028e-8 - 1, 5e-4);
    s.check("cost: the floor inverts physis's precision_cost_bound (relative)",
            physis::statistical_mechanics::precision_cost_bound(T0, base.tur_floor(T0)) / base.switching_energy() - 1, 1e-12);
    s.require("cost: against a CMOS inverter of 1–10 fJ a switch costs 2e9–2e10 times as much (the monograph says about 1e7)",
              base.switching_energy() / 1e-14 > 1e9, number(base.switching_energy() / 1e-14) + " to " + number(base.switching_energy() / 1e-15));
  }

  {  // The wall plug: the monograph's dedicated-pump case.
    using namespace physical_computing::computer;
    const double hour = 3600;
    auto fl = base.wallplug(20, 0.10, hour, "the monograph's micro-blower efficiency 0.10 (ch. 18, the TUR crossover proposition)");
    WallPlugAccount loop;
    loop.add({"microcontroller, pressure sensors, ADC and solenoid valve", Boundary::core, 5.0 * hour, Basis::declared,
              "the monograph's 5 W electromechanical loop (ch. 18), within its 1.5–12 W"});
    const auto adv = advantage(fl, loop, 0.04, 1.0);
    s.check("wall plug: the dedicated-pump advantage is 50 (relative)", adv.ratio / 50 - 1, 1e-12);
    s.check("wall plug: the core is η = 0.1 of the total (absolute)", fl.core_share() - 0.10, 1e-12);
    s.require("wall plug: the blower dominates; conversion, memory and I/O, cooling, control and consumables are undeclared",
              fl.dominant() == Boundary::drive && fl.missing().size() == 5,
              "the loop that ties draws " + number(fl.total() / hour) + " W");
  }

  return s.done();
}
