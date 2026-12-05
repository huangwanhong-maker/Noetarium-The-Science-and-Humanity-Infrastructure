// Meshes, their routing, multicast trees, and deadlock freedom on the channel dependency graph.
//
// A w × h MESH has a router at each node (x, y), node index y·w + x, joined to its neighbours east, west, north and south by a link
// in each direction; port 0 is the local port to the node's endpoint (a core). Under uniform traffic (source and destination drawn
// independently and uniformly among the nodes) the mean number of hops is (w² − 1)/(3w) + (h² − 1)/(3h), since the mean distance
// between two uniform points of {0, …, k − 1} is (k² − 1)/(3k) (Dally and Towles 2004, Principles and Practices of Interconnection
// Networks, §3.3); a k × k mesh's bisection is crossed by k links each way.
//
// DIMENSION-ORDER ROUTING (XY): a packet goes along x until its column is reached, then along y. A packet multicast from one source
// to several destinations by XY routes is carried on the union of their paths, which is a tree rooted at the source (each node
// is reached by one path: along the source's row, then up or down its column), so each destination receives one copy, and a link
// carries the packet once however many destinations lie beyond it (source-keyed multicast as SpiNNaker's routers do it, Furber
// et al. 2013, IEEE Trans. Comput. 62, 2454–2467; the tables are written from these trees).
//
// DEADLOCK. A routing function is free of deadlock on a network with buffers at the links when its channel dependency graph (an
// arc from link c to link d when some route uses d right after c) is acyclic (Dally and Seitz 1987, IEEE Trans. Comput. 36,
// 547–553). XY routing's graph is acyclic: no route turns from y back to x. `dependencies` builds the graph of any deterministic
// routing function and morphe's acyclicity decides it, naming a cycle when there is one; a routing that may take XY or YX has one.

#pragma once

#include <morphe/combinatorics/acyclic.hpp>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace computer_engineering::interconnect {

enum Port : std::uint8_t { local = 0, east = 1, west = 2, north = 3, south = 4 };
inline constexpr int ports = 5;
inline Port opposite(Port p) { return p == east ? west : p == west ? east : p == north ? south : p == south ? north : local; }
inline const char* port_name(int p) {
  static const char* names[] = {"local", "east", "west", "north", "south"};
  return names[p];
}

struct Mesh {
  int width = 1, height = 1;
  Mesh() = default;
  Mesh(int w, int h) : width(w), height(h) {
    if (w < 1 || h < 1) throw std::invalid_argument("computer_engineering::interconnect::Mesh: at least one node a side");
  }
  int nodes() const { return width * height; }
  int x(int n) const { return n % width; }
  int y(int n) const { return n / width; }
  int node(int x_, int y_) const { return y_ * width + x_; }
  // The neighbour across port p, or −1 at the edge.
  int neighbour(int n, Port p) const {
    const int a = x(n), b = y(n);
    switch (p) {
      case east: return a + 1 < width ? node(a + 1, b) : -1;
      case west: return a > 0 ? node(a - 1, b) : -1;
      case north: return b + 1 < height ? node(a, b + 1) : -1;
      case south: return b > 0 ? node(a, b - 1) : -1;
      default: return n;
    }
  }
  int distance(int a, int b) const { return std::abs(x(a) - x(b)) + std::abs(y(a) - y(b)); }
  double mean_distance() const {
    const double w = width, h = height;
    return (w * w - 1) / (3 * w) + (h * h - 1) / (3 * h);
  }
  // The directed links: (node, port) for every port with a neighbour, in order.
  std::vector<std::pair<int, Port>> links() const {
    std::vector<std::pair<int, Port>> out;
    for (int n = 0; n < nodes(); n++)
      for (Port p : {east, west, north, south})
        if (neighbour(n, p) >= 0) out.emplace_back(n, p);
    return out;
  }
};

// The port by which XY routing leaves `at` toward `to` (local when there).
inline Port xy(const Mesh& m, int at, int to) {
  if (m.x(to) > m.x(at)) return east;
  if (m.x(to) < m.x(at)) return west;
  if (m.y(to) > m.y(at)) return north;
  if (m.y(to) < m.y(at)) return south;
  return local;
}
inline Port yx(const Mesh& m, int at, int to) {
  if (m.y(to) > m.y(at)) return north;
  if (m.y(to) < m.y(at)) return south;
  if (m.x(to) > m.x(at)) return east;
  if (m.x(to) < m.x(at)) return west;
  return local;
}

using Routing = std::function<Port(const Mesh&, int at, int to)>;

// The hops of a route: (node, port left by), ending with the destination's local port.
inline std::vector<std::pair<int, Port>> route(const Mesh& m, int from, int to, const Routing& r = xy) {
  std::vector<std::pair<int, Port>> hops;
  int at = from;
  for (int guard = 0; guard <= m.nodes() * 4; guard++) {
    const Port p = r(m, at, to);
    hops.emplace_back(at, p);
    if (p == local) return hops;
    at = m.neighbour(at, p);
    if (at < 0) throw std::logic_error("computer_engineering::interconnect::route: a routing function left the mesh");
  }
  throw std::logic_error("computer_engineering::interconnect::route: a routing function does not arrive");
}

// A multicast tree: for each node it passes, the set of ports by which the packet leaves (bit p for port p).
using Tree = std::map<int, std::uint8_t>;

inline Tree multicast(const Mesh& m, int from, const std::vector<int>& destinations, const Routing& r = xy) {
  Tree t;
  for (int d : destinations)
    for (const auto& [n, p] : route(m, from, d, r)) t[n] |= static_cast<std::uint8_t>(1u << p);
  return t;
}
// The links a tree uses (copies on links; local deliveries not counted).
inline int tree_links(const Tree& t) {
  int k = 0;
  for (const auto& [n, mask] : t)
    for (int p = 1; p < ports; p++) k += (mask >> p) & 1;
  return k;
}

// The channel dependency graph of a deterministic routing function on the mesh's links, over every pair of nodes: link indices as
// in m.links(), an arc from c to d when some route takes d right after c.
inline std::vector<morphe::combinatorics::Arc> dependencies(const Mesh& m, const std::vector<Routing>& choices) {
  const auto links = m.links();
  std::map<std::pair<int, int>, std::size_t> index;
  for (std::size_t i = 0; i < links.size(); i++) index[{links[i].first, links[i].second}] = i;
  std::vector<morphe::combinatorics::Arc> arcs;
  std::vector<std::vector<char>> seen(links.size(), std::vector<char>(links.size(), 0));
  for (const auto& r : choices)
    for (int a = 0; a < m.nodes(); a++)
      for (int b = 0; b < m.nodes(); b++) {
        const auto hops = route(m, a, b, r);
        for (std::size_t k = 0; k + 2 < hops.size(); k++) {
          const std::size_t c = index.at({hops[k].first, hops[k].second}), d = index.at({hops[k + 1].first, hops[k + 1].second});
          if (!seen[c][d]) seen[c][d] = 1, arcs.emplace_back(c, d);
        }
      }
  return arcs;
}

// Whether routing by any of the choices (a packet may follow any of them) is free of deadlock, and a cycle of links when not.
struct Deadlock {
  bool free = false;
  std::vector<std::pair<int, Port>> cycle;
};
inline Deadlock deadlock_free(const Mesh& m, const std::vector<Routing>& choices) {
  const auto links = m.links();
  const auto order = morphe::combinatorics::topological_order(links.size(), dependencies(m, choices));
  Deadlock d;
  d.free = order.acyclic;
  for (auto c : order.cycle) d.cycle.push_back(links[c]);
  return d;
}

}  // namespace computer_engineering::interconnect
