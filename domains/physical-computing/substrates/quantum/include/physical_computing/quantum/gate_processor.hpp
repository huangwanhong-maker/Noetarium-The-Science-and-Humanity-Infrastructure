// A gate-model quantum processor with noise, a variational eigensolver on it, and measurement-based computing on a
// cluster state.
//
// Substrate. n qubits driven by one- and two-qubit gates (a superconducting processor by default; the platform
// enters only the materials' marks). A circuit is a list of gates on physis's registers (registers.hpp): ideal on
// a state vector, noisy on a density matrix.
//
// Noise, each switchable (zero by default):
// - local depolarising ρ ↦ (1 − p)ρ + p I/2 on a gate's qubit after every one-qubit gate (p₁) and on each of its two
//   qubits after every two-qubit gate (p₂); a Pauli component of weight w on the touched qubits shrinks by (1 − p)^w;
// - dephasing (a phase flip of probability q) on every qubit a gate touched, after it: X and Y components shrink by
//   1 − 2q;
// - readout error: each measured bit read flipped with probability f, independently; ⟨Z⟩ read shrinks by 1 − 2f.
// The channels are exact maps, applied in closed form on each qubit's 2 × 2 blocks (the same maps as the Kraus forms
// of registers.hpp); nothing is integrated in time, so there is no integrator error. This is the noise model of Theorem "Decoherence-induced expressivity contraction" in ch. 41 of *Emerging
// Computing for Climate Changes* (Huang 2026), whose claims the checks test (relative entropy to the maximally mixed
// state contracting by (1 − p)² a layer; the trace-distance bound √(2n ln 2)(1 − p)^L; its depth ceiling
// L_max = p⁻¹ ln(√(2n ln 2)/ε)).
//
// The variational eigensolver (Peruzzo et al. 2014, Nat. Commun. 5, 4213; the hardware-efficient form of Kandala et
// al. 2017, Nature 549, 242–246). A layered ansatz of R_y rotations on every qubit and a ladder of CNOTs, repeated L
// times and closed by a last layer of rotations, from |0…0⟩; the energy ⟨H⟩ is exact (no shots); its gradient by
// the parameter-shift rule ∂E/∂θ_k = [E(θ + (π/2)e_k) − E(θ − (π/2)e_k)]/2, exact for gates e^{−iθY/2} and, since
// the noise does not depend on θ, on the noisy processor as well (Mitarai et al. 2018, Phys. Rev. A 98, 032309;
// Schuld et al. 2019, Phys. Rev. A 99, 032331); minimised by calx's BFGS from several keyed starts, or on a noisy
// processor from the ideal optimum. The target is a
// transverse-field Ising chain, held to exact diagonalisation (physis's spin_models).
//
// Measurement-based computing (Raussendorf and Briegel 2001, Phys. Rev. Lett. 86, 5188–5191; the measurement
// calculus of Danos, Kashefi and Panangaden 2007, J. ACM 54, 8). A linear cluster state |C⟩ = Π CZ_{i,i+1} |+⟩^⊗n.
// Measuring a qubit in the basis |±_α⟩ = (|0⟩ ± e^{iα}|1⟩)/√2 with outcome s teleports its state ψ to its
// neighbour as X^s H P(−α) ψ, P(θ) = diag(1, e^{iθ}) (∝ R_z(θ)), each outcome with probability 1/2; two hops with
// the second angle adapted to (−1)^{s₁}β give X^{s₂} Z^{s₁} H P(−β) H P(−α) ψ.
//
// Limits. Up to 10 qubits noisy (density matrices of order 1024) and 24 ideal; no crosstalk, leakage, coherent
// errors, drift or non-Markovian noise; gates are instantaneous (no idling noise); energies are exact expectations,
// not estimates from shots. Checks: tests/check_gate_processor.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/optimisation/quasi_newton.hpp>
#include <calx/random/stream.hpp>
#include <physis/quantum/information.hpp>
#include <physis/quantum/spin_models.hpp>

#include <physical_computing/quantum/platform.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::quantum {

using physis::quantum::Complex;
using physis::quantum::DensityRegister;
using physis::quantum::Gate1;
using physis::quantum::Gate2;
using physis::quantum::Operator;
using physis::quantum::StateRegister;

struct GateNoise {
  double depolarising_one = 0;  // p₁ after each one-qubit gate
  double depolarising_two = 0;  // p₂ on each qubit after each two-qubit gate
  double dephasing = 0;         // q: phase-flip probability on each touched qubit after each gate
  double readout_flip = 0;      // f: a measured bit read flipped
};

struct Instruction {
  bool two_qubit = false;
  Gate1 one{};
  Gate2 two{};
  std::size_t a = 0, b = 0;
};

class Circuit {
 public:
  explicit Circuit(std::size_t qubits) : n_(qubits) {
    if (qubits == 0 || qubits > 24) throw std::invalid_argument("Circuit: 1 to 24 qubits");
  }
  Circuit& add(const Gate1& g, std::size_t q) {
    if (q >= n_) throw std::invalid_argument("Circuit::add: a qubit of the register");
    code_.push_back({false, g, {}, q, 0});
    return *this;
  }
  Circuit& add(const Gate2& g, std::size_t a, std::size_t b) {
    if (a >= n_ || b >= n_ || a == b) throw std::invalid_argument("Circuit::add: two different qubits of the register");
    code_.push_back({true, {}, g, a, b});
    return *this;
  }
  std::size_t qubits() const { return n_; }
  const std::vector<Instruction>& instructions() const { return code_; }
  std::size_t two_qubit_gates() const {
    std::size_t k = 0;
    for (const auto& i : code_) k += i.two_qubit ? 1 : 0;
    return k;
  }

 private:
  std::size_t n_;
  std::vector<Instruction> code_;
};

// A Haar-random one-qubit unitary, R_z(a) R_y(b) R_z(c) with cos b uniform in [−1, 1].
inline Gate1 random_unitary(calx::random::Stream& rng) {
  namespace g = physis::quantum::gates;
  const double a = rng.uniform(0, 2 * std::numbers::pi), c = rng.uniform(0, 2 * std::numbers::pi), b = std::acos(rng.uniform(-1, 1));
  return g::product(g::rz(a), g::product(g::ry(b), g::rz(c)));
}

class GateProcessor {
 public:
  explicit GateProcessor(GateNoise noise = {}, Platform platform = Platform::superconducting) : noise_(noise), platform_(platform) {
    for (double p : {noise.depolarising_one, noise.depolarising_two, noise.dephasing, noise.readout_flip})
      if (!(p >= 0 && p <= 1)) throw std::invalid_argument("GateProcessor: probabilities in [0, 1]");
  }
  const GateNoise& noise() const { return noise_; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription t;
    t.family = "quantum";
    t.substrate = "gate-model processor (" + name(platform_) + ")";
    t.accepts = {tasks::Kind::function, tasks::Kind::energy};
    t.inputs = {{"gate angles", "rad"}};
    t.outputs = {{"outcome probabilities", "1"}, {"expectation of a Pauli sum", "the Hamiltonian's unit"}};
    t.time_scale = 0;  // gates are instantaneous here
    t.power = 0;       // see cryogenics.hpp for the plant
    t.materials = marks(platform_);
    t.model = "circuits on density registers with local depolarising and dephasing after each gate and readout flips (physis registers)";
    t.limits = {"no crosstalk, leakage or coherent error", "no idling noise", "exact expectations, no shots"};
    return t;
  }

  // The ideal output state from |0…0⟩ (or a given state).
  StateRegister run_ideal(const Circuit& c) const { return run_ideal(c, StateRegister(c.qubits())); }
  StateRegister run_ideal(const Circuit& c, StateRegister s) const {
    for (const auto& i : c.instructions()) {
      if (i.two_qubit) s.apply(i.two, i.a, i.b);
      else s.apply(i.one, i.a);
    }
    return s;
  }
  // The noisy output state.
  DensityRegister run(const Circuit& c) const { return run(c, DensityRegister(c.qubits())); }
  DensityRegister run(const Circuit& c, DensityRegister r) const {
    for (const auto& i : c.instructions()) {
      if (i.two_qubit) {
        r.apply(i.two, i.a, i.b);
        for (std::size_t q : {i.a, i.b}) noisy(r, q, noise_.depolarising_two);
      } else {
        r.apply(i.one, i.a);
        noisy(r, i.a, noise_.depolarising_one);
      }
    }
    return r;
  }
  // The distribution of the bits read, readout flips included: each bit through [[1 − f, f], [f, 1 − f]].
  std::vector<double> read_distribution(const DensityRegister& r) const {
    std::vector<double> p = r.probabilities();
    const double f = noise_.readout_flip;
    if (f == 0) return p;
    const std::size_t n = r.qubits();
    for (std::size_t q = 0; q < n; q++) {
      const std::size_t b = std::size_t{1} << (n - 1 - q);
      for (std::size_t i = 0; i < p.size(); i++) {
        if (i & b) continue;
        const double p0 = p[i], p1 = p[i | b];
        p[i] = (1 - f) * p0 + f * p1, p[i | b] = f * p0 + (1 - f) * p1;
      }
    }
    return p;
  }

 private:
  // Depolarising p then dephasing q on qubit k, in closed form on its 2 × 2 blocks (the Kraus maps of registers.hpp
  // give the same): populations ρ₀₀, ρ₁₁ ↦ (1 − p/2)ρ₀₀ + (p/2)ρ₁₁ and its mirror; coherences ×(1 − p)(1 − 2q).
  void noisy(DensityRegister& r, std::size_t k, double p) const {
    const double q = noise_.dephasing;
    if (p == 0 && q == 0) return;
    Operator& m = r.state();
    const std::size_t d = m.n, b = std::size_t{1} << (r.qubits() - 1 - k);
    const double keep = 1 - p / 2, move = p / 2, coherence = (1 - p) * (1 - 2 * q);
    for (std::size_t i = 0; i < d; i++) {
      if (i & b) continue;
      for (std::size_t j = 0; j < d; j++) {
        if (j & b) continue;
        Complex& p00 = m.a[i * d + j];
        Complex& p11 = m.a[(i | b) * d + (j | b)];
        const Complex a0 = p00, a1 = p11;
        p00 = keep * a0 + move * a1, p11 = move * a0 + keep * a1;
        m.a[i * d + (j | b)] *= coherence;
        m.a[(i | b) * d + j] *= coherence;
      }
    }
  }
  GateNoise noise_;
  Platform platform_;
};

// ---- the claims of ch. 41 about depolarising noise ----

// D(ρ ‖ I/2ⁿ) = n ln 2 − S(ρ), in nats.
inline double relative_entropy_to_mixed(const DensityRegister& r) {
  return static_cast<double>(r.qubits()) * std::numbers::ln2 - physis::quantum::von_neumann_entropy(r.state());
}
// ‖ρ − I/2ⁿ‖₁ (the trace norm, twice the trace distance).
inline double trace_norm_to_mixed(const DensityRegister& r) {
  const Operator mixed = Complex(1.0 / static_cast<double>(r.dimension())) * Operator::identity(r.dimension());
  return 2 * physis::quantum::trace_distance(r.state(), mixed);
}
// The bound claimed: ‖ρ_L − I/2ⁿ‖₁ ≤ √(2n ln 2) (1 − p)^L.
inline double claimed_trace_bound(std::size_t n, double p, std::size_t layers) {
  return std::sqrt(2 * static_cast<double>(n) * std::numbers::ln2) * std::pow(1 - p, static_cast<double>(layers));
}
// The depth ceiling claimed: L_max = p⁻¹ ln(√(2n ln 2)/ε).
inline double claimed_depth_ceiling(std::size_t n, double p, double epsilon) {
  return std::log(std::sqrt(2 * static_cast<double>(n) * std::numbers::ln2) / epsilon) / p;
}

// ---- the variational eigensolver ----

// L layers of R_y on every qubit and a ladder of CNOTs (i, i + 1), closed by a layer of R_y: n(L + 1) angles.
struct Ansatz {
  std::size_t qubits = 4, layers = 3;
  std::size_t parameters() const { return qubits * (layers + 1); }
  Circuit circuit(std::span<const double> theta) const {
    if (theta.size() != parameters()) throw std::invalid_argument("Ansatz::circuit: n(L + 1) angles");
    Circuit c(qubits);
    std::size_t k = 0;
    for (std::size_t l = 0; l <= layers; l++) {
      for (std::size_t q = 0; q < qubits; q++) c.add(physis::quantum::gates::ry(theta[k++]), q);
      if (l < layers)
        for (std::size_t q = 0; q + 1 < qubits; q++) c.add(physis::quantum::gates::cnot(), q, q + 1);
    }
    return c;
  }
};

class VariationalEigensolver {
 public:
  VariationalEigensolver(physis::quantum::PauliSum h, Ansatz ansatz, GateProcessor processor, bool noisy)
      : h_(std::move(h)), ansatz_(ansatz), processor_(std::move(processor)), noisy_(noisy) {
    if (h_.n != ansatz_.qubits) throw std::invalid_argument("VariationalEigensolver: a Hamiltonian on the ansatz's qubits");
  }
  double energy(std::span<const double> theta) const {
    const Circuit c = ansatz_.circuit(theta);
    evaluations_++;
    if (noisy_) return physis::quantum::energy(h_, processor_.run(c));
    return physis::quantum::energy(h_, processor_.run_ideal(c).amplitudes());
  }
  std::vector<double> gradient(std::span<const double> theta) const {
    std::vector<double> x(theta.begin(), theta.end()), g(x.size());
    for (std::size_t k = 0; k < x.size(); k++) {
      x[k] += std::numbers::pi / 2;
      const double plus = energy(x);
      x[k] -= std::numbers::pi;
      const double minus = energy(x);
      x[k] += std::numbers::pi / 2;
      g[k] = (plus - minus) / 2;
    }
    return g;
  }
  struct Result {
    std::vector<double> parameters;
    double energy = 0;
    std::size_t starts = 0, evaluations = 0;
  };
  // The best of `starts` BFGS minimisations from angles drawn uniformly in [−π, π) by a keyed stream.
  Result minimise(std::size_t starts, std::uint64_t seed, double gradient_tolerance = 1e-9) const {
    calx::random::Stream rng(seed, 0x56514500u, 0, 0);
    Result best;
    best.energy = std::numeric_limits<double>::infinity();
    evaluations_ = 0;
    for (std::size_t s = 0; s < starts; s++) {
      std::vector<double> x0(ansatz_.parameters());
      for (auto& v : x0) v = rng.uniform(-std::numbers::pi, std::numbers::pi);
      const auto r = descend(std::move(x0), gradient_tolerance);
      if (r.value < best.energy) best.energy = r.value, best.parameters = r.x;
    }
    best.starts = starts, best.evaluations = evaluations_;
    return best;
  }
  // One BFGS minimisation from given angles (a warm start: the ideal optimum on a noisy processor).
  Result minimise_from(std::vector<double> x0, double gradient_tolerance = 1e-6) const {
    evaluations_ = 0;
    const auto r = descend(std::move(x0), gradient_tolerance);
    return {r.x, r.value, 1, evaluations_};
  }

 private:
  calx::optimisation::BfgsResult descend(std::vector<double> x0, double gradient_tolerance) const {
    calx::optimisation::BfgsOptions o;
    o.gradient_tolerance = gradient_tolerance;
    return calx::optimisation::bfgs([&](std::span<const double> x) { return energy(x); }, [&](std::span<const double> x) { return gradient(x); },
                                    std::move(x0), o);
  }
  physis::quantum::PauliSum h_;
  Ansatz ansatz_;
  GateProcessor processor_;
  bool noisy_;
  mutable std::size_t evaluations_ = 0;
};

// ---- measurement-based computing ----

// P(θ) = diag(1, e^{iθ}).
inline Gate1 phase_gate(double theta) { return physis::quantum::gates::phase(theta); }

// The linear cluster state on n qubits.
inline StateRegister cluster_state(std::size_t n) {
  StateRegister s(n);
  for (std::size_t q = 0; q < n; q++) s.apply(physis::quantum::gates::h(), q);
  for (std::size_t q = 0; q + 1 < n; q++) s.apply(physis::quantum::gates::cz(), q, q + 1);
  return s;
}

// Projects qubit q onto |±_α⟩ (outcome s: the sign (−1)^s), returning the branch's probability and leaving the
// state normalised (zero when the probability is). Measuring |±_α⟩ is applying P(−α), then H, then reading Z.
inline double project_on_angle(StateRegister& s, std::size_t q, double alpha, int outcome) {
  s.apply(phase_gate(-alpha), q);
  s.apply(physis::quantum::gates::h(), q);
  const std::size_t n = s.qubits(), b = std::size_t{1} << (n - 1 - q);
  double p = 0;
  auto& a = s.amplitudes();
  for (std::size_t i = 0; i < a.size(); i++) {
    if (((i & b) != 0) != (outcome == 1)) a[i] = 0;
    else p += std::norm(a[i]);
  }
  if (p > 0) s.normalise();
  return p;
}

// The state of the last qubit of a register whose other qubits are each in a definite basis state.
inline std::vector<Complex> last_qubit(const StateRegister& s) {
  const auto& a = s.amplitudes();
  std::size_t i0 = a.size();
  for (std::size_t i = 0; i < a.size(); i += 2)
    if (std::norm(a[i]) + std::norm(a[i + 1]) > 1e-24) {
      i0 = i;
      break;
    }
  if (i0 == a.size()) throw std::invalid_argument("last_qubit: an empty state");
  return {a[i0], a[i0 + 1]};
}

struct Teleported {
  double probability = 0;     // of the branch
  std::vector<Complex> output;  // the output qubit's state
};

// One hop: ψ on qubit 0, qubit 1 in |+⟩, CZ, qubit 0 measured at α with outcome s.
inline Teleported teleport(const std::vector<Complex>& psi, double alpha, int s) {
  StateRegister r = StateRegister::from({psi[0] * (1 / std::numbers::sqrt2), psi[0] * (1 / std::numbers::sqrt2), psi[1] * (1 / std::numbers::sqrt2),
                                         psi[1] * (1 / std::numbers::sqrt2)});
  r.apply(physis::quantum::gates::cz(), 0, 1);
  Teleported t;
  t.probability = project_on_angle(r, 0, alpha, s);
  t.output = last_qubit(r);
  return t;
}
// Two hops along a chain of three, the second angle adapted to the first outcome: (−1)^{s₁} β.
inline Teleported teleport_twice(const std::vector<Complex>& psi, double alpha, double beta, int s1, int s2) {
  std::vector<Complex> amp(8);
  for (std::size_t i = 0; i < 8; i++) amp[i] = psi[i >> 2] * 0.5;
  StateRegister r = StateRegister::from(amp);
  r.apply(physis::quantum::gates::cz(), 0, 1);
  r.apply(physis::quantum::gates::cz(), 1, 2);
  Teleported t;
  t.probability = project_on_angle(r, 0, alpha, s1);
  t.probability *= project_on_angle(r, 1, s1 ? -beta : beta, s2);
  t.output = last_qubit(r);
  return t;
}

}  // namespace physical_computing::quantum
