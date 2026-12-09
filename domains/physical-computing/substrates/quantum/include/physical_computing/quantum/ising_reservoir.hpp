// A quantum reservoir of a few spins with a transverse field, after Fujii and Nakajima (2017, "Harnessing
// disordered-ensemble quantum dynamics for machine learning", Phys. Rev. Applied 8, 024030).
//
// Substrate. N qubits (spins one half) with all-to-all random couplings and a uniform field,
//   H = Σ_{i<j} J_ij X_i X_j + h Σ_i Z_i   (ħ = 1; J_ij and h in rad/s),
// the couplings drawn once, uniformly in [−J_s/2, J_s/2], from a keyed stream. The platform that carries it (an
// NMR ensemble, as the paper proposes, superconducting qubits or Rydberg atoms) is declared and enters only the
// materials' marks and how readings are repeated; the dynamics is the same.
//
// Input. A scalar u_k ∈ [0, 1] every interval τ, written by replacing qubit 0 with
//   σ_u = |ψ_u⟩⟨ψ_u|,  |ψ_u⟩ = √(1 − u)|0⟩ + √u |1⟩,  ρ ↦ σ_u ⊗ tr_0 ρ,
// as in the paper. The state then evolves for τ, read at V equally spaced times (the paper's virtual nodes, a
// time multiplexing), so each input gives N·V signals ⟨Z_i⟩(k, v) at time kτ + vτ/V, v = 1 … V, column v·N + i
// counted from 0 (v − 1 written as v).
//
// Evolution. Without dissipation, exactly in the eigenbasis of H (physis's diagonalise): each node multiplies the
// state's entries by e^{−i(E_k − E_l)τ/V}, to rounding. With dissipation (amplitude damping at γ₁ towards |0⟩ and
// dephasing at γ_φ on every qubit), by physis's OpenSpinEvolution: Strang splitting of the local dissipators with
// the exact unitary, completely positive and trace preserving, its error O(δ²) over a fixed time with δ = τ/(V·s)
// for s steps a node (held to physis's exact GKSL propagator in check_spin_models). The paper's reservoir is
// closed; dissipation here is a switchable non-ideality.
//
// Readout and its noise. A reading is the expectation ⟨Z_i⟩. A device estimates it from S repetitions, each
// ending in a projective measurement of every qubit in Z: the counts of the 2ᴺ outcomes are multinomial with the
// state's diagonal, drawn from a keyed stream, and ⟨Z_i⟩ is estimated as the mean of ±1; its variance is
// (1 − ⟨Z_i⟩²)/S. S = 0 gives the exact expectation (the paper's idealisation). Noise never feeds back: the state
// that evolves on is the unmeasured one, which is what repeating the experiment gives.
//
// The cost of repetition. A projective measurement ends a run, so a single device reads one node of one input per
// run, and each run replays the inputs before it: measurement_budget() counts runs, injections and the device's
// time for T inputs, replaying the whole history or only a window of w inputs (enough once the echo-state
// property has washed out the start). An ensemble read weakly in one run (NMR, the paper's proposal) needs one
// run; its noise is then the ensemble's, for which S stands as an effective count the caller declares.
//
// The linear twin. The reservoir is linear in ρ, and nonlinear in u through σ_u (its coherence √(u(1 − u))) and
// through the product of σ_u with the state of the others. run() gives beside the signals those of the reservoir
// linearised in u about an operating point ū (its first-order Volterra term): the deviation δρ obeys
//   δρ⁺ = σ_ū ⊗ tr_0 δρ⁻ + (u − ū) σ'_ū ⊗ tr_0 ρ*⁻,
// evolved by the same linear map between inputs, ρ* the cycle the reservoir settles to under constant ū. It has
// as many signals as the reservoir, the same memory and no nonlinearity in u: the matched linear system that
// tyche::learning::compare() asks for, beside a tapped delay line.
//
// Limits. N ≤ 8 without dissipation (dense diagonalisation, matrices of order 256), N ≤ 6 with it (time). No
// noise in the couplings or the field, no readout error beyond shot noise, no crosstalk, no leakage; the field is
// on Z and the couplings on XX as in the paper. Defaults are declared here, not the paper's figures. Checks:
// tests/check_ising_reservoir.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/linalg/rectangular.hpp>
#include <calx/random/multinomial.hpp>
#include <calx/random/stream.hpp>
#include <physis/quantum/spin_models.hpp>

#include <physical_computing/quantum/platform.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::quantum {

using physis::quantum::Complex;
using physis::quantum::DensityRegister;
using physis::quantum::Operator;

struct IsingReservoirParameters {
  std::size_t qubits = 5;           // N
  double coupling = 1.0;            // J_s (rad/s): J_ij uniform in [−J_s/2, J_s/2]
  double field = 0.5;               // h (rad/s)
  double interval = 2.0;            // τ (s) between inputs: 2/J_s, the one cell of a 4 × 4 grid in (h, τ) beating both baselines on NARMA-2 and NARMA-5 (README §2.1)
  std::size_t virtual_nodes = 10;   // V
  double relaxation = 0;            // γ₁ (1/s)
  double dephasing = 0;             // γ_φ (1/s)
  std::size_t steps_per_node = 2;   // s: Strang steps a node when dissipating
  std::size_t shots = 0;            // S: repetitions a reading; 0: exact expectations
  bool ensemble_readout = false;    // read in one run (an ensemble), not by repetition
  Platform platform = Platform::nmr_ensemble;
  std::uint64_t seed = 1;           // keys the couplings
};

struct ReservoirRecord {
  calx::linalg::Rectangular signals;      // T × N·V, with shot noise when S > 0
  calx::linalg::Rectangular linear_twin;  // T × N·V, exact
  double operating_point = 0.5;           // ū
  double cycle_residual = 0;              // ‖ρ*⁻ change‖_F at the last settling step
};

struct OperatingCycle {
  Operator before_injection;    // ρ*⁻: the state just before an input under constant ū
  std::vector<double> readings; // its N·V readings
  double residual = 0;          // the Frobenius change of ρ*⁻ at the last settling step
  std::size_t inputs = 0;       // how many inputs it took
};

struct MeasurementBudget {
  std::size_t readings = 0;    // T·V time points the readout needs (each gives all N signals)
  std::size_t runs = 0;        // runs of the device, each ending in one projective measurement
  std::size_t injections = 0;  // inputs written over all runs
  double device_time = 0;      // s of evolution over all runs
};

class IsingReservoir final : public runtime::Backend {
 public:
  explicit IsingReservoir(IsingReservoirParameters p) : p_(std::move(p)) {
    if (p_.qubits < 2 || p_.qubits > 8) throw std::invalid_argument("IsingReservoir: 2 to 8 qubits");
    if (dissipative() && p_.qubits > 6) throw std::invalid_argument("IsingReservoir: at most 6 qubits with dissipation");
    if (!(p_.interval > 0) || p_.virtual_nodes == 0 || p_.steps_per_node == 0)
      throw std::invalid_argument("IsingReservoir: a positive interval, nodes and steps");
    if (!(p_.relaxation >= 0) || !(p_.dephasing >= 0)) throw std::invalid_argument("IsingReservoir: non-negative rates");
    const std::size_t n = p_.qubits;
    calx::random::Stream rng(p_.seed, 0x4A494A00u, 0, 0);
    J_.assign(n * n, 0.0);
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = i + 1; j < n; j++) J_[i * n + j] = J_[j * n + i] = rng.uniform(-p_.coupling / 2, p_.coupling / 2);
    H_ = physis::quantum::ising_with_couplings(n, J_, p_.field);
    const double delta = p_.interval / static_cast<double>(p_.virtual_nodes);
    if (dissipative()) {
      std::vector<physis::quantum::LocalRates> rates(n, {p_.relaxation, p_.dephasing});
      open_.emplace_back(H_, rates, delta / static_cast<double>(p_.steps_per_node));
    } else {
      const auto sp = physis::quantum::diagonalise(H_);
      const std::size_t d = sp.values.size();
      W_ = Operator(d);
      for (std::size_t k = 0; k < d; k++)
        for (std::size_t j = 0; j < d; j++) W_(j, k) = sp.vectors[k][j];
      Wd_ = physis::quantum::dagger(W_);
      phase_ = Operator(d);
      for (std::size_t k = 0; k < d; k++)
        for (std::size_t l = 0; l < d; l++) phase_(k, l) = std::polar(1.0, -(sp.values[k] - sp.values[l]) * delta);
      for (std::size_t i = 0; i < n; i++) Z_eigen_.push_back(Wd_ * physis::quantum::pauli_operator(z_string(i)) * W_);
    }
    reset(p_.seed);
  }

  const IsingReservoirParameters& parameters() const { return p_; }
  const std::vector<double>& couplings() const { return J_; }
  const physis::quantum::PauliSum& hamiltonian() const { return H_; }
  std::size_t signal_count() const { return p_.qubits * p_.virtual_nodes; }
  bool dissipative() const { return p_.relaxation > 0 || p_.dephasing > 0; }

  // The state in the computational basis, and its replacement (for checks and for starting from a cycle).
  DensityRegister state() const { return DensityRegister::from(to_computational(rho_)); }
  void set_state(const Operator& rho) {
    if (rho.n != (std::size_t{1} << p_.qubits)) throw std::invalid_argument("IsingReservoir::set_state: a state of the register's order");
    rho_ = from_computational(rho);
  }

  // ---- runtime::Backend ----
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription t;
    t.family = "quantum";
    t.substrate = "transverse-field Ising reservoir (" + name(p_.platform) + ")";
    t.accepts = {tasks::Kind::filter, tasks::Kind::learning};
    t.inputs = {{"u, written into qubit 0 as √(1−u)|0⟩ + √u|1⟩", "1"}};
    for (std::size_t v = 0; v < p_.virtual_nodes; v++)
      for (std::size_t i = 0; i < p_.qubits; i++)
        t.outputs.push_back({"⟨Z_" + std::to_string(i) + "⟩ at node " + std::to_string(v + 1), "1"});
    t.time_scale = p_.interval;
    t.power = 0;  // not known: a platform's power is a declaration of cryogenics.hpp or of the caller
    t.materials = marks(p_.platform);
    t.model = "H = Σ J_ij X_iX_j + hΣZ_i, input by replacing qubit 0, readout ⟨Z_i⟩ at V nodes (Fujii and Nakajima 2017, Phys. Rev. Applied 8, 024030)";
    t.limits = {"no noise in couplings or field", "readout error only as shot noise", "no crosstalk or leakage",
                "dissipation as local amplitude damping and dephasing only"};
    return t;
  }
  void reset(std::uint64_t seed) override {
    Operator zero(std::size_t{1} << p_.qubits);
    zero(0, 0) = 1;
    rho_ = from_computational(zero);
    rng_ = calx::random::Stream(seed, 0x53484F54u, 0, 0);
    noise_seed_ = seed;
    time_ = 0;
    last_.assign(signal_count(), 0.0);
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("IsingReservoir::apply: one input");
    if (std::fabs(duration - p_.interval) > 1e-12 * p_.interval) throw std::invalid_argument("IsingReservoir::apply: a duration of one interval τ");
    last_ = step(inputs[0]);
  }
  std::vector<double> read() const override { return last_; }
  double time() const override { return time_; }
  runtime::Provenance provenance() const override {
    auto pr = simulator_provenance("transverse-field Ising reservoir", "Fujii and Nakajima 2017", noise_seed_);
    pr.conditions = {{"qubits", static_cast<double>(p_.qubits)}, {"J_s (rad/s)", p_.coupling}, {"h (rad/s)", p_.field},
                     {"tau (s)", p_.interval}, {"shots", static_cast<double>(p_.shots)}, {"gamma_1 (1/s)", p_.relaxation},
                     {"gamma_phi (1/s)", p_.dephasing}};
    return pr;
  }

  // ---- the reservoir ----

  // The state written by an input.
  static Operator injected_state(double u) {
    if (!(u >= 0 && u <= 1)) throw std::invalid_argument("IsingReservoir: an input in [0, 1]");
    Operator s(2);
    s(0, 0) = 1 - u, s(1, 1) = u, s(0, 1) = s(1, 0) = std::sqrt(u * (1 - u));
    return s;
  }
  // dσ_u/du, at u strictly inside (0, 1).
  static Operator injected_derivative(double u) {
    if (!(u > 0 && u < 1)) throw std::invalid_argument("IsingReservoir: an operating point in (0, 1)");
    Operator s(2);
    s(0, 0) = -1, s(1, 1) = 1, s(0, 1) = s(1, 0) = (1 - 2 * u) / (2 * std::sqrt(u * (1 - u)));
    return s;
  }

  // One input: write it, evolve through the V nodes, read each. Shot noise as set.
  std::vector<double> step(double u) {
    inject(rho_, injected_state(u));
    std::vector<double> out(signal_count());
    for (std::size_t v = 0; v < p_.virtual_nodes; v++) {
      evolve_node(rho_);
      read_noisy(rho_, out, v);
    }
    time_ += p_.interval;
    return out;
  }

  // The cycle the reservoir settles to under constant ū, from |0…0⟩.
  // The last one computed is kept (it depends on nothing that changes after construction).
  OperatingCycle operating_cycle(double u_bar, double tolerance = 1e-12, std::size_t max_inputs = 5000) const {
    if (cached_ && cache_key_[0] == u_bar && cache_key_[1] == tolerance && cache_key_[2] == static_cast<double>(max_inputs)) return cache_;
    OperatingCycle c;
    Operator zero(std::size_t{1} << p_.qubits);
    zero(0, 0) = 1;
    Operator rho = from_computational(zero);
    const Operator sigma = injected_state(u_bar);
    c.readings.assign(signal_count(), 0.0);
    while (c.inputs < max_inputs) {
      const Operator before = rho;
      inject(rho, sigma);
      for (std::size_t v = 0; v < p_.virtual_nodes; v++) evolve_node(rho);
      c.inputs++;
      double change = 0;
      for (std::size_t k = 0; k < rho.a.size(); k++) change += std::norm(rho.a[k] - before.a[k]);
      c.residual = std::sqrt(change);
      if (c.residual < tolerance) break;
    }
    c.before_injection = to_computational(rho);
    inject(rho, sigma);  // one more pass, read
    for (std::size_t v = 0; v < p_.virtual_nodes; v++) {
      evolve_node(rho);
      read_exact(rho, c.readings, v);
    }
    cache_ = c, cached_ = true, cache_key_[0] = u_bar, cache_key_[1] = tolerance, cache_key_[2] = static_cast<double>(max_inputs);
    return c;
  }

  // A whole sequence from the current state, with the linear twin about ū unless it is not wanted (its matrix is
  // then empty).
  ReservoirRecord run(std::span<const double> u, double operating_point = 0.5, bool with_twin = true) {
    if (!with_twin) {
      ReservoirRecord rec;
      rec.operating_point = operating_point;
      rec.signals = calx::linalg::Rectangular(u.size(), signal_count());
      for (std::size_t t = 0; t < u.size(); t++) {
        last_ = step(u[t]);
        for (std::size_t c = 0; c < signal_count(); c++) rec.signals(t, c) = last_[c];
      }
      return rec;
    }
    const OperatingCycle cyc = operating_cycle(operating_point);
    ReservoirRecord rec;
    rec.operating_point = operating_point;
    rec.cycle_residual = cyc.residual;
    rec.signals = calx::linalg::Rectangular(u.size(), signal_count());
    rec.linear_twin = calx::linalg::Rectangular(u.size(), signal_count());
    const Operator star_before = from_computational(cyc.before_injection);
    const Operator sigma_bar = injected_state(operating_point), dsigma = injected_derivative(operating_point);
    // The forcing of the twin: σ'_ū ⊗ tr_0 ρ*⁻, in the working basis.
    Operator forcing = star_before;
    inject(forcing, dsigma);
    Operator delta = rho_;
    for (std::size_t k = 0; k < delta.a.size(); k++) delta.a[k] -= star_before.a[k];
    std::vector<double> row(signal_count()), twin(signal_count());
    for (std::size_t t = 0; t < u.size(); t++) {
      row = step(u[t]);
      inject(delta, sigma_bar);
      for (std::size_t k = 0; k < delta.a.size(); k++) delta.a[k] += (u[t] - operating_point) * forcing.a[k];
      for (std::size_t v = 0; v < p_.virtual_nodes; v++) {
        evolve_node(delta);
        read_exact(delta, twin, v);
      }
      for (std::size_t c = 0; c < signal_count(); c++) {
        rec.signals(t, c) = row[c];
        rec.linear_twin(t, c) = cyc.readings[c] + twin[c];
      }
    }
    last_ = row;
    return rec;
  }

  // Runs, injections and device time to obtain the readings of T inputs. A window w ≥ T replays every input
  // from the first; a smaller window replays the w inputs before each (and the current one).
  MeasurementBudget measurement_budget(std::size_t inputs, std::size_t window) const {
    MeasurementBudget b;
    const std::size_t V = p_.virtual_nodes;
    b.readings = inputs * V;
    const double tau = p_.interval, node = tau / static_cast<double>(V);
    if (p_.ensemble_readout) {
      b.runs = 1, b.injections = inputs, b.device_time = static_cast<double>(inputs) * tau;
      return b;
    }
    const std::size_t S = p_.shots == 0 ? 1 : p_.shots;
    for (std::size_t t = 0; t < inputs; t++) {
      const std::size_t back = t < window ? t : window;  // inputs replayed before the current one
      for (std::size_t v = 1; v <= V; v++) {
        b.runs += S;
        b.injections += S * (back + 1);
        b.device_time += static_cast<double>(S) * (static_cast<double>(back) * tau + static_cast<double>(v) * node);
      }
    }
    return b;
  }

  // ⟨Z_i⟩ estimated from S projective measurements of every qubit, given the outcome probabilities.
  static std::vector<double> sampled_z(const std::vector<double>& probabilities, std::size_t qubits, std::size_t shots,
                                       calx::random::Stream& rng) {
    if (probabilities.size() != (std::size_t{1} << qubits) || shots == 0) throw std::invalid_argument("IsingReservoir::sampled_z: 2ᴺ probabilities and shots");
    const auto counts = calx::random::multinomial(rng, static_cast<std::int64_t>(shots), probabilities);
    std::vector<double> z(qubits, 0.0);
    for (std::size_t b = 0; b < counts.size(); b++) {
      if (counts[b] == 0) continue;
      for (std::size_t i = 0; i < qubits; i++) z[i] += static_cast<double>(counts[b]) * (((b >> (qubits - 1 - i)) & 1) ? -1.0 : 1.0);
    }
    for (auto& v : z) v /= static_cast<double>(shots);
    return z;
  }

 private:
  std::string z_string(std::size_t i) const {
    std::string s(p_.qubits, 'I');
    s[i] = 'Z';
    return s;
  }
  // The working basis is the eigenbasis of H when closed, the computational basis when dissipating.
  Operator to_computational(const Operator& m) const { return dissipative() ? m : physis::quantum::matrix_product(physis::quantum::matrix_product(W_, m), Wd_); }
  Operator from_computational(const Operator& m) const { return dissipative() ? m : physis::quantum::matrix_product(physis::quantum::matrix_product(Wd_, m), W_); }
  // The diagonal of a state in the computational basis: p_j = Re Σ_k W_jk (m W†)_kj.
  std::vector<double> computational_diagonal(const Operator& m) const {
    std::vector<double> p(m.n);
    if (dissipative()) {
      for (std::size_t j = 0; j < m.n; j++) p[j] = m(j, j).real();
    } else {
      const Operator B = physis::quantum::matrix_product(m, Wd_);
      for (std::size_t j = 0; j < m.n; j++) {
        double s = 0;
        for (std::size_t k = 0; k < m.n; k++) s += W_(j, k).real() * B(k, j).real() - W_(j, k).imag() * B(k, j).imag();
        p[j] = s;
      }
    }
    for (auto& v : p) v = std::max(0.0, v);
    return p;
  }

  // m ↦ σ ⊗ tr_0 m in the working basis: linear in m, so it serves states and perturbations alike.
  void inject(Operator& m, const Operator& sigma) const {
    DensityRegister r = DensityRegister::from(to_computational(m));
    r.replace(0, sigma);
    m = from_computational(r.state());
  }
  void evolve_node(Operator& m) const {
    if (dissipative()) {
      DensityRegister r = DensityRegister::from(m);
      open_.front().advance(r, p_.steps_per_node);
      m = std::move(r.state());
    } else {
      for (std::size_t k = 0; k < m.a.size(); k++) {
        const Complex a = m.a[k], b = phase_.a[k];
        m.a[k] = Complex(a.real() * b.real() - a.imag() * b.imag(), a.real() * b.imag() + a.imag() * b.real());
      }
    }
  }
  // The readings of a state into out[v·N + i]: estimated from S shots when S > 0, else exact.
  void read_noisy(const Operator& m, std::vector<double>& out, std::size_t v) {
    const std::size_t n = p_.qubits;
    if (p_.shots > 0) {
      const auto z = sampled_z(computational_diagonal(m), n, p_.shots, rng_);
      for (std::size_t i = 0; i < n; i++) out[v * n + i] = z[i];
      return;
    }
    read_exact(m, out, v);
  }
  // tr(Z_i m) into out[v·N + i]: linear in m (states and perturbations).
  void read_exact(const Operator& m, std::vector<double>& out, std::size_t v) const {
    for (std::size_t i = 0; i < p_.qubits; i++) out[v * p_.qubits + i] = z_of(m, i);
  }
  double z_of(const Operator& m, std::size_t i) const {
    if (dissipative()) {
      const std::size_t b = std::size_t{1} << (p_.qubits - 1 - i);
      double s = 0;
      for (std::size_t k = 0; k < m.n; k++) s += ((k & b) ? -1.0 : 1.0) * m(k, k).real();
      return s;
    }
    // Re tr(m Z) = Re Σ m_kl conj(Z_kl), Z Hermitian.
    const Operator& Z = Z_eigen_[i];
    double s = 0;
    for (std::size_t k = 0; k < m.a.size(); k++) s += m.a[k].real() * Z.a[k].real() + m.a[k].imag() * Z.a[k].imag();
    return s;
  }

  IsingReservoirParameters p_;
  std::vector<double> J_;
  physis::quantum::PauliSum H_;
  std::vector<physis::quantum::OpenSpinEvolution> open_;  // one, when dissipating
  Operator W_, Wd_, phase_;
  std::vector<Operator> Z_eigen_;
  Operator rho_;
  calx::random::Stream rng_{1, 0x53484F54u, 0, 0};
  std::uint64_t noise_seed_ = 1;
  double time_ = 0;
  std::vector<double> last_;
  mutable OperatingCycle cache_;
  mutable bool cached_ = false;
  mutable double cache_key_[3] = {0, 0, 0};
};

}  // namespace physical_computing::quantum
