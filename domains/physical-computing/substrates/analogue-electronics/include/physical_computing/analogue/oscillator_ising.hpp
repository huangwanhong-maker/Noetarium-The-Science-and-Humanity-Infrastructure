// An oscillator Ising machine: coupled electronic oscillators whose phases, locked by a second-harmonic injection,
// read as Ising spins (substrates/analogue-electronics/README.md, simulator 2; the monograph's ch. 37).
//
// The model is the phase model of Wang and Roychowdhury (2019, UCNC, LNCS 11493, 232; from memory, to be checked),
// carried by physis::dynamics::PhaseNetwork:
//   θ_i' = Δω_i − K Σ_j J_ij sin(θ_i − θ_j) − K h_i sin θ_i − K_s(t) sin 2θ_i + √(2D) ξ_i,
// the bias h coupled at K_h = K (a reference oscillator held at phase 0), Δω_i each oscillator's detuning, D the phase
// diffusion. With Δω = 0 it descends E(θ) = −(K/2) Σ J_ij cos(θ_i − θ_j) − K Σ h_i cos θ_i − (K_s/2) Σ cos 2θ_i, equal to
// K H(s) − N K_s/2 at the vertices θ ∈ {0, π}^N (phase_oscillators.hpp).
//
// The protocol (the monograph's Protocol of ch. 37, stage 4): random phases; K_s = 0 for a hold time (the rank-2
// relaxation, Burer and Monteiro 2003); K_s ramped linearly to a final value, by default 1.5 K D_max; held there to
// settle; the phases read by the sign of cos θ_i. A constant injection above K D_max from the start freezes every
// vertex into a local minimum (Gershgorin's theorem); the ramp is what lets the coupling order the phases first.
//
// What this header adds to the foundation:
// - the machine as a backend, with detunings drawn once (a frequency spread, the non-ideality of ch. 37's theorem on
//   locking) and phase noise;
// - thresholds at a vertex: the Gershgorin ceiling K D_max, the exact threshold above which a vertex is a local
//   minimum (−λ_min of the Hessian at K_s = 0, halved), and the monograph's one-flip bound (K/2) max_i(−s_i I_i);
// - the Adler margin of ch. 37's theorem, |Δω_i| < (K_s − K d_i) sin 2δ_max, under which the box of half-width δ_max
//   about a vertex is positively invariant (each face's normal velocity is at most |Δω_i| + K d_i sin 2δ_max −
//   K_s sin 2δ_max, since |sin(θ_i − θ_j)| ≤ sin 2δ_max and |sin θ_i| ≤ sin δ_max there);
// - the locked shift H⁻¹Δω: E is even about a vertex (cos(θ_i − θ_j), cos θ_i and cos 2θ_i are even in the
//   displacement), so ∇E = Hδ + O(|δ|³) and the equilibrium is H⁻¹Δω + O(|Δω|³);
// - QUBO compiled with one reference oscillator (ch. 37's theorem on QUBO): J̃_ij = J_ij, J̃_i0 = h_i, decoded by
//   x_i = (1 + s_i s_0)/2, which is invariant under the global flip of the phases;
// - the coupling graph's sign cochain and cycle parities (ch. 37's "coupled-phase grammar"): the parity of the
//   unsatisfied edges round a cycle does not depend on the state, and an assignment satisfying every edge exists iff
//   every cycle has an even number of antiferromagnetic edges (found here by a spanning forest);
// - the q = 3 Potts machine (third-harmonic injection, first-harmonic coupling);
// - the time to solution with 99% confidence and its energy, after ch. 37's equations for TTS₉₉ and ETS₉₉, as a
//   wall-plug account (computer/wallplug.hpp).
//
// Limits: the averaged phase model (amplitudes slaved, weak coupling and injection); first-harmonic couplings; white
// phase noise only; detunings static. The power figures of the energy account are declared, not modelled.
// Checks: tests/check_oscillator_ising.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/random/stream.hpp>
#include <physis/dynamics/flows.hpp>
#include <physis/dynamics/phase_oscillators.hpp>
#include <physis/statistical_mechanics/ising.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::analogue {

using physis::statistical_mechanics::IsingModel;
using physis::statistical_mechanics::Spins;

struct OimOptions {
  double coupling = 1;            // K, rad/s; the model's time is read in units of 1/K
  double injection_factor = 1.5;  // the final K_s in units of K D_max (the monograph's protocol: 1.5)
  double hold_time = 0;           // s at K_s = 0 before the ramp
  double ramp_time = 30;          // s of the linear ramp 0 → K_s; 0 for a constant injection from the start
  double settle_time = 10;        // s at the final K_s
  double detuning_spread = 0;     // standard deviation of Δω_i, rad/s, drawn once per seed
  double diffusion = 0;           // D, rad²/s
  double step = 0;                // s; Runge–Kutta without noise, Euler–Maruyama with; 0 for 2/λ_max (below)
  double oscillator_power = 1e-5; // W per oscillator, declared: the lower end of ch. 37's 10–100 mW per 1,000 oscillators
  std::uint64_t seed = 1;
};

struct OimRun {
  Spins spins;
  double energy = 0;            // H(s)
  double distance_to_lock = 0;  // the largest |θ_i − nearest of {0, π}| at the end, rad
};

class OscillatorIsingMachine final : public runtime::Backend {
 public:
  OscillatorIsingMachine(IsingModel model, OimOptions options = {}) : m_(std::move(model)), o_(options) {
    m_.validate();
    if (!(o_.coupling > 0) || o_.step < 0 || o_.hold_time < 0 || o_.ramp_time < 0 || o_.settle_time < 0 || o_.diffusion < 0 || o_.detuning_spread < 0)
      throw std::invalid_argument("physical_computing::analogue::OscillatorIsingMachine: K > 0, a non-negative step, times, spread and noise");
    reset(o_.seed);
  }

  std::size_t size() const { return m_.size(); }
  const IsingModel& model() const { return m_; }
  double final_injection() const { return o_.injection_factor * o_.coupling * m_.max_weighted_degree(); }
  const std::vector<double>& detunings() const { return detuning_; }
  // The network at the protocol's ramp (t measured from the ramp's start).
  physis::dynamics::PhaseNetwork network() const {
    physis::dynamics::PhaseNetwork net;
    net.couplings = m_.J, net.coupling = o_.coupling, net.bias = m_.h, net.bias_coupling = o_.coupling, net.harmonic = 2;
    net.injection = final_injection(), net.injection_start = 0, net.ramp_time = o_.ramp_time;
    if (o_.detuning_spread > 0) net.detuning = detuning_;
    return net;
  }
  double run_time() const { return o_.hold_time + o_.ramp_time + o_.settle_time; }
  // The integration step: the declared one, or 2/λ_max with λ_max = 2 K_s + 2 K D_max ≥ the Hessian's largest
  // eigenvalue at any phases (Gershgorin), inside the real stability intervals of Runge–Kutta (2.78) and of Euler (2).
  double step() const {
    if (o_.step > 0) return o_.step;
    return 2 / (2 * final_injection() + 2 * o_.coupling * std::max(m_.max_weighted_degree(), 1e-300));
  }

  // One anneal from uniformly random phases.
  OimRun anneal() {
    physis::dynamics::State th(size());
    for (double& x : th) x = rng_.uniform(0, 2 * std::numbers::pi);
    return anneal_from(std::move(th));
  }
  OimRun anneal_from(physis::dynamics::State th) {
    auto net = network();
    if (o_.hold_time > 0) {
      auto hold = net;
      hold.injection = 0, hold.ramp_time = 0;
      evolve(hold, 0, o_.hold_time, th);
    }
    evolve(net, 0, o_.ramp_time + o_.settle_time, th);
    theta_ = th;
    t_ += run_time();
    OimRun r;
    r.spins = physis::dynamics::binarise(th);
    r.energy = m_.energy(r.spins);
    r.distance_to_lock = physis::dynamics::distance_to_lock(th, 2);
    return r;
  }
  std::vector<OimRun> anneals(std::size_t count) {
    std::vector<OimRun> out;
    out.reserve(count);
    for (std::size_t k = 0; k < count; k++) out.push_back(anneal());
    return out;
  }
  const physis::dynamics::State& phases() const { return theta_; }
  double power() const { return o_.oscillator_power * static_cast<double>(size()); }

  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "analogue-electronics", d.substrate = "oscillator Ising machine";
    d.accepts = {tasks::Kind::energy};
    for (std::size_t i = 0; i < size(); i++) d.inputs.push_back({"phase drive of oscillator " + std::to_string(i), "rad/s"});
    for (std::size_t i = 0; i < size(); i++) d.outputs.push_back({"spin " + std::to_string(i), "±1"});
    d.time_scale = 1 / o_.coupling;
    d.power = power();
    d.materials.materials = {{"silicon metal", "CMOS ring or LC oscillators and couplers"}, {"copper", "interconnect"}};
    d.model = "phase model of coupled oscillators under second-harmonic injection (Wang and Roychowdhury 2019), with frequency spread and phase noise";
    d.limits = {"averaged phase model, amplitudes slaved", "first-harmonic couplings", "white phase noise", "static detunings"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed;
    rng_ = calx::random::Stream(seed, 0x6f696du, 0, 0);
    calx::random::Stream parts(seed, 0x64657475u, 0, 0);
    detuning_.assign(size(), 0.0);
    for (double& w : detuning_) w = o_.detuning_spread * parts.normal();
    theta_.assign(size(), 0.0);
    t_ = 0;
  }
  // Inputs: a phase drive (rad/s) added to each oscillator's detuning, held for `duration` s at the final injection.
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != size()) throw std::invalid_argument("physical_computing::analogue::OscillatorIsingMachine::apply: one drive per oscillator");
    auto net = network();
    net.ramp_time = 0;
    net.detuning.assign(size(), 0.0);
    for (std::size_t i = 0; i < size(); i++) net.detuning[i] = (o_.detuning_spread > 0 ? detuning_[i] : 0.0) + inputs[i];
    evolve(net, 0, duration, theta_);
    t_ += duration;
  }
  std::vector<double> read() const override {
    const Spins s = physis::dynamics::binarise(theta_);
    return std::vector<double>(s.begin(), s.end());
  }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance p;
    p.kind = runtime::BackendKind::simulator;
    p.family = "analogue-electronics", p.substrate = "oscillator Ising machine", p.model = "Kuramoto-type phase model with SHIL ramp", p.version = "0.1 (ADR 0076)";
    p.seed = seed_;
    p.conditions = {{"K", o_.coupling}, {"K_s/(K D_max)", o_.injection_factor}, {"ramp", o_.ramp_time}, {"spread", o_.detuning_spread}, {"D", o_.diffusion}};
    return p;
  }

 private:
  void evolve(const physis::dynamics::PhaseNetwork& net, double t0, double span, physis::dynamics::State& th) {
    if (span <= 0) return;
    const std::size_t steps = static_cast<std::size_t>(std::ceil(span / step()));
    const double h = span / static_cast<double>(steps);
    double t = t0;
    for (std::size_t k = 0; k < steps; k++, t += h) {
      if (o_.diffusion > 0)
        physis::dynamics::noisy_step(net, t, th, h, o_.diffusion, rng_);
      else
        physis::dynamics::rk4_step(net, t, th, h);
    }
  }

  IsingModel m_;
  OimOptions o_;
  std::vector<double> detuning_;
  physis::dynamics::State theta_;
  calx::random::Stream rng_{1, 0x6f696du, 0, 0};
  std::uint64_t seed_ = 1;
  double t_ = 0;
};

// ---- thresholds at a vertex -----------------------------------------------------------------------------------------

// The network of an Ising model at K_h = K, m = 2 and a constant injection K_s.
inline physis::dynamics::PhaseNetwork ising_network(const IsingModel& m, double K, double Ks) {
  physis::dynamics::PhaseNetwork net;
  net.couplings = m.J, net.coupling = K, net.bias = m.h, net.bias_coupling = K, net.harmonic = 2, net.injection = Ks;
  return net;
}
// Gershgorin's ceiling: above K D_max every vertex is a strict local minimum.
inline double freezing_ceiling(const IsingModel& m, double K) { return K * m.max_weighted_degree(); }
// The injection above which the vertex s is a strict local minimum: H(s) = H₀(s) + 2 K_s I, so −λ_min(H₀(s))/2.
inline double vertex_threshold(const IsingModel& m, const Spins& s, double K) {
  const auto H0 = physis::dynamics::vertex_hessian(ising_network(m, K, 0.0), s);
  return std::max(0.0, -calx::linalg::symmetric_eigen(H0).values.front() / 2);
}
// The largest vertex threshold over all 2^N vertices: the exact freezing threshold (N ≤ 20).
inline double exact_freezing_threshold(const IsingModel& m, double K) {
  if (m.size() == 0 || m.size() > 20) throw std::invalid_argument("physical_computing::analogue::exact_freezing_threshold: between 1 and 20 spins");
  double worst = 0;
  for (std::uint64_t k = 0; k < (std::uint64_t{1} << m.size()); k++) worst = std::max(worst, vertex_threshold(m, physis::statistical_mechanics::spins_of(k, m.size()), K));
  return worst;
}
// The monograph's one-flip bound (ch. 37, Proposition on SHIL ramping, part 3): a vertex with s_i I_i < 0 for some i is
// unstable whenever K_s < (K/2) max_i(−s_i I_i), I_i = Σ_j J_ij s_j + h_i (a negative diagonal entry of the Hessian).
inline double one_flip_bound(const IsingModel& m, const Spins& s, double K) {
  double worst = 0;
  for (std::size_t i = 0; i < m.size(); i++) worst = std::max(worst, -s[i] * m.local_field(s, i));
  return K * worst / 2;
}
inline bool is_one_flip_minimum(const IsingModel& m, const Spins& s) {
  for (std::size_t i = 0; i < m.size(); i++)
    if (s[i] * m.local_field(s, i) < 0) return false;
  return true;
}

// ---- detuning: the Adler margin and the locked shift --------------------------------------------------------------

// d_i = Σ_j |J_ij| + |h_i|.
inline double weighted_degree(const IsingModel& m, std::size_t i) {
  double d = std::fabs(m.h[i]);
  for (std::size_t j = 0; j < m.size(); j++) d += std::fabs(m.J(i, j));
  return d;
}
// The detuning below which the box of half-width δ_max (< π/4) about any vertex is positively invariant.
inline double adler_margin(const IsingModel& m, std::size_t i, double K, double Ks, double delta_max) {
  return (Ks - K * weighted_degree(m, i)) * std::sin(2 * delta_max);
}
// The first-order locked shift δθ = H(s)⁻¹ Δω at the vertex s.
inline std::vector<double> linear_shift(const physis::dynamics::PhaseNetwork& net, const Spins& s, const std::vector<double>& detuning) {
  const std::size_t n = s.size();
  calx::linalg::Matrix rhs(n);
  for (std::size_t i = 0; i < n; i++) rhs(i, 0) = detuning[i];
  const auto x = calx::linalg::solve(physis::dynamics::vertex_hessian(net, s), rhs);
  std::vector<double> out(n);
  for (std::size_t i = 0; i < n; i++) out[i] = x(i, 0);
  return out;
}

// ---- QUBO with a reference oscillator --------------------------------------------------------------------------------

struct ReferencedQubo {
  IsingModel model;  // N + 1 sites, site N the reference, no fields
  double offset = 0; // xᵀQx = H̃(s) + offset at s_N = +1 (and, by the flip symmetry, at s_N = −1 after decoding)
};
inline ReferencedQubo qubo_with_reference(const calx::linalg::Matrix& Q) {
  const auto base = physis::statistical_mechanics::from_qubo(Q);
  const std::size_t n = Q.n;
  ReferencedQubo out{IsingModel(n + 1), base.offset};
  for (std::size_t i = 0; i < n; i++) {
    for (std::size_t j = 0; j < n; j++) out.model.J(i, j) = base.model.J(i, j);
    out.model.J(i, n) = out.model.J(n, i) = base.model.h[i];
  }
  out.model.validate();
  return out;
}
// x_i = (1 + s_i s_ref)/2.
inline std::vector<int> decode_with_reference(const Spins& s) {
  const std::size_t n = s.size() - 1;
  std::vector<int> x(n);
  for (std::size_t i = 0; i < n; i++) x[i] = (1 + s[i] * s[n]) / 2;
  return x;
}

// ---- the coupling graph's sign cochain ---------------------------------------------------------------------------------

struct Edge {
  std::size_t i = 0, j = 0;
  double weight = 0;
};
inline std::vector<Edge> edges_of(const IsingModel& m) {
  std::vector<Edge> e;
  for (std::size_t i = 0; i < m.size(); i++)
    for (std::size_t j = i + 1; j < m.size(); j++)
      if (m.J(i, j) != 0) e.push_back({i, j, m.J(i, j)});
  return e;
}
// σ_J(e) = 1 on antiferromagnetic edges; u_e(s) = 1 where J_e s_i s_j < 0.
inline int sign_cochain(const Edge& e) { return e.weight < 0 ? 1 : 0; }
inline int unsatisfied(const Edge& e, const Spins& s) { return e.weight * s[e.i] * s[e.j] < 0 ? 1 : 0; }

// The fundamental cycles of a spanning forest: one per edge outside the forest, as indices into edges_of(m).
inline std::vector<std::vector<std::size_t>> fundamental_cycles(const IsingModel& m) {
  const auto E = edges_of(m);
  const std::size_t n = m.size();
  std::vector<long> parent(n, -1), parent_edge(n, -1), depth(n, -1);
  std::vector<bool> in_tree(E.size(), false);
  for (std::size_t root = 0; root < n; root++) {
    if (depth[root] >= 0) continue;
    depth[root] = 0;
    std::vector<std::size_t> queue{root};
    for (std::size_t q = 0; q < queue.size(); q++) {
      const std::size_t v = queue[q];
      for (std::size_t k = 0; k < E.size(); k++) {
        const std::size_t w = E[k].i == v ? E[k].j : (E[k].j == v ? E[k].i : n);
        if (w == n || depth[w] >= 0) continue;
        depth[w] = depth[v] + 1, parent[w] = static_cast<long>(v), parent_edge[w] = static_cast<long>(k), in_tree[k] = true;
        queue.push_back(w);
      }
    }
  }
  std::vector<std::vector<std::size_t>> cycles;
  for (std::size_t k = 0; k < E.size(); k++) {
    if (in_tree[k]) continue;
    std::vector<std::size_t> c{k};
    std::size_t a = E[k].i, b = E[k].j;
    while (a != b) {
      if (depth[a] < depth[b]) std::swap(a, b);
      c.push_back(static_cast<std::size_t>(parent_edge[a]));
      a = static_cast<std::size_t>(parent[a]);
    }
    cycles.push_back(std::move(c));
  }
  return cycles;
}
// An assignment satisfying every edge, if one exists ([σ_J] = 0): spins propagated along a spanning forest, then
// every edge tested.
inline std::optional<Spins> frustration_free_state(const IsingModel& m) {
  const auto E = edges_of(m);
  const std::size_t n = m.size();
  Spins s(n, 0);
  for (std::size_t root = 0; root < n; root++) {
    if (s[root] != 0) continue;
    s[root] = 1;
    std::vector<std::size_t> queue{root};
    for (std::size_t q = 0; q < queue.size(); q++) {
      const std::size_t v = queue[q];
      for (const auto& e : E) {
        const std::size_t w = e.i == v ? e.j : (e.j == v ? e.i : n);
        if (w == n || s[w] != 0) continue;
        s[w] = e.weight > 0 ? s[v] : -s[v];
        queue.push_back(w);
      }
    }
  }
  for (const auto& e : E)
    if (unsatisfied(e, s)) return std::nullopt;
  return s;
}

// ---- the three-state Potts machine -------------------------------------------------------------------------------

// Third-harmonic injection and first-harmonic coupling: E = −(K/2) Σ J_ij cos(θ_i − θ_j) − (K_3/3) Σ cos 3θ_i.
inline physis::dynamics::PhaseNetwork potts_network(const calx::linalg::Matrix& J, double K, double K3) {
  physis::dynamics::PhaseNetwork net;
  net.couplings = J, net.coupling = K, net.harmonic = 3, net.injection = K3;
  return net;
}
inline physis::dynamics::State potts_phases(const std::vector<unsigned>& c) {
  physis::dynamics::State th(c.size());
  for (std::size_t i = 0; i < c.size(); i++) th[i] = 2 * std::numbers::pi * c[i] / 3;
  return th;
}
// H_Potts(c) = −Σ_{i<j} J_ij δ(c_i, c_j).
inline double potts_energy(const calx::linalg::Matrix& J, const std::vector<unsigned>& c) {
  double e = 0;
  for (std::size_t i = 0; i < J.n; i++)
    for (std::size_t j = i + 1; j < J.n; j++)
      if (c[i] == c[j]) e -= J(i, j);
  return e;
}

// ---- time and energy to solution ----------------------------------------------------------------------------------

// N₉₉ = ⌈ln(1 − 0.99) / ln(1 − p)⌉ independent anneals for 99% confidence (ch. 37, eq. for TTS₉₉); 1 at p = 1.
inline double runs_for_99(double p_success) {
  if (!(p_success > 0) || p_success > 1) throw std::invalid_argument("physical_computing::analogue::runs_for_99: a success probability in (0, 1]");
  if (p_success == 1) return 1;
  return std::ceil(std::log(0.01) / std::log1p(-p_success));
}

// The figures of ch. 37's ETS₉₉ equation, each declared with its source by the caller.
struct Ets99Figures {
  double oscillators = 0;        // N_hw
  double oscillator_power = 0;   // P_osc, W
  double injection_power = 0;    // P_SHIL, W
  double coupling_power = 0;     // P_xbar, W
  double pll_power = 0;          // P_PLL, W
  double readout_energy = 0;     // E_read per anneal, J
  double programming_energy = 0; // E_prog per instance, J
  double host_energy = 0;        // E_host per instance, J
  double conversion_loss = 0;    // the supply's loss as a fraction of the power it delivers (not in ch. 37's equation)
  std::string source;
};
// ETS₉₉ as a wall-plug account: oscillators and couplers at the core; the 2ω₀ injection at the drive; the PLL and the
// host at control; readout and programming at memory and I/O; the supply's loss at conversion where declared.
inline computer::WallPlugAccount ets99_account(const Ets99Figures& f, double run_time, double runs, double pue = 1.0) {
  using computer::Basis, computer::Boundary;
  computer::WallPlugAccount a(pue);
  const double tts = run_time * runs;
  a.add({"oscillators", Boundary::core, f.oscillators * f.oscillator_power * tts, Basis::declared, f.source});
  a.add({"coupling array", Boundary::core, f.coupling_power * tts, Basis::declared, f.source});
  a.add({"second-harmonic injection", Boundary::drive, f.injection_power * tts, Basis::declared, f.source});
  a.add({"carrier PLL", Boundary::control, f.pll_power * tts, Basis::declared, f.source});
  a.add({"host", Boundary::control, f.host_energy, Basis::declared, f.source});
  a.add({"phase readout", Boundary::memory_io, runs * f.readout_energy, Basis::declared, f.source});
  a.add({"weight programming", Boundary::memory_io, f.programming_energy, Basis::declared, f.source});
  if (f.conversion_loss > 0) {
    const double delivered = (f.oscillators * f.oscillator_power + f.coupling_power + f.injection_power + f.pll_power) * tts;
    a.add({"supply conversion", Boundary::conversion, f.conversion_loss * delivered, Basis::declared, f.source});
  }
  return a;
}

}  // namespace physical_computing::analogue
