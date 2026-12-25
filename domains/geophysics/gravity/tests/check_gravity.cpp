// Checks of geophysics::gravity: exact WGS84 Somigliana normal gravity (equator vs pole), Free-Air & Bouguer slab
// anomalies, exact Airy-Heiskanen mountain root & oceanic anti-root compensation, and Pratt-Hayford variable density.

#include <geophysics/gravity/gravity.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace gg = geophysics::gravity;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact WGS84 Somigliana Normal Gravity (Equatorial = 9.7803253359, Polar = 9.8321849378 m/s^2)
  s.check("WGS84 equatorial normal gravity matches 9.7803253359 m/s^2",
          gg::somigliana_normal_gravity_m_s2(0.0) - 9.7803253359, 1e-10);
  s.check("WGS84 polar normal gravity matches 9.8321849378 m/s^2",
          gg::somigliana_normal_gravity_m_s2(90.0) - 9.8321849378, 1e-7);
  s.check("normal gravity is strictly symmetric between +45 and -45 deg",
          gg::somigliana_normal_gravity_m_s2(45.0) - gg::somigliana_normal_gravity_m_s2(-45.0), 1e-15);

  // ---- 2. Free-Air vs Bouguer Slab Anomaly (2670 kg/m^3 -> 0.1119 mGal/m Bouguer gradient)
  const double g45 = gg::somigliana_normal_gravity_m_s2(45.0);
  const double faa = gg::free_air_anomaly_mGal(g45, 45.0, 1000.0);
  const double ba  = gg::bouguer_anomaly_mGal(g45, 45.0, 1000.0, 2670.0);
  s.check("Free-Air minus Bouguer over 1000 m of 2670 kg/m^3 rock equals 111.93 mGal within 0.1 mGal",
          (faa - ba) - 111.93, 0.1);

  // ---- 3. Airy-Heiskanen Mountain Root & Oceanic Anti-Root Exact Hydrostatic Compensation
  // 5 km Himalayan plateau (rho_c=2800, rho_m=3300): root = 5000 * 2800/500 = 28,000 m -> total crust = 68 km!
  const auto himalaya = gg::airy_mountain_root(5000.0, 35000.0, 2800.0, 3300.0);
  s.check("5 km mountain requires exact 28 km Airy root (68 km total crust)", himalaya.root_depth_m - 28000.0, 1e-9);
  s.check("Airy mountain hydrostatic compensation residual == 0 Pa", himalaya.compensation_residual_Pa, 1e-6);

  // 4 km deep abyssal ocean basin: anti-root = 4000 * (2800-1030)/500 = 14,160 m -> thinned crust = 16.84 km
  const auto abyss = gg::airy_ocean_antiroot(4000.0, 35000.0, 1030.0, 2800.0, 3300.0);
  s.check("4 km ocean basin yields exact -14.16 km Airy mantle anti-root", abyss.root_depth_m + 14160.0, 1e-9);
  s.check("Airy oceanic hydrostatic compensation residual == 0 Pa", abyss.compensation_residual_Pa, 1e-6);

  // ---- 4. Pratt-Hayford Variable Crustal Density (elevated plateau is less dense than sea-level crust)
  const double rho_plat = gg::pratt_crustal_density(5000.0, 100000.0, 2800.0);
  s.check("Pratt isostasy satisfies exact rho * (D + h) == rho_0 * D",
          rho_plat * 105000.0 - 2800.0 * 100000.0, 1e-7);

  return s.done();
}
