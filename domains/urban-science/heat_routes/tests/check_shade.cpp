#include "common.hpp"

#include <urban/heat_routes/shade.hpp>

namespace {
constexpr auto pi = std::numbers::pi;
constexpr Sun north{pi / 4, 0}, south{pi / 4, pi}, zenith{pi / 2, 0};
const Line street{{0, 0}, {10, 0}};
Line box(double a, double b, double c, double d) { return {{a, b}, {c, b}, {c, d}, {a, d}, {a, b}}; }
void shadows(Suite& s) {
  const Block b{box(2, 1, 5, 2), 3};
  const ShadeMap map({b}, 1.);
  const auto p = map.snapshot(street, north);
  const auto& v = p.windows().front().bands;
  s.require("central shadow", v.size() == 3 && v[0].until == .2 && v[1].until == .5 && v[2].until == 1 &&
                                  v[0].first == 1 && v[1].first == 0 && v[2].first == 1);
  s.check("exact covered duration", p.integrate(0, 10) - 7., 1.e-14);
  s.check("zenith clears street", map.snapshot(street, zenith).integrate(0, 10) - 10., 0.);
  s.check("from the south", map.snapshot(street, south).integrate(0, 10) - 10., 0.);
  s.check("direct beam disappears at horizon", map.snapshot(street, {0, 0}).integrate(0, 10), 0.);
  s.check("night", map.snapshot(street, {-.1, 0}).integrate(0, 10), 0.);
  s.check("receiver above roof", ShadeMap({b}, 4.).snapshot(street, north).integrate(0, 10) - 10., 0.);
  s.check("irradiance conversion", map.snapshot(street, north, Metric::shortwave(), 500.).integrate(0, 10) - 3500.,
          1.e-11);
  s.check("spans several street segments", map.snapshot({{0, 0}, {4, 0}, {10, 0}, {10, 5}}, north).integrate(0, 15) - 12.,
          1.e-13);
  s.check("out and back", map.snapshot({{0, 0}, {10, 0}, {0, 0}}, north).integrate(0, 20) - 14., 1.e-13);
  s.check("wall aligned with path", map.snapshot({{0, 1}, {10, 1}}, zenith).integrate(0, 10) - 7., 1.e-13);
  s.check("east at 45 degrees",
          ShadeMap({{box(1, 2, 2, 5), 3}}, 1.).snapshot({{0, 0}, {0, 10}}, {pi / 4, pi / 2}).integrate(0, 10) - 7.,
          1.e-13);
  s.check("two overlaps and a duplicate",
          ShadeMap({b, {box(4, 1, 8, 2), 3}, b}, 1.).snapshot(street, north).integrate(0, 10) - 4., 1.e-13);
  s.check("partial overlap with street ends",
          ShadeMap({{box(-3, 1, 2, 3), 4}, {box(7, 1, 13, 3), 4}}, 1.).snapshot(street, north).integrate(0, 10) - 5.,
          1.e-13);
  const Line courtyard = box(-2, -2, 2, 2), middle{{-5, 0}, {5, 0}};
  const ShadeMap hollow({{box(-4, -4, 4, 4), 4, {courtyard}}}, 1.);
  s.check("zenith leaves courtyard open", hollow.snapshot(middle, zenith).integrate(0, 10) - 6., 1.e-13);
  s.check("inner wall covers courtyard", hollow.snapshot(middle, north).integrate(0, 10) - 2., 1.e-13);
  s.check("inner wall partially covers courtyard", hollow.snapshot(middle, {pi / 4, pi / 2}).integrate(0, 10) - 2.,
          1.e-13);
  const ShadeMap concave({{{{-4, -4}, {4, -4}, {4, 3}, {2, 3}, {2, -2}, {-2, -2}, {-2, 3}, {-4, 3}}, 5}}, 1.);
  s.check("preserves an open slot", concave.snapshot(middle, north).integrate(0, 10) - 6., 1.e-13);
  s.check("carves shadow in other direction", concave.snapshot(middle, south).integrate(0, 10) - 2., 1.e-13);
}
void clocks(Suite& s) {
  const ShadeMap map({{box(2, 1, 5, 2), 3}}, 1.);
  const std::vector<Frame> frames{{10, 15, north}, {15, 20, south}};
  const auto p = map.sequence(street, frames);
  s.check("changing direction", p.integrate(10, 10) - 7., 1.e-13);
  s.check("reversed trip avoids morning shade", p.reversed().integrate(10, 10) - 10., 1.e-13);
  s.check("start near transition", p.integrate(14, 5) - 5., 1.e-13);
  const std::vector<Frame> clouds{{0, 2, north, 600.}, {2, 8, south, 300.}, {8, 10, {-.1, 0}, 500.}};
  s.check("flux and night", map.sequence(street, clouds, Metric::shortwave()).integrate(0, 10) - 3000., 1.e-12);
  const auto roads = urban::access::network_of({{{0., 0., 10., 0.}, 1.}, {{10., 0., 11., 0.}, 8.}});
  const std::vector<Sun> solar{north, south};
  const auto graph = snapshots(roads, map, solar);
  const auto f = graph.frontier({2, {0}, 0, 11});
  s.require("street adapter preserves directions and minimum travel time",
            f.walks.size() == 1 && f.walks[0].elapsed == 11);
  s.check("scenario 0", f.walks.at(0).exposure.at(0) - 8., 1.e-13);
  s.check("scenario 1", f.walks.at(0).exposure.at(1) - 11., 1.e-13);
}
void rays(Suite& s) {
  // Independent pointwise ray entry via architecture::environment.
  // Each convex prism casts at most one interval on this straight street,
  // so each contributes at most one sample spacing of midpoint error.
  namespace ae = architecture::environment;
  std::vector<Block> parts{{box(1, 1, 2, 3), 6}, {box(7., 2., 9., 3.), 4}, {{{4., 3.}, {5., 1.}, {6., 2.}}, 8.}};
  std::vector<ae::Prism> prisms;
  for (const auto& block : parts)
    prisms.push_back({block.footprint, block.height});
  std::vector<Sun> suns;
  for (double h : {.18, .32, .7, 1.1})
    for (double az : {-1.1, -.5, 0., .27, .9})
      suns.push_back({h, az});
  constexpr std::size_t n = 10001;
  std::vector<ae::Receiver> receivers;
  for (std::size_t i = 0; i < n; ++i)
    receivers.push_back({(i + .5) * 10. / n, 0., 1.1});
  const auto field = ae::shading(std::move(receivers), suns, prisms, 100.);
  const ShadeMap map(parts);
  for (std::size_t k = 0; k < suns.size(); ++k) {
    double count = 0;
    for (std::size_t i = 0; i < n; ++i)
      count += ae::sunlit(field, i, k, {});
    s.check("ray entry vs projected interval union", map.snapshot(street, suns[k]).integrate(0, 1) - count / n,
            parts.size() / double(n));
  }
}
void refinement(Suite& s) {
  // Approaching an east wall. With t the fraction of the traversal,
  // x = 6t. Set cot(altitude) = 1 + 5t, giving shadow x >= 6 - 5t.
  // A midpoint frame of width 1/n perturbs that boundary by <= 2.5/n m.
  // The stepwise shadow grows monotonically, so its onset and the
  // entire integrated exposure differ by <= 2.5/(11n) of the traversal.
  const ShadeMap map({{box(7, -1, 9, 1), 2}}, 1.);
  constexpr Second duration = 1024;
  for (Second n = 1; n <= duration; n *= 2) {
    std::vector<Frame> frames;
    for (Second k = 0; k < n; ++k) {
      const double t = (k + .5) / n;
      frames.push_back({k * duration / n, (k + 1) * duration / n, {std::atan(1. / (1 + 5 * t)), pi / 2}});
    }
    const auto p = map.sequence({{0, 0}, {6, 0}}, frames);
    s.check("moving shadow convergence envelope", p.integrate(0, duration) / duration - 6. / 11., 2.5 / (11 * n) + 1.e-13);
  }
}
void errors(Suite& s) {
  const auto outer = box(0, 0, 5, 5);
  const ShadeMap map({});
  s.require("invalid outer ring", refused([&] { ShadeMap m({{{{0, 0}, {3, 3}, {0, 3}, {2, 0}}, 5}}); }));
  s.require("fold-back", refused([&] { ShadeMap m({{{{0, 0}, {5, 0}, {1, 0}, {3, 4}}, 5}}); }));
  s.require("outside hole", refused([&] { ShadeMap m({{outer, 5, {box(6, 6, 7, 7)}}}); }));
  s.require("overlapping holes", refused([&] { ShadeMap m({{outer, 5, {box(1, 1, 3, 3), box(2, 2, 4, 4)}}}); }));
  s.require("nested holes", refused([&] { ShadeMap m({{outer, 5, {box(1, 1, 4, 4), box(2, 2, 3, 3)}}}); }));
  s.require("touching hole", refused([&] { ShadeMap m({{outer, 5, {box(1, 1, 4, 5)}}}); }));
  s.require("invalid receiver", refused([&] { ShadeMap m({}, -1.); }));
  s.require("invalid height", refused([&] { ShadeMap m({{outer, NAN}}); }));
  s.require("nonfinite point", refused([&] { map.snapshot({{1, 0}, {NAN, 0}}, north); }));
  s.require("empty street", refused([&] { map.snapshot({}, north); }));
  s.require("degenerate segment", refused([&] { map.snapshot({{0, 0}, {0, 0}}, north); }));
  s.require("invalid direction", refused([&] { map.snapshot(street, {pi, 0}); }));
  s.require("temperature unsupported",
            refused([&] { map.snapshot(street, north, Metric::excess({urban::thermal::Field::air, 30.})); }));
  s.require("no time steps", refused([&] { map.sequence(street, {}); }));
}
} // namespace
int main() {
  Suite s;
  shadows(s);
  clocks(s);
  rays(s);
  refinement(s);
  errors(s);
  return s.done();
}
