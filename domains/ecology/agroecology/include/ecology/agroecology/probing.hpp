// Multi-Factor Agro-Ecological and Policy Dynamics Under Controllable
// Perturbative Probing (ecology::agroecology, ADR 0263).
//
// Pure header-only C++20; zero file, network, or stdout I/O; zero raw new/delete.
// Directly composes:
//   - foundations/klimax/probing (klimax::probing, ADR 0262)
//   - domains/ecology/soils      (ecology::soils, ADR 0213: 4-pool RothC + microbial credal SOC)
//   - foundations/calx/linalg    (calx::linalg)
//
// Six domain subsystems instantiating Paper 1's foundational probing operators on the
// coupled six-factor agro-ecological-policy field (Harvest H, Soil S, Water W,
// Forests F, Biodiversity B, Policy/Liquidity P):
//   (1) Six-Factor Four-Timescale Agro-Ecological Schur Decimation & RothC Soil Memory
//   (2) Subsidy Fading Test (ON-vs-OFF Ranking Reversal) & Plural Standing Profiles
//   (3) Non-Commutative Policy Bundling, Bilinear/Cubic Synergy & Safe Sequencing
//   (4) Spatial-Seasonal Causal-Reach Non-Fungibility, Three Criticality Predicates &
//       Section 3.5 Watershed Two-Complex Spillover/Leakage Probing
//   (5) Phase-Matched Seasonal Resonance, Soil-Debt Non-Normal Surges, Drought/Price
//       R-Tipping & Active-Probe Collapse Precautionary Handoff
//   (6) Ethically Bounded Agro-Ecological Field Probing Cone (EP1-EP5 + Tenure Floor)
//       & Soil-Credal Two-Tier Twin-Discrepancy Certification

#pragma once

#include <ecology/soils/soils.hpp>
#include <klimax/probing.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

namespace ecology::agroecology {

// ============================================================================
// Regional Archetypes Calibrated to Official Grade A FAOSTAT + World Bank ESG
// ============================================================================

enum class AgroBiomeArchetype {
  SubSaharanLowInput,     // Low fert (6.1 kg/ha), low AOI (0.15), forest loss (-2.76 pp/20yr)
  MENAAridAquifer,        // Hyper-arid water stress (116.7%), low forest (2.8%), +0.99 C/20yr
  SouthAsiaIntensiveInput,// High fert (53.0 kg/ha), water stress (60.6%), low NUE (38.4%)
  TropicalForestFrontier  // High forest (46.8-47.8%), frontier loss (-1.7 to -2.7 pp/20yr)
};

struct AgroBiomeParams {
  AgroBiomeArchetype archetype = AgroBiomeArchetype::SubSaharanLowInput;
  std::string label;
  // Grade A regional empirical anchors (medians from FAOSTAT + WB ESG)
  double mineral_fert_kg_ha = 6.10;
  double baseline_nue_pct = 58.44;
  double water_stress_pct = 5.09;
  double forest_cover_pct = 23.61;
  double protected_area_pct = 12.85;
  double policy_aoi = 0.15;
  double temp_anomaly_c = 1.21;
  // Soil RothC physical calibration parameters
  double litter_input_tC_ha_yr = 2.6;
  double clay_percent = 22.0;
  double env_rate_modifier = 1.15;
  // Dynamical coupling & resilience parameters
  double baseline_harvest = 0.72;
  double baseline_soil = 0.62;
  double baseline_water = 0.78;
  double baseline_forest = 0.68;
  double baseline_biodiv = 0.66;
  double baseline_liquidity = 0.45;
  double soil_depletion_sens = 0.35;  // Sensitivity of soil/NUE to unbundled mineral excess
  double water_drawdown_sens = 0.28;  // Sensitivity of aquifer to intensive irrigation/input push
  double frontier_leakage_coeff = 0.32; // Forest encroachment propensity under income/subsidy shock
  double liquidity_constraint = 0.55; // Smallholder up-front transition liquidity barrier
};

inline AgroBiomeParams default_biome_params(AgroBiomeArchetype kind) {
  AgroBiomeParams p;
  p.archetype = kind;
  switch (kind) {
    case AgroBiomeArchetype::SubSaharanLowInput:
      p.label = "Sub-Saharan Low-Input Frontier";
      p.mineral_fert_kg_ha = 6.10;
      p.baseline_nue_pct = 58.44;
      p.water_stress_pct = 5.09;
      p.forest_cover_pct = 23.61;
      p.protected_area_pct = 12.85;
      p.policy_aoi = 0.15;
      p.temp_anomaly_c = 1.21;
      p.litter_input_tC_ha_yr = 2.2;
      p.clay_percent = 18.0;
      p.env_rate_modifier = 1.35;
      p.baseline_harvest = 0.62;
      p.baseline_soil = 0.56;
      p.baseline_water = 0.74;
      p.baseline_forest = 0.60;
      p.baseline_biodiv = 0.68;
      p.baseline_liquidity = 0.36;
      p.soil_depletion_sens = 0.28;
      p.water_drawdown_sens = 0.18;
      p.frontier_leakage_coeff = 0.40;
      p.liquidity_constraint = 0.68;
      break;
    case AgroBiomeArchetype::MENAAridAquifer:
      p.label = "Hyper-Arid Aquifer-Stressed Basin";
      p.mineral_fert_kg_ha = 49.13;
      p.baseline_nue_pct = 39.36;
      p.water_stress_pct = 116.71;
      p.forest_cover_pct = 2.84;
      p.protected_area_pct = 4.50;
      p.policy_aoi = 0.26;
      p.temp_anomaly_c = 1.85;
      p.litter_input_tC_ha_yr = 1.6;
      p.clay_percent = 15.0;
      p.env_rate_modifier = 1.45;
      p.baseline_harvest = 0.68;
      p.baseline_soil = 0.48;
      p.baseline_water = 0.34;
      p.baseline_forest = 0.25;
      p.baseline_biodiv = 0.42;
      p.baseline_liquidity = 0.52;
      p.soil_depletion_sens = 0.38;
      p.water_drawdown_sens = 0.58;
      p.frontier_leakage_coeff = 0.18;
      p.liquidity_constraint = 0.48;
      break;
    case AgroBiomeArchetype::SouthAsiaIntensiveInput:
      p.label = "Intensive Groundwater-Input Basin";
      p.mineral_fert_kg_ha = 53.01;
      p.baseline_nue_pct = 38.36;
      p.water_stress_pct = 60.62;
      p.forest_cover_pct = 7.65;
      p.protected_area_pct = 6.25;
      p.policy_aoi = 0.26;
      p.temp_anomaly_c = 1.58;
      p.litter_input_tC_ha_yr = 3.2;
      p.clay_percent = 26.0;
      p.env_rate_modifier = 1.25;
      p.baseline_harvest = 0.84;
      p.baseline_soil = 0.54;
      p.baseline_water = 0.44;
      p.baseline_forest = 0.38;
      p.baseline_biodiv = 0.48;
      p.baseline_liquidity = 0.56;
      p.soil_depletion_sens = 0.46;
      p.water_drawdown_sens = 0.50;
      p.frontier_leakage_coeff = 0.22;
      p.liquidity_constraint = 0.45;
      break;
    case AgroBiomeArchetype::TropicalForestFrontier:
      p.label = "Humid Tropical Forest-Agriculture Frontier";
      p.mineral_fert_kg_ha = 42.50;
      p.baseline_nue_pct = 41.80;
      p.water_stress_pct = 14.15;
      p.forest_cover_pct = 47.30;
      p.protected_area_pct = 7.08;
      p.policy_aoi = 0.24;
      p.temp_anomaly_c = 1.33;
      p.litter_input_tC_ha_yr = 4.4;
      p.clay_percent = 32.0;
      p.env_rate_modifier = 1.10;
      p.baseline_harvest = 0.78;
      p.baseline_soil = 0.64;
      p.baseline_water = 0.80;
      p.baseline_forest = 0.76;
      p.baseline_biodiv = 0.78;
      p.baseline_liquidity = 0.48;
      p.soil_depletion_sens = 0.34;
      p.water_drawdown_sens = 0.22;
      p.frontier_leakage_coeff = 0.56;
      p.liquidity_constraint = 0.52;
      break;
  }
  return p;
}

// ============================================================================
// (1) Six-Factor Four-Timescale Schur Decimation & RothC Soil Memory
// ============================================================================
//
// Evaluation partition for short-horizon (1-3 yr) agricultural monitoring:
//   Observed fast-evaluated sector (n_obs = 3):
//     0: Harvest / livelihood yield H  (tau_H = 0.50 yr, seasonal/annual)
//     1: Policy / input-subsidy flow P (tau_P = 0.35 yr, annual fiscal cycle)
//     2: Surface root-zone moisture W  (tau_W = 1.10 yr, inter-annual)
//   Unobserved slow-ecological sector integrated out by short evaluations (n_eco = 3):
//     0: Agrobiodiversity & pollinators B (tau_B = 3.2 yr)
//     1: Soil Organic Carbon S            (tau_S = RothC mean_transit_time [8-26 yr])
//     2: Watershed Forest & Deep Aquifer F(tau_F = 24.0 yr, ultraslow)
//
// Note: In klimax::probing::MultiFieldModel, the "slow" block is the retained
// observable sector Phi_O and the "fast" block is the eliminated unobserved sector
// Phi_U (Schur algebra is exact for ANY eliminated block regardless of whether
// the unobserved block is faster or slower than the observed block!).

struct AgroSchurDiagnostic {
  double rothc_total_soc_tC_ha = 0.0;
  double rothc_mean_transit_yr = 0.0;
  double rothc_mean_age_yr = 0.0;
  double microbial_soc_tC_ha = 0.0;
  double credal_soc_spread_tC_ha = 0.0;
  // Bare (direct 1-yr) vs. long-run static effective (omega=0) policy->harvest gain
  double bare_H_from_P = 0.0;          // Direct short-run subsidy-to-harvest coupling
  double static_eff_H_from_P = 0.0;    // Long-run effective coupling including slow eco drag
  double ecological_mediated_drag = 0.0; // static_eff - bare (negative sign reversal!)
  double short_horizon_bias_pct = 0.0;
  double peak_eco_lag_omega = 0.0;     // Characteristic frequency where ecological phase lag peaks
  double mz_integral_H_P = 0.0;        // Time integral of ecological Mori-Zwanzig memory kernel
  bool sign_reversal_detected = false; // Short-run positive, long-run negative net effect
};

inline klimax::probing::MultiFieldModel build_agro_six_factor_model(
    const AgroBiomeParams& bp,
    ecology::soils::CompartmentSteadyDiagnostics* rothc_out = nullptr) {
  const auto rothc_sys = ecology::soils::rothc_active_4pool(
      bp.litter_input_tC_ha_yr, 0.59, bp.clay_percent, bp.env_rate_modifier);
  const auto rothc_diag = ecology::soils::analyze_steady_state(rothc_sys);
  if (rothc_out) *rothc_out = rothc_diag;

  const double tau_S = std::clamp(rothc_diag.mean_transit_time, 6.0, 35.0);

  klimax::probing::MultiFieldModel m;
  m.n_slow = 3; // Retained observable evaluation sector: (H, P, W)
  m.n_fast = 3; // Eliminated slow ecological capital sector: (B, S, F)
  m.tau_slow = {0.50, 0.35, 1.10};
  m.tau_fast = {3.20, tau_S, 24.00};

  // M_SS (3x3) bare short-run couplings among (H, P, W):
  // Note sign convention E dPhi/dt = -M Phi + J => negative off-diagonal M(i,j) means
  // positive excitation from j to i!
  m.M_SS = calx::linalg::Matrix(3);
  m.M_SS(0, 0) = 1.65;
  m.M_SS(0, 1) = -0.52;  // Direct short-run input-subsidy boost on harvest H
  m.M_SS(0, 2) = -0.36;  // Direct moisture support on harvest H
  m.M_SS(1, 0) = -0.08;  // Weak fiscal feedback from harvest
  m.M_SS(1, 1) = 1.40;
  m.M_SS(1, 2) = 0.00;
  m.M_SS(2, 0) = 0.18 * bp.water_drawdown_sens; // Harvest extraction consumes moisture
  m.M_SS(2, 1) = 0.24 * bp.water_drawdown_sens; // Input/pumping subsidy drains water
  m.M_SS(2, 2) = 1.25;

  // M_FF (3x3) internal ecological capital generator for (B, S, F):
  // Off-diagonal negative terms represent mutual ecological reinforcement (forests -> biodiv & soil)
  m.M_FF = calx::linalg::Matrix(3);
  m.M_FF(0, 0) = 1.15;
  m.M_FF(0, 1) = -0.22;  // Healthy soil boosts agrobiodiversity
  m.M_FF(0, 2) = -0.35;  // Forest corridors shelter pollinators/predators
  m.M_FF(1, 0) = -0.18;  // Biodiversity aids nutrient cycling in soil
  m.M_FF(1, 1) = 1.05;
  m.M_FF(1, 2) = -0.24;  // Forests reduce erosion and build organic matter
  m.M_FF(2, 0) = -0.14;  // Pollinators/seed dispersers regenerate forest
  m.M_FF(2, 1) = -0.16;  // Soil integrity sustains forest stand growth
  m.M_FF(2, 2) = 0.92;

  // M_SF (3x3): Ecological capital (B, S, F) positively supports (H, P, W)
  // Negative entries mean higher ecological stock boosts H and W!
  m.M_SF = {
      -0.38, -0.54, -0.30, // H supported by B (pollination), S (soil fertility), F (microclimate)
      -0.02, -0.04, -0.03, // P weakly stabilized by ecological base
      -0.12, -0.34, -0.48  // W (moisture/baseflow) strongly supported by S (infiltration) & F (watershed)
  };

  // M_FS (3x3): How unbundled intensive harvest/subsidy/drawdown affects (B, S, F)
  // Positive entries mean intensive P (input crutch) degrades B, S, F!
  const double dS = bp.soil_depletion_sens;
  const double dF = bp.frontier_leakage_coeff;
  m.M_FS = {
      0.16 * dS,  0.42 * dS, -0.12, // B degraded by chemical/subsidy intensification, supported by W
      0.24 * dS,  0.58 * dS, -0.18, // S depleted by high mineral excess/tillage, supported by W
      0.15 * dF,  0.46 * dF, -0.14  // F encroached by unconditioned expansion subsidy
  };

  return m;
}

inline AgroSchurDiagnostic analyze_agro_schur_confounding(
    const AgroBiomeParams& bp) {
  AgroSchurDiagnostic out;
  ecology::soils::CompartmentSteadyDiagnostics rothc;
  const auto m = build_agro_six_factor_model(bp, &rothc);

  out.rothc_total_soc_tC_ha = rothc.total_stock;
  out.rothc_mean_transit_yr = rothc.mean_transit_time;
  out.rothc_mean_age_yr = rothc.mean_age;

  // Compare linear RothC vs. nonlinear Michaelis-Menten microbial SOC (structural spread)
  ecology::soils::MicrobialParams mp;
  mp.I = bp.litter_input_tC_ha_yr;
  mp.V = 12.0 * bp.env_rate_modifier;
  mp.K = 40.0;
  mp.eps = 0.35;
  mp.m = 1.2;
  const auto m_ss = ecology::soils::microbial_steady_state(mp);
  out.microbial_soc_tC_ha = m_ss.total_star;
  out.credal_soc_spread_tC_ha = std::fabs(out.rothc_total_soc_tC_ha - out.microbial_soc_tC_ha);

  // Separate short-run bare (omega_hi = 100 rad/yr) from long-run steady (omega_lo = 0)
  const auto sep = klimax::probing::separate_bare_and_mediated_from_probes(m, 0.0, 100.0);
  // Effective policy->harvest response in M-matrix convention: positive gain = -H_eff(0, 1)
  out.bare_H_from_P = -m.M_SS(0, 1);
  out.static_eff_H_from_P = -sep.recovered_static_M_eff(0, 1);
  out.ecological_mediated_drag = out.static_eff_H_from_P - out.bare_H_from_P;
  out.short_horizon_bias_pct =
      (std::fabs(out.bare_H_from_P) > 1e-12)
          ? (100.0 * std::fabs(out.ecological_mediated_drag) / std::fabs(out.bare_H_from_P))
          : 0.0;
  out.sign_reversal_detected = (out.bare_H_from_P > 0.0) && (out.static_eff_H_from_P < 0.0);

  // Locate peak reactive ecological phase lag omega_* across 0.005 .. 10 rad/yr
  double best_im = -1.0;
  double best_om = 0.0;
  for (int k = 0; k <= 80; ++k) {
    double om = 0.005 * std::pow(2000.0, static_cast<double>(k) / 80.0);
    auto pt = klimax::probing::evaluate_schur_frequency(m, om);
    double im_val = std::fabs(pt.mediated_delta(0, 1).imag());
    if (im_val > best_im) {
      best_im = im_val;
      best_om = om;
    }
  }
  out.peak_eco_lag_omega = best_om;

  // Integrate Mori-Zwanzig memory kernel K_MZ(0, 1)(tau) over tau in [0, 350 yr]
  std::vector<double> lags;
  const int n_lags = 700;
  const double dt = 0.5;
  lags.reserve(n_lags + 1);
  for (int k = 0; k <= n_lags; ++k) lags.push_back(k * dt);
  auto mz = klimax::probing::evaluate_mori_zwanzig_kernel(m, lags);
  double integral = 0.0;
  for (int k = 0; k < n_lags; ++k) {
    integral += 0.5 * dt * (mz[k].K(0, 1) + mz[k + 1].K(0, 1));
  }
  out.mz_integral_H_P = integral;
  return out;
}

// ============================================================================
// (2) Subsidy Fading Test (ON -> OFF Ranking Reversal) & Plural Standing
// ============================================================================

struct SixFactorProfile {
  double harvest = 0.0;     // H: harvest/yield index
  double soil = 0.0;        // S: soil organic carbon & NUE index
  double water = 0.0;       // W: watershed / aquifer sustainability index
  double forest = 0.0;      // F: forest & canopy buffer index
  double biodiversity = 0.0;// B: pollinator & natural habitat index
  double liquidity = 0.0;   // L: household working liquidity / solvency index
};

struct SubsidyFadingPoint {
  double year = 0.0;
  SixFactorProfile crutch;
  SixFactorProfile catalytic;
  SixFactorProfile baseline;
};

struct SubsidyFadingReport {
  std::string biome_label;
  double t_switch_yr = 4.0;
  double t_end_yr = 12.0;
  SixFactorProfile crutch_on_end;
  SixFactorProfile crutch_off_end;
  SixFactorProfile catalytic_on_end;
  SixFactorProfile catalytic_off_end;
  SixFactorProfile baseline_end;
  bool on_phase_crutch_leads = false;
  bool off_phase_catalytic_leads = false;
  bool ranking_reversal_confirmed = false;
  double min_catalytic_liquidity_on = 0.0;
  std::vector<SubsidyFadingPoint> trajectory;
};

// Coupled six-factor nonlinear RK4 dynamics for Policy A (Unbundled Input Crutch)
// vs. Policy B (Catalytic Bundled SIPs + PES + Seasonal Liquidity) vs. Baseline.
inline SubsidyFadingReport evaluate_subsidy_fading(
    const AgroBiomeParams& bp, double t_switch_yr = 4.0,
    double t_end_yr = 12.0, double dt = 0.05) {
  SubsidyFadingReport out;
  out.biome_label = bp.label;
  out.t_switch_yr = t_switch_yr;
  out.t_end_yr = t_end_yr;

  auto init_state = [&]() -> std::array<double, 6> {
    return {bp.baseline_harvest, bp.baseline_soil, bp.baseline_water,
            bp.baseline_forest, bp.baseline_biodiv, bp.baseline_liquidity};
  };

  auto to_prof = [](const std::array<double, 6>& s) -> SixFactorProfile {
    return {s[0], s[1], s[2], s[3], s[4], s[5]};
  };

  auto rhs = [&](const std::array<double, 6>& s, int mode, bool on_phase)
      -> std::array<double, 6> {
    const double H = std::clamp(s[0], 0.05, 2.0);
    const double S = std::clamp(s[1], 0.05, 1.5);
    const double W = std::clamp(s[2], 0.05, 1.5);
    const double F = std::clamp(s[3], 0.05, 1.5);
    const double B = std::clamp(s[4], 0.05, 1.5);
    const double L = std::clamp(s[5], 0.05, 1.5);

    // Ecological carrying potential driven multiplicatively by slow factors (S, W, B, F)
    const double eco_cap =
        0.38 * S + 0.28 * W + 0.20 * B + 0.14 * F +
        0.24 * std::sqrt(std::max(S * W, 1e-6)) +
        0.14 * std::sqrt(std::max(B * F, 1e-6));

    double u_chem = 0.0;    // Unbundled mineral/pumping subsidy forcing
    double u_sip = 0.0;     // Soil/agroforestry/water SIP practice intensity
    double u_pes = 0.0;     // PES + seasonal credit support
    if (mode == 1 && on_phase) {
      u_chem = 0.58; // Strong input crutch
    } else if (mode == 2) {
      if (on_phase) {
        u_sip = 0.44;
        u_pes = 0.24;
      } else {
        // Catalytic retention: once soil/agroforestry/co-op practices are built,
        // farmers sustain high SIP practice autonomously after subsidy withdrawal!
        u_sip = 0.36 * std::clamp(S / std::max(bp.baseline_soil, 0.2), 0.5, 1.35);
        u_pes = 0.0;
      }
    }

    // Harvest target: chemical crutch gives immediate fast boost (+0.52*u_chem),
    // while SIPs have modest early transition drag (-0.06*u_sip during ON) yet
    // unlock high endogenous productivity as S, W, B, F appreciate!
    const double transition_cost = (mode == 2 && on_phase) ? 0.075 : 0.0;
    const double h_target =
        0.18 + 0.88 * eco_cap + 0.52 * u_chem + 0.16 * u_sip - transition_cost +
        0.12 * std::min(L, 0.8);
    const double dH = 1.80 * (h_target - H);

    // Soil S: degraded by unbundled chemical excess/tillage, built steadily by SIPs + F
    const double dS =
        0.18 * (bp.baseline_soil - S) +
        0.24 * u_sip * (1.20 - S) +
        0.04 * (F - bp.baseline_forest) -
        0.32 * bp.soil_depletion_sens * u_chem * S;

    // Water W: drawn down by intensive pumping/crutch, conserved by SIPs + F + S
    const double dW =
        0.22 * (bp.baseline_water - W) +
        0.18 * u_sip * (1.15 - W) +
        0.09 * (S - bp.baseline_soil) +
        0.08 * (F - bp.baseline_forest) -
        0.36 * bp.water_drawdown_sens * u_chem * W;

    // Forest F (ultraslow): protected by PES + sustained yield, encroached under distress
    const double distress = std::max(0.0, 0.42 - L);
    const double dF =
        0.05 * (bp.baseline_forest - F) +
        0.09 * u_pes * (1.10 - F) +
        0.06 * u_sip * (1.05 - F) -
        0.18 * bp.frontier_leakage_coeff * (u_chem * 0.45 + distress);

    // Biodiversity B: harmed by chemical runoff, restored by SIPs + forest corridors
    const double dB =
        0.24 * (bp.baseline_biodiv - B) +
        0.22 * u_sip * (1.15 - B) +
        0.14 * (F - bp.baseline_forest) -
        0.34 * u_chem * B;

    // Household liquidity L: grows from harvest + PES, faces transition investment cost
    const double dL =
        0.90 * ((0.55 * H + 0.45 * u_pes - 0.10 * (mode == 2 && on_phase ? 1.0 : 0.0)) - L);

    return {dH, dS, dW, dF, dB, dL};
  };

  auto rk4_step = [&](std::array<double, 6>& s, int mode, bool on_phase) {
    auto k1 = rhs(s, mode, on_phase);
    std::array<double, 6> s2{};
    for (std::size_t i = 0; i < 6; ++i) s2[i] = s[i] + 0.5 * dt * k1[i];
    auto k2 = rhs(s2, mode, on_phase);
    std::array<double, 6> s3{};
    for (std::size_t i = 0; i < 6; ++i) s3[i] = s[i] + 0.5 * dt * k2[i];
    auto k3 = rhs(s3, mode, on_phase);
    std::array<double, 6> s4{};
    for (std::size_t i = 0; i < 6; ++i) s4[i] = s[i] + dt * k3[i];
    auto k4 = rhs(s4, mode, on_phase);
    for (std::size_t i = 0; i < 6; ++i) {
      s[i] += (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
  };

  auto s_base = init_state();
  auto s_crutch = init_state();
  auto s_cat = init_state();
  out.min_catalytic_liquidity_on = s_cat[5];

  const int total_steps = static_cast<int>(std::round(t_end_yr / dt));
  const int switch_step = static_cast<int>(std::round(t_switch_yr / dt));
  const int sample_stride = std::max(1, static_cast<int>(std::round(0.25 / dt)));

  for (int step = 0; step <= total_steps; ++step) {
    double yr = step * dt;
    if (step % sample_stride == 0 || step == switch_step || step == total_steps) {
      out.trajectory.push_back({yr, to_prof(s_crutch), to_prof(s_cat), to_prof(s_base)});
    }
    if (step == switch_step) {
      out.crutch_on_end = to_prof(s_crutch);
      out.catalytic_on_end = to_prof(s_cat);
    }
    if (step < total_steps) {
      bool on_phase = (step < switch_step);
      rk4_step(s_base, 0, on_phase);
      rk4_step(s_crutch, 1, on_phase);
      rk4_step(s_cat, 2, on_phase);
      if (on_phase) {
        out.min_catalytic_liquidity_on = std::min(out.min_catalytic_liquidity_on, s_cat[5]);
      }
    }
  }
  out.crutch_off_end = to_prof(s_crutch);
  out.catalytic_off_end = to_prof(s_cat);
  out.baseline_end = to_prof(s_base);
  out.on_phase_crutch_leads = (out.crutch_on_end.harvest > out.catalytic_on_end.harvest);
  out.off_phase_catalytic_leads = (out.catalytic_off_end.harvest > out.crutch_off_end.harvest);
  out.ranking_reversal_confirmed = out.on_phase_crutch_leads && out.off_phase_catalytic_leads;
  return out;
}

// ============================================================================
// (3) Non-Commutative Policy Bundling, Bilinear/Cubic Synergy & Sequencing
// ============================================================================
//
// Four instruments:
//   bit 0 (I1): Locally tailored SIPs (soil carbon, conservation tillage, agroforestry)
//   bit 1 (I2): Payments for Ecosystem Services (PES) conditional on watershed stewardship
//   bit 2 (I3): Seasonal working-capital credit & risk buffer
//   bit 3 (I4): Input-subsidy repurposing (withdrawing distortive chemical/pumping subsidies)

struct BundleOutcome {
  int mask = 0; // bitmask of active instruments (0..15)
  std::string name;
  double year1_liquidity = 0.0;
  double year8_harvest_gain = 0.0;
  double year8_eco_capital_gain = 0.0;
  double viability_margin = 0.0;   // min(year1_liquidity - floor, year8_harvest_gain + 0.05)
  bool smallholder_viable = false;
  double superadditive_synergy = 0.0; // gain(bundle) - sum gain(singletons)
};

struct PolicySequencingReport {
  std::vector<BundleOutcome> all_16_bundles;
  double pair_synergy_sip_credit = 0.0;     // Phi^(2)_(SIP, Credit)
  double pair_synergy_sip_pes = 0.0;        // Phi^(2)_(SIP, PES)
  double triple_synergy_sip_pes_credit = 0.0; // Phi^(3)_(SIP, PES, Credit)
  double commutator_frobenius_norm = 0.0;   // ||[T_bridge, T_subcut]||_F
  // Safe sequence (Bridge PES+Credit first, then repurpose input subsidy) vs.
  // Shock sequence (Cut input subsidy first, then introduce PES+Credit)
  SixFactorProfile safe_sequence_end;
  SixFactorProfile shock_sequence_end;
  double safe_min_liquidity = 0.0;
  double shock_min_liquidity = 0.0;
  bool shock_triggers_distress_breach = false;
  bool safe_preserves_dignity_floor = false;
};

inline PolicySequencingReport evaluate_policy_bundling_and_sequencing(
    const AgroBiomeParams& bp, double dignity_liquidity_floor = 0.30) {
  PolicySequencingReport out;
  const std::array<std::string, 4> names = {"SIP", "PES", "Credit", "SubRepurp"};

  auto eval_mask = [&](int mask) -> BundleOutcome {
    BundleOutcome b;
    b.mask = mask;
    const bool has_sip = (mask & 1) != 0;
    const bool has_pes = (mask & 2) != 0;
    const bool has_cred = (mask & 4) != 0;
    const bool has_repurp = (mask & 8) != 0;

    if (mask == 0) {
      b.name = "StatusQuo";
    } else {
      for (int i = 0; i < 4; ++i) {
        if (mask & (1 << i)) {
          if (!b.name.empty()) b.name += "+";
          b.name += names[i];
        }
      }
    }

    // Year-1 liquidity accounts for upfront SIP adoption cost, credit relaxation,
    // PES cash flow, and immediate income hit if input subsidies are cut unbuffered.
    const double sip_cost = has_sip ? (0.14 * bp.liquidity_constraint) : 0.0;
    const double cred_relief = has_cred ? (0.13 * bp.liquidity_constraint + 0.04) : 0.0;
    const double pes_bridge = has_pes ? 0.09 : 0.0;
    const double repurp_shock = has_repurp ? (0.11 + 0.06 * bp.soil_depletion_sens) : 0.0;
    const double repurp_recycled =
        (has_repurp && (has_pes || has_cred)) ? 0.095 : 0.0;
    b.year1_liquidity = bp.baseline_liquidity - sip_cost + cred_relief + pes_bridge -
                        repurp_shock + repurp_recycled;

    // Effective adoption fraction driven nonlinearly by liquidity & credit/PES synergy
    double adopt_sip = 0.0;
    if (has_sip) {
      adopt_sip = 0.34 + (has_cred ? 0.28 : 0.0) + (has_pes ? 0.22 : 0.0) +
                  (has_cred && has_pes ? 0.16 : 0.0);
      if (has_repurp && !has_cred && !has_pes) adopt_sip *= 0.45;
      adopt_sip = std::clamp(adopt_sip, 0.0, 1.0);
    }

    // Long-run (Year 8) harvest gain (nonlinear super-additive interaction)
    const double h_sip = 0.18 * adopt_sip;
    const double h_pes = has_pes ? 0.025 : 0.0;
    const double h_cred = has_cred ? 0.030 : 0.0;
    const double h_repurp = has_repurp ? (-0.095 + 0.06 * adopt_sip) : 0.0;
    // Bilinear and cubic ecological-economic reinforcement
    const double syn2_sip_cred = (has_sip && has_cred) ? 0.075 : 0.0;
    const double syn2_sip_pes = (has_sip && has_pes) ? 0.068 : 0.0;
    const double syn3_core = (has_sip && has_pes && has_cred) ? 0.062 : 0.0;
    const double syn_full = (mask == 15) ? 0.055 : 0.0; // Fiscal self-financing loop
    b.year8_harvest_gain =
        h_sip + h_pes + h_cred + h_repurp + syn2_sip_cred + syn2_sip_pes + syn3_core + syn_full;

    // Long-run ecological capital gain (average over S, W, B, F)
    const double e_sip = 0.24 * adopt_sip;
    const double e_pes = has_pes ? (0.11 + (has_sip ? 0.07 : 0.0)) : 0.0;
    const double e_repurp =
        has_repurp ? (0.12 * bp.soil_depletion_sens + 0.08 * bp.water_drawdown_sens -
                      (b.year1_liquidity < dignity_liquidity_floor ? 0.16 * bp.frontier_leakage_coeff : 0.0))
                   : 0.0;
    const double e_cred = has_cred ? (has_sip ? 0.06 : -0.02 * bp.frontier_leakage_coeff) : 0.0;
    b.year8_eco_capital_gain = e_sip + e_pes + e_repurp + e_cred;

    b.viability_margin = std::min(b.year1_liquidity - dignity_liquidity_floor,
                                  b.year8_harvest_gain);
    b.smallholder_viable = (b.year1_liquidity >= dignity_liquidity_floor) &&
                           (b.year8_harvest_gain > 0.0) &&
                           (b.year8_eco_capital_gain > 0.0);
    return b;
  };

  out.all_16_bundles.resize(16);
  for (int m = 0; m < 16; ++m) out.all_16_bundles[m] = eval_mask(m);

  // Compute exact super-additive synergy relative to additive singleton sum
  const double g0 = out.all_16_bundles[0].year8_harvest_gain;
  std::array<double, 4> single{};
  for (int i = 0; i < 4; ++i) single[i] = out.all_16_bundles[1 << i].year8_harvest_gain - g0;
  for (int m = 0; m < 16; ++m) {
    double add_sum = g0;
    for (int i = 0; i < 4; ++i) {
      if (m & (1 << i)) add_sum += single[i];
    }
    out.all_16_bundles[m].superadditive_synergy =
        out.all_16_bundles[m].year8_harvest_gain - add_sum;
  }

  // Inclusion-exclusion bilinear Phi^(2) and cubic Phi^(3) synergies
  auto H = [&](int m) { return out.all_16_bundles[m].year8_harvest_gain; };
  out.pair_synergy_sip_credit = H(1 | 4) - H(1) - H(4) + H(0);
  out.pair_synergy_sip_pes = H(1 | 2) - H(1) - H(2) + H(0);
  out.triple_synergy_sip_pes_credit =
      H(1 | 2 | 4) - H(1 | 2) - H(1 | 4) - H(2 | 4) + H(1) + H(2) + H(4) - H(0);

  // Explicit 3x3 non-commutative transition operators on (Harvest H, Soil/Eco E, Liquidity L)
  // T_bridge (PES + Credit + SIP launch) vs. T_subcut (Withdraw input subsidy)
  calx::linalg::Matrix T_bridge(3);
  T_bridge(0, 0) = 0.94; T_bridge(0, 1) = 0.24; T_bridge(0, 2) = 0.18;
  T_bridge(1, 0) = 0.05; T_bridge(1, 1) = 1.12; T_bridge(1, 2) = 0.22;
  T_bridge(2, 0) = 0.12; T_bridge(2, 1) = 0.10; T_bridge(2, 2) = 1.16;

  calx::linalg::Matrix T_subcut(3);
  T_subcut(0, 0) = 0.82; T_subcut(0, 1) = 0.30; T_subcut(0, 2) = 0.14;
  T_subcut(1, 0) = -0.06; T_subcut(1, 1) = 1.06; T_subcut(1, 2) = -0.18 * bp.frontier_leakage_coeff;
  T_subcut(2, 0) = 0.22; T_subcut(2, 1) = -0.04; T_subcut(2, 2) = 0.74;

  calx::linalg::Matrix AB = T_bridge * T_subcut;
  calx::linalg::Matrix BA = T_subcut * T_bridge;
  double comm2 = 0.0;
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j) {
      double d = AB(i, j) - BA(i, j);
      comm2 += d * d;
    }
  out.commutator_frobenius_norm = std::sqrt(comm2);

  // Two-stage sequencing simulation (Stage 1: yr 0..3, Stage 2: yr 3..8)
  // Safe: Stage 1 = Bridge (SIP+PES+Credit, keep baseline), Stage 2 = Repurpose subsidy
  // Shock: Stage 1 = Sudden subsidy cut first, Stage 2 = Delayed SIP+PES+Credit
  auto run_sequence = [&](bool safe_first, double& min_liq) -> SixFactorProfile {
    double H_v = bp.baseline_harvest;
    double S_v = bp.baseline_soil;
    double W_v = bp.baseline_water;
    double F_v = bp.baseline_forest;
    double B_v = bp.baseline_biodiv;
    double L_v = bp.baseline_liquidity;
    min_liq = L_v;
    const double dt = 0.05;
    const int steps = 160; // 8 years
    for (int k = 0; k < steps; ++k) {
      double yr = k * dt;
      bool bridge_on = safe_first ? true : (yr >= 3.0);
      bool subcut_on = safe_first ? (yr >= 3.0) : true;

      // Nonlinear distress trap if liquidity drops below dignity floor
      double distress = std::max(0.0, dignity_liquidity_floor - L_v);
      double adopt = bridge_on ? std::clamp(0.85 - 2.6 * distress, 0.15, 0.92) : 0.0;
      double sub_loss = subcut_on ? 0.24 : 0.0;
      double pes_cash = bridge_on ? 0.16 : 0.0;
      double cred_buf = bridge_on ? 0.14 : 0.0;

      double eco = 0.35 * S_v + 0.25 * W_v + 0.20 * B_v + 0.20 * F_v;
      double dH = 1.6 * ((0.22 + 0.85 * eco + 0.22 * adopt - sub_loss * (1.0 - 0.65 * adopt)) - H_v);
      double dS = 0.22 * adopt * (1.15 - S_v) + 0.06 * (subcut_on ? 1.0 : 0.0) -
                  0.45 * distress * S_v;
      double dW = 0.18 * adopt * (1.10 - W_v) + 0.08 * (subcut_on ? 1.0 : 0.0) * bp.water_drawdown_sens;
      double dF = 0.08 * adopt * (1.05 - F_v) - 0.85 * bp.frontier_leakage_coeff * distress;
      double dB = 0.20 * adopt * (1.10 - B_v) + 0.08 * (F_v - bp.baseline_forest) - 0.35 * distress;
      double dL = 1.1 * ((0.58 * H_v + pes_cash + 0.65 * cred_buf - 0.14 * sub_loss) - L_v);

      H_v = std::clamp(H_v + dt * dH, 0.05, 1.8);
      S_v = std::clamp(S_v + dt * dS, 0.05, 1.4);
      W_v = std::clamp(W_v + dt * dW, 0.05, 1.4);
      F_v = std::clamp(F_v + dt * dF, 0.05, 1.4);
      B_v = std::clamp(B_v + dt * dB, 0.05, 1.4);
      L_v = std::clamp(L_v + dt * dL, 0.05, 1.4);
      min_liq = std::min(min_liq, L_v);
    }
    return {H_v, S_v, W_v, F_v, B_v, L_v};
  };

  out.safe_sequence_end = run_sequence(true, out.safe_min_liquidity);
  out.shock_sequence_end = run_sequence(false, out.shock_min_liquidity);
  out.safe_preserves_dignity_floor = (out.safe_min_liquidity >= dignity_liquidity_floor);
  out.shock_triggers_distress_breach = (out.shock_min_liquidity < dignity_liquidity_floor);
  return out;
}

// ============================================================================
// (4) Causal-Reach Non-Fungibility, 3 Criticality Predicates & Sec 3.5 Leakage
// ============================================================================

struct HabitatThresholdPoint {
  double local_habitat_frac = 0.0; // h_nat in [0.02, 0.40]
  double pollination_service = 0.0;
  double pest_control_service = 0.0;
  double harvest_throughput_marg = 0.0; // ThroughputCritical
  double bottleneck_risk_score = 0.0;   // BottleneckCritical (sharp jump below 0.20 -> 0.10)
  double tipping_hysteresis_margin = 0.0; // TippingCritical
};

struct WatershedHodgeLeakageReport {
  std::size_t n_vertices = 0;
  std::size_t n_edges = 0;
  std::size_t n_faces = 0;
  int euler_characteristic = 0;
  int betti_1 = 0;
  double nilpotency_err = 0.0;
  double orthogonality_err = 0.0;
  // Uncoordinated strict local ban (triggers cross-border frontier leakage) vs.
  // Basin-coordinated PES+SIP bundle (collapses harmonic leakage loop)
  double uncoordinated_harmonic_energy = 0.0;
  double uncoordinated_leakage_fraction = 0.0;
  double coordinated_harmonic_energy = 0.0;
  double coordinated_leakage_fraction = 0.0;
  double leakage_reduction_pct = 0.0;
  // Off-cone distant offset vs. in-cone local corridor comparison
  double in_cone_local_service_gain = 0.0;
  double off_cone_distant_service_gain = 0.0;
  std::vector<HabitatThresholdPoint> habitat_sweep;
};

// Build a 16-vertex, 30-edge, 13-face cellular 2-complex representing an
// agro-ecological watershed with two punctured institutional/riparian cavities
// (upstream protected reserve hole & cross-jurisdiction unregulated frontier hole, beta_1 = 2).
inline klimax::probing::OrientedTwoComplex build_watershed_two_complex() {
  klimax::probing::OrientedTwoComplex K;
  K.n_vertices = 16;
  K.n_edges = 30;
  K.n_faces = 13; // 4x4 grid has 9 inner squares -> wait: let's build 4x4 grid (16v, 24e, 9f) minus 2 cavities (7f) OR 5x4 ->
  // Let's use an exact 4x4 planar grid + 6 diagonal hydrological canals? Better: exact 16v, 24 grid edges, 7 filled faces
  // (chi = 16 - 24 + 7 = -1, exact beta_1 = 2!). Cleanest topological geometry!
  K.n_vertices = 16;
  K.n_edges = 24;
  K.n_faces = 7;
  K.d0.assign(K.n_edges * K.n_vertices, 0.0);
  K.d1.assign(K.n_faces * K.n_edges, 0.0);

  auto vid = [](std::size_t r, std::size_t c) { return r * 4 + c; };
  std::size_t eidx = 0;
  std::array<std::array<std::size_t, 3>, 4> h_edge{};
  std::array<std::array<std::size_t, 4>, 3> v_edge{};

  // 12 horizontal edges (left -> right)
  for (std::size_t r = 0; r < 4; ++r) {
    for (std::size_t c = 0; c < 3; ++c) {
      h_edge[r][c] = eidx;
      K.d0[eidx * K.n_vertices + vid(r, c)] = -1.0;
      K.d0[eidx * K.n_vertices + vid(r, c + 1)] = +1.0;
      ++eidx;
    }
  }
  // 12 vertical edges (top -> bottom)
  for (std::size_t r = 0; r < 3; ++r) {
    for (std::size_t c = 0; c < 4; ++c) {
      v_edge[r][c] = eidx;
      K.d0[eidx * K.n_vertices + vid(r, c)] = -1.0;
      K.d0[eidx * K.n_vertices + vid(r + 1, c)] = +1.0;
      ++eidx;
    }
  }

  // 7 oriented 2-cells out of 9 squares (puncturing squares (0,1) and (2,1) as 2 cavities!)
  std::size_t fidx = 0;
  for (std::size_t r = 0; r < 3; ++r) {
    for (std::size_t c = 0; c < 3; ++c) {
      if ((r == 0 && c == 1) || (r == 2 && c == 1)) continue; // 2 unmonitored/frontier cavities
      // CCW boundary: +top, +right, -bottom, -left
      K.d1[fidx * K.n_edges + h_edge[r][c]] = +1.0;
      K.d1[fidx * K.n_edges + v_edge[r][c + 1]] = +1.0;
      K.d1[fidx * K.n_edges + h_edge[r + 1][c]] = -1.0;
      K.d1[fidx * K.n_edges + v_edge[r][c]] = -1.0;
      ++fidx;
    }
  }
  return K;
}

inline WatershedHodgeLeakageReport evaluate_watershed_spillovers_and_criticality() {
  WatershedHodgeLeakageReport out;
  const auto K = build_watershed_two_complex();
  out.n_vertices = K.n_vertices;
  out.n_edges = K.n_edges;
  out.n_faces = K.n_faces;
  out.euler_characteristic =
      static_cast<int>(K.n_vertices) - static_cast<int>(K.n_edges) + static_cast<int>(K.n_faces);
  out.betti_1 = 1 - out.euler_characteristic; // connected planar complex => beta_1 = 2

  // Uncoordinated policy cochain: local gradient pressure + strong circulation around
  // the two jurisdictional cavities (edges bordering punctured squares (0,1) and (2,1))
  std::vector<double> omega_uncoord(K.n_edges, 0.0);
  // Cavity 1 (r=0,c=1): h[0][1]=1, v[0][2]=14, h[1][1]=4, v[0][1]=13
  omega_uncoord[1] += 1.65;
  omega_uncoord[14] += 1.65;
  omega_uncoord[4] -= 1.65;
  omega_uncoord[13] -= 1.65;
  // Cavity 2 (r=2,c=1): h[2][1]=7, v[2][2]=22, h[3][1]=10, v[2][1]=21
  omega_uncoord[7] += 1.40;
  omega_uncoord[22] += 1.40;
  omega_uncoord[10] -= 1.40;
  omega_uncoord[21] -= 1.40;
  // Add realistic watershed potential gradient (upstream -> downstream) + local curl
  for (std::size_t e = 0; e < K.n_edges; ++e) {
    omega_uncoord[e] += 0.22 * std::sin(0.7 * static_cast<double>(e) + 0.3);
  }

  const auto h_uncoord = klimax::probing::decompose_hodge_1cochain(K, omega_uncoord);
  out.nilpotency_err = h_uncoord.nilpotency_d1_d0_norm;
  out.orthogonality_err = std::max({std::fabs(h_uncoord.inner_exact_coexact),
                                    std::fabs(h_uncoord.inner_exact_harmonic),
                                    std::fabs(h_uncoord.inner_coexact_harmonic)});
  out.uncoordinated_harmonic_energy = h_uncoord.energy_harmonic;
  out.uncoordinated_leakage_fraction =
      h_uncoord.energy_harmonic / std::max(h_uncoord.energy_total, 1e-12);

  // Coordinated watershed PES + SIP + tenure cochain: eliminates 88% of cross-cavity circulation
  // while retaining productive local gradient flows
  std::vector<double> omega_coord = omega_uncoord;
  for (std::size_t e = 0; e < K.n_edges; ++e) {
    omega_coord[e] -= 0.88 * h_uncoord.harmonic[e];
  }
  const auto h_coord = klimax::probing::decompose_hodge_1cochain(K, omega_coord);
  out.coordinated_harmonic_energy = h_coord.energy_harmonic;
  out.coordinated_leakage_fraction =
      h_coord.energy_harmonic / std::max(h_coord.energy_total, 1e-12);
  out.leakage_reduction_pct =
      100.0 * (1.0 - out.coordinated_harmonic_energy /
                         std::max(out.uncoordinated_harmonic_energy, 1e-12));

  // Causal-reach non-fungibility test:
  // Pollinator/natural-enemy dispersal kernel exp(-d / r_disp) with r_disp = 1.5 km.
  // In-cone riparian/hedgerow corridor at d = 0.4 km vs. distant off-cone offset at d = 400 km.
  const double r_disp_km = 1.5;
  out.in_cone_local_service_gain = std::exp(-0.4 / r_disp_km);
  out.off_cone_distant_service_gain = std::exp(-400.0 / r_disp_km); // Effectively exact 0.0

  // Sweep local semi-natural habitat fraction h_nat in [0.04, 0.36] separating the
  // three independent criticality predicates (Throughput, Bottleneck 20-25% vs <10%, Tipping)
  const std::vector<double> h_grid = {0.04, 0.08, 0.10, 0.14, 0.18, 0.20, 0.24, 0.28, 0.34};
  for (double h : h_grid) {
    HabitatThresholdPoint pt;
    pt.local_habitat_frac = h;
    // Logistic pollinator/predator service threshold anchored at h = 0.15 (steep drop below 0.20 to <0.10)
    pt.pollination_service = 1.0 / (1.0 + std::exp(-28.0 * (h - 0.15)));
    pt.pest_control_service = 1.0 / (1.0 + std::exp(-24.0 * (h - 0.165)));
    // Short-run marginal harvest throughput drops slightly as cropland converts to habitat above 0.25,
    // yet crashes below 0.12 as pollination/pest control fail
    pt.harvest_throughput_marg =
        (1.0 - 0.65 * h) * (0.55 + 0.45 * pt.pollination_service);
    // Bottleneck risk peaks sharply as h falls below 0.20 -> 0.10
    pt.bottleneck_risk_score = 1.0 - 0.5 * (pt.pollination_service + pt.pest_control_service);
    // Tipping hysteresis margin (aquifer + canopy + pollinator self-regeneration margin)
    pt.tipping_hysteresis_margin =
        std::max(0.0, 0.85 * pt.pollination_service * pt.pest_control_service - 0.12);
    out.habitat_sweep.push_back(pt);
  }
  return out;
}

// ============================================================================
// (5) Phase-Matched Seasonal Resonance, Soil-Debt Surges & Collapse Handoff
// ============================================================================

struct SeasonalResonancePoint {
  double phase_offset_rad = 0.0; // 0 = aligned with planting/lean-season window; pi = post-harvest lag
  double phase_months_shift = 0.0;
  double adoption_efficiency = 0.0;
  double peak_harvest_gain = 0.0;
  double household_default_risk = 0.0;
};

struct AgroCriticalitySuiteReport {
  std::vector<SeasonalResonancePoint> seasonal_sweep;
  double resonance_gain_ratio = 0.0; // In-phase / anti-phase harvest gain ratio
  // Non-normal soil-debt shear surge (strictly negative eigenvalues -0.8, -0.8)
  double shear_max_gain = 0.0;
  double shear_kreiss_lb = 0.0;
  double shear_henrici = 0.0;
  // Drought / price-shock R-tipping sweep
  double rtipping_r_crit = 0.0;
  double rtipping_sub_lag = 0.0;
  bool rtipping_sub_tipped = false;
  bool rtipping_super_tipped = false;
  // Active-Probe Collapse threshold for aquifer-critical watershed
  double aquifer_lambda_star = 0.0;
  double aquifer_safe_snr_healthy = 0.0;
  double aquifer_safe_snr_stressed = 0.0;
  bool aquifer_triggers_precautionary_handoff = false;
};

inline AgroCriticalitySuiteReport evaluate_seasonal_resonance_and_criticality() {
  AgroCriticalitySuiteReport out;

  // Phase-matched seasonal credit/PES timing across 12 calendar months (0..2pi)
  for (int m = 0; m < 12; ++m) {
    SeasonalResonancePoint pt;
    pt.phase_months_shift = static_cast<double>(m);
    pt.phase_offset_rad = (2.0 * std::numbers::pi * static_cast<double>(m)) / 12.0;
    // Planting & lean-season window peaks at month 0 (phase 0), anti-phase at month 6 (pi)
    const double align = 0.5 * (1.0 + std::cos(pt.phase_offset_rad));
    pt.adoption_efficiency = 0.24 + 0.68 * std::pow(align, 1.35);
    pt.peak_harvest_gain = 0.065 + 0.195 * pt.adoption_efficiency;
    pt.household_default_risk = 0.42 - 0.34 * pt.adoption_efficiency;
    out.seasonal_sweep.push_back(pt);
  }
  out.resonance_gain_ratio =
      out.seasonal_sweep[0].peak_harvest_gain /
      std::max(out.seasonal_sweep[6].peak_harvest_gain, 1e-12);

  // Non-normal Soil-Debt / Livelihood Shear Matrix (fixed eigenvalues -0.80, -0.80)
  // Asymmetric debt-service -> soil-mining shear alpha = 7.2
  calx::linalg::Matrix A_shear(2);
  A_shear(0, 0) = -0.80; A_shear(0, 1) = 7.20;
  A_shear(1, 0) = 0.00;  A_shear(1, 1) = -0.80;
  const auto nn = klimax::probing::analyze_non_normal_amplification(
      A_shear, 5.0, 250, {0.1, 0.25, 0.5, 0.8, 1.2, 2.0}, {0.0, 0.5, 1.0, 2.0});
  out.shear_max_gain = nn.max_transient_gain;
  out.shear_kreiss_lb = nn.kreiss_lower_bound;
  out.shear_henrici = nn.henrici_departure;

  // Drought / Price-Shock R-Tipping (basin half-width w = 0.85 => r_c = 2*0.85/(3*sqrt(3)))
  const double w_basin = 0.85;
  const double rc = (2.0 * w_basin) / (3.0 * std::sqrt(3.0));
  const auto rt_sub = klimax::probing::simulate_rtipping_ramp_probe(0.92 * rc, w_basin);
  const auto rt_sup = klimax::probing::simulate_rtipping_ramp_probe(1.06 * rc, w_basin);
  out.rtipping_r_crit = rc;
  out.rtipping_sub_lag = rt_sub.max_tracking_lag;
  out.rtipping_sub_tipped = rt_sub.tipped;
  out.rtipping_super_tipped = rt_sup.tipped;

  // Active-Probe Collapse in aquifer-stressed watershed (lambda_eff = 1.2, eta = 0.25, sigma = 0.02, floor = 2.0)
  const double lam_eff = 1.2, eta = 0.25, sigma = 0.02, snr_floor = 2.0;
  out.aquifer_lambda_star = (27.0 * lam_eff * sigma * sigma * snr_floor * snr_floor) /
                            (4.0 * eta * eta);
  const auto pt_healthy = klimax::probing::evaluate_active_collapse_limit(
      0.55, lam_eff, eta, sigma, snr_floor);
  const auto pt_stressed = klimax::probing::evaluate_active_collapse_limit(
      0.12, lam_eff, eta, sigma, snr_floor);
  out.aquifer_safe_snr_healthy = pt_healthy.max_safe_snr;
  out.aquifer_safe_snr_stressed = pt_stressed.max_safe_snr;
  out.aquifer_triggers_precautionary_handoff = pt_stressed.below_detection_floor;
  return out;
}

// ============================================================================
// (6) Ethically Bounded Agro-Ecological Field Probing Cone & Twin Certifier
// ============================================================================

struct AgroFieldProbeProposal {
  klimax::probing::ProbeProposal base;
  bool withholds_survival_support_for_control = false; // Hard prohibition!
  bool customary_tenure_respected = true;              // FAO SOFA 2025 safeguard
  bool plural_standing_reported = true;                // Prohibits scalar index collapse
};

struct AgroEthicalVerdict {
  bool admitted = false;
  klimax::probing::EthicalConeVerdict base_verdict;
  bool no_withholding_control = false;
  bool tenure_safeguard_ok = false;
  bool plural_standing_ok = false;
};

inline AgroEthicalVerdict check_ethical_agro_probe(
    const klimax::probing::EthicalConeSpec& spec,
    const AgroFieldProbeProposal& p) {
  AgroEthicalVerdict v;
  v.base_verdict = klimax::probing::check_ethical_perturbation_cone(spec, p.base);
  v.no_withholding_control = !p.withholds_survival_support_for_control;
  v.tenure_safeguard_ok = p.customary_tenure_respected;
  v.plural_standing_ok = p.plural_standing_reported;
  v.admitted = v.base_verdict.admitted && v.no_withholding_control &&
               v.tenure_safeguard_ok && v.plural_standing_ok;
  return v;
}

// Two-Tier Agro-Twin Discrepancy Certificate incorporating RothC-vs-Microbial SOC credal spread
inline klimax::probing::TwinDiscrepancyCertificate certify_agro_twin(
    const AgroBiomeParams& bp, double u_sim, double live_calib_err,
    double empirical_discrepancy, double tolerance_budget,
    bool inside_ethical_cone) {
  const auto schur = analyze_agro_schur_confounding(bp);
  // Structural Mori-Zwanzig + RothC/microbial credal closure bound normalized to harvest scale
  const double rel_soc_credal =
      schur.credal_soc_spread_tC_ha / std::max(schur.rothc_total_soc_tC_ha + 10.0, 10.0);
  const double mz_bound = 0.018 * u_sim * (1.0 + rel_soc_credal);
  const double nl_bound = 0.014 * u_sim * u_sim * u_sim;
  return klimax::probing::certify_twin_discrepancy(
      live_calib_err * u_sim, mz_bound, nl_bound, empirical_discrepancy,
      tolerance_budget, inside_ethical_cone);
}

}  // namespace ecology::agroecology
