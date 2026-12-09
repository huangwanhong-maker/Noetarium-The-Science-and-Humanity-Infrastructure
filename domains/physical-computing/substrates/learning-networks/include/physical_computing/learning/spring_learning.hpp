// Learning in an elastic network: springs in the plane whose stiffnesses are learnt from two equilibria
// (substrates/learning-networks/README.md, simulator 3).
//
// The substrate is a network of central-force springs, such as a sheet of elastomer cut into nodes and bonds. Some nodes
// are held, some (the sources) are displaced by the input, and the rest settle at the minimum of the elastic energy
//   E(x; k) = ½ Σ_e k_e (d_e − ℓ_e)²,   d_e = |p_b − p_a|,
// with ℓ_e the rest length (the reference configuration is unstressed). The springs are geometrically nonlinear: a bond
// that turns changes its length only to second order, so the response is linear only for small displacements. A task
// asks some free nodes to move by declared displacements along declared axes (in the linear regime, with the partner of
// a target pair held, a declared ratio of strains: the allosteric tasks of Rocks et al. 2017, PNAS 114, 2520, and of
// Stern et al. 2021, Physical Review X 11, 021045). Each stiffness is learnt from a comparison of two equilibria, by
// physis's methods (physis/discretisation/contrastive.hpp):
// - equilibrium propagation (Scellier and Bengio 2017): the free state against the state nudged by β times the cost,
//   each spring comparing ½(d_e − ℓ_e)² in the two; one-sided error O(β), symmetric O(β²);
// - coupled learning (Stern et al. 2021): the output coordinates clamped a fraction η of the way to their targets.
// The exact gradient is offered beside them by the adjoint of the equilibrium, dC/dk_e = −(d_e − ℓ_e) u_eᵀ(λ_b − λ_a)
// with H λ = ∇_x C (H the Hessian of E in the free coordinates, u_e the bond's unit vector), for the checks.
//
// Non-dimensionalisation: lengths in units of the lattice spacing a, stiffnesses in units of a reference k₀, energies in
// k₀ a². (For a bond of k₀ = 100 N/m at a = 1 cm, a declared illustration, a unit of energy is 10 mJ.)
//
// Noise: none here (the comparison noise of the resistor network applies alike and is checked there).
//
// Numerics: each equilibrium by Newton's method with a Levenberg shift and a line search (physis's minimise_energy), from
// the reference configuration, to a gradient norm of 1e−12; a free coordinate is a free node's x or y.
//
// Limits: central-force springs only (no bending stiffness at the nodes, no contact between bonds, no buckling of a
// bond); static equilibria (no inertia, no damping, no transients); the minimum reached from the reference
// configuration is taken, which is the only one for the small displacements of the tasks but need not be for large
// ones; no physical mechanism for a bond to change its own stiffness is modelled (directed ageing, Pashine et al. 2019,
// is not). Checks: tests/check_spring_learning.cpp.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/dense.hpp>
#include <physis/discretisation/contrastive.hpp>
#include <physical_computing/learning/coupled_learning.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::learning {

using Point2 = std::array<double, 2>;

struct ElasticLattice {
  std::vector<Point2> positions;
  std::vector<std::pair<std::size_t, std::size_t>> springs;
};

// A triangular lattice of rows × cols nodes at unit spacing (odd rows shifted by half a spacing), every pair of nearest
// neighbours joined by a spring; node (r, c) is r·cols + c.
inline ElasticLattice triangular_lattice(std::size_t rows, std::size_t cols) {
  ElasticLattice L;
  for (std::size_t r = 0; r < rows; r++)
    for (std::size_t c = 0; c < cols; c++) L.positions.push_back({static_cast<double>(c) + 0.5 * static_cast<double>(r % 2), static_cast<double>(r) * std::sqrt(3.0) / 2});
  auto id = [&](std::size_t r, std::size_t c) { return r * cols + c; };
  for (std::size_t r = 0; r < rows; r++)
    for (std::size_t c = 0; c < cols; c++) {
      if (c + 1 < cols) L.springs.push_back({id(r, c), id(r, c + 1)});
      if (r + 1 == rows) continue;
      L.springs.push_back({id(r, c), id(r + 1, c)});
      if (r % 2 == 0 && c > 0) L.springs.push_back({id(r, c), id(r + 1, c - 1)});
      if (r % 2 == 1 && c + 1 < cols) L.springs.push_back({id(r, c), id(r + 1, c + 1)});
    }
  return L;
}

class SpringLearningNetwork {
 public:
  enum class Rule { equilibrium_propagation, coupled_learning };
  struct Output {
    std::size_t node;
    int axis;  // 0: x, 1: y
  };

  // `held` nodes stay at their reference positions; each source is displaced by two components of the input; each
  // output is a free node's displacement along an axis. Stiffnesses start at 1 and stay within [k_min, k_max].
  SpringLearningNetwork(ElasticLattice lattice, std::vector<std::size_t> held, std::vector<std::size_t> sources, std::vector<Output> outputs, double k_min = 0.05,
                        double k_max = 20)
      : pos_(std::move(lattice.positions)), springs_(std::move(lattice.springs)), sources_(std::move(sources)), outputs_(std::move(outputs)), k_min_(k_min),
        k_max_(k_max), role_(pos_.size(), free_role) {
    for (std::size_t h : held) role_.at(h) = held_role;
    for (std::size_t s = 0; s < sources_.size(); s++) {
      if (role_.at(sources_[s]) != free_role) throw std::invalid_argument("SpringLearningNetwork: a node is held or a source, not both");
      role_[sources_[s]] = source_role(s);
    }
    for (std::size_t i = 0; i < pos_.size(); i++)
      if (role_[i] == free_role) role_[i] = static_cast<long>(free_.size()), free_.push_back(i);
    for (const auto& [a, b] : springs_) rest_.push_back(distance(pos_[a], pos_[b]));
    k_.assign(springs_.size(), 1.0);
    for (const auto& o : outputs_) {
      if (role_.at(o.node) < 0 || o.axis < 0 || o.axis > 1) throw std::invalid_argument("SpringLearningNetwork: an output is a free node's x or y");
      out_coord_.push_back(2 * static_cast<std::size_t>(role_[o.node]) + static_cast<std::size_t>(o.axis));
    }
  }

  const std::vector<double>& stiffnesses() const { return k_; }
  void set_stiffnesses(std::vector<double> k) {
    if (k.size() != k_.size()) throw std::invalid_argument("SpringLearningNetwork: one stiffness per spring");
    for (double& x : k) x = std::clamp(x, k_min_, k_max_);
    k_ = std::move(k);
  }
  const std::vector<Point2>& reference() const { return pos_; }
  const std::vector<std::pair<std::size_t, std::size_t>>& springs() const { return springs_; }
  std::size_t free_coordinates() const { return 2 * free_.size(); }

  // The energy as a system of the free coordinates, the held and source nodes entering as constants.
  physis::discretisation::EnergySystem system(const std::vector<double>& input) const {
    const auto fixed = fixed_positions(input);
    const auto role = role_;
    const auto springs = springs_;
    const auto rest = rest_;
    physis::discretisation::EnergySystem sys;
    sys.coordinates = free_coordinates(), sys.parameters = springs.size();
    auto at = [fixed, role](const std::vector<double>& x, std::size_t i) -> Point2 {
      return role[i] >= 0 ? Point2{x[2 * static_cast<std::size_t>(role[i])], x[2 * static_cast<std::size_t>(role[i]) + 1]} : fixed[i];
    };
    sys.energy = [=](const std::vector<double>& x, const std::vector<double>& k) {
      double e = 0;
      for (std::size_t s = 0; s < springs.size(); s++) {
        const double stretch = distance(at(x, springs[s].first), at(x, springs[s].second)) - rest[s];
        e += 0.5 * k[s] * stretch * stretch;
      }
      return e;
    };
    sys.gradient = [=](const std::vector<double>& x, const std::vector<double>& k) {
      std::vector<double> g(x.size(), 0.0);
      for (std::size_t s = 0; s < springs.size(); s++) {
        const auto [a, b] = springs[s];
        const Point2 pa = at(x, a), pb = at(x, b);
        const double d = distance(pa, pb), f = k[s] * (d - rest[s]);
        const Point2 u{(pb[0] - pa[0]) / d, (pb[1] - pa[1]) / d};
        for (int ax = 0; ax < 2; ax++) {
          if (role[b] >= 0) g[2 * static_cast<std::size_t>(role[b]) + static_cast<std::size_t>(ax)] += f * u[static_cast<std::size_t>(ax)];
          if (role[a] >= 0) g[2 * static_cast<std::size_t>(role[a]) + static_cast<std::size_t>(ax)] -= f * u[static_cast<std::size_t>(ax)];
        }
      }
      return g;
    };
    sys.hessian = [=](const std::vector<double>& x, const std::vector<double>& k) {
      calx::linalg::Matrix H(x.size());
      for (std::size_t s = 0; s < springs.size(); s++) {
        const auto [a, b] = springs[s];
        const Point2 pa = at(x, a), pb = at(x, b);
        const double d = distance(pa, pb), t = 1 - rest[s] / d;
        const double u[2] = {(pb[0] - pa[0]) / d, (pb[1] - pa[1]) / d};
        double K[2][2];
        for (int i = 0; i < 2; i++)
          for (int j = 0; j < 2; j++) K[i][j] = k[s] * (u[i] * u[j] + t * ((i == j ? 1.0 : 0.0) - u[i] * u[j]));
        const long ends[2] = {role[a], role[b]};
        for (int p = 0; p < 2; p++)
          for (int q = 0; q < 2; q++) {
            if (ends[p] < 0 || ends[q] < 0) continue;
            const double sign = p == q ? 1.0 : -1.0;
            for (int i = 0; i < 2; i++)
              for (int j = 0; j < 2; j++)
                H(2 * static_cast<std::size_t>(ends[p]) + static_cast<std::size_t>(i), 2 * static_cast<std::size_t>(ends[q]) + static_cast<std::size_t>(j)) += sign * K[i][j];
          }
      }
      return H;
    };
    sys.parameter_gradient = [=](const std::vector<double>& x, const std::vector<double>&) {
      std::vector<double> g(springs.size());
      for (std::size_t s = 0; s < springs.size(); s++) {
        const double stretch = distance(at(x, springs[s].first), at(x, springs[s].second)) - rest[s];
        g[s] = 0.5 * stretch * stretch;
      }
      return g;
    };
    return sys;
  }

  // The free state: the free coordinates at the energy's minimum reached from the reference configuration.
  physis::discretisation::EnergyMinimum free_state(const std::vector<double>& input) const {
    auto r = physis::discretisation::minimise_energy(system(input), k_, reference_coordinates(), nullptr, 0, {}, 1e-12);
    if (!r.converged) throw std::runtime_error("SpringLearningNetwork: the free state did not converge");
    return r;
  }
  // The outputs' displacements in the free state.
  std::vector<double> response(const std::vector<double>& input) const {
    const auto x = free_state(input).x;
    const auto x0 = reference_coordinates();
    std::vector<double> out(out_coord_.size());
    for (std::size_t o = 0; o < out.size(); o++) out[o] = x[out_coord_[o]] - x0[out_coord_[o]];
    return out;
  }
  double cost(const Example& ex) const { return output_cost(ex).value(free_state(ex.input).x); }
  double mean_cost(const std::vector<Example>& examples) const {
    double c = 0;
    for (const auto& ex : examples) c += cost(ex);
    return c / static_cast<double>(examples.size());
  }

  // The exact gradient dC/dk by the adjoint of the free state.
  std::vector<double> exact_gradient(const Example& ex) const {
    const auto sys = system(ex.input);
    const auto x = free_state(ex.input).x;
    const auto c = output_cost(ex);
    std::vector<double> dc(x.size(), 0.0);
    for (std::size_t o = 0; o < c.outputs.size(); o++) dc[c.outputs[o]] = x[c.outputs[o]] - c.targets[o];
    const auto ch = calx::linalg::cholesky(sys.hessian(x, k_));
    if (!ch.positive_definite) throw std::runtime_error("SpringLearningNetwork: the free state is not a strict minimum");
    const auto lambda = calx::linalg::cholesky_solve(ch, dc);
    const auto fixed = fixed_positions(ex.input);
    auto at = [&](std::size_t i) -> Point2 { return role_[i] >= 0 ? Point2{x[2 * static_cast<std::size_t>(role_[i])], x[2 * static_cast<std::size_t>(role_[i]) + 1]} : fixed[i]; };
    auto lam = [&](std::size_t i, int ax) { return role_[i] >= 0 ? lambda[2 * static_cast<std::size_t>(role_[i]) + static_cast<std::size_t>(ax)] : 0.0; };
    std::vector<double> g(springs_.size());
    for (std::size_t s = 0; s < springs_.size(); s++) {
      const auto [a, b] = springs_[s];
      const Point2 pa = at(a), pb = at(b);
      const double d = distance(pa, pb);
      double proj = 0;
      for (int ax = 0; ax < 2; ax++) proj += (pb[static_cast<std::size_t>(ax)] - pa[static_cast<std::size_t>(ax)]) / d * (lam(b, ax) - lam(a, ax));
      g[s] = -(d - rest_[s]) * proj;
    }
    return g;
  }
  // Equilibrium propagation's estimate of the gradient (nudge β, one-sided or symmetric).
  std::vector<double> propagation_gradient(const Example& ex, double beta, bool symmetric) const {
    return physis::discretisation::equilibrium_propagation(system(ex.input), k_, free_state(ex.input).x, output_cost(ex), beta, symmetric);
  }
  // Coupled learning's contrast (clamp η).
  std::vector<double> coupled_contrast(const Example& ex, double eta) const {
    return physis::discretisation::coupled_learning(system(ex.input), k_, free_state(ex.input).x, output_cost(ex), eta);
  }

  // One step: k ← clip(k − rate · estimate), the estimate by either rule (EP symmetric, with nudge β = `nudge`; coupled
  // learning with clamp η = `nudge`).
  void step(const Example& ex, double rate, double nudge, Rule rule) {
    const auto g = rule == Rule::equilibrium_propagation ? propagation_gradient(ex, nudge, true) : coupled_contrast(ex, nudge);
    for (std::size_t s = 0; s < k_.size(); s++) k_[s] = std::clamp(k_[s] - rate * g[s], k_min_, k_max_);
  }
  void train(const std::vector<Example>& examples, std::size_t epochs, double rate, double nudge, Rule rule) {
    for (std::size_t ep = 0; ep < epochs; ep++)
      for (const auto& ex : examples) step(ex, rate, nudge, rule);
  }
  // The elastic energy stored in the free state, k₀ a².
  double stored_energy(const std::vector<double>& input) const { return free_state(input).energy; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "learning-networks", d.substrate = "elastic network of springs learning its stiffnesses";
    d.accepts = {tasks::Kind::learning, tasks::Kind::function};
    for (std::size_t s = 0; s < sources_.size(); s++) {
      d.inputs.push_back({"source " + std::to_string(s) + " displacement x", "lattice spacing"});
      d.inputs.push_back({"source " + std::to_string(s) + " displacement y", "lattice spacing"});
    }
    for (std::size_t o = 0; o < outputs_.size(); o++) d.outputs.push_back({"output " + std::to_string(o) + " displacement", "lattice spacing"});
    d.time_scale = 1;  // a static network; the settling time is not modelled
    d.power = 0;
    d.materials.materials = {{"silicone elastomer", "the network, cut from a sheet"}};
    d.materials.hazards = {"none"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "central-force springs in the plane at their energy minimum; stiffnesses learnt by physis's equilibrium propagation or coupled learning";
    d.limits = {"no bending stiffness, contact or buckling", "static equilibria only", "no mechanism for a bond to set its stiffness"};
    return d;
  }

 private:
  static constexpr long free_role = -1, held_role = -2;  // free nodes get their index ≥ 0 once counted
  static long source_role(std::size_t s) { return -3 - static_cast<long>(s); }
  static double distance(const Point2& p, const Point2& q) { return std::hypot(q[0] - p[0], q[1] - p[1]); }

  std::vector<Point2> fixed_positions(const std::vector<double>& input) const {
    if (input.size() != 2 * sources_.size()) throw std::invalid_argument("SpringLearningNetwork: two input components per source");
    auto p = pos_;
    for (std::size_t s = 0; s < sources_.size(); s++) p[sources_[s]][0] += input[2 * s], p[sources_[s]][1] += input[2 * s + 1];
    return p;
  }
  std::vector<double> reference_coordinates() const {
    std::vector<double> x(free_coordinates());
    for (std::size_t f = 0; f < free_.size(); f++) x[2 * f] = pos_[free_[f]][0], x[2 * f + 1] = pos_[free_[f]][1];
    return x;
  }
  physis::discretisation::OutputCost output_cost(const Example& ex) const {
    if (ex.target.size() != out_coord_.size()) throw std::invalid_argument("SpringLearningNetwork: one target per output");
    const auto x0 = reference_coordinates();
    physis::discretisation::OutputCost c;
    c.outputs = out_coord_;
    for (std::size_t o = 0; o < out_coord_.size(); o++) c.targets.push_back(x0[out_coord_[o]] + ex.target[o]);
    return c;
  }

  std::vector<Point2> pos_;
  std::vector<std::pair<std::size_t, std::size_t>> springs_;
  std::vector<std::size_t> sources_;
  std::vector<Output> outputs_;
  double k_min_, k_max_;
  std::vector<long> role_;  // ≥ 0: free index; held_role; source_role(s)
  std::vector<std::size_t> free_;
  std::vector<double> rest_, k_;
  std::vector<std::size_t> out_coord_;
};

}  // namespace physical_computing::learning
