// Microbiology — Within-Host Infection Dynamics & Antibiotic Pharmacodynamics:
// Nowak & May (2000) target-cell-limited viral infection (T-I-V) model with exact R0, chronic endemic setpoint,
// and antiviral eradication efficacy threshold epsilon_c = 1 - 1/R0; Regoes et al. (2004) Hill pharmacodynamic
// antibiotic killing curve & exact Mutant Selection Window [MSC, MPC].
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace microbiology::infection {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("microbiology::infection: ") + what);
}
}  // namespace detail

// ---- 1. Nowak & May (2000) Within-Host Viral Dynamics (T-I-V Model) --------------------------------------------------------

struct ViralParams {
  double lambda_supply = 1e4;   // Uninfected target-cell production (cells mL^-1 day^-1)
  double d_target = 0.01;       // Uninfected target-cell death rate (day^-1) -> T0 = lambda / d = 1e6 cells/mL
  double beta_infect = 2.4e-8;  // Infection rate constant (mL virion^-1 day^-1)
  double delta_infected = 0.5;  // Infected-cell death rate (day^-1)
  double p_production = 2000.0; // Viral production per infected cell (virions cell^-1 day^-1)
  double c_clearance = 23.0;    // Free virion clearance rate (day^-1)
  double drug_efficacy = 0.0;   // Antiviral efficacy epsilon in [0, 1) reducing effective beta or p by (1 - epsilon)
};

struct ViralEquilibria {
  double T0 = 0.0;                  // Infection-free target-cell density lambda / d
  double R0_untreated = 0.0;        // (beta * p * T0) / (delta * c)
  double R0_effective = 0.0;        // (1 - epsilon) * R0_untreated
  double critical_efficacy = 0.0;   // epsilon_c = max(0, 1 - 1 / R0_untreated)
  bool endemic = false;
  double T_star = 0.0;
  double I_star = 0.0;
  double V_star = 0.0;
};

inline ViralEquilibria viral_steady_state(const ViralParams& p) {
  detail::require(p.lambda_supply > 0.0 && p.d_target > 0.0 && p.beta_infect > 0.0 &&
                      p.delta_infected > 0.0 && p.p_production > 0.0 && p.c_clearance > 0.0 &&
                      p.drug_efficacy >= 0.0 && p.drug_efficacy < 1.0,
                  "invalid Nowak-May viral parameters");
  ViralEquilibria out;
  out.T0 = p.lambda_supply / p.d_target;
  out.R0_untreated = (p.beta_infect * p.p_production * out.T0) / (p.delta_infected * p.c_clearance);
  const double eff = 1.0 - p.drug_efficacy;
  out.R0_effective = eff * out.R0_untreated;
  out.critical_efficacy = out.R0_untreated > 1.0 ? (1.0 - 1.0 / out.R0_untreated) : 0.0;
  if (out.R0_effective <= 1.0) {
    out.endemic = false;
    out.T_star = out.T0;
    out.I_star = 0.0;
    out.V_star = 0.0;
  } else {
    out.endemic = true;
    out.T_star = out.T0 / out.R0_effective;
    out.I_star = (p.lambda_supply / p.delta_infected) * (1.0 - 1.0 / out.R0_effective);
    out.V_star = (p.d_target / (eff * p.beta_infect)) * (out.R0_effective - 1.0);
  }
  return out;
}

struct ViralTrajectory {
  std::vector<double> t_day;
  std::vector<double> T;
  std::vector<double> I;
  std::vector<double> V;
  double peak_V = 0.0;
  double final_V = 0.0;
};

inline ViralTrajectory simulate_within_host(const ViralParams& p, double T0_init, double I0, double V0,
                                            double t_end_day = 120.0, double dt_day = 0.01) {
  detail::require(T0_init >= 0.0 && I0 >= 0.0 && V0 >= 0.0 && t_end_day > 0.0 && dt_day > 0.0,
                  "invalid within-host simulation state");
  const std::size_t n = static_cast<std::size_t>(std::ceil(t_end_day / dt_day));
  const std::size_t stride = std::max<std::size_t>(1, n / 400);
  const double beta_eff = (1.0 - p.drug_efficacy) * p.beta_infect;

  ViralTrajectory out;
  double T = T0_init, I = I0, V = V0;
  auto rhs = [&](double tv, double iv, double vv, double& dT, double& dI, double& dV) {
    dT = p.lambda_supply - p.d_target * tv - beta_eff * tv * vv;
    dI = beta_eff * tv * vv - p.delta_infected * iv;
    dV = p.p_production * iv - p.c_clearance * vv;
  };

  for (std::size_t k = 0; k <= n; ++k) {
    out.peak_V = std::max(out.peak_V, V);
    if (k % stride == 0 || k == n) {
      out.t_day.push_back(static_cast<double>(k) * dt_day);
      out.T.push_back(T);
      out.I.push_back(I);
      out.V.push_back(V);
    }
    if (k == n) break;
    double k1t, k1i, k1v, k2t, k2i, k2v, k3t, k3i, k3v, k4t, k4i, k4v;
    rhs(T, I, V, k1t, k1i, k1v);
    rhs(T + 0.5 * dt_day * k1t, I + 0.5 * dt_day * k1i, V + 0.5 * dt_day * k1v, k2t, k2i, k2v);
    rhs(T + 0.5 * dt_day * k2t, I + 0.5 * dt_day * k2i, V + 0.5 * dt_day * k2v, k3t, k3i, k3v);
    rhs(T + dt_day * k3t, I + dt_day * k3i, V + dt_day * k3v, k4t, k4i, k4v);
    T = std::max(0.0, T + (dt_day / 6.0) * (k1t + 2.0 * k2t + 2.0 * k3t + k4t));
    I = std::max(0.0, I + (dt_day / 6.0) * (k1i + 2.0 * k2i + 2.0 * k3i + k4i));
    V = std::max(0.0, V + (dt_day / 6.0) * (k1v + 2.0 * k2v + 2.0 * k3v + k4v));
  }
  out.final_V = V;
  return out;
}

// ---- 2. Regoes et al. (2004) Hill Pharmacodynamic Antibiotic Killing & Mutant Selection Window -----------------------------

struct AntibioticPDParams {
  double psi_max_per_hr = 0.7;    // Max net growth rate in absence of antibiotic (> 0)
  double psi_min_per_hr = -3.0;   // Max net killing rate at saturating antibiotic (< 0)
  double mic_ug_mL = 1.0;         // Minimum Inhibitory Concentration where net growth psi(MIC) == 0
  double hill_kappa = 1.5;        // Hill steepness coefficient
};

// Exact Regoes et al. (2004, Antimicrob. Agents Chemother. 48:3670) pharmacodynamic net growth rate:
//   psi(0) = psi_max, psi(MIC) = 0, lim_{a -> inf} psi(a) = psi_min.
inline double pharmacodynamic_growth_rate(const AntibioticPDParams& p, double conc_ug_mL) {
  detail::require(p.psi_max_per_hr > 0.0 && p.psi_min_per_hr < 0.0 && p.mic_ug_mL > 0.0 &&
                      p.hill_kappa > 0.0 && conc_ug_mL >= 0.0,
                  "invalid antibiotic pharmacodynamic parameters");
  if (conc_ug_mL == 0.0) return p.psi_max_per_hr;
  const double x = std::pow(conc_ug_mL / p.mic_ug_mL, p.hill_kappa);
  const double ratio = -p.psi_min_per_hr / p.psi_max_per_hr;
  return p.psi_max_per_hr - ((p.psi_max_per_hr - p.psi_min_per_hr) * x) / (x + ratio);
}

struct MutantSelectionWindow {
  double msc_ug_mL = 0.0;    // Minimal Selective Concentration where psi_res(a) == psi_wt(a) (below MIC_wt!)
  double mic_wt_ug_mL = 0.0; // Wild-type MIC
  double mpc_ug_mL = 0.0;    // Mutant Prevention Concentration (= resistant mutant MIC)
};

// Computes exact Minimal Selective Concentration (MSC, Gullberg et al. 2011) and Mutant Selection Window [MSC, MPC]
// between a wild-type strain and a resistant mutant carrying a fitness cost (psi_max_res < psi_max_wt, MIC_res > MIC_wt).
inline MutantSelectionWindow mutant_selection_window(const AntibioticPDParams& wt, const AntibioticPDParams& res) {
  detail::require(res.mic_ug_mL > wt.mic_ug_mL && res.psi_max_per_hr < wt.psi_max_per_hr,
                  "mutant must have higher MIC and fitness cost relative to wild-type");
  // Bisect for MSC in (0, res.mic_ug_mL) where f(a) = psi_res(a) - psi_wt(a) crosses 0 from negative to positive.
  double lo = 0.0, hi = res.mic_ug_mL;
  for (int iter = 0; iter < 80; ++iter) {
    const double mid = 0.5 * (lo + hi);
    const double diff = pharmacodynamic_growth_rate(res, mid) - pharmacodynamic_growth_rate(wt, mid);
    if (diff < 0.0) lo = mid; else hi = mid;
  }
  return {0.5 * (lo + hi), wt.mic_ug_mL, res.mic_ug_mL};
}

}  // namespace microbiology::infection
