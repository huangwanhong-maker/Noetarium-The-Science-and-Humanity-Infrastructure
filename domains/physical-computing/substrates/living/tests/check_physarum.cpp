// Checks of Physarum as a solver of paths and networks (physarum.hpp).
//
// - A 7 × 7 maze with six walls opened, whose shortest path is unique: at μ = 1 the tubes carrying half the current
//   or more are exactly morphe's Dijkstra path, and p_s − p_t equals its length (relative 1e−6; Bonifaci, Mehlhorn and
//   Varma 2012).
// - A dead end of the maze carries no flow and withers as e^{−γt} (relative 1e−6 over t = 10 at h = 0.05; the
//   Runge–Kutta step's relative error is n h⁵/120 ≈ 5e−7).
// - EC9 reproduced: forward Euler as EC9 steps gives the shares it prints, 0.962505 on corridor A before the cut and
//   0.999987 on corridor B after it (within 5e−7, the printed rounding).
// - EC9's share before the cut is a transient: run on to t = 100, corridor A carries the whole current (1e−6) and its
//   tubes stand at D* = f(1)/γ = 1 (1e−9).
// - EC9 without the hand-restored baseline: with no tube lifted to 0.05 at the cut, corridor B still takes the whole
//   flow (share > 0.9999 after the same 500 steps): the fixed source current reroutes the flow by itself.
// - Dreyfus and Wagner's Steiner tree equals brute force (minimum spanning trees over every set of Steiner vertices)
//   on three random graphs of 9 vertices with 4 terminals (1e−12).
// - Foraging (Tero et al. 2010) on a 7 × 7 plate with six food sources: every network kept joins them and costs at
//   least the minimum Steiner tree; at low flux (I₀ = 0.3) it is a tree (fault tolerance 0) within 10% of the Steiner
//   length; at high flux (I₀ = 10) its fault tolerance is at least 0.9 and its transport better than at low flux.
// - Scales: the declared tube is laminar and quasi-static (Re and Wo below 1e−2, as ch. 52 states).
// - Wall-plug: against a digital solve of 1e−6 J (ch. 52's figure) the ratio is below 1e−9, control dominates, the core's
//   share is below 1e−6, and the consumables are reported missing.
// - Materials: biodegradable, no critical raw material.

#include <physical_computing/living/physarum.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <set>

using namespace physical_computing;
using namespace physical_computing::living;
namespace pd = physis::discretisation;

namespace {

double shortest(std::size_t n, const std::vector<pd::AdaptiveEdge>& e, std::size_t s, std::size_t t, std::size_t skip, std::vector<std::size_t>* path) {
  morphe::combinatorics::WeightedAdjacency adj(n);
  for (std::size_t k = 0; k < e.size(); k++)
    if (k != skip) adj[e[k].a].push_back({e[k].b, e[k].length}), adj[e[k].b].push_back({e[k].a, e[k].length});
  const auto sp = morphe::combinatorics::dijkstra(adj, s);
  if (path) {
    path->clear();
    const auto p = sp.path_to(t);
    for (std::size_t i = 0; i + 1 < p.size(); i++)
      for (std::size_t k = 0; k < e.size(); k++)
        if ((e[k].a == p[i] && e[k].b == p[i + 1]) || (e[k].b == p[i] && e[k].a == p[i + 1])) {
          path->push_back(k);
          break;
        }
    std::sort(path->begin(), path->end());
  }
  return sp.distance[t];
}

double brute_steiner(std::size_t n, const std::vector<pd::AdaptiveEdge>& e, const std::vector<std::size_t>& terminals) {
  std::vector<std::size_t> others;
  for (std::size_t v = 0; v < n; v++)
    if (std::find(terminals.begin(), terminals.end(), v) == terminals.end()) others.push_back(v);
  double best = INFINITY;
  for (std::size_t mask = 0; mask < (std::size_t{1} << others.size()); mask++) {
    std::vector<char> in(n, 0);
    for (std::size_t t : terminals) in[t] = 1;
    for (std::size_t i = 0; i < others.size(); i++)
      if (mask >> i & 1) in[others[i]] = 1;
    // Kruskal on the induced subgraph.
    std::vector<std::size_t> order(e.size());
    for (std::size_t k = 0; k < e.size(); k++) order[k] = k;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return e[a].length < e[b].length; });
    std::vector<std::size_t> parent(n);
    for (std::size_t v = 0; v < n; v++) parent[v] = v;
    auto find = [&](std::size_t v) {
      while (parent[v] != v) v = parent[v] = parent[parent[v]];
      return v;
    };
    double len = 0;
    for (std::size_t k : order)
      if (in[e[k].a] && in[e[k].b] && find(e[k].a) != find(e[k].b)) parent[find(e[k].a)] = find(e[k].b), len += e[k].length;
    bool ok = true;
    std::size_t root = n;
    for (std::size_t v = 0; v < n; v++)
      if (in[v]) {
        if (root == n) root = find(v);
        ok = ok && find(v) == root;
      }
    if (ok) best = std::min(best, len);
  }
  return best;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // A maze with a unique shortest path.
  {
    Maze m;
    std::vector<std::size_t> path;
    double L = 0;
    for (std::uint64_t seed = 1; seed < 200; seed++) {
      m = carve_maze(7, 7, 6, seed);
      L = shortest(m.cells(), m.corridors, m.entrance, m.exit, static_cast<std::size_t>(-1), &path);
      double second = INFINITY;
      for (std::size_t e : path) second = std::min(second, shortest(m.cells(), m.corridors, m.entrance, m.exit, e, nullptr));
      if (second > L + 1.5) break;  // unique (on a grid every other path is at least 2 longer)
    }
    Physarum p(m.cells(), m.corridors, pd::power_response(1.0), 1.0);
    p.network().set_source_sink(m.entrance, m.exit, 1.0);
    p.network().run(400.0, 0.2);
    auto carry = p.carrying(1.0, 0.5);
    std::sort(carry.begin(), carry.end());
    s.require("maze: the tubes carrying the flow are Dijkstra's path", carry == path, std::to_string(carry.size()) + " tubes, path of " + std::to_string(path.size()));
    const auto F = p.network().flows();
    s.check("maze: p_s − p_t equals the shortest path's length", (F.potential[0][m.entrance] - F.potential[0][m.exit]) / L - 1.0, 1e-6);

    // A dead end: a cell of degree one other than the entrance and the exit.
    std::vector<std::size_t> degree(m.cells(), 0);
    for (const auto& c : m.corridors) degree[c.a]++, degree[c.b]++;
    std::size_t dead = m.corridors.size();
    for (std::size_t k = 0; k < m.corridors.size() && dead == m.corridors.size(); k++) {
      const auto& c = m.corridors[k];
      for (std::size_t v : {c.a, c.b})
        if (degree[v] == 1 && v != m.entrance && v != m.exit) dead = k;
    }
    Physarum q(m.cells(), m.corridors, pd::power_response(1.0), 1.0);
    q.network().set_source_sink(m.entrance, m.exit, 1.0);
    q.network().run(10.0, 0.05);
    s.require("maze: a dead end exists", dead < m.corridors.size());
    s.check("maze: a dead end withers as e^{−γt}", q.network().conductivity()[dead] / std::exp(-10.0) - 1.0, 1e-6);
  }

  // EC9.
  {
    const auto e = run_ec9(true, true);
    s.check("EC9 reproduced: corridor A's share before the cut, 0.962505", e.share_a_before - 0.962505, 5e-7);
    s.check("EC9 reproduced: corridor B's share after the cut, 0.999987", e.share_b_after - 0.999987, 5e-7);
    Physarum p(8, ec9_edges(), pd::saturating_response(1.4), 0.5);
    p.network().set_source_sink(0, 7, 1.0);
    p.network().set_conductivity(std::vector<double>(13, 0.5));
    p.network().run(100.0, 0.05);
    s.check("EC9: corridor A's share at rest is 1, not 0.9625", p.path_share({0, 1, 2}) - 1.0, 1e-6);
    s.check("EC9: corridor A's tubes at rest stand at f(1)/γ = 1", p.network().conductivity()[1] - 1.0, 1e-9);
    const auto plain = run_ec9(false, false);
    s.require("EC9 without the restored baseline: corridor B still takes the flow", plain.share_b_after > 0.9999, std::to_string(plain.share_b_after));
  }

  // Dreyfus–Wagner against brute force.
  {
    double worst = 0;
    for (std::uint64_t seed = 1; seed <= 3; seed++) {
      calx::random::Stream r(seed, 9, 0, 0);
      const std::size_t n = 9;
      std::vector<pd::AdaptiveEdge> e;
      std::set<std::pair<std::size_t, std::size_t>> used;
      for (std::size_t v = 1; v < n; v++) {
        const std::size_t u = r.below(v);
        used.insert({u, v});
        e.push_back({u, v, r.uniform(1.0, 3.0)});
      }
      while (e.size() < 16) {
        std::size_t a = r.below(n), b = r.below(n);
        if (a == b) continue;
        if (a > b) std::swap(a, b);
        if (used.count({a, b})) continue;
        used.insert({a, b});
        e.push_back({a, b, r.uniform(1.0, 3.0)});
      }
      const std::vector<std::size_t> t{0, 3, 5, 8};
      worst = std::max(worst, std::fabs(steiner_tree_length(n, e, t) - brute_steiner(n, e, t)));
    }
    s.check("Steiner trees: Dreyfus–Wagner equals brute force", worst, 1e-12);
  }

  // Foraging networks.
  {
    const std::size_t side = 7, n = side * side;
    const auto e = plate_lattice(side);
    const std::vector<std::size_t> food{1, side + 5, 3 * side + 3, 5 * side, 6 * side + 4, 4 * side + 6};
    const auto low = forage(n, e, food, 0.3, 1.8, 100.0, 0.1, 9), high = forage(n, e, food, 10.0, 1.8, 100.0, 0.1, 9);
    s.require("foraging: every kept network joins the food sources and costs at least the Steiner tree",
              low.joined && high.joined && low.cost >= low.steiner - 1e-12 && high.cost >= high.steiner - 1e-12);
    s.require("foraging: at low flux a tree (fault tolerance 0) within 10% of the Steiner length", low.fault_tolerance == 0 && low.cost <= 1.10 * low.steiner,
              "cost " + std::to_string(low.cost) + ", Steiner " + std::to_string(low.steiner) + ", MST " + std::to_string(low.mst));
    s.require("foraging: at high flux loops (fault tolerance ≥ 0.9) and better transport", high.fault_tolerance >= 0.9 && high.transport < low.transport,
              "FT " + std::to_string(high.fault_tolerance) + ", transport " + std::to_string(high.transport) + " against " + std::to_string(low.transport));
  }

  // Scales, wall-plug and materials.
  {
    const PhysarumScales sc;
    s.require("scales: laminar and quasi-static (Re, Wo < 1e−2)", sc.reynolds() < 1e-2 && sc.womersley() < 1e-2);
    Physarum p(8, ec9_edges(), pd::saturating_response(1.4), 0.5);
    p.network().set_source_sink(0, 7, 1.0);
    p.network().set_conductivity(std::vector<double>(13, 0.5));
    p.network().run(20.0, 0.05);
    const auto acc = p.wallplug(20.0 * 0.5);  // t = 20 at γ = 0.5 is ten remodelling times 1/γ
    computer::WallPlugAccount digital;
    digital.add({"shortest path on a processor", computer::Boundary::core, 1e-6, computer::Basis::declared, "ch. 52: E_CMOS about 1e−6 J for an abstract graph"});
    const auto adv = computer::advantage(acc, digital, 1e4, 1e9);
    const auto miss = acc.missing();
    s.require("wall-plug: the ratio to a digital solve is below 1e−9", adv.ratio < 1e-9, std::to_string(adv.ratio));
    s.require("wall-plug: control dominates and the core's share is below 1e−6", acc.dominant() == computer::Boundary::control && acc.core_share() < 1e-6);
    s.require("wall-plug: the consumables are missing", miss.size() == 1 && miss[0] == computer::Boundary::consumables);
    const auto d = p.describe();
    s.require("materials: biodegradable, no critical raw material", d.materials.critical().empty() && d.materials.end_of_life == computer::EndOfLife::biodegradable);
  }
  return s.done();
}
