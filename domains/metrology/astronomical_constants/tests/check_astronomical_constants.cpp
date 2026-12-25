#include <calx/verification/check.hpp>
#include <metrology/astronomical_constants/astronomical_constants.hpp>

#include <cmath>

int main() {
  using namespace metrology::astronomical_constants;
  calx::verification::Suite s;

  // 1. IAU 2012/2015 defining nominal constants & parsec/light-year consistency
  {
    s.require("IAU 2012 AU exact 149,597,870,700 m",
              IAUNominalConstants::astronomical_unit_m == 149597870700.0);
    const double pc_in_ly = IAUNominalConstants::parsec_m / IAUNominalConstants::light_year_m;
    s.require("1 parsec equals ~3.26156 light-years", std::fabs(pc_in_ly - 3.261563777) < 1e-6);
    // IAU 2015 nominal solar luminosity matches 4 pi R_sun^2 sigma T_eff^4 to < 0.02%
    const double sigma = 5.670374419e-8;
    const double L_sb = 4.0 * kPi * std::pow(IAUNominalConstants::nominal_solar_radius_m, 2) *
                        sigma * std::pow(IAUNominalConstants::nominal_solar_Teff_K, 4);
    s.require("IAU 2015 nominal solar L, R, Teff consistent with Stefan-Boltzmann to < 0.05%",
              std::fabs(L_sb - IAUNominalConstants::nominal_solar_luminosity_W) /
              IAUNominalConstants::nominal_solar_luminosity_W < 5e-4);
  }

  // 2. WGS84 & GRS80 exact ellipsoid algebraic identities & curvatures
  {
    const double a = kWGS84.a_m;
    const double b = kWGS84.semi_minor_m();
    const double e2 = kWGS84.eccentricity_sq();
    const double ep2 = kWGS84.second_eccentricity_sq();

    s.require("WGS84 semi-minor axis b near 6,356,752.314245 m",
              std::fabs(b - 6356752.314245179) < 1e-6);
    s.require("exact eccentricity identity a^2 * (1 - e^2) == b^2",
              std::fabs(a * a * (1.0 - e2) - b * b) / (b * b) < 1e-15);
    s.require("exact second eccentricity identity e'^2 * b^2 == e^2 * a^2",
              std::fabs(ep2 * b * b - e2 * a * a) / (e2 * a * a) < 1e-14);
    s.require("WGS84 and GRS80 semi-minor axes differ by ~0.1 mm",
              std::fabs(kWGS84.semi_minor_m() - kGRS80.semi_minor_m()) < 2e-4);

    // At the equator: N(0) = a, M(0) = a(1 - e^2); at the pole: N(pi/2) = M(pi/2) = a^2 / b
    const auto eq = principal_curvatures(0.0, kWGS84);
    const auto po = principal_curvatures(0.5 * kPi, kWGS84);
    s.require("equatorial curvatures N(0)==a and M(0)==a(1-e^2)",
              std::fabs(eq.prime_vertical_N_m - a) < 1e-9 &&
              std::fabs(eq.meridional_M_m - a * (1.0 - e2)) < 1e-8);
    s.require("polar curvatures N(pi/2) == M(pi/2) == a^2 / b",
              std::fabs(po.prime_vertical_N_m - a * a / b) < 1e-7 &&
              std::fabs(po.meridional_M_m - po.prime_vertical_N_m) < 1e-7);

    // Authalic & equal-volume Earth radii near 6,371,007 m and 6,371,000.8 m
    const double ra = authalic_radius_m(kWGS84);
    const double rv = equal_volume_radius_m(kWGS84);
    s.require("WGS84 authalic radius near 6,371,007.2 m and equal-volume near 6,371,000.8 m",
              std::fabs(ra - 6371007.181) < 0.05 && std::fabs(rv - 6371000.790) < 0.05);
  }

  return s.done();
}
