// Checks of physiology::circulation: Fahraeus-Lindqvist blood rheology, exact Poiseuille-Hagen flow directly on
// anatomy::vessels::Tree, Murray's Law constant-shear optimality theorem, 3-element arterial Windkessel (120/80 mmHg),
// and Moens-Korteweg pulse-wave velocity.

#include <physiology/circulation/circulation.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace pc = physiology::circulation;

int main() {
  calx::verification::Suite s;

  // ---- 1. Fahraeus-Lindqvist Blood Viscosity
  const double mu_macro = pc::apparent_blood_viscosity_Pa_s(5.0, 0.45);    // 5 mm artery
  const double mu_micro = pc::apparent_blood_viscosity_Pa_s(0.03, 0.45);   // 30 um arteriole
  s.require("Fahraeus-Lindqvist effect reduces apparent viscosity in 30 um arterioles relative to 5 mm arteries",
            mu_micro < mu_macro && mu_macro > 0.003 && mu_macro < 0.0045 && mu_micro > 0.0014);

  // ---- 2. Exact Flow & Murray's Law Constant-Shear Theorem on anatomy::vessels::Tree
  // Build a 4-generation symmetric binary Murray tree (gamma = 3.0) with constant viscosity so exact Murray invariance holds:
  auto murray_tree = pc::make_binary_vascular_tree(4, 4.0, 20.0, 3.0);
  const auto rooted_m = anatomy::vessels::root_at(murray_tree, 0);
  const auto flow_m = pc::solve_vascular_tree_flow(murray_tree, rooted_m, 100.0, 20.0, 0.45, false, 0.0035);

  s.check("Kirchhoff mass conservation residual across every bifurcation is zero to machine precision",
          flow_m.max_kirchhoff_residual, 1e-18);
  s.check("fitted Murray exponent on r_{g+1} = r_g * 2^(-1/3) tree recovers 3.000",
          flow_m.fitted_murray_exponent - 3.0, 1e-6);
  s.check("wall shear stress is strictly uniform across ALL 4 generations on a Murray-optimal (gamma=3) tree (CV == 0)",
          flow_m.shear_stress_cv, 1e-12);
  // Hydraulic power identity: P_hyd = Q_total * (P_in - P_out) exactly!
  const double expected_power = flow_m.total_flow_m3_s * (100.0 - 20.0) * pc::PA_PER_MMHG;
  s.check("total hydraulic dissipation equals exact Q_total * Delta P",
          (flow_m.hydraulic_power_W - expected_power) / expected_power, 1e-12);

  // Non-Murray tree (gamma = 2.0, area-preserving) breaks constant wall shear stress!
  auto area_tree = pc::make_binary_vascular_tree(4, 4.0, 20.0, 2.0);
  const auto rooted_a = anatomy::vessels::root_at(area_tree, 0);
  const auto flow_a = pc::solve_vascular_tree_flow(area_tree, rooted_a, 100.0, 20.0, 0.45, false, 0.0035);
  s.require("area-preserving tree (gamma=2) violates uniform wall shear stress (CV > 0.25)",
            flow_a.shear_stress_cv > 0.25 && std::fabs(flow_a.fitted_murray_exponent - 2.0) < 1e-5);

  // ---- 3. 3-Element Arterial Windkessel (Westerhof 2009)
  const auto wk = pc::simulate_windkessel();
  s.require("adult resting 3-element Windkessel produces realistic systolic/diastolic/pulse pressure",
            wk.systolic_mmHg > 105.0 && wk.systolic_mmHg < 140.0 &&
                wk.diastolic_mmHg > 65.0 && wk.diastolic_mmHg < 95.0 &&
                wk.pulse_pressure_mmHg > 25.0 && wk.pulse_pressure_mmHg < 60.0);
  s.check("steady-state Windkessel MAP matches exact cycle-averaged CO*(Z0 + Rp)",
          wk.mean_arterial_mmHg - wk.theoretical_mean_mmHg, 0.4, "mmHg");

  // ---- 4. Moens-Korteweg Pulse-Wave Velocity & Womersley Number
  // Human aorta: E ~ 0.4 MPa = 4e5 Pa, h = 1.5 mm, r = 12 mm => c ~ sqrt(4e5 * 1.5e-3 / (2 * 1060 * 12e-3)) ~ 4.86 m/s
  const double pwv = pc::moens_korteweg_pwv_m_s(4.0e5, 0.0015, 0.012);
  s.require("human aortic Moens-Korteweg pulse-wave velocity lies in physiological 4-7 m/s range", pwv > 4.0 && pwv < 7.0);
  const double wom = pc::womersley_number(0.012, 72.0);
  s.require("human aortic Womersley number is inertia-dominated (> 10)", wom > 10.0 && wom < 25.0);

  return s.done();
}
