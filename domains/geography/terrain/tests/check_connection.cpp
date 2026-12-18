#include "common.hpp"

namespace {
using namespace cases;

void basic(Suite& s) {
  Surface land({1, 5}, {0, 2, -1, 1, -2}, {{2, 3, 4}});
  auto map = Connection(land, {0});
  Field a{1, 2, 3, 4, 5};
  Curve path(map, a), below(land, a);
  s.require("outer perimeter on one row", land.perimeter().size() == 5);
  s.require("minimum pass path", map.path(4) == std::vector<Cell>{4, 3, 2, 1, 0});
  s.check("local pit", map.level(2) - 2, 0);
  s.check("raised sill", map.level(4) - 4, 0);
  s.check("volume needed to reach spill", map.fill_volume(a) - (3 * 3 + 3 * 4 + 6 * 5), 0);
  s.require("dry despite being below stage", !map.connected(4, 3.999));
  s.require("activation includes equality", map.connected(4, 4));
  s.check("wet depth in the last pit", map.depth(4, 4) - 6., 0);
  s.check("inactive depth before spill", map.depth(4, 3.999), 0);
  s.check("elevation only", below.at(-.5).area - 8, 0);
  s.require("none connected", path.at(-.5).cells == 0);
  s.require("three levels", path.knots().size() == 3);
  auto e = path.at(2);
  s.require("flat contacts included", e.cells == 3);
  s.check("area includes zero depth", e.area - 6, 0);
  s.check("instant filling at first gate", e.volume - 11, 0);
  s.check("linear increase", path.at(3).volume - 17, 0);
  s.check("second spill", path.at(4).volume - 65, 0);
  s.check("above final spill", path.at(5).volume - 80, 0);
  s.check("target before first spill", path.stage_for_volume(.5) - .5, 0);
  s.check("target in skipped interval", path.stage_for_volume(5) - 2, 0);
  s.check("target at exact knot", path.stage_for_volume(11) - 2, 0);
  s.check("target between knots", path.stage_for_volume(17) - 3, 0);
  s.check("target beyond knots", path.stage_for_volume(125) - 8, 0);
  Curve sparse(map, Field{0, 0, 1, 0, 0});
  s.check("first weighted cell after a zero-area prefix", sparse.stage_for_volume(1) - 2, 0);

  Surface barrier({2, 2}, {-2, -1, 1, 0}, {{0, 1, 5}});
  Connection around(barrier, {0});
  s.check("lower pass found after discovery", around.level(1) - 1, 0);
  s.require("detour via a lower sill", around.path(1) == std::vector<Cell>{1, 3, 2, 0});
  Connection many(barrier, {1, 0});
  s.check("multiple sources", many.level(3), 0);
  s.require("minimum stage decides source", many.source(3) == 1);
  auto no = Connection(land, {});
  s.require("no sources", no.order().empty() && no.path(1).empty() && no.level(3) == infinity);
  s.require("no connected area", Curve(no, a).at(100).cells == 0);
  auto blocked = Connection(Surface({1, 3}, {1, 0, 2}, {{0, 1}}), {0});
  s.require("closed link", blocked.path(2).empty());
  auto cut = Surface({2, 2}, {1, NAN, NAN, 1}, {}, {1, 0, 0, 1});
  auto diag = Surface({2, 2, 3, 4, Neighbours::sides_and_corners}, {1, NAN, NAN, 1}, {}, {1, 0, 0, 1});
  s.require("no diagonal through nodata by default", !Connection(cut, {0}).reached(3));
  s.check("diagonal length", diag.step(0, 7)->distance - 5, 0);
  s.require("corner contact enabled", Connection(diag, {0}).reached(3));
  s.require("no wraparound", !diag.step(0, 1) && !diag.step(0, 3) && !diag.step(3, 0));
  s.require("masked cell inactive", !diag.step(1, 6) && !Connection(diag, {0}).reached(2));
  s.require("perimeter excludes masked cells", diag.perimeter() == std::vector<Cell>{0, 3});
}

void uncertainty(Suite& s) {
  Surface low({1, 4}, {0, -1, 0, 1}, {{0, 1, 1}});
  Surface high({1, 4}, {.5, 0, .5, 2}, {{0, 1, 1.25}, {2, 3}});
  auto x = bounds(low, high, {0}, 1.25, 1.5);
  s.require("all possible", x.possible == Mask{1, 1, 1, 1});
  s.require("closed gate removes last cell from certainty", x.certain == Mask{1, 1, 1, 0});
  s.require("tight lower depth", x.min_depth == Field{.75, 1.25, .75, 0});
  s.require("tight upper depth", x.max_depth == Field{1.5, 2.5, 1.5, .5});
  bool tight = true;
  for (unsigned k = 0; k < 64; ++k) {
    Field z(4);
    for (unsigned i = 0; i < 4; ++i)
      z[i] = (k >> i) & 1 ? high.height(i) : low.height(i);
    std::vector<Gate> gates{{0, 1, 1. + .25 * ((k >> 4) & 1)}};
    if (k & 32) gates.push_back({2, 3});
    auto m = Connection(Surface({1, 4}, z, gates), {0});
    for (double h : {1.25, 1.375, 1.5})
      for (Cell i = 0; i < 4; ++i)
        tight &= x.certain[i] <= m.connected(i, h) && m.connected(i, h) <= x.possible[i] &&
                 x.min_depth[i] <= m.depth(i, h) && m.depth(i, h) <= x.max_depth[i];
  }
  s.require("all 192 intermediate realizations enclosed", tight);
}

void exhaustive(Suite& s) {
  Field area{1, 4, 2, 5, 3, 6, 8, 7, 9};
  std::vector<Cell> seeds{1, 6};
  std::size_t cases = 0, bad = 0, paths = 0;
  for (auto mode : {Neighbours::sides, Neighbours::sides_and_corners})
    for (unsigned bits = 0; bits < 512; ++bits) {
      auto land = grid(bits, mode);
      Connection map(land, seeds);
      Curve curve(map, area);
      for (Cell i = 0; i < 9; ++i) {
        auto trace = map.path(i);
        bool ok = trace.size() <= 9 && !trace.empty() && trace.front() == i && (trace.back() == 1 || trace.back() == 6);
        double max = land.height(i);
        for (std::size_t j = 1; j < trace.size(); ++j) {
          bool link = false;
          land.neighbours(trace[j - 1], [&](Step step) {
            if (step.cell == trace[j]) {
              link = true;
              max = std::max(max, step.pass);
            }
          });
          ok &= link;
        }
        if (ok && max == map.level(i)) ++paths;
      }
      for (double h : {-.1, 0., .125, .25, .5, .75, 1., 1.5, 1.75, 2.}) {
        auto wet = search(land, seeds, h);
        Extent total;
        for (Cell i = 0; i < 9; ++i) {
          bad += map.connected(i, h) != wet[i];
          if (wet[i]) {
            ++total.cells;
            total.area += area[i];
            total.volume += area[i] * (h - land.height(i));
          }
        }
        auto reported = curve.at(h);
        bad += reported.cells != total.cells || reported.area != total.area || reported.volume != total.volume;
        ++cases;
      }
    }
  s.require("10240 threshold fills and volumes", cases == 10240 && bad == 0);
  s.require("9216 minimax witness paths", paths == 9216);
}

void invalid(Suite& s) {
  const Surface land({1, 2}, {0, 1});
  const Connection map(land, {0});
  reject(s, "empty", [] { Surface({0, 2}, {}); });
  reject(s, "overflow", [] { Surface({none, 2}, {}); });
  reject(s, "wrong shape", [] { Surface({2, 3}, {1}); });
  reject(s, "bad geometry", [] { Surface({1, 1, -1}, {1}); });
  reject(s, "nonfinite height", [] { Surface({1, 1}, {NAN}); });
  reject(s, "nonbinary mask", [] { Surface({1, 1}, {1}, {}, {2}); });
  reject(s, "short mask", [] { Surface({1, 2}, {1, 2}, {}, {1}); });
  reject(s, "bad sill", [] { Surface({1, 2}, {1, 2}, {{0, 1, NAN}}); });
  reject(s, "diagonal on side graph", [] { Surface({2, 2}, {1, 2, 3, 4}, {{1, 2, 0}}); });
  reject(s, "duplicate gate", [] { Surface({1, 2}, {1, 2}, {{0, 1}, {1, 0}}); });
  reject(s, "invalid gate", [] { Surface({1, 2}, {1, 2}, {{1, 2}}); });
  reject(s, "invalid source", [&] { Connection(land, {2}); });
  reject(s, "masked source", [] { Connection(Surface({1, 2}, {1, 2}, {}, {0, 1}), {0}); });
  reject(s, "duplicate source", [&] { Connection(land, {0, 0}); });
  reject(s, "direction", [&] { land.step(0, 8); });
  reject(s, "cell", [&] { map.path(2); });
  reject(s, "bad stage", [&] { map.connected(1, infinity); });
  reject(s, "negative area", [&] { Curve(map, Field{1, -1}); });
  reject(s, "area size", [&] { Curve(map, Field{1}); });
  reject(s, "unbounded fill", [&] { Connection(land, {}).fill_volume(Field{1, 1}); });
  reject(s, "no area", [&] { Curve(map, Field{0, 0}).stage_for_volume(1); });
  reject(s, "empty volume curve", [&] { Curve(Connection(land, {}), Field{1, 1}).stage_for_volume(1); });
  reject(s, "invalid target", [&] { Curve(map, Field{1, 1}).stage_for_volume(0); });
  reject(s, "stage interval", [&] { bounds(land, land, {0}, 2, 1); });
  reject(s, "height interval", [&] { bounds(land, Surface({1, 2}, {0, 0}), {0}, 0, 1); });
  reject(s, "gate interval", [&] { bounds(Surface({1, 2}, {0, 0}, {{0, 1, 3}}), land, {0}, 0, 1); });
  reject(s, "gate reopening", [&] { bounds(Surface({1, 2}, {0, 0}, {{0, 1}}), land, {0}, 0, 1); });
  reject(s, "different mask", [&] { bounds(land, Surface({1, 2}, {0, 1}, {}, {1, 0}), {0}, 0, 1); });
}
} // namespace
int main() {
  calx::verification::Suite s;
  basic(s);
  uncertainty(s);
  exhaustive(s);
  invalid(s);
  return s.done();
}
