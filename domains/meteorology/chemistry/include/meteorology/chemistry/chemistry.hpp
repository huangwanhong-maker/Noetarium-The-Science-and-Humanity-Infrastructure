// Atmospheric photochemistry and trace-gas lifetimes:
//   - Chapman (1930) stratospheric ozone exact steady-state [O3]* and [O]*/[O3]* ratio
//   - Leighton (1961) tropospheric NOx-O3 photostationary state (exact NOx & Ox conservation)
//   - Arrhenius temperature-dependent kinetics & tropospheric CH4-OH e-folding lifetime / burden
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact chemical-kinetics steady states & conservation laws): Chapman square-root law,
//     Leighton quadratic equilibrium conserving NOx = [NO] + [NO2] and Ox = [O3] + [NO2] with
//     Leighton ratio Phi == 1 identically, and exact first-order exponential relaxation.
//   - Grade B (JPL/IUPAC kinetic constants): CH4 + OH Arrhenius A = 2.45e-12 cm^3 molec^-1 s^-1,
//     E_a / R = 1775 K (Burkholder et al., JPL Evaluation 19).

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace meteorology::chemistry {

inline constexpr double kGasConstantR = 8.31446261815324;  // J/(mol K)
inline constexpr double kSecPerYear   = 365.25 * 86400.0;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("meteorology::chemistry: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. Chapman (1930) Stratospheric Ozone Cycle Steady State
// ============================================================================================
//   (1) O2 + hv -> 2 O       (rate J2)
//   (2) O + O2 + M -> O3 + M (rate k2)
//   (3) O3 + hv -> O2 + O    (rate J3)
//   (4) O + O3 -> 2 O2       (rate k3)

struct ChapmanParams {
  double J2_s       = 1.0e-11;   // O2 photolysis frequency [s^-1]
  double J3_s       = 1.0e-3;    // O3 photolysis frequency [s^-1]
  double k2_cm6_s   = 6.0e-34;   // termolecular recombination [cm^6 molec^-2 s^-1]
  double k3_cm3_s   = 1.0e-15;   // O + O3 loss [cm^3 molec^-1 s^-1]
  double O2_cm3     = 2.1e17;    // [O2] number density [molec cm^-3] (~25-30 km altitude)
  double M_cm3      = 1.0e18;    // total air [M] [molec cm^-3]
};

struct ChapmanSteadyState {
  double O3_cm3      = 0.0;  // [O3]* = [O2] * sqrt(J2 * k2 * M / (J3 * k3))
  double O_cm3       = 0.0;  // [O]*  = J3 * [O3]* / (k2 * [O2] * M)
  double O_to_O3     = 0.0;  // fast-cycling partitioning ratio [O]*/[O3]*
  double odd_O_prod  = 0.0;  // 2 * J2 * [O2]
  double odd_O_loss  = 0.0;  // 2 * k3 * [O]* * [O3]* (equals odd_O_prod identically)
};

inline ChapmanSteadyState chapman_steady_state(const ChapmanParams& p) {
  detail::require(p.J2_s > 0.0 && p.J3_s > 0.0 && p.k2_cm6_s > 0.0 &&
                  p.k3_cm3_s > 0.0 && p.O2_cm3 > 0.0 && p.M_cm3 > 0.0,
                  "strictly positive Chapman parameters required");
  const double o3 = p.O2_cm3 * std::sqrt((p.J2_s * p.k2_cm6_s * p.M_cm3) / (p.J3_s * p.k3_cm3_s));
  const double ratio = p.J3_s / (p.k2_cm6_s * p.O2_cm3 * p.M_cm3);
  const double o = ratio * o3;
  return {o3, o, ratio, 2.0 * p.J2_s * p.O2_cm3, 2.0 * p.k3_cm3_s * o * o3};
}

// ============================================================================================
// 2. Leighton (1961) Tropospheric NOx-O3 Photostationary State
// ============================================================================================
//   NO2 + hv (+O2) -> NO + O3   (J_NO2)
//   NO + O3        -> NO2 + O2  (k1)
// Conserved invariants: NOx = [NO] + [NO2], Ox = [O3] + [NO2].

struct LeightonState {
  double NO_eq     = 0.0;
  double NO2_eq    = 0.0;
  double O3_eq     = 0.0;
  double NOx_total = 0.0;
  double Ox_total  = 0.0;
  double phi_ratio = 0.0;  // J_NO2 * [NO2] / (k1 * [NO] * [O3]) === 1.0 identically
};

inline LeightonState solve_leighton_pss(double NO_init, double NO2_init, double O3_init,
                                        double J_NO2_s, double k1_rate) {
  detail::require(NO_init >= 0.0 && NO2_init >= 0.0 && O3_init >= 0.0 &&
                  J_NO2_s > 0.0 && k1_rate > 0.0,
                  "non-negative concentrations and strictly positive rate constants required");
  const double NOx = NO_init + NO2_init;
  const double Ox = O3_init + NO2_init;
  detail::require(NOx > 0.0 && Ox > 0.0, "positive total NOx and Ox required");

  // Equilibrium condition: k1 * [NO] * [O3] = J * [NO2].
  // Let x = [O3]_eq in (0, Ox). Then [NO2] = Ox - x, [NO] = NOx - Ox + x.
  // Quadratic: x^2 + (NOx - Ox + J/k1) * x - (J/k1) * Ox = 0.
  const double ratio = J_NO2_s / k1_rate;
  const double b = (NOx - Ox) + ratio;
  const double c = -ratio * Ox;
  const double disc = std::sqrt(b * b - 4.0 * c);
  const double O3_eq = 0.5 * (-b + disc);
  const double NO2_eq = Ox - O3_eq;
  const double NO_eq = NOx - NO2_eq;
  const double phi = (J_NO2_s * NO2_eq) / (k1_rate * NO_eq * O3_eq);
  return {NO_eq, NO2_eq, O3_eq, NO_eq + NO2_eq, O3_eq + NO2_eq, phi};
}

// ============================================================================================
// 3. Arrhenius Kinetics & Methane-OH Atmospheric Lifetime
// ============================================================================================

// Arrhenius rate constant k(T) = A * exp(-E_over_R / T).
inline double arrhenius_rate(double A_prefactor, double E_over_R_K, double temp_K) {
  detail::require(A_prefactor > 0.0 && E_over_R_K >= 0.0 && temp_K > 0.0,
                  "positive prefactor, non-negative activation temperature, and positive T required");
  return A_prefactor * std::exp(-E_over_R_K / temp_K);
}

// JPL-19 CH4 + OH rate constant [cm^3 molec^-1 s^-1]: A = 2.45e-12, E/R = 1775 K.
inline double ch4_oh_rate_cm3_s(double temp_K = 272.0) {
  return arrhenius_rate(2.45e-12, 1775.0, temp_K);
}

// Tropospheric CH4 chemical lifetime against OH [years] = 1 / (k_OH(T) * [OH] * sec_per_yr).
inline double ch4_oh_lifetime_yr(double OH_cm3 = 1.0e6, double temp_K = 272.0) {
  detail::require(OH_cm3 > 0.0, "positive [OH] concentration required");
  return 1.0 / (ch4_oh_rate_cm3_s(temp_K) * OH_cm3 * kSecPerYear);
}

// Steady-state atmospheric trace-gas burden B* = E * tau (first-order linear box).
inline double steady_state_burden(double emission_rate_Tg_yr, double lifetime_yr) {
  detail::require(emission_rate_Tg_yr >= 0.0 && lifetime_yr > 0.0,
                  "non-negative emission and positive lifetime required");
  return emission_rate_Tg_yr * lifetime_yr;
}

}  // namespace meteorology::chemistry