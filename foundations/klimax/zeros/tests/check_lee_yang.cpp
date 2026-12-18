#include <klimax/zeros/lee_yang.hpp>
#include <klimax/zeros/ring.hpp>
#include <klimax/criticality/ising.hpp>
#include "expect.hpp"

using namespace klimax::zeros;
using klimax::criticality::ising_torus;
constexpr auto pi = std::numbers::pi_v<long double>;

using Density = std::map<std::pair<int, int>, std::uint64_t>;
static Density enumerate_ring(int n) {
  Density density;
  for (int state = 0; state < (1 << n); ++state) {
    auto spin = [&](int i) { return 2 * ((state >> (i % n)) & 1) - 1; };
    int e = 0, m = 0;
    for (int i = 0; i < n; ++i) {
      e -= spin(i) * spin(i + 1);
      m += spin(i);
    }
    ++density[{e, m}];
  }
  return density;
}
int main() {
  calx::verification::Suite s;
  for (int n : {2, 3, 4, 7, 10}) {
    Density density;
    auto h = ising_ring(n);
    for (auto b : h.bins)
      density[{int(b.energy), int(b.order)}] = b.count;
    s.require("ring density by exhaustive enumeration " + std::to_string(n), density == enumerate_ring(n));
  }
  long double edge = std::asin(std::exp(-2.L)), previous = pi;
  for (int n : {4, 8, 16, 32, 60, 63}) {
    auto h = ising_ring(n);
    auto name = "ring " + std::to_string(n);
    std::uint64_t total = 0;
    for (auto b : h.bins)
      total += b.count;
    s.require(name + " configuration count", total == (std::uint64_t(1) << n));
    auto roots = positive_axis(h, 1, 2, 1.5L);
    for (int j = 1; j <= 2; ++j) {
      auto root = roots.roots[j - 1];
      auto tag = name + " root " + std::to_string(j);
      auto c = std::cos(pi * (2 * j - 1) / (2 * n));
      auto d = std::exp(-4.L);
      // Transfer eigenvalues give cos(theta)=sqrt(1-d) cos(phi).
      auto exact = std::acos(std::sqrt(1 - d) * c);
      auto slope = -2 * d * c / (std::sqrt(1 - d) * std::sin(exact));
      s.require(tag + " within radius", std::abs(root.theta - exact) <= root.radius && root.radius <= 1e-10L);
      s.check(tag + " analytic thermal derivative", root.slope - slope, 3e-10);
      s.require(tag + " simple root", root.residual < 1e-12 && (j == 1 ? root.derivative < 0 : root.derivative > 0));
    }
    auto theta = roots.roots[0].theta;
    s.require(name + " approaches nonzero Yang-Lee edge", edge < theta && theta < previous);
    previous = theta;
  }
  auto bc = .5L * std::asinh(1.L);
  auto h = ising_torus(4, 4);
  auto r = ratio(h, bc, 1.45L);
  auto dt = 1e-6L;
  auto dr = (ratio(h, bc + dt, 1.45L).value - ratio(h, bc - dt, 1.45L).value) / (2 * dt);
  s.check("ratio thermal derivative", r.slope - dr, 2e-9);
  auto g = Transform(h, {Axis::field, bc});
  for (std::size_t j = 0; j < 2; ++j) {
    auto z = r.field.roots[j];
    auto root = isolate(g, {-.04L, .04L, z.theta - .05L, z.theta + .05L});
    s.require("axis root agrees with 2D isolation", std::abs(root.z - Complex(0, z.theta)) < root.radius + z.radius);
    s.check("theta derivative agrees with complex derivative", root.at.derivative.imag() + z.derivative, 5e-8);
  }

  auto inverse = ratio_crossing(ising_torus(6, 6), ising_torus(7, 7), {.40, .50, 7. / 6}, 1.45L);
  s.check("two ratios coincide", inverse.small.value - inverse.large.value, 1e-12);
  s.check("independent 6 to 7 estimate", inverse.small.beta - .439482L, 1e-6);
  s.require("transverse local sensitivity", inverse.slope_difference > 0 && inverse.local_beta_error < 1e-9);
  s.check("approaches 2D Ising field exponent", inverse.field_exponent - 1.875L, .004);
  s.check("approaches 2D Ising thermal exponent", inverse.inverse_nu.value() - 1, .004);

  Histogram duplicate{1, 0, {{0, -1, 2}, {0, 1}, {0, 1}}};
  auto first = positive_axis(duplicate, 0, 1, pi);
  s.check("duplicate bins and root on subdivision", first.roots.at(0).theta - pi / 2, 1e-13);
  s.check("root independent of beta", first.roots.at(0).slope, 0);
  auto ladder = positive_axis(duplicate, 0, 20, 20 * pi);
  s.check("no skipped oscillations", ladder.roots.at(19).theta - 19.5L * pi, 1e-12);
  // Spin symmetry ensures a real characteristic function. It does not
  // imply the Lee-Yang theorem, even at a single size.
  Histogram off_axis{2, 0, {{0, -1}, {0, 0, 4}, {0, 1}}};
  auto q = isolate(Transform(off_axis, {Axis::field, 0}), {1, 2, 2, 4});
  s.check("symmetric model with off-axis zero", std::abs(q.z - Complex(std::acosh(2.L), pi)), 1e-10);
  rejects<std::domain_error>(s, "no angular zero", [&] { positive_axis(off_axis, 0, 1, 2 * pi); });
  rejects<std::domain_error>(s, "multiple angular zero",
                             [&] { positive_axis({1, 0, {{0, -1}, {0, 0, 2}, {0, 1}}}, 0, 1, 4); });
  rejects<std::domain_error>(s, "endpoint angular zero", [&] { positive_axis(duplicate, 0, 1, pi / 2); });
  rejects<std::domain_error>(s, "too few angular roots", [&] { positive_axis(duplicate, 0, 2, pi); });
  rejects<std::invalid_argument>(s, "asymmetric joint energy",
                                 [&] { positive_axis({1, 0, {{0, -1}, {1, 1}}}, 0, 1, pi); });
  rejects<std::invalid_argument>(s, "asymmetric counts", [&] { positive_axis({1, 0, {{0, -1, 2}, {0, 1}}}, 0, 1, pi); });
  rejects<std::overflow_error>(s, "count overflow",
                               [&] { positive_axis({1, 0, {{0, 1, UINT64_MAX}, {0, 1}}}, 0, 1, pi); });
  rejects<std::domain_error>(s, "insufficient overlap",
                             [&] { positive_axis(h, bc, 1, 1.45L, {.minimum_fraction = .99L}); });
  rejects<std::runtime_error>(s, "finite angular budget", [&] { positive_axis(h, bc, 1, 1.45L, {.max_evaluations = 3}); });
  rejects<std::runtime_error>(s, "unresolved angle", [&] { positive_axis(h, bc, 1, 1.45L, {.location = 1e-20L}); });
  rejects<std::invalid_argument>(s, "empty angular range", [&] { positive_axis(h, bc, 1, 0); });
  rejects<std::invalid_argument>(s, "no requested roots", [&] { positive_axis(h, bc, 0, 1); });
  auto larger = ising_torus(5, 5);
  rejects<std::invalid_argument>(s, "size ordering", [&] { ratio_crossing(larger, h, {.40, .50, 1.25}, 1.45L); });
  rejects<std::invalid_argument>(s, "invalid bracket", [&] { ratio_crossing(h, larger, {.50, .40, 1.25}, 1.45L); });
  rejects<std::domain_error>(s, "no isolated ratio crossing", [&] { ratio_crossing(h, larger, {.46, .50, 1.25}, 1.45L); });
  rejects<std::domain_error>(s, "ratio overlap threshold", [&] { ratio_crossing(h, larger, {.4, .5, 1.25, .99}, 1.45L); });
  rejects<std::invalid_argument>(s, "self-coupled site", [&] { ising_ring(1); });
  rejects<std::invalid_argument>(s, "excessive ring size", [&] { ising_ring(64); });
  return s.done();
}
