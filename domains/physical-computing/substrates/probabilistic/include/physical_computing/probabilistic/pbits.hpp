// A network of p-bits: binary stochastic units with a tanh response, coupled through their inputs, as a sampler of
// Boltzmann laws, an invertible logic and an annealer (Camsari, Faria, Sutton and Datta 2017; Borders et al. 2019)
// (substrates/probabilistic/README.md, simulator 1; the monograph's ch. 36 and suite EC6, its p-bit half).
//
// The unit. A p-bit's output is m_i = sgn(tanh(β I_i) − r_i), r_i uniform on (−1, 1), with the input
// I_i = Σ_j J_ij m_j + h_i: P(m_i = +1) = (1 + tanh βI_i)/2 = 1/(1 + e^{−2βI_i}), the heat-bath update of the Ising
// model H(m) = −½ Σ J_ij m_i m_j − Σ h_i m_i (Camsari et al. 2017). The unit is abstract: a low-barrier stochastic
// magnetic tunnel junction read through a transistor is one realisation (Camsari et al. 2017; Borders et al. 2019),
// a CMOS random-number generator with a comparator another; the junction's magnetisation is not modelled here (it is
// the spintronics family's). β is dimensionless: the inverse of the input scale I₀ at which the device's response
// saturates, with J and h in units of I₀.
//
// Schedules. A sweep updates every unit once:
// - sequential: in a fixed order, each unit reading the latest state (Gibbs sampling; the Boltzmann law is
//   stationary, physis::statistical_mechanics::ising.hpp);
// - random scan: n units drawn at random (reversible; the Boltzmann law is stationary);
// - colours: the units of each class of a proper colouring of the graph of J updated at once (exact, since no two
//   units of a class are coupled; the parallel Gibbs sampling of the p-bit literature);
// - simultaneous: every unit at once from the state before the sweep. This is wrong as a Gibbs sampler: its chain
//   is reversible with respect to π(m) ∝ e^{βh·m} Π_i 2cosh βI_i(m), not the Boltzmann law (the synchronous dynamics
//   of Little 1974; the stationary law of Peretto 1984), little_law() below.
//
// Non-idealities (each switchable, off by default):
// - offsets b_i added to each input (a device's bias, the mismatch of its comparator): the sampled law is Boltzmann's
//   for h + b;
// - reuse ρ: with probability ρ a unit keeps its previous random number r_i, a device whose fluctuation is slower than
//   the update clock (a finite correlation time τ_c = −Δt / ln ρ for an update interval Δt); the chain is then on
//   (m, r) and its spin marginal is not Boltzmann's;
// - skew q: each update of a sequential sweep reads, with probability q, the state at the start of the sweep instead
//   of the latest (inputs that lag their sources, the synapse delay τ_syn of the monograph's delay lemma); q = 0 is
//   Gibbs sampling and q = 1 the simultaneous chain, both exact laws checked; between them the exact law of the sweep
//   chain is computed by sweep_kernel().
//
// Invertible logic. A Boolean circuit becomes a sum of gate penalties, each a quadratic form on x ∈ {0, 1} that is
// zero exactly on the gate's truth table and at least 1 off it: AND z = xy as xy − 2xz − 2yz + 3z (four times it is
// the AND of Camsari et al. 2017, J_ab = −1, J_ac = J_bc = 2, h_a = h_b = 1, h_c = −2), OR as x + y + z + xy − 2xz −
// 2yz, NOT as 2xz − x − z + 1, XOR by three auxiliaries (z = (x ∨ y) ∧ ¬(x ∧ y)). The penalty's zeros are the
// consistent assignments, so clamping any subset of variables and sampling the rest at large β inverts the circuit
// (Camsari et al. 2017); a multiplier clamped at its product factorises (Borders et al. 2019 factorised up to 945
// with junctions; the multiplier here is two bits by two).
//
// Annealing: β raised geometrically over the sweeps; the best state met is returned, held to brute force in the
// checks. Cost: an update's energy is a declared device figure; the energy of an effective sample is that figure
// times the updates an independent sample takes (2τ_int, τ_int measured), and the wall-plug account of an update
// (computer/wallplug.hpp) shows what the core figure leaves out.
//
// Limits: the device's dynamics (the junction's dwell times, its read circuit) are folded into β and the update
// clock; the synapse is exact (a dense J computed digitally or in a crossbar is not modelled); enumeration and exact
// kernels for n ≤ 8. Checks: tests/check_pbits.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/random/stream.hpp>

#include <physis/statistical_mechanics/ising.hpp>
#include <physis/statistical_mechanics/master_equation.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::probabilistic {

using physis::statistical_mechanics::IsingModel;
using physis::statistical_mechanics::Spins;

enum class Schedule { sequential, random_scan, colours, simultaneous };

struct NonIdealities {
  std::vector<double> offset;  // b_i, in units of the input; empty for none
  double reuse = 0;            // ρ ∈ [0, 1)
  double skew = 0;             // q ∈ [0, 1], sequential schedule only
};

struct PBitOptions {
  double beta = 1;                     // dimensionless
  Schedule schedule = Schedule::sequential;
  NonIdealities nonideal;
  double update_time = 1e-9;           // s per update of one unit, declared (sMTJ fluctuation times are ~ns, Borders et al. 2019)
  double energy_per_update = 15e-15;   // J, declared: the monograph's EC6 figure (s-MTJ with its CMOS synapse), source not checked
  std::uint64_t seed = 0;
};

// A proper colouring of the graph of J, greedily, by decreasing degree.
inline std::vector<std::vector<std::size_t>> colour_classes(const IsingModel& m) {
  const std::size_t n = m.size();
  std::vector<std::size_t> order(n), degree(n, 0);
  for (std::size_t i = 0; i < n; i++) {
    order[i] = i;
    for (std::size_t j = 0; j < n; j++) degree[i] += m.J(i, j) != 0;
  }
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return degree[a] > degree[b]; });
  std::vector<int> colour(n, -1);
  std::vector<std::vector<std::size_t>> classes;
  for (std::size_t i : order) {
    int c = 0;
    for (;; c++) {
      bool free = true;
      for (std::size_t j = 0; j < n && free; j++) free = !(m.J(i, j) != 0 && colour[j] == c);
      if (free) break;
    }
    colour[i] = c;
    if (static_cast<std::size_t>(c) >= classes.size()) classes.resize(c + 1);
    classes[c].push_back(i);
  }
  return classes;
}

// Little's and Peretto's stationary law of the simultaneous chain: π(m) ∝ e^{βh·m} Π_i 2cosh βI_i(m).
inline std::vector<double> little_law(const IsingModel& m, double beta) {
  const std::size_t n = m.size();
  if (n == 0 || n > 20) throw std::invalid_argument("physical_computing::probabilistic::little_law: between 1 and 20 units");
  std::vector<double> logw(std::size_t(1) << n);
  for (std::uint64_t x = 0; x < logw.size(); x++) {
    const Spins s = physis::statistical_mechanics::spins_of(x, n);
    double l = 0;
    for (std::size_t i = 0; i < n; i++) {
      const double I = m.local_field(s, i);
      l += beta * m.h[i] * s[i] + beta * std::fabs(I) + std::log1p(std::exp(-2 * beta * std::fabs(I)));
    }
    logw[x] = l;
  }
  const double top = *std::max_element(logw.begin(), logw.end());
  double z = 0;
  for (double& v : logw) z += v = std::exp(v - top);
  for (double& v : logw) v /= z;
  return logw;
}

// The exact transition matrix of one sweep of the schedule (sequential with skew q, random scan, colours or
// simultaneous), n ≤ 8; offsets enter the inputs.
inline calx::linalg::Matrix sweep_kernel(const IsingModel& m, double beta, Schedule schedule, double skew = 0, const std::vector<double>& offset = {}) {
  const std::size_t n = m.size();
  if (n == 0 || n > 8) throw std::invalid_argument("physical_computing::probabilistic::sweep_kernel: between 1 and 8 units");
  const std::size_t N = std::size_t(1) << n;
  auto p_up = [&](const Spins& from, std::size_t i) {
    const double I = m.local_field(from, i) + (offset.empty() ? 0.0 : offset[i]);
    return 1 / (1 + std::exp(-2 * beta * I));
  };
  calx::linalg::Matrix P(N);
  const auto classes = colour_classes(m);
  for (std::uint64_t x = 0; x < N; x++) {
    const Spins sx = physis::statistical_mechanics::spins_of(x, n);
    std::vector<double> dist(N, 0.0);
    dist[x] = 1;
    auto update_site = [&](std::size_t i, double stale) {  // stale: probability of reading the sweep's start
      std::vector<double> next(N, 0.0);
      const double ps = p_up(sx, i);
      for (std::uint64_t y = 0; y < N; y++) {
        if (dist[y] == 0) continue;
        const double pu = stale * ps + (1 - stale) * p_up(physis::statistical_mechanics::spins_of(y, n), i);
        next[y | (std::uint64_t(1) << i)] += dist[y] * pu;
        next[y & ~(std::uint64_t(1) << i)] += dist[y] * (1 - pu);
      }
      dist.swap(next);
    };
    if (schedule == Schedule::sequential) {
      for (std::size_t i = 0; i < n; i++) update_site(i, skew);
    } else if (schedule == Schedule::simultaneous) {
      for (std::size_t i = 0; i < n; i++) update_site(i, 1.0);
    } else if (schedule == Schedule::colours) {
      for (const auto& c : classes)
        for (std::size_t i : c) update_site(i, 0.0);  // within a class no unit reads another: order is immaterial
    } else {  // random scan: n draws of a site, each the mixture of single-site kernels
      for (std::size_t k = 0; k < n; k++) {
        std::vector<double> acc(N, 0.0);
        const auto saved = dist;
        for (std::size_t i = 0; i < n; i++) {
          dist = saved;
          update_site(i, 0.0);
          for (std::size_t y = 0; y < N; y++) acc[y] += dist[y] / n;
        }
        dist.swap(acc);
      }
    }
    for (std::uint64_t y = 0; y < N; y++) P(x, y) = dist[y];
  }
  return P;
}

// The stationary law of a transition matrix, by GTH on the rates P_xy (x ≠ y) of the chain with the same jumps.
inline std::vector<double> stationary_of_kernel(const calx::linalg::Matrix& P) {
  calx::linalg::Matrix k = P;
  for (std::size_t i = 0; i < k.n; i++) k(i, i) = 0;
  return physis::statistical_mechanics::stationary(k);
}

class PBitNetwork final : public runtime::Backend {
 public:
  PBitNetwork(IsingModel model, PBitOptions o)
      : m_(std::move(model)), o_(std::move(o)), extra_(m_.size(), 0.0), clamped_(m_.size(), 0), clamp_value_(m_.size(), 1), r_(m_.size(), 0.0), rng_(o_.seed, 0x70626974u, 0, 0) {
    m_.validate();
    const std::size_t n = m_.size();
    if (n == 0) throw std::invalid_argument("physical_computing::probabilistic::PBitNetwork: at least one unit");
    if (!o_.nonideal.offset.empty() && o_.nonideal.offset.size() != n) throw std::invalid_argument("physical_computing::probabilistic::PBitNetwork: one offset per unit");
    if (!(o_.nonideal.reuse >= 0 && o_.nonideal.reuse < 1) || !(o_.nonideal.skew >= 0 && o_.nonideal.skew <= 1))
      throw std::invalid_argument("physical_computing::probabilistic::PBitNetwork: reuse in [0, 1), skew in [0, 1]");
    classes_ = colour_classes(m_);
    reset(o_.seed);
  }

  std::size_t size() const { return m_.size(); }
  const IsingModel& model() const { return m_; }
  const Spins& spins() const { return s_; }
  double energy() const { return m_.energy(s_); }
  double beta() const { return o_.beta; }
  void set_beta(double b) { o_.beta = b; }
  void set_spins(Spins s) {
    if (s.size() != size()) throw std::invalid_argument("physical_computing::probabilistic::PBitNetwork::set_spins: one value per unit");
    s_ = std::move(s);
  }
  // A clamped unit holds its value (a strong bias in hardware) and is not updated.
  void clamp(std::size_t i, int value) {
    clamped_.at(i) = 1;
    clamp_value_[i] = s_.at(i) = value > 0 ? 1 : -1;
  }
  void unclamp(std::size_t i) { clamped_.at(i) = 0; }
  const std::vector<std::vector<std::size_t>>& colours() const { return classes_; }
  std::uint64_t updates() const { return updates_; }

  // One sweep under the schedule.
  void sweep() {
    const std::size_t n = size();
    switch (o_.schedule) {
      case Schedule::sequential: {
        const bool skewed = o_.nonideal.skew > 0;
        const Spins start = skewed ? s_ : Spins{};
        for (std::size_t i = 0; i < n; i++) {
          const bool stale = skewed && rng_.uniform() < o_.nonideal.skew;
          update(i, stale ? start : s_);
        }
        break;
      }
      case Schedule::random_scan:
        for (std::size_t k = 0; k < n; k++) {
          const std::size_t i = static_cast<std::size_t>(rng_.below(n));
          update(i, s_);
        }
        break;
      case Schedule::colours:
        for (const auto& c : classes_) {
          const Spins from = s_;
          for (std::size_t i : c) update(i, from);
        }
        break;
      case Schedule::simultaneous: {
        const Spins from = s_;
        for (std::size_t i = 0; i < n; i++) update(i, from);
        break;
      }
    }
  }

  // The empirical law over the 2^n states (n ≤ 22) after `burn` sweeps: counted after every update for the
  // sequential and random-scan schedules (as the monograph's EC6 counts), after every sweep otherwise.
  // `updates` is the number of updates counted.
  std::vector<double> sample_law(std::size_t burn, std::size_t updates) {
    const std::size_t n = size();
    if (n > 22) throw std::invalid_argument("physical_computing::probabilistic::PBitNetwork::sample_law: at most 22 units");
    for (std::size_t k = 0; k < burn; k++) sweep();
    std::vector<double> count(std::size_t(1) << n, 0.0);
    const bool every = o_.schedule == Schedule::sequential || o_.schedule == Schedule::random_scan;
    std::size_t counted = 0;
    if (every && o_.nonideal.skew == 0) {
      while (counted < updates) {
        const std::size_t i = o_.schedule == Schedule::sequential ? counted % n : static_cast<std::size_t>(rng_.below(n));
        update(i, s_);
        count[physis::statistical_mechanics::index_of(s_)] += 1;
        counted++;
      }
    } else {
      while (counted < updates) {
        sweep();
        count[physis::statistical_mechanics::index_of(s_)] += 1;
        counted += n;
      }
    }
    double total = 0;
    for (double c : count) total += c;
    for (double& c : count) c /= total;
    return count;
  }

  struct Annealing {
    Spins best;
    double best_energy = 0;
    std::vector<double> energy;  // after each sweep
  };
  // Raises β geometrically from beta0 to beta1 over the sweeps; returns the best state met.
  Annealing anneal(double beta0, double beta1, std::size_t sweeps) {
    if (!(beta0 > 0) || !(beta1 >= beta0) || sweeps == 0) throw std::invalid_argument("physical_computing::probabilistic::PBitNetwork::anneal: 0 < β₀ ≤ β₁, at least one sweep");
    Annealing a;
    a.best = s_, a.best_energy = energy();
    const double ratio = std::pow(beta1 / beta0, 1.0 / std::max<std::size_t>(1, sweeps - 1));
    double b = beta0;
    for (std::size_t k = 0; k < sweeps; k++, b *= ratio) {
      o_.beta = b;
      sweep();
      const double e = energy();
      a.energy.push_back(e);
      if (e < a.best_energy) a.best_energy = e, a.best = s_;
    }
    o_.beta = beta1;
    return a;
  }

  // The energy of an effective (independent) sample: the updates one independent sample takes (2τ_int, measured by the
  // caller, e.g. as N / ESS) at the declared energy per update.
  double energy_per_effective_sample(double updates_per_independent_sample) const {
    return updates_per_independent_sample * o_.energy_per_update;
  }
  // The wall-plug account of one update: the declared core figure, and the reading of the unit's row of J (its nonzero
  // weights at `weight_bits` bits) from a local SRAM at a declared energy per bit. A caller adds what it knows of the
  // other boundaries; missing() names those left.
  computer::WallPlugAccount update_account(std::size_t unit, double weight_bits, double sram_joules_per_bit, std::string sram_source) const {
    computer::WallPlugAccount a;
    a.add({"p-bit update (core)", computer::Boundary::core, o_.energy_per_update, computer::Basis::declared, "declared (PBitOptions::energy_per_update; by default the monograph's EC6 figure, its source not checked)"});
    std::size_t degree = 0;
    for (std::size_t j = 0; j < size(); j++) degree += m_.J(unit, j) != 0;
    if (sram_joules_per_bit > 0)
      a.add({"reading the unit's weights", computer::Boundary::memory_io, static_cast<double>(degree) * weight_bits * sram_joules_per_bit, computer::Basis::declared, std::move(sram_source)});
    return a;
  }

  // ---- Backend ---------------------------------------------------------------------------------------------------------
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "probabilistic", d.substrate = "network of p-bits";
    d.accepts = {tasks::Kind::energy, tasks::Kind::function};
    for (std::size_t i = 0; i < size(); i++) d.inputs.push_back({"bias of p-bit " + std::to_string(i), "input units (I₀)"});
    for (std::size_t i = 0; i < size(); i++) d.outputs.push_back({"p-bit " + std::to_string(i), "±1"});
    d.time_scale = o_.update_time * static_cast<double>(size());
    d.power = o_.energy_per_update / o_.update_time;
    d.materials.materials = {{"silicon metal", "the CMOS synapse and read circuit"}, {"cobalt", "the junction's free and fixed layers (CoFeB), one realisation"},
                             {"boron", "CoFeB"}, {"magnesium", "the MgO tunnel barrier"}, {"copper", "interconnect"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "binary stochastic units m = sgn(tanh βI − r), Gibbs sampling of an Ising model (Camsari et al. 2017)";
    d.limits = {"the device abstract: no magnetisation dynamics", "exact synapse", "the energy per update declared, not modelled"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed;
    rng_ = calx::random::Stream(seed, 0x70626974u, 0, 0);
    s_.assign(size(), 1);
    for (std::size_t i = 0; i < size(); i++) s_[i] = rng_.uniform() < 0.5 ? 1 : -1, r_[i] = rng_.uniform(-1, 1);
    for (std::size_t i = 0; i < size(); i++)
      if (clamped_[i]) s_[i] = clamp_value_[i];
    updates_ = 0;
  }
  // Inputs: each unit's bias added to h, held for `duration` s of updates (sweeps of n updates of update_time each).
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != size()) throw std::invalid_argument("physical_computing::probabilistic::PBitNetwork::apply: one bias per unit");
    std::copy(inputs.begin(), inputs.end(), extra_.begin());
    const auto sweeps = std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(duration / (o_.update_time * size()))));
    for (std::size_t k = 0; k < sweeps; k++) sweep();
  }
  std::vector<double> read() const override { return {s_.begin(), s_.end()}; }
  double time() const override { return static_cast<double>(updates_) * o_.update_time; }
  runtime::Provenance provenance() const override {
    runtime::Provenance p;
    p.kind = runtime::BackendKind::simulator;
    p.family = "probabilistic", p.substrate = "network of p-bits", p.model = "Gibbs sampling by p-bits (Camsari et al. 2017)", p.version = "0.1 (ADR 0076)";
    p.seed = seed_;
    p.conditions = {{"beta", o_.beta}, {"reuse", o_.nonideal.reuse}, {"skew", o_.nonideal.skew}};
    return p;
  }

 private:
  void update(std::size_t i, const Spins& from) {
    updates_++;
    if (clamped_[i]) return;
    double I = m_.local_field(from, i) + extra_[i];
    if (!o_.nonideal.offset.empty()) I += o_.nonideal.offset[i];
    if (!(o_.nonideal.reuse > 0 && rng_.uniform() < o_.nonideal.reuse)) r_[i] = rng_.uniform(-1, 1);
    s_[i] = std::tanh(o_.beta * I) > r_[i] ? 1 : -1;
  }

  IsingModel m_;
  PBitOptions o_;
  std::vector<double> extra_;
  std::vector<char> clamped_;
  std::vector<int> clamp_value_;
  std::vector<double> r_;
  Spins s_;
  std::vector<std::vector<std::size_t>> classes_;
  calx::random::Stream rng_;
  std::uint64_t seed_ = 0, updates_ = 0;
};

// ---- invertible logic ---------------------------------------------------------------------------------------------------

// A Boolean circuit as a sum of gate penalties: P(x) = xᵀQx + c ≥ 0, zero exactly on consistent assignments.
class LogicCircuit {
 public:
  std::size_t variable() {
    grow(n_ + 1);
    return n_ - 1;
  }
  std::size_t size() const { return n_; }
  // z = x ∧ y: xy − 2xz − 2yz + 3z.
  std::size_t gate_and(std::size_t x, std::size_t y) {
    const std::size_t z = variable();
    pair(x, y, 1), pair(x, z, -2), pair(y, z, -2), linear(z, 3);
    return z;
  }
  // z = x ∨ y: x + y + z + xy − 2xz − 2yz.
  std::size_t gate_or(std::size_t x, std::size_t y) {
    const std::size_t z = variable();
    linear(x, 1), linear(y, 1), linear(z, 1), pair(x, y, 1), pair(x, z, -2), pair(y, z, -2);
    return z;
  }
  // z = ¬x: 2xz − x − z + 1.
  std::size_t gate_not(std::size_t x) {
    const std::size_t z = variable();
    pair(x, z, 2), linear(x, -1), linear(z, -1), c_ += 1;
    return z;
  }
  // z = x ⊕ y = (x ∨ y) ∧ ¬(x ∧ y), with three auxiliaries; `carry` receives x ∧ y.
  std::size_t gate_xor(std::size_t x, std::size_t y, std::size_t* carry = nullptr) {
    const std::size_t a = gate_and(x, y), o = gate_or(x, y), na = gate_not(a);
    if (carry) *carry = a;
    return gate_and(o, na);
  }
  double penalty(const std::vector<int>& x) const { return physis::statistical_mechanics::qubo_value(Q_, x) + c_; }
  const calx::linalg::Matrix& qubo() const { return Q_; }
  double constant() const { return c_; }
  // The Ising model whose energy is scale × P(x) − scale × c − offset; scale 4 gives the AND of Camsari et al.
  physis::statistical_mechanics::QuboAsIsing ising(double scale) const {
    calx::linalg::Matrix S = Q_;
    for (double& v : S.a) v *= scale;
    auto q = physis::statistical_mechanics::from_qubo(S);
    q.offset += scale * c_;  // so that scale·P(x) = H(s) + offset
    return q;
  }

 private:
  void grow(std::size_t n) {
    calx::linalg::Matrix Q(n);
    for (std::size_t i = 0; i < n_; i++)
      for (std::size_t j = 0; j < n_; j++) Q(i, j) = Q_(i, j);
    Q_ = Q, n_ = n;
  }
  void pair(std::size_t i, std::size_t j, double v) { Q_(std::min(i, j), std::max(i, j)) += v; }
  void linear(std::size_t i, double v) { Q_(i, i) += v; }
  std::size_t n_ = 0;
  calx::linalg::Matrix Q_;
  double c_ = 0;
};

// The 2-bit by 2-bit multiplier p = a b, as a circuit: variables a0, a1, b0, b1 first, the product bits p0 … p3 named.
struct Multiplier2x2 {
  LogicCircuit circuit;
  std::size_t a0 = 0, a1 = 0, b0 = 0, b1 = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0;
};
inline Multiplier2x2 multiplier_2x2() {
  Multiplier2x2 m;
  auto& c = m.circuit;
  m.a0 = c.variable(), m.a1 = c.variable(), m.b0 = c.variable(), m.b1 = c.variable();
  m.p0 = c.gate_and(m.a0, m.b0);
  const std::size_t t10 = c.gate_and(m.a1, m.b0), t01 = c.gate_and(m.a0, m.b1), t11 = c.gate_and(m.a1, m.b1);
  std::size_t c1 = 0;
  m.p1 = c.gate_xor(t10, t01, &c1);
  m.p2 = c.gate_xor(t11, c1, &m.p3);
  return m;
}

// The monograph's six-spin frustrated instance of EC6 (ch. 36, its equations for J and h), at β = 0.85.
inline IsingModel monograph_six_spin() {
  const double J[6][6] = {{0.0, -0.8, 0.5, 0.0, -0.6, 0.4},  {-0.8, 0.0, -0.7, 0.6, 0.0, -0.5}, {0.5, -0.7, 0.0, -0.9, 0.4, 0.0},
                          {0.0, 0.6, -0.9, 0.0, -0.8, 0.7},  {-0.6, 0.0, 0.4, -0.8, 0.0, -0.6}, {0.4, -0.5, 0.0, 0.7, -0.6, 0.0}};
  IsingModel m(6);
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 6; j++) m.J(i, j) = J[i][j];
  m.h = {0.2, -0.15, 0.1, -0.25, 0.18, -0.12};
  return m;
}

}  // namespace physical_computing::probabilistic
