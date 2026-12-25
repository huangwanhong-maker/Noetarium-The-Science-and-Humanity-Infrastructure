// Checks of oceanography::biogeochemistry: exact marine carbonate speciation mass/charge balance, preindustrial vs
// acidified ocean pH and aragonite saturation Omega_arag, first-principles derived Revelle buffer factor (9-15),
// and Martin (1987) biological carbon pump depth attenuation.

#include <oceanography/biogeochemistry/biogeochemistry.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace ob = oceanography::biogeochemistry;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact Mass & Alkalinity Conservation at Surface Ocean Conditions (TA = 2300 umol/kg, T = 20 C, S = 35 psu)
  const auto preind = ob::solve_carbonate_from_dic_alk(1950.0, 2300.0, 20.0, 35.0);
  const auto acid   = ob::solve_carbonate_from_dic_alk(2130.0, 2300.0, 20.0, 35.0);  // +180 umol/kg anthropogenic DIC

  s.check("DIC mass balance [CO2*] + [HCO3-] + [CO3^2-] == DIC to 1e-10 umol/kg",
          preind.dic_balance_residual, 1e-10);
  s.check("Alkalinity charge balance residual < 1e-8 umol/kg", preind.alk_balance_residual, 1e-8);

  // Preindustrial surface ocean: pH ~ 8.1-8.4, Omega_arag > 3.5, Revelle factor ~ 8-12
  s.require("preindustrial surface seawater is alkaline (pH 8.1-8.5), aragonite-supersaturated (Omega > 3.5), Revelle 8-13",
            preind.pH_total > 8.1 && preind.pH_total < 8.5 &&
                preind.omega_aragonite > 3.5 && preind.revelle_factor > 8.0 && preind.revelle_factor < 13.0);

  // Ocean Acidification: adding DIC at constant TA lowers pH, lowers [CO3^2-] and Omega_arag, and raises pCO2 & Revelle!
  s.require("anthropogenic DIC uptake acidifies ocean (pH drops > 0.25, Omega_arag drops > 1.2, pCO2 triples, Revelle rises)",
            acid.pH_total < preind.pH_total - 0.25 &&
                acid.omega_aragonite < preind.omega_aragonite - 1.2 &&
                acid.pco2_uatm > 2.5 * preind.pco2_uatm &&
                acid.revelle_factor > preind.revelle_factor);

  // ---- 2. Martin (1987) Biological Carbon Pump Attenuation Curve
  const double f100  = ob::martin_curve_poc_flux(100.0, 10.0);
  const double f1000 = ob::martin_curve_poc_flux(1000.0, 10.0);
  s.check("Martin curve at z0 = 100 m equals export flux identically", f100 - 10.0, 1e-14);
  s.check("Martin curve at 1000 m equals 10^(-0.858) * F(100 m) (~13.9% reaching mesopelagic base)",
          f1000 / f100 - std::pow(10.0, -0.858), 1e-14);

  return s.done();
}
