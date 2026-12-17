// A synthetic survey with hand-counted pairs, analytic multipoles, a Gaussian Hankel
// transform and a mock ensemble whose covariance inverse is known. No cached data.

#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/cosmology/structure.hpp>
#include <astronomy/large_scale_structure/bispectrum.hpp>
#include <astronomy/large_scale_structure/mocks.hpp>
#include <astronomy/large_scale_structure/pairs.hpp>
#include <calx/verification/check.hpp>

namespace ls = astronomy::large_scale_structure;
namespace ac = astronomy::cosmology;
using std::numbers::pi;

namespace {
template <class Exception = std::invalid_argument, class F>
bool rejects(F test) {
  try { test(); } catch (const Exception&) { return true; }
  return false;
}

void check_angles(calx::verification::Suite& s) {
  const ac::Distances fiducial(ac::planck_2018());
  const auto point = ls::from_sky(fiducial, pi / 2, pi / 6, 0.5, ls::fkp_weight(0.0002, 5000));
  s.check("FKP weight at nP = 1", point.weight - 0.5, 1e-15);
  const double d = fiducial.space().comoving_distance(0.5) / ac::megaparsec;
  s.check("sky coordinates and radial distance from direct integration",
          std::hypot(point.position[0], point.position[1] - d * std::sqrt(0.75), point.position[2] - d / 2), 1e-3, "Mpc");
  auto curved = ac::planck_2018();
  curved.curvature = 0.02;
  const ac::Distances other(curved);
  const auto q = ls::dilation(other, fiducial, 0.5);
  s.check("transverse dilation follows comoving angular diameter distance",
          q.transverse - other.space().transverse_distance(0.5) / (d * ac::megaparsec), 1e-6);
  s.check("radial dilation is inverse to the expansion rate",
          q.radial - fiducial.space().hubble(2.0 / 3) / other.space().hubble(2.0 / 3), 1e-14);
  s.require("reject a curved Cartesian fiducial", rejects([&] { ls::from_sky(other, 0, 0, 0.5); }));
  s.require("reject out-of-range declination", rejects([&] { ls::from_sky(fiducial, 0, 2, 0.5); }));
  s.require("reject invalid number density", rejects([] { ls::fkp_weight(-1, 1); }));
}

void check_counts(calx::verification::Suite& s) {
  // All along the same ray. A separation exactly on an internal edge belongs in the next bin.
  std::vector<ls::Tracer> galaxies{{{10, 0, 0}, 1}, {{11, 0, 0}, 2}, {{13, 0, 0}, 3}};
  const std::vector<ls::Tracer> randoms{{{10.5, 0, 0}, 1}, {{11.5, 0, 0}, 1}, {{14.5, 0, 0}, 2}};
  const std::array edges{0., 2., 6., 9.};
  const auto shells = ls::landy_szalay(galaxies, randoms, edges, 2);
  const auto& cell = shells[0].cells[1];
  s.check("weighted DD for 0 ≤ s < 2", cell.dd - 2.0 / 11, 1e-15);
  s.check("weighted DR for 0 ≤ s < 2", cell.dr - 15.0 / 24, 1e-15);
  s.check("weighted RR for 0 ≤ s < 2", cell.rr - 1.0 / 5, 1e-15);
  s.check("DD in the second shell includes s = 2", shells[1].cells[1].dd - 9.0 / 11, 1e-15);
  const double xi = (2.0 / 11 - 2 * 15.0 / 24 + 0.2) / 0.2;
  const auto x = shells[0].project().value();
  s.check("Landy–Szalay on supported μ only", x.measured[0] - xi, 1e-14);
  s.check("quadrupole integrates L2 over [1/2,1]", x.measured[1] - xi * 15 / 8, 1e-14);
  s.check("hexadecapole integrates L4 over [1/2,1]", x.measured[2] + xi * 135 / 128, 1e-14);
  s.check("a narrow window mixes all true moments into the monopole", x.predict({1, 2, 3})[0] - 6, 1e-14);
  s.check("the randoms cover half the angular bins", x.coverage - 0.5, 0);
  s.require("no estimate for missing RR", !shells[0].cells[0].correlation() && !shells.back().project());
  for (auto& p : galaxies) p.weight *= 1e200;
  s.check("rescaling weights leaves ξ unchanged", ls::landy_szalay(galaxies, randoms, edges, 1)[0].project()->measured[0] - xi, 1e-14);
  s.require("a positive angular cut removes all radial pairs", !ls::landy_szalay(galaxies, randoms, edges, 2, 0.001)[0].project());
  const std::array all{0., 10.};
  const std::vector<ls::Tracer> d{{{1, 0, 0}}, {{2, 0, 0}}, {{0, 1, 0}}}, r{{{3, 0, 0}}, {{4, 0, 0}}, {{0, 3, 0}}};
  const auto full = ls::landy_szalay(d, r, all, 1);
  s.check("all pairs in a single bin give the integral constraint", full[0].project()->measured[0], 1e-14);
  const auto cut = ls::landy_szalay(d, r, all, 1, 0.1)[0].project().value();
  // DD = RR = 2/3 and DR = 4/9 after the cut. The two RR cosines are 0 and 7/25.
  s.check("θ cut applies to all three counts, preserving their original normalization", cut.measured[0] - 2.0 / 3, 1e-14);
  s.check("finite-cell angular window follows actual random directions", cut.window[0][1] - (3 * 49.0 / 625 - 2) / 4, 1e-14);
  s.check("separation follows surviving random pairs", cut.separation - (std::sqrt(18.) + 5) / 2, 1e-14);
  s.require("reject repeated edges", rejects([&] { ls::landy_szalay(d, r, std::array{0., 2., 2.}, 1); }));
  s.require("reject zero angular bins", rejects([&] { ls::landy_szalay(d, r, all, 0); }));
  galaxies[0].weight = -1;
  s.require("reject negative weights", rejects([&] { ls::landy_szalay(galaxies, r, all, 1); }));
  const std::vector<ls::Tracer> antipodal{{{1, 0, 0}}, {{-1, 0, 0}}};
  s.require("reject an undefined midpoint", rejects<std::domain_error>([&] { ls::landy_szalay(antipodal, r, all, 1); }));
}

void check_spectra(calx::verification::Suite& s) {
  const ac::MatterPower power({0.01, 0.1, 1}, {1e4, 1e2, 1});  // P(k) = k⁻²
  constexpr double b = 1.8, f = 0.7;
  const ls::Multipoles kaiser{b * b + 2 * b * f / 3 + f * f / 5, 4 * b * f / 3 + 4 * f * f / 7, 8 * f * f / 35};
  const auto p = ls::power_multipoles(power, 0.25, {b, f});
  s.check("linear Kaiser monopole", p[0] / 16 - kaiser[0], 1e-13);
  s.check("linear Kaiser quadrupole", p[1] / 16 - kaiser[1], 1e-13);
  s.check("linear Kaiser hexadecapole", p[2] / 16 - kaiser[2], 1e-13);
  const ls::RedshiftSpace ap{b, f, 2, {2, 3}};
  s.check("transverse dilation and volume factor", ls::redshift_power(power, 0.25, 0, ap) - b * b * 64 / 12, 1e-12);
  s.check("radial dilation with Gaussian pair dispersion", ls::redshift_power(power, 0.25, -1, ap)
          - (b + f) * (b + f) * 144 / 12 * std::exp(-1.0 / 72), 1e-12);
  const auto constant = [](double) { return 1.; };
  const double x = 0.35 * 8 / std::sqrt(2.);
  s.check("dispersion monopole of white power", ls::power_multipoles(constant, 0.35, {1, 0, 8})[0]
          - std::sqrt(pi) * std::erf(x) / (2 * x), 1e-13);
  // ∫k^(2+ℓ) exp(−a k²) jℓ(ks) dk/(2π²) = (s/2a)^ℓ exp(−s²/4a)/(4πa)^(3/2).
  // Differentiate in a twice for ℓ=0, once for ℓ=2, then take a=1.
  const ls::CorrelationTransform transform([](double k) { return k * k * k * k * std::exp(-k * k); }, {b, f}, 0, 10, 24);
  for (double r : {0., 2., 5.}) {
    const auto xi = transform(r);
    const double t = r * r / 4, g = std::exp(-t) / std::pow(4 * pi, 1.5);
    s.check("Hankel monopole of k⁴ exp(−k²)", xi[0] - g * kaiser[0] * (3.75 - 5 * t + t * t), 1e-13);
    s.check("Hankel quadrupole including i²", xi[1] + g * kaiser[1] * t * (3.5 - t), 1e-13);
    s.check("Hankel hexadecapole including i⁴", xi[2] - g * kaiser[2] * t * t, 1e-13);
  }
  s.require("reject nonpositive AP scales", rejects([&] { ls::power_multipoles(power, 0.1, {1, 1, 0, {1, 0}}); }));
  s.require("reject nonfinite dispersion", rejects([&] { ls::redshift_power(power, 0.1, 0, {1, 1, std::numeric_limits<double>::quiet_NaN()}); }));
  s.require("reject an empty integration band", rejects([&] { ls::CorrelationTransform bad(power, {}, 1, 1); }));
  s.require("reject negative separation", rejects([&] { transform(-1); }));
}

void check_triangles(calx::verification::Suite& s) {
  const auto white = [](double) { return 1.; };
  // F₂ at 120 degrees is 2/7. The reduced equilateral matter bispectrum is 4/7.
  s.check("equilateral reduced matter bispectrum", ls::bispectrum_monopole(white, 1, 1, 1) / 3 - 4.0 / 7, 1e-13);
  s.check("quadratic and traceless tidal bias at 120 degrees",
          ls::bispectrum_monopole(white, 1, 1, 1, {2, 0, 1, 3}) - 24 * (4.0 / 7 + 0.5 - 0.25), 1e-12);
  // For collinear (k,k,2k) and unit power, the sum of three cyclic terms is 3(1+f μ²)⁴.
  const double f = 0.8;
  const double average = 1 + 4 * f / 3 + 6 * f * f / 5 + 4 * std::pow(f, 3) / 7 + std::pow(f, 4) / 9;
  s.check("collinear redshift-space monopole", ls::bispectrum_monopole(white, 1, 1, 2, {1, f}) - 3 * average, 1e-12);
  const auto law = [](double k) { return k * k; };
  const ls::BispectrumModel model{1.8, f, 0.3, 0.1, {0.9, 1.2}};
  const double value = ls::tree_bispectrum(law, {1, 0, 2}, {0, 1, 1}, model);
  s.check("cyclic invariance after anisotropic AP scaling",
          ls::tree_bispectrum(law, {0, 1, 1}, {-1, -1, -3}, model) / value - 1, 1e-13);
  s.check("isotropic AP gives two inverse volumes and two rescaled powers",
          ls::bispectrum_monopole(law, 1, 1, 1, {1, 0, 0, 0, {2, 2}}) * 1024 - 12.0 / 7, 1e-12);
  s.check("orientation average converges under anisotropic dilation",
          ls::bispectrum_monopole(law, 0.8, 1, 1.5, model, 18) / ls::bispectrum_monopole(law, 0.8, 1, 1.5, model, 30) - 1, 1e-11);
  s.require("reject non-closing triangle", rejects([&] { ls::bispectrum_monopole(white, 1, 1, 3); }));
  s.require("reject a zero mode", rejects([&] { ls::tree_bispectrum(white, {1, 0, 0}, {-1, 0, 0}); }));
}

void check_mocks(calx::verification::Suite& s) {
  // Sample covariance S = {{1/2, 1/2}, {1/2, 1}}. For (1,2), the quadratic form is 4.
  const ls::MockErrors errors({{1, 1}, {-1, -1}, {0, 1}, {0, -1}, {0, 0}});
  s.check("finite-mock likelihood ratio", errors.deviance({1, 2}) - 5 * std::log(2.), 1e-14);
  s.check("Hartlap precision correction as a separate approximation", errors.hartlap_chi_squared({1, 2}) - 1, 1e-14);
  s.check("perfect fit has zero deviance", errors.deviance({0, 0}), 0);
  s.require("guard residual dimension before whitening", rejects([&] { errors.deviance({1}); }));
  s.require("reject insufficient mocks", rejects([] { ls::MockErrors bad({{1, 0}, {0, 1}}); }));
  s.require("reject a singular sample covariance", rejects<std::domain_error>([] { ls::MockErrors bad({{1, 0}, {2, 0}, {3, 0}}); }));
  const ls::MockErrors small({{1}, {-1}, {0}});
  s.require("t likelihood remains usable when Hartlap is undefined",
            small.deviance({1}) > 0 && rejects<std::domain_error>([&] { small.hartlap_chi_squared({1}); }));
}
}  // namespace

int main() {
  calx::verification::Suite s;
  check_angles(s);
  check_counts(s);
  check_spectra(s);
  check_triangles(s);
  check_mocks(s);
  return s.done();
}
