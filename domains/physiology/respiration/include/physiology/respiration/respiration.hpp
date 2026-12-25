// Physiology — Respiration & Gas Exchange: exact alveolar gas equation, cooperative O2-hemoglobin dissociation
// (Hill and 4-site Adair-Klotz models) with Bohr pH/temperature shift, blood O2 content & Fick oxygen delivery,
// and Henderson-Hasselbalch acid-base equilibrium.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>

namespace physiology::respiration {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("physiology::respiration: ") + what);
}
}  // namespace detail

// ---- 1. Exact Alveolar Gas Equation -----------------------------------------------------------------------------------------
// P_AO2 = F_iO2 * (P_atm - P_H2O) - (P_aCO2 / R_q) * (1 - F_iO2 * (1 - R_q))  (all pressures in mmHg).

inline double alveolar_po2_mmHg(double fi_o2 = 0.2095, double p_atm_mmHg = 760.0,
                                double p_aco2_mmHg = 40.0, double resp_quotient = 0.8,
                                double p_h2o_mmHg = 47.0) {
  detail::require(fi_o2 >= 0.0 && fi_o2 <= 1.0 && p_atm_mmHg > p_h2o_mmHg && p_aco2_mmHg >= 0.0 && resp_quotient > 0.0,
                  "invalid alveolar gas equation inputs");
  const double pi_o2 = fi_o2 * (p_atm_mmHg - p_h2o_mmHg);
  return std::max(0.0, pi_o2 - (p_aco2_mmHg / resp_quotient) * (1.0 - fi_o2 * (1.0 - resp_quotient)));
}

// ---- 2. Bohr-Shifted P50 & Cooperative Hemoglobin-O2 Binding (Hill & 4-Site Adair-Klotz) ------------------------------------

// Physiological Bohr shift of half-saturation tension P50 (mmHg): acidosis (low pH) and fever (high T) shift curve RIGHT,
// raising P50 to unload oxygen more readily in active tissues.
inline double bohr_p50_mmHg(double pH = 7.40, double temp_C = 37.0, double p50_ref = 26.8) {
  detail::require(pH > 6.0 && pH < 8.5 && temp_C > 10.0 && temp_C < 50.0 && p50_ref > 0.0, "invalid Bohr parameters");
  const double log10_shift = -0.48 * (pH - 7.40) + 0.024 * (temp_C - 37.0);
  return p50_ref * std::pow(10.0, log10_shift);
}

// Hill cooperative saturation S_O2 in [0, 1] (physiological human hemoglobin Hill n ~ 2.7).
inline double hemoglobin_saturation_hill(double po2_mmHg, double pH = 7.40, double temp_C = 37.0,
                                         double hill_n = 2.7, double p50_ref = 26.8) {
  detail::require(po2_mmHg >= 0.0 && hill_n > 0.0, "PO2 must be nonnegative and Hill n positive");
  if (po2_mmHg == 0.0) return 0.0;
  const double p50 = bohr_p50_mmHg(pH, temp_C, p50_ref);
  const double pn = std::pow(po2_mmHg, hill_n);
  const double kn = std::pow(p50, hill_n);
  return pn / (pn + kn);
}

// Exact 4-site Adair-Klotz sequential tetramer binding model (Adair 1925; Winslow et al. 1977 human adult HbA constants):
// S(P) = (a1*P + 2*a2*P^2 + 3*a3*P^3 + 4*a4*P^4) / (4 * (1 + a1*P + a2*P^2 + a3*P^3 + a4*P^4))
inline double hemoglobin_saturation_adair(double po2_mmHg,
                                          const std::array<double, 4>& a = {0.0152, 2.5e-4, 2.0e-6, 1.95e-6}) {
  detail::require(po2_mmHg >= 0.0, "PO2 must be nonnegative");
  const double p1 = po2_mmHg;
  const double p2 = p1 * p1;
  const double p3 = p2 * p1;
  const double p4 = p2 * p2;
  const double num = a[0] * p1 + 2.0 * a[1] * p2 + 3.0 * a[2] * p3 + 4.0 * a[3] * p4;
  const double den = 4.0 * (1.0 + a[0] * p1 + a[1] * p2 + a[2] * p3 + a[3] * p4);
  return std::clamp(num / den, 0.0, 1.0);
}

// Total blood O2 content (mL O2 / dL blood): bound to hemoglobin (Hufner factor 1.34 mL/g) + dissolved (0.0031 * PO2).
inline double blood_o2_content_mL_dL(double po2_mmHg, double hb_g_dL = 15.0, double pH = 7.40, double temp_C = 37.0) {
  detail::require(hb_g_dL >= 0.0 && po2_mmHg >= 0.0, "Hb and PO2 must be nonnegative");
  const double sat = hemoglobin_saturation_hill(po2_mmHg, pH, temp_C);
  return 1.34 * hb_g_dL * sat + 0.0031 * po2_mmHg;
}

// Systemic Fick oxygen delivery DO2 and consumption VO2 (mL O2 / min) for cardiac output CO (L/min).
struct FickOxygenBudget {
  double ca_o2_mL_dL = 0.0;
  double cv_o2_mL_dL = 0.0;
  double do2_mL_min = 0.0;
  double vo2_mL_min = 0.0;
  double extraction_ratio = 0.0;
};

inline FickOxygenBudget fick_oxygen_budget(double cardiac_output_L_min = 5.0, double pa_o2_mmHg = 95.0,
                                           double pv_o2_mmHg = 40.0, double hb_g_dL = 15.0,
                                           double ph_art = 7.40, double ph_ven = 7.36) {
  detail::require(cardiac_output_L_min > 0.0, "cardiac output must be positive");
  FickOxygenBudget out;
  out.ca_o2_mL_dL = blood_o2_content_mL_dL(pa_o2_mmHg, hb_g_dL, ph_art);
  out.cv_o2_mL_dL = blood_o2_content_mL_dL(pv_o2_mmHg, hb_g_dL, ph_ven);
  // 1 L/min = 10 dL/min
  out.do2_mL_min = 10.0 * cardiac_output_L_min * out.ca_o2_mL_dL;
  out.vo2_mL_min = std::max(0.0, 10.0 * cardiac_output_L_min * (out.ca_o2_mL_dL - out.cv_o2_mL_dL));
  out.extraction_ratio = out.do2_mL_min > 0.0 ? out.vo2_mL_min / out.do2_mL_min : 0.0;
  return out;
}

// ---- 3. Henderson-Hasselbalch Acid-Base Equilibrium -------------------------------------------------------------------------

inline double henderson_hasselbalch_pH(double hco3_mEq_L = 24.0, double paco2_mmHg = 40.0) {
  detail::require(hco3_mEq_L > 0.0 && paco2_mmHg > 0.0, "HCO3 and PaCO2 must be positive");
  return 6.1 + std::log10(hco3_mEq_L / (0.0307 * paco2_mmHg));
}

}  // namespace physiology::respiration
