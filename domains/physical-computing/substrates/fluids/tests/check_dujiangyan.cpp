// Checks of the passive hydraulic works after Dujiangyan (dujiangyan.hpp).
//
// 1. Manning's law: in the wide limit (b/y = 10⁶) the discharge is b y^{5/3} √S/n (relative 10⁻⁵, the first
//    correction being (4/3) y/b), and normal_depth() inverts it (10⁻¹²).
// 2. Critical flow: the broad-crested law Q = (2/3)^{3/2} √g b E^{3/2} is the specific energy's minimum
//    E_min = (3/2)(q²/g)^{1/3}, found independently by calx's Brent minimiser of E(y) = y + q²/(2 g y²)
//    (relative 10⁻⁸), and the Froude number at that depth is 1 (10⁻⁶, the minimiser's error in y).
// 3. The division's two solves: Manning's inner and outer discharges at the solved stage sum to the river's, and
//    the spill and the neck at the solved pool level sum to the inner flow (10⁻¹² relative, 200 flows).
// 4. The Fish Mouth: below the outer bed every drop goes inner (share exactly 1), and the inner share falls
//    monotonically with the river's discharge (200 flows from 1 to 10⁴ m³/s).
// 5. The spillway: below its crest the canal takes all the inner flow (exactly), and above it the canal's share
//    of the inner flow falls monotonically toward b_k/(b_k + L).
// 6. The canal's Froude number at the normal depth is greatest at y = b/6 (from Manning's law for a rectangular
//    section; calx's Brent maximiser finds it to 10⁻⁶ relative), rising strictly with the discharge below it and
//    falling above it (300 flows each side).
// 7. Theorem 7.1 on 40 hydrographs (peaks lognormal) at six failure probabilities with coupled draws, in the wide
//    canal where every flow stays below the depth b/6 (the theorem's hypothesis): on every episode
//    Fr(co-designed, p = 0) ≤ Fr(co-designed, p) ≤ Fr(passive) < Fr(uncontrolled), the co-designed peak monotone in
//    p, and at p = 1 the co-designed system is exactly the passive works and the active system alone exactly the
//    uncontrolled canal.
// 8. A finding: in a canal 20 m wide carrying twice the discharge of depth b/6, diverting a third of it raises its
//    Froude number, so the theorem's hypothesis, and with it the sandwich, fails for floods that run deep in a narrow
//    canal.
// The four-to-six numbers and the ensemble's mean peaks are printed beside the manuscript's.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/optimisation/minimise.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physical_computing/fluids/dujiangyan.hpp>

using calx::verification::Suite;
using namespace physical_computing::fluids;

int main() {
  Suite s;
  constexpr double g = standard_gravity;
  const Dujiangyan works({});
  const auto& o = works.options();

  // 1. Manning.
  {
    const double y = 2.0, b = 2e6, wide = b * std::pow(y, 5.0 / 3.0) * std::sqrt(0.002) / 0.03;
    const double rel = std::abs(manning_discharge(b, 0.03, 0.002, y) / wide - 1);
    double inv = 0;
    for (double Q : {0.5, 30.0, 800.0, 12000.0}) inv = std::max(inv, std::abs(manning_discharge(20, 0.03, 0.002, normal_depth(20, 0.03, 0.002, Q)) / Q - 1));
    s.check("Manning: the wide limit b y^{5/3} √S/n (b/y = 10⁶)", rel, 1e-5);
    s.check("Manning: normal_depth() inverts the law", inv, 1e-12);
  }

  // 2. Critical flow against the minimum of specific energy.
  {
    double worst = 0, fr = 0;
    for (double q : {0.3, 4.0, 25.0}) {  // m²/s per unit width
      const auto m = calx::optimisation::brent_minimise([&](double y) { return y + q * q / (2 * g * y * y); }, 1e-3, 50.0, 1e-12);
      worst = std::max(worst, std::abs(weir_discharge(1.0, m.f) / q - 1));
      fr = std::max(fr, std::abs(q / (m.x * std::sqrt(g * m.x)) - 1));
    }
    s.check("critical flow: (2/3)^{3/2} √g b E^{3/2} is the minimum of specific energy", worst, 1e-8);
    s.check("critical flow: the Froude number at the critical depth is 1", fr, 1e-6);
  }

  // 3, 4 and 5. The division.
  {
    double solve = 0, previous_share = 2, previous_canal_share = 2;
    bool all_inner = true, monotone = true, below_crest = true, canal_monotone = true;
    const double threshold = works.inner_discharge(0.0);  // the inner channel's discharge when the stage reaches the outer bed
    for (int k = 0; k < 200; k++) {
      const double Q = std::pow(10.0, 4.0 * k / 199.0);
      const auto d = works.divide(Q);
      solve = std::max(solve, std::abs(works.inner_discharge(d.stage) + works.outer_discharge(d.stage) - Q) / Q);
      solve = std::max(solve, std::abs(works.spill(d.pool) + works.neck(d.pool) - d.inner) / d.inner);
      const double share = d.inner / Q;
      if (Q < threshold) all_inner = all_inner && share == 1.0 && d.outer == 0.0;
      monotone = monotone && share <= previous_share + 1e-15;
      previous_share = share;
      if (d.pool <= o.spill_crest) below_crest = below_crest && d.canal == d.inner;
      else {
        const double cs = d.canal / d.inner;
        canal_monotone = canal_monotone && cs <= previous_canal_share + 1e-15 && cs > o.neck_width / (o.neck_width + o.spill_length);
        previous_canal_share = cs;
      }
    }
    s.check("division: Manning's channels sum to the river, spill and neck to the inner flow", solve, 1e-12);
    s.require("Fish Mouth: all water inner below the outer bed, and the inner share falls with the flow", all_inner && monotone);
    s.require("spillway: the canal takes all below the crest, and its share falls toward b_k/(b_k + L) above", below_crest && canal_monotone);
    // The four-to-six: the flow at which the inner share is 0.6, and the share at 10⁴ m³/s.
    const double q60 = calx::solvers::brent([&](double Q) { return works.divide(Q).inner / Q - 0.6; }, threshold, 1e4, 1e-9).x;
    std::printf("note  Fish Mouth: inner share 1 below %.1f m³/s, 0.6 at %.0f m³/s, %.3f at 10⁴ m³/s (wide-channel limit %.1f)\n", threshold, q60,
                works.divide(1e4).inner / 1e4, o.inner_width / (o.inner_width + o.outer_width));
    std::printf("note  spillway: canal share of the inner flow %.3f at 10⁴ m³/s (limit b_k/(b_k + L) = %.3f)\n", works.divide(1e4).canal / works.divide(1e4).inner,
                o.neck_width / (o.neck_width + o.spill_length));
  }

  // 6. Froude's maximum at y = b/6.
  {
    const double b = o.canal_width;
    const auto m = calx::optimisation::brent_maximise(
        [&](double y) { return works.canal_froude(manning_discharge(b, o.roughness, o.canal_slope, y)); }, 0.01 * b, 2 * b, 1e-12);
    const double Qs = works.froude_limit();
    bool shape = true;
    double previous = 0;
    for (int k = 1; k <= 300; k++) {
      const double fr = works.canal_froude(Qs * k / 300.0);
      shape = shape && fr > previous, previous = fr;
    }
    for (int k = 1; k <= 300; k++) {
      const double fr = works.canal_froude(Qs * (1 + 0.1 * k));
      shape = shape && fr < previous, previous = fr;
    }
    s.check("canal: the Froude number is greatest at y = b/6, rising below and falling above", shape ? std::abs(m.x / (b / 6) - 1) : 1.0, 1e-6);
  }

  // 7. Theorem 7.1.
  {
    calx::random::Stream peaks(41, 1, 0, 0), draws(42, 1, 0, 0);
    const double ps[6] = {0, 0.1, 0.25, 0.5, 0.75, 1};
    const double u_max = 300;  // m³/s, the sluice's capacity (declared)
    bool sandwich = true, monotone = true, blackout = true, strict = true, hypothesis = true;
    double mean[4] = {0, 0, 0, 0};
    const int episodes = 40;
    for (int e = 0; e < episodes; e++) {
      const double peak = 2000 * std::exp(0.6 * peaks.normal());
      const auto Q = Dujiangyan::hydrograph(150, peak, 18, 3, 72);
      for (double q : Q) hypothesis = hypothesis && q < works.froude_limit();
      std::vector<double> u(Q.size());
      for (double& v : u) v = draws.uniform();
      using A = Dujiangyan::Architecture;
      const double un = works.peak_froude(Q, A::uncontrolled, u_max, 0, u), pas = works.peak_froude(Q, A::passive, u_max, 0, u);
      const double best = works.peak_froude(Q, A::codesigned, u_max, 0, u);
      double last = best;
      for (double p : ps) {
        const double co = works.peak_froude(Q, A::codesigned, u_max, p, u);
        sandwich = sandwich && best <= co && co <= pas;
        monotone = monotone && co >= last;
        last = co;
      }
      blackout = blackout && works.peak_froude(Q, A::codesigned, u_max, 1, u) == pas && works.peak_froude(Q, A::active, u_max, 1, u) == un;
      strict = strict && pas < un;
      mean[0] += un / episodes, mean[1] += works.peak_froude(Q, A::active, u_max, 0.25, u) / episodes, mean[2] += pas / episodes,
          mean[3] += works.peak_froude(Q, A::codesigned, u_max, 0.25, u) / episodes;
    }
    std::printf("note  mean peak Froude number over %d floods: uncontrolled %.3f, active (p = 0.25) %.3f, passive %.3f, co-designed (p = 0.25) %.3f\n", episodes,
                mean[0], mean[1], mean[2], mean[3]);
    s.require("Theorem 7.1: the sandwich on every episode, monotone in p, exact at blackout, passive strictly below uncontrolled",
              hypothesis && sandwich && monotone && blackout && strict);
  }

  // 8. The hypothesis fails in a narrow canal at deep flow.
  {
    DujiangyanOptions narrow;
    narrow.canal_width = 20;
    const Dujiangyan w(narrow);
    const double Q = 2 * w.froude_limit(), before = w.canal_froude(Q), after = w.canal_froude(Q * 2 / 3);
    std::printf("note  canal 20 m wide: Froude %.4f at %.0f m³/s, %.4f after diverting a third (greatest %.4f at depth b/6)\n", before, Q, after,
                w.canal_froude(w.froude_limit()));
    s.require("finding: in a narrow canal at depth beyond b/6, diverting water raises the Froude number", after > before);
  }
  return s.done();
}
