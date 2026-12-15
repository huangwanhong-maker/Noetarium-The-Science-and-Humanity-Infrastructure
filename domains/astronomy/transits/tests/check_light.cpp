// Checks of a transit's geometry and light.
//
// - The Earth before the Sun from the nominal constants and Kepler's third law: a/R☉ from the astronomical
//   unit, a central passage of 13.0 hours, a chance of one in 215.
// - Kepler-10 b: its published duration from its published orbit (Batalha et al. 2011, ApJ 729, 27, Table 4:
//   a/R★ 3.436, b 0.339, k 0.01232, T₁₄ 1.811 ± 0.024 h).
// - The durations against the times at which the separation itself crosses 1 ± k, found by bisection.
// - The density an orbit implies returns the star's.
// - The light lost: the uniform disc's closed form (Mandel and Agol 2002, eq. 1), the central closed form of
//   the quadratic law, and 56 values of 30-digit quadrature done the other way round, over the planet's disc.
// - The exposure average against a fine integral; the identity of the light before and after the middle.

#include <astronomy/transits/light.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>

namespace at = astronomy::transits;

static double uniform(double z, double k) {   // Mandel and Agol 2002, eq. 1
  const double pi = std::numbers::pi;
  if (z >= 1 + k) return 0;
  if (z <= 1 - k) return k * k;
  const double k0 = std::acos((k * k + z * z - 1) / (2 * k * z)), k1 = std::acos((1 - k * k + z * z) / (2 * z));
  const double q = 1 + z * z - k * k;
  return (k * k * k0 + k1 - std::sqrt(std::max(0.0, (4 * z * z - q * q) / 4))) / pi;
}

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi;

  const at::Star sun;
  const double year = 365.256363;
  s.check("the Earth's a/R☉ is the astronomical unit's", at::axis_ratio(sun, year) / (1.495978707e11 / at::SUN_RADIUS) - 1, 2e-6);
  s.check("the Sun's mean density, kg/m³ (1410 within the nominal constants)", at::Star{}.density() - 1409.8, 0.5);
  s.check("the Earth crosses the Sun's middle in 13 hours", at::central_duration(sun, year) * 24 - 12.98, 0.01);
  s.check("one orbit in 215 like the Earth's is seen to transit", 1 / at::transit_probability(at::axis_ratio(sun, year)) - 215.03, 0.01);
  s.check("log g 4.438 and one solar radius make the Sun", at::Star::from_gravity(std::log10(at::SUN_GM / (at::SUN_RADIUS * at::SUN_RADIUS)) + 2, 1).gm / at::SUN_GM - 1, 1e-12);

  const at::Transit kepler10b{0.837495, 0, 0.01232, 0.339, 3.436};
  s.check("Kepler-10 b lasts 1.811 ± 0.024 h", at::duration(kepler10b) * 24 - 1.811, 0.024);

  double worst = 0, inner = 0, density = 0;
  for (double P : {0.8, 5.0, 60.0}) {
    for (double k : {0.01, 0.1}) {
      for (double b : {0.0, 0.5, 0.95}) {
        const double axis = at::axis_ratio(sun, P);
        const at::Transit p{P, 3.0, k, b, axis};
        const auto cross = [&](double level) {
          double lo = 0, hi = 0.2 * P;
          for (int i = 0; i < 200; i++) {
            const double m = 0.5 * (lo + hi);
            (at::separation(p, 3.0 + m) < level ? lo : hi) = m;
          }
          return 2 * lo;
        };
        worst = std::max(worst, std::fabs(at::duration(p) - cross(1 + k)));
        if (b < 1 - k) inner = std::max(inner, std::fabs(at::flat_duration(p) - cross(1 - k)));
        density = std::max(density, std::fabs(at::density_from(P, axis) / sun.density() - 1));
      }
    }
  }
  s.check("T₁₄ is the time the separation stays below 1 + k", worst, 1e-9);
  s.check("T₂₃ is the time it stays below 1 − k", inner, 1e-9);
  s.check("the orbit's density is the star's", density, 1e-12);
  s.require("a planet that misses the disc has no transit", at::duration({10, 0, 0.1, 1.2, 20}) == 0 && at::flat_duration({10, 0, 0.1, 0.95, 20}) == 0);
  s.require("behind the star it hides nothing", at::flux({10, 0, 0.1, 0.0, 20}, 5.0, at::SUNLIKE) == 1);

  worst = 0;
  for (double k : {0.01, 0.1, 0.3}) {
    for (int i = 0; i <= 400; i++) {
      const double z = (1.05 + k) * i / 400;
      worst = std::max(worst, std::fabs(at::light_lost(z, k, at::QuadraticLimb{0, 0}) - uniform(z, k)));
    }
  }
  s.check("a uniform disc: the overlap of two circles", worst, 1e-9);
  worst = 0;
  for (double k : {0.005, 0.05, 0.3}) {
    const double u1 = 0.4, u2 = 0.26, m = std::sqrt(1 - k * k);
    // ∫_m^1 (1 − u₁(1 − μ) − u₂(1 − μ)²) 2μ dμ, with x = 1 − μ
    const double x = 1 - m, J = 2 * ((x - x * x / 2) - u1 * (x * x / 2 - x * x * x / 3) - u2 * (x * x * x / 3 - x * x * x * x / 4));
    worst = std::max(worst, std::fabs(at::light_lost(0, k, at::QuadraticLimb{u1, u2}) - J / (1 - u1 / 3 - u2 / 6)));
  }
  s.check("the planet at the middle: the closed form", worst, 1e-12);

  std::ifstream file(std::string(TRANSITS_FIXTURES) + "/light-reference.txt");
  std::string line;
  int count = 0;
  worst = 0;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream in(line);
    double k = 0, z = 0, u1 = 0, u2 = 0, lost = 0;
    in >> k >> z >> u1 >> u2 >> lost;
    worst = std::max(worst, std::fabs(at::light_lost(z, k, at::QuadraticLimb{u1, u2}) - lost));
    count++;
  }
  s.require("56 reference values", count == 56, std::to_string(count));
  s.check("the light lost against 30-digit quadrature over the planet's disc", worst, 1e-9);

  const at::Transit p{10, 2, 0.08, 0.4, 18};
  const double exposure = 0.0204;
  worst = 0;
  double even = 0;
  for (int i = 0; i <= 60; i++) {
    const double t = 2 + 0.005 * i;
    double fine = 0;
    for (int j = 0; j < 2000; j++) fine += at::flux(p, t + exposure * ((j + 0.5) / 2000 - 0.5), at::SUNLIKE) / 2000;
    worst = std::max(worst, std::fabs(at::flux(p, t, at::SUNLIKE, exposure) - fine));
    even = std::max(even, std::fabs(at::flux(p, t, at::SUNLIKE, exposure) - at::flux(p, 4 - t, at::SUNLIKE, exposure)));
  }
  s.check("seven samples hold a long exposure within 2% of the depth", worst / (p.ratio * p.ratio), 0.02);
  s.check("the light is the same before and after the middle", even, 1e-12);
  s.require("a brighter middle: the transit is deeper than k² there, and shallower at the limb", at::light_lost(0, 0.1, at::SUNLIKE) > 0.01 && at::light_lost(0.95, 0.04, at::SUNLIKE) < 0.0016);
  s.require("SUNLIKE is physical", at::SUNLIKE.physical() && !at::QuadraticLimb{1.2, 0}.physical());
  (void)pi;
  return s.done();
}
