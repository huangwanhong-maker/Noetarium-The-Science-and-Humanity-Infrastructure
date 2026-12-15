// Checks of the shadows of black holes on the sky (shadows.hpp).
//
// - The parsec of IAU 2015 Resolution B2, 3.0856775814913673 × 10¹⁶ m.
// - M87*: the angular gravitational radius from the mass and distance EHT's Paper VI states (6.5 × 10⁹ M_☉,
//   16.8 Mpc) is 3.82 μas, the paper's 3.8 ± 0.4 μas within its rounding (0.05 μas).
// - The range of mean diameters against physis's shadows at its two ends: no spin, and an extreme hole seen near
//   its axis.
// - Against the images, as what they are: rings of emission about the shadow. For both holes the greatest shadow
//   (no spin) lies inside the ring's 68% interval and below its centre; the ring is larger than every Kerr
//   shadow of the stated mass and distance by 6% (M87*) and 3% (Sgr A*), as emission about a shadow would be.
//   Were the ring the shadow of a hole without spin, M87*'s mass would be 6.88 × 10⁹ M_☉, inside the paper's
//   systematic interval.

#include <astronomy/black_holes/shadows.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <numbers>

namespace ab = astronomy::black_holes;

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi, uas = ab::microarcsecond;

  s.check("the parsec is 3.0856775814913673 × 10¹⁶ m (relative)", ab::parsec / 3.0856775814913673e16 - 1, 1e-15);

  const double tg = ab::angular_gravitational_radius(ab::m87.mass_solar, ab::m87.distance_pc) / uas;
  s.check("M87*: θ_g from Paper VI's mass and distance is its 3.8 μas within rounding", tg - 3.8, 0.05);

  {
    const ab::Range r = ab::shadow_diameter_range(1e6, 1e3);
    s.check("no spin: the mean diameter is the range's greatest, 2√27 θ_g (relative)", ab::shadow_diameter(1e6, 1e3, 0, pi / 3) / r.greatest - 1, 1e-14);
    s.check("an extreme hole near its axis: the range's least, 4(1 + √2) θ_g (relative)", ab::shadow_diameter(1e6, 1e3, 1 - 1e-8, 1e-3) / r.least - 1, 1e-5);
    s.require("a spinning hole at 60°: inside the range", ab::shadow_diameter(1e6, 1e3, 0.9, pi / 3) > r.least && ab::shadow_diameter(1e6, 1e3, 0.9, pi / 3) < r.greatest);
  }

  for (const ab::Image& im : {ab::m87, ab::sgr_a}) {
    const ab::Range r = ab::shadow_diameter_range(im.mass_solar, im.distance_pc);
    const double greatest = r.greatest / uas;
    s.require(std::string(im.name) + ": the greatest shadow lies inside the ring's 68% interval, below its centre",
              greatest > im.ring - im.ring_sigma && greatest < im.ring);
  }
  s.check("M87*: the ring is 6% larger than the greatest shadow (42 μas against 39.7)", ab::m87.ring / (ab::shadow_diameter_range(ab::m87.mass_solar, ab::m87.distance_pc).greatest / uas) - 1.058, 0.005);
  s.check("Sgr A*: the ring is 3% larger than the greatest shadow (51.8 μas against 50.2)", ab::sgr_a.ring / (ab::shadow_diameter_range(ab::sgr_a.mass_solar, ab::sgr_a.distance_pc).greatest / uas) - 1.032, 0.005);
  const double mass = ab::mass_if_ring_were_shadow(ab::m87.ring * uas, ab::m87.distance_pc, 2 * std::sqrt(27.0));
  s.require("M87*: were the ring a shadow without spin, the mass would be inside 6.5 ± 0.7 × 10⁹ M_☉", mass > 5.8e9 && mass < 7.2e9);
  s.check("M87*: that mass is 6.88 × 10⁹ M_☉", mass / 1e9 - 6.88, 0.005);
  return s.done();
}
