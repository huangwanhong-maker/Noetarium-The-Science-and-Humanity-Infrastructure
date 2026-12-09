// Checks of the exothermic CSTR latch (thermochemical.hpp).
//
// - The closed-form steady states x = Da k/(1 + Da k) at the coolant temperature θ_c(θ) zero the rates (to 1e−12) for
//   θ from −1 to 10.
// - The identity det J = β (1 + Da k) dθ_c/dθ holds along the curve (relative 1e−10), so the branch between the folds
//   is a saddle.
// - The two folds from the zeros of dθ_c/dθ agree with physis's continuation in θ_c (to 1e−6).
// - Adiabatic (β = 0): z = θ − Bx decays as e^(−t) exactly; Runge–Kutta at step 0.01 holds it over five residence
//   times (relative 1e−9).
// - The ignited branch loses stability at a Hopf point (the trace's zero with det J > 0) before its fold: the
//   closed-form trace and physis's continuation agree on it (to 1e−6).
// - Hysteresis by simulation: sweeping θ_c up and down in steps of 0.02 (60 residence times each), the reactor
//   ignites within two steps beyond the ignition fold and leaves the ignited branch within two steps below its Hopf
//   point (not at the extinction fold, which lies lower), the two sweeps differing in conversion by more than 0.5
//   inside the window of two stable states.
// - The latch: at the middle of the window a hot transient of the coolant ignites the reactor and a cold one
//   extinguishes it, each state held at the closed-form steady state of its branch (to 1e−6 in x) after the coolant
//   returns.

#include <physical_computing/chemical/thermochemical.hpp>

#include <physis/dynamics/continuation.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;
using physis::dynamics::State;

int main() {
  calx::verification::Suite s;
  const chemical::ExothermicReactor R;
  {
    double worst = 0, identity = 0;
    for (int i = 0; i <= 1100; i++) {
      const double th = -1 + 0.01 * i;
      State z{R.steady_conversion(th), th}, dz(2);
      R.rate(z, R.coolant_for(th), dz);
      worst = std::max({worst, std::fabs(dz[0]), std::fabs(dz[1])});
      const double rhs = R.cooling * (1 + R.damkohler * R.k(th)) * R.dcoolant(th);
      identity = std::max(identity, std::fabs(R.determinant(th) - rhs) / std::max(1.0, std::fabs(rhs)));
    }
    s.check("steady states: the closed form zeros the rates", worst, 1e-12);
    s.check("det J = β (1 + Da k) dθ_c/dθ along the curve", identity, 1e-10);
  }
  const auto folds = R.folds();
  {
    auto f = [&](const State& z, double coolant, State& out) { R.rate(z, coolant, out); };
    physis::dynamics::ContinuationOptions o;
    o.step = 0.005, o.max_step = 0.02, o.mu_min = -3, o.mu_max = 4, o.max_points = 20000;
    const double start = -2.5;
    // Start on the lower branch at θ_c = −2.5: its θ by bisection on θ_c(θ) = −2.5 below the first fold.
    const double th0 = calx::solvers::brent([&](double t) { return R.coolant_for(t) - start; }, -3.0, folds[0].first, 1e-14).x;
    const auto B = physis::dynamics::continue_equilibria(f, {R.steady_conversion(th0), th0}, start, o);
    std::vector<double> found, hopf;
    for (const auto& p : B.bifurcations)
      (p.kind == physis::dynamics::Bifurcation::Kind::fold ? found : hopf).push_back(p.mu);
    const auto traced = R.hopf_points();
    s.require("Hopf: the ignited branch's, by the trace, agrees with continuation", traced.size() == 1 && hopf.size() == 1 && std::fabs(traced[0].second - hopf[0]) < 1e-6,
              traced.size() == 1 ? "θ_c " + std::to_string(traced[0].second) + " at θ " + std::to_string(traced[0].first) : "none");
    bool ok = folds.size() == 2 && found.size() == 2;
    double err = ok ? std::max(std::fabs(found[0] - folds[0].second), std::fabs(found[1] - folds[1].second)) : 1;
    s.require("folds: zeros of dθ_c/dθ agree with continuation", ok && err < 1e-6,
              ok ? "θ_c at the folds " + std::to_string(folds[0].second) + ", " + std::to_string(folds[1].second) + "; error " + std::to_string(err)
                 : "folds " + std::to_string(folds.size()) + ", found " + std::to_string(found.size()));
  }
  {
    chemical::ExothermicReactor A = R;
    A.cooling = 0;
    State z{0.1, 0.5};
    const double z0 = z[1] - A.heat * z[0];
    A.run(z, 5.0, [](double) { return 0.0; });
    s.check("adiabatic: θ − Bx decays as e^(−t) (relative)", ((z[1] - A.heat * z[0]) / (z0 * std::exp(-5.0))) - 1, 1e-9);
  }
  if (folds.size() == 2) {
    const double ignite = std::max(folds[0].second, folds[1].second), extinguish = std::min(folds[0].second, folds[1].second);
    const auto hp = R.hopf_points();
    const double lost = hp.empty() ? extinguish : hp[0].second;  // where the ignited branch loses stability
    const double lo = extinguish - 1, hi = ignite + 1, dg = 0.02;
    std::vector<double> grid;
    for (double g = lo; g <= hi + 1e-12; g += dg) grid.push_back(g);
    std::vector<double> up(grid.size()), down(grid.size());
    State z{R.steady_conversion(-1), -1};
    double jump_up = 1e300, jump_down = -1e300;
    for (std::size_t i = 0; i < grid.size(); i++) {
      R.run(z, 60, [&](double) { return grid[i]; });
      up[i] = z[0];
      if (i > 0 && up[i] - up[i - 1] > 0.3 && jump_up > 1e299) jump_up = grid[i];
    }
    for (std::size_t i = grid.size(); i-- > 0;) {
      R.run(z, 60, [&](double) { return grid[i]; });
      down[i] = z[0];
      if (i + 1 < grid.size() && down[i + 1] - down[i] > 0.3 && jump_down < -1e299) jump_down = grid[i];
    }
    double gap = 0;
    for (std::size_t i = 0; i < grid.size(); i++)
      if (grid[i] > lost && grid[i] < ignite) gap = std::max(gap, down[i] - up[i]);
    s.require("hysteresis: ignites beyond the ignition fold, falls below the ignited branch's Hopf point, sweeps apart by over 0.5",
              jump_up > ignite && jump_up <= ignite + 2 * dg + 1e-12 && jump_down < lost && jump_down >= lost - 2 * dg - 1e-12 && gap > 0.5,
              "ignites at " + std::to_string(jump_up) + " (fold " + std::to_string(ignite) + "), extinguishes at " + std::to_string(jump_down) + " (Hopf " +
                  std::to_string(lost) + ", extinction fold " + std::to_string(extinguish) + "), largest gap " + std::to_string(gap));

    // The latch at the window's middle.
    const double mid = 0.5 * (ignite + extinguish);
    std::vector<double> roots;  // the three steady temperatures at θ_c = mid, by sign changes of θ_c(θ) − mid
    double prev = R.coolant_for(-2) - mid;
    for (int i = 1; i <= 20000; i++) {
      const double th = -2 + 0.001 * i, v = R.coolant_for(th) - mid;
      if ((v > 0) != (prev > 0)) roots.push_back(calx::solvers::brent([&](double t) { return R.coolant_for(t) - mid; }, th - 0.001, th, 1e-14).x);
      prev = v;
    }
    State w{R.steady_conversion(roots.front()), roots.front()};
    R.run(w, 30, [&](double t) { return t < 10 ? ignite + 1.0 : mid; });
    R.run(w, 200, [&](double) { return mid; });
    const double on = w[0];
    R.run(w, 30, [&](double t) { return t < 10 ? extinguish - 1.0 : mid; });
    R.run(w, 200, [&](double) { return mid; });
    const double off = w[0];
    s.require("latch: a hot transient ignites, a cold one extinguishes, each held on its branch",
              roots.size() == 3 && std::fabs(on - R.steady_conversion(roots.back())) < 1e-6 && std::fabs(off - R.steady_conversion(roots.front())) < 1e-6,
              "x on " + std::to_string(on) + ", off " + std::to_string(off) + " at θ_c = " + std::to_string(mid));
  }
  return s.done();
}
