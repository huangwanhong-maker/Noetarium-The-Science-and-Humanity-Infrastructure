// Plane-source shear spectra with analytic radial integrals, and a continuous
// redshift distribution in an Einstein–de Sitter universe. No cached data.

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include <astronomy/large_scale_structure/tomography.hpp>
#include <calx/verification/check.hpp>

namespace ac = astronomy::cosmology;
namespace ls = astronomy::large_scale_structure;
using calx::verification::relative;

namespace {
template <class Exception = std::invalid_argument, class F>
bool rejects(F test) {
  try { test(); } catch (const Exception&) { return true; }
  return false;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const auto c = ac::planck_2018();
  const auto u = ac::universe(c);
  const double a = u.comoving_distance(0.5) / ac::megaparsec, b = u.comoving_distance(1) / ac::megaparsec;
  const double hubble_length = u.hubble_distance() / ac::megaparsec;
  const double prefactor = 1.5 * ac::matter_density_parameter(c) / std::pow(c.h * hubble_length, 2);
  const ls::ShearTomography planes(c, {ls::SourceBin(0.5), ls::SourceBin(1)});
  s.check("all sources are behind z = 0", planes.efficiency(0, 0) - 1, 0);
  s.check("the kernel vanishes at the observer", planes.kernel(1, 0), 0);
  s.check("no efficiency beyond the nearer source plane", planes.efficiency(0, 0.8), 0);
  s.check("the kernel vanishes beyond both planes", planes.kernel(1, 2), 0);
  s.check("plane source distance ratio", planes.efficiency(1, 0.5) - (1 - a / b), 1e-8);
  s.check("radial kernel normalization", relative(planes.kernel(1, 0.5), prefactor * 1.5 * a * (1 - a / b)), 1e-8);

  // P = (1+z)⁻² cancels the two scale factors. The remaining integral is
  // ∫₀ᵃ(1−χ/a)(1−χ/b)dχ = a/2−a²/(6b), a ≤ b.
  const auto white = [](double, double z) { return 1 / ((1 + z) * (1 + z)); };
  for (int ell : {2, 500}) {
    const auto p = planes.spectrum(ell, white);
    const double v = ell + 0.5;
    const double spin = (1 - 0.25 / (v * v)) * (1 - 2.25 / (v * v));
    const double factor = prefactor * prefactor * spin;
    s.check("auto-spectrum of the near plane", relative(p(0, 0), factor * a / 3), 1e-8);
    s.check("auto-spectrum of the far plane", relative(p(1, 1), factor * b / 3), 1e-8);
    s.check("cross-spectrum of two planes", relative(p(0, 1), factor * (a / 2 - a * a / (6 * b))), 1e-8);
    s.require("symmetric positive-definite shear matrix", p(0, 1) == p(1, 0) && p(0, 1) * p(1, 0) < p(0, 0) * p(1, 1));
    const auto inverse_square = planes.spectrum(ell, [&](double k, double z) { return white(k, z) / (k * k); });
    s.check("k = (ℓ + 1/2)/χ in the projection", relative(inverse_square(1, 1), factor * b * b * b / (30 * v * v)), 1e-8);
    const auto clipped = planes.spectrum(ell, white, 2 * v / a, 4 * v / a);
    s.check("band limits map to χ from a/4 to a/2", relative(clipped(0, 0), factor * a * (27. / 64 - 1. / 8) / 3), 1e-8);
  }
  s.check("a band outside every source has zero signal", planes.spectrum(100, white, 0, 1e-6)(1, 1), 0);

  // Nearly pure pressureless matter. χ(z) = 2(c/H₀)(1 − 1/√(1+z)) up to
  // negligible photon energy. Integrate 1/χ(z) exactly by u = √(1+z).
  ac::Contents eds;
  eds.temperature = 1e-4;
  eds.massive = 0;
  eds.neutrinos = 0;
  eds.cold_matter = eds.h * eds.h - eds.baryons;
  const auto primitive = [](double z) {
    const double t = std::sqrt(1 + z);
    return t * t + 2 * t + 2 * std::log(t - 1);
  };
  const ls::ShearTomography bins(eds, {ls::SourceBin({0, 0.4, 1.2}, {3, 1}), ls::SourceBin({0, 0.4, 1.2}, {9, 3})});
  for (double z : {0.01, 0.25, 0.4, 0.9}) {
    const auto part = [&](double lo, double hi) {
      if (z >= hi) return 0.;
      const double x = std::max(lo, z);
      return (hi - x) - (1 - 1 / std::sqrt(1 + z)) * (primitive(hi) - primitive(x));
    };
    const double expected = (3 * part(0, 0.4) + part(0.4, 1.2)) / 2;
    s.check("continuous source efficiency against the matter-only integral", bins.efficiency(0, z) - expected, 2e-8);
  }
  const auto p = bins.spectrum(50, white);
  s.check("normalization removes any overall count scale", relative(p(0, 0), p(0, 1)), 1e-13);
  const ls::ShearTomography fine(eds, {ls::SourceBin({0, 0.4, 1.2}, {3, 1})}, 0.01);
  s.check("continuous-bin spectrum converges under radial refinement", relative(p(0, 0), fine.spectrum(50, white)(0, 0)), 1e-7);

  // Exact power laws in k and (1+z) under logarithmic interpolation.
  const ls::MatterHistory history({0, 1}, {ac::MatterPower({0.01, 1}, {1e4, 1}), ac::MatterPower({0.02, 2}, {625, 0.0625})});
  s.check("interpolate positive matter spectra in redshift", history(0.5, 0.25) - 4 / 1.5625, 1e-13);
  const auto tabulated = planes.spectrum(200, history, history.first(), history.last());
  const auto exact = planes.spectrum(200, [&](double k, double z) { return white(k, z) / (k * k); }, 0.02, 1);
  s.check("projection over the common tabulated wave-number band", relative(tabulated(0, 1), exact(0, 1)), 1e-12);
  s.require("no extrapolation outside the common k band", rejects<std::out_of_range>([&] { history(1.5, 0.25); }));
  s.require("no extrapolation beyond the last redshift", rejects<std::out_of_range>([&] { history(0.5, 1.1); }));
  s.require("reject negative source density", rejects([] { ls::SourceBin bad({0, 1}, {-1}); }));
  s.require("reject empty source histogram", rejects([] { ls::SourceBin bad({0, 1}, {0}); }));
  s.require("reject a source at the observer", rejects([] { ls::SourceBin bad(0); }));
  s.require("reject empty tomography", rejects([&] { ls::ShearTomography bad(c, {}); }));
  auto curved = c;
  curved.curvature = 0.01;
  s.require("protect the flat geometry assumption", rejects([&] { ls::ShearTomography bad(curved, {ls::SourceBin(1)}); }));
  s.require("reject ℓ below spin 2", rejects([&] { planes.spectrum(1, white); }));
  s.require("reject inverted band", rejects([&] { planes.spectrum(10, white, 1, 0.5); }));
  s.require("reject nonfinite power", rejects<std::domain_error>([&] {
    planes.spectrum(10, [](double, double) { return std::numeric_limits<double>::quiet_NaN(); });
  }));
  return s.done();
}
