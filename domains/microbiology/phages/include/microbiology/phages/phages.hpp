// Microbiology — Phage-Host Dynamics, Lambda Lysis-Lysogeny Decision Switch (coupled to cell_biology::regulation),
// and CRISPR-Cas Adaptive Immunity Escape Threshold:
// Levin, Stewart & Chao (1977) chemostat bacteria-phage predator-prey dynamics, Arkin-Ross-McAdams (1998) / Zeng (2010)
// MOI-dependent CI-Cro phage lambda genetic switch, and CRISPR spacer acquisition & escape-mutant threshold.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <cell_biology/regulation/regulation.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace microbiology::phages {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("microbiology::phages: ") + what);
}
}  // namespace detail

// ---- 1. Levin, Stewart & Chao (1977) Bacteria-Phage Chemostat Dynamics -----------------------------------------------------

struct PhageChemostatParams {
  double mu_max_per_hr = 0.8;     // Host max growth rate (h^-1)
  double Ks = 4.0;                // Resource half-saturation (ug/mL)
  double yield_e = 5e-7;          // Resource consumed per new host cell (ug)
  double R_in = 100.0;            // Feed resource concentration (ug/mL)
  double D_per_hr = 0.2;          // Chemostat dilution rate (h^-1)
  double adsorption_phi = 1e-9;   // Phage adsorption rate constant (mL / (cell * h))
  double lysis_rate = 2.0;        // 1 / latent period (h^-1, latent period = 30 min)
  double burst_beta = 50.0;       // Virions released per lysed cell
  double phage_decay = 0.05;      // Free phage inactivation rate (h^-1)
};

// Exact phage basic reproduction number R0_phage at the phage-free host chemostat steady state S*.
inline double phage_invasion_R0(const PhageChemostatParams& p) {
  detail::require(p.mu_max_per_hr > p.D_per_hr && p.D_per_hr > 0.0 && p.lysis_rate > 0.0 && p.burst_beta > 0.0,
                  "invalid phage chemostat parameters");
  const double R_star = (p.Ks * p.D_per_hr) / (p.mu_max_per_hr - p.D_per_hr);
  if (R_star >= p.R_in) return 0.0;
  const double S_star = (p.R_in - R_star) / p.yield_e;
  const double p_adsorb = (p.adsorption_phi * S_star) / (p.adsorption_phi * S_star + p.D_per_hr + p.phage_decay);
  const double p_lyse = p.lysis_rate / (p.lysis_rate + p.D_per_hr);
  return p.burst_beta * p_adsorb * p_lyse;
}

struct PhageChemostatRun {
  std::vector<double> t_hr;
  std::vector<double> resource;
  std::vector<double> susceptible;
  std::vector<double> infected;
  std::vector<double> phage;
  double R0_phage = 0.0;
  double peak_phage = 0.0;
  double min_susceptible = 0.0;
  double final_phage = 0.0;
  double final_susceptible = 0.0;
};

inline PhageChemostatRun simulate_phage_chemostat(const PhageChemostatParams& p, double R0_init, double S0,
                                                  double I0, double P0, double t_end_hr = 80.0, double dt_hr = 0.02) {
  detail::require(R0_init >= 0.0 && S0 >= 0.0 && I0 >= 0.0 && P0 >= 0.0 && t_end_hr > 0.0 && dt_hr > 0.0,
                  "invalid phage chemostat initial state");
  const std::size_t n = static_cast<std::size_t>(std::ceil(t_end_hr / dt_hr));
  PhageChemostatRun out;
  out.R0_phage = phage_invasion_R0(p);
  out.peak_phage = P0;
  out.min_susceptible = S0;
  const std::size_t stride = std::max<std::size_t>(1, n / 400);

  double R = R0_init, S = S0, I = I0, P = P0;
  auto rhs = [&](double rv, double sv, double iv, double pv,
                 double& dR, double& dS, double& dI, double& dP) {
    const double mu = p.mu_max_per_hr * std::max(0.0, rv) / (p.Ks + std::max(0.0, rv));
    const double inf = p.adsorption_phi * std::max(0.0, sv) * std::max(0.0, pv);
    dR = p.D_per_hr * (p.R_in - rv) - mu * p.yield_e * std::max(0.0, sv);
    dS = (mu - p.D_per_hr) * sv - inf;
    dI = inf - (p.lysis_rate + p.D_per_hr) * iv;
    dP = p.burst_beta * p.lysis_rate * iv - inf - (p.D_per_hr + p.phage_decay) * pv;
  };

  for (std::size_t k = 0; k <= n; ++k) {
    out.peak_phage = std::max(out.peak_phage, P);
    out.min_susceptible = std::min(out.min_susceptible, S);
    if (k % stride == 0 || k == n) {
      out.t_hr.push_back(static_cast<double>(k) * dt_hr);
      out.resource.push_back(R);
      out.susceptible.push_back(S);
      out.infected.push_back(I);
      out.phage.push_back(P);
    }
    if (k == n) break;
    double k1r, k1s, k1i, k1p, k2r, k2s, k2i, k2p, k3r, k3s, k3i, k3p, k4r, k4s, k4i, k4p;
    rhs(R, S, I, P, k1r, k1s, k1i, k1p);
    rhs(R + 0.5 * dt_hr * k1r, S + 0.5 * dt_hr * k1s, I + 0.5 * dt_hr * k1i, P + 0.5 * dt_hr * k1p, k2r, k2s, k2i, k2p);
    rhs(R + 0.5 * dt_hr * k2r, S + 0.5 * dt_hr * k2s, I + 0.5 * dt_hr * k2i, P + 0.5 * dt_hr * k2p, k3r, k3s, k3i, k3p);
    rhs(R + dt_hr * k3r, S + dt_hr * k3s, I + dt_hr * k3i, P + dt_hr * k3p, k4r, k4s, k4i, k4p);
    R = std::max(0.0, R + (dt_hr / 6.0) * (k1r + 2.0 * k2r + 2.0 * k3r + k4r));
    S = std::max(0.0, S + (dt_hr / 6.0) * (k1s + 2.0 * k2s + 2.0 * k3s + k4s));
    I = std::max(0.0, I + (dt_hr / 6.0) * (k1i + 2.0 * k2i + 2.0 * k3i + k4i));
    P = std::max(0.0, P + (dt_hr / 6.0) * (k1p + 2.0 * k2p + 2.0 * k3p + k4p));
  }
  out.final_phage = P;
  out.final_susceptible = S;
  return out;
}

// ---- 2. Phage Lambda CI-Cro Lysis-Lysogeny Decision Switch (Coupled to cell_biology::regulation::ToggleSwitchParams) -------

struct LambdaSwitchOutcome {
  int moi = 1;
  double final_cI = 0.0;
  double final_Cro = 0.0;
  bool lysogenic = false;  // true if CI dominates (lysogeny), false if Cro dominates (lysis)
};

// Multiplicity of infection (MOI = m phage genomes) amplifies cooperative CII-driven CI establishment pulse while
// Cro competes symmetrically; builds directly on cell_biology::regulation::simulate_toggle_switch!
inline LambdaSwitchOutcome evaluate_lambda_decision(int moi, double host_richness = 1.0) {
  detail::require(moi >= 1 && host_richness > 0.0, "MOI must be >= 1 and host_richness > 0");
  // Cooperativity of CII/PRE activation scales quadratically with gene dosage (MOI) and inversely with host protease FtsH (richness):
  const double cII_boost = (0.95 * static_cast<double>(moi) * static_cast<double>(moi)) /
                           (1.0 + 0.55 * host_richness * static_cast<double>(moi));
  cell_biology::regulation::ToggleParams sw;
  sw.alpha1 = 3.2 + cII_boost;  // CI synthesis driven by PRE/PRM
  sw.alpha2 = 4.2;              // Cro synthesis driven by P_R
  sw.beta = 2.5;
  sw.gamma = 2.5;
  // Initial transient bias from early transcription: CII establishment raises initial CI with MOI
  const double cI0 = 0.4 * static_cast<double>(moi);
  const double cro0 = 1.2;
  const auto traj = cell_biology::regulation::simulate_toggle_switch(cI0, cro0, sw, 40.0, 0.02);
  LambdaSwitchOutcome out;
  out.moi = moi;
  out.final_cI = traj.u.back();
  out.final_Cro = traj.v.back();
  out.lysogenic = out.final_cI > out.final_Cro;
  return out;
}

// ---- 3. CRISPR-Cas Adaptive Immunity Escape Criterion ----------------------------------------------------------------------

// Effective reproduction number of wild-type phage facing a host fraction f_imm carrying matching CRISPR spacers
// with cleavage efficacy eta in [0, 1]. Exact herd-immunity threshold: f_imm > (1 - 1/R0) / eta.
inline double crispr_effective_R0(double R0_naive, double immune_fraction, double cleavage_efficacy = 0.98) {
  detail::require(R0_naive >= 0.0 && immune_fraction >= 0.0 && immune_fraction <= 1.0 &&
                      cleavage_efficacy >= 0.0 && cleavage_efficacy <= 1.0,
                  "invalid CRISPR parameters");
  return R0_naive * (1.0 - cleavage_efficacy * immune_fraction);
}

inline double crispr_critical_immune_fraction(double R0_naive, double cleavage_efficacy = 0.98) {
  detail::require(R0_naive > 1.0 && cleavage_efficacy > 0.0 && cleavage_efficacy <= 1.0,
                  "critical CRISPR fraction requires R0 > 1 and cleavage_efficacy > 0");
  return (1.0 - 1.0 / R0_naive) / cleavage_efficacy;
}

}  // namespace microbiology::phages
