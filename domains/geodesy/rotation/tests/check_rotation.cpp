#include <calx/verification/check.hpp>
#include <geodesy/rotation/rotation.hpp>

#include <cmath>

int main() {
  using namespace geodesy::rotation;
  calx::verification::Suite s;

  // 1. Rigid-Earth Euler period (~304.45 sidereal days) & Elastic Chandler Wobble (~447 days -> ~433 days observed)
  {
    const double t_euler = euler_period_from_H_days();
    const double t_chandler = chandler_wobble_period_days();
    s.require("rigid-Earth Euler free-precession period equals (1-H)/H ~ 304.45 sidereal days",
              std::fabs(t_euler - 304.45) < 0.05);
    s.require("elastic Chandler wobble strictly exceeds Euler period and lies near 430-450 days",
              t_chandler > t_euler && t_chandler > 425.0 && t_chandler < 460.0);
    s.require("zero elasticity (k2=0) recovers exact rigid Euler period",
              std::fabs(chandler_wobble_period_days(kDynEllipticityH, 0.0, kEarthSecularKs) - t_euler) < 1e-13);
  }

  // 2. Exact axial angular-momentum conservation & millisecond LOD changes
  {
    // Atmospheric super-rotation increase Delta H_atm = +1.0e26 kg m^2/s slows solid Earth => LOD lengthens ~1.47 ms
    const auto atm = angular_momentum_lod_change(0.0, 1.0e26);
    const double L0 = kEarthPolarC * kEarthOmegaRadS;
    const double L1 = kEarthPolarC * atm.new_omega_rad_s + 1.0e26;
    s.require("total axial angular momentum conserved identically to < 1e-14 relative",
              std::fabs(L1 - L0) / L0 < 1e-14);
    s.require("+1e26 kg m^2/s atmospheric AAM lengthens day by ~1.47 ms",
              atm.delta_lod_ms > 1.40 && atm.delta_lod_ms < 1.55);

    // Polar inertia increase (ice melt toward equator) lengthens LOD; rebound (dC < 0) shortens LOD
    const auto melt = angular_momentum_lod_change(1.0e30, 0.0);
    const auto pgr  = angular_momentum_lod_change(-1.0e30, 0.0);
    s.require("inertia increase lengthens LOD and inertia decrease shortens LOD",
              melt.delta_lod_ms > 0.0 && pgr.delta_lod_ms < 0.0);
  }

  // 3. Lunisolar general precession (~50.3 arcsec/yr, ~25,770 yr cycle, Moon > 2x Sun torque)
  {
    const auto pr = earth_lunisolar_precession();
    s.require("lunar precession torque exceeds 2x solar precession torque",
              pr.lunar_arcsec_yr > 2.0 * pr.solar_arcsec_yr);
    s.require("total lunisolar precession near 50.3 arcsec/yr (~25,770 yr period)",
              pr.total_arcsec_yr > 49.0 && pr.total_arcsec_yr < 51.5 &&
              pr.precession_period_yr > 25000.0 && pr.precession_period_yr < 26500.0);
  }

  return s.done();
}
