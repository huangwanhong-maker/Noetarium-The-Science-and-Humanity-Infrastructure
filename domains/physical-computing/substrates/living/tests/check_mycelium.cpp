// Checks of mycelium (mycelium.hpp).
//
// - Growth: a colony grown on a 21 × 21 lattice (60 steps, p_turn = 0.15, p_branch = 0.12, keyed) is connected, and
//   its cycle rank equals the number of fusions (each anastomosis closes exactly one loop).
// - Pruning by use, inoculum to four baits: the cords kept join them all, are fewer than those grown, cost at least the
//   exact minimum Steiner tree in the grown graph (Dreyfus–Wagner, physarum.hpp), and a saturating law of exponent 1.8
//   keeps fewer loops than one of exponent 0.5.
// - Excitability: the least kick that fires a FitzHugh–Nagumo unit at rest tends to the distance from the rest to the
//   middle branch of the cubic nullcline as ε → 0: within 1% at ε = 0.001, the error falling with ε.
// - Fronts and pulses on a chain (spacing 0.1, coupling g = 100, so D = 1): with ε = 0 the front travels at
//   c = √(D/6)(u₁ + u₃ − 2u₂) (relative 1e−2, the chain's discreteness); pulses are slower by an amount that falls
//   with ε (under 2% at ε = 0.005, and less than a third of the shortfall at ε = 0.02).
// - Spikes on the grown colony (g = 50 along each hypha, ε = 0.02, the inoculum held excited): at least 95% of the
//   vertices fire, and the arrival times follow the graph distance from the inoculum (R² > 0.9).
// - The volatile memristor: its loop's lobes are point images of each other (|net| = 2 lobe, relative 1e−3); the lobe
//   shrinks fivefold from ωτ = 1 to 10 and further at 100, and tenfold from ωτ = 1 down to 0.01.
// - Materials: biodegradable; copper electrodes the one critical raw material.

#include <physical_computing/living/mycelium.hpp>
#include <physical_computing/living/physarum.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;
using namespace physical_computing::living;
namespace pd = physis::discretisation;

int main() {
  calx::verification::Suite s;
  const std::size_t side = 21, centre = (side / 2) * side + side / 2;
  const auto m = grow_mycelium(side, 60, 0.15, 0.12, 4);
  auto [edges, index] = m.graph();

  // Growth.
  {
    pd::AdaptiveNetwork probe(m.vertices.size(), edges, pd::power_response(1.0));  // refuses a disconnected graph
    s.require("growth: connected, one loop per fusion", m.cycle_rank() == m.fusions && probe.vertices() == m.vertices.size(),
              std::to_string(m.vertices.size()) + " vertices, " + std::to_string(m.hyphae.size()) + " hyphae, " + std::to_string(m.fusions) + " fusions, " +
                  std::to_string(m.branchings) + " branchings");
  }

  // Pruning by use.
  {
    std::vector<std::size_t> baits;
    for (int q = 0; q < 4; q++) {  // the reached vertex farthest from the inoculum in each quadrant
      std::size_t best = centre;
      long far = -1;
      for (std::size_t v : m.vertices) {
        const long r = static_cast<long>(v / side) - static_cast<long>(side / 2), c = static_cast<long>(v % side) - static_cast<long>(side / 2);
        if ((r < 0) * 2 + (c < 0) != q) continue;
        if (std::labs(r) + std::labs(c) > far) far = std::labs(r) + std::labs(c), best = v;
      }
      baits.push_back(best);
    }
    std::vector<std::size_t> terminals{index.at(centre)};
    for (std::size_t b : baits) terminals.push_back(index.at(b));
    const double steiner = steiner_tree_length(m.vertices.size(), edges, terminals);
    const auto loose = prune_by_use(m, centre, baits, 0.5, 100, 0.1), tight = prune_by_use(m, centre, baits, 1.8, 100, 0.1);
    const auto kl = loose.active_edges(), kt = tight.active_edges();
    double cost = 0;
    for (std::size_t e : kt) cost += edges[e].length;
    s.require("pruning: the cords kept join inoculum and baits, fewer than grown, at least the Steiner tree",
              joins(m.vertices.size(), edges, kl, terminals) && joins(m.vertices.size(), edges, kt, terminals) && kt.size() < edges.size() && cost >= steiner - 1e-12,
              "kept " + std::to_string(kt.size()) + " of " + std::to_string(edges.size()) + ", Steiner " + std::to_string(steiner));
    s.require("pruning: exponent 1.8 keeps fewer loops than 0.5", tight.cycle_rank(kt) < loose.cycle_rank(kl),
              std::to_string(tight.cycle_rank(kt)) + " against " + std::to_string(loose.cycle_rank(kl)) + " (grown " + std::to_string(m.cycle_rank()) + ")");
  }

  // Excitability.
  {
    double previous = INFINITY, last = 0;
    bool falling = true;
    for (double eps : {0.08, 0.01, 0.001}) {
      FitzHughNagumoUnit u;
      u.epsilon = eps;
      const auto r = u.nullcline_roots();
      const double err = std::fabs(firing_threshold(u, 50.0, 0.01, 1e-6) / (r[1] - r[0]) - 1.0);
      falling = falling && err < previous;
      previous = err, last = err;
    }
    s.require("excitability: the threshold tends to the nullcline's middle branch as ε → 0", falling && last < 0.01, "relative error at ε = 0.001: " + std::to_string(last));
  }

  // Fronts and pulses on a chain.
  {
    const double dx = 0.1, g = 1.0 / (dx * dx);
    const std::size_t n = 250;
    std::vector<std::tuple<std::size_t, std::size_t, double>> chain;
    for (std::size_t i = 0; i + 1 < n; i++) chain.push_back({i, i + 1, g});
    auto speed = [&](double eps) {
      FitzHughNagumoUnit u;
      u.epsilon = eps;
      ExcitableNetwork net(n, chain, u);
      for (int i = 0; i < 10; i++) net.v()[i] = 2.0;
      const auto a = net.arrivals(20.0, 0.002, 0.0);
      return (150 - 50) * dx / (a[150] - a[50]);
    };
    FitzHughNagumoUnit u0;
    const double c = u0.front_speed(g, dx), front = speed(0.0), p1 = speed(0.02), p2 = speed(0.005);
    s.check("chain: the front's speed √(D/6)(u₁ + u₃ − 2u₂)", front / c - 1.0, 1e-2, "c = " + std::to_string(c));
    s.require("chain: pulses approach the front as ε → 0", 1 - p2 / front < 0.02 && (1 - p2 / front) < (1 - p1 / front) / 3,
              std::to_string(p1) + " at ε = 0.02, " + std::to_string(p2) + " at 0.005");
  }

  // Spikes on the grown colony.
  {
    FitzHughNagumoUnit u;
    u.epsilon = 0.02;
    std::vector<std::tuple<std::size_t, std::size_t, double>> hyphae;
    for (const auto& e : edges) hyphae.push_back({e.a, e.b, 50.0});
    ExcitableNetwork net(m.vertices.size(), hyphae, u);
    const std::size_t c = index.at(centre);
    net.v()[c] = 2.0;
    net.clamp(c, 2.0);
    const auto arr = net.arrivals(10.0, 0.004, 0.0);
    morphe::combinatorics::WeightedAdjacency adj(m.vertices.size());
    for (const auto& e : edges) adj[e.a].push_back({e.b, 1.0}), adj[e.b].push_back({e.a, 1.0});
    const auto sp = morphe::combinatorics::dijkstra(adj, c);
    double sx = 0, sy = 0, sxx = 0, sxy = 0, syy = 0, k = 0;
    for (std::size_t i = 0; i < arr.size(); i++) {
      if (std::isnan(arr[i]) || i == c) continue;
      const double x = sp.distance[i], y = arr[i];
      sx += x, sy += y, sxx += x * x, sxy += x * y, syy += y * y, k += 1;
    }
    const double cov = sxy / k - sx * sy / (k * k), vx = sxx / k - sx * sx / (k * k), vy = syy / k - sy * sy / (k * k), r2 = cov * cov / (vx * vy);
    const double reached = (k + 1) / static_cast<double>(arr.size());
    s.require("spikes: they cross the colony, arriving in order of graph distance", reached >= 0.95 && r2 > 0.9,
              "reached " + std::to_string(reached) + ", R^2 " + std::to_string(r2) + ", " + std::to_string(vx / cov) + " hyphal segments per time unit");
  }

  // The volatile memristor.
  {
    const VolatileMemristor mr;
    const auto l001 = mr.loop(1.0, 0.01), l1 = mr.loop(1.0, 1.0), l10 = mr.loop(1.0, 10.0), l100 = mr.loop(1.0, 100.0);
    s.check("memristor: the lobes are point images (|net| = 2 lobe)", std::fabs(l1.net) / (2 * l1.lobe) - 1.0, 1e-3);
    s.require("memristor: the lobes shrink as the frequency rises and, volatile, as it falls",
              l10.lobe < l1.lobe / 5 && l100.lobe < l10.lobe && l001.lobe < l1.lobe / 10,
              std::to_string(l001.lobe) + ", " + std::to_string(l1.lobe) + ", " + std::to_string(l10.lobe) + ", " + std::to_string(l100.lobe) + " A V");
  }

  {
    const auto d = describe_mycelium();
    const auto crit = d.materials.critical();
    s.require("materials: biodegradable, copper electrodes the one critical raw material",
              d.materials.end_of_life == computer::EndOfLife::biodegradable && crit.size() == 1 && crit[0] == "copper");
  }
  return s.done();
}
