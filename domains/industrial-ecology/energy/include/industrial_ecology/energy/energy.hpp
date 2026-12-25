// Industrial ecology energy balances and Second-Law exergy accounting:
//   - Exact First-Law energy conservation across primary -> transformation -> final -> useful stages
//   - Carnot quality factor (1 - T_0 / T), thermal heat exergy, and ideal-gas physical exergy
//   - Gouy-Stodola exergy destruction theorem I = T_0 * S_gen = B_in - B_out >= 0
//   - Second-Law exergy efficiency psi = B_useful / B_in contrasting combustion furnaces vs. heat pumps
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact First & Second Laws of Thermodynamics): First-Law balance closure, Carnot factor
//     bound 0 < 1 - T_0/T < 1 for 0 < T_0 < T, Gouy-Stodola identity I = T_0 S_gen >= 0, Second-Law
//     efficiency bound psi <= 1, and Carnot heating COP = T_H / (T_H - T_C) > 1.

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace industrial_ecology::energy {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("industrial_ecology::energy: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. First-Law Multi-Stage Energy Balance
// ============================================================================================

struct EnergyStage {
  std::string name;
  double input_J  = 0.0;
  double output_J = 0.0;
  double loss_J   = 0.0;
};

struct EnergyBalanceSummary {
  double primary_input_J      = 0.0;
  double final_useful_J       = 0.0;
  double total_losses_J       = 0.0;
  double first_law_efficiency = 0.0;  // final_useful / primary_input
  double max_stage_residual_J = 0.0;  // max |input - (output + loss)|
  double global_residual_J    = 0.0;  // |primary_input - (final_useful + total_losses)|
};

inline EnergyBalanceSummary evaluate_chain(const std::vector<EnergyStage>& stages) {
  detail::require(!stages.empty(), "at least one energy conversion stage required");
  EnergyBalanceSummary out;
  out.primary_input_J = stages.front().input_J;
  out.final_useful_J = stages.back().output_J;
  detail::require(out.primary_input_J > 0.0, "positive primary energy input required");

  for (std::size_t i = 0; i < stages.size(); ++i) {
    const auto& st = stages[i];
    detail::require(st.input_J >= 0.0 && st.output_J >= 0.0 && st.loss_J >= 0.0,
                    "non-negative stage energy flows required");
    const double res = std::fabs(st.input_J - (st.output_J + st.loss_J));
    if (res > out.max_stage_residual_J) out.max_stage_residual_J = res;
    if (i > 0) {
      const double link_res = std::fabs(st.input_J - stages[i - 1].output_J);
      if (link_res > out.max_stage_residual_J) out.max_stage_residual_J = link_res;
    }
    out.total_losses_J += st.loss_J;
  }
  out.first_law_efficiency = out.final_useful_J / out.primary_input_J;
  out.global_residual_J = std::fabs(out.primary_input_J - (out.final_useful_J + out.total_losses_J));
  return out;
}

// ============================================================================================
// 2. Second-Law Exergy & Gouy-Stodola Exergy Destruction
// ============================================================================================

// Carnot quality factor theta_C = 1 - T_0 / T for heat at reservoir temperature T > 0
// relative to dead-state ambient temperature T_0 > 0.
inline double carnot_factor(double temp_K, double dead_state_T0_K) {
  detail::require(temp_K > 0.0 && dead_state_T0_K > 0.0, "positive absolute temperatures required");
  return 1.0 - (dead_state_T0_K / temp_K);
}

// Exergy of heat transfer Q [J] at temperature T [K] relative to dead state T_0 [K].
// For cooling below T_0 (T < T_0), magnitude of exergy required is |Q * (1 - T_0 / T)|.
inline double thermal_exergy_J(double heat_J, double temp_K, double dead_state_T0_K) {
  detail::require(heat_J >= 0.0, "non-negative heat magnitude required");
  return heat_J * std::fabs(carnot_factor(temp_K, dead_state_T0_K));
}

// Exact physical flow exergy of an ideal gas stream per unit mass [J/kg]:
//   b = c_p * (T - T_0) - T_0 * [ c_p * ln(T / T_0) - R_spec * ln(P / P_0) ].
// Strictly non-negative by Gibbs inequality (ln u <= u - 1), zero iff (T, P) == (T_0, P_0).
inline double ideal_gas_flow_exergy_J_kg(double temp_K, double pressure_Pa,
                                         double T0_K, double P0_Pa,
                                         double cp_J_kg_K = 1005.0,
                                         double R_specific_J_kg_K = 287.05) {
  detail::require(temp_K > 0.0 && pressure_Pa > 0.0 && T0_K > 0.0 && P0_Pa > 0.0 &&
                  cp_J_kg_K > 0.0 && R_specific_J_kg_K > 0.0,
                  "positive thermodynamic state variables required");
  return cp_J_kg_K * (temp_K - T0_K - T0_K * std::log(temp_K / T0_K)) +
         R_specific_J_kg_K * T0_K * std::log(pressure_Pa / P0_Pa);
}

struct ExergyAudit {
  double exergy_in_J           = 0.0;
  double exergy_useful_J       = 0.0;
  double exergy_destroyed_J    = 0.0;  // I = B_in - B_useful = T_0 * S_gen >= 0
  double entropy_generated_J_K = 0.0;  // S_gen = I / T_0
  double first_law_eff         = 0.0;
  double second_law_eff        = 0.0;  // psi = B_useful / B_in in [0, 1]
};

// Space-heating comparison: delivering heat Q_room at T_room against outdoor dead state T_0.
// (a) Combustion furnace with First-Law thermal efficiency eta_1 and fuel chemical exergy ratio phi_fuel (~1.04 for CH4).
inline ExergyAudit audit_combustion_heating(double Q_room_J, double T_room_K, double T0_K,
                                            double first_law_eta, double fuel_exergy_factor = 1.0) {
  detail::require(Q_room_J > 0.0 && T_room_K > T0_K && T0_K > 0.0 &&
                  first_law_eta > 0.0 && first_law_eta <= 1.0 && fuel_exergy_factor > 0.0,
                  "valid combustion heating parameters required");
  const double E_fuel = Q_room_J / first_law_eta;
  const double B_in = E_fuel * fuel_exergy_factor;
  const double B_useful = thermal_exergy_J(Q_room_J, T_room_K, T0_K);
  const double I_dest = B_in - B_useful;
  return {B_in, B_useful, I_dest, I_dest / T0_K, first_law_eta, B_useful / B_in};
}

// (b) Electric heat pump driven by pure work W_el = Q_room / COP (electricity has exergy factor = 1).
// Maximum thermodynamically possible COP is Carnot COP_max = T_room / (T_room - T_0).
inline double carnot_heat_pump_cop(double T_room_K, double T0_K) {
  detail::require(T_room_K > T0_K && T0_K > 0.0, "T_room > T_0 > 0 required");
  return T_room_K / (T_room_K - T0_K);
}

inline ExergyAudit audit_heat_pump_heating(double Q_room_J, double T_room_K, double T0_K, double cop) {
  const double cop_max = carnot_heat_pump_cop(T_room_K, T0_K);
  detail::require(Q_room_J > 0.0 && cop > 0.0 && cop <= cop_max + 1e-12,
                  "COP must be positive and cannot exceed Carnot limit");
  const double W_in = Q_room_J / cop;  // pure electrical work => B_in == W_in
  const double B_useful = thermal_exergy_J(Q_room_J, T_room_K, T0_K);
  const double I_dest = std::max(0.0, W_in - B_useful);
  // Note: psi = B_useful / W_in = COP / COP_Carnot identically!
  return {W_in, B_useful, I_dest, I_dest / T0_K, cop, B_useful / W_in};
}

}  // namespace industrial_ecology::energy
