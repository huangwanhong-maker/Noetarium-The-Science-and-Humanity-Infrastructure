// Quantitative tissue histology & stereology:
//   - Delesse-Weibel unbiased stereological estimators (volume density V_V = P_P, surface density
//     S_V = 2 I_L, mean surface-to-volume ratio, and morphometric harmonic barrier thickness)
//   - Krogh (1919) tissue cylinder exact radial oxygen diffusion profile P(r) and anoxic radius
//   - Weibel (1970) pulmonary morphometric diffusing capacity D_L = K * S_A / tau_hb
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact integral geometry & radial Poisson diffusion solutions): Delesse principle
//     V_V = P_P, Buffon-Weibel surface density S_V = 2 I_L, Krogh exact steady-state radial solution
//     of (D alpha / r) d/dr (r dP/dr) = M_0 with zero-flux outer boundary dP/dr|_{R_t} = 0.
//   - Grade B (physiological tissue constants): skeletal muscle O2 diffusivity-solubility product
//     K_O2 = D * alpha ~ 3.0e-10 mL O2 / (cm s mmHg) and Weibel alveolar barrier morphometry.

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace anatomy::histology {

inline constexpr double kPi = 3.14159265358979323846;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("anatomy::histology: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. Delesse-Weibel Unbiased Tissue Stereology
// ============================================================================================

struct StereologyEstimate {
  double volume_fraction_VV  = 0.0;  // V_V = P_hit / P_total in [0, 1]
  double complement_VV       = 0.0;  // 1 - V_V
  double surface_density_SV  = 0.0;  // S_V = 2 * I_intercepts / L_test [1/m]
  double mean_chord_length_m = 0.0;  // L_bar = 4 * V_V / S_V (exact Cauchy-Crofton mean intercept)
};

// Computes unbiased volume fraction V_V = P_P, surface density S_V = 2 I_L (Buffon-Weibel),
// and exact mean intercept chord length L_bar = 4 V_V / S_V from random test-grid counts.
inline StereologyEstimate delesse_weibel_stereology(double points_hit, double points_total,
                                                    double line_intercepts, double total_test_length_m) {
  detail::require(points_total > 0.0 && points_hit >= 0.0 && points_hit <= points_total &&
                  line_intercepts >= 0.0 && total_test_length_m > 0.0,
                  "valid stereological counts and positive test grid required");
  const double vv = points_hit / points_total;
  const double sv = 2.0 * line_intercepts / total_test_length_m;
  const double lbar = (sv > 0.0) ? (4.0 * vv / sv) : 0.0;
  return {vv, 1.0 - vv, sv, lbar};
}

// ============================================================================================
// 2. Krogh (1919) Tissue Cylinder Exact Radial Oxygen Diffusion
// ============================================================================================

struct KroghCylinderParams {
  double capillary_radius_um   = 3.0;     // r_c [um]
  double tissue_radius_um      = 30.0;    // R_t [um] (half inter-capillary spacing)
  double capillary_po2_mmHg    = 40.0;    // P_c at capillary wall r = r_c [mmHg]
  double metabolic_rate_M0     = 5.0e-4;  // O2 consumption M_0 [mL O2 / (mL tissue * s)]
  double krogh_diffusivity_K   = 3.0e-10; // D * alpha [mL O2 / (cm * s * mmHg)]
};

// Exact steady-state Krogh-Erlang tissue partial pressure P(r) [mmHg] at radius r in [r_c, R_t]:
//   P(r) = P_c + [ M_0 / (4 K) ] * [ (r^2 - r_c^2) - 2 R_t^2 ln(r / r_c) ].
// Satisfies P(r_c) = P_c, dP/dr|_{R_t} = 0 (exact zero flux at cylinder perimeter), and
// (K / r) d/dr (r dP/dr) = M_0 identically! (Convert um -> cm via 1e-4.)
inline double krogh_po2_mmHg(double radius_um, const KroghCylinderParams& p) {
  detail::require(p.capillary_radius_um > 0.0 && p.tissue_radius_um > p.capillary_radius_um &&
                  radius_um >= p.capillary_radius_um && radius_um <= p.tissue_radius_um &&
                  p.krogh_diffusivity_K > 0.0 && p.metabolic_rate_M0 >= 0.0,
                  "valid Krogh cylinder geometry and diffusion parameters required");
  const double r_cm  = radius_um * 1.0e-4;
  const double rc_cm = p.capillary_radius_um * 1.0e-4;
  const double Rt_cm = p.tissue_radius_um * 1.0e-4;
  const double pref = p.metabolic_rate_M0 / (4.0 * p.krogh_diffusivity_K);
  return p.capillary_po2_mmHg +
         pref * ((r_cm * r_cm - rc_cm * rc_cm) - 2.0 * Rt_cm * Rt_cm * std::log(r_cm / rc_cm));
}

// Radial gradient dP/dr [mmHg / um] = (M_0 / (2 K)) * (r - R_t^2 / r) * 1e-8 (vanishes identically at r = R_t).
inline double krogh_radial_gradient_mmHg_um(double radius_um, const KroghCylinderParams& p) {
  detail::require(radius_um >= p.capillary_radius_um && radius_um <= p.tissue_radius_um &&
                  p.krogh_diffusivity_K > 0.0, "valid radius and diffusivity required");
  const double r_cm = radius_um * 1.0e-4;
  const double Rt_cm = p.tissue_radius_um * 1.0e-4;
  const double dP_dcm = (p.metabolic_rate_M0 / (2.0 * p.krogh_diffusivity_K)) * (r_cm - (Rt_cm * Rt_cm) / r_cm);
  return dP_dcm * 1.0e-4;
}

// ============================================================================================
// 3. Weibel (1970) Morphometric Pulmonary Diffusing Capacity
// ============================================================================================

// Tissue barrier diffusing capacity D_t = K_tissue * S_alveolar / tau_harmonic [mL O2 / (min * mmHg)].
// For human lung: S_A ~ 130 m^2 = 1.3e6 cm^2, harmonic barrier thickness tau_hb ~ 0.6 um = 6e-5 cm,
// K_tissue ~ 3.3e-8 cm^2 / (min * mmHg) => D_t ~ 715 mL / (min * mmHg) (membrane capacity).
inline double weibel_barrier_diffusing_capacity(double alveolar_area_m2,
                                                double harmonic_thickness_um,
                                                double krogh_tissue_K_cm2_min_mmHg = 3.3e-8) {
  detail::require(alveolar_area_m2 > 0.0 && harmonic_thickness_um > 0.0 && krogh_tissue_K_cm2_min_mmHg > 0.0,
                  "positive morphometric parameters required");
  const double S_cm2 = alveolar_area_m2 * 1.0e4;
  const double tau_cm = harmonic_thickness_um * 1.0e-4;
  return krogh_tissue_K_cm2_min_mmHg * S_cm2 / tau_cm;
}

}  // namespace anatomy::histology
