// Checks of climate::coupled (standing directly on air_sea::fluxes): exact total carbon mass conservation across
// atmosphere + mixed layer + deep ocean, preindustrial zero-flux equilibrium, realistic anthropogenic warming &
// airborne fraction, and positive climate-carbon thermal feedback (warming weakens ocean CO2 uptake).

#include <climate/coupled/coupled.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace cc = climate::coupled;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact Preindustrial Equilibrium (Zero Emissions -> Zero Drift!)
  cc::CoupledParams p;
  const auto eq = cc::simulate_coupled_carbon_climate(p, [](double) { return 0.0; }, 100.0, 0.2);
  s.check("preindustrial equilibrium maintains 280 ppm with zero drift", eq.final_pco2_ppm - 280.0, 1e-10);
  s.check("preindustrial equilibrium maintains dT == 0 K", eq.final_dT_K, 1e-12);
  s.check("total carbon mass conservation residual == 0", eq.max_carbon_mass_error_PgC, 1e-11);

  // ---- 2. Anthropogenic Pulse: 10 PgC/yr for 100 yr (1000 PgC cumulative), followed by 100 yr Zero Emissions
  auto pulse = [](double yr) { return (yr < 100.0) ? 10.0 : 0.0; };
  const auto run_coupled = cc::simulate_coupled_carbon_climate(p, pulse, 200.0, 0.1);
  s.check("exact total carbon mass conservation (atm + surface + deep == initial + cumulative emissions) to 1e-9 PgC",
          run_coupled.max_carbon_mass_error_PgC, 1e-9);
  s.require("1000 PgC pulse produces realistic warming (1.4-3.2 K) and realistic post-pulse airborne fraction (0.25-0.65)",
            run_coupled.final_dT_K > 1.4 && run_coupled.final_dT_K < 3.2 &&
                run_coupled.final_airborne_fraction > 0.25 && run_coupled.final_airborne_fraction < 0.65);

  // ---- 3. Positive Climate-Carbon Feedback: Thermal Solubility Reduction Raises Atmospheric CO2 & Warming
  cc::CoupledParams p_no_therm = p;
  p_no_therm.enable_thermal_carbon_feedback = false;
  const auto run_no_therm = cc::simulate_coupled_carbon_climate(p_no_therm, pulse, 200.0, 0.1);
  s.require("Takahashi thermal ocean-carbon feedback raises final atmospheric CO2 and warming relative to fixed-T ocean",
            run_coupled.final_pco2_ppm > run_no_therm.final_pco2_ppm + 10.0 &&
                run_coupled.final_dT_K > run_no_therm.final_dT_K + 0.05);

  return s.done();
}
