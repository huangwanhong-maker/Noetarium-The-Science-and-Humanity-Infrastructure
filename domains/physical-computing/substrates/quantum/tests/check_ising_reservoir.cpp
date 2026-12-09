// Checks of physical_computing/quantum/ising_reservoir.hpp against closed forms, theorems and independent counts.
//
// - Closed forms at J = 0 (H = hΣZ): after an input u the written qubit has ⟨Z₀⟩(t) = 1 − 2u e^{−γ₁t} and
//   ⟨X₀⟩(t) = 2√(u(1 − u)) cos(2ht) e^{−(γ₁/2 + γ_φ)t}, the other qubit stays at ⟨Z₁⟩ = 1; with and without
//   dissipation, over three successive inputs (1e-12: the splitting is exact here, since amplitude damping and
//   dephasing commute with rotations about Z).
// - A run with dissipation leaves a state: trace 1, Hermitian, no eigenvalue below −1e-12.
// - Contraction: the trace distance between two copies started apart and driven alike never increases from one
//   input to the next (a theorem for every completely positive trace-preserving map; 1e-12).
// - Memory capacity at J = 0 in closed form: the signals carry u_t alone and linearly, so MC₀ = 1 and MC_k = 0 for
//   k ≥ 1; the estimate's sum over k ≥ 1 lies below three times its expected finite-sample bias (about one per
//   held-out row per delay, one signal being independent). For the coupled reservoir MC ≤ N·V plus the bias of
//   N·V signals (Jaeger 2002, Proposition 2).
// - Shot noise: from S shots the estimate of ⟨Z_i⟩ is unbiased with variance (1 − ⟨Z_i⟩²)/S (the binomial law),
//   both within five standard errors over 5000 draws.
// - The measurement budget equals its closed forms: S·V·T runs; S·V·T(T + 1)/2 injections and
//   S[Vτ T(T − 1)/2 + Tτ(V + 1)/2] of device time replaying the whole history; S·V[w(w + 1)/2 + (T − w)(w + 1)]
//   injections replaying a window of w; one run for an ensemble.
// - The linear twin is the reservoir's first-order term: at constant input it equals the reservoir from any start,
//   closed and dissipating (1e-10); for inputs ū + εξ_t (ε = 0.01, 0.005, dissipating, 20 inputs) the difference is
//   second order, halving ε quartering it (ratio within 0.1 of 4; the next order is relative O(ε)).
// - The description: the platforms' critical raw materials as Regulation (EU) 2024/1252 names them.
//
// After the checks it prints, as findings, NARMA-2 and NARMA-5 against the linear twin and a delay line, the
// memory capacities, and what shot noise and dissipation do to them.

#include <physical_computing/quantum/ising_reservoir.hpp>

#include <physis/quantum/information.hpp>
#include <tyche/learning/readout.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

using namespace physical_computing::quantum;
namespace pq = physis::quantum;

namespace {
IsingReservoirParameters free_spins(double gamma1, double gammaphi) {
  IsingReservoirParameters p;
  p.qubits = 2, p.coupling = 0, p.field = 0.7, p.interval = 1.0, p.virtual_nodes = 8;
  p.relaxation = gamma1, p.dephasing = gammaphi, p.steps_per_node = 1;
  return p;
}
std::vector<double> uniform_inputs(std::size_t n, double lo, double hi, std::uint64_t seed) {
  calx::random::Stream rng(seed, 0x494E50u, 0, 0);
  std::vector<double> u(n);
  for (auto& v : u) v = rng.uniform(lo, hi);
  return u;
}
double max_abs_difference(const calx::linalg::Rectangular& a, const calx::linalg::Rectangular& b) {
  double m = 0;
  for (std::size_t k = 0; k < a.a.size(); k++) m = std::max(m, std::fabs(a.a[k] - b.a[k]));
  return m;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const auto start = std::chrono::steady_clock::now();

  // Closed forms at J = 0.
  {
    double worst = 0;
    for (auto [g1, gp] : {std::pair{0.0, 0.0}, std::pair{0.1, 0.05}}) {
      IsingReservoir r(free_spins(g1, gp));
      const auto& p = r.parameters();
      for (double u : {0.2, 0.7, 0.45}) {
        const auto x = r.step(u);
        for (std::size_t v = 1; v <= p.virtual_nodes; v++) {
          const double t = static_cast<double>(v) * p.interval / static_cast<double>(p.virtual_nodes);
          worst = std::max(worst, std::fabs(x[(v - 1) * 2] - (1 - 2 * u * std::exp(-g1 * t))));
          worst = std::max(worst, std::fabs(x[(v - 1) * 2 + 1] - 1));
        }
        const double t = p.interval;
        const double x0 = 2 * std::sqrt(u * (1 - u)) * std::cos(2 * p.field * t) * std::exp(-(g1 / 2 + gp) * t);
        worst = std::max(worst, std::fabs(r.state().expectation("XI") - x0));
      }
    }
    s.check("ising reservoir: J = 0 readings and coherence equal their closed forms", worst, 1e-12);
  }

  // A run with dissipation leaves a state.
  {
    IsingReservoirParameters p;
    p.qubits = 4, p.virtual_nodes = 5, p.relaxation = 0.05, p.dephasing = 0.02;
    IsingReservoir r(p);
    for (double u : uniform_inputs(50, 0, 1, 2)) r.step(u);
    const auto rho = r.state().state();
    double herm = 0;
    for (std::size_t i = 0; i < rho.n; i++)
      for (std::size_t j = 0; j < rho.n; j++) herm = std::max(herm, std::abs(rho(i, j) - std::conj(rho(j, i))));
    const double lowest = pq::hermitian_eigen(rho).values.front();
    s.check("ising reservoir: trace stays 1 under dissipation", std::fabs(pq::trace(rho).real() - 1), 1e-12);
    s.check("ising reservoir: the state stays Hermitian and positive", std::max(herm, std::max(0.0, -lowest)), 1e-12);
  }

  // Contraction under the same inputs.
  {
    IsingReservoirParameters p;
    p.qubits = 4, p.virtual_nodes = 5;
    IsingReservoir a(p), b(p);
    calx::random::Stream rng(7, 0x52414Eu, 0, 0);
    b.set_state(pq::StateRegister::random(4, rng).density());
    double previous = pq::trace_distance(a.state().state(), b.state().state()), worst_rise = 0;
    const double first = previous;
    for (double u : uniform_inputs(300, 0, 1, 3)) {
      a.step(u), b.step(u);
      const double d = pq::trace_distance(a.state().state(), b.state().state());
      worst_rise = std::max(worst_rise, d - previous);
      previous = d;
    }
    s.check("ising reservoir: trace distance between two copies never rises", std::max(0.0, worst_rise), 1e-12);
    std::printf("      (trace distance %.3g at the start, %.3g after 300 inputs)\n", first, previous);
  }

  // Memory capacity.
  const std::size_t T = 1200, max_delay = 20;
  const tyche::learning::Split split{100, 800};
  const double test_rows = static_cast<double>(T - split.train_end);
  {
    IsingReservoirParameters p;
    p.qubits = 3, p.coupling = 0, p.field = 0.5, p.virtual_nodes = 4;
    IsingReservoir r(p);
    const auto u = uniform_inputs(T, 0, 1, 4);
    const auto rec = r.run(u, 0.5);
    const auto mc = tyche::learning::memory_capacity(rec.signals, u, split, max_delay, 1e-8, 0);
    double tail = mc.total - mc.by_delay[0];
    s.check("ising reservoir: J = 0 remembers the present input exactly (1 − MC₀)", 1 - mc.by_delay[0], 1e-6);
    s.check("ising reservoir: J = 0 remembers no past input (Σ_{k≥1} MC_k)", tail, 3.0 * max_delay / test_rows);
  }
  {
    IsingReservoirParameters p;
    p.qubits = 4, p.virtual_nodes = 5;
    IsingReservoir r(p);
    const auto u = uniform_inputs(T, 0, 1, 5);
    const auto rec = r.run(u, 0.5);
    const auto mc = tyche::learning::memory_capacity(rec.signals, u, split, max_delay, 1e-8, 0);
    const double signals = static_cast<double>(r.signal_count());
    s.check("ising reservoir: memory capacity within N·V and its bias", std::max(0.0, mc.total - signals),
            signals * (max_delay + 1) / test_rows);
    std::printf("      (N·V = %g signals, memory capacity %.3f)\n", signals, mc.total);
  }

  // Shot noise.
  {
    IsingReservoirParameters p;
    p.qubits = 3, p.virtual_nodes = 3;
    IsingReservoir r(p);
    for (double u : {0.3, 0.9, 0.1}) r.step(u);
    const auto reg = r.state();
    const std::vector<double> prob = reg.probabilities();
    const std::size_t S = 200, draws = 5000;
    calx::random::Stream rng(11, 0x53484Fu, 0, 0);
    std::vector<double> sum(3, 0.0), sum2(3, 0.0);
    for (std::size_t k = 0; k < draws; k++) {
      const auto z = IsingReservoir::sampled_z(prob, 3, S, rng);
      for (std::size_t i = 0; i < 3; i++) sum[i] += z[i], sum2[i] += z[i] * z[i];
    }
    double worst_mean = 0, worst_var = 0;
    for (std::size_t i = 0; i < 3; i++) {
      const double z = reg.z(i), var = (1 - z * z) / static_cast<double>(S);
      const double mean = sum[i] / draws, sample_var = sum2[i] / draws - mean * mean;
      worst_mean = std::max(worst_mean, std::fabs(mean - z) / std::sqrt(var / draws));
      worst_var = std::max(worst_var, std::fabs(sample_var - var) / (var * std::sqrt(2.0 / (draws - 1))));
    }
    s.check("ising reservoir: shot-noise estimate unbiased (standard errors)", worst_mean, 5);
    s.check("ising reservoir: shot-noise variance (1 − ⟨Z⟩²)/S (standard errors)", worst_var, 5);
  }

  // The measurement budget.
  {
    IsingReservoirParameters p;
    p.qubits = 2, p.virtual_nodes = 6, p.interval = 0.8, p.shots = 50;
    const IsingReservoir r(p);
    const std::size_t Tb = 37, V = 6, S = 50, w = 5;
    const double tau = 0.8;
    const auto full = r.measurement_budget(Tb, Tb), window = r.measurement_budget(Tb, w);
    const bool counts = full.runs == S * V * Tb && full.injections == S * V * Tb * (Tb + 1) / 2 &&
                        window.injections == S * V * (w * (w + 1) / 2 + (Tb - w) * (w + 1)) && full.readings == Tb * V;
    const double time = S * (V * tau * Tb * (Tb - 1) / 2.0 + Tb * tau * (V + 1) / 2.0);
    s.require("ising reservoir: runs and injections equal their closed forms", counts);
    s.check("ising reservoir: device time replaying the history (relative)", calx::verification::relative(full.device_time, time), 1e-12);
    p.ensemble_readout = true;
    const auto ens = IsingReservoir(p).measurement_budget(Tb, Tb);
    s.require("ising reservoir: an ensemble reads in one run", ens.runs == 1 && ens.injections == Tb);
  }

  // The linear twin.
  {
    double worst = 0;
    for (double g : {0.0, 0.05}) {
      IsingReservoirParameters p;
      p.qubits = 4, p.virtual_nodes = 5, p.relaxation = g, p.dephasing = g;
      IsingReservoir r(p);
      const std::vector<double> constant(40, 0.5);
      const auto rec = r.run(constant, 0.5);
      worst = std::max(worst, max_abs_difference(rec.signals, rec.linear_twin));
    }
    s.check("ising reservoir: the linear twin equals the reservoir at constant input", worst, 1e-10);
    IsingReservoirParameters p;
    p.qubits = 4, p.virtual_nodes = 5, p.relaxation = 0.05, p.dephasing = 0.05;
    IsingReservoir r(p);
    const auto cycle = r.operating_cycle(0.5);
    const auto xi = uniform_inputs(20, -1, 1, 6);
    double err[2];
    for (int k = 0; k < 2; k++) {
      const double eps = 0.01 / (1 << k);
      std::vector<double> u(xi.size());
      for (std::size_t t = 0; t < u.size(); t++) u[t] = 0.5 + eps * xi[t];
      r.set_state(cycle.before_injection);
      const auto rk = r.run(u, 0.5);
      err[k] = max_abs_difference(rk.signals, rk.linear_twin);
    }
    s.check("ising reservoir: the twin's error is second order (ratio − 4)", err[0] / err[1] - 4, 0.1);
    std::printf("      (cycle settled in %zu inputs to %.2g; twin errors %.3g, %.3g)\n", cycle.inputs, cycle.residual, err[0], err[1]);
  }

  // The description.
  {
    const auto sc = marks(Platform::superconducting).critical();
    const auto na = marks(Platform::neutral_atoms).critical();
    const auto has = [](const std::vector<std::string>& v, const char* m) { return std::find(v.begin(), v.end(), m) != v.end(); };
    IsingReservoirParameters p;
    p.platform = Platform::superconducting;
    const auto d = IsingReservoir(p).describe();
    s.require("ising reservoir: superconducting marks helium, niobium, aluminium, silicon metal and copper as critical",
              has(sc, "helium") && has(sc, "niobium") && has(sc, "aluminium") && has(sc, "silicon metal") && has(sc, "copper") &&
                  d.outputs.size() == p.qubits * p.virtual_nodes && d.materials.operating_temperature == 0.015);
    s.require("ising reservoir: neutral atoms mark gallium, not rubidium", has(na, "gallium") && !has(na, "rubidium"));
  }

  // Findings: NARMA against the matched baselines, and memory, exact, with shot noise and with dissipation, on an
  // input sequence other than the one the default interval was chosen on.
  {
    const std::size_t Tf = 700;
    const tyche::learning::Split sf{100, 450};
    const auto u_narma = uniform_inputs(Tf, 0, 0.5, 9);
    std::vector<double> u(Tf);
    for (std::size_t t = 0; t < Tf; t++) u[t] = 2 * u_narma[t];
    const auto n2 = tyche::learning::narma(u_narma, 2), n5 = tyche::learning::narma(u_narma, 5);
    struct Case {
      const char* name;
      std::size_t qubits, nodes, shots;
      double interval, gamma;
    };
    calx::linalg::Rectangular twin;  // the exact reservoir's twin serves its noisy copy (the twin has no noise)
    for (const Case& c : {Case{"N = 5, V = 10, tau = 1", 5, 10, 0, 1.0, 0.0}, Case{"N = 5, V = 10, tau = 2", 5, 10, 0, 2.0, 0.0},
                          Case{"N = 5, V = 10, tau = 2, S = 1000", 5, 10, 1000, 2.0, 0.0}, Case{"N = 4, V = 5, tau = 2", 4, 5, 0, 2.0, 0.0},
                          Case{"N = 4, V = 5, tau = 2, gamma = 0.05", 4, 5, 0, 2.0, 0.05}}) {
      IsingReservoirParameters p;
      p.qubits = c.qubits, p.virtual_nodes = c.nodes, p.shots = c.shots, p.interval = c.interval;
      p.relaxation = c.gamma, p.dephasing = c.gamma, p.steps_per_node = 1;
      IsingReservoir r(p);
      auto rec = r.run(u, 0.5, c.shots == 0);
      if (c.shots == 0) twin = rec.linear_twin;
      else rec.linear_twin = twin;
      const auto c2 = tyche::learning::compare(rec.signals, rec.linear_twin, u_narma, n2.y, sf, 10, 1e-8);
      const auto c5 = tyche::learning::compare(rec.signals, rec.linear_twin, u_narma, n5.y, sf, 10, 1e-8);
      const auto mc = tyche::learning::memory_capacity(rec.signals, u, sf, max_delay, 1e-8, 0);
      const auto mt = tyche::learning::memory_capacity(rec.linear_twin, u, sf, max_delay, 1e-8, 0);
      std::printf("finding  %-36s NARMA-2 %.3f (twin %.3f, delay %.3f, gain %.2f)  NARMA-5 %.3f (twin %.3f, delay %.3f, gain %.2f)  MC %.2f (twin %.2f)\n",
                  c.name, c2.system, c2.linear_twin, c2.delay_line, c2.gain(), c5.system, c5.linear_twin, c5.delay_line, c5.gain(), mc.total, mt.total);
      if (c.shots > 0) {
        const auto b = r.measurement_budget(Tf, 20);
        std::printf("finding  its readings by repetition, a window of 20: %zu runs, %zu injections, %.3g tau of device time\n", b.runs, b.injections,
                    b.device_time / c.interval);
      }
    }
  }
  std::printf("      (%.1f s)\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
  return s.done();
}
