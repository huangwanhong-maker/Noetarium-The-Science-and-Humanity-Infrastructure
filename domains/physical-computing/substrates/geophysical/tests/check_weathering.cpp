// Checks of weathering.hpp.
//
// - An independent method: the shrinking core's 1 − (1 − 2vt/d)³ equals the mole balance dn/dt = −r 4πR², R from n,
//   integrated by RK4 for a 50 μm forsterite grain at 25 °C and pH 6 until 90% has dissolved (1e−10 relative).
// - The rate law's apparent activation energy: R T² ∂ ln r/∂T, by central differences, is the rate-weighted mean of
//   the two mechanisms' activation energies (1e−6 relative).
// - Bond's law is additive over stages: W(F → P) = W(F → M) + W(M → P), and W(F → F) = 0 (1e−13 relative).
// - The shrinking core and the monograph's closure 1 − e^{−d_c/d} (d_c = 6vt) agree to leading order: their relative
//   difference at d = 2 mm is d_c/(6d) (1% relative, the next order being smaller by d_c/d).
// - The monograph's efficiency optimum reproduced two ways: maximising its η_net = 1 − C_grind/C_gross numerically
//   and solving e^x − 1 = x/α by Brent's method both give x* = 0.807518 and d* = 39.628 μm (1.5e−5 relative, the
//   rounding of the published 39.628 being 1.3e−5).
// - The monograph's net-drawdown optimum: maximising its C_net numerically gives d_sat = 32/ln 20 = 10.682 μm and
//   C_net = 9.7413 t/ha (5e−4 relative).
// - Under the physical laws (the shrinking core at the monograph's own recession speed, Bond's law with a declared
//   W_i = 20 kWh/t and feed of 2 mm), the net-drawdown optimum lies above the largest grain that dissolves fully in
//   ten years, 2vt = 10.67 μm (the core's dX/dd vanishes there while grinding still falls with d); the sweep of the
//   five EC10 sizes and forsterite's own lab speed are reported.

#include <physical_computing/geophysical/weathering.hpp>
#include <physis/dynamics/flows.hpp>

#include <calx/optimisation/minimise.hpp>
#include <calx/solvers/roots.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

using namespace physical_computing::geophysical;

namespace {

std::string str(double x) {
  char b[64];
  std::snprintf(b, sizeof b, "%.5g", x);
  return b;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const Mineral fo = forsterite();
  const double T = 298.15, pH = 6.0;

  {
    const double r = fo.rate(T, pH), d = 50e-6, v = fo.recession_speed(T, pH);
    const double n0 = 4 * std::numbers::pi * std::pow(d / 2, 3) / (3 * fo.molar_volume);
    auto f = [&](double, const physis::dynamics::State& x, physis::dynamics::State& dx) {
      const double R = std::cbrt(3 * x[0] * fo.molar_volume / (4 * std::numbers::pi));
      dx[0] = -r * 4 * std::numbers::pi * R * R;
    };
    const double t_end = (1 - std::cbrt(0.1)) * d / (2 * v);  // X = 0.9
    physis::dynamics::State x{n0};
    const int steps = 20000;
    const double h = t_end / steps;
    double t = 0, worst = 0;
    for (int k = 0; k < steps; k++) {
      physis::dynamics::rk4_step(f, t, x, h);
      t += h;
      worst = std::max(worst, std::fabs((1 - x[0] / n0) / shrinking_core(d, v, t) - 1));
    }
    s.check("shrinking core against the mole balance by RK4 (relative)", worst, 1e-10);
  }
  {
    const double h = 1e-3, Tm = 290.0, pHm = 5.5;
    const double slope = (std::log(fo.rate(Tm + h, pHm)) - std::log(fo.rate(Tm - h, pHm))) / (2 * h);
    const double acid = std::pow(10.0, fo.log_k_acid) * std::exp(-fo.activation_acid / gas_constant * (1 / Tm - 1 / 298.15)) * std::pow(10.0, -fo.order_acid * pHm);
    const double neutral = fo.rate(Tm, pHm) - acid;
    const double Ea = (acid * fo.activation_acid + neutral * fo.activation_neutral) / (acid + neutral);
    s.check("apparent activation energy is the rate-weighted mean (relative)", gas_constant * Tm * Tm * slope / Ea - 1, 1e-6);
  }
  {
    const double wi = 20.0, a = bond_energy(40, 3000, wi), b = bond_energy(400, 3000, wi) + bond_energy(40, 400, wi);
    s.check("Bond's law additive over stages, zero for no reduction (relative)", std::fabs(a / b - 1) + bond_energy(700, 700, wi), 1e-13);
  }
  {
    const double v = 32e-6 / (6 * 10 * seconds_per_year), d = 2000.0;
    const double sc = shrinking_core(d * 1e-6, v, 10 * seconds_per_year), cl = 1 - std::exp(-32.0 / d);
    s.check("shrinking core against the closure: relative difference d_c/(6d) (relative)", ((sc - cl) / cl) / (32.0 / (6 * d)) - 1, 0.01);
  }

  // The monograph's optima from its own closures.
  const double M = 40.0, gamma = 0.28, grid = 0.35e-3, alpha = 0.65;
  auto gross_m = [&](double d) { return M * gamma * monograph_dissolution(d); };
  auto grind_m = [&](double d) { return M * monograph_grinding(d) * grid; };
  {
    const auto best = calx::optimisation::brent_maximise([&](double d) { return 1 - grind_m(d) / gross_m(d); }, 12.0, 400.0, 1e-12);
    const double x = calx::solvers::brent([&](double x) { return std::exp(x) - 1 - x / alpha; }, 0.1, 3.0, 1e-15).x;
    const double err = std::max({std::fabs(best.x / 39.628 - 1), std::fabs(32.0 / x / 39.628 - 1), std::fabs(x / 0.807518 - 1)});
    s.check("monograph's efficiency optimum: x* = 0.807518, d* = 39.628 μm by maximisation and by root (relative)", err, 1.5e-5);
  }
  {
    const auto best = calx::optimisation::brent_maximise([&](double d) { return gross_m(d) - grind_m(d); }, 2.0, 100.0, 1e-12);
    const double err = std::max(std::fabs(best.x / (32.0 / std::log(20.0)) - 1), std::fabs(best.f / 9.7413 - 1));
    s.check("monograph's net optimum: d_sat = 10.682 μm, C_net = 9.7413 t/ha (relative)", err, 5e-4);
  }

  // The physical laws at the monograph's recession speed.
  {
    const double v = 32e-6 / (6 * 10 * seconds_per_year);
    const Weathering w(v, gamma, M, 20.0, 2000.0, grid);
    const auto best = calx::optimisation::brent_maximise([&](double d) { return w.account(d, 10).net; }, 2.0, 200.0, 1e-10);
    const double full = 2 * v * 10 * seconds_per_year * 1e6;
    std::string table = "net optimum " + str(best.x) + " μm (" + str(best.f) + " t/ha); 2vt = " + str(full) + " μm;";
    for (double d : {20.0, 50.0, 100.0, 250.0, 500.0}) {
      const auto a = w.account(d, 10);
      table += " d " + str(d) + ": X " + str(a.dissolved) + " (closure " + str(monograph_dissolution(d)) + "), W " + str(a.energy_kwh_per_t) + " kWh/t (" +
               str(monograph_grinding(d)) + "), η " + str(a.net / a.gross) + ";";
    }
    const double v_fo = fo.recession_speed(T, pH);
    table += " forsterite at 25 °C, pH 6: v = " + str(v_fo * seconds_per_year * 1e6) + " μm/yr, d_c = 6vt₁₀ = " + str(6 * v_fo * 10 * seconds_per_year * 1e6) + " μm";
    s.require("physical laws: the net optimum lies above the largest grain dissolving fully in ten years", best.x > full && best.x < 3 * full, table);
  }

  return s.done();
}
