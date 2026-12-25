// Checks of cell_biology::membranes: exact Nernst & GHK voltage bounds, Boyle-van 't Hoff osmotic equilibrium,
// and Hodgkin-Huxley (1952) all-or-none biophysical action potential.

#include <cell_biology/membranes/membranes.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>

namespace cb = cell_biology::membranes;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact Nernst & GHK Equilibrium Potentials
  const cb::GhkIons ions{};
  const double E_K  = cb::nernst_potential_mV(ions.K_out, ions.K_in, +1, ions.temp_K);
  const double E_Na = cb::nernst_potential_mV(ions.Na_out, ions.Na_in, +1, ions.temp_K);
  const double E_Cl = cb::nernst_potential_mV(ions.Cl_out, ions.Cl_in, -1, ions.temp_K);
  const double V_m  = cb::ghk_potential_mV(ions);

  s.require("mammalian E_K ~ -95 mV, E_Na ~ +66 mV, E_Cl ~ -88 mV, resting V_m ~ -72 mV",
            E_K < -90.0 && E_K > -100.0 && E_Na > 60.0 && E_Na < 72.0 && E_Cl < -80.0 && V_m < -65.0 && V_m > -80.0);
  s.require("GHK membrane voltage strictly lies inside [min(E_i), max(E_i)]",
            V_m >= std::min({E_K, E_Na, E_Cl}) && V_m <= std::max({E_K, E_Na, E_Cl}));

  // Single-ion limit: setting P_Na = P_Cl = 0 must recover E_K identically!
  cb::GhkIons pure_K = ions;
  pure_K.P_Na = 0.0; pure_K.P_Cl = 0.0;
  s.check("single-ion GHK recovers exact Nernst potential E_K", cb::ghk_potential_mV(pure_K) - E_K, 1e-12, "mV");

  // ---- 2. Osmotic Pressure & Boyle-van 't Hoff Volume Law
  s.check("isotonic relative volume is exact 1.0", cb::boyle_vant_hoff_relative_volume(300.0, 300.0, 0.25) - 1.0, 1e-14);
  s.check("hypotonic 150 mOsm swells cell to 0.25 + 0.75 * 2 = 1.75", cb::boyle_vant_hoff_relative_volume(150.0, 300.0, 0.25) - 1.75, 1e-14);
  s.require("300 mOsm (300 mol/m^3) at 310.15 K exerts ~7.73e5 Pa (~7.6 atm) osmotic pressure",
            std::fabs(cb::vant_hoff_pressure_Pa(300.0, 310.15) - 300.0 * cb::GAS_CONSTANT_R * 310.15) < 1e-6);

  // ---- 3. Hodgkin-Huxley (1952) All-or-None Action Potential
  const auto sub = cb::simulate_hodgkin_huxley(1.5, 5.0, 25.0, 35.0);
  const auto sup = cb::simulate_hodgkin_huxley(10.0, 5.0, 25.0, 40.0);
  s.require("subthreshold current (1.5 uA/cm^2) triggers zero action potentials", sub.spike_count == 0 && sub.peak_V_mV < -50.0);
  s.require("suprathreshold current (10 uA/cm^2) fires repetitive spikes with overshoot > +25 mV and AHP < -70 mV",
            sup.spike_count >= 2 && sup.peak_V_mV > 25.0 && sup.min_V_mV < -70.0);

  return s.done();
}
