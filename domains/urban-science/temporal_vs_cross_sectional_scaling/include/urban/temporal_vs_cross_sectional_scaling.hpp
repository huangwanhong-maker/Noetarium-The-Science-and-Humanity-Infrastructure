#pragma once

#include <phainein/longitudinal_urban_scaling.hpp>

namespace urban::temporal_vs_cross_sectional_scaling {

struct TemporalScalingReport {
  phainein::longitudinal_urban_scaling::UrbanScalingAudit scaling{};
  bool temporal_scaling_certified = false;
};

inline TemporalScalingReport audit_temporal_scaling(double beta_long_true = 0.95,
                                                    double gamma_confound = 0.20,
                                                    double growth_shock = 0.25) {
  TemporalScalingReport rep{};
  rep.scaling = phainein::longitudinal_urban_scaling::audit_longitudinal_scaling(
      beta_long_true, gamma_confound, growth_shock);
  rep.temporal_scaling_certified =
      (rep.scaling.bias_identity_err < 1e-13 && rep.scaling.fe_recovery_err < 1e-13);
  return rep;
}

}  // namespace urban::temporal_vs_cross_sectional_scaling
