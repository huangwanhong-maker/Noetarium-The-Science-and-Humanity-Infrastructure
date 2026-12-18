#include <developmental_biology/growth/deformation.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
using namespace developmental_biology::growth;
using calx::verification::Suite;
const Landmarks p{{0, 0}, {2, .1}, {2.4, 1.6}, {1, 2.8}, {-.3, 1.2}, {.8, .8}, {1.45, 1.7}};
const Landmarks q{{.1, -.1}, {2.2, .3}, {2.8, 2.2}, {.7, 3.1}, {-.4, .9}, {.85, .67}, {1.25, 1.55}};
template<class F> bool rejected(F f) {
  try { f(); }
  catch (const std::logic_error&) { return true; }
  return false;
}

void scipy(Suite& s, double lambda, Complex reference, Matrix2 jacobian, double rms, double deletion) {
  ThinPlateSpline fit(p, q, lambda);
  const Complex x{1.09, 1.22};
  const auto r = fit.evaluate(x);
  s.check("SciPy thin-plate value", std::abs(r.point - reference), 5e-14);
  s.check("affine and nonlinear decomposition", std::abs(r.affine_part + r.bending_part - fit(x)), 2e-15);
  double error = 0;
  for (int i = 0; i < 2; ++i)
    for (int j = 0; j < 2; ++j)
      error = std::hypot(error, r.gradient[i][j] - jacobian[i][j]);
  s.check("independent fourth-order differences of SciPy fit", error, 3e-11);
  s.check("SciPy fit RMS error", fit.rms_residual() - rms, 2e-14);
  const auto loo = fit.leave_one_out();
  s.check("SciPy deletion refits", detail::norm(loo) / std::sqrt(p.size()) - deletion, 3e-13);
  double leave = 0, derivative = 0;
  for (std::size_t i = 0; i < p.size(); ++i) {
    auto a = p, b = q;
    a.erase(a.begin() + i);
    b.erase(b.begin() + i);
    ThinPlateSpline refit(a, b, lambda);
    leave = std::max(leave, std::abs(q[i] - refit(p[i]) - loo[i]));
    // The radial first derivative exists at each knot.
    const auto J = fit.evaluate(p[i]).gradient;
    constexpr double h = 1.e-5;
    const auto d = (fit(p[i] + h) - fit(p[i] - h)) / (2 * h);
    derivative = std::max(derivative, std::abs(d - Complex(J[0][0], J[1][0])));
  }
  s.check("deletion identity at all landmarks", leave, 3e-13);
  s.check("knot derivatives", derivative, 3e-10);
  auto a = p, b = q;
  const Complex source_shift{3, -4}, target_shift{-2, .7};
  for (auto& z : a) z = 7. * z + source_shift;
  for (auto& z : b) z = 3. * z + target_shift;
  ThinPlateSpline scaled(a, b, lambda * 49);
  s.check("source and target units", std::abs(scaled(7. * x + source_shift) - 3. * r.point - target_shift), 1e-13);
  s.check("roughness units", scaled.roughness() * 49. / 9. - fit.roughness(), 2e-13);
  s.check("area equals stretch product", r.signed_area_ratio - r.maximum_stretch * r.minimum_stretch, 2e-15);
}

void strain(Suite& s) {
  const double axis = .47;
  auto f = [&](Complex z) {
    const auto u = z * std::polar(1., -axis);
    return Complex{2, -1} + std::polar(1., -.81) * Complex{2 * u.real(), .7 * u.imag()};
  };
  Landmarks target;
  for (auto z : p) target.push_back(f(z));
  for (double smoothing : {0., 1.e8}) {
    ThinPlateSpline affine(p, target, smoothing);
    const Complex x{.72, 1.4};
    const auto r = affine.evaluate(x);
    s.check("affine reproduction", std::abs(r.point - f(x)), 1e-13);
    s.check("zero bending for affine growth", affine.roughness(), 1e-26);
    s.check("major stretch", r.maximum_stretch - 2., 2e-14);
    s.check("minor stretch", r.minimum_stretch - .7, 2e-14);
    s.check("Green shear strain", r.green_strain[0][1] - .25 * (4. - .49) * std::sin(2 * axis), 2e-14);
    s.check("reference principal axis", r.principal_angle.value() - axis, 2e-14);
    s.check("log area per unit time", r.logarithmic_area_rate(2.) - .5 * std::log(1.4), 2e-14);
  }
  const Landmarks triangle{{0., 0.}, {1., 0.}, {.2, .9}};
  const ThinPlateSpline exact(triangle, triangle);
  s.check("three noncollinear controls are purely affine", exact.roughness(), 0.);
  s.check("three-point reproduction", std::abs(exact({.1, .2}) - Complex{.1, .2}), 2e-15);
  s.require("no deletion fit for a triangle", rejected([&] { exact.leave_one_out(); }));
  // The four square corners support the moment-free radial weights
  // (+2,-2,+2,-2), an eigenvector of the kernel with eigenvalue log(2).
  const Landmarks square{{0., 0.}, {1., 0.}, {1., 1.}, {0., 1.}};
  auto distorted = square;
  for (std::size_t i = 0; i < 4; ++i) distorted[i] += (i % 2 ? -2. : 2.) * std::log(2.);
  const ThinPlateSpline ripple(square, distorted);
  s.check("closed-form nonaffine roughness", ripple.roughness() - 16 * std::log(2.), 4e-13);
  s.require("local fold beside regular region",
            ripple.evaluate(0.).inverted() && !ripple.evaluate({.5, .5}).inverted());
  s.check("exact gradient at a folded corner",
          ripple.evaluate(0.).signed_area_ratio - 1 + 2 * std::log(2.), 3e-14);
  const auto identity = ThinPlateSpline(p, p).evaluate(.5);
  s.require("isotropic stretch has no unique axis", !identity.principal_angle);
  auto mirror = p;
  for (auto& z : mirror) z = std::conj(z);
  const auto flip = ThinPlateSpline(p, mirror).evaluate(.5);
  s.require("reflection is an inversion", flip.inverted() && !flip.collapsed);
  s.require("refuse area growth after inversion", rejected([&] { flip.logarithmic_area_rate(1.); }));
  const auto flat = ThinPlateSpline(p, Landmarks(p.size(), 1.)).evaluate(.5);
  s.require("constant warp is a collapse", flat.collapsed && !flat.inverted());
  s.require("positive time required", rejected([&] { identity.logarithmic_area_rate(0.); }));
}

void invalid(Suite& s) {
  s.require("negative smoothing", rejected([] { ThinPlateSpline bad(p, q, -1.); }));
  s.require("count mismatch", rejected([] { ThinPlateSpline bad(p, {1., 2., 3.}); }));
  s.require("duplicate sources", rejected([] { ThinPlateSpline bad({1., 1., 2.}, {0., 1., 2.}, 1.); }));
  s.require("affine rank deficiency", rejected([] { ThinPlateSpline bad({1., 2., 3.}, {0., 1., 2.}); }));
  s.require("invalid query", rejected([] { ThinPlateSpline(p, q)(std::numeric_limits<double>::infinity()); }));
  s.require("deletion leaves collinear data", rejected([] {
    ThinPlateSpline({0., 1., 2., {0., 1.}}, {0., 1., 2., {1., 1.}}).leave_one_out();
  }));
}
} // namespace

int main() {
  Suite s;
  scipy(s, 0., {.994968311219347, 1.0192127655882508},
        {{{1.0163846311465423, -.36835689291497836}, {.11168551915093547, .805231122375331}}},
        0., .43863508221111686);
  scipy(s, .23, {1.0082398112799056, 1.0468914973520016},
        {{{1.053476815409497, -.3089298665959195}, {.15200195990642634, .8743079030389586}}},
        .034370593575717936, .4215799052612243);
  strain(s);
  invalid(s);
  return s.done();
}
