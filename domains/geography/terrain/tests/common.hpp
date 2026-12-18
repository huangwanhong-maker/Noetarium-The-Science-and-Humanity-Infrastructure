#pragma once

#include <calx/verification/check.hpp>
#include <geography/terrain/bottlenecks.hpp>
#include <string_view>
#include <array>

namespace cases {
using namespace geography::terrain;
using calx::verification::Suite;

template <class F> void reject(Suite& s, std::string_view name, F fn) {
  bool threw = false;
  try {
    fn();
  } catch (const std::exception&) {
    threw = true;
  }
  s.require(name, threw);
}

inline Surface grid(unsigned pattern, Neighbours mode) {
  Layout frame{3, 3, 1.5, 2., mode};
  Field z(9);
  for (Cell i = 0; i < 9; ++i)
    z[i] = (pattern >> i) & 1;
  return Surface(frame, z, {{0, 1, .25}, {3, 4}, {6, 7, 1.75}, {5, 8, .5}, {2, 5, .125}});
}

// Independent threshold traversal, dropping one vertex or link.
inline Mask search(const Surface& surface, const std::vector<Cell>& seeds, double stage, Cell skip = none, Cell u = none,
                   Cell v = none) {
  Mask visited(surface.size());
  std::vector<Cell> todo;
  for (Cell i : seeds)
    if (i != skip && surface.height(i) <= stage) {
      todo.push_back(i);
      visited[i] = 1;
    }
  while (!todo.empty()) {
    auto i = todo.back();
    todo.pop_back();
    surface.neighbours(i, [&](Step step) {
      Cell j = step.cell;
      if (visited[j] || j == skip || step.pass > stage || (i == u && j == v) || (i == v && j == u)) return;
      todo.push_back(j);
      visited[j] = 1;
    });
  }
  return visited;
}
} // namespace cases
