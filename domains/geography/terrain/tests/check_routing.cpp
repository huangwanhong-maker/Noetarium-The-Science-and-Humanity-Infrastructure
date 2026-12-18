#include "common.hpp"
#include <geography/terrain/transport.hpp>
#include <numbers>

namespace {
using namespace cases;
constexpr auto full = Neighbours::sides_and_corners;
void flat(Suite& s) {
  Surface flat({1, 7}, Field(7, 1));
  Connection map(flat, {0, 6});
  auto f = Routing(map, {Method::multiple, 1.1, Plateau::split});
  s.require("distance rank to either outlet", f.flat_rank(0) == 0 && f.flat_rank(3) == 3 && f.flat_rank(5) == 1);
  s.require("divide can split", f.arcs(3).size() == 2 && f.arcs(3).front().fraction == .5);
  s.require("flat slope kept zero", f.arcs(2).front().slope == 0);
  s.require("single uses first direction", Routing(map).arcs(3).front().to == 4);
  auto x = transport(f, Field(7, 2));
  s.check("two symmetric basins", x.exported[0] - 7, 0);
  s.check("symmetric basin at other end", x.exported[6] - 7, 0);
  Connection pit(Surface({1, 6}, {0, 1, -1, -1, 0, -8}, {{2, 3, 2}}), {0});
  Routing drain(pit);
  s.check("spill height upstream of gate", drain.level(5) - 2, 0);
  s.require("downhill on spill surface", drain.flat_rank(3) == 0 && drain.arcs(3).front().to == 2);
  s.require("flat forced across gate", drain.flat_rank(5) == 2 && drain.arcs(5).front().to == 4);
  s.check("pit fully drains after conditioning", transport(drain, Field(6, 1.)).through[0] - 6., 0);
  auto mask = Surface({2, 2}, {1, NAN, 1, 0}, {}, {1, 0, 1, 1});
  Routing isolated(Connection(mask, {0, 3}));
  s.require("inactive excluded", isolated.order().size() == 3 && !isolated.active(1) && !isolated.outlet(1));
  s.require("outlet on ridge remains absorbing", isolated.outlet(0));
  reject(s, "no path to outlet", [] { Routing x(Connection(Surface({1, 2}, {0, 0}, {{0, 1}}), {0})); });
  reject(s, "angular on four neighbours", [&] { Routing x(map, {Method::angular}); });
  reject(s, "zero exponent", [&] { Routing x(map, {Method::multiple, 0}); });
  reject(s, "infinite exponent", [&] { Routing x(map, {Method::multiple, INFINITY}); });
  reject(s, "arithmetic failure in extreme slope ratio",
         [] { Routing x(Connection(Surface({1, 3}, {0, 1, .99}), {0, 2}), {Method::multiple, 1000}); });
}

void slopes(Suite& s) {
  // A 3 by 3 plane tests directions in every quadrant, including
  // rectangular geometry. Determine the bracketing rays independently.
  constexpr double pi = std::numbers::pi;
  const std::array<Cell, 9> rays{5, 2, 1, 0, 3, 6, 7, 8, 5};
  std::size_t count = 0;
  double worst = 0, slope_error = 0;
  for (auto dx : {.5, 1., 2.}) {
    double t = std::atan2(1., dx);
    double angles[] = {0, t, pi / 2, pi - t, pi, pi + t, 1.5 * pi, 2 * pi - t, 2 * pi};
    for (std::size_t k = 0; k < 640; ++k) {
      double phi = 2 * pi * (k + .425) / 640;
      Field z(9);
      for (Cell j = 0; j < 9; ++j)
        z[j] = -(double(j % 3) - 1) * dx * std::cos(phi) + (double(j / 3) - 1) * std::sin(phi);
      Surface land({3, 3, dx, 1, full}, z);
      Connection map(land, land.perimeter());
      Routing flow(map, {Method::angular});
      const Cell hi = std::upper_bound(std::begin(angles), std::end(angles), phi) - std::begin(angles);
      const double f = (phi - angles[hi - 1]) / (angles[hi] - angles[hi - 1]);
      Field expected(9);
      expected[rays[hi - 1]] = 1 - f;
      expected[rays[hi]] = f;
      for (auto a : flow.arcs(4)) {
        expected[a.to] -= a.fraction;
        slope_error = std::max(slope_error, std::abs(a.slope + z[a.to] / a.distance));
      }
      for (auto x : expected)
        worst = std::max(worst, std::abs(x));
      count += flow.arcs(4).size() == 2;
    }
  }
  s.require("1920 two-receiver planar cases", count == 1920);
  s.check("angular interpolation across all eight facets", worst, 1.e-12);
  s.check("each projected slope", slope_error, 1.e-13);
  auto cardinal = Surface({3, 3, 1, 1, full}, {1, 0, -1, 1, 0, -1, 1, 0, -1});
  auto diagonal = Surface({3, 3, 1, 1, full}, {0, -1, -2, 1, 0, -1, 2, 1, 0});
  Routing c(Connection(cardinal, cardinal.perimeter()), {Method::angular});
  Routing d(Connection(diagonal, diagonal.perimeter()), {Method::angular});
  s.require("exact cardinal heading", c.arcs(4).size() == 1 && c.arcs(4)[0].to == 5);
  s.require("exact diagonal heading", d.arcs(4).size() == 1 && d.arcs(4)[0].to == 2);
  auto masked = Surface({2, 2, 1, 1, full}, {2, NAN, NAN, 1}, {}, {1, 0, 0, 1});
  Routing m(Connection(masked, {3}), {Method::angular});
  s.require("isolated ray available", m.arcs(0).size() == 1 && m.arcs(0)[0].to == 3);

  auto v = Connection(Surface({1, 3}, {-1, 1, 0}), {0, 2});
  s.require("largest slope", Routing(v).arcs(1).front().to == 0);
  auto a = Routing(v, {Method::multiple, 2});
  s.check("square power fraction", a.arcs(1)[0].fraction - .2, 1.e-15);
  s.check("other fraction", a.arcs(1)[1].fraction - .8, 1.e-15);
}

void exhaustive(Suite& s) {
  std::size_t n = 0, bad = 0;
  for (unsigned bits = 0; bits < 512; ++bits) {
    auto map = Connection(grid(bits, full), {1, 6});
    for (auto method : {Method::steepest, Method::multiple, Method::angular})
      for (auto flats : {Plateau::single, Plateau::split}) {
        Routing flow(map, {method, 1.1, flats});
        auto x = transport(flow, Field(9, 1.));
        bad += std::abs(x.exported[1] + x.exported[6] - 9.) > 1.e-13;
        Mask seen(9);
        for (Cell i : flow.order()) {
          seen[i] = 1;
          double total = 0;
          for (auto edge : flow.arcs(i)) {
            bad += seen[edge.to] || flow.level(i) < flow.level(edge.to) || !(edge.fraction > 0);
            total += edge.fraction;
          }
          bad += std::abs(total - !flow.outlet(i)) > 1.e-13;
        }
        ++n;
      }
  }
  s.require("3072 gated flow graphs are ordered, downhill and conserve input", n == 3072 && bad == 0);
}
} // namespace

int main() {
  calx::verification::Suite s;
  flat(s);
  slopes(s);
  exhaustive(s);
  return s.done();
}
