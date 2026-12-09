// Checks of the KdV solitons and the time-slot gate (solitons.hpp).
//
// - A soliton κ = 0.8 travels at 4κ² (relative 1e−6 over τ = 5) keeping its shape (absolute 1e−6 of its depth 2κ²);
//   its ∫u = −4κ and ∫u² = (16/3)κ³ (relative 1e−9 at the start), kept by the run (∫u to 1e−12 exactly by the scheme,
//   ∫u² to 1e−7, the Runge–Kutta step's drift, 2e−8 here). The default resolution (1024 points on 120, h = 0.0025)
//   was chosen by halving: doubling the points changes the two-soliton shifts by 2e−8 of themselves, and halving h
//   divides their error by about 30.
// - Two solitons κ = 1 and 0.6: after the overtaking collision both keep their κ (relative 1e−5, from the trough's
//   depth) and are shifted by +(1/κ_m) ln((κ_m + κ_n)/(κ_m − κ_n)) and −(1/κ_n) ln(…) (relative 1e−4).
// - Three solitons κ = 1, 0.75, 0.5: each one's shift is the sum of its pairwise shifts (absolute 1e−3 of length, a
//   thousandth of the fastest one's width; the step's error is 4e−4 at most here, on the middle soliton, whose
//   shift −0.449 is the difference of two pairwise shifts).
// - The channel's units: a soliton's volume ∫η dx = (8/3)H³κ and ∫η² dx = (64/27)H⁶κ³ from the canonical integrals
//   (relative 1e−9); the monograph's (4/3)H³κ and (16/9)H⁶κ³ are printed beside them.
// - Printed: the gate's advance in widths of the signal, ln((1 + ρ)/(1 − ρ)), and in a flume 0.1 m deep.

#include <physical_computing/fluids/solitons.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <vector>

using physical_computing::fluids::KdV;
using physical_computing::fluids::kdv_phase_shift;
using physical_computing::fluids::kdv_soliton;
using physical_computing::fluids::kdv_soliton_speed;
using physical_computing::fluids::ShallowChannel;

namespace {

KdV with_solitons(const std::vector<double>& kappas, const std::vector<double>& centres) {
  KdV m;
  std::vector<double> u(m.parameters().points, 0.0);
  for (std::size_t j = 0; j < u.size(); j++)
    for (std::size_t s = 0; s < kappas.size(); s++) u[j] += kdv_soliton(m.x(j), kappas[s], centres[s]);
  m.set(u);
  return m;
}

double kappa_of(const KdV& m, double centre) { return std::sqrt(-m.value(centre) / 2); }

}  // namespace

int main() {
  calx::verification::Suite s;

  {  // One soliton.
    const double kappa = 0.8, x0 = -20, T = 5;
    auto m = with_solitons({kappa}, {x0});
    const double I0 = m.integral(), Q0 = m.integral_square();
    s.check("soliton: ∫u = −4κ (relative)", I0 / (-4 * kappa) - 1, 1e-9);
    s.check("soliton: ∫u² = (16/3)κ³ (relative)", Q0 / (16.0 / 3 * kappa * kappa * kappa) - 1, 1e-9);
    const double c0 = m.trough(x0);
    m.advance(T);
    const double c1 = m.trough(x0 + kdv_soliton_speed(kappa) * T);
    s.check("soliton: travels at 4κ² (relative)", (c1 - c0) / (kdv_soliton_speed(kappa) * T) - 1, 1e-6);
    const auto u = m.field();
    double worst = 0;
    for (std::size_t j = 0; j < u.size(); j++) worst = std::max(worst, std::fabs(u[j] - kdv_soliton(m.x(j), kappa, x0 + kdv_soliton_speed(kappa) * T)));
    s.check("soliton: keeps its shape (absolute, over its depth 2κ²)", worst / (2 * kappa * kappa), 1e-6);
    s.check("invariants: ∫u is kept (relative)", m.integral() / I0 - 1, 1e-12);
    s.check("invariants: ∫u² is kept (relative)", m.integral_square() / Q0 - 1, 1e-7);

    const ShallowChannel ch;
    const double H = ch.depth, eta_volume = -2 * H * H * H / 3 * I0, eta_square = 4 * std::pow(H, 6) / 9 * Q0;
    s.check("channel: ∫η dx = (8/3)H³κ (relative)", eta_volume / ch.volume(kappa) - 1, 1e-9);
    s.check("channel: ∫η² dx = (64/27)H⁶κ³ (relative)", eta_square / ch.square_integral(kappa) - 1, 1e-9);
    std::printf("  the monograph's soliton mass (4/3)H^3 kappa is %.4f of the volume; its momentum (16/9)H^6 kappa^3 is %.4f of the integral of eta^2\n",
                4.0 / 3 * H * H * H * kappa / eta_volume, 16.0 / 9 * std::pow(H, 6) * kappa * kappa * kappa / eta_square);
  }

  {  // Two solitons.
    const double km = 1.0, kn = 0.6, xm = -40, xn = -20, T = 16;
    auto m = with_solitons({km, kn}, {xm, xn});
    const double cm0 = m.trough(xm), cn0 = m.trough(xn);
    m.advance(T);
    const double fm = cm0 + kdv_soliton_speed(km) * T + kdv_phase_shift(km, kn), fn = cn0 + kdv_soliton_speed(kn) * T + kdv_phase_shift(kn, km);
    const double cm1 = m.trough(fm), cn1 = m.trough(fn);
    s.check("collision: the faster keeps its κ (relative)", kappa_of(m, cm1) / km - 1, 1e-5);
    s.check("collision: the slower keeps its κ (relative)", kappa_of(m, cn1) / kn - 1, 1e-5);
    const double sm = cm1 - cm0 - kdv_soliton_speed(km) * T, sn = cn1 - cn0 - kdv_soliton_speed(kn) * T;
    s.check("collision: the faster's shift is (1/κ_m) ln((κ_m + κ_n)/(κ_m − κ_n)) (relative)", sm / kdv_phase_shift(km, kn) - 1, 1e-4);
    s.check("collision: the slower's shift is −(1/κ_n) ln(…) (relative)", sn / kdv_phase_shift(kn, km) - 1, 1e-4);
    std::printf("  kappa 1 and 0.6: shifts %.6f and %.6f against %.6f and %.6f\n", sm, sn, kdv_phase_shift(km, kn), kdv_phase_shift(kn, km));
  }

  {  // Three solitons: the shifts add pairwise.
    const std::vector<double> k{1.0, 0.75, 0.5}, x0{-50, -32, -18};
    const double T = 22;
    auto m = with_solitons(k, x0);
    double worst = 0;
    std::vector<double> c0(3);
    for (int i = 0; i < 3; i++) c0[i] = m.trough(x0[i]);
    m.advance(T);
    for (int i = 0; i < 3; i++) {
      double expected = 0;
      for (int j = 0; j < 3; j++)
        if (j != i) expected += kdv_phase_shift(k[i], k[j]);
      const double c1 = m.trough(c0[i] + kdv_soliton_speed(k[i]) * T + expected);  // inside the interval: nothing wraps
      const double shift = c1 - c0[i] - kdv_soliton_speed(k[i]) * T;
      worst = std::max(worst, std::fabs(shift - expected));
      std::printf("  three solitons: kappa %.2f shifted %.6f, the pairwise sum %.6f\n", k[i], shift, expected);
    }
    s.check("three solitons: each shift is the sum of its pairwise shifts (absolute)", worst, 1e-3);
  }

  {  // The gate.
    const ShallowChannel ch;
    for (double rho : {0.3, 0.6, 0.9})
      std::printf("  the gate at kappa_c/kappa_s = %.1f: the signal advances by %.3f of its width\n", rho, std::log((1 + rho) / (1 - rho)));
    const double as = 0.02, ac = ch.amplitude(0.6 * ch.kappa(as));
    std::printf("  a flume %.2f m deep: a signal of %.3f m (width %.3f m, speed %.3f m/s) overtaking a control of %.4f m arrives %.3f s earlier\n", ch.depth, as,
                1 / ch.kappa(as), ch.speed(ch.kappa(as)), ac, ch.arrival_advance(as, ac));
  }

  return s.done();
}
