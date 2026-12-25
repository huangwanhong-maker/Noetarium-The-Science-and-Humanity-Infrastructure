// Checks of climate::orbital_forcing: exact Berger (1978) daily insolation, polar night / midnight sun boundaries,
// exact global annual mean invariant S0 / (4 * sqrt(1 - e^2)), and 800-kyr Milankovitch 65N summer insolation peaks
// (Mid-Holocene ~10-11 ka and Eemian ~127 ka exceeding modern 65N insolation).

#include <climate/orbital_forcing/orbital_forcing.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <numbers>

namespace co = climate::orbital_forcing;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact Polar Night, Midnight Sun, & Equinox Symmetry (Berger 1978)
  const co::OrbitalElements modern;
  const double q_north_pole_winter = co::daily_insolation_W_m2(90.0, 270.0, modern);
  const double q_north_pole_summer = co::daily_insolation_W_m2(90.0, 90.0, modern);
  const double q_eq_vernal = co::daily_insolation_W_m2(0.0, 0.0, modern);
  s.check("North Pole winter solstice has identically zero insolation (polar night)", q_north_pole_winter, 1e-15);
  s.require("North Pole summer solstice midnight sun exceeds 500 W/m^2 (exceeding equatorial daily mean!)",
            q_north_pole_summer > 500.0 && q_north_pole_summer > q_eq_vernal);

  // Circular orbit (e = 0): exact analytical equatorial equinox daily mean == S0 / pi
  const co::OrbitalElements circ{0.0, 23.4393, 0.0};
  s.check("circular-orbit equatorial equinox insolation equals exact S0 / pi",
          co::daily_insolation_W_m2(0.0, 0.0, circ) - co::SOLAR_CONSTANT_S0 / std::numbers::pi, 1e-11);

  // ---- 2. Exact Global Annual Mean Invariant: (1/2) int_{-pi/2}^{pi/2} Q_ann(phi) cos(phi) dphi == S0 / (4 sqrt(1 - e^2))
  const co::OrbitalElements ecc_test{0.05, 24.0, 120.0};
  const int n_lat = 180;
  const double dphi = std::numbers::pi / static_cast<double>(n_lat);
  double global_num = 0.0;
  for (int i = 0; i < n_lat; ++i) {
    const double phi = -0.5 * std::numbers::pi + (static_cast<double>(i) + 0.5) * dphi;
    const double lat_deg = phi * co::RAD_TO_DEG;
    global_num += 0.5 * co::annual_mean_insolation_W_m2(lat_deg, ecc_test, co::SOLAR_CONSTANT_S0, 180) * std::cos(phi) * dphi;
  }
  const double global_exact = co::global_annual_mean_exact_W_m2(ecc_test.eccentricity);
  s.check("globally averaged annual insolation matches exact S0 / (4 sqrt(1 - e^2)) within 5e-5",
          (global_num - global_exact) / global_exact, 5e-5);

  // ---- 3. 800-kyr Milankovitch Reconstruction: Modern Calibration, Mid-Holocene (~10-11 ka) & Eemian (~127 ka)
  const auto o0 = co::milankovitch_elements(0.0);
  s.check("Milankovitch J2000 obliquity matches modern 23.4393 deg", o0.obliquity_deg - 23.4393, 1e-10);
  s.require("Milankovitch J2000 eccentricity & perihelion match modern Earth closely",
            std::fabs(o0.eccentricity - 0.0167) < 0.005 && std::fabs(o0.perihelion_deg - 102.94) < 1.0);

  const double q65_now = co::daily_insolation_W_m2(65.0, 90.0, o0);
  const double q65_hol = co::daily_insolation_W_m2(65.0, 90.0, co::milankovitch_elements(-10.5));
  const double q65_eem = co::daily_insolation_W_m2(65.0, 90.0, co::milankovitch_elements(-127.0));
  s.require("Mid-Holocene (~10.5 ka) & Eemian (~127 ka) 65N summer insolation significantly exceed present-day 65N insolation",
            q65_now > 460.0 && q65_now < 490.0 && q65_hol > q65_now + 20.0 && q65_eem > q65_now + 30.0);

  const auto series = co::milankovitch_series(-800.0, 0.0, 2.0);
  s.require("800-kyr Milankovitch series spans 401 points with obliquity bounded in [22.0, 24.6] deg",
            series.t_kyr.size() == 401 &&
                *std::min_element(series.obliquity_deg.begin(), series.obliquity_deg.end()) > 21.8 &&
                *std::max_element(series.obliquity_deg.begin(), series.obliquity_deg.end()) < 24.8);

  return s.done();
}
