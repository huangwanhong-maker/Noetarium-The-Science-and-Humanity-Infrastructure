// *Physarum polycephalum* as a solver of paths and transport networks (substrates/living/README.md, simulator 2;
// the monograph's ch. 52 and its suite EC9).
//
// The plasmodium of the slime mould is a network of tubes through which cytoplasm streams. Tubes that carry much flow
// thicken and tubes that carry little wither, and the network that remains joins food sources by short, robust routes
// (Nakagaki, Yamada and Tóth 2000, Nature 407, 470, for the maze; Tero et al. 2010, Science 327, 439–442, for the
// network between food sources placed as the cities about Tokyo). The model is Tero, Kobayashi and Nakagaki's (2007,
// J. Theor. Biol. 244, 553–564), which is physis's adaptive network (physis/discretisation/adaptive_networks.hpp):
// Poiseuille tubes of conductivity D = π r⁴ / 8η on a graph, Kirchhoff's flow under the load of the food sources, and
// dD/dt = f(|Q|) − γ D. The monograph's model in ch. 52 is this one, so it is used and held to its exact results.
//
// What is here:
// - mazes: a maze carved by a keyed random depth-first search with some walls opened, solved by the adaptation at μ = 1,
//   which converges to the shortest path wherever it is unique (Bonifaci, Mehlhorn and Varma 2012); dead ends carry no
//   flow and wither as e^{−γt} exactly;
// - the monograph's eight-node graph of EC9 (ch. 52, Table "EC9 ledger"): its forward-Euler run reproduced to the digits
//   it prints, and what in its fault-rerouting phase is put in by hand (every off-path tube restored to 0.05 at the cut)
//   tested by running without it;
// - networks between several food sources (Tero et al. 2010): each interval one food source is the source of I₀ and the
//   others share the sink, the source drawn from a keyed stream; the network kept is measured by its cost (total
//   length), its transport (mean distance between food sources through it) and its fault tolerance (the fraction of its
//   tubes whose loss leaves every food source joined), against the minimum spanning tree of the food sources in the
//   lattice's metric and the exact minimum Steiner tree (Dreyfus and Wagner 1971; provisional here, to move to morphe);
// - the organism's scales (declared, below) and a wall-plug account of a solve against a digital shortest-path solve.
//
// State: the tubes' conductivities D_e, in units of D₀ = π r₀⁴ / 8η; time in units of the remodelling time 1/γ; flow in
// units of the food source's I₀. The declared physical scales (PhysarumScales) convert them: r₀ = 50 µm and
// η = 0.05 Pa s (inside the ranges of the monograph's ch. 52 parameter atlas, 10–150 µm and 1e−2–1e−1 Pa s), a lattice
// spacing of 1 mm, a streaming speed of 1 mm/s (ch. 52's upper value), so I₀ = u π r₀², and 1/γ = 1000 s (inside its
// 1e2–1e4 s).
//
// Noise and non-idealities: the choice of food source in each interval (keyed stream, switchable to the deterministic
// mean-square load). The peristaltic oscillation of the streaming is not modelled (the dynamics depends only on |Q|,
// so a reversed flow adapts the network alike). Integrator: physis's classical Runge–Kutta step (and forward Euler, to
// reproduce EC9), error O(h⁴).
//
// Limits: quasi-static Poiseuille flow; no growth of new tubes, no foraging front, no chemotaxis; a lattice stands for
// the agar plate; the scales are declared, not fitted to an organism; biological variability between plasmodia is not
// modelled. Checks: tests/check_physarum.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/random/stream.hpp>
#include <morphe/combinatorics/shortest_paths.hpp>
#include <physis/discretisation/adaptive_networks.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

namespace pd = physis::discretisation;

// ---- Scales ---------------------------------------------------------------------------------------------------------

struct PhysarumScales {
  double tube_radius = 50e-6;    // m; ch. 52 atlas, 10–150 µm
  double viscosity = 0.05;       // Pa s; ch. 52, 1e−2–1e−1 Pa s
  double spacing = 1e-3;         // m; the lattice's unit length (declared)
  double streaming_speed = 1e-3; // m/s; ch. 52, 1e−4–1e−3 m/s
  double remodelling_time = 1e3; // s; 1/γ, ch. 52, 1e2–1e4 s
  double density = 1050;         // kg/m³; ch. 52
  double conductivity() const { return std::numbers::pi * std::pow(tube_radius, 4) / (8 * viscosity); }  // D₀, m⁴/(Pa s)
  double source_flow() const { return streaming_speed * std::numbers::pi * tube_radius * tube_radius; }   // I₀ = u π r₀², m³/s
  // Watts per unit of the dimensionless dissipation Σ L Q² / D.
  double power() const { return source_flow() * source_flow() * spacing / conductivity(); }
  // Reynolds and Womersley numbers of a tube (ch. 52's eqs. for Re = 2ρur/η and Wo = r √(ρω/η)), ω the streaming's
  // angular frequency (ch. 52: periods 60–120 s).
  double reynolds() const { return 2 * density * streaming_speed * tube_radius / viscosity; }
  double womersley(double angular_frequency = 2 * std::numbers::pi / 60) const { return tube_radius * std::sqrt(density * angular_frequency / viscosity); }
};

// ---- Graph helpers (provisional: to move to morphe) -------------------------------------------------------------------

inline morphe::combinatorics::WeightedAdjacency adjacency_of(std::size_t n, const std::vector<pd::AdaptiveEdge>& edges, const std::vector<std::size_t>& subset = {}) {
  morphe::combinatorics::WeightedAdjacency adj(n);
  auto add = [&](std::size_t k) {
    adj[edges[k].a].push_back({edges[k].b, edges[k].length});
    adj[edges[k].b].push_back({edges[k].a, edges[k].length});
  };
  if (subset.empty())
    for (std::size_t k = 0; k < edges.size(); k++) add(k);
  else
    for (std::size_t k : subset) add(k);
  return adj;
}

// The minimum spanning tree of the terminals in the graph's shortest-path metric (Prim on the metric closure).
inline double terminal_mst_length(std::size_t n, const std::vector<pd::AdaptiveEdge>& edges, const std::vector<std::size_t>& terminals) {
  const auto adj = adjacency_of(n, edges);
  const std::size_t k = terminals.size();
  std::vector<std::vector<double>> d(k);
  for (std::size_t i = 0; i < k; i++) {
    const auto sp = morphe::combinatorics::dijkstra(adj, terminals[i]);
    for (std::size_t j = 0; j < k; j++) d[i].push_back(sp.distance[terminals[j]]);
  }
  std::vector<char> in(k, 0);
  std::vector<double> best(k, std::numeric_limits<double>::infinity());
  best[0] = 0;
  double total = 0;
  for (std::size_t it = 0; it < k; it++) {
    std::size_t u = k;
    for (std::size_t v = 0; v < k; v++)
      if (!in[v] && (u == k || best[v] < best[u])) u = v;
    in[u] = 1, total += best[u];
    for (std::size_t v = 0; v < k; v++)
      if (!in[v]) best[v] = std::min(best[v], d[u][v]);
  }
  return total;
}

// The exact minimum Steiner tree's length by Dreyfus and Wagner's dynamic programme (1971, Networks 1, 195–207):
// S(X ∪ {v}) over subsets X of the terminals, O(3^k n + 2^k n²). For k up to about 12.
inline double steiner_tree_length(std::size_t n, const std::vector<pd::AdaptiveEdge>& edges, const std::vector<std::size_t>& terminals) {
  const std::size_t k = terminals.size();
  if (k < 2) return 0;
  if (k > 14) throw std::invalid_argument("physical_computing::living::steiner_tree_length: at most 14 terminals");
  const auto all = morphe::combinatorics::floyd_warshall(adjacency_of(n, edges));
  const auto& dist = all.distance;
  const std::size_t full = (std::size_t{1} << (k - 1)) - 1;  // subsets of the first k − 1 terminals; the last is the root
  const double inf = std::numeric_limits<double>::infinity();
  std::vector<std::vector<double>> dp(full + 1, std::vector<double>(n, inf));
  for (std::size_t i = 0; i + 1 < k; i++)
    for (std::size_t v = 0; v < n; v++) dp[std::size_t{1} << i][v] = dist[terminals[i]][v];
  for (std::size_t S = 1; S <= full; S++) {
    if ((S & (S - 1)) == 0) continue;  // singletons done
    std::vector<double> g(n, inf);
    for (std::size_t sub = (S - 1) & S; sub > 0; sub = (sub - 1) & S) {
      if (sub < (S ^ sub)) continue;  // each split once
      for (std::size_t u = 0; u < n; u++) g[u] = std::min(g[u], dp[sub][u] + dp[S ^ sub][u]);
    }
    for (std::size_t v = 0; v < n; v++) {
      double best = inf;
      for (std::size_t u = 0; u < n; u++) best = std::min(best, g[u] + dist[u][v]);
      dp[S][v] = best;
    }
  }
  return dp[full][terminals[k - 1]];
}

// Whether the given edges join all the terminals.
inline bool joins(std::size_t n, const std::vector<pd::AdaptiveEdge>& edges, const std::vector<std::size_t>& subset, const std::vector<std::size_t>& terminals) {
  std::vector<std::size_t> parent(n);
  for (std::size_t v = 0; v < n; v++) parent[v] = v;
  auto find = [&](std::size_t v) {
    while (parent[v] != v) v = parent[v] = parent[parent[v]];
    return v;
  };
  for (std::size_t k : subset) parent[find(edges[k].a)] = find(edges[k].b);
  for (std::size_t t : terminals)
    if (find(t) != find(terminals[0])) return false;
  return true;
}

// ---- Mazes ------------------------------------------------------------------------------------------------------------

struct Maze {
  std::size_t width = 0, height = 0;
  std::vector<pd::AdaptiveEdge> corridors;  // between cells y·width + x, each of unit length
  std::size_t entrance = 0, exit = 0;
  std::size_t cells() const { return width * height; }
};

// A perfect maze by a keyed random depth-first search, then `openings` extra walls removed (making loops), the entrance
// at the top-left cell and the exit at the bottom-right.
inline Maze carve_maze(std::size_t width, std::size_t height, std::size_t openings, std::uint64_t seed) {
  if (width < 2 || height < 2) throw std::invalid_argument("physical_computing::living::carve_maze: at least 2 × 2 cells");
  Maze m;
  m.width = width, m.height = height;
  const std::size_t n = width * height;
  calx::random::Stream r(seed, 0x6d617a65u, 0, 0);
  std::vector<char> seen(n, 0);
  std::vector<std::size_t> stack{0};
  seen[0] = 1;
  std::vector<std::pair<std::size_t, std::size_t>> carved;
  auto neighbours = [&](std::size_t c) {
    std::vector<std::size_t> out;
    const std::size_t x = c % width, y = c / width;
    if (x > 0) out.push_back(c - 1);
    if (x + 1 < width) out.push_back(c + 1);
    if (y > 0) out.push_back(c - width);
    if (y + 1 < height) out.push_back(c + width);
    return out;
  };
  while (!stack.empty()) {
    const std::size_t c = stack.back();
    std::vector<std::size_t> open;
    for (std::size_t d : neighbours(c))
      if (!seen[d]) open.push_back(d);
    if (open.empty()) {
      stack.pop_back();
      continue;
    }
    const std::size_t d = open[r.below(open.size())];
    seen[d] = 1;
    carved.push_back({std::min(c, d), std::max(c, d)});
    stack.push_back(d);
  }
  // Walls still standing, then some of them opened.
  std::vector<std::pair<std::size_t, std::size_t>> walls;
  for (std::size_t c = 0; c < n; c++)
    for (std::size_t d : neighbours(c))
      if (c < d && std::find(carved.begin(), carved.end(), std::pair{c, d}) == carved.end()) walls.push_back({c, d});
  for (std::size_t i = 0; i < openings && !walls.empty(); i++) {
    const std::size_t j = r.below(walls.size());
    carved.push_back(walls[j]);
    walls.erase(walls.begin() + static_cast<std::ptrdiff_t>(j));
  }
  for (const auto& [a, b] : carved) m.corridors.push_back({a, b, 1.0});
  m.entrance = 0, m.exit = n - 1;
  return m;
}

// ---- The organism on a graph ------------------------------------------------------------------------------------------

class Physarum {
 public:
  Physarum(std::size_t vertices, std::vector<pd::AdaptiveEdge> edges, pd::AdaptationResponse response, double decay = 1, PhysarumScales scales = {})
      : net_(vertices, std::move(edges), std::move(response), decay), scales_(scales) {}

  pd::AdaptiveNetwork& network() { return net_; }
  const pd::AdaptiveNetwork& network() const { return net_; }
  const PhysarumScales& scales() const { return scales_; }

  // The share of the source's flow carried by a path: the mean |Q| over its edges, in units of I₀ (EC9's measure).
  double path_share(const std::vector<std::size_t>& path, double current = 1) const {
    const auto F = net_.flows();
    double s = 0;
    for (std::size_t e : path) s += std::fabs(F.flow[0][e]);
    return s / (static_cast<double>(path.size()) * current);
  }
  // The edges carrying at least `fraction` of the current.
  std::vector<std::size_t> carrying(double current = 1, double fraction = 0.5) const {
    const auto F = net_.flows();
    std::vector<std::size_t> out;
    for (std::size_t e = 0; e < net_.edges().size(); e++)
      if (F.magnitude[e] >= fraction * current) out.push_back(e);
    return out;
  }
  // Hydraulic power now, W, from the dimensionless dissipation and the declared scales.
  double hydraulic_power() const { return scales_.power() * net_.flows().dissipation; }

  // A wall-plug account of one solve lasting `dimensionless_time` remodelling times, against a digital solve of
  // `digital_joules` (declared by the caller with its source). The substrate's terms: the core is the hydraulic work of
  // the streaming over the solve (model); the drive, the metabolic power that drives it (declared: the hydraulic work
  // at an efficiency, ch. 52's statement that viscous power is under 0.1% of the organism's dissipation, taken as 1e−3);
  // control, an incubator and a camera at `instrument_watts` (ch. 52: about 5 W); conversion, reading the network from
  // images (declared within control); memory and cooling, none beyond the incubator. Consumables (agar, oats) are
  // left missing: no figure is known here, and the account says so.
  computer::WallPlugAccount wallplug(double dimensionless_time, double instrument_watts = 5.0) const {
    const double seconds = dimensionless_time * scales_.remodelling_time;
    const double core = hydraulic_power() * seconds;
    computer::WallPlugAccount a(1.0, 1.0);
    a.add({"viscous streaming over the solve", computer::Boundary::core, core, computer::Basis::derived, "Poiseuille dissipation at the declared scales"});
    a.add({"metabolism driving the streaming", computer::Boundary::drive, core / 1e-3, computer::Basis::declared,
           "ch. 52: viscous power under 0.1% of the organism's dissipation"});
    a.add({"incubator and camera", computer::Boundary::control, instrument_watts * seconds, computer::Basis::declared, "ch. 52: P_inc + P_host about 5 W"});
    a.add({"reading the network from images", computer::Boundary::conversion, 0.0, computer::Basis::declared, "counted within the camera's power"});
    a.add({"no memory traffic", computer::Boundary::memory_io, 0.0, computer::Basis::declared, "the network is its own memory"});
    a.add({"no cooling beyond the incubator", computer::Boundary::cooling, 0.0, computer::Basis::declared, "room temperature"});
    return a;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "Physarum polycephalum (adaptive tube network)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"food sources' flow (injection at vertices)", "m^3/s"}, {"cut tubes", "edge"}};
    d.outputs = {{"tube conductivities", "m^4/(Pa s)"}, {"network kept (tubes above a threshold)", "edge set"}};
    d.time_scale = scales_.remodelling_time;
    d.power = 0;  // the organism's metabolic power is not modelled
    d.materials.materials = {{"Physarum polycephalum plasmodium", "the computer"}, {"agar", "the substrate"}, {"oat flakes", "food sources"}, {"water", "humidity"}};
    d.materials.hazards = {"none known for the organism (non-pathogenic slime mould)"};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.model = "Tero, Kobayashi and Nakagaki (2007) adaptive Poiseuille network on physis::discretisation::AdaptiveNetwork";
    d.limits = {"quasi-static flow, no peristalsis", "no growth of new tubes or foraging front", "declared scales, not fitted",
                "no variability between plasmodia"};
    return d;
  }

 private:
  pd::AdaptiveNetwork net_;
  PhysarumScales scales_;
};

// ---- The monograph's EC9 graph ----------------------------------------------------------------------------------------

// Eight vertices, thirteen edges (ch. 52, EC9): corridors A = (0,1,4,7) of edges 0–2, length 1 each; B = (0,2,5,7) of
// edges 3–5, length 1.2; C = (0,3,6,7) of edges 6–8, length 1.8; bridges 9–12.
inline std::vector<pd::AdaptiveEdge> ec9_edges() {
  return {{0, 1, 1.0}, {1, 4, 1.0}, {4, 7, 1.0}, {0, 2, 1.2}, {2, 5, 1.2}, {5, 7, 1.2}, {0, 3, 1.8},
          {3, 6, 1.8}, {6, 7, 1.8}, {1, 2, 1.5}, {2, 3, 1.5}, {4, 5, 1.4}, {5, 6, 1.4}};
}

struct Ec9Run {
  double share_a_before = 0, share_b_after = 0;
  std::vector<double> conductivity_before, conductivity_after;
};

// EC9's protocol: saturating law μ = 1.4, γ = 0.5, all tubes 0.5, I₀ = 1 from 0 to 7, 400 steps of 0.05 with the floor
// 1e−6; then edge (1,4) held at 1e−8, the floor lowered to 1e−8, and 500 more steps. `euler` steps as EC9 does (forward
// Euler), else by Runge–Kutta; `restore` lifts every tube to at least 0.05 at the cut, as EC9 does by hand.
inline Ec9Run run_ec9(bool euler, bool restore, double phase2_steps = 500) {
  Physarum p(8, ec9_edges(), pd::saturating_response(1.4), 0.5);
  auto& n = p.network();
  n.set_floor(1e-6);
  n.set_source_sink(0, 7, 1.0);
  n.set_conductivity(std::vector<double>(13, 0.5));
  for (int i = 0; i < 400; i++) euler ? n.step_euler(0.05) : n.step(0.05);
  Ec9Run out;
  out.share_a_before = p.path_share({0, 1, 2});
  out.conductivity_before = n.conductivity();
  n.set_floor(1e-8);
  if (restore) {
    auto D = n.conductivity();
    for (double& x : D) x = std::max(x, 0.05);
    n.set_conductivity(D);
  }
  n.hold(1, 1e-8);
  for (int i = 0; i < static_cast<int>(phase2_steps); i++) euler ? n.step_euler(0.05) : n.step(0.05);
  out.share_b_after = p.path_share({3, 4, 5});
  out.conductivity_after = n.conductivity();
  return out;
}

// ---- Networks between food sources (Tero et al. 2010) ----------------------------------------------------------------

// A square lattice with diagonals, `side` × `side` vertices of unit spacing (diagonals √2).
inline std::vector<pd::AdaptiveEdge> plate_lattice(std::size_t side) {
  std::vector<pd::AdaptiveEdge> e;
  for (std::size_t y = 0; y < side; y++)
    for (std::size_t x = 0; x < side; x++) {
      const std::size_t v = y * side + x;
      if (x + 1 < side) e.push_back({v, v + 1, 1.0});
      if (y + 1 < side) e.push_back({v, v + side, 1.0});
      if (x + 1 < side && y + 1 < side) e.push_back({v, v + side + 1, std::sqrt(2.0)});
      if (x > 0 && y + 1 < side) e.push_back({v, v + side - 1, std::sqrt(2.0)});
    }
  return e;
}

struct ForagingNetwork {
  std::vector<std::size_t> kept;  // tubes above the threshold
  double cost = 0;                // their total length
  double mst = 0, steiner = 0;    // the food sources' minimum spanning tree in the lattice metric, the minimum Steiner tree
  double transport = 0;           // mean distance between food sources through the kept network over that through the lattice
  double fault_tolerance = 0;     // the fraction of kept tubes whose loss leaves every food source joined
  bool joined = false;
};

// Runs the foraging protocol for `duration` remodelling times: each step of h one food source (drawn from the keyed
// stream) is the source of I₀ and the others the sinks of I₀/(K − 1) each; the saturating law at exponent μ, γ = 1.
inline ForagingNetwork forage(std::size_t n, const std::vector<pd::AdaptiveEdge>& edges, const std::vector<std::size_t>& food, double current, double mu,
                              double duration, double h, std::uint64_t seed, double threshold = 1e-3) {
  Physarum p(n, edges, pd::saturating_response(mu), 1.0);
  auto& net = p.network();
  net.set_floor(1e-12);
  net.set_conductivity(std::vector<double>(edges.size(), 0.5));
  calx::random::Stream r(seed, 0x666f6f64u, 0, 0);
  const std::size_t K = food.size();
  const auto steps = static_cast<std::size_t>(std::ceil(duration / h));
  for (std::size_t s = 0; s < steps; s++) {
    const std::size_t src = r.below(K);
    std::vector<double> I(n, 0.0);
    for (std::size_t i = 0; i < K; i++) I[food[i]] = i == src ? current : -current / static_cast<double>(K - 1);
    net.set_load(I);
    net.step(h);
  }
  ForagingNetwork out;
  const auto& D = net.conductivity();
  const double top = *std::max_element(D.begin(), D.end());
  for (std::size_t k = 0; k < edges.size(); k++)
    if (D[k] > threshold * top) out.kept.push_back(k), out.cost += edges[k].length;
  out.mst = terminal_mst_length(n, edges, food);
  out.steiner = steiner_tree_length(n, edges, food);
  out.joined = joins(n, edges, out.kept, food);
  if (out.joined) {
    const auto full = adjacency_of(n, edges), kept = adjacency_of(n, edges, out.kept);
    double a = 0, b = 0;
    for (std::size_t i = 0; i < K; i++) {
      const auto sk = morphe::combinatorics::dijkstra(kept, food[i]), sf = morphe::combinatorics::dijkstra(full, food[i]);
      for (std::size_t j = i + 1; j < K; j++) a += sk.distance[food[j]], b += sf.distance[food[j]];
    }
    out.transport = a / b;
    std::size_t tolerated = 0;
    for (std::size_t i = 0; i < out.kept.size(); i++) {
      std::vector<std::size_t> without = out.kept;
      without.erase(without.begin() + static_cast<std::ptrdiff_t>(i));
      if (joins(n, edges, without, food)) tolerated++;
    }
    out.fault_tolerance = static_cast<double>(tolerated) / static_cast<double>(out.kept.size());
  }
  return out;
}

}  // namespace physical_computing::living
