#include <klimax/zeros/contour.hpp>
#include <klimax/criticality/ising.hpp>
#include "expect.hpp"

using namespace klimax::zeros;
constexpr long double pi = std::numbers::pi_v<long double>;
int main() {
  calx::verification::Suite s;
  Probe field{Axis::field, 0};
  Transform f({1, 0, {{0, -1}, {0, 1}}}, field);
  Box box{-.77L, .49L, 1.L, 2.24L};
  auto root = isolate(f, box);
  s.require("disk contains i pi/2", std::abs(root.z - Complex(0, pi / 2)) <= root.radius);
  s.require("disk inside counted region", root.radius <= 1e-10L && root.radius < 2.24L - root.z.imag());
  s.check("nonzero slope at simple root", std::abs(root.at.derivative) - 1, 1e-12);
  s.require("count and subdivision accounting", root.boundary.evaluations == 2 * root.boundary.segments &&
                                                    root.evaluations > root.boundary.evaluations &&
                                                    root.minimum_fraction > 0 && root.minimum_fraction < 1);
  s.require("empty box", winding(f, {.01L, 2, -pi, pi}).zeros == 0);
  s.require("constant observable", winding(Transform({1, 0, {{4, 3}, {5, 3}}}, field), {-2, 2, -1, 8}).zeros == 0);
  s.require("40 zeros with endpoint phase aliasing", winding(f, {-.5L, .5L, -20 * pi, 20 * pi}).zeros == 40);
  // The first Newton proposal exits the original box.
  auto bad_center = isolate(f, {-.5L, .5L, -1.4L, 1.6L});
  s.check("subdivision recovers a poor starting point", std::abs(bad_center.z - Complex(0, pi / 2)), 1e-10);
  for (int n : {2, 3, 4, 6}) {
    Histogram h{static_cast<std::size_t>(n), 0, {}};
    std::uint64_t c = 1;
    for (int k = 0; k <= n; ++k) {
      h.bins.push_back({0, double(2 * k - n), c});
      c = c * (n - k) / (k + 1);
    }
    auto g = Transform(h, field);
    auto w = winding(g, box);
    s.check("multiplicity of cosh to power " + std::to_string(n), static_cast<double>(w.zeros) - n, 0);
    s.check("additivity for paired repeated zeros " + std::to_string(n), winding(g, {-1, 1, -pi, pi}).turns - 2 * n,
            1e-12);
    rejects<std::domain_error>(s, "repeated zero fails simple isolation", [&] { isolate(g, box); });
  }
  const long double log_ratio = std::log(7.L / 3.L);
  for (auto p : {Probe{Axis::beta, .25L}, Probe{Axis::field, .625L}}) {
    Transform g({7, .5, {{-3, 3, 3}, {3, -3, 7}}}, p);
    auto t = isolate(g, {-.3L, .8L, .1L, .9L});
    auto real = log_ratio / 6 + (p.axis == Axis::field ? -.125L : .25L);
    s.check("absolute field or beta including reference tilt", std::abs(t.z - Complex(real, pi / 6)), 1e-10);
    auto c = isolate(g, {-.3L, .8L, -.9L, -.1L});
    s.check("conjugate region", std::abs(t.z - std::conj(c.z)), 2e-10);
  }
  // On a 2x2 torus Z = 4 cosh(8 beta) + 12.
  auto square = klimax::criticality::ising_torus(2, 2);
  Transform temp(square, {Axis::beta, 0});
  auto t = isolate(temp, {.1L, .6L, .1L, .6L});
  s.require("2x2 Fisher disk contains exact solution", std::abs(t.z - Complex(std::acosh(3.L), pi) / 8.L) < t.radius);
  s.require("2x2 symmetric Fisher pair", winding(temp, {-.6L, .6L, .1L, .6L}).zeros == 2);
  auto b = .5L * std::asinh(1.L);
  auto ly = isolate(Transform(square, {Axis::field, b}), {-.2L, .2L, .25L, .75L});
  // cos(4 theta) exp(8b) + 4 cos(2theta) + 2 + exp(-8b) = 0.
  auto v = std::exp(8 * b);
  auto x = (-4 + std::sqrt(16 - 8 * v * (2 + 1 / v - v))) / (4 * v);
  auto angle = .5L * std::acos(x);
  s.check("2x2 direct field root", std::abs(ly.z - Complex(0, angle)), 1e-10);

  rejects<std::domain_error>(s, "no root in box", [&] { isolate(f, {-.5L, .5L, -1, 1}); });
  rejects<std::domain_error>(s, "zero on edge midpoint", [&] { winding(f, {-1, 1, 0, pi / 2}); });
  rejects<std::domain_error>(s, "zero on corner", [&] { winding(f, {0, 1, pi / 2, pi}); });
  rejects<std::domain_error>(s, "zero elsewhere on edge", [&] { winding(f, {0, 1, .123L, 2.67L}); });
  rejects<std::invalid_argument>(s, "bad ordering", [&] { winding(f, {1, -1, 0, 2}); });
  rejects<std::invalid_argument>(s, "infinite side", [&] { winding(f, {-1, 1, 0, HUGE_VALL}); });
  rejects<std::invalid_argument>(s, "unsafe floor", [&] { winding(f, box, {.floor = 0}); });
  rejects<std::invalid_argument>(s, "unsafe depth", [&] { winding(f, box, {.max_depth = 129}); });
  rejects<std::domain_error>(s, "overlap at edges", [&] { winding(f, box, {.minimum_fraction = .99L}); });
  rejects<std::runtime_error>(s, "evaluation budget", [&] { isolate(f, box, {.max_evaluations = 4}); });
  rejects<std::domain_error>(s, "edge recursion limit", [&] { winding(f, {-1, 1, -20 * pi, 20 * pi}, {.max_depth = 1}); });
  rejects<std::runtime_error>(s, "location below numerical floor",
                              [&] { isolate(f, box, {.location = 1e-18L, .max_depth = 10}); });
  return s.done();
}
