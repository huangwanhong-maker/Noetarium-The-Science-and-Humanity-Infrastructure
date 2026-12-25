// Checks of climate::variability: Jin (1997) ENSO recharge-discharge oscillator exact Bjerknes Hopf bifurcation,
// 3-5 yr oscillatory limit cycle, damped subcritical decay, and ~90-deg Wyrtki thermocline lead ahead of eastern SST.

#include <climate/variability/variability.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace cv = climate::variability;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact Bjerknes Hopf Bifurcation Criticality
  cv::EnsoRechargeParams p_super;  // default mu_bjerknes = 0.72 > mu_c = 0.65
  const auto st_super = cv::analyze_enso_stability(p_super);
  s.require("default Bjerknes coupling is supercritical with realistic 3-5 yr ENSO linear period",
            st_super.supercritical && st_super.linear_period_yr > 3.0 && st_super.linear_period_yr < 5.0);

  cv::EnsoRechargeParams p_crit = p_super;
  p_crit.mu_bjerknes = st_super.critical_mu_c;
  const auto st_crit = cv::analyze_enso_stability(p_crit);
  s.check("at exact critical Bjerknes mu_c, Jacobian trace vanishes identically (Hopf point)",
          st_crit.trace_per_mo, 1e-14);

  // ---- 2. Supercritical Limit-Cycle ENSO Simulation & Warm-Water Volume Quadrature Lead
  const auto traj_super = cv::simulate_enso(p_super, 0.5, 0.0, 50.0, 0.1);
  s.require("supercritical ENSO sustains realistic El Nino / La Nina limit cycle (~1-3 K) with 3-5 yr period",
            traj_super.peak_el_nino_K > 1.0 && traj_super.peak_el_nino_K < 3.5 &&
                traj_super.min_la_nina_K < -1.0 && traj_super.estimated_period_yr > 3.0 &&
                traj_super.estimated_period_yr < 5.0);
  s.require("equatorial thermocline depth h_W leads eastern Pacific SST T_E by ~6-15 months in quadrature (corr > 0.85)",
            traj_super.hw_lead_months >= 6.0 && traj_super.hw_lead_months <= 15.0 && traj_super.quadrature_corr > 0.85);

  // ---- 3. Subcritical Coupling (mu_B < mu_c): Perturbations Damp Back to Zero
  cv::EnsoRechargeParams p_sub = p_super;
  p_sub.mu_bjerknes = 0.45;
  const auto st_sub = cv::analyze_enso_stability(p_sub);
  const auto traj_sub = cv::simulate_enso(p_sub, 1.5, 0.0, 30.0, 0.1);
  s.require("subcritical Bjerknes coupling damps ENSO perturbation back toward equilibrium",
            !st_sub.supercritical && std::fabs(traj_sub.T_E_K.back()) < 0.05);

  return s.done();
}
