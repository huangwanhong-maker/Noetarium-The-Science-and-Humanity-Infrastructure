// Checks of power_grid.hpp.
//
// - The chapter's static numbers for its twelve-bus grid (ch. 68): λ₂ = 3.652673 and λ_max = 22.0746, the stress
//   norms 0.569819 before the fault and 0.583051 after it (with the ramp's deficit supplied), the post-fault locked
//   state's largest edge angle 0.613310 rad and order 0.950291, to their printed digits.
// - Droop as averaging: with droop alone (no ramp) the RK4 run settles at Ω = −ΔP/ΣD (the closed form) and at the
//   locked state that Newton's method finds on the power-flow equations (an independent method).
// - The energy identity d/dt[½ΣMω² − Σ_{i<j} K cos(θᵢ − θⱼ)] = Σ ωᵢ Pᵢ(t) − Σ f Dᵢ ωᵢ², integrated by Simpson's rule
//   over the RK4 run with the ramp, to 10⁻⁶ of the energy dissipated.
// - The suite EC13 transcribed (its explicit Euler steps of 5 ms, in this file) reproduces its six numbers; the
//   droop-alone run (no ramp, the suite's start) keeps |Δf| < 0.5 Hz and r > 0.9: the claim survives without the
//   oracle. Reported.
// - The delay boundary, by D-subdivision, against closed forms: one bus (the chapter's theorem) and a path of five
//   buses all controlled (each Laplacian mode's crossing in closed form), to 10⁻⁸.
// - EC13 with the suite's controller (f = 0.15, k = 2.8): the network's critical delay, confirmed by the nonlinear
//   network decaying at 0.85 τ* and growing at 1.15 τ*; it lies below the chapter's 0.718 s and 1.301 s.
// - With full damping (f = 1), where the chapter's theorem says every delay is stable (ΣD = 15.6 ≥ Σk = 11.2), the
//   network has a finite critical delay, confirmed the same way.
// - The suite's cloud scenario integrated by RK4 for the delay (DelayIntegrator) loses synchrony as the suite says.
// - The wall-plug account the model supports holds the core term only (the energy the damping dissipates); the
//   other six boundaries are missing, so the chapter's 450× cannot be judged; the core's energy against the energy
//   delivered is reported.

#include <physical_computing/infrastructure/power_grid.hpp>

#include <calx/verification/check.hpp>
#include <physical_computing/computer/wallplug.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

using namespace physical_computing::infrastructure;
using physis::dynamics::State;

namespace {

void note(const std::string& text) { std::printf("    %s\n", text.c_str()); }
std::string str(double x) {
  char b[64];
  std::snprintf(b, sizeof b, "%.6g", x);
  return b;
}

struct Transcribed {
  double r_final = 0, r_min = 1, df = 0;
};

// The suite's run_ec13_power_grid_kuramoto, step for step.
Transcribed transcribed_suite(const PowerGrid& g, bool physical) {
  const std::size_t n = 12, steps = 2000;
  const double dt = 0.005;
  std::vector<double> th(n, 0.0), om(n, 0.0);
  std::vector<std::vector<double>> buf(steps + 300, std::vector<double>(n, 0.0));
  std::vector<double> r;
  Transcribed out;
  out.df = 0;
  for (std::size_t k = 0; k < steps; k++) {
    const double t = double(k) * dt;
    std::vector<double> P = g.net.power;
    if (t >= 2.0) {
      for (std::size_t i = 4; i < 8; i++) P[i] *= 0.65;
      if (physical)
        for (std::size_t i = 0; i < 4; i++) P[i] += 0.35 * (0.75) * std::tanh(3.0 * (t - 2.0));
      else if (t >= 3.2)
        for (std::size_t i = 0; i < 4; i++) P[i] += -2.8 * buf[k - 240][i];
    }
    std::vector<double> dom(n);
    for (std::size_t i = 0; i < n; i++) {
      double c = 0;
      for (std::size_t j = 0; j < n; j++) c += g.net.coupling(i, j) * std::sin(th[i] - th[j]);
      const double d = physical ? g.net.damping[i] : 0.15 * g.net.damping[i];
      dom[i] = (P[i] - d * om[i] - c) / g.net.inertia[i];
    }
    for (std::size_t i = 0; i < n; i++) th[i] += dt * om[i];
    for (std::size_t i = 0; i < n; i++) om[i] += dt * dom[i];
    buf[k] = om;
    if (t >= 2.0)
      for (std::size_t i = 0; i < n; i++) out.df = std::max(out.df, std::fabs(om[i]) / (2 * std::numbers::pi));
    double c = 0, s = 0;
    for (std::size_t i = 0; i < n; i++) c += std::cos(th[i]), s += std::sin(th[i]);
    r.push_back(std::hypot(c, s) / double(n));
  }
  double sum = 0;
  for (std::size_t k = steps - 200; k < steps; k++) sum += r[k];
  out.r_final = sum / 200;
  for (std::size_t k = 400; k < steps; k++) out.r_min = std::min(out.r_min, r[k]);
  return out;
}

double order_of(const std::vector<double>& theta) {
  double c = 0, s = 0;
  for (double t : theta) c += std::cos(t), s += std::sin(t);
  return std::hypot(c, s) / double(theta.size());
}

// The largest |ωᵢ − Ω| over a window of a run.
double excursion(const GridRun& run, std::size_t n, double t0, double t1) {
  double worst = 0;
  for (std::size_t k = 0; k < run.time.size(); k++) {
    if (run.time[k] < t0 || run.time[k] > t1) continue;
    double mean = 0;
    for (std::size_t i = 0; i < n; i++) mean += run.states[k][n + i];
    mean /= double(n);
    for (std::size_t i = 0; i < n; i++) worst = std::max(worst, std::fabs(run.states[k][n + i] - mean));
  }
  return worst;
}

// The growth rate (1/s) of a small perturbation of the controlled network's locked state, by the nonlinear run.
double growth(const PowerGrid& g0, const GridScenario& sc, double T) {
  PowerGrid g = g0;
  g.fault_time = -sc.delay;  // the fault has happened and the controller acts from the start
  const std::size_t n = g.size();
  const auto ls = g.locked(sc);
  State x0(3 * n, 0.0);
  for (std::size_t i = 0; i < n; i++) x0[i] = ls.theta[i], x0[n + i] = ls.frequency + 1e-5 * std::sin(1.0 + double(i));
  const auto run = g.simulate(sc, T, 0.005, &x0);
  const double early = excursion(run, n, 10, 30), late = excursion(run, n, T - 20, T);
  return std::log(late / early) / (T - 30);
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const PowerGrid g = PowerGrid::ec13();
  const std::size_t n = g.size();
  const double pi = std::numbers::pi;

  // 1. The chapter's static numbers.
  {
    GridScenario ramp;
    ramp.monograph_ramp = true;
    const auto spec = g.laplacian_spectrum();
    const auto ls = g.locked(ramp);
    const auto& th = ls.theta;
    double edge = 0;
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = i + 1; j < n; j++)
        if (g.net.coupling(i, j) > 0) edge = std::max(edge, std::fabs(th[i] - th[j]));
    const double err = std::max({std::fabs(spec[1] - 3.652673) / 1e-6, std::fabs(spec.back() - 22.0746) / 1e-4, std::fabs(g.stress(ramp, false) - 0.569819) / 1e-6,
                                 std::fabs(g.stress(ramp, true) - 0.583051) / 1e-6, std::fabs(edge - 0.613310) / 1e-6, std::fabs(order_of(th) - 0.950291) / 1e-6});
    s.check("the chapter's λ₂, λ_max, stresses, edge angle and order (units of the last printed digit)", err, 0.5, "digits");
  }

  // 2. Droop as averaging, by time integration and by Newton's method.
  const double deficit = g.deficit();
  {
    GridScenario droop;
    const auto run = g.simulate(droop, 60.0, 0.005);
    const auto ls = g.locked(droop);
    double total_D = 0;
    for (double d : g.net.damping) total_D += d;
    double angle = 0;
    for (std::size_t i = 0; i < n; i++) angle = std::max(angle, std::fabs((run.states.back()[i] - run.states.back()[0]) - ls.theta[i]));
    const double err = std::max(std::fabs(run.final_frequency / (-deficit / total_D) - 1), angle);
    s.check("droop alone settles at Ω = −ΔP/ΣD and at the power-flow solution", err, 1e-9, "relative / rad");
    note("ΔP = " + str(deficit) + " p.u., Ω = " + str(-deficit / total_D) + " rad/s = " + str(-deficit / total_D / (2 * pi)) + " Hz");
  }

  // 3. The energy identity over the ramp's run.
  GridRun ramp_run;
  {
    GridScenario ramp;
    ramp.monograph_ramp = true;
    const double dt = 0.005, T = 10.0;
    ramp_run = g.simulate(ramp, T, dt);
    auto energy = [&](const State& x) {
      double e = 0;
      for (std::size_t i = 0; i < n; i++) e += 0.5 * g.net.inertia[i] * x[n + i] * x[n + i];
      for (std::size_t i = 0; i < n; i++)
        for (std::size_t j = i + 1; j < n; j++) e -= g.net.coupling(i, j) * std::cos(x[i] - x[j]);
      return e;
    };
    // Integrands at each step; Simpson's rule on [0, 2] and [2, 10] separately (the injections jump at the fault).
    const std::size_t steps = ramp_run.time.size() - 1, at_fault = static_cast<std::size_t>(std::llround(g.fault_time / dt));
    std::vector<double> work(steps + 1), loss(steps + 1);
    for (std::size_t k = 0; k <= steps; k++) {
      const auto& x = ramp_run.states[k];
      const double t = ramp_run.time[k];
      // At the fault the left and right limits differ; Simpson on each side uses its own limit.
      const auto P = g.power_at(t, ramp);
      for (std::size_t i = 0; i < n; i++) work[k] += x[n + i] * P[i], loss[k] += g.net.damping[i] * x[n + i] * x[n + i];
    }
    auto simpson = [&](const std::vector<double>& y, std::size_t a, std::size_t b, double left_override, bool use_left) {
      double sum = 0;
      for (std::size_t k = a; k <= b; k++) {
        const double w = (k == a || k == b) ? 1 : ((k - a) % 2 ? 4 : 2);
        const double v = (use_left && k == b) ? left_override : y[k];
        sum += w * v;
      }
      return sum * dt / 3;
    };
    // The left limit of the work at the fault: injections before it.
    double work_left = 0;
    {
      const auto& x = ramp_run.states[at_fault];
      for (std::size_t i = 0; i < n; i++) work_left += x[n + i] * g.net.power[i];
    }
    const double W = simpson(work, 0, at_fault, work_left, true) + simpson(work, at_fault, steps, 0, false);
    const double Dsp = simpson(loss, 0, at_fault, 0, false) + simpson(loss, at_fault, steps, 0, false);
    const double dE = energy(ramp_run.states.back()) - energy(ramp_run.states.front());
    s.check("energy identity: ΔE = ∫Σ ω P − ∫Σ D ω² (relative to the dissipation)", std::fabs(dE - (W - Dsp)) / Dsp, 1e-6, "relative");
    note("dissipated by damping over 10 s: " + str(Dsp) + " p.u.·s; work of the injections " + str(W) + " p.u.·s");

    // The wall-plug account the model supports.
    physical_computing::computer::WallPlugAccount account;
    account.add({"damping dissipation over the event", physical_computing::computer::Boundary::core, Dsp, physical_computing::computer::Basis::derived, "swing-equation run, per unit of the system base × 1 s"});
    double delivered = 0;
    for (std::size_t k = 0; k + 1 < ramp_run.time.size(); k++) {
      const auto P = g.power_at(ramp_run.time[k], ramp);
      for (std::size_t i = 0; i < n; i++)
        if (P[i] < 0) delivered -= P[i] * dt;
    }
    s.require("the account holds the core term only: six boundaries missing, so 450× cannot be judged", account.missing().size() == 6 && account.core_share() == 1.0);
    note("core energy " + str(Dsp) + " p.u.·s against " + str(delivered) + " p.u.·s delivered to the loads (" + str(Dsp / delivered) + ")");
  }

  // 4. The suite transcribed, and the claim without the oracle.
  {
    const auto phys = transcribed_suite(g, true), cloud = transcribed_suite(g, false);
    const double err = std::max({std::fabs(phys.r_final - 0.950285) / 1e-6, std::fabs(phys.r_min - 0.946896) / 1e-6, std::fabs(phys.df - 0.0343) / 1e-4,
                                 std::fabs(cloud.r_final - 0.455953) / 1e-6, std::fabs(cloud.r_min - 0.111521) / 1e-6, std::fabs(cloud.df - 1.0125) / 1e-4});
    s.check("the suite's explicit Euler transcribed reproduces its six numbers (last printed digit)", err, 0.5, "digits");

    GridScenario droop;
    droop.start_at_rest = true;
    const auto run = g.simulate(droop, 10.0, 0.005);
    GridScenario ramp = droop;
    ramp.monograph_ramp = true;
    const auto rr = g.simulate(ramp, 10.0, 0.005);
    // From the locked state before the fault, the excursion is the fault's own (the suite starts at θ = 0, not a
    // locked state, and its |Δf| at the fault is still the start's transient).
    const auto from_lock = g.simulate(GridScenario{}, 10.0, 0.005);
    note("from the locked state: droop alone |Δf| " + str(from_lock.max_deviation) + " Hz, r_min " + str(from_lock.min_order));
    s.require("droop alone, with no oracle, keeps |Δf| < 0.5 Hz and r > 0.9 after the fault", run.max_deviation < 0.5 && run.min_order > 0.9,
              "|Δf| " + str(run.max_deviation) + " Hz, r_min " + str(run.min_order) + ", final f " + str(run.final_frequency / (2 * pi)) + " Hz; with the ramp (RK4) |Δf| " +
                  str(rr.max_deviation) + " Hz, r_final " + str(rr.final_order));
  }

  // 5. The delay boundary against closed forms.
  {
    // One bus: the chapter's theorem.
    PowerGrid one;
    one.net.inertia = {8.0};
    one.net.damping = {2.34};
    one.net.power = {0.0};
    one.net.coupling = calx::linalg::Matrix(1);
    one.controlled = {0};
    GridScenario sc;
    sc.gain = 11.2;
    const double a = one.critical_delay(sc), b = PowerGrid::aggregate_critical_delay(8.0, 2.34, 11.2);

    // A path of five buses, all controlled: each Laplacian mode s² + (d + κ e^{−sτ}) s + ℓ = 0 crosses where
    // ω⁴ − (2ℓ + κ² − d²) ω² + ℓ² = 0.
    PowerGrid path;
    const std::size_t m = 5;
    const double M = 1.3, D = 0.4, K = 1.1, k = 1.7;
    path.net.inertia.assign(m, M);
    path.net.damping.assign(m, D);
    path.net.power.assign(m, 0.0);
    path.net.coupling = calx::linalg::Matrix(m);
    for (std::size_t i = 0; i + 1 < m; i++) path.net.coupling(i, i + 1) = path.net.coupling(i + 1, i) = K;
    path.controlled = {0, 1, 2, 3, 4};
    GridScenario ps;
    ps.gain = k;
    const double d = D / M, kap = k / M;
    double closed = PowerGrid::aggregate_critical_delay(M, D, k);
    for (std::size_t q = 1; q < m; q++) {
      const double l = 2 * K * (1 - std::cos(pi * double(q) / double(m))) / M;
      const double bq = 2 * l + kap * kap - d * d, disc = std::sqrt(bq * bq - 4 * l * l);
      for (double w2 : {(bq - disc) / 2, (bq + disc) / 2}) {
        const double w = std::sqrt(w2);
        const std::complex<double> z = std::complex<double>(w2 - l, -w * d) / std::complex<double>(0, w * kap);
        double ph = -std::arg(z);
        if (ph <= 0) ph += 2 * pi;
        closed = std::min(closed, ph / w);
      }
    }
    const double net_tau = path.critical_delay(ps);
    s.check("D-subdivision: one bus and a path of five against their closed forms", std::max(std::fabs(a / b - 1), std::fabs(net_tau / closed - 1)), 1e-8, "relative");
    note("one bus " + str(a) + " s (theorem " + str(b) + " s); path " + str(net_tau) + " s (modes " + str(closed) + " s)");
  }

  // 6. EC13 with the suite's controller.
  {
    GridScenario sc;
    sc.damping_fraction = 0.15, sc.gain = 2.8;
    const bool stable0 = g.stable_without_delay(sc);
    const double tau = g.critical_delay(sc);
    GridScenario below = sc, above = sc;
    below.delay = 0.85 * tau, above.delay = 1.15 * tau;
    const double gb = growth(g, below, 150), ga = growth(g, above, 150);
    s.require("suite's controller: critical delay confirmed by the nonlinear network (decays at 0.85 τ*, grows at 1.15 τ*), below 0.718 s",
              stable0 && gb < 0 && ga > 0 && tau < 0.718,
              "τ* = " + str(tau) + " s against the chapter's 0.718 s (one bus) and " + str(PowerGrid::aggregate_critical_delay(8.0, 2.34, 11.2)) + " s (aggregate); rates " + str(gb) +
                  " and " + str(ga) + " 1/s");
  }

  // 7. Full damping: the aggregate theorem's delay independence fails in the network.
  {
    GridScenario sc;
    sc.gain = 2.8;
    const double tau = g.critical_delay(sc);
    GridScenario below = sc, above = sc;
    below.delay = 0.85 * tau, above.delay = 1.15 * tau;
    const double gb = growth(g, below, 150), ga = growth(g, above, 150);
    // The largest gain per controlled bus for which no delay destabilises.
    double lo = 0, hi = 2.8;
    for (int it = 0; it < 16; it++) {
      GridScenario t = sc;
      t.gain = 0.5 * (lo + hi);
      (std::isinf(g.critical_delay(t, 2000)) ? lo : hi) = t.gain;
    }
    s.require("full damping (ΣD = 15.6 ≥ Σk = 11.2): the network still has a finite critical delay, confirmed by the nonlinear network",
              std::isfinite(tau) && gb < 0 && ga > 0,
              "τ* = " + str(tau) + " s; rates " + str(gb) + " and " + str(ga) + " 1/s; delay-independent only for k ≤ " + str(lo) + " per generator");
  }

  // 8. The suite's cloud scenario by RK4 with the delay.
  {
    GridScenario sc;
    sc.damping_fraction = 0.15, sc.gain = 2.8, sc.delay = 1.2, sc.start_at_rest = true;
    const auto run = g.simulate(sc, 10.0, 0.005);
    s.require("the suite's cloud scenario, integrated accurately, loses synchrony (|Δf| > 0.5 Hz or r_min < 0.8)", run.max_deviation > 0.5 || run.min_order < 0.8,
              "|Δf| " + str(run.max_deviation) + " Hz, r_min " + str(run.min_order) + ", r_final " + str(run.final_order));
  }

  return s.done();
}
