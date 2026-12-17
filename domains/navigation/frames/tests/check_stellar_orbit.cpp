// End-to-end example from scans through the frame graph to orbital actions.
#include <astronomy/astrometry/space_motion.hpp>
#include <astronomy/stellar_dynamics/actions.hpp>
#include <navigation/frames/galactocentric.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <numbers>
#include <vector>

int main() {
  namespace aa = astronomy::astrometry;
  namespace sd = astronomy::stellar_dynamics;
  namespace nf = navigation::frames;
  using std::numbers::pi;
  constexpr double mas = pi / 648000000, year = 31557600, pc = nf::PARSEC_M;
  const aa::Direction source{300 * pi / 180, 60 * pi / 180};
  // Synthetic well-measured star at 100 pc. At each epoch take orthogonal
  // scans. The observer moves on an illustrative circle in the ICRS xy plane.
  std::vector<aa::Scan> scans;
  for (int i = 0; i < 32; ++i) {
    const double t = (i - 15.5) * year / 8, theta = 2 * pi * t / year;
    const auto p = aa::parallax_factors(source, {aa::au_m * std::cos(theta), aa::au_m * std::sin(theta), 0});
    scans.push_back({t, 0, p, (-12 * t / year + 10 * p.north) * mas, 0.002 * mas});
    scans.push_back({t, pi / 2, p, (17 * t / year + 10 * p.east) * mas, 0.002 * mas});
  }
  const auto fit = aa::fit_scans(scans);
  const auto star = aa::space_motion(source, fit, 25000, 100, 1350 * pc);
  const auto [x, v] = nf::Galactocentric{}.to_icrs().inverse().state(star.position, star.velocity);
  // Astropy 7.0.0, ICRS(300 deg,60 deg,100 pc,17 mas/yr,-12 mas/yr,25 km/s)
  // transformed to Galactocentric() v4.0. Allow the small distance-prior shift.
  const sd::Vec3 X{-8127.3580561610515, 96.30494895874567, 47.18867028176959};
  const sd::Vec3 V{12594.691190322743, 272322.6093306964, 4931.674558025847};
  calx::verification::Suite s;
  for (std::size_t i = 0; i < 3; ++i) {
    s.check("Galactocentric position vs Astropy", x[i] / pc - X[i], 2e-6, "pc");
    s.check("Galactocentric velocity vs Astropy", v[i] - V[i], 0.0002, "m/s");
  }
  // Illustrative spherical isochrone. Compare quadrature with its exact radial
  // action at the mean phase-space point, not a mean over actions.
  const double gm = 1.0e32, scale = 3500 * pc;
  const sd::SphericalPotential halo{sd::isochrone(gm, scale)};
  const auto orbit = sd::spherical_actions(halo, x, v);
  const double E = sd::dot(v, v) / 2 - gm / (scale + std::hypot(scale, sd::norm(x)));
  const double L = sd::norm(sd::cross(x, v));
  const double jr = gm / std::sqrt(-2 * E) - (L + std::sqrt(L * L + 4 * gm * scale)) / 2;
  s.check("isochrone radial action in SI units", orbit.jr / jr - 1, 1e-9);
  s.require("star lies between the two turning points", orbit.pericentre < sd::norm(x) && sd::norm(x) < orbit.apocentre);
  return s.done();
}
