#pragma once

#include <klimax/symplectic_pontryagin_control.hpp>

namespace economics::hamiltonian_ramsey_turnpike {

struct RamseyTurnpikeReport {
  klimax::symplectic_pontryagin_control::PontryaginTurnpikeAudit pontryagin{};
  bool ramsey_turnpike_certified = false;
};

inline RamseyTurnpikeReport audit_ramsey_turnpike(double discount_rho = 2.0,
                                                  double drift_a = 1.0,
                                                  double costate_c = 4.0,
                                                  double init_k0 = 4.0) {
  RamseyTurnpikeReport rep{};
  rep.pontryagin = klimax::symplectic_pontryagin_control::audit_pontryagin_turnpike(
      discount_rho, drift_a, costate_c, init_k0);
  rep.ramsey_turnpike_certified = rep.pontryagin.saddle_path_certified;
  return rep;
}

}  // namespace economics::hamiltonian_ramsey_turnpike
