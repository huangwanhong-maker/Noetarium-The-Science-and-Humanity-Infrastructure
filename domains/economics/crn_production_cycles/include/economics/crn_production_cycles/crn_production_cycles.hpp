#pragma once

// economics::crn_production_cycles — Stoichiometric Production-Exchange Chemical Reaction Networks
// (Feinberg Deficiency-Zero Unique Complex-Balanced Equilibrium vs Deficiency-One Schlogl
// Autocatalytic Capital Bistability) & Catalytic Lorenz Majorization (Shared Public Catalyst
// Unlocking Pareto-Equalizing Exchanges Forbidden Under Ordinary Redistribution).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include "klimax/crn_deficiency_thermo.hpp"
#include "phainein/catalytic_resource_petz.hpp"

namespace economics::crn_production_cycles {

struct CrnProductionCatalysisAudit {
  klimax::crn_deficiency_thermo::DeficiencyZeroCycleReport clearing_cycle;
  klimax::crn_deficiency_thermo::SchloglAutocatalyticReport capital_autocatalysis;
  phainein::catalytic_resource_petz::CatalyticMajorizationReport catalytic_redistribution;
  bool production_catalysis_certified{false};
};

inline CrnProductionCatalysisAudit audit_crn_production_cycles(
    double k1p = 1.6, double k2p = 1.4, double b_drive = 15.0, double catalyst_p = 0.60) {
  CrnProductionCatalysisAudit out;
  out.clearing_cycle = klimax::crn_deficiency_thermo::audit_deficiency_zero_cycle(
      k1p, 0.8, k2p, 0.7, 1.2, 0.9, 3.0);
  out.capital_autocatalysis = klimax::crn_deficiency_thermo::analyze_schlogl_autocatalysis(
      1.0, 9.0, 23.0, b_drive);
  out.catalytic_redistribution = phainein::catalytic_resource_petz::audit_catalytic_majorization(
      catalyst_p);
  out.production_catalysis_certified = (out.clearing_cycle.deficiency == 0) &&
                                       out.clearing_cycle.lyapunov_monotone_decreasing &&
                                       (out.capital_autocatalysis.deficiency == 1) &&
                                       out.capital_autocatalysis.bistable_autocatalysis &&
                                       out.catalytic_redistribution.directly_incomparable &&
                                       out.catalytic_redistribution.catalytic_xc_maj_yc;
  return out;
}

}  // namespace economics::crn_production_cycles
