#include <calx/verification/check.hpp>
#include <air_quality/air_quality.hpp>

#include <cmath>

namespace aq = air_quality;

int main() {
  calx::verification::Suite suite;

  // 1. Exact closed-form gas-phase checks (Part 3 §1)
  {
    const double o3 = aq::chapman_ozone_steady(1e-11, 1e-3, 6e-34, 8e-15, 2e17, 1e18);
    const double expected = std::sqrt((1e-11 * 6e-34 * 1e18) / (1e-3 * 8e-15)) * 2e17;
    suite.check("Chapman ozone exact closed form", o3 - expected, 1e-6);

    const double o3_pss = aq::leighton_pss_ozone_ppb(0.006, 4.4e-4, 22.0, 10.0);
    suite.check("Leighton PSS exact ratio", o3_pss - (0.006 * 22.0) / (4.4e-4 * 10.0), 1e-12);

    const double f_ch4 = aq::methane_oh_feedback_factor(0.2857142857142857);
    suite.check("CH4-CO-OH exact feedback factor f = 1/(1-s) = 1.4", f_ch4 - 1.4, 1e-12);
  }

  // 2. Street-canyon chemistry-ventilation box: exact steady-state residual & Da ~ 2-4 regime
  {
    aq::StreetCanyonParams p; // H=20m, W=16m (H/W=1.25), U=2.5 m/s, rush-hour traffic
    p.E_NOx_ppb_s = 0.15;
    const auto st = aq::solve_street_canyon_box(p);

    // Exact residual check on all three box balance equations
    const double E_NO2 = p.f_NO2_primary * p.E_NOx_ppb_s;
    const double E_NO = (1.0 - p.f_NO2_primary) * p.E_NOx_ppb_s;
    const double res_NO = E_NO - (st.NO_ppb - p.bg_NO_ppb) / st.tau_vent_s
                        - p.k1_ppb_s * st.NO_ppb * st.O3_ppb + p.J_NO2_s * st.NO2_ppb;
    const double res_NO2 = E_NO2 - (st.NO2_ppb - p.bg_NO2_ppb) / st.tau_vent_s
                         + p.k1_ppb_s * st.NO_ppb * st.O3_ppb - p.J_NO2_s * st.NO2_ppb;
    const double res_O3 = -(st.O3_ppb - p.bg_O3_ppb) / st.tau_vent_s
                        - p.k1_ppb_s * st.NO_ppb * st.O3_ppb + p.J_NO2_s * st.NO2_ppb;
    suite.check("canyon NO balance residual", res_NO, 1e-11);
    suite.check("canyon NO2 balance residual", res_NO2, 1e-11);
    suite.check("canyon O3 balance residual", res_O3, 1e-11);

    // Survey Part 3 §11: street canyon enters Da > 1 chemistry-ventilation competition regime,
    // and O3 titration amplifies NO2 far above the naive inert ventilation baseline!
    suite.require("street canyon Damkohler number in competitive regime (Da > 1.5)",
                  st.damkohler_Da > 1.5 && st.damkohler_Da < 12.0);
    suite.require("chemistry amplifies NO2 above naive inert-ventilation baseline",
                  st.chemical_NO2_excess_ppb > 10.0);

    // Deeper canyon (H/W = 2.5) traps more NO2 and raises Damkohler number
    aq::StreetCanyonParams p_deep = p;
    p_deep.height_m = 40.0;
    const auto st_deep = aq::solve_street_canyon_box(p_deep);
    suite.require("deeper canyon increases Damkohler and NO2",
                  st_deep.damkohler_Da > st.damkohler_Da && st_deep.NO2_ppb > st.NO2_ppb);
  }

  // 3. Credal PM2.5 concentration-response library exposes genuine structural range
  {
    const auto env = aq::evaluate_pm25_credal_burden(25.0);
    suite.require("credal PM2.5 envelope exposes non-trivial structural spread",
                  env.paf_min > 0.05 && env.paf_max > env.paf_min && env.structural_ratio > 1.15);
    const auto clean = aq::evaluate_pm25_credal_burden(2.0);
    suite.check("below TMREL yields zero attributable fraction", clean.paf_max, 1e-12);
  }

  return suite.done();
}
