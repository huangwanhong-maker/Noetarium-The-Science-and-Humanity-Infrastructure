// Checks of air_sea::fluxes: COARE 3.5 bulk turbulent momentum/heat/evaporation fluxes across unstable & stable regimes,
// Weiss (1974) CO2 seawater solubility, and Wanninkhof (2014) air-sea CO2 transfer velocity & flux signs.

#include <air_sea/fluxes/fluxes.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace af = air_sea::fluxes;

int main() {
  calx::verification::Suite s;

  // ---- 1. COARE 3.5 Benchmark: Trade-wind tropical ocean (U10 = 8 m/s, SST = 26 C, Tair = 24 C, RH = 78%)
  const auto trop = af::coare35_bulk_fluxes({8.0, 26.0, 24.0, 0.78});
  s.require("trade-wind ocean is unstable (zeta < 0) with upward sensible (Q_H > 0) and strong latent heat (100-260 W/m^2)",
            trop.zeta < 0.0 && trop.sensible_heat_W_m2 > 5.0 && trop.latent_heat_W_m2 > 100.0 && trop.latent_heat_W_m2 < 260.0);
  s.require("10-m neutral drag coefficient CD10N at 8 m/s lies in published COARE 3.5 range [1.0e-3, 1.5e-3]",
            trop.cd10n > 1.0e-3 && trop.cd10n < 1.5e-3);
  s.require("evaporation rate lies in realistic tropical 3.5 - 9.0 mm/day range",
            trop.evaporation_mm_day > 3.5 && trop.evaporation_mm_day < 9.0);

  // Stable boundary layer: warm air blowing over cold upwelling sea (SST = 12 C, Tair = 18 C)
  const auto stab = af::coare35_bulk_fluxes({8.0, 12.0, 18.0, 0.75});
  s.require("warm air over cold ocean is stably stratified (zeta > 0) with downward sensible heat (Q_H < 0)",
            stab.zeta > 0.0 && stab.sensible_heat_W_m2 < -15.0);

  // High-wind stress monotonicity: U = 16 m/s produces > 4x wind stress of U = 8 m/s (quadratic + rising Charnock C_D!)
  const auto gale = af::coare35_bulk_fluxes({16.0, 20.0, 18.0, 0.80});
  const auto mod  = af::coare35_bulk_fluxes({8.0,  20.0, 18.0, 0.80});
  s.require("gale wind stress (16 m/s) exceeds 4x moderate wind stress (8 m/s) due to Charnock roughness growth",
            gale.wind_stress_N_m2 > 4.0 * mod.wind_stress_N_m2 && gale.cd10n > mod.cd10n);

  // ---- 2. Weiss (1974) CO2 Solubility & Wanninkhof (2014) Gas Transfer Velocity
  // Published Weiss (1974, Mar. Chem. 2:203-215) Table 1 at T = 20 C, S = 35 psu:
  //   volumetric K0 = 0.03321 mol L^-1 atm^-1 (and gravimetric K0 / rho_sw = 0.03241 mol kg^-1 atm^-1).
  const double k0_20 = af::co2_solubility_mol_L_atm(20.0, 35.0);
  const double k0_02 = af::co2_solubility_mol_L_atm(2.0, 35.0);
  s.check("Weiss (1974) volumetric K0 at 20 C, 35 psu matches 0.03321 mol L^-1 atm^-1 within 0.2%",
          (k0_20 - 0.03321) / 0.03321, 0.002);
  s.check("Weiss (1974) gravimetric K0/rho_sw at 20 C, 35 psu matches 0.03241 mol kg^-1 atm^-1 within 0.5%",
          (k0_20 / 1.0248 - 0.03241) / 0.03241, 0.005);
  s.require("cold polar seawater (2 C) dissolves substantially more CO2 than warm water (20 C)", k0_02 > 1.7 * k0_20);

  const double sc20 = af::co2_schmidt_number(20.0);
  s.require("Wanninkhof (2014) CO2 Schmidt number at 20 C is near 660 (660-680)", sc20 > 650.0 && sc20 < 685.0);

  // Undersaturated ocean (pCO2_sea = 360 < pCO2_air = 420) absorbs CO2 (flux < 0, uptake > 0)
  const auto sink = af::air_sea_co2_flux(8.0, 15.0, 360.0, 420.0, 35.0);
  const auto src  = af::air_sea_co2_flux(8.0, 28.0, 480.0, 420.0, 35.0);
  s.require("undersaturated high-latitude ocean is a CO2 sink; oversaturated equatorial upwelling is a CO2 source",
            sink.flux_mol_m2_yr < -1.0 && sink.uptake_umol_m2_s > 0.0 &&
                src.flux_mol_m2_yr > 0.5 && src.uptake_umol_m2_s < 0.0);

  return s.done();
}
