#include <calx/verification/check.hpp>
#include <planetary_science/atmospheres/atmospheres.hpp>

#include <cmath>

int main() {
  using namespace planetary_science::atmospheres;
  calx::verification::Suite s;

  // 1. Comparative planetary radiative equilibrium & Eddington two-stream greenhouse (Earth, Mars, Venus, Titan)
  {
    const auto earth = eddington_greenhouse(1.0, 0.30, 0.85);
    const auto mars  = eddington_greenhouse(1.524, 0.25, 0.14);
    const auto venus = eddington_greenhouse(0.723, 0.76, 145.0);
    const auto titan = eddington_greenhouse(9.58, 0.22, 0.70);

    s.require("Earth equilibrium T_eq near 255 K and greenhouse surface T_sfc near 288 K",
            std::fabs(earth.equilibrium_temp_K - 254.6) < 1.0 &&
            std::fabs(earth.surface_temp_K - 288.0) < 2.0);
    s.require("Earth skin temperature equals T_eq / 2^(1/4) exact",
            std::fabs(earth.skin_temp_K - earth.equilibrium_temp_K / std::pow(2.0, 0.25)) < 1e-13);
    s.require("Mars equilibrium temperature near 210 K with thin greenhouse (< 10 K)",
            mars.equilibrium_temp_K > 205.0 && mars.equilibrium_temp_K < 215.0 &&
            mars.greenhouse_warming_K > 2.0 && mars.greenhouse_warming_K < 12.0);
    s.require("Venus thick IR optical depth drives super-greenhouse > 700 K despite high albedo",
            venus.equilibrium_temp_K < earth.equilibrium_temp_K && venus.surface_temp_K > 700.0);
    s.require("Titan cold outer-solar equilibrium ~84 K warmed to ~94 K",
            titan.equilibrium_temp_K > 80.0 && titan.equilibrium_temp_K < 88.0 &&
            titan.surface_temp_K > 90.0 && titan.surface_temp_K < 98.0);
  }

  // 2. Hydrostatic scale height and dry adiabatic lapse rate on Earth & Mars
  {
    const double H_earth = scale_height_m(288.0, 0.02897, 9.80665);
    const double H_mars  = scale_height_m(215.0, 0.04401, 3.721);
    const double G_earth = dry_adiabatic_lapse_K_m(9.80665, 1004.5) * 1000.0;
    s.require("Earth N2/O2 scale height near 8.4 km", H_earth > 8200.0 && H_earth < 8600.0);
    s.require("Mars CO2 scale height near 10.9 km (larger despite colder T due to lower g)",
            H_mars > 10500.0 && H_mars < 11500.0 && H_mars > H_earth);
    s.require("Earth dry adiabatic lapse rate near 9.76 K/km", std::fabs(G_earth - 9.763) < 0.05);
  }

  // 3. Jeans thermal escape: Earth retains N2 while rapidly losing H2; exact mass proportionality
  {
    const double M_earth = 5.9722e24;
    const double R_exo   = 6.871e6;   // ~500 km exobase
    const double T_exo   = 1000.0;    // 1000 K thermosphere
    const auto h2 = jeans_escape(M_earth, R_exo, T_exo, 0.002016);
    const auto n2 = jeans_escape(M_earth, R_exo, T_exo, 0.028014);

    s.require("Earth H2 Jeans parameter < 15 (rapid thermal escape)", h2.lambda_jeans < 15.0 && !h2.geologically_retained);
    s.require("Earth N2 Jeans parameter > 150 (geologically retained)", n2.lambda_jeans > 150.0 && n2.geologically_retained);
    s.require("Jeans parameter scales strictly with molecular mass ratio m_N2 / m_H2",
            std::fabs((n2.lambda_jeans / h2.lambda_jeans) - (0.028014 / 0.002016)) < 1e-12);
    s.require("H2 thermal escape flux vastly exceeds N2 escape flux", h2.escape_flux_m2_s > 1e20 * n2.escape_flux_m2_s);

    // Titan (M=1.345e23 kg, R_exo=4.0e6 m, T_exo=150 K) retains N2 despite low mass because T_exo is cold!
    const auto titan_n2 = jeans_escape(1.3452e23, 4.0e6, 150.0, 0.028014);
    s.require("cold Titan retains N2 atmosphere (lambda_J > 40)", titan_n2.lambda_jeans > 40.0 && titan_n2.geologically_retained);
  }

  return s.done();
}
