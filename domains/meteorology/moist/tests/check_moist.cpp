// Checks of meteorology::moist: Bolton (1980) saturation vapor pressure / dewpoint inversion, LCL, equivalent potential
// temperature theta_e, strict moist-vs-dry lapse rate bound 0 < Gamma_m < Gamma_d, and CAPE/CIN sounding integration.

#include <meteorology/moist/moist.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <vector>

namespace mm = meteorology::moist;

int main() {
  calx::verification::Suite s;

  // ---- 1. Bolton (1980) Vapor Pressure & Exact Dewpoint Inversion
  const double es_20 = mm::sat_vapor_pressure_Pa(293.15);  // ~ 2337 Pa at 20 C
  s.check("Bolton (1980) e_s(20 C) matches 2337 Pa within 0.2%", (es_20 - 2337.0) / 2337.0, 0.002);
  s.check("dewpoint_K inverts sat_vapor_pressure_Pa identically", mm::dewpoint_K(es_20) - 293.15, 1e-12);

  // ---- 2. LCL & Equivalent Potential Temperature theta_e (Bolton 1980 benchmark: T=25C, Td=20C, p=1000 hPa)
  const auto lcl_sat = mm::lifting_condensation_level(298.15, 298.15, 100000.0);
  s.check("saturated parcel LCL equals initial pressure identically", lcl_sat.pressure_Pa - 100000.0, 1e-9);
  const auto lcl_dry = mm::lifting_condensation_level(298.15, 293.15, 100000.0);
  s.require("unsaturated parcel LCL lies below starting pressure (~925-945 hPa for 5 K dewpoint depression)",
            lcl_dry.pressure_Pa > 91500.0 && lcl_dry.pressure_Pa < 94800.0 && lcl_dry.temp_K < 293.15);

  const double theta = mm::potential_temperature_K(298.15, 100000.0);
  const double theta_e = mm::equivalent_potential_temperature_K(298.15, 293.15, 100000.0);
  s.require("warm humid surface air has theta_e substantially above dry theta (~340-355 K)",
            theta_e > theta + 35.0 && theta_e > 338.0 && theta_e < 355.0);

  // ---- 3. Moist vs Dry Adiabatic Lapse Rate Bound: 0 < Gamma_m < Gamma_d everywhere
  const double gm_trop = mm::moist_adiabatic_lapse_rate_K_m(300.0, 100000.0);  // warm tropics ~ 3.8 K/km
  const double gm_cold = mm::moist_adiabatic_lapse_rate_K_m(220.0, 30000.0);   // cold upper trop ~ 9.6 K/km
  s.require("tropical moist lapse rate is ~3.5-4.5 K/km (strictly less than dry 9.76 K/km)",
            gm_trop > 0.0033 && gm_trop < 0.0046 && gm_trop < mm::DRY_LAPSE_K_M);
  s.require("cold upper-tropospheric moist lapse rate approaches dry lapse rate (Gamma_m < Gamma_d)",
            gm_cold > 0.0090 && gm_cold < mm::DRY_LAPSE_K_M);

  // ---- 4. Convective Sounding (Moderate Tropical/Mid-Lat Instability -> 1500-4000 J/kg CAPE) vs Stable Inversion
  const std::vector<mm::SoundingLevel> unstable = {
      {100000.0, 300.15, 293.15},  // 27 C / 20 C dewpoint at surface
      { 90000.0, 293.00, 287.00},
      { 80000.0, 286.00, 279.00},
      { 70000.0, 278.50, 270.00},
      { 50000.0, 261.00, 246.00},
      { 30000.0, 236.00, 220.00},
      { 20000.0, 220.00, 200.00},
      { 15000.0, 217.00, 195.00},  // Tropopause lid
  };
  const auto prof_conv = mm::compute_parcel_profile(unstable);
  s.require("moist unstable sounding produces realistic convective CAPE (1000-4000 J/kg) with LFC and EL",
            prof_conv.cape_J_kg > 1000.0 && prof_conv.cape_J_kg < 4000.0 &&
                prof_conv.lfc_pressure_Pa > prof_conv.el_pressure_Pa && prof_conv.el_pressure_Pa > 14000.0);

  const std::vector<mm::SoundingLevel> stable = {
      {100000.0, 280.0, 274.0},
      { 85000.0, 282.0, 272.0},  // Strong thermal inversion!
      { 50000.0, 265.0, 250.0},
      { 25000.0, 235.0, 215.0},
  };
  const auto prof_stab = mm::compute_parcel_profile(stable);
  s.check("strongly inverted stable sounding has identically zero CAPE", prof_stab.cape_J_kg, 1e-12);

  return s.done();
}
