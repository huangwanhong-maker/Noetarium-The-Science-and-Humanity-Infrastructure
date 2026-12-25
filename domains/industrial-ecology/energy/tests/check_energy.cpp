#include <calx/verification/check.hpp>
#include <industrial_ecology/energy/energy.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace industrial_ecology::energy;
  calx::verification::Suite s;

  // 1. Exact First-Law multi-stage energy chain balance
  {
    const std::vector<EnergyStage> chain = {
        {"power_plant", 100.0, 42.0, 58.0},
        {"grid",         42.0, 39.0,  3.0},
        {"end_use",      39.0, 31.2,  7.8},
    };
    const auto sum = evaluate_chain(chain);
    s.require("First-Law stage conservation residual == 0", sum.max_stage_residual_J < 1e-13);
    s.require("First-Law global conservation residual == 0", sum.global_residual_J < 1e-13);
    s.require("First-Law chain efficiency == 0.312", std::fabs(sum.first_law_efficiency - 0.312) < 1e-13);
  }

  // 2. Carnot factor & ideal-gas physical exergy (strictly non-negative, zero iff dead state)
  {
    const double T0 = 273.15, P0 = 101325.0;
    s.require("Carnot factor at T == T0 equals 0", std::fabs(carnot_factor(T0, T0)) < 1e-15);
    s.require("Carnot factor for 600 K / 300 K equals 0.5", std::fabs(carnot_factor(600.0, 300.0) - 0.5) < 1e-15);
    s.require("ideal-gas flow exergy at dead state == 0",
              std::fabs(ideal_gas_flow_exergy_J_kg(T0, P0, T0, P0)) < 1e-15);
    s.require("ideal-gas flow exergy strictly positive for both hotter and colder streams at P0",
              ideal_gas_flow_exergy_J_kg(400.0, P0, T0, P0) > 0.0 &&
              ideal_gas_flow_exergy_J_kg(200.0, P0, T0, P0) > 0.0);
  }

  // 3. Gouy-Stodola & Second-Law exergy comparison: 95% gas furnace vs COP=4 electric heat pump
  {
    const double Q_room = 1000.0;
    const double T_room = 295.15;  // 22 C
    const double T0     = 273.15;  // 0 C outdoor winter dead state
    const auto furnace = audit_combustion_heating(Q_room, T_room, T0, 0.95, 1.04);
    const auto hp      = audit_heat_pump_heating(Q_room, T_room, T0, 4.0);
    const double cop_c = carnot_heat_pump_cop(T_room, T0);
    const auto hp_rev  = audit_heat_pump_heating(Q_room, T_room, T0, cop_c);

    s.require("95% First-Law furnace has < 8% Second-Law exergy efficiency",
              furnace.first_law_eff == 0.95 && furnace.second_law_eff > 0.05 && furnace.second_law_eff < 0.08);
    s.require("COP=4 heat pump achieves ~4x higher Second-Law exergy efficiency than furnace",
              hp.second_law_eff > 3.5 * furnace.second_law_eff && hp.second_law_eff < 1.0);
    s.require("heat pump Second-Law efficiency equals COP / COP_Carnot identically",
              std::fabs(hp.second_law_eff - 4.0 / cop_c) < 1e-13);
    s.require("Gouy-Stodola identity I == T0 * S_gen and B_in == B_useful + I",
              std::fabs(furnace.exergy_destroyed_J - T0 * furnace.entropy_generated_J_K) < 1e-11 &&
              std::fabs(furnace.exergy_in_J - (furnace.exergy_useful_J + furnace.exergy_destroyed_J)) < 1e-11);
    s.require("reversible Carnot heat pump destroys zero exergy (psi == 1.0)",
              hp_rev.exergy_destroyed_J < 1e-12 && std::fabs(hp_rev.second_law_eff - 1.0) < 1e-13);
  }

  return s.done();
}
