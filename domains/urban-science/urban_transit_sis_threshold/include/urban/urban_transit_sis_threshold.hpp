#pragma once

#include <ploke/spectral_sis_epidemic_control.hpp>

namespace urban::urban_transit_sis_threshold {

struct TransitSisReport {
  ploke::spectral_sis_epidemic_control::SpectralSisAudit sis{};
  bool transit_sis_certified = false;
};

inline TransitSisReport audit_transit_sis(int hub_spokes_m = 9, double infection_tau = 0.50) {
  TransitSisReport rep{};
  rep.sis = ploke::spectral_sis_epidemic_control::audit_spectral_sis(hub_spokes_m, infection_tau);
  rep.transit_sis_certified = rep.sis.sis_threshold_certified;
  return rep;
}

}  // namespace urban::urban_transit_sis_threshold
