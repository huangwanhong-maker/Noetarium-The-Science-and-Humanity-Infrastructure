// Terrain connectivity at a fixed stage. Quantify the additional extent
// isolated by removing one vertex or one undirected link.
#pragma once

#include "connection.hpp"

namespace geography::terrain {

struct Detached {
  Cell cells = 0;
  double weight = 0;
};

struct Bridge {
  Cell first, second; // oriented from source side to detached side
  Detached loss;
};

struct Bottlenecks {
  Detached connected;
  std::vector<Detached> loss; // per removed cell, exclude that cell itself
  std::vector<Bridge> bridges;
};

namespace detail {
inline void accumulate(Detached& to, const Detached& from) {
  to.cells += from.cells;
  to.weight = finite(to.weight + from.weight);
}
} // namespace detail

// Iterative low-link DFS with a virtual root adjacent to every active
// source. Reaching another source is an alternative connection, including
// when all of its other paths go through the same cell.
inline Bottlenecks bottlenecks(const Connection& map, double stage, std::span<const double> weights) {
  const Cell n = map.size(), root = n;
  detail::require_finite(stage);
  detail::field(weights, n, true);
  std::vector<Cell> seeds;
  for (Cell i = 0; i < n; ++i)
    if (map.source(i) == i && map.connected(i, stage)) seeds.push_back(i);
  Bottlenecks out{{}, std::vector<Detached>(n), {}};
  std::vector<Cell> discovered(n + 1, none), low(n + 1), next(n + 1), parent(n + 1, none), stack{root};
  std::vector<Detached> subtree(n + 1);
  Cell clock = 0;
  discovered[root] = 0;
  const auto& surface = map.surface();
  auto next_link = [&](Cell u) {
    auto& k = next[u];
    if (u == root) return k == seeds.size() ? none : seeds[k++];
    while (k < 8) {
      auto edge = surface.step(u, k++);
      if (edge && edge->pass <= stage) return edge->cell;
    }
    if (k == 8 && map.source(u) == u) {
      ++k;
      return root;
    }
    return none;
  };
  while (!stack.empty()) {
    const Cell u = stack.back(), v = next_link(u);
    if (v != none) {
      if (v == parent[u]) continue;
      if (discovered[v] != none) {
        low[u] = std::min(low[u], discovered[v]);
      } else {
        discovered[v] = low[v] = ++clock;
        parent[v] = u;
        subtree[v] = {1, weights[v]};
        stack.push_back(v);
      }
      continue;
    }
    stack.pop_back();
    if (u == root) break;
    const Cell p = parent[u];
    detail::accumulate(subtree[p], subtree[u]);
    low[p] = std::min(low[p], low[u]);
    if (p == root) continue;
    if (low[u] >= discovered[p]) detail::accumulate(out.loss[p], subtree[u]);
    if (low[u] > discovered[p]) out.bridges.push_back({p, u, subtree[u]});
  }
  out.connected = subtree[root];
  return out;
}

} // namespace geography::terrain
