// Mycelium: a network that grows, thickens where it carries and withers where it does not, and that carries
// electrical spikes (substrates/living/README.md, simulator 1; the monograph's ch. 52).
//
// What is here, each a declared model:
// - Growth. Hyphal tips walk on a square lattice standing for the substrate: from an inoculum, each tip steps forward,
//   turns left or right with probability p_turn, branches with probability p_branch (a new tip at right angles), stops
//   at the edge of the plate, and fuses with the hypha it meets (anastomosis), which closes a loop. The walk is drawn
//   from a keyed stream. It is the least lattice model of a branching, fusing colony (in the spirit of the lattice
//   models of fungal growth reviewed by Boswell and Davidson 2012, Fungal Biology Reviews 26, 30–38), not a fit to a
//   species.
// - Pruning by use. The grown network then adapts as a transport network carrying nutrient from the inoculum to food
//   baits, by the same law as Physarum (physis/discretisation/adaptive_networks.hpp; the use of Tero's law for
//   cord-forming fungi is Bebber et al. 2007, Proc. R. Soc. B 274, 2307–2315): each bait is one load, the inoculum its
//   source, and the conductances follow dD/dt = f(q) − γD with q the root mean square of the loads' flows. Cords that
//   carry thicken; the rest fall to the floor and are pruned.
// - Spikes. FitzHugh–Nagumo units (FitzHugh 1961, Biophys. J. 1, 445–466; Nagumo, Arimoto and Yoshizawa 1962,
//   Proc. IRE 50, 2061–2070) at the vertices, coupled along the hyphae,
//     v_i' = v_i − v_i³/3 − w_i + I + Σ_j g_ij (v_j − v_i),   w_i' = ε (v_i + a − b w_i),
//   the model the README plans after Adamatzky's simulations; the spiking of real mycelium (Adamatzky 2022, R. Soc.
//   Open Sci. 9, 211926) is empirical and is not fitted here. Exact anchors: in the limit ε → 0 a unit at rest fires
//   exactly when a kick takes v past the middle branch of the cubic nullcline; on a chain the front into the rest state
//   travels at c = √(gΔx²/6) (u₁ + u₃ − 2u₂), u₁ < u₂ < u₃ the roots of v − v³/3 = w_rest (the travelling wave of the
//   cubic bistable equation, McKean 1970, Adv. Math. 4, 209–223), which a pulse approaches as ε → 0.
// - A volatile memristor (after the mycelial memristors of LaRocco et al. 2025, PLOS ONE, to be checked): conductance
//   G = G₀ + G₁ s with s' = (α|V| − s)/τ, a memristive system in Chua and Kang's sense (1976, Proc. IEEE 64, 209–223).
//   Its fingerprints (Adhikari et al. 2013, IEEE Trans. Circuits Syst. I 60, 3008–3021): the loop of I against V is
//   pinched at the origin (here by construction, I = G V), and its lobes shrink as the frequency rises; being volatile,
//   they shrink too as it falls.
//
// State and parameters: the lattice spacing is the unit of length; conductivities in units of D₀ and time in units of
// 1/γ, as in physarum.hpp; the units' time unit is declared (default 60 s, illustrative, not fitted), voltages
// dimensionless (the FitzHugh–Nagumo variables). The memristor's G in S, V in V, τ in s, declared.
//
// Noise: the growth's walk (keyed stream). The spikes and the adaptation are deterministic. Integrators: classical
// Runge–Kutta for the units and the memristor (error O(h⁴)), physis's for the adaptation.
//
// Limits: a lattice, not a continuous plate; no nutrient field or translocation of resources driving growth; growth and
// pruning in sequence, not together; the spiking model is a stand-in with no claim on the mechanism of fungal action
// potentials; the memristor's law is phenomenological. Checks: tests/check_mycelium.cpp.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

#include <calx/random/stream.hpp>
#include <physis/discretisation/adaptive_networks.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// ---- Growth on a lattice -------------------------------------------------------------------------------------------

struct GrownMycelium {
  std::size_t side = 0;                                     // the lattice is side × side; vertex = row · side + column
  std::vector<std::size_t> vertices;                        // lattice vertices reached
  std::vector<std::pair<std::size_t, std::size_t>> hyphae;  // lattice edges grown
  std::size_t fusions = 0, branchings = 0;
  // Edges as AdaptiveEdges over the reached vertices renumbered 0..n−1, and the renumbering.
  std::pair<std::vector<physis::discretisation::AdaptiveEdge>, std::map<std::size_t, std::size_t>> graph() const {
    std::map<std::size_t, std::size_t> index;
    for (std::size_t i = 0; i < vertices.size(); i++) index[vertices[i]] = i;
    std::vector<physis::discretisation::AdaptiveEdge> e;
    for (const auto& [a, b] : hyphae) e.push_back({index.at(a), index.at(b), 1.0});
    return {e, index};
  }
  std::size_t cycle_rank() const { return hyphae.size() + 1 - vertices.size(); }  // connected by construction
};

inline GrownMycelium grow_mycelium(std::size_t side, std::size_t steps, double p_turn, double p_branch, std::uint64_t seed) {
  if (side < 3) throw std::invalid_argument("grow_mycelium: a lattice of at least 3 × 3");
  GrownMycelium m;
  m.side = side;
  calx::random::Stream r(seed, 52, 1, 0);
  const int dr[4] = {-1, 0, 1, 0}, dc[4] = {0, 1, 0, -1};
  std::vector<char> reached(side * side, 0);
  std::set<std::pair<std::size_t, std::size_t>> grown;
  struct Tip {
    std::size_t v;
    int heading;
  };
  const std::size_t centre = (side / 2) * side + side / 2;
  reached[centre] = 1;
  m.vertices.push_back(centre);
  std::vector<Tip> tips{{centre, 0}, {centre, 1}, {centre, 2}, {centre, 3}};
  auto add_edge = [&](std::size_t a, std::size_t b) {
    const auto key = std::minmax(a, b);
    if (grown.insert({key.first, key.second}).second) m.hyphae.push_back({key.first, key.second});
  };
  for (std::size_t s = 0; s < steps && !tips.empty(); s++) {
    std::vector<Tip> next;
    for (Tip t : tips) {
      if (r.uniform() < p_turn) t.heading = (t.heading + (r.uniform() < 0.5 ? 1 : 3)) % 4;
      const long row = static_cast<long>(t.v / side) + dr[t.heading], col = static_cast<long>(t.v % side) + dc[t.heading];
      if (row < 0 || col < 0 || row >= static_cast<long>(side) || col >= static_cast<long>(side)) continue;  // the plate's edge
      const std::size_t w = static_cast<std::size_t>(row) * side + static_cast<std::size_t>(col);
      const auto key = std::minmax(t.v, w);
      if (grown.count({key.first, key.second})) continue;  // grows back along itself: stops
      add_edge(t.v, w);
      if (reached[w]) {
        m.fusions++;  // anastomosis: the tip fuses and stops
        continue;
      }
      reached[w] = 1;
      m.vertices.push_back(w);
      next.push_back({w, t.heading});
      if (r.uniform() < p_branch) {
        m.branchings++;
        next.push_back({w, (t.heading + (r.uniform() < 0.5 ? 1 : 3)) % 4});
      }
    }
    tips.swap(next);
  }
  return m;
}

// Prunes a grown mycelium by use: inoculum to baits, each bait a load of unit current, the saturating law at exponent mu
// with γ = 1, from conductivities `d0`, for `duration` at step h. Returns the network.
inline physis::discretisation::AdaptiveNetwork prune_by_use(const GrownMycelium& m, std::size_t inoculum, const std::vector<std::size_t>& baits, double mu,
                                                            double duration, double h, double d0 = 0.5) {
  auto [edges, index] = m.graph();
  physis::discretisation::AdaptiveNetwork net(m.vertices.size(), edges, physis::discretisation::saturating_response(mu), 1.0);
  std::vector<physis::discretisation::NetworkLoad> loads;
  for (std::size_t b : baits) {
    std::vector<double> I(m.vertices.size(), 0.0);
    I[index.at(inoculum)] = 1.0, I[index.at(b)] = -1.0;
    loads.push_back({I, 1.0});
  }
  net.set_loads(loads);
  net.set_floor(1e-12);
  net.set_conductivity(std::vector<double>(edges.size(), d0));
  net.run(duration, h);
  return net;
}

// ---- Spikes: FitzHugh–Nagumo units on a graph ----------------------------------------------------------------------

struct FitzHughNagumoUnit {
  double a = 0.7, b = 0.8, epsilon = 0.08, current = 0;
  // The rest: v − v³/3 − w + I = 0 with w = (v + a)/b, by Newton from v = −1.2 (one rest for these parameters).
  std::pair<double, double> rest() const {
    double v = -1.2;
    for (int i = 0; i < 100; i++) {
      const double f = v - v * v * v / 3 - (v + a) / b + current, fp = 1 - v * v - 1 / b;
      const double dv = f / fp;
      v -= dv;
      if (std::fabs(dv) < 1e-15) break;
    }
    return {v, (v + a) / b};
  }
  // The roots u₁ < u₂ < u₃ of v − v³/3 − w + I = 0 at w = w_rest (u₁ is the rest).
  std::array<double, 3> nullcline_roots() const {
    const auto [vr, wr] = rest();
    // v³ − 3v + 3(w − I) = 0 has the root vr; the quotient v² + vr v + (vr² − 3) gives the others.
    const double disc = vr * vr - 4 * (vr * vr - 3);
    const double r1 = (-vr - std::sqrt(disc)) / 2, r2 = (-vr + std::sqrt(disc)) / 2;
    std::array<double, 3> u{vr, r1, r2};
    std::sort(u.begin(), u.end());
    (void)wr;
    return u;
  }
  // The speed of the front into the rest on a chain of spacing dx and coupling g (continuum D = g dx²), as ε → 0.
  double front_speed(double g, double dx) const {
    const auto u = nullcline_roots();
    return std::sqrt(g * dx * dx / 6) * (u[0] + u[2] - 2 * u[1]);
  }
};

class ExcitableNetwork {
 public:
  // edges: (i, j, g_ij).
  ExcitableNetwork(std::size_t vertices, std::vector<std::tuple<std::size_t, std::size_t, double>> edges, FitzHughNagumoUnit unit)
      : n_(vertices), edges_(std::move(edges)), unit_(unit), v_(vertices), w_(vertices) {
    const auto [vr, wr] = unit_.rest();
    std::fill(v_.begin(), v_.end(), vr);
    std::fill(w_.begin(), w_.end(), wr);
  }
  std::vector<double>& v() { return v_; }
  std::vector<double>& w() { return w_; }
  const std::vector<double>& v() const { return v_; }
  const FitzHughNagumoUnit& unit() const { return unit_; }
  // Holds vertex i's v at `value` (a clamp standing for a stimulating electrode) while `on`.
  void clamp(std::size_t i, double value) { clamps_.push_back({i, value}); }
  void release_clamps() { clamps_.clear(); }

  void step(double h) {
    const std::size_t n = n_;
    std::vector<double> y(2 * n), k1(2 * n), k2(2 * n), k3(2 * n), k4(2 * n), t(2 * n);
    for (std::size_t i = 0; i < n; i++) y[i] = v_[i], y[n + i] = w_[i];
    auto f = [&](const std::vector<double>& z, std::vector<double>& dz) {
      for (std::size_t i = 0; i < n; i++) {
        const double v = z[i], w = z[n + i];
        dz[i] = v - v * v * v / 3 - w + unit_.current;
        dz[n + i] = unit_.epsilon * (v + unit_.a - unit_.b * w);
      }
      for (const auto& [a, b, g] : edges_) {
        const double c = g * (z[b] - z[a]);
        dz[a] += c, dz[b] -= c;
      }
      for (const auto& [i, value] : clamps_) dz[i] = 0;
    };
    f(y, k1);
    for (std::size_t i = 0; i < 2 * n; i++) t[i] = y[i] + 0.5 * h * k1[i];
    f(t, k2);
    for (std::size_t i = 0; i < 2 * n; i++) t[i] = y[i] + 0.5 * h * k2[i];
    f(t, k3);
    for (std::size_t i = 0; i < 2 * n; i++) t[i] = y[i] + h * k3[i];
    f(t, k4);
    for (std::size_t i = 0; i < 2 * n; i++) y[i] += h / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
    for (std::size_t i = 0; i < n; i++) v_[i] = y[i], w_[i] = y[n + i];
    for (const auto& [i, value] : clamps_) v_[i] = value;
    time_ += h;
  }
  // Runs for `duration`; records for each vertex the first time v crosses `level` upwards (NaN if never).
  std::vector<double> arrivals(double duration, double h, double level = 0.0) {
    std::vector<double> first(n_, std::nan(""));
    const auto steps = static_cast<std::size_t>(std::llround(duration / h));
    for (std::size_t s = 0; s < steps; s++) {
      const auto before = v_;
      step(h);
      for (std::size_t i = 0; i < n_; i++)
        if (std::isnan(first[i]) && before[i] < level && v_[i] >= level)
          first[i] = time_ - h + h * (level - before[i]) / (v_[i] - before[i]);
    }
    return first;
  }
  double time() const { return time_; }

 private:
  std::size_t n_;
  std::vector<std::tuple<std::size_t, std::size_t, double>> edges_;
  FitzHughNagumoUnit unit_;
  std::vector<double> v_, w_;
  std::vector<std::pair<std::size_t, double>> clamps_;
  double time_ = 0;
};

// Whether a single unit at rest fires (v passes 1) after its v is kicked by `kick`, within `duration`.
inline bool fires(const FitzHughNagumoUnit& u, double kick, double duration, double h) {
  ExcitableNetwork net(1, {}, u);
  net.v()[0] += kick;
  const auto steps = static_cast<std::size_t>(std::llround(duration / h));
  for (std::size_t s = 0; s < steps; s++) {
    net.step(h);
    if (net.v()[0] > 1.0) return true;
  }
  return false;
}
// The least kick that fires, by bisection on [0, 3].
inline double firing_threshold(const FitzHughNagumoUnit& u, double duration, double h, double tolerance = 1e-6) {
  double lo = 0, hi = 3;
  while (hi - lo > tolerance) {
    const double mid = 0.5 * (lo + hi);
    (fires(u, mid, duration, h) ? hi : lo) = mid;
  }
  return 0.5 * (lo + hi);
}

// ---- A volatile memristor ------------------------------------------------------------------------------------------

struct VolatileMemristor {
  double g0 = 1e-6, g1 = 1e-5;  // S (declared)
  double alpha = 1.0;          // V⁻¹ (declared)
  double tau = 1.0;            // s (declared)
  // Drives V(t) = V₀ sin(ωt) from s = 0 for `cycles` periods, RK4 with `per_cycle` steps, and measures the last period's
  // loop of I against V: `lobe`, the area ∮ I dV of the half-period with V ≥ 0 (A V; a closed loop of its own, pinched
  // at the origin since I = G V); `net`, the signed area of the whole period. With a drive symmetric in sign the lobes
  // are images of each other under (V, I) ↦ (−V, −I), which keeps orientation, so |net| = 2 lobe.
  struct Loop {
    double lobe = 0, net = 0;
  };
  Loop loop(double v0, double omega, int cycles = 20, int per_cycle = 2000) const {
    const double period = 2 * M_PI / omega, h = period / per_cycle;
    double s = 0, t = 0, first = 0, second = 0;
    auto rate = [&](double tt, double ss) { return (alpha * std::fabs(v0 * std::sin(omega * tt)) - ss) / tau; };
    for (int c = 0; c < cycles; c++)
      for (int k = 0; k < per_cycle; k++) {
        const double v_before = v0 * std::sin(omega * t), i_before = (g0 + g1 * s) * v_before;
        const double k1 = rate(t, s), k2 = rate(t + h / 2, s + h / 2 * k1), k3 = rate(t + h / 2, s + h / 2 * k2), k4 = rate(t + h, s + h * k3);
        s += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
        t += h;
        const double v = v0 * std::sin(omega * t), i = (g0 + g1 * s) * v;
        if (c == cycles - 1) (k < per_cycle / 2 ? first : second) += 0.5 * (i + i_before) * (v - v_before);
      }
    return {std::fabs(first), first + second};
  }
};

inline runtime::TargetDescription describe_mycelium() {
  runtime::TargetDescription d;
  d.family = "living", d.substrate = "fungal mycelium (growing transport network, spiking, memristive)";
  d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
  d.inputs = {{"food baits (nutrient sources at vertices)", "vertex"}, {"electrical stimulation at a vertex", "V"}};
  d.outputs = {{"cords kept (conductivities)", "edge set"}, {"spike arrival times", "s"}, {"current through a mycelial memristor", "A"}};
  d.time_scale = 86400;  // growth and pruning over days (declared)
  d.power = 0;
  d.materials.materials = {{"fungal mycelium", "the computer"}, {"lignocellulosic substrate (wood chips, grain)", "food"}, {"water", "humidity"},
                           {"copper", "electrodes for reading spikes"}};
  d.materials.hazards = {"spores (containment)"};
  d.materials.reuse = computer::Reuse::degrades_with_use;
  d.materials.end_of_life = computer::EndOfLife::biodegradable;
  d.model = "keyed lattice growth with branching and anastomosis; pruning by Tero's law on physis::discretisation::AdaptiveNetwork; FitzHugh–Nagumo units "
            "on the hyphal graph; a volatile memristive system";
  d.limits = {"lattice growth, not fitted to a species", "growth and pruning in sequence", "the spiking model is a stand-in, not a mechanism",
              "phenomenological memristor"};
  return d;
}

}  // namespace physical_computing::living
