// Transition waves in bistable lattices: a signal carried by a front that switches cells one after another,
// paid for by the elastic energy stored in them, and the junctions at which fronts fan out or meet as gates
// (monograph ch. 25, signal regeneration and cascades of bistable cells; the mechanism of Nadkarni, Daraio and
// Kochmann 2014 and Raney et al. 2016).
//
// The lattice. Sites i carry a displacement u_i (non-dimensional: 0 and 1 are the two stable states of a cell,
// one cell's travel apart) and an on-site potential V(u) = β[u⁴/4 − (1 + α)u³/3 + αu²/2] (physis's bistable
// chain), stable at 0 and 1 with a barrier at α; for α < 1/2 the state 1 is lower by ΔV = β(1 − 2α)/12 and
// invades the state 0. Springs k join listed pairs of sites, so that a chain, a fan-out or a fan-in is a graph.
// Units: energies in units of β (one cell's stiffness times its travel squared), time in units of γ/β for the
// overdamped lattice; masses m and damping γ per site. Motion: m ü_i + γ u̇_i = −V′(u_i) + Σ_j k_ij (u_j − u_i),
// or γ u̇_i = ... when m = 0; a clamped site is held still at its value (an ideal actuator that does no work while
// it holds). The integrator is fourth-order Runge–Kutta, with the dissipation D = ∫ γ Σ u̇² dt carried as one more
// variable, so that the energy balance E(0) − E(t) = D(t) holds to the method's error.
//
// What is held to closed forms (the checks):
//   - the front's speed with inertia and light damping against McLaughlin and Scott's (1978) perturbative law,
//     implemented in physis::mechanics::BistableChain::kink_speed;
//   - launching: a site clamped at u₀ starts a front in the overdamped chain exactly when no stationary decaying
//     profile exists, which in the continuum (k ≫ β, k u″ = V′(u), first integral k u′²/2 = V(u) − V(0)) is
//     u₀ > u*, the first root of V(u) = V(0) above 0: u* = 2[(1 + α)/3 − √((1 + α)²/9 − α/2)];
//   - junctions: at a site joining n_in branches whose far ends are held at 1 to n_out branches at rest, the
//     fluxes k|u′| of the first integrals balance in a stationary state, n_in √(V(u_J) − V(1)) = n_out √(V(u_J)),
//     so V(u_J) = n_in² ΔV/(n_out² − n_in²); a front is blocked exactly when that level is reached below the barrier,
//     n_in² ΔV/(n_out² − n_in²) ≤ V(α) = β α³(2 − α)/12 (it always passes when n_out ≤ n_in). One front into a
//     fan-out of two is therefore blocked above the critical tilt α_c ≈ 0.374 (ΔV/V(α) = 3), while two fronts
//     into one branch always pass: below α_c the junction is an OR gate and a fan-out, above it an AND gate that
//     cannot fan out. This is the continuum of the overdamped (gradient) lattice;
//   - a linear chain with the well's curvature βα as a ground spring carries a held displacement only a short way,
//     falling by e^{−κ} per site with cosh κ = 1 + βα/(2k), where the bistable chain carries it to the end.
//
// Limits: one degree of freedom per cell (no shell, crease or beam mechanics); nearest-neighbour linear springs;
// no noise; the continuum thresholds carry a discreteness error of order β/k, and with inertia a front can pass a
// junction that blocks it statically (the thresholds above are for the overdamped lattice); a chain is used once
// and must be reset, at a cost of at least ΔV per cell (resetting is not simulated). Checks:
// tests/check_transition_waves.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include <physis/dynamics/flows.hpp>
#include <physis/mechanics/lattices.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::mechanical {

// ---- closed forms of the continuum -----------------------------------------------------------------------------------------------

// The on-site potential of physis's bistable chain at β = 1.
inline double transition_potential(double u, double alpha) { return physis::mechanics::BistableChain{1, 1, alpha, 1, 0}.potential(u); }

// u*: the smallest clamp that launches a front in the overdamped continuum (first root of V(u) = V(0) above 0).
inline double launch_threshold(double alpha) {
  if (!(alpha > 0 && alpha < 0.5)) throw std::invalid_argument("launch_threshold: 0 < alpha < 1/2");
  const double a = (1 + alpha) / 3;
  return 2 * (a - std::sqrt(a * a - alpha / 2));
}

// Whether a junction of n_in branches at 1 and n_out at rest admits a stationary blocking state (overdamped
// continuum, β = 1).
inline bool junction_blocks(double alpha, int n_in, int n_out) {
  if (n_out <= n_in) return false;
  const double dV = (1 - 2 * alpha) / 12, barrier = alpha * alpha * alpha * (2 - alpha) / 12;
  return double(n_in) * n_in * dV / (double(n_out) * n_out - double(n_in) * n_in) <= barrier;
}

// The tilt above which one front into n_out branches is blocked (bisection on α in (0, 1/2)).
inline double critical_tilt(int n_in, int n_out) {
  if (n_out <= n_in) return 0.5;
  double lo = 1e-6, hi = 0.5 - 1e-12;
  for (int k = 0; k < 200; k++) {
    const double m = 0.5 * (lo + hi);
    (junction_blocks(m, n_in, n_out) ? hi : lo) = m;
  }
  return 0.5 * (lo + hi);
}

// The decay per site of a held displacement along a linear chain of springs k with ground springs g.
inline double linear_decay(double k, double g) { return std::acosh(1 + g / (2 * k)); }

// ---- the lattice -----------------------------------------------------------------------------------------------------------------

class TransitionNetwork {
 public:
  struct Bond {
    std::size_t i, j;
    double k;
  };

  TransitionNetwork(std::size_t sites, double beta, double alpha, double mass, double damping)
      : beta_(sites, beta), alpha_(sites, alpha), ground_(sites, 0.0), m_(mass), g_(damping), u_(sites, 0.0), v_(sites, 0.0),
        held_(sites, 0), arrival_(sites, std::numeric_limits<double>::quiet_NaN()) {
    if (!(damping > 0) || mass < 0) throw std::invalid_argument("TransitionNetwork: damping > 0 and mass >= 0");
  }

  std::size_t size() const { return u_.size(); }
  void couple(std::size_t i, std::size_t j, double k) { bonds_.push_back({i, j, k}); }
  // A linear site: no bistable well, only a ground spring g (for the linear chain of comparison).
  void make_linear(std::size_t i, double ground) { beta_[i] = 0, ground_[i] = ground; }
  void set(std::size_t i, double u) { u_[i] = u; }
  void clamp(std::size_t i, double u) { u_[i] = u, v_[i] = 0, held_[i] = 1; }
  double u(std::size_t i) const { return u_[i]; }
  const std::vector<double>& displacements() const { return u_; }
  double time() const { return t_; }
  double dissipated() const { return dissipated_; }
  // The time at which u_i first rose through 1/2 (NaN if it has not).
  double arrival(std::size_t i) const { return arrival_[i]; }

  double site_force(std::size_t i, double u) const {
    return beta_[i] * u * (1 - u) * (u - alpha_[i]) - ground_[i] * u;
  }
  double site_potential(std::size_t i, double u) const {
    return beta_[i] * (u * u * u * u / 4 - (1 + alpha_[i]) * u * u * u / 3 + alpha_[i] * u * u / 2) + ground_[i] * u * u / 2;
  }

  // Kinetic, on-site and spring energy.
  double energy() const {
    double e = 0;
    for (std::size_t i = 0; i < size(); i++) e += 0.5 * m_ * v_[i] * v_[i] + site_potential(i, u_[i]);
    for (const auto& b : bonds_) e += 0.5 * b.k * (u_[b.i] - u_[b.j]) * (u_[b.i] - u_[b.j]);
    return e;
  }

  // Advance by a duration in steps of at most dt.
  void run(double duration, double dt) {
    const std::size_t n = size();
    const bool inertial = m_ > 0;
    physis::dynamics::State x(inertial ? 2 * n + 1 : n + 1);
    for (std::size_t i = 0; i < n; i++) {
      x[i] = u_[i];
      if (inertial) x[n + i] = v_[i];
    }
    x.back() = dissipated_;
    std::vector<double> force(n);
    auto field = [&](double, const physis::dynamics::State& y, physis::dynamics::State& dy) {
      for (std::size_t i = 0; i < n; i++) force[i] = site_force(i, y[i]);
      for (const auto& b : bonds_) {
        const double f = b.k * (y[b.j] - y[b.i]);
        force[b.i] += f, force[b.j] -= f;
      }
      double rate = 0;
      for (std::size_t i = 0; i < n; i++) {
        if (held_[i]) {
          dy[i] = 0;
          if (inertial) dy[n + i] = 0;
          continue;
        }
        if (inertial) {
          dy[i] = y[n + i];
          dy[n + i] = (force[i] - g_ * y[n + i]) / m_;
          rate += g_ * y[n + i] * y[n + i];
        } else {
          dy[i] = force[i] / g_;
          rate += force[i] * force[i] / g_;
        }
      }
      dy.back() = rate;
    };
    const std::size_t steps = static_cast<std::size_t>(std::ceil(duration / dt - 1e-9));
    const double h = duration / static_cast<double>(steps);
    std::vector<double> before(n);
    for (std::size_t s = 0; s < steps; s++) {
      for (std::size_t i = 0; i < n; i++) before[i] = x[i];
      physis::dynamics::rk4_step(field, t_, x, h);
      for (std::size_t i = 0; i < n; i++)
        if (std::isnan(arrival_[i]) && before[i] < 0.5 && x[i] >= 0.5) arrival_[i] = t_ + h * (0.5 - before[i]) / (x[i] - before[i]);
      t_ += h;
    }
    for (std::size_t i = 0; i < n; i++) {
      u_[i] = x[i];
      v_[i] = inertial ? x[n + i] : 0.0;
    }
    dissipated_ = x.back();
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "mechanical", d.substrate = "bistable lattice carrying transition waves";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"clamped displacement of an input site", "1 (cell travels)"}};
    d.outputs = {{"state of the output site", "1 (cell travels)"}, {"arrival time of the front", "gamma/beta"}};
    d.time_scale = g_ / std::max(beta_.front(), 1e-300);
    d.materials.materials = {{"silicone elastomer", "the cast lattice of bistable beams (Raney et al. 2016)"}};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "chain or graph of quartic bistable sites with linear springs, inertia and damping (physis bistable chain)";
    d.limits = {"one degree of freedom per cell", "no noise", "thresholds from the overdamped continuum",
                "used once: each cell must be reset at a cost of at least the energy it released"};
    return d;
  }

 private:
  std::vector<double> beta_, alpha_, ground_;
  double m_, g_;
  std::vector<double> u_, v_;
  std::vector<char> held_;
  std::vector<Bond> bonds_;
  std::vector<double> arrival_;
  double t_ = 0, dissipated_ = 0;
};

// A chain of n sites joined by springs k.
inline TransitionNetwork transition_chain(std::size_t n, double k, double beta, double alpha, double mass, double damping) {
  TransitionNetwork net(n, beta, alpha, mass, damping);
  for (std::size_t i = 0; i + 1 < n; i++) net.couple(i, i + 1, k);
  return net;
}

// A junction: n_in input branches and n_out output branches of `length` sites each, all joined at one junction
// site. Site layout: branch b occupies [b·length, (b + 1)·length), its site 0 the far end and its last site next to
// the junction; inputs first, then outputs; the junction is the last site.
struct Junction {
  TransitionNetwork network;
  std::size_t length, inputs, outputs;
  std::size_t far_end(std::size_t branch) const { return branch * length; }
  std::size_t junction() const { return (inputs + outputs) * length; }
};

inline Junction transition_junction(std::size_t n_in, std::size_t n_out, std::size_t length, double k, double beta, double alpha,
                                    double mass, double damping) {
  const std::size_t branches = n_in + n_out;
  TransitionNetwork net(branches * length + 1, beta, alpha, mass, damping);
  for (std::size_t b = 0; b < branches; b++) {
    for (std::size_t i = 0; i + 1 < length; i++) net.couple(b * length + i, b * length + i + 1, k);
    net.couple(b * length + length - 1, branches * length, k);
  }
  return {std::move(net), length, n_in, n_out};
}

// A two-input gate on a junction of two inputs and one output: input bit 1 clamps an input's far end at 1, bit 0
// at 0; the output bit is whether the output's far end has switched (u > 1/2) after the run.
inline bool junction_gate(bool a, bool b, std::size_t length, double k, double alpha, double duration, double dt) {
  auto j = transition_junction(2, 1, length, k, 1.0, alpha, 0.0, 1.0);
  j.network.clamp(j.far_end(0), a ? 1.0 : 0.0);
  j.network.clamp(j.far_end(1), b ? 1.0 : 0.0);
  j.network.run(duration, dt);
  return j.network.u(j.far_end(2)) > 0.5;
}

}  // namespace physical_computing::mechanical
