// Checks of microbiology::infection: Nowak & May (2000) within-host viral T-I-V equilibrium & antiviral eradication
// threshold epsilon_c = 1 - 1/R0, plus Regoes et al. (2004) Hill antibiotic pharmacodynamics & Mutant Selection Window.

#include <microbiology/infection/infection.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace mi = microbiology::infection;

int main() {
  calx::verification::Suite s;

  // ---- 1. Nowak & May (2000) Within-Host Viral Infection (T-I-V)
  mi::ViralParams vp;
  const auto eq_untreated = mi::viral_steady_state(vp);
  s.require("untreated HIV-scale within-host parameters have R0 > 2 and endemic steady state",
            eq_untreated.R0_untreated > 2.0 && eq_untreated.endemic && eq_untreated.V_star > 1e5);

  const auto traj_untreated = mi::simulate_within_host(vp, eq_untreated.T0, 0.0, 100.0, 400.0, 0.02);
  s.check("untreated within-host ODE converges to exact analytical endemic V*",
          (traj_untreated.final_V - eq_untreated.V_star) / eq_untreated.V_star, 0.02);

  // Above critical antiviral efficacy epsilon > 1 - 1/R0 -> R0_eff < 1 -> viral clearance!
  mi::ViralParams vp_treated = vp;
  vp_treated.drug_efficacy = std::min(0.99, eq_untreated.critical_efficacy + 0.15);
  const auto eq_treated = mi::viral_steady_state(vp_treated);
  const auto traj_treated = mi::simulate_within_host(vp_treated, eq_untreated.T_star, eq_untreated.I_star, eq_untreated.V_star, 120.0, 0.02);
  s.require("antiviral above critical efficacy (epsilon > 1 - 1/R0) suppresses R0_eff < 1 and clears viral load",
            !eq_treated.endemic && eq_treated.R0_effective < 1.0 && traj_treated.final_V < 1e-2);

  // ---- 2. Regoes et al. (2004) Pharmacodynamic Killing Curve & Mutant Selection Window [MSC, MPC]
  mi::AntibioticPDParams wt{0.70, -3.0, 1.0, 1.5};
  mi::AntibioticPDParams res{0.62, -3.0, 8.0, 1.5};  // 8x higher MIC, ~11% fitness cost in drug-free media

  s.check("PD curve at c = 0 equals psi_max", mi::pharmacodynamic_growth_rate(wt, 0.0) - wt.psi_max_per_hr, 1e-14);
  s.check("PD curve at c = MIC equals 0 identically", mi::pharmacodynamic_growth_rate(wt, wt.mic_ug_mL), 1e-14);
  s.require("PD curve at high antibiotic approaches psi_min < 0",
            mi::pharmacodynamic_growth_rate(wt, 100.0) < -2.9);

  const auto msw = mi::mutant_selection_window(wt, res);
  s.require("Minimal Selective Concentration lies strictly BELOW wild-type MIC (sub-MIC selection, Gullberg 2011)",
            msw.msc_ug_mL > 0.0 && msw.msc_ug_mL < msw.mic_wt_ug_mL && msw.mpc_ug_mL == res.mic_ug_mL);
  s.check("at MSC, wild-type and resistant mutant net growth rates are equal",
          mi::pharmacodynamic_growth_rate(res, msw.msc_ug_mL) - mi::pharmacodynamic_growth_rate(wt, msw.msc_ug_mL), 1e-12);
  const double mid_window = 0.5 * (msw.mic_wt_ug_mL + msw.mpc_ug_mL);
  s.require("inside Mutant Selection Window (MIC < c < MPC), resistant mutant grows while wild-type is killed",
            mi::pharmacodynamic_growth_rate(res, mid_window) > 0.0 && mi::pharmacodynamic_growth_rate(wt, mid_window) < 0.0);

  return s.done();
}
