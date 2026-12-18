#include <developmental_biology/growth/outlines.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace {
using namespace developmental_biology::growth;
using calx::verification::Suite;
const Landmarks leaf{{0., 0.}, {.36, .31}, {1.4, .78}, {.81, 1.2}, {1.2, 1.7},
                     {0., 3.4}, {-.82, 1.7}, {-.65, 1.34}, {-1.2, .71}, {-.31, .33}};
template<class F> bool rejected(F f) {
  try { f(); }
  catch (const std::logic_error&) { return true; }
  return false;
}

void pyefd(Suite& s) {
  // Unnormalized PyEFD 1.7.0 coefficients for the cyclic polygon. The
  // generator also integrates pointwise error over each linear edge.
  const EllipticFourier model(leaf, 6);
  constexpr double reference[][4] = {
    {-.09702478888628875, 1.033565575219246, -1.378242031638158, -.12508125110276178},
    {-.03392845136146001, .15928658916663158, .15539845078121817, .09156711713098507},
    {.02119144320250257, .07824301909171189, -.10708157377445922, -.037272991985451},
    {-.01893110143834684, -.015365213722529502, .006092641142245846, .026866362445402057},
    {.015599531202780834, -.10621809762436374, -.05148407719483572, -.03220541780966105},
    {.027822008122607454, -.05342615461578005, -.009939986129677813, .015761816281134943}};
  double error = 0;
  for (std::size_t i = 0; i < 6; ++i) {
    const auto [c, b] = model.coefficients()[i];
    error = std::max(error, std::abs(c - Complex{reference[i][0], reference[i][2]}));
    error = std::max(error, std::abs(b - Complex{reference[i][1], reference[i][3]}));
  }
  s.check("PyEFD coefficients through order six", error, 4e-15);
  s.check("PyEFD perimeter centroid", std::abs(model.center() - Complex{.11825954473202792, 1.5098620272967243}), 4e-15);
  s.check("Parseval residual vs edge quadrature", model.rms_error() - .06047657239508602, 8e-15);
  s.check("bilateral residual vs reflected quadrature", model.bilateral_asymmetry({0., 3.4}) - .10829523608358275,
          4e-15);
  s.check("periodic reconstruction", std::abs(model.point(-.25) - model.point(.75)), 1e-15);
  s.check("zero order is the centroid", std::abs(model.point(.4, 0) - model.center()), 1e-15);
}

void invariants(Suite& s) {
  const EllipticFourier a(leaf, 24);
  auto changed = leaf;
  const auto angle = std::polar(2.3, 2.38);
  const Complex shift{3., -1.};
  for (auto& z : changed) z = angle * z + shift;
  const EllipticFourier transformed(changed, 24);
  s.check("perimeter length units", transformed.perimeter() / a.perimeter() - 2.3, 1e-14);
  s.check("signed polygon area units", transformed.polygon_area() / a.polygon_area() - 2.3 * 2.3, 1e-14);
  s.check("transformed perimeter centroid", std::abs(transformed.center() - shift - angle * a.center()), 3e-15);
  s.check("raw reconstruction follows pose", std::abs(transformed.point(.37) - shift - angle * a.point(.37)), 3e-15);
  s.check("asymmetry independent of pose", transformed.bilateral_asymmetry(changed[5]) - a.bilateral_asymmetry(leaf[5]),
          1e-15);
  std::rotate(changed.begin(), changed.begin() + 3, changed.end());
  const EllipticFourier b(changed, 24);
  std::reverse(changed.begin(), changed.end());
  changed.push_back(changed.front()); // optional duplicate closure
  const EllipticFourier reversed(changed, 24);
  s.check("cyclic shift, phase, scale and position", outline_distance(a, b), 4e-15);
  s.check("reversed traversal and explicit closure", outline_distance(a, reversed), 4e-15);
  s.check("reversal changes raw signed area", b.reconstructed_area() + reversed.reconstructed_area(), 1e-14);
  const auto h = b.normalized().front();
  s.check("first axis is positive unit real", std::abs(h.cosine - 1.) + std::abs(h.sine.real()), 2e-15);
  s.require("first minor axis", h.sine.imag() > 0 && h.sine.imag() < 1);
  auto reflected = leaf;
  for (auto& z : reflected) z = std::conj(z);
  s.require("reflection retained", outline_distance(a, EllipticFourier(reflected, 24)) > .02);

  auto split = leaf;
  split.insert(split.begin() + 3, .5 * (leaf[2] + leaf[3]));
  const EllipticFourier resampled(split, 24);
  s.check("same linear edge split in two", outline_distance(a, resampled), 1e-14);
  double drift = 0;
  for (int j = 0; j < 100; ++j)
    drift = std::max(drift, std::abs(a.point(j / 100.) - resampled.point(j / 100.)));
  s.check("unchanged raw boundary after edge subdivision", drift, 1e-15);
}

void diamond(Suite& s) {
  const Landmarks points{1., {0., 1.}, -1., {0., -1.}};
  const EllipticFourier d(points, 128);
  constexpr double pi = std::numbers::pi, c = 8. / (pi * pi);
  const auto& h = d.coefficients();
  s.check("diamond area", d.polygon_area() - 2., 1e-15);
  s.check("diamond triangular wave", std::abs(h[0].cosine - c) + std::abs(h[0].sine - Complex{0., c}), 1e-15);
  s.check("third harmonic handedness", std::abs(h[2].sine + Complex{0., c / 9}), 1e-15);
  s.check("even harmonic vanishes", std::abs(h[1].cosine) + std::abs(h[1].sine), 1e-15);
  s.check("exact first harmonic area", d.reconstructed_area(1) - pi * c * c, 1e-15);
  s.check("area from many harmonics", d.reconstructed_area() - d.polygon_area(), 1e-6);
  s.check("exact boundary second moment", d.rms_error(0) - std::sqrt(2. / 3), 1e-15);
  s.check("first retained fraction", d.retained_power(1) - 1.5 * c * c, 1e-15);
  s.require("truncation reduces error", d.rms_error(1) > d.rms_error(5) && d.rms_error(5) > d.rms_error());
  s.check("bilateral symmetry of the diamond", d.bilateral_asymmetry(-1.), 2e-14);
  s.require("degenerate first ellipse rejected for normalization", rejected([&] { d.normalized(); }));
  const EllipticFourier symmetric({0., {1., .4}, {.7, 1.3}, {0., 3.7}, {-.7, 1.3}, {-1., .4}}, 35);
  s.check("uneven edge lengths on a symmetric leaf", symmetric.bilateral_asymmetry({0., 3.7}), 2e-14);
}

void invalid(Suite& s) {
  const EllipticFourier a(leaf, 4);
  s.require("zero order input", rejected([] { EllipticFourier bad(leaf, 0); }));
  s.require("duplicate vertex", rejected([] { EllipticFourier bad({0., 1., 1., {0., 1.}}, 3); }));
  s.require("self-crossing polygon", rejected([] { EllipticFourier bad({0., {3., 1.}, {0., 1.}, 2.}, 3); }));
  s.require("backtracking edge", rejected([] { EllipticFourier bad({0., 2., 1., {0., 1.}}, 3); }));
  s.require("nonfinite outline", rejected([] { EllipticFourier bad({0., 1., {2., NAN}}, 3); }));
  s.require("insufficient vertices after closure", rejected([] { EllipticFourier bad({0., 1., 0.}, 3); }));
  s.require("missing harmonics", rejected([&] { a.point(0., 5); }));
  s.require("undefined phase", rejected([&] { a.point(std::numeric_limits<double>::infinity()); }));
  s.require("undefined base-tip axis", rejected([&] { a.bilateral_asymmetry(leaf.front()); }));
  s.require("inconsistent orders", rejected([&] { outline_distance(a, EllipticFourier(leaf, 2)); }));
}
} // namespace

int main() {
  Suite s;
  pyefd(s);
  invariants(s);
  diamond(s);
  invalid(s);
  return s.done();
}
