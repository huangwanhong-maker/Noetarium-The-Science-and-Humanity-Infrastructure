#include <geography/remap/overlap.hpp>
#include <calx/verification/check.hpp>

#include <random>

namespace {
using namespace geography::remap;
using calx::verification::Suite;
const auto sphere = Ellipsoid::sphere("unit", 1);
constexpr double pi = std::numbers::pi;
template <class F> void rejects(Suite& s, const char* label, F test) {
  bool caught = false;
  try {
    test();
  } catch (const std::exception&) {
    caught = true;
  }
  s.require(label, caught);
}
void measure(Suite& s) {
  Metric m(sphere), w;
  s.check("sphere area", m.area(-180, 180, -90, 90) - 4 * pi, 3e-15);
  s.check("WGS 84 area", w.area(0, 360, -90, 90) - 510065621724088.5, .2, "m²");
  s.check("sphere octant", m.area(180, 270, 0, 90) - pi / 2, 1e-15);
  s.check("spherical zone", double(m.band(-30, 30)) - 1, 1e-15);
  double d = 90 - 1e-7;
  double r = (90 - d) * pi / 180;
  s.check("tiny polar cap", m.area(0, 360, d, 90) / (pi * r * r) - 1, 3e-15);
  const auto e = Ellipsoid::wgs84();
  s.check("ellipsoid pole", w.area(0, 360, -90, -d) / (pi * r * r * e.a() * e.a() / (1 - e.e2())) - 1, 3e-15);
  // Independent area via the product of principal radii of curvature.
  double worst = 0;
  for (int begin = -90; begin < 90; begin += 10) {
    auto jac = [&](double angle) {
      const double a = angle * pi / 180;
      return std::cos(a) * e.prime_vertical_radius(a) * e.meridian_radius(a);
    };
    long double sum = 0;
    for (int k = 0; k <= 200; ++k)
      sum += jac(begin + .05 * k) * ((k == 0 || k == 200) ? 1 : k % 2 ? 4 : 2);
    double reference = double(sum / 3) * (.05 * pi / 180) * (15 * pi / 180);
    worst = std::max(worst, std::abs(w.area(-5, 10, begin, begin + 10) / reference - 1));
  }
  s.check("18 latitude bands by quadrature", worst, 8e-15);
  s.check("odd ordinate", double(w.ordinate(-76) + w.ordinate(76)), 2e-16);
}
void support(Suite& s) {
  Grid a({0, 30, 60, 90}, {0, 30}), b({-15, 45, 90, 120}, {0, 30});
  Plan p(a, b, sphere);
  Field v{2, 10, NAN}, c{1, .5, 0};
  auto z = means(p, v, c);
  auto y = totals(p, Field{4, 6, NAN}, c);
  const double unit = pi / 12;
  const auto& t = z.cells[0];
  s.check("destination area", t.area - 2 * unit, 1e-15);
  s.check("pairwise overlap area", t.overlap - 1.5 * unit, 1e-15);
  s.check("sampled area", t.covered - 1.25 * unit, 1e-15);
  s.check("fractional support", t.coverage() - .625, 1e-15);
  s.check("observed mean", *t.mean() - 3.6, 1e-15);
  s.check("whole cell density", t.per_area() - 2.25, 1e-15);
  s.check("mean integral", t.integral - 4.5 * unit, 1e-15);
  s.check("input", z.input - 7 * unit, 1e-15);
  s.check("observed area", z.observed_area - 1.5 * unit, 1e-15);
  s.check("total apportioned once", y.cells[0].integral - 7, 2e-15);
  s.check("subcell density", *y.cells[1].mean() - 12 / unit, 1e-13);
  s.check("total conserved", y.transferred - 10, 2e-15);
  s.check("masked contribution", z.cells[1].overlap - 1.5 * unit, 1e-15);
  s.require("no contact", z.cells[2].overlap == 0 && !z.cells[2].mean());
  auto masked = means(p, v, Field(3, 0));
  s.require("missing field", masked.cells[1].overlap > 0 && !masked.cells[1].mean() && masked.observed_area == 0);
  auto partial = totals(Plan(a, Grid({40, 100}, {0, 30}), sphere), Field{4, 6, 1});
  s.check("clipped transfer", partial.transferred - 5, 1e-15);
  s.check("excluded integral", partial.outside - 6, 1e-15);
}
void seam(Suite& s) {
  Plan p(Grid({0, 360}, {-90, 90}), Grid({-30, 30, 330}, {-90, 90}), sphere);
  std::size_t count = 0;
  p.intersections(0, [&](auto x) {
    ++count;
    s.check("reunited seam", x.area - 2 * pi / 3, 1e-15);
    s.check("symmetric first moment", x.dx, 1e-15);
  });
  s.require("one shared source", count == 1);
  s.check("single-source sum", totals(p, Field{12}).transferred - 12, 2e-15);
  Grid a({165, 180, 195, 225}, {-5, 5});
  for (double shift : {-720., -360., 0., 360., 720.}) {
    Plan f(a, Grid({-190 + shift, -170 + shift}, {-5, 5}));
    auto t = means(f, Field{3, 7, 8});
    s.check("regional across date line", *t.cells.front().mean() - 5, 1e-15);
    s.check("date line coverage", t.cells.front().coverage() - 1, 2e-15);
  }
  Plan split(Grid({0, 270}, {-10, 10}), Grid({180, 450}, {-10, 10}), sphere);
  auto z = totals(split, Field{30});
  s.check("disconnected overlap", z.transferred - 20, 4e-15);
  s.check("disconnected support", z.cells[0].coverage() - 2. / 3, 2e-15);
}
void brute(Suite& s) {
  // Integer edges. Enumerate whole one-degree longitude strips on the
  // cylinder, and use latitude sines directly for the independent oracle.
  std::mt19937 gen(1977);
  auto random_axis = [&](int a, int b) {
    Field x{double(a)};
    while (a < b) {
      a = std::min(b, a + int(gen() % 80 + 1));
      x.push_back(a);
    }
    return x;
  };
  double worst = 0, centroid = 0;
  bool unique = true;
  for (int k = 0; k < 80; ++k) {
    int a = int(gen() % 800) - 400, b = int(gen() % 800) - 400;
    Grid src(random_axis(a, a + 360 - gen() % 90), random_axis(-90, 90));
    Grid dst(random_axis(b, b + 360), random_axis(-90, 90));
    Plan p(src, dst, sphere);
    for (std::size_t j = 0; j < dst.size(); ++j) {
      std::vector<Intersection> found(src.size());
      p.intersections(j, [&](auto x) {
        unique &= found[x.source].area == 0;
        found[x.source] = x;
      });
      auto c = j % dst.columns(), r = j / dst.columns();
      for (std::size_t i = 0; i < src.size(); ++i) {
        auto u = i % src.columns(), v = i / src.columns();
        auto lo = std::max(src.latitude()[v], dst.latitude()[r]);
        auto hi = std::min(src.latitude()[v + 1], dst.latitude()[r + 1]);
        double area = 0, x = 0;
        if (hi > lo) {
          double strip = pi / 180 * (std::sin(hi * pi / 180) - std::sin(lo * pi / 180));
          for (auto h = src.longitude()[u] + .5; h < src.longitude()[u + 1]; ++h) {
            if (std::fmod(h - dst.longitude()[c] + 1440., 360.) < dst.longitude()[c + 1] - dst.longitude()[c]) {
              area += strip;
              x += strip * (h - .5 * (src.longitude()[u] + src.longitude()[u + 1])) * pi / 180;
            }
          }
        }
        worst = std::max(worst, std::abs(area - found[i].area));
        centroid = std::max(centroid, std::abs(x - found[i].area * found[i].dx));
      }
    }
  }
  s.require("unique contacts on random grids", unique);
  s.check("80 random grids by longitude strip", worst, 6e-15);
  s.check("80 random longitude moments", centroid, 3e-15);
}
void failures(Suite& s) {
  Grid a({0, 1}, {0, 1});
  Plan p(a, a);
  rejects(s, "empty", [] { Grid({}, {}); });
  rejects(s, "duplicate", [] { Grid({0, 1, 1}, {0, 1}); });
  rejects(s, "reversed", [] { Grid({0, 1}, {0, -1}); });
  rejects(s, "bad latitude", [] { Grid({0, 1}, {0, 91}); });
  rejects(s, "bad span", [] { Grid({-180, 181}, {0, 1}); });
  rejects(s, "nonfinite edge", [] { Grid({NAN, 1}, {0, 1}); });
  rejects(s, "source bounds", [&] { p.source_area(1); });
  rejects(s, "target bounds", [&] { p.intersections(1, [](auto) {}); });
  rejects(s, "invalid ellipsoid", [] { Metric m(Ellipsoid::sphere("bad", INFINITY)); });
  rejects(s, "missing observed value", [&] { means(p, Field{NAN}); });
  rejects(s, "observed infinite total", [&] { totals(p, Field{INFINITY}); });
  rejects(s, "wrong field size", [&] { totals(p, Field{}); });
  rejects(s, "wrong mask size", [&] { means(p, Field{3}, Field{1, 1}); });
  rejects(s, "infinite fraction", [&] { means(p, Field{2}, Field{INFINITY}); });
  rejects(s, "negative fraction", [&] { means(p, Field{3}, Field{-.1}); });
  rejects(s, "overflow", [&] { means(p, Field{1e308}); });
}
} // namespace

int main() {
  Suite s;
  measure(s);
  support(s);
  seam(s);
  brute(s);
  failures(s);
  return s.done();
}
