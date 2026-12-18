#include "common.hpp"
namespace {
using namespace cases;

void basics(Suite& s) {
  Surface trace({1, 5}, {0, 1, 2, 3, 4});
  Field weights{1, 2, 3, 4, 5};
  auto one = bottlenecks(Connection(trace, {0}), 4, weights);
  s.require("four chain bridges", one.bridges.size() == 4);
  s.require("single inlet", one.loss[0].cells == 4 && one.loss[0].weight == 14);
  s.require("excluded closure cell", one.loss[2].cells == 2 && one.loss[2].weight == 9);
  s.require("end", one.loss.back().cells == 0);
  auto two = bottlenecks(Connection(trace, {0, 4}), 4, weights);
  s.require("no bridge between sources", two.bridges.empty());
  s.require("no articulation between sources",
            std::all_of(two.loss.begin(), two.loss.end(), [](auto d) { return d.cells == 0; }));
  auto low = bottlenecks(Connection(trace, {0, 4}), 2.5, weights);
  s.require("second inlet above stage", low.connected.cells == 3 && low.bridges.size() == 2);
  s.check("only reached weights", low.connected.weight - 6, 0);
  s.require("dry closure", low.loss[3].cells == 0 && low.loss[4].weight == 0);
  auto cycle = bottlenecks(Connection(Surface({2, 2}, {0, 0, 0, 0}), {0}), 0, Field(4, 1));
  s.require("circle with one inlet can lose that inlet", cycle.bridges.empty() && cycle.loss[0].cells == 3);
  s.require("empty sources", bottlenecks(Connection(trace, {}), 4, weights).connected.cells == 0);
  reject(s, "bad weights", [&] { bottlenecks(Connection(trace, {0}), 4, Field(5, -1)); });
  reject(s, "bad stage", [&] { bottlenecks(Connection(trace, {0}), NAN, weights); });
  reject(s, "missing weights", [&] { bottlenecks(Connection(trace, {0}), 2, Field(4)); });
}

void exhaustive(Suite& s) {
  std::size_t bad = 0, vertices = 0, edges = 0;
  Field weights{1, 4, 2, 5, 3, 6, 0, 7, 9};
  for (auto mode : {Neighbours::sides, Neighbours::sides_and_corners})
    for (unsigned bits = 0; bits < 512; ++bits)
      for (auto seeds : {std::vector<Cell>{0}, std::vector<Cell>{0, 8}}) {
        auto land = grid(bits, mode);
        Connection map(land, seeds);
        for (double h : {0., .25, 1., 2.}) {
          auto before = search(land, seeds, h);
          auto cuts = bottlenecks(map, h, weights);
          auto check = [&](const Mask& after, Cell skip, Detached got) {
            Detached expected;
            for (Cell i = 0; i < 9; ++i)
              if (i != skip && before[i] && !after[i]) {
                ++expected.cells;
                expected.weight += weights[i];
              }
            bad += expected.cells != got.cells || expected.weight != got.weight;
          };
          Cell found = 0;
          for (Cell i = 0; i < 9; ++i) {
            check(search(land, seeds, h, i), i, cuts.loss[i]);
            ++vertices;
            land.neighbours(i, [&](Step edge) {
              auto j = edge.cell;
              if (j < i) return;
              Detached got;
              for (auto b : cuts.bridges)
                if ((b.first == i && b.second == j) || (b.first == j && b.second == i)) {
                  got = b.loss;
                  ++found;
                }
              check(search(land, seeds, h, none, i, j), none, got);
              ++edges;
            });
          }
          bad += found != cuts.bridges.size();
        }
      }
  s.require("73728 vertex closures and 122880 link closures agree with fresh traversal",
            vertices == 73728 && edges == 122880 && bad == 0);
}

void deep(Suite& s) {
  constexpr Cell n = 100000;
  Connection long_trace(Surface({1, n}, Field(n)), {0});
  const auto result = bottlenecks(long_trace, 0, Field(n, 1));
  s.require("stack-safe long flat channel", result.loss[1].cells == n - 2 && result.bridges.size() == n - 1);
}
} // namespace
int main() {
  calx::verification::Suite s;
  basics(s);
  exhaustive(s);
  deep(s);
  return s.done();
}
