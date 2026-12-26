#pragma once

// economics::onsager_macro_reciprocity — Coupled Goods-Capital Macroeconomic Irreversible
// Thermodynamics: Onsager Reciprocity, Prigogine Min-EP Stationary States & Casimir Hall Shifts.
// Pure header-only C++20, zero I/O.

#include "klimax/fluctuation_dissipation_onsager.hpp"

namespace economics::onsager_macro_reciprocity {

struct MacroOnsagerReport {
  klimax::fluctuation_dissipation_onsager::OnsagerPrigogineReport transport;
  double entropy_reduction_pct = 0.0;
  bool macro_onsager_certified = false;
};

[[nodiscard]] inline MacroOnsagerReport audit_macro_onsager_reciprocity(
    double l11 = 4.0,
    double l22 = 3.0,
    double l12 = 1.5,
    double casimir_b = 0.8) {
  MacroOnsagerReport rep;
  rep.transport = klimax::fluctuation_dissipation_onsager::audit_onsager_prigogine(
      l11, l22, l12, casimir_b, 2.0);
  if (rep.transport.off_eq_sigma > 1e-12) {
    rep.entropy_reduction_pct =
        (rep.transport.off_eq_sigma - rep.transport.prigogine_sigma_min) / rep.transport.off_eq_sigma;
  }
  rep.macro_onsager_certified = rep.transport.onsager_prigogine_certified;
  return rep;
}

}  // namespace economics::onsager_macro_reciprocity

