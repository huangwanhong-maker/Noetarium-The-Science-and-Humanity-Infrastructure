#include <geography/remap/arcs.hpp>
#include <calx/verification/check.hpp>

#include <random>

namespace {
using namespace geography::swath;
using calx::verification::Suite;
constexpr double pi = std::numbers::pi;

Polygon wedge(double west, double east) { return Polygon({{west, 0}, {east, 0}, {0, 90}}); }
void elementary(Suite& s) {
  auto q = wedge(0, 90);
  s.check("octant", double(q.solid_angle()) - pi / 2, 1e-15);
  s.check("reversed", double(Polygon({{0, 90}, {90, 0}, {0, 0}}).solid_angle()) - pi / 2, 1e-15);
  s.check("coincidence", double(intersection(q, q)) - pi / 2, 1e-15);
  s.check("shared edge", double(intersection(q, wedge(-10, 0))), 1e-15);
  s.check("shared pole", double(intersection(q, wedge(100, 156))), 1e-15);
  s.check("nested", double(intersection(q, wedge(45, 60))) - pi / 12, 2e-15);
  s.check("date line", double(intersection(wedge(170, -160), wedge(-179, -150))) - 19 * pi / 180, 1e-15);
  s.check("separate hemispheres", double(intersection(q, Polygon({{180, -5}, {-170, -5}, {180, -80}}))), 0);
  s.require("pole included", q.contains({-160, 90}));
  s.require("boundary included", q.contains({0, 85}));
  s.require("negative latitude", !q.contains({25, -1}));
  s.require("longitude equivalent", q.contains({740, 20}));
  s.require("central point", q.contains({30, 20}));
  Polygon cap({{-120, 80}, {0, 80}, {120, 80}});
  s.require("polar cap includes pole", cap.contains({45, 90}) && !cap.contains({0, 70}));
  s.check("cap trisection", double(3 * intersection(cap, wedge(0, 120)) - cap.solid_angle()), 1e-15);
}
// A plane at unit distance supplies a gnomonic chart. Its rectangles
// have an independent analytic solid angle by integrating (1+x²+y²)^(-3/2).
Point corner(double x, double y) { return {180 / pi * std::atan(x), 180 / pi * std::atan2(y, std::hypot(1., x))}; }
struct Box {
  double left, right, bottom, top;
  Polygon polygon() const {
    return Polygon({corner(left, bottom), corner(right, bottom), corner(right, top), corner(left, top)});
  }
  double area() const {
    auto f = [](double x, double y) { return std::atan(x * y / std::sqrt(1 + x * x + y * y)); };
    if (right <= left || top <= bottom) return 0;
    return f(right, top) - f(left, top) - f(right, bottom) + f(left, bottom);
  }
  Box meet(Box b) const {
    return {std::max(left, b.left), std::min(right, b.right), std::max(bottom, b.bottom), std::min(top, b.top)};
  }
};
void random_boxes(Suite& s) {
  std::mt19937 gen(1039);
  auto next = [&]() { return (gen() % 10000) / 10000.; };
  auto random = [&]() {
    double x = 2 * next() - 1, y = 2 * next() - 1;
    return Box{x, x + next() + .05, y, y + next() + .05};
  };
  double area = 0, contact = 0, symmetry = 0;
  int overlap = 0;
  for (int i = 0; i < 5000; ++i) {
    Box a = random(), b = random();
    Polygon p = a.polygon(), q = b.polygon();
    area = std::max(area, std::abs(double(p.solid_angle()) - a.area()));
    double z = double(intersection(p, q));
    if (z > 1e-14) ++overlap;
    contact = std::max(contact, std::abs(z - a.meet(b).area()));
    symmetry = std::max(symmetry, std::abs(z - double(intersection(q, p))));
  }
  s.require("nontrivial intersections", overlap > 800);
  s.check("5000 gnomonic rectangles", area, 1e-15);
  s.check("5000 intersections by analytic primitive", contact, 1e-15);
  s.check("swapped clipping order", symmetry, 1e-15);
  Box small{0, 1e-8, 0, 1e-8};
  s.check("tiny near-axis square", double(small.polygon().solid_angle()) / small.area() - 1, 2e-15);
  double d = 1e-5;
  Polygon small_polar({{45, 90 - d}, {135, 90 - d}, {225, 90 - d}, {315, 90 - d}});
  double h = std::tan(pi / 180 * (90 - (90 - d))) / std::sqrt(2.);
  s.check("tiny polar square", double(small_polar.solid_angle()) / Box{-h, h, -h, h}.area() - 1, 1e-8);
  s.check("six cube faces cover sphere", double(6 * Box{-1, 1, -1, 1}.polygon().solid_angle()) - 4 * pi, 5e-15);
}
void invalid(Suite& s) {
  auto reject = [&](const char* label, std::vector<Point> v) {
    bool caught = false;
    try {
      Polygon p(v);
    } catch (const std::invalid_argument&) {
      caught = true;
    }
    s.require(label, caught);
  };
  reject("empty", {});
  reject("two points", {{0, 1}, {1, 0}});
  reject("pole twice", {{0, 0}, {90, 0}, {0, 90}, {90, 90}});
  reject("duplicate endpoint", {{0, 0}, {90, 0}, {0, 90}, {0, 0}});
  reject("antipodal", {{0, 0}, {180, 0}, {0, 60}});
  reject("invalid latitude", {{0, -91}, {90, 0}, {0, 60}});
  reject("nonfinite", {{NAN, 0}, {90, 0}, {0, 60}});
  reject("collinear", {{0, 0}, {1, 0}, {2, 0}});
  reject("concave", {{0, 0}, {1, 0}, {.5, .3}, {1, 1}, {0, 1}});
  reject("crossed edges", {{0, 0}, {1, 1}, {0, 1}, {1, 0}});
  reject("outside hemisphere", {{-120, 5}, {0, -60}, {120, 5}, {0, 80}});
}
} // namespace
int main() {
  Suite s;
  elementary(s);
  random_boxes(s);
  invalid(s);
  return s.done();
}
