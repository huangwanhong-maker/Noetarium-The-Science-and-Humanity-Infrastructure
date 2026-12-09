// An AC power network as a computer of its own power balance: the swing-equation network of *Emerging Computing for
// Climate Changes* (ch. 68, its suite EC13), with droop as distributed averaging, the loss of generation, and a
// centralised controller whose commands arrive after a delay.
//
// The model. Buses i = 1..N with rotor (or virtual-machine) angles θᵢ and frequencies ωᵢ in a frame turning at the
// nominal frequency obey the swing equation with lossless lines,
//
//   Mᵢ ωᵢ' = Pᵢ(t) + uᵢ(t) − f Dᵢ ωᵢ − Σⱼ Kᵢⱼ sin(θᵢ − θⱼ) (+ a governor's lagged term),
//
// physis::dynamics::InertialOscillators (Filatrella, Nielsen and Pedersen 2008; Kundur 1994, ch. 3 and 12). Dᵢ is
// the bus's damping and primary droop together (the chapter's D_droop), f ≤ 1 the fraction of it kept, Pᵢ(t) the
// injections (a fault scales a set of buses by a factor at a time), uᵢ the actions on the controlled buses:
// - droop alone (u = 0): any locked state turns at Ω = Σ P / Σ f D, so the network computes the deficit's average
//   and each bus takes the share f Dᵢ/Σ f D of it, with the steady deviation ΔP / Σ f D (exact, physis);
// - the monograph's ramp: u = (ΔP_loss / n) tanh(3 (t − t_f)) on each of the n controlled buses, which supplies the
//   exact deficit after the fault. It is a feedforward that knows the deficit (the suite's 0.35 × 0.75 on each of four
//   generators), not droop: with it the frequency returns to zero, with droop alone it does not;
// - a centralised controller: u = −k ωᵢ(t − τ) on each controlled bus, from measurements taken after the fault
//   (u = 0 until t_f + τ, as in the suite). The delay model is one constant delay τ for measurement, computation and
//   actuation together, the command held continuously (no sampling); the suite's 1.2 s is the case τ = 1.2 s.
//
// The delay boundary. Linearised about the locked state θ* that the controlled network reaches, the characteristic
// equation is det(s² M + s F(s) + L(θ*) + s k e^{−sτ} E) = 0, F the kept damping (with a governor's g/(1 + sT)), L
// the weighted Laplacian, E the controlled buses. Roots cross the imaginary axis at s = iω only where
// z = e^{−iωτ} is a root of the polynomial Q(z) = det(A(ω) + iωk z E), A(ω) = L − ω²M + iωF(iω), on the unit circle
// (the D-subdivision of Neimark; e.g. Michiels and Niculescu 2007, Stability and Stabilization of Time-Delay
// Systems, ch. 1): critical_delay() scans ω for changes in the number of roots inside |z| = 1, located by bisection (Q's
// coefficients by its values at r + 1 points of the circle, r controlled buses; roots by Durand and Kerner's
// iteration), each crossing giving τ = (−arg z mod 2π)/ω, and
// returns the least, +∞ when none. Where the undelayed system is stable (stable_without_delay()) the least such τ is
// the delay at which the first roots reach the axis. The chapter's theorem treats the centre-of-inertia mode alone,
// M ω' = −D ω − κ ω(t − τ): stable for every delay when D ≥ κ, else up to τ = M acos(−D/κ)/√(κ² − D²)
// (aggregate_critical_delay()); in a network the controlled buses' own modes may cross first.
//
// State: (θ, ω, p) per bus, per unit with ω in rad/s (the chapter's units). Noise (switchable): each load bus's
// injection is perturbed by a value held for `noise_interval` seconds and drawn from calx's keyed stream, normal with
// standard deviation `load_noise` (p.u.).
//
// The integrator: without delay, the classical Runge–Kutta step of physis::dynamics (error O(dt⁴)); with a delay,
// physis::dynamics::DelayIntegrator (the method of steps with RK4 and cubic Hermite interpolation, O(h⁴)), with
// h = τ/round(τ/dt). The fault time should lie on the step grid (it does for the suite's 2 s and 5 ms); otherwise
// the step across it is first order.
//
// Limits: lossless lines (no voltages, reactive power or conductances); no protection, line limits or cascades; one
// constant delay; no sampling or quantisation of the controller; loads as constant power. Checks:
// tests/check_power_grid.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/random/stream.hpp>
#include <physis/dynamics/delay.hpp>
#include <physis/dynamics/flows.hpp>
#include <physis/dynamics/inertial_oscillators.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::infrastructure {

// ---- complex numerics (provisional: to move to calx, beside linalg's real determinant and the polynomial roots
// its eigenvalue routines imply) --------------------------------------------------------------------------------------
namespace detail {

// The determinant of a complex n × n matrix (row-major) by Gaussian elimination with partial pivoting.
inline std::complex<double> complex_determinant(std::vector<std::complex<double>> a, std::size_t n) {
  std::complex<double> det = 1;
  for (std::size_t c = 0; c < n; c++) {
    std::size_t p = c;
    for (std::size_t r = c + 1; r < n; r++)
      if (std::abs(a[r * n + c]) > std::abs(a[p * n + c])) p = r;
    if (a[p * n + c] == 0.0) return 0;
    if (p != c) {
      for (std::size_t k = 0; k < n; k++) std::swap(a[p * n + k], a[c * n + k]);
      det = -det;
    }
    det *= a[c * n + c];
    for (std::size_t r = c + 1; r < n; r++) {
      const auto f = a[r * n + c] / a[c * n + c];
      for (std::size_t k = c; k < n; k++) a[r * n + k] -= f * a[c * n + k];
    }
  }
  return det;
}

// The roots of Σ cₘ zᵐ (cᵣ ≠ 0) by the iteration of Durand and Kerner (Weierstrass's method), polished by Newton.
inline std::vector<std::complex<double>> polynomial_roots(const std::vector<std::complex<double>>& c) {
  const std::size_t r = c.size() - 1;
  std::vector<std::complex<double>> a(r + 1);
  for (std::size_t m = 0; m <= r; m++) a[m] = c[m] / c[r];
  auto p = [&](std::complex<double> z) {
    std::complex<double> v = 0;
    for (std::size_t m = r + 1; m-- > 0;) v = v * z + a[m];
    return v;
  };
  auto dp = [&](std::complex<double> z) {
    std::complex<double> v = 0;
    for (std::size_t m = r; m >= 1; m--) v = v * z + double(m) * a[m];
    return v;
  };
  double bound = 0;
  for (std::size_t m = 0; m < r; m++) bound = std::max(bound, std::abs(a[m]));
  bound += 1;
  std::vector<std::complex<double>> z(r);
  const std::complex<double> seed(0.4, 0.9);
  for (std::size_t j = 0; j < r; j++) z[j] = bound * std::pow(seed, double(j + 1)) / std::abs(std::pow(seed, double(j + 1)));
  // Durand and Kerner converge quadratically to simple roots; the iteration stops at 10⁻¹² and Newton polishes.
  for (int it = 0; it < 500; it++) {
    double change = 0;
    for (std::size_t j = 0; j < r; j++) {
      std::complex<double> den = 1;
      for (std::size_t k = 0; k < r; k++)
        if (k != j) den *= z[j] - z[k];
      const auto step = p(z[j]) / den;
      z[j] -= step;
      change = std::max(change, std::abs(step) / (1 + std::abs(z[j])));
    }
    if (change < 1e-12) break;
  }
  for (auto& w : z)
    for (int it = 0; it < 3; it++) {
      const auto d = dp(w);
      if (d != 0.0) w -= p(w) / d;
    }
  return z;
}

}  // namespace detail

struct GridScenario {
  double damping_fraction = 1;  // f: the share of each bus's damping and droop kept (the suite's cloud case: 0.15)
  bool monograph_ramp = false;  // the suite's feedforward of the exact deficit on the controlled buses
  double gain = 0;              // k: a centralised controller's gain on each controlled bus (p.u. per rad/s)
  double delay = 0;             // τ (s); a gain with no delay acts at once from the fault
  double load_noise = 0;        // standard deviation of each load's perturbation (p.u.); 0 for none
  double noise_interval = 0.1;  // s over which a perturbation is held
  std::uint64_t key = 0;
  bool start_at_rest = false;   // θ = ω = 0 at t = 0 (the suite's start); otherwise the locked state before the fault
};

struct GridRun {
  std::vector<double> time;                       // s, every step
  std::vector<physis::dynamics::State> states;   // (θ, ω, p) at those times
  std::vector<double> order;                      // r = |Σ e^{iθ}| / N
  double final_order = 0;                         // r averaged over the last second
  double min_order = 1;                           // least r from the fault on
  double max_deviation = 0;                       // largest |ωᵢ| / 2π from the fault on (Hz)
  double final_frequency = 0;                     // the centre-of-inertia frequency at the end (rad/s)
};

class PowerGrid {
 public:
  physis::dynamics::InertialOscillators net;  // before the fault, full damping
  std::vector<std::size_t> controlled;        // buses the ramp or the controller act on
  std::vector<std::size_t> faulted;           // buses whose injection the fault scales
  std::vector<std::size_t> loads;             // buses the noise perturbs
  double fault_time = 2, fault_factor = 0.65;

  // The suite's twelve-bus microgrid: four generators, four inverters, four loads on a ring (4.2) with five chords
  // (3.2), M = 1.2, 0.45, 0.35, D = 1.8, 1.5, 0.6, injections summing to zero; at 2 s the inverters lose 35%.
  static PowerGrid ec13() {
    PowerGrid g;
    const std::size_t n = 12;
    g.net.inertia = {1.2, 1.2, 1.2, 1.2, 0.45, 0.45, 0.45, 0.45, 0.35, 0.35, 0.35, 0.35};
    g.net.damping = {1.8, 1.8, 1.8, 1.8, 1.5, 1.5, 1.5, 1.5, 0.6, 0.6, 0.6, 0.6};
    g.net.power = {1.1, 1.0, 0.9, 1.0, 0.8, 0.7, 0.8, 0.7, -1.75, -1.75, -1.75, -1.75};
    g.net.coupling = calx::linalg::Matrix(n);
    for (std::size_t i = 0; i < n; i++) g.net.coupling(i, (i + 1) % n) = g.net.coupling((i + 1) % n, i) = 4.2;
    const std::size_t chords[5][2] = {{0, 6}, {2, 8}, {4, 10}, {1, 5}, {7, 11}};
    for (const auto& c : chords) g.net.coupling(c[0], c[1]) = g.net.coupling(c[1], c[0]) = 3.2;
    g.controlled = {0, 1, 2, 3};
    g.faulted = {4, 5, 6, 7};
    g.loads = {8, 9, 10, 11};
    return g;
  }

  std::size_t size() const { return net.size(); }

  // The generation lost at the fault (p.u., positive for a loss).
  double deficit() const {
    double d = 0;
    for (std::size_t i : faulted) d += (1 - fault_factor) * net.power[i];
    return d;
  }

  // The injections at time t without noise or controller: the fault, and the ramp where the scenario has it.
  std::vector<double> power_at(double t, const GridScenario& sc) const { return power_at(t, sc, t >= fault_time); }
  // The same with the side of the fault given (an integrator decides it by the start of its step, so that no step
  // mixes the two regimes).
  std::vector<double> power_at(double t, const GridScenario& sc, bool after) const {
    std::vector<double> p = net.power;
    if (after) {
      for (std::size_t i : faulted) p[i] *= fault_factor;
      if (sc.monograph_ramp && !controlled.empty())
        for (std::size_t i : controlled) p[i] += deficit() / double(controlled.size()) * std::tanh(3.0 * (t - fault_time));
    }
    return p;
  }

  // The network whose locked states the scenario settles to: kept damping plus the controller's gain (delay does not
  // move an equilibrium), injections after the fault (or before), the ramp at its end value.
  physis::dynamics::InertialOscillators steady_network(const GridScenario& sc, bool after = true) const {
    auto w = net;
    for (std::size_t i = 0; i < size(); i++) w.damping[i] = sc.damping_fraction * net.damping[i];
    for (std::size_t i : controlled) w.damping[i] += sc.gain;
    w.power = power_at(after ? std::numeric_limits<double>::infinity() : 0.0, sc);
    return w;
  }

  physis::dynamics::LockedState locked(const GridScenario& sc, bool after = true) const { return physis::dynamics::locked_state(steady_network(sc, after)); }

  // The steady frequency after the fault (rad/s): −ΔP/Σ(f D + k) with droop and controller alone, 0 with the ramp.
  double steady_frequency(const GridScenario& sc) const { return steady_network(sc).synchronous_frequency(); }

  // The Laplacian of the couplings: its spectrum and algebraic connectivity.
  std::vector<double> laplacian_spectrum() const { return calx::linalg::symmetric_eigen(physis::dynamics::weighted_laplacian(net.coupling)).values; }
  double fiedler() const { return laplacian_spectrum().at(1); }

  // The linearised stress ‖Bᵀ L† (P − DΩ)‖_∞ of Dörfler, Chertkov and Bullo, before or after the fault.
  double stress(const GridScenario& sc, bool after) const { return physis::dynamics::synchronisation_stress(steady_network(sc, after)); }

  GridRun simulate(const GridScenario& sc, double t_end, double dt, const physis::dynamics::State* initial = nullptr) const {
    const std::size_t n = size();
    if (!(dt > 0) || !(t_end > 0)) throw std::invalid_argument("PowerGrid::simulate: positive step and duration");
    auto base = net;
    for (std::size_t i = 0; i < n; i++) base.damping[i] = sc.damping_fraction * net.damping[i];
    // Noise, drawn in advance so that the right-hand side is a function of time.
    std::vector<double> noise;
    const std::size_t intervals = sc.load_noise > 0 ? static_cast<std::size_t>(std::ceil(t_end / sc.noise_interval)) + 2 : 0;
    if (intervals) {
      calx::random::Stream rng(sc.key, 68, 13, 0);
      noise.resize(intervals * loads.size());
      for (auto& v : noise) v = sc.load_noise * rng.normal();
    }
    // Each regime (before or after the fault, the controller off or on, a noise interval) is decided by the start of
    // the step, so that a Runge–Kutta step never mixes two of them.
    double step_start = 0;
    auto injections = [&](double t) {
      auto p = power_at(t, sc, step_start >= fault_time - 1e-12);
      if (intervals) {
        const std::size_t k = std::min<std::size_t>(intervals - 1, static_cast<std::size_t>(std::max(0.0, step_start) / sc.noise_interval + 1e-9));
        for (std::size_t j = 0; j < loads.size(); j++) p[loads[j]] += noise[k * loads.size() + j];
      }
      return p;
    };
    physis::dynamics::State x0;
    if (initial) x0 = *initial;
    else {
      x0 = base.rest();
      if (!sc.start_at_rest) {
        const auto ls = locked(sc, false);
        for (std::size_t i = 0; i < n; i++) x0[i] = ls.theta[i], x0[n + i] = ls.frequency;
      }
    }
    if (x0.size() != 3 * n) throw std::invalid_argument("PowerGrid::simulate: an initial state (θ, ω, p) of 3N values");

    GridRun run;
    auto record = [&](double t, const physis::dynamics::State& x) {
      run.time.push_back(t);
      run.states.push_back(x);
      double c = 0, s = 0;
      for (std::size_t i = 0; i < n; i++) c += std::cos(x[i]), s += std::sin(x[i]);
      const double r = std::hypot(c, s) / double(n);
      run.order.push_back(r);
      if (t >= fault_time - 1e-12) {
        run.min_order = std::min(run.min_order, r);
        for (std::size_t i = 0; i < n; i++) run.max_deviation = std::max(run.max_deviation, std::fabs(x[n + i]) / (2 * std::numbers::pi));
      }
    };

    const bool delayed = sc.gain != 0 && sc.delay > 0;
    if (!delayed) {
      auto w = base;
      auto f = [&](double t, const physis::dynamics::State& x, physis::dynamics::State& dx) {
        w.power = injections(t);
        if (sc.gain != 0 && step_start >= fault_time - 1e-12)
          for (std::size_t i : controlled) w.power[i] -= sc.gain * x[n + i];
        w(t, x, dx);
      };
      const std::size_t steps = static_cast<std::size_t>(std::llround(t_end / dt));
      physis::dynamics::State x = x0;
      record(0, x);
      for (std::size_t k = 0; k < steps; k++) {
        step_start = double(k) * dt;
        physis::dynamics::rk4_step(f, step_start, x, dt);
        record(double(k + 1) * dt, x);
      }
    } else {
      auto w = base;
      const double tau = sc.delay, ft = fault_time;
      auto f = [w, &injections, &sc, &step_start, this, n, tau, ft](double t, const physis::dynamics::State& x, const physis::dynamics::State& xd, physis::dynamics::State& dx) mutable {
        w.power = injections(t);
        if (step_start - tau >= ft - 1e-12)
          for (std::size_t i : controlled) w.power[i] -= sc.gain * xd[n + i];
        w(t, x, dx);
      };
      const std::size_t m = std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(tau / dt)));
      physis::dynamics::DelayIntegrator integ(f, 3 * n, tau, m, physis::dynamics::constant_history(x0));
      const double h = integ.step_size();
      const std::size_t steps = static_cast<std::size_t>(std::llround(t_end / h));
      record(0, integ.state());
      for (std::size_t k = 0; k < steps; k++) {
        step_start = integ.time();
        integ.step();
        record(integ.time(), integ.state());
      }
    }
    const double t_last = run.time.back();
    double sum = 0;
    std::size_t count = 0;
    for (std::size_t k = 0; k < run.time.size(); k++)
      if (run.time[k] > t_last - 1.0 + 1e-12) sum += run.order[k], count++;
    run.final_order = count ? sum / double(count) : run.order.back();
    run.final_frequency = base.centre_frequency(run.states.back());
    return run;
  }

  // Whether the controlled network is stable with no delay (the start of the D-subdivision).
  bool stable_without_delay(const GridScenario& sc) const {
    const auto w = steady_network(sc);
    const auto ls = physis::dynamics::locked_state(w);
    return ls.converged && physis::dynamics::stability_margin(physis::dynamics::linear_spectrum(w, ls.theta)) < 0;
  }

  // The roots z of Q(z) = det(A(ω) + iωk z E) at one frequency.
  std::vector<std::complex<double>> crossing_roots(const GridScenario& sc, const calx::linalg::Matrix& L, double omega) const {
    const std::size_t n = size(), r = controlled.size();
    const std::complex<double> I(0, 1);
    std::vector<std::complex<double>> A(n * n);
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = 0; j < n; j++) A[i * n + j] = L(i, j);
    for (std::size_t i = 0; i < n; i++) {
      std::complex<double> F = sc.damping_fraction * net.damping[i];
      if (net.restoring() && net.gain[i] > 0) F += net.gain[i] / (1.0 + I * omega * net.lag[i]);
      A[i * n + i] += -omega * omega * net.inertia[i] + I * omega * F;
    }
    const std::complex<double> c = I * omega * sc.gain;
    std::vector<std::complex<double>> values(r + 1), coeff(r + 1, 0.0);
    for (std::size_t k = 0; k <= r; k++) {
      const auto z = std::polar(1.0, 2 * std::numbers::pi * double(k) / double(r + 1));
      auto B = A;
      for (std::size_t i : controlled) B[i * n + i] += c * z;
      values[k] = detail::complex_determinant(std::move(B), n);
    }
    for (std::size_t m = 0; m <= r; m++) {
      for (std::size_t k = 0; k <= r; k++) coeff[m] += values[k] * std::polar(1.0, -2 * std::numbers::pi * double(k * m) / double(r + 1));
      coeff[m] /= double(r + 1);
    }
    return detail::polynomial_roots(coeff);
  }

  // The least delay at which characteristic roots reach the imaginary axis; +∞ when none does (or no controller).
  double critical_delay(const GridScenario& sc, std::size_t samples = 4000) const {
    if (sc.gain == 0 || controlled.empty()) return std::numeric_limits<double>::infinity();
    const auto w = steady_network(sc);
    const auto ls = physis::dynamics::locked_state(w);
    if (!ls.converged) throw std::runtime_error("PowerGrid::critical_delay: no locked state");
    const auto L = physis::dynamics::weighted_laplacian(net.coupling, ls.theta);
    double lmax = 0, mmin = std::numeric_limits<double>::infinity(), dmax = 0;
    for (std::size_t i = 0; i < size(); i++) {
      lmax = std::max(lmax, std::fabs(L(i, i)));
      mmin = std::min(mmin, net.inertia[i]);
      dmax = std::max(dmax, sc.damping_fraction * net.damping[i] + (net.restoring() ? net.gain[i] : 0.0));
    }
    const double omega_max = 4 * (2 * std::sqrt(lmax / mmin) + (std::fabs(sc.gain) + dmax) / mmin);
    // The number of roots inside the unit circle changes exactly where roots cross it (by two where two cross at
    // once, as in a symmetric network); each change is located by bisection on that count.
    auto inside = [&](double om) {
      int count = 0;
      for (const auto& z : crossing_roots(sc, L, om)) count += std::abs(z) < 1 ? 1 : 0;
      return count;
    };
    double best = std::numeric_limits<double>::infinity();
    double w0 = omega_max * 1e-6;
    int c0 = inside(w0);
    for (std::size_t k = 1; k <= samples; k++) {
      const double w1 = omega_max * double(k) / double(samples);
      const int c1 = inside(w1);
      if (c1 != c0) {
        double a = w0, b = w1;
        for (int it = 0; it < 80 && b - a > 1e-15 * omega_max; it++) {
          const double mid = 0.5 * (a + b);
          (inside(mid) == c0 ? a : b) = mid;
        }
        const double om = 0.5 * (a + b);
        const auto zs = crossing_roots(sc, L, om);
        std::size_t j = 0;
        for (std::size_t q = 1; q < zs.size(); q++)
          if (std::fabs(std::abs(zs[q]) - 1) < std::fabs(std::abs(zs[j]) - 1)) j = q;
        double phase = -std::arg(zs[j]);
        if (phase <= 0) phase += 2 * std::numbers::pi;
        best = std::min(best, phase / om);
      }
      w0 = w1, c0 = c1;
    }
    return best;
  }

  // The chapter's centre-of-inertia theorem: M ω' = −D ω − κ ω(t − τ).
  static double aggregate_critical_delay(double M, double D, double kappa) {
    if (D >= kappa) return std::numeric_limits<double>::infinity();
    return M * std::acos(-D / kappa) / std::sqrt(kappa * kappa - D * D);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "infrastructure", d.substrate = "AC power network (swing equation, droop)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"active power injections", "p.u."}};
    d.outputs = {{"bus frequencies", "rad/s"}, {"bus angles", "rad"}};
    double M = 0, D = 0;
    for (std::size_t i = 0; i < size(); i++) M += net.inertia[i], D += net.damping[i];
    d.time_scale = M / D;
    d.materials.materials = {{"copper", "conductors and machine windings"}, {"aluminium", "overhead lines"}, {"silicon metal", "inverters' semiconductors"}};
    d.materials.hazards = {"high voltage", "the stored energy of rotating machines"};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "swing equation on a lossless network (physis::dynamics::inertial_oscillators), delayed control by physis::dynamics::delay";
    d.limits = {"lossless lines, no voltages", "no protection or line limits", "one constant delay, no sampling", "constant-power loads"};
    return d;
  }
};

}  // namespace physical_computing::infrastructure
