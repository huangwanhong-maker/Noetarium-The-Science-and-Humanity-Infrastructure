#pragma once

#include <ploke/contact_thermodynamics.hpp>

namespace urban::contact_legendrian_metabolism {

struct ContactMetabolismReport {
  ploke::contact_thermodynamics::ContactThermoAudit contact{};
  bool contact_metabolism_certified = false;
};

inline ContactMetabolismReport audit_contact_metabolism(double stiffness_c0 = 1.0,
                                                        double entropy_S = 4.0,
                                                        double volume_V = 2.0) {
  ContactMetabolismReport rep{};
  rep.contact = ploke::contact_thermodynamics::audit_contact_thermo(stiffness_c0, entropy_S, volume_V);
  rep.contact_metabolism_certified = rep.contact.legendrian_manifold_certified;
  return rep;
}

}  // namespace urban::contact_legendrian_metabolism
