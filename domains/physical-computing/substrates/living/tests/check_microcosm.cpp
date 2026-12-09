// Checks of ecological microcosms (microcosm.hpp).
//
// - The chemostat's conservation: with a predator, T = S + x/Y + y/(YZ) relaxes as S_in + (T₀ − S_in) e^{−Dt}
//   whatever the species do (relative 1e−9 over 20 days).
// - Its rest and washout: at D = 0.3 d⁻¹ the consumer rests at S* = λ = K D/(μ − D), x* = Y (S_in − λ) (1e−8 after
//   300 days); the threshold is D = μ S_in/(K + S_in) = 0.833 d⁻¹: at 0.82 it persists, at 0.85 it washes out.
// - Rosenzweig and MacArthur: the trace of the Jacobian at coexistence changes sign at K_H = 2x* + 1/(ah) (zero there to
//   1e−6), and the populations settle below K_H and cycle above it (the paradox of enrichment).
// - Lotka and Volterra: the conserved quantity V drifts by less than 1e−9 (relative) over 50 time units at h = 0.01.
// - Hastings and Powell at b₁ = 3: the largest Lyapunov exponent is positive (above 0.004, two windows within 10% of
//   each other), the second is a flow's zero (below 1e−3 in size), and the sum is negative.
// - The bank of eight chemostats as a reservoir (1200 inputs, one day each; washout 100, training to 800; ridge 1e−8;
//   16-tap delay line): its memory capacity over ten delays is below the delay line's; on NARMA10 the delay line wins;
//   on NARMA2 it beats both baselines by less than 20%; on the instantaneous square of the input it beats both.
// - Materials: biodegradable, with phosphate rock (a critical raw material) in the medium.

#include <physical_computing/living/microcosm.hpp>

#include <calx/verification/check.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;
using namespace physical_computing::living;
namespace dyn = physis::dynamics;
namespace tl = tyche::learning;

int main() {
  calx::verification::Suite s;

  // Conservation in the chemostat with a predator.
  {
    Chemostat c;
    c.nu = 0.8, c.l = 0.5;
    State z{1.0, 2.0, 0.5};
    const double t0 = c.total(z);
    double worst = 0;
    dyn::integrate(c, 0.0, 20.0, z, 0.01, [&](double t, const State& w) {
      const double exact = c.inflow + (t0 - c.inflow) * std::exp(-c.dilution * t);
      worst = std::max(worst, std::fabs(c.total(w) / exact - 1.0));
    });
    s.check("chemostat: the total relaxes as e^{−Dt} whatever the species do", worst, 1e-9);
  }

  // Rest and washout.
  {
    Chemostat c;
    State z{c.inflow, 0.1};
    dyn::integrate(c, 0.0, 300.0, z, 0.05);
    const auto rest = c.rest();
    s.check("chemostat: the consumer rests at (λ, Y(S_in − λ))", std::max(std::fabs(z[0] - rest[0]), std::fabs(z[1] - rest[1])), 1e-8,
            "λ = " + std::to_string(rest[0]));
    Chemostat lo = c, hi = c;
    lo.dilution = 0.82, hi.dilution = 0.85;
    State a{c.inflow, 0.1}, b{c.inflow, 0.1};
    dyn::integrate(lo, 0.0, 2000.0, a, 0.05);
    dyn::integrate(hi, 0.0, 2000.0, b, 0.05);
    s.require("chemostat: persists below D = μS_in/(K + S_in) = 0.833, washes out above", lo.consumer_persists() && !hi.consumer_persists() &&
                                                                                           std::fabs(a[1] - lo.rest()[1]) < 1e-6 && b[1] < 1e-6,
              "x at D = 0.82: " + std::to_string(a[1]) + ", at 0.85: " + std::to_string(b[1]));
  }

  // Rosenzweig and MacArthur.
  {
    dyn::RosenzweigMacArthur rm;
    const double kh = rm.hopf_capacity();
    auto trace = [&](double K) {
      dyn::RosenzweigMacArthur m = rm;
      m.K = K;
      const auto J = dyn::jacobian(m, 0.0, State{m.prey_at_coexistence(), m.predator_at_coexistence()});
      return J(0, 0) + J(1, 1);
    };
    s.require("Rosenzweig–MacArthur: the trace changes sign at K_H", trace(0.99 * kh) < 0 && trace(1.01 * kh) > 0 && std::fabs(trace(kh)) < 1e-6,
              "K_H = " + std::to_string(kh));
    auto amplitude = [&](double K) {
      dyn::RosenzweigMacArthur m = rm;
      m.K = K;
      State z{m.prey_at_coexistence() * 1.1, m.predator_at_coexistence()};
      dyn::integrate(m, 0.0, 3000.0, z, 0.05);
      double lo = 1e9, hi = -1e9;
      dyn::integrate(m, 0.0, 200.0, z, 0.05, [&](double, const State& w) { lo = std::min(lo, w[0]), hi = std::max(hi, w[0]); });
      return hi - lo;
    };
    const double below = amplitude(0.8 * kh), above = amplitude(1.3 * kh);
    s.require("Rosenzweig–MacArthur: settles below K_H, cycles above (enrichment destabilises)", below < 1e-6 && above > 0.1,
              "prey's range " + std::to_string(below) + " and " + std::to_string(above));
  }

  // Lotka and Volterra.
  {
    LotkaVolterra lv;
    State z{2.0, 1.0};
    const double v0 = lv.invariant(z);
    dyn::integrate(lv, 0.0, 50.0, z, 0.01);
    s.check("Lotka–Volterra: the conserved quantity", lv.invariant(z) / v0 - 1.0, 1e-9);
  }

  // Hastings and Powell.
  {
    HastingsPowell hp;
    dyn::LyapunovOptions o;
    o.step = 0.05, o.transient = 2000, o.time = 10000;
    const auto a = dyn::lyapunov_spectrum(hp, State{0.75, 0.15, 10.0}, o);
    o.time = 20000;
    const auto b = dyn::lyapunov_spectrum(hp, State{0.75, 0.15, 10.0}, o);
    const auto& e = b.exponents;
    s.require("Hastings–Powell: chaotic (λ₁ > 0.004, stable across windows), λ₂ a flow's zero, Σλ < 0",
              e[0] > 0.004 && std::fabs(a.exponents[0] / e[0] - 1.0) < 0.1 && std::fabs(e[1]) < 1e-3 && e[0] + e[1] + e[2] < 0,
              std::to_string(e[0]) + ", " + std::to_string(e[1]) + ", " + std::to_string(e[2]));
  }

  // The bank as a reservoir.
  {
    ChemostatBank bank;
    calx::random::Stream r(5, 54, 9, 0);
    std::vector<double> u(1200);
    for (auto& x : u) x = 0.5 * r.uniform();
    const auto X = bank.drive(u), XL = bank.drive(u, true);
    const tl::Split sp{100, 800};
    const double mc = tl::memory_capacity(X, u, sp, 10).total, mcd = tl::memory_capacity(tl::tapped_delay(u, 16), u, sp, 10).total;
    s.require("bank: its memory capacity is below the delay line's", mc < mcd, std::to_string(mc) + " against " + std::to_string(mcd));
    const auto n10 = tl::narma(u, 10), n2 = tl::narma(u, 2);
    const auto c10 = tl::compare(X, XL, u, n10.y, sp, 16), c2 = tl::compare(X, XL, u, n2.y, sp, 16);
    s.require("bank: on NARMA10 the delay line wins", n10.bounded && !c10.system_wins(), std::to_string(c10.system) + " against " + std::to_string(c10.delay_line));
    s.require("bank: on NARMA2 it beats both baselines, by less than 20%", c2.system_wins() && c2.gain() < 1.2,
              std::to_string(c2.system) + "; twin " + std::to_string(c2.linear_twin) + ", delay " + std::to_string(c2.delay_line));
    std::vector<double> sq(u.size());
    for (std::size_t t = 0; t < u.size(); t++) sq[t] = u[t] * u[t];
    const auto cs = tl::compare(X, XL, u, sq, sp, 16);
    s.require("bank: on the input's square it beats both baselines", cs.system_wins(),
              std::to_string(cs.system) + "; twin " + std::to_string(cs.linear_twin) + ", delay " + std::to_string(cs.delay_line));
    const auto d = bank.describe();
    const auto crit = d.materials.critical();
    s.require("materials: biodegradable, phosphate rock in the medium", d.materials.end_of_life == computer::EndOfLife::biodegradable && crit.size() == 1 &&
                                                                          crit[0] == "phosphate rock");
  }
  return s.done();
}
