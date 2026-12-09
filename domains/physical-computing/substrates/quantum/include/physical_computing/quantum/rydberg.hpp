// Neutral atoms excited to Rydberg states in optical tweezers: the analogue Rydberg Hamiltonian under a global
// drive, the blockade, adiabatic sweeps towards maximum independent sets of unit-disk graphs, the condition on the
// van der Waals tail under which the final Hamiltonian's ground states are those sets, and the apparatus's
// wall-plug power as ch. 42 of *Emerging Computing for Climate Changes* (Huang 2026) declares it.
//
// Substrate. N atoms held at fixed places r_i of a plane (tweezers), each a two-level system |0⟩ = |g⟩ and
// |1⟩ = |r⟩, driven together by one laser of Rabi frequency Ω(t) and detuning Δ(t) (Platform::neutral_atoms for the
// materials' marks).
//
// Model (ħ = 1: energies are angular frequencies, rad/s). H(t) = (Ω(t)/2) Σ X_i − Δ(t) Σ n_i + Σ_{i<j} C₆/r_ij⁶ n_i n_j,
// n = |1⟩⟨1| (Jaksch et al. 2000, Phys. Rev. Lett. 85, 2208–2211; Ebadi et al. 2021, Nature 595, 227–232, Eq. 1;
// physis's spin_models, rydberg()), every pair's van der Waals term kept, none cut off. Two atoms within the
// blockade radius R_b = (C₆/Ω)^{1/6} are not both excited, and the pair is driven between |00⟩ and the symmetric
// single excitation at √2 Ω. The default C₆ is that of ⁸⁷Rb in 70S_{1/2}, C₆/h = 862 690 MHz µm⁶ (as Ebadi et al.
// 2021 state it; written from memory, to be checked).
//
// State and parameters. Positions (m), C₆ (rad/s · m⁶); the backend's two inputs are Ω and Δ (rad/s), held for a
// duration (s); its outputs are the atoms' Rydberg populations ⟨n_i⟩. The state is a vector of 2^N amplitudes, or a
// density matrix of order 2^N when noise is switched on. Qubit i is atom i (physis's registers: atom 0 the slowest
// index of a basis state).
//
// Noise, each switchable (zero by default):
// - decay of |1⟩ at γ₁ (1/s), as amplitude damping to |0⟩: a Rydberg atom decays mostly to other states, which a
//   two-level model leaves out; a decayed atom reads as |0⟩, as it does in a fluorescence image of the ground state;
// - dephasing of each atom's coherence at γ_φ beyond γ₁/2 (laser phase noise, Doppler shifts);
// each applied as the exact channel in closed form on the atom's 2 × 2 blocks (the maps of registers.hpp's Kraus
// forms).
//
// Integrator. Each step of δ (a held input is cut into equal steps of at most `max_step`): the dissipators over
// δ/2; the diagonal part as phases e^{−iE(b)δ/2}, E(b) = −Δ|b| + W(b) with W(b) the interaction energy of the
// bitstring b; the drive e^{−iΩδX/2} = R_x(Ωδ) on every atom, exactly, since the drive terms commute; the phases
// again; the dissipators over δ/2. This is Strang splitting, as physis's OpenSpinEvolution does for a fixed H, here
// with Ω and Δ changing from step to step: its error is O(δ³) per step and O(δ²) over a fixed time, which check 1
// holds against exact diagonalisation (closed) and against the exact GKSL propagator (open). A sweep holds Ω and Δ
// at each step's midpoint, a second-order quadrature of its schedule.
//
// The final Hamiltonian's ground states (ch. 42, Theorem "Exact ground-state reduction of unit-disk MIS and
// lattice-gauge constraints to neutral-atom Rydberg arrays"). At Ω = 0, H is diagonal with E(b) = −Δ|b| + W(b). For
// the unit-disk graph of radius R_u on the atoms (an edge for every pair within R_u), R_edge its longest edge and
// ε_tail = max_i Σ_{j not adjacent to i} C₆/r_ij⁶, the theorem states that every ground state is a maximal
// independent set when ε_tail < Δ < C₆/R_edge⁶, and a maximum one when moreover ½ α(G) ε_tail < Δ, α(G) the
// independence number. mis_window() computes these quantities; ground_states() and independence_number() find the
// ground states and α(G) by brute force over the 2^N bitstrings (N ≤ 24). The checks hold the theorem on random
// unit-disk graphs, and its claims on the square and king's lattices to the lattice sum
// Σ_{(m,n)≠0} (m² + n²)^{−3} = 4 ζ(3) β(3).
//
// The adiabatic sweep. Ω(t) = Ω_max min(1, t/t_r, (T − t)/t_r) (constant when t_r = 0), Δ(t) linear from Δ₀ to Δ_f
// over [0, T], from |0…0⟩. Its success is the probability of reading a maximum independent set at the end, reported
// as it comes, with the probabilities of reading a valid and a maximal independent set beside it.
//
// Energy. TweezerPower is ch. 42's "cryogenics-free analog optical-tweezer wall-plug law", P(N) = P_base + N P_opt/η,
// with the text's declared ranges and worked values; sweep_account() writes a sweep of shots into the domain's
// seven-boundary account (computer/wallplug.hpp), leaving missing what the text does not declare.
//
// Limits. N ≤ 20 closed (vectors of 2^N), N ≤ 7 with noise (density matrices of order 128). Atoms are fixed (no
// thermal motion of positions, no loss but decay), each a two-level system (no intermediate state of a two-photon
// drive, no other Rydberg pair states), the drive global and uniform, readout perfect, no shots (probabilities are
// exact). Checks: tests/check_rydberg.cpp.
#pragma once

#include <algorithm>
#include <bit>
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

#include <physis/quantum/registers.hpp>
#include <physis/quantum/spin_models.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/quantum/platform.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::quantum {

using physis::quantum::Atom;
using physis::quantum::Complex;

// C₆ of ⁸⁷Rb 70S_{1/2}: h × 862 690 MHz µm⁶ (Ebadi et al. 2021; from memory, to be checked), in rad/s · m⁶.
inline constexpr double rubidium_70s_c6 = 2 * std::numbers::pi * 862690e6 * 1e-36;

struct RydbergParameters {
  std::vector<Atom> atoms;  // m
  double c6 = rubidium_70s_c6;
  double relaxation = 0;    // γ₁, 1/s
  double dephasing = 0;     // γ_φ, 1/s
  double max_step = 1e-9;   // s: the integrator's longest step
  std::uint64_t seed = 1;   // reported in the provenance (the model draws nothing)
};

// ---- unit-disk graphs, independent sets and the final Hamiltonian's ground states ----

// Bitstrings are register indices: atom i is the bit 2^{N−1−i}, registers.hpp's order (atom 0 the slowest).
inline std::size_t atom_bit(std::size_t n, std::size_t i) { return std::size_t{1} << (n - 1 - i); }

struct UnitDiskGraph {
  std::vector<Atom> atoms;
  double radius = 0;                   // m: an edge for every pair at most this far apart
  std::vector<std::size_t> neighbours; // for each atom, the bitstring of its neighbours
  std::size_t size() const { return atoms.size(); }
};

inline double distance(const Atom& a, const Atom& b) { return std::hypot(a.x - b.x, a.y - b.y); }

inline UnitDiskGraph unit_disk_graph(std::vector<Atom> atoms, double radius) {
  const std::size_t n = atoms.size();
  if (n == 0 || n > 62) throw std::invalid_argument("physical_computing::quantum::unit_disk_graph: 1 to 62 atoms");
  UnitDiskGraph g{std::move(atoms), radius, std::vector<std::size_t>(n, 0)};
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = 0; j < n; j++)
      if (i != j && distance(g.atoms[i], g.atoms[j]) <= radius) g.neighbours[i] |= atom_bit(n, j);
  return g;
}

inline bool independent(const UnitDiskGraph& g, std::size_t b) {
  const std::size_t n = g.size();
  for (std::size_t i = 0; i < n; i++)
    if ((b & atom_bit(n, i)) && (b & g.neighbours[i])) return false;
  return true;
}
// An independent set to which no atom can be added.
inline bool maximal(const UnitDiskGraph& g, std::size_t b) {
  if (!independent(g, b)) return false;
  const std::size_t n = g.size();
  for (std::size_t i = 0; i < n; i++)
    if (!(b & atom_bit(n, i)) && !(b & g.neighbours[i])) return false;
  return true;
}
inline std::size_t independence_number(const UnitDiskGraph& g) {
  const std::size_t n = g.size();
  if (n > 24) throw std::invalid_argument("physical_computing::quantum::independence_number: brute force up to 24 atoms");
  std::size_t best = 0;
  for (std::size_t b = 0; b < (std::size_t{1} << n); b++)
    if (static_cast<std::size_t>(std::popcount(b)) > best && independent(g, b)) best = std::popcount(b);
  return best;
}

// W(b) = Σ_{i<j occupied} C₆/r_ij⁶ for every bitstring, built by adding one atom at a time: O(N 2^N).
inline std::vector<double> interaction_energies(const std::vector<Atom>& atoms, double c6) {
  const std::size_t n = atoms.size();
  if (n > 24) throw std::invalid_argument("physical_computing::quantum::interaction_energies: up to 24 atoms");
  std::vector<double> V(n * n, 0.0);
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = i + 1; j < n; j++) V[i * n + j] = V[j * n + i] = physis::quantum::van_der_waals(atoms[i], atoms[j], c6);
  std::vector<double> W(std::size_t{1} << n, 0.0);
  for (std::size_t b = 1; b < W.size(); b++) {
    const std::size_t low = std::countr_zero(b);  // bit position; atom n − 1 − low
    const std::size_t i = n - 1 - low, rest = b & (b - 1);
    double add = 0;
    for (std::size_t j = 0; j < n; j++)
      if (rest & atom_bit(n, j)) add += V[i * n + j];
    W[b] = W[rest] + add;
  }
  return W;
}

// The bitstrings of least E(b) = −Δ|b| + W(b), equal within a relative 10⁻¹².
inline std::vector<std::size_t> ground_states(const std::vector<double>& W, double detuning) {
  double least = std::numeric_limits<double>::infinity(), scale = std::fabs(detuning);
  for (std::size_t b = 0; b < W.size(); b++) least = std::min(least, -detuning * std::popcount(b) + W[b]), scale = std::max(scale, W[b]);
  std::vector<std::size_t> out;
  const double tol = 1e-12 * (1 + scale) * std::bit_width(W.size());
  for (std::size_t b = 0; b < W.size(); b++)
    if (-detuning * std::popcount(b) + W[b] <= least + tol) out.push_back(b);
  return out;
}

// ε_tail = max_i Σ_{j not adjacent to i, j ≠ i} C₆/r_ij⁶ (ch. 42, eq. "vdw tail def"); O(N²), for any N.
inline double tail_energy(const std::vector<Atom>& atoms, double radius, double c6) {
  double worst = 0;
  for (std::size_t i = 0; i < atoms.size(); i++) {
    double sum = 0;
    for (std::size_t j = 0; j < atoms.size(); j++)
      if (j != i && distance(atoms[i], atoms[j]) > radius) sum += physis::quantum::van_der_waals(atoms[i], atoms[j], c6);
    worst = std::max(worst, sum);
  }
  return worst;
}

// The theorem's quantities for a graph.
struct MisWindow {
  double tail = 0;                // ε_tail, rad/s
  double edge = 0;                // C₆/R_edge⁶, rad/s (∞ for a graph with no edge)
  double longest_edge = 0;        // R_edge, m
  double shortest_non_edge = 0;   // R_non, m (∞ for a complete graph)
  std::size_t alpha = 0;          // α(G)
  bool window() const { return tail < edge; }
  // The theorem's conditions on the final detuning.
  bool maximal_guaranteed(double detuning) const { return tail < detuning && detuning < edge; }
  bool maximum_guaranteed(double detuning) const { return maximal_guaranteed(detuning) && 0.5 * alpha * tail < detuning; }
  // Whether some detuning satisfies both.
  bool maximum_window() const { return std::max(tail, 0.5 * alpha * tail) < edge; }
};

inline MisWindow mis_window(const UnitDiskGraph& g, double c6) {
  MisWindow w;
  w.tail = tail_energy(g.atoms, g.radius, c6);
  w.shortest_non_edge = std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < g.size(); i++)
    for (std::size_t j = i + 1; j < g.size(); j++) {
      const double r = distance(g.atoms[i], g.atoms[j]);
      if (r <= g.radius) w.longest_edge = std::max(w.longest_edge, r);
      else w.shortest_non_edge = std::min(w.shortest_non_edge, r);
    }
  w.edge = w.longest_edge > 0 ? c6 / std::pow(w.longest_edge, 6) : std::numeric_limits<double>::infinity();
  w.alpha = independence_number(g);
  return w;
}

// ---- the array ----

// An adiabatic sweep: Ω(t) = Ω_max min(1, t/t_r, (T − t)/t_r), Δ(t) = Δ₀ + (Δ_f − Δ₀) t/T.
struct Sweep {
  double rabi = 0;              // Ω_max, rad/s
  double detuning_start = 0;    // Δ₀, rad/s
  double detuning_end = 0;      // Δ_f, rad/s
  double duration = 0;          // T, s
  double ramp = 0;              // t_r, s (0: Ω constant)
  double rabi_at(double t) const {
    if (!(ramp > 0)) return rabi;
    return rabi * std::clamp(std::min(t / ramp, (duration - t) / ramp), 0.0, 1.0);
  }
  double detuning_at(double t) const { return detuning_start + (detuning_end - detuning_start) * t / duration; }
};

struct SweepOutcome {
  double maximum = 0;      // probability of reading a maximum independent set: the success
  double maximal = 0;      // of reading a maximal independent set
  double independent = 0;  // of reading any independent set (no blockade violated)
  double mean_size = 0;    // mean number of atoms read in |1⟩
  std::vector<double> probabilities;
};

class RydbergArray final : public runtime::Backend {
 public:
  explicit RydbergArray(RydbergParameters p) : p_(std::move(p)) {
    n_ = p_.atoms.size();
    if (n_ == 0 || n_ > 20) throw std::invalid_argument("physical_computing::quantum::RydbergArray: 1 to 20 atoms");
    if (noisy() && n_ > 7) throw std::invalid_argument("physical_computing::quantum::RydbergArray: up to 7 atoms with noise");
    if (!(p_.c6 > 0) || !(p_.max_step > 0) || p_.relaxation < 0 || p_.dephasing < 0)
      throw std::invalid_argument("physical_computing::quantum::RydbergArray: positive C6 and step, non-negative rates");
    W_ = interaction_energies(p_.atoms, p_.c6);
    reset(p_.seed);
  }

  runtime::TargetDescription describe() const override {
    runtime::TargetDescription t;
    t.family = "quantum";
    t.substrate = "Rydberg atom array (" + name(Platform::neutral_atoms) + ")";
    t.accepts = {tasks::Kind::energy, tasks::Kind::phenomenon};
    t.inputs = {{"Rabi frequency", "rad/s"}, {"detuning", "rad/s"}};
    for (std::size_t i = 0; i < n_; i++) t.outputs.push_back({"Rydberg population of atom " + std::to_string(i), "1"});
    double strongest = 0;
    for (std::size_t i = 0; i < n_; i++)
      for (std::size_t j = i + 1; j < n_; j++) strongest = std::max(strongest, physis::quantum::van_der_waals(p_.atoms[i], p_.atoms[j], p_.c6));
    t.time_scale = strongest > 0 ? 1 / strongest : 0;  // the strongest pair's interaction time
    t.power = TweezerPower{}.power(n_);                 // ch. 42's worked figures, declared there
    t.materials = marks(Platform::neutral_atoms);
    t.model = "analogue Rydberg Hamiltonian with every van der Waals pair, global drive, decay and dephasing (Ebadi et al. 2021, Eq. 1)";
    t.limits = {"two-level atoms, fixed positions", "global uniform drive", "perfect readout, exact probabilities"};
    return t;
  }

  void reset(std::uint64_t seed) override {
    p_.seed = seed, t_ = 0;
    if (noisy()) rho_ = physis::quantum::Operator(std::size_t{1} << n_), rho_.a[0] = 1;
    else psi_.assign(std::size_t{1} << n_, Complex(0, 0)), psi_[0] = 1;
  }
  // Prepares the basis state of the bitstring b (from a fresh reset).
  void prepare(std::size_t b) {
    if (b >= (std::size_t{1} << n_)) throw std::invalid_argument("physical_computing::quantum::RydbergArray::prepare: a bitstring of the array");
    reset(p_.seed);
    if (noisy()) rho_.a[0] = 0, rho_.a[b * (std::size_t{1} << n_) + b] = 1;
    else psi_[0] = 0, psi_[b] = 1;
  }
  // inputs = {Ω, Δ} (rad/s), held for the duration (s).
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 2) throw std::invalid_argument("physical_computing::quantum::RydbergArray::apply: Ω and Δ");
    if (!(duration >= 0)) throw std::invalid_argument("physical_computing::quantum::RydbergArray::apply: a non-negative duration");
    if (duration == 0) return;
    const std::size_t steps = static_cast<std::size_t>(std::ceil(duration / p_.max_step - 1e-9));
    const double delta = duration / static_cast<double>(steps);
    for (std::size_t s = 0; s < steps; s++) step(inputs[0], inputs[1], delta);
    t_ += duration;
  }
  std::vector<double> read() const override {
    const auto P = probabilities();
    std::vector<double> out(n_, 0.0);
    for (std::size_t b = 0; b < P.size(); b++)
      for (std::size_t i = 0; i < n_; i++)
        if (b & atom_bit(n_, i)) out[i] += P[b];
    return out;
  }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    auto pr = simulator_provenance("Rydberg atom array", "analogue Rydberg Hamiltonian (Ebadi et al. 2021, Eq. 1)", p_.seed);
    pr.conditions = {{"C6 (rad/s m^6)", p_.c6}, {"relaxation (1/s)", p_.relaxation}, {"dephasing (1/s)", p_.dephasing}, {"max step (s)", p_.max_step}};
    return pr;
  }

  std::vector<double> probabilities() const {
    const std::size_t d = std::size_t{1} << n_;
    std::vector<double> P(d);
    for (std::size_t b = 0; b < d; b++) P[b] = noisy() ? rho_.a[b * d + b].real() : std::norm(psi_[b]);
    return P;
  }
  // The state: amplitudes (closed) or the density matrix (with noise).
  const std::vector<Complex>& amplitudes() const { return psi_; }
  const physis::quantum::Operator& density() const { return rho_; }
  bool noisy() const { return p_.relaxation > 0 || p_.dephasing > 0; }
  std::size_t atoms() const { return n_; }
  const std::vector<double>& interaction() const { return W_; }

  // Runs a sweep from |0…0⟩, Ω and Δ held at each step's midpoint, and reads it against the graph's independent sets.
  SweepOutcome sweep(const Sweep& s, const UnitDiskGraph& g) {
    if (g.size() != n_) throw std::invalid_argument("physical_computing::quantum::RydbergArray::sweep: a graph on the array's atoms");
    if (!(s.duration > 0) || s.ramp < 0 || 2 * s.ramp > s.duration) throw std::invalid_argument("physical_computing::quantum::RydbergArray::sweep: T > 0, 0 ≤ t_r ≤ T/2");
    reset(p_.seed);
    const std::size_t steps = static_cast<std::size_t>(std::ceil(s.duration / p_.max_step - 1e-9));
    const double delta = s.duration / static_cast<double>(steps);
    for (std::size_t k = 0; k < steps; k++) {
      const double mid = (static_cast<double>(k) + 0.5) * delta;
      step(s.rabi_at(mid), s.detuning_at(mid), delta);
    }
    t_ = s.duration;
    return outcome(g);
  }
  SweepOutcome outcome(const UnitDiskGraph& g) const {
    SweepOutcome o;
    o.probabilities = probabilities();
    const std::size_t alpha = independence_number(g);
    for (std::size_t b = 0; b < o.probabilities.size(); b++) {
      const double p = o.probabilities[b];
      o.mean_size += p * std::popcount(b);
      if (!independent(g, b)) continue;
      o.independent += p;
      if (maximal(g, b)) o.maximal += p;
      if (static_cast<std::size_t>(std::popcount(b)) == alpha) o.maximum += p;
    }
    return o;
  }

 private:
  // One Strang step of δ at fixed (Ω, Δ).
  void step(double rabi, double detuning, double delta) {
    const std::size_t d = std::size_t{1} << n_;
    phase_c_.resize(d), phase_s_.resize(d);
    for (std::size_t b = 0; b < d; b++) {
      const double angle = -(-detuning * std::popcount(b) + W_[b]) * delta / 2;  // e^{−iEδ/2}
      phase_c_[b] = std::cos(angle), phase_s_[b] = std::sin(angle);
    }
    const double c = std::cos(rabi * delta / 2), s = std::sin(rabi * delta / 2);  // R_x(Ωδ) = c − i s X
    if (!noisy()) {
      diagonal_pure();
      if (rabi != 0)
        for (std::size_t q = 0; q < n_; q++) rotate_pure(q, c, s);
      diagonal_pure();
      return;
    }
    dissipate(delta / 2);
    diagonal_mixed();
    if (rabi != 0)
      for (std::size_t q = 0; q < n_; q++) rotate_mixed(q, c, s);
    diagonal_mixed();
    dissipate(delta / 2);
  }
  void diagonal_pure() {
    for (std::size_t b = 0; b < psi_.size(); b++) {
      const double x = psi_[b].real(), y = psi_[b].imag();
      psi_[b] = Complex(phase_c_[b] * x - phase_s_[b] * y, phase_c_[b] * y + phase_s_[b] * x);
    }
  }
  void rotate_pure(std::size_t q, double c, double s) {
    const std::size_t m = atom_bit(n_, q);
    for (std::size_t i = 0; i < psi_.size(); i++) {
      if (i & m) continue;
      const Complex a0 = psi_[i], a1 = psi_[i | m];
      // (c − i s X): a0' = c a0 − i s a1, a1' = c a1 − i s a0; −i s (x + iy) = s y − i s x.
      psi_[i] = Complex(c * a0.real() + s * a1.imag(), c * a0.imag() - s * a1.real());
      psi_[i | m] = Complex(c * a1.real() + s * a0.imag(), c * a1.imag() - s * a0.real());
    }
  }
  // ρ_bc ← p_b ρ_bc p̄_c, p_b = e^{−iE(b)δ/2}.
  void diagonal_mixed() {
    const std::size_t d = std::size_t{1} << n_;
    for (std::size_t b = 0; b < d; b++)
      for (std::size_t e = 0; e < d; e++) {
        const double cr = phase_c_[b] * phase_c_[e] + phase_s_[b] * phase_s_[e];  // p_b p̄_e
        const double ci = phase_s_[b] * phase_c_[e] - phase_c_[b] * phase_s_[e];
        Complex& r = rho_.a[b * d + e];
        r = Complex(cr * r.real() - ci * r.imag(), cr * r.imag() + ci * r.real());
      }
  }
  // ρ ← U ρ U†, U = c − i s X on qubit q; U† = c + i s X.
  void rotate_mixed(std::size_t q, double c, double s) {
    const std::size_t d = std::size_t{1} << n_, m = atom_bit(n_, q);
    auto& a = rho_.a;
    for (std::size_t i = 0; i < d; i++) {  // rows: U ρ
      if (i & m) continue;
      for (std::size_t j = 0; j < d; j++) {
        const Complex r0 = a[i * d + j], r1 = a[(i | m) * d + j];
        a[i * d + j] = Complex(c * r0.real() + s * r1.imag(), c * r0.imag() - s * r1.real());
        a[(i | m) * d + j] = Complex(c * r1.real() + s * r0.imag(), c * r1.imag() - s * r0.real());
      }
    }
    for (std::size_t i = 0; i < d; i++)  // columns: (Uρ) U†, whose column pair mixes as c r0 + i s r1
      for (std::size_t j = 0; j < d; j++) {
        if (j & m) continue;
        const Complex r0 = a[i * d + j], r1 = a[i * d + (j | m)];
        a[i * d + j] = Complex(c * r0.real() - s * r1.imag(), c * r0.imag() + s * r1.real());
        a[i * d + (j | m)] = Complex(c * r1.real() - s * r0.imag(), c * r1.imag() + s * r0.real());
      }
  }
  // Amplitude damping (probability 1 − e^{−γ₁t}) and dephasing on every atom in closed form: on each atom's 2 × 2
  // blocks ρ₀₀ += (1 − e^{−γ₁t}) ρ₁₁, ρ₁₁ ×= e^{−γ₁t}, ρ₀₁ and ρ₁₀ ×= e^{−(γ₁/2 + γ_φ)t}.
  void dissipate(double t) {
    const std::size_t d = std::size_t{1} << n_;
    const double keep = std::exp(-p_.relaxation * t), coherence = std::exp(-(p_.relaxation / 2 + p_.dephasing) * t);
    for (std::size_t q = 0; q < n_; q++) {
      const std::size_t m = atom_bit(n_, q);
      for (std::size_t i = 0; i < d; i++) {
        if (i & m) continue;
        for (std::size_t j = 0; j < d; j++) {
          if (j & m) continue;
          Complex& p00 = rho_.a[i * d + j];
          Complex& p11 = rho_.a[(i | m) * d + (j | m)];
          p00 += (1 - keep) * p11;
          p11 *= keep;
          rho_.a[i * d + (j | m)] *= coherence;
          rho_.a[(i | m) * d + j] *= coherence;
        }
      }
    }
  }

 public:
  // ---- energy: ch. 42's optical-tweezer law ----
  // P(N) = P_base + N P_opt,1/η_las (ch. 42, eq. "p_ryd", with the ranges and worked values of the theorem and of
  // Part 2 of its proof): P_base ∈ [3, 15] kW (worked 10 kW: vacuum chamber, laser locking, SLM/AOD and camera, a
  // lump the text does not split), P_opt,1 ∈ [1, 5] mW of trapping light a tweezer (worked 2 mW), η_las ∈ [0.05, 0.20]
  // (worked 0.08), shots at f_rep ∈ [1, 10] Hz (worked 5 Hz).
  struct TweezerPower {
    double base = 10e3;                 // W
    double optical_per_tweezer = 2e-3;  // W
    double laser_efficiency = 0.08;
    double repetition = 5;              // Hz
    double marginal() const { return optical_per_tweezer / laser_efficiency; }  // W an atom
    double power(std::size_t atoms) const { return base + marginal() * static_cast<double>(atoms); }
    double sweep_time(double shots) const { return shots / repetition; }
    double sweep_energy(std::size_t atoms, double shots) const { return power(atoms) * sweep_time(shots); }
  };

 private:
  RydbergParameters p_;
  std::size_t n_ = 0;
  std::vector<double> W_;
  std::vector<Complex> psi_;
  physis::quantum::Operator rho_{1};
  std::vector<double> phase_c_, phase_s_;
  double t_ = 0;
};

using TweezerPower = RydbergArray::TweezerPower;

// A sweep of shots written into the seven-boundary account: the trapping light under drive, the text's lump P_base
// under control (its parts are not given), each declared with its source. Not declared by the text, and so left
// missing: the core (the Rydberg excitation lasers, outside its law), conversion (the camera's and the
// synthesisers' electronics, inside its lump), memory and I/O, cooling (the lasers' chillers) and consumables (the
// rubidium dispenser).
inline computer::WallPlugAccount sweep_account(const TweezerPower& f, std::size_t atoms, double shots, double pue = 1.0) {
  computer::WallPlugAccount a(pue);
  const double t = f.sweep_time(shots);
  a.add({"trapping light, N P_opt,1/η_las over the sweep", computer::Boundary::drive, f.marginal() * static_cast<double>(atoms) * t,
         computer::Basis::declared, "Huang 2026, ch. 42, eq. p_ryd and Part 2 of its proof"});
  a.add({"vacuum, locking, SLM/AOD and camera, P_base over the sweep", computer::Boundary::control, f.base * t, computer::Basis::declared,
         "Huang 2026, ch. 42, eq. p_ryd and Part 2 of its proof"});
  return a;
}

}  // namespace physical_computing::quantum
