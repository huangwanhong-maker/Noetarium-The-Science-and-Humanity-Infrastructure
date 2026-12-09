// A Boltzmann machine trained on the network of p-bits (substrates/probabilistic/README.md, simulator 3).
//
// The model. Units s ∈ {−1, +1}^n, the first n_v visible and the rest hidden, with the law p(s) ∝ e^{−βH(s)} of an
// Ising model H = −½ Σ J_ij s_i s_j − Σ h_i s_i (pbits.hpp, physis ising.hpp); the visible law is the marginal
// p(v) = Σ_h p(v, h). Learning maximises the log-likelihood L(θ) = Σ_v q(v) ln p(v) of a data law q on the visible
// units, whose gradient is the difference of two correlations (Ackley, Hinton and Sejnowski 1985):
//   ∂L/∂J_ij = β (⟨s_i s_j⟩_clamped − ⟨s_i s_j⟩_free),   ∂L/∂h_i = β (⟨s_i⟩_clamped − ⟨s_i⟩_free),
// the clamped average taken with v drawn from q and h from p(h | v), the free one under the model. With no hidden units
// the model is an exponential family and L is concave: its maximum matches the data's first and second moments, and
// the gradient's ascent reaches it from anywhere. With hidden units L is not concave.
//
// Two ways to take the averages: exactly, by enumeration (n ≤ 20; the check of the second), and on the p-bit network
// (the substrate's way): the free phase from a persistent free-running network (the chain carried from one step to
// the next, as Tieleman 2008 proposed for persistent contrastive divergence; written from memory, to be checked), and
// the clamped phase for each data state with the visible p-bits clamped. The learning rule then changes J and h by η
// times the estimated gradient.
//
// Limits: the couplings are written exactly (no quantisation of a synapse); averages over sweeps of finite length;
// enumeration only for the exact path. Checks: tests/check_boltzmann_learning.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include <physical_computing/probabilistic/pbits.hpp>

namespace physical_computing::probabilistic {

// A data law on the visible units: probabilities indexed by the visible state (bit i set: unit i at +1).
using VisibleLaw = std::vector<double>;

struct Moments {
  std::vector<double> first;  // ⟨s_i⟩
  calx::linalg::Matrix second;  // ⟨s_i s_j⟩
  explicit Moments(std::size_t n = 0) : first(n, 0.0), second(n) {}
};

struct Gradient {
  calx::linalg::Matrix J;  // ∂L/∂J_ij (symmetric, zero diagonal; J_ij and J_ji are one parameter)
  std::vector<double> h;
  double log_likelihood = 0;  // exact path only
};

namespace learning_detail {
inline void require_shapes(const IsingModel& m, std::size_t visible, const VisibleLaw& q) {
  if (visible == 0 || visible > m.size()) throw std::invalid_argument("physical_computing::probabilistic: between one and all units visible");
  if (q.size() != (std::size_t(1) << visible)) throw std::invalid_argument("physical_computing::probabilistic: a data law over the visible states");
}
}  // namespace learning_detail

// The exact log-likelihood Σ_v q(v) ln p(v) (n ≤ 20).
inline double log_likelihood(const IsingModel& m, double beta, std::size_t visible, const VisibleLaw& q) {
  learning_detail::require_shapes(m, visible, q);
  const auto law = physis::statistical_mechanics::exact_law(m, beta);
  std::vector<double> pv(q.size(), 0.0);
  const std::uint64_t mask = (std::uint64_t(1) << visible) - 1;
  for (std::uint64_t s = 0; s < law.probability.size(); s++) pv[s & mask] += law.probability[s];
  double L = 0;
  for (std::size_t v = 0; v < q.size(); v++)
    if (q[v] > 0) L += q[v] * std::log(pv[v]);
  return L;
}
// KL(q ‖ p_visible) = Σ q ln q − L.
inline double divergence(const IsingModel& m, double beta, std::size_t visible, const VisibleLaw& q) {
  double negentropy = 0;
  for (double x : q)
    if (x > 0) negentropy += x * std::log(x);
  return negentropy - log_likelihood(m, beta, visible, q);
}

// The exact gradient by enumeration.
inline Gradient exact_gradient(const IsingModel& m, double beta, std::size_t visible, const VisibleLaw& q) {
  learning_detail::require_shapes(m, visible, q);
  const std::size_t n = m.size();
  const auto law = physis::statistical_mechanics::exact_law(m, beta);
  const std::uint64_t mask = (std::uint64_t(1) << visible) - 1;
  std::vector<double> pv(q.size(), 0.0);
  for (std::uint64_t s = 0; s < law.probability.size(); s++) pv[s & mask] += law.probability[s];
  Moments free(n), clamped(n);
  for (std::uint64_t s = 0; s < law.probability.size(); s++) {
    const double p = law.probability[s], v = pv[s & mask];
    const double w = v > 0 ? q[s & mask] * p / v : 0.0;  // q(v) p(h | v)
    const auto x = physis::statistical_mechanics::spins_of(s, n);
    for (std::size_t i = 0; i < n; i++) {
      free.first[i] += p * x[i], clamped.first[i] += w * x[i];
      for (std::size_t j = 0; j < n; j++) free.second(i, j) += p * x[i] * x[j], clamped.second(i, j) += w * x[i] * x[j];
    }
  }
  Gradient g{calx::linalg::Matrix(n), std::vector<double>(n), 0.0};
  for (std::size_t i = 0; i < n; i++) {
    g.h[i] = beta * (clamped.first[i] - free.first[i]);
    for (std::size_t j = 0; j < n; j++)
      if (i != j) g.J(i, j) = beta * (clamped.second(i, j) - free.second(i, j));
  }
  for (std::size_t v = 0; v < q.size(); v++)
    if (q[v] > 0) g.log_likelihood += q[v] * std::log(pv[v]);
  return g;
}

struct SampledLearningOptions {
  double beta = 1;
  std::size_t free_sweeps = 200;     // sweeps of the persistent free chain per step
  std::size_t clamped_sweeps = 50;   // sweeps per data state in the clamped phase (hidden units only)
  std::size_t burn = 10;             // sweeps discarded after each clamping
  std::uint64_t seed = 0;
};

// The gradient estimated on p-bit networks: a persistent free-running network (carried by the caller), and, when there
// are hidden units, one clamped network per data state of positive probability.
class SampledGradient {
 public:
  SampledGradient(const IsingModel& start, std::size_t visible, SampledLearningOptions o)
      : visible_(visible), o_(o), free_(start, options(o.seed)) {}

  Gradient estimate(const IsingModel& m, const VisibleLaw& q) {
    learning_detail::require_shapes(m, visible_, q);
    const std::size_t n = m.size();
    Moments fr(n), cl(n);
    // The free phase, continued from where the last step left it, under the new parameters.
    PBitNetwork net(m, options(o_.seed + 7919 * ++steps_));
    net.set_spins(free_.spins());
    for (std::size_t k = 0; k < o_.free_sweeps; k++) {
      net.sweep();
      accumulate(fr, net.spins(), 1.0 / static_cast<double>(o_.free_sweeps));
    }
    free_ = net;
    // The clamped phase: exact for visible units; sampled over the hidden ones.
    for (std::uint64_t v = 0; v < q.size(); v++) {
      if (q[v] <= 0) continue;
      if (visible_ == n) {
        accumulate(cl, physis::statistical_mechanics::spins_of(v, n), q[v]);
        continue;
      }
      PBitNetwork c(m, options(o_.seed + 104729 * steps_ + v));
      for (std::size_t i = 0; i < visible_; i++) c.clamp(i, (v >> i) & 1 ? 1 : -1);
      for (std::size_t k = 0; k < o_.burn; k++) c.sweep();
      for (std::size_t k = 0; k < o_.clamped_sweeps; k++) {
        c.sweep();
        accumulate(cl, c.spins(), q[v] / static_cast<double>(o_.clamped_sweeps));
      }
    }
    Gradient g{calx::linalg::Matrix(n), std::vector<double>(n), NAN};
    for (std::size_t i = 0; i < n; i++) {
      g.h[i] = o_.beta * (cl.first[i] - fr.first[i]);
      for (std::size_t j = 0; j < n; j++)
        if (i != j) g.J(i, j) = o_.beta * (cl.second(i, j) - fr.second(i, j));
    }
    return g;
  }
  std::uint64_t updates() const { return updates_; }

 private:
  PBitOptions options(std::uint64_t seed) const {
    PBitOptions p;
    p.beta = o_.beta, p.seed = seed;
    return p;
  }
  void accumulate(Moments& m, const Spins& s, double w) {
    updates_ += s.size();
    for (std::size_t i = 0; i < s.size(); i++) {
      m.first[i] += w * s[i];
      for (std::size_t j = 0; j < s.size(); j++) m.second(i, j) += w * s[i] * s[j];
    }
  }
  std::size_t visible_;
  SampledLearningOptions o_;
  PBitNetwork free_;
  std::uint64_t steps_ = 0, updates_ = 0;
};

// One step of gradient ascent: J += η ∂L/∂J (kept symmetric), h += η ∂L/∂h.
inline void ascend(IsingModel& m, const Gradient& g, double rate) {
  const std::size_t n = m.size();
  for (std::size_t i = 0; i < n; i++) {
    m.h[i] += rate * g.h[i];
    for (std::size_t j = i + 1; j < n; j++) {
      const double d = rate * 0.5 * (g.J(i, j) + g.J(j, i));
      m.J(i, j) += d, m.J(j, i) += d;
    }
  }
}

// The visible law of an Ising model (n ≤ 20).
inline VisibleLaw visible_law(const IsingModel& m, double beta, std::size_t visible) {
  const auto law = physis::statistical_mechanics::exact_law(m, beta);
  VisibleLaw q(std::size_t(1) << visible, 0.0);
  const std::uint64_t mask = (std::uint64_t(1) << visible) - 1;
  for (std::uint64_t s = 0; s < law.probability.size(); s++) q[s & mask] += law.probability[s];
  return q;
}

}  // namespace physical_computing::probabilistic
