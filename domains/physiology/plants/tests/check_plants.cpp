// Checks of physiology::plants: Farquhar-von Caemmerer-Berry (1980) C3 photosynthesis, CO2 fertilization,
// light-limited vs. Rubisco-limited regime transition, Ball-Berry stomatal coupling, and SPAC xylem cavitation.

#include <physiology/plants/plants.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace pp = physiology::plants;

int main() {
  calx::verification::Suite s;

  // ---- 1. C3 Leaf Photosynthesis Regimes & CO2 Fertilization
  const auto sunny_420 = pp::solve_c3_leaf({1200.0, 420.0, 25.0, 0.65});
  const auto sunny_700 = pp::solve_c3_leaf({1200.0, 700.0, 25.0, 0.65});
  const auto shade_150 = pp::solve_c3_leaf({150.0,  420.0, 25.0, 0.65});
  const auto dark      = pp::solve_c3_leaf({0.0,    420.0, 25.0, 0.65});

  s.require("sunlit C3 leaf at 420 ppm assimilates realistic 12-26 umol CO2 m^-2 s^-1 with Ci < Ca",
            sunny_420.A_net > 12.0 && sunny_420.A_net < 26.0 && sunny_420.C_i_ppm < 420.0 && sunny_420.C_i_ppm > 200.0);
  s.require("elevated CO2 (700 ppm) increases net assimilation and intrinsic water-use efficiency (iWUE)",
            sunny_700.A_net > sunny_420.A_net && sunny_700.iWUE > sunny_420.iWUE * 1.4);
  s.require("low light (150 PPFD) enters RuBP-light limited regime with lower assimilation",
            shade_150.limiting_regime == "RuBP-light" && shade_150.A_net < sunny_420.A_net);
  s.require("darkness produces negative net CO2 assimilation (mitochondrial respiration -Rd)",
            dark.A_net < 0.0 && std::fabs(dark.A_net + dark.R_d) < 0.1);

  // ---- 2. SPAC Hydraulic Potential & Xylem Cavitation Vulnerability
  const auto moist = pp::evaluate_spac(-0.3, 3.0, 4.0, 15.0, -3.0, 2.5);
  const auto drought = pp::evaluate_spac(-2.2, 3.0, 4.0, 15.0, -3.0, 2.5);
  s.require("leaf water potential is more negative than soil potential and drops further under drought",
            moist.psi_leaf_MPa < -0.3 && drought.psi_leaf_MPa < moist.psi_leaf_MPa && drought.plc_fraction > 0.5);
  // Exact P50 calibration check: when psi_leaf == p50 (-3.0 MPa), PLC == 0.500000 exactly!
  const auto at_p50 = pp::evaluate_spac(-3.0, 0.0, 4.0, 0.0, -3.0, 2.5);
  s.check("Weibull vulnerability curve equals exact 0.5 at Psi_leaf == P50", at_p50.plc_fraction - 0.5, 1e-14);

  return s.done();
}
