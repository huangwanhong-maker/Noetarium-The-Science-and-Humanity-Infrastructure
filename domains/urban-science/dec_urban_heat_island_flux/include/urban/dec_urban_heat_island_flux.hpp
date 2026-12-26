#pragma once

#include <ploke/discrete_exterior_calculus.hpp>

namespace urban::dec_urban_heat_island_flux {

struct DecHeatIslandReport {
  ploke::discrete_exterior_calculus::DecAudit dec{};
  bool heat_island_dec_certified = false;
};

inline DecHeatIslandReport audit_dec_heat_island(double side_length_L = 2.0, double peak_temp_u2 = 6.0) {
  DecHeatIslandReport rep{};
  rep.dec = ploke::discrete_exterior_calculus::audit_discrete_exterior_calculus(side_length_L, peak_temp_u2);
  rep.heat_island_dec_certified = rep.dec.dec_certified;
  return rep;
}

}  // namespace urban::dec_urban_heat_island_flux
