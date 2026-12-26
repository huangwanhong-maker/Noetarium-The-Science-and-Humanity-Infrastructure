#pragma once

// urban::metabolic_crn_catalysis — Circular Urban Water-Energy-Waste Chemical Reaction
// Networks (Feinberg Deficiency-Zero Global Stability vs Deficiency-One Autocatalytic
// District Emergence) & Petz Transpose Coarse-Graining Recovery Across Urban Census Scales.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include "klimax/crn_deficiency_thermo.hpp"
#include "phainein/catalytic_resource_petz.hpp"

namespace urban::metabolic_crn_catalysis {

struct UrbanMetabolicPetzAudit {
  klimax::crn_deficiency_thermo::DeficiencyZeroCycleReport circular_metabolism;
  klimax::crn_deficiency_thermo::SchloglAutocatalyticReport district_autocatalysis;
  phainein::catalytic_resource_petz::PetzRecoveryReport census_petz_exact;
  phainein::catalytic_resource_petz::PetzRecoveryReport census_petz_noisy;
  bool urban_crn_petz_certified{false};
};

inline UrbanMetabolicPetzAudit audit_urban_metabolic_crn(
    double k_recycle = 1.6, double b_demand = 15.0,
    double district_asymmetry = 0.22, double sensor_mix_noise = 0.12) {
  UrbanMetabolicPetzAudit out;
  out.circular_metabolism = klimax::crn_deficiency_thermo::audit_deficiency_zero_cycle(
      k_recycle, 0.8, 1.4, 0.7, 1.2, 0.9, 3.0);
  out.district_autocatalysis = klimax::crn_deficiency_thermo::analyze_schlogl_autocatalysis(
      1.0, 9.0, 23.0, b_demand);
  out.census_petz_exact = phainein::catalytic_resource_petz::audit_petz_recovery(
      district_asymmetry, 0.0);
  out.census_petz_noisy = phainein::catalytic_resource_petz::audit_petz_recovery(
      district_asymmetry, sensor_mix_noise);

  out.urban_crn_petz_certified = (out.circular_metabolism.deficiency == 0) &&
                                 out.circular_metabolism.lyapunov_monotone_decreasing &&
                                 out.district_autocatalysis.bistable_autocatalysis &&
                                 out.census_petz_exact.dpi_holds &&
                                 (std::abs(out.census_petz_exact.recovery_gap_residual) < 1e-12) &&
                                 out.census_petz_noisy.petz_bound_holds &&
                                 (out.census_petz_exact.prior_preservation_err < 1e-13);
  return out;
}

}  // namespace urban::metabolic_crn_catalysis
